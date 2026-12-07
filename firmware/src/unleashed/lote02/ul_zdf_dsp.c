/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Ported / Adapted from:
 *   - Mutable Instruments tides2 (PolySlopeGenerator, MIT License, Emilie Gillet)
 *   - Surge Synth Team sst-filters (OBXDFilter, K35Filter, DiodeLadder, GPL-3.0-or-later)
 *   - Surge Synth Team sst-waveshapers (FolderADAA, GPL-3.0-or-later)
 *   - Airwindows ZLowpass2 (MIT License, Chris Johnson)
 *
 * Scalar float32 (no-libm via X0X dsp_float.h) for real-time 44.1 kHz per-sample
 * Audio-Rate Filter FM, Tides2 kHz Cycling Slope, ADAA Wavefolder & Nonlinear ZDF Filters. */
#ifndef UNLEASHED_UL_ZDF_DSP_C
#define UNLEASHED_UL_ZDF_DSP_C

#include "../dsp_float.h"
#if !defined(__PI32V2__)
#include "../ul_vapro_wdf.h"
#endif

#define UL_PI 3.14159265358979323846f

static inline float ul_clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline float ul_atanf_approx(float x)
{
    /* Fast rational atan(x) for OB-Xd nonlinear damping: bounded on (-inf, +inf) */
    float ax = x < 0.0f ? -x : x;
    if (ax > 4.0f) return x > 0.0f ? 1.3258f : -1.3258f;
    return x / (1.0f + 0.28125f * x * x);
}

static inline float ul_pitch_to_hz(float midi_note)
{
    return 440.0f * fm_exp2f((midi_note - 69.0f) * (1.0f / 12.0f));
}

static inline float ul_cutq8_to_hz(int32_t cut_q8)
{
    /* Maps Felucca 0..127<<8 filter scale (~20 Hz .. 18.4 kHz) to Hz */
    float c = ul_clampf((float)cut_q8 * (1.0f / 256.0f), 0.0f, 127.0f);
    float hz = 20.0f * fm_exp2f(c * (9.85f / 127.0f));
    return ul_clampf(hz, 16.0f, (float)FS * 0.43f);
}

/* ---------------------------------------------------------------------------
 * 1. Mutable Instruments Tides2 PolySlopeGenerator + PolyBLEP (MIT)
 * --------------------------------------------------------------------------- */
static inline float t2_this_blep(float t) { return 0.5f * t * t; }
static inline float t2_next_blep(float t) { float u = 1.0f - t; return -0.5f * u * u; }

static inline float t2_skewed_ramp(float ph, float pw)
{
    if (ph < pw) return pw > 1e-4f ? (ph / pw) : 1.0f;
    float d = 1.0f - pw;
    return d > 1e-4f ? (1.0f - (ph - pw) / d) : 0.0f;
}

static inline float t2_bandlimited_slope(float ph, float freq, float pw, float *next_samp)
{
    if (pw < freq * 2.0f) pw = freq * 2.0f;
    if (pw > 1.0f - 2.0f * freq) pw = 1.0f - 2.0f * freq;
    float s = *next_samp;
    float raw = t2_skewed_ramp(ph, pw);
    /* PolyBLEP corner smoothing at 0->pw and pw->1 slope reversal */
    if (ph < freq && freq > 1e-5f) {
        float t = ph / freq;
        raw -= t2_this_blep(t) * freq;
        *next_samp = t2_next_blep(t) * freq;
    } else if (ph >= pw && ph < pw + freq && freq > 1e-5f) {
        float t = (ph - pw) / freq;
        raw += t2_this_blep(t) * freq;
        *next_samp = -t2_next_blep(t) * freq;
    } else {
        *next_samp = 0.0f;
    }
    return ul_clampf(s + raw, 0.0f, 1.0f);
}

static inline float t2_shape_ramp(float x01, uint8_t shape_100)
{
    /* 0 = exponential steep spike, 50 = linear, 100 = logarithmic round/sine */
    float x = ul_clampf(x01, 0.0f, 1.0f);
    if (shape_100 == 50u) return x;
    if (shape_100 < 50u) {
        float amt = (float)(50u - shape_100) * (1.0f / 50.0f);
        float exp_x = x * x * (0.3f + 0.7f * x);
        return x + amt * (exp_x - x);
    } else {
        float amt = (float)(shape_100 - 50u) * (1.0f / 50.0f);
        float log_x = 1.0f - (1.0f - x) * (1.0f - x) * (1.0f - 0.3f * x);
        return x + amt * (log_x - x);
    }
}

static inline float t2_fold_wave(float bi, float fold01)
{
    /* Smooth harmonic wavefold stage for Tides2 Smoothness > 50% */
    if (fold01 <= 0.001f) return bi;
    float g = 1.0f + fold01 * 4.5f;
    float u = bi * g;
    return fm_sinf(u * (UL_PI * 0.5f)) * (1.0f - 0.25f * fold01) + fm_tanhf(u * 0.5f) * (0.25f * fold01);
}

static void ul_tides2_block(const track_t *t, const voice_t *v, uint32_t ti, uint32_t vi, uint32_t n)
{
    const ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    ul_zdf_voice_t *zv = &ul_zdf_v[ti][vi];
    float *out = ul_t2_blk[ti][vi];
    uint32_t i;
    uint8_t mode = ar->t2_mode ? ar->t2_mode : (ar->fm_src == AR_FMS_TIDES ? (uint8_t)T2M_AUDIO : (uint8_t)T2M_CLASSIC);

    if (mode == T2M_CLASSIC) return;

    float pw = ul_clampf((float)ar->t2_slope * 0.01f, 0.02f, 0.98f);
    float freq;
    if (mode == T2M_AUDIO) {
        float semi = 60.0f + ((float)((int32_t)v->note - 60) * (float)ar->t2_ktrk * 0.01f) + (float)ar->t2_tune;
        float hz = ul_pitch_to_hz(ul_clampf(semi, 0.0f, 127.0f));
        freq = ul_clampf(hz / (float)FS, 0.0002f, 0.24f);
    } else {
        /* Control / LFO / Env mode: 0.05 Hz .. 80 Hz governed by t2_tune & rise/fall */
        float semi = 12.0f + (float)ar->t2_tune + ((float)((int32_t)v->note - 60) * (float)ar->t2_ktrk * 0.005f);
        float hz = ul_clampf(2.0f * fm_exp2f(semi * (1.0f / 12.0f)), 0.04f, 120.0f);
        freq = ul_clampf(hz / (float)FS, 1e-6f, 0.01f);
    }

    int is_smooth_lp = (ar->t2_smooth < 50u);
    float lp_f = is_smooth_lp ? ul_clampf(0.03f + 0.97f * ((float)ar->t2_smooth * 0.02f), 0.02f, 1.0f) : 1.0f;
    float fold01 = ar->t2_smooth > 50u ? ((float)(ar->t2_smooth - 50u) * 0.02f) : 0.0f;

    /* Retrigger one-shot AD/AR when gate goes 0->1 */
    if (!zv->last_gate && v->gate && (mode == T2M_AD || mode == T2M_AR))
        zv->phase = 0.0f;
    zv->last_gate = (uint8_t)(v->gate != 0);

    float ph = zv->phase, lp1 = zv->lp1, lp2 = zv->lp2, ns = zv->next_blep;
    float last_uni = 0.0f;

    for (i = 0; i < n; i++) {
        float uni = 0.0f;
        if (mode == T2M_AD) {
            if (ph < 1.0f) {
                ph += freq;
                if (ph >= 1.0f) ph = 1.0f;
            }
            uni = ph < 1.0f ? t2_skewed_ramp(ph, pw) : 0.0f;
        } else if (mode == T2M_AR) {
            if (v->gate) {
                if (ph < pw) {
                    ph += freq;
                    if (ph > pw) ph = pw;
                } else if (ph > pw) {
                    ph = pw;
                }
            } else if (ph < 1.0f) {
                ph += freq;
                if (ph >= 1.0f) ph = 1.0f;
            }
            uni = ph < 1.0f ? t2_skewed_ramp(ph, pw) : 0.0f;
        } else {
            /* T2M_LOOP or T2M_AUDIO */
            ph += freq;
            if (ph >= 1.0f) ph -= 1.0f;
            uni = (mode == T2M_AUDIO) ? t2_bandlimited_slope(ph, freq, pw, &ns)
                                      : t2_skewed_ramp(ph, pw);
        }

        float shaped = t2_shape_ramp(uni, ar->t2_shape);
        float bi = shaped * 2.0f - 1.0f;
        if (fold01 > 0.0f)
            bi = t2_fold_wave(bi, fold01);
        if (is_smooth_lp && lp_f < 0.999f) {
            lp1 += lp_f * (bi - lp1);
            lp2 += lp_f * (lp1 - lp2);
            bi = lp2;
        }
        out[i] = ul_clampf(bi, -1.0f, 1.0f);
        last_uni = ul_clampf((bi + 1.0f) * 0.5f, 0.0f, 1.0f);
    }

    zv->phase = ph;
    zv->lp1 = lp1;
    zv->lp2 = lp2;
    zv->next_blep = ns;
    zv->env_y = last_uni;
    /* Populate Matrix MS_CYC / SM_SRC_CYC (0..32767) */
    cy_y[ti][vi] = (uint16_t)clamp((int32_t)(last_uni * 32767.0f), 0, 32767);
    (void)t;
}

/* ---------------------------------------------------------------------------
 * 2. Surge sst-waveshapers FolderADAA (GPL-3.0-or-later) + Poly Ring Mod
 * --------------------------------------------------------------------------- */
static inline void adaa_single_fold_eval(float x, float *f, float *adf)
{
    /* Breakpoints matching FolderADAA<4>({-10, -0.7, 0.7, 10}, {-1, 1, -1, 1}) */
    static const float xs[4] = { -10.0f, -0.7f, 0.7f, 10.0f };
    static const float ys[4] = { -1.0f,  1.0f, -1.0f, 1.0f };
    static const float sl[3] = { 2.0f / 9.3f, -2.0f / 1.4f, 2.0f / 9.3f };
    static const float ic[3] = { -10.0f, 0.30075268f, -1.6780645f };
    float xc = ul_clampf(x, -9.99f, 9.99f);
    int k = xc < -0.7f ? 0 : (xc < 0.7f ? 1 : 2);
    float ox = xc - xs[k];
    *f = sl[k] * ox + ys[k];
    *adf = 0.5f * sl[k] * ox * ox + ys[k] * xc + ic[k];
}

static inline void ul_ws_eval(uint8_t ftype, float x, float *f, float *adf)
{
    if (ftype == AR_SHP_FOLD || ftype >= AR_SHP_N) {
        adaa_single_fold_eval(x, f, adf);
        return;
    }
    if (ftype == AR_SHP_ASYM) {
        /* Bias diode/tube asymmetry: f(x) = tanh(x + 0.35) - tanh(0.35) */
        float bias = 0.35f;
        float tb = 0.3363755f;
        float u = ul_clampf(x + bias, -6.0f, 6.0f);
        float au = u < 0.0f ? -u : u;
        *f = fm_tanhf(u) - tb;
        /* AD1(tanh(u)) = ln(cosh(u)) ~= |u| - ln(2) + ln(1 + e^(-2|u|)) */
        float lc = au - 0.6931472f + (au < 4.5f ? fm_exp2f(-au * 2.88539f) * 0.6931472f : 0.0f);
        *adf = lc - x * tb;
        return;
    }
    if (ftype == AR_SHP_SIN) {
        float xc = ul_clampf(x * 1.5707963f, -12.0f, 12.0f);
        *f = fm_sinf(xc);
        *adf = -0.6366198f * fm_cosf(xc);
        return;
    }
    if (ftype == AR_SHP_WEST) {
        float xc = ul_clampf(x, -6.0f, 6.0f);
        float s2 = 2.3f * xc;
        float ax = xc < 0.0f ? -xc : xc;
        float lc = ax - 0.6931472f + (ax < 4.5f ? fm_exp2f(-ax * 2.88539f) * 0.6931472f : 0.0f);
        *f = 0.72f * fm_sinf(s2) + 0.28f * fm_tanhf(xc);
        *adf = -(0.72f / 2.3f) * fm_cosf(s2) + 0.28f * lc;
        return;
    }
    if (ftype == AR_SHP_CHEB) {
        /* Chebyshev T3/T4 blend over [-1.15, +1.15] soft-saturated input */
        float u = fm_tanhf(x * 0.72f);
        float u2 = u * u;
        *f = 0.65f * (4.0f * u2 * u - 3.0f * u) + 0.35f * (8.0f * u2 * u2 - 8.0f * u2 + 1.0f) - 0.35f;
        *adf = 0.65f * (u2 * u2 - 1.5f * u2) + 0.35f * (1.6f * u2 * u2 * u - 2.6666667f * u2 * u + u) - 0.35f * u;
        return;
    }
    /* AR_SHP_SOFT: Surge cubic ADAA soft clipper */
    float xc = ul_clampf(x * 0.65f, -6.0f, 6.0f);
    float ax = xc < 0.0f ? -xc : xc;
    if (ax >= 1.0f) {
        *f = (xc > 0.0f ? 1.0f : -1.0f) * 0.6666667f;
        *adf = (0.6666667f * ax - 0.25f) * (1.0f / 0.65f);
    } else {
        float x2 = xc * xc;
        *f = xc - x2 * xc * 0.3333333f;
        *adf = (0.5f * x2 - x2 * x2 * 0.0833333f) * (1.0f / 0.65f);
    }
}

static void ul_adaa_fold_block(ul_zdf_voice_t *zv, int32_t *buf, uint32_t n, uint8_t fold_amt, uint8_t fold_type)
{
    if (!fold_amt) return;
    float drive = 1.0f + (float)fold_amt * 0.055f;
    float mix = ul_clampf((float)fold_amt * 0.02f, 0.0f, 1.0f);
    float x1 = zv->adaa_x1, ad1 = zv->adaa_ad1;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float dry = (float)buf[i] * (1.0f / 32768.0f);
        float x = dry * drive;
        float f, ad;
        ul_ws_eval(fold_type, x, &f, &ad);
        float dx = x - x1;
        float folded = (dx > 1e-4f || dx < -1e-4f) ? ((ad - ad1) / dx) : 0.0f;
        if (dx <= 1e-4f && dx >= -1e-4f) {
            float fm, adm;
            ul_ws_eval(fold_type, 0.5f * (x + x1), &fm, &adm);
            folded = fm;
        }
        x1 = x;
        ad1 = ad;
        float y = dry + mix * (folded - dry);
        buf[i] = clamp((int32_t)(ul_clampf(y, -2.0f, 2.0f) * 32768.0f), -65535, 65535);
    }
    zv->adaa_x1 = x1;
    zv->adaa_ad1 = ad1;
}

static inline float ul_bitcrush_quant(float x, uint8_t bit_crush)
{
    if (!bit_crush) return x;
    float norm = ul_clampf((float)bit_crush * (1.0f / 127.0f), 0.0f, 1.0f);
    float bits = 12.0f - norm * 9.5f; /* 12 bits down to 2.5 bits */
    float qlev = fm_exp2f(bits - 1.0f);
    float s = x * qlev;
    int32_t qi = (int32_t)(s + (s >= 0.0f ? 0.5f : -0.5f));
    return ul_clampf((float)qi / qlev, -2.0f, 2.0f);
}

static void ul_bitcrush_block(ul_zdf_voice_t *zv, int32_t *buf, uint32_t n, uint8_t bit_crush)
{
    if (!bit_crush) return; /* 0 = bit-identical bypass */
    uint32_t hold = 1u + ((uint32_t)clamp((int32_t)bit_crush, 0, 127) * 23u) / 127u;
    uint8_t cnt = zv->crush_cnt;
    float held = zv->crush_hold;
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (!cnt) {
            float xf = (float)buf[i] * (1.0f / 32768.0f);
            held = ul_bitcrush_quant(xf, bit_crush);
            cnt = (uint8_t)hold;
        }
        cnt--;
        buf[i] = clamp((int32_t)(held * 32768.0f), -65535, 65535);
    }
    zv->crush_cnt = cnt;
    zv->crush_hold = held;
}

static void ul_ring_mod_block(int32_t *buf, const int32_t *mod_sig, uint32_t n, uint8_t ring_amt)
{
    if (!ring_amt) return;
    int32_t m_q15 = clamp((int32_t)ring_amt * 32767 / 100, 0, 32767);
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t x = buf[i];
        int32_t rm = (int32_t)(((int64_t)x * (int64_t)clamp(mod_sig[i], -32767, 32767)) >> 14);
        buf[i] = clamp(x + (((rm - x) * m_q15) >> 15), -65535, 65535);
    }
}

/* ---------------------------------------------------------------------------
 * 3. Per-Sample Audio-Rate Nonlinear ZDF & Z-Plane Filters
 * --------------------------------------------------------------------------- */
static inline float diode_res_approx(float x)
{
    return ((((0.0103592f * x + 0.00920833f) * x + 0.185f) * x + 0.05f) * x + 1.0f);
}

static inline float ul_tptpc(float *state, float inp, float cutoff_g)
{
    float v = ((inp - *state) * cutoff_g) / (1.0f + cutoff_g);
    float res = v + *state;
    *state = res + v;
    return res;
}

#if !defined(__PI32V2__)
static struct {
    ul_tpt_smooth_t cut_q8;
    ul_tpt_smooth_t res;
} ul_zdf_sm[NTRK * NVOICE];
#endif

static void ul_zdf_filter_block(ul_zdf_voice_t *zv, uint32_t ty, const int32_t *in, int32_t *out,
                                uint32_t n, int32_t base_cut_q8, int32_t res_i,
                                const int32_t *fm_sig, int32_t fm_amt)
{
#if !defined(__PI32V2__)
    float reso_tgt = ul_clampf((float)res_i * (1.0f / 127.0f), 0.0f, 1.0f);
#else
    float reso_tgt = ul_clampf((float)res_i * (1.0f / 127.0f), 0.0f, 0.99f);
#endif
    float reso = reso_tgt;
    float fm_sc = (float)fm_amt * (48.0f * 256.0f / 100.0f); /* +-48 st max Audio-Rate FM */
    int per_sample_fm = (fm_sig != 0 && fm_amt != 0);
    float base_hz = ul_cutq8_to_hz(base_cut_q8);
    float base_g = fm_tanf(UL_PI * base_hz / (float)FS);
#if defined(__PI32V2__)
    float rcrate = fm_sqrtf(44000.0f / (float)FS);
    float rcor24 = (970.0f / 44000.0f) * rcrate;
    float rcor24_inv = 1.0f / rcor24;
#endif
    float s1 = zv->s1, s2 = zv->s2, s3 = zv->s3, s4 = zv->s4;
    float fb1 = zv->fb1, fb2 = zv->fb2, fb3 = zv->fb3;
    uint32_t i;
#if !defined(__PI32V2__)
    uint32_t sm_idx = (zv >= &ul_zdf_v[0][0] && zv < &ul_zdf_v[0][0] + (NTRK * NVOICE))
                    ? (uint32_t)(zv - &ul_zdf_v[0][0]) : 0xFFFFFFFFu;
    float sm_G = ul_tpt_smooth_G(180.0f, (float)FS);
    float cut_tgt_f = (float)base_cut_q8;
    int slew_cut = 0, slew_res = 0;
    if (sm_idx < NTRK * NVOICE) {
        if (!zv->active_ar) {
            ul_tpt_smooth_snap(&ul_zdf_sm[sm_idx].cut_q8, cut_tgt_f);
            ul_tpt_smooth_snap(&ul_zdf_sm[sm_idx].res, reso_tgt);
            zv->active_ar = 1u;
        } else {
            slew_cut = fm_fabsf(ul_zdf_sm[sm_idx].cut_q8.y - cut_tgt_f) > 0.25f;
            slew_res = fm_fabsf(ul_zdf_sm[sm_idx].res.y - reso_tgt) > 1e-4f;
        }
    }
#endif

    for (i = 0; i < n; i++) {
        float x = (float)in[i] * (1.0f / 32768.0f);
#if !defined(__PI32V2__)
        float cq8_f = cut_tgt_f;
        if (sm_idx < NTRK * NVOICE) {
            cq8_f = slew_cut ? ul_tpt_smooth_step(&ul_zdf_sm[sm_idx].cut_q8, cut_tgt_f, sm_G) : cut_tgt_f;
            reso  = slew_res ? ul_tpt_smooth_step(&ul_zdf_sm[sm_idx].res, reso_tgt, sm_G) : reso_tgt;
            if (!slew_cut) ul_tpt_smooth_snap(&ul_zdf_sm[sm_idx].cut_q8, cut_tgt_f);
            if (!slew_res) ul_tpt_smooth_snap(&ul_zdf_sm[sm_idx].res, reso_tgt);
        }
        float hz = (per_sample_fm || slew_cut)
                 ? ul_cutq8_to_hz((int32_t)(cq8_f + (per_sample_fm ? ((float)fm_sig[i] * (1.0f / 32768.0f) * fm_sc) : 0.0f)))
                 : base_hz;
        float g = (per_sample_fm || slew_cut) ? fm_tanf(UL_PI * hz / (float)FS) : base_g;
#else
        float hz = per_sample_fm ? ul_cutq8_to_hz(base_cut_q8 + (int32_t)((float)fm_sig[i] * (1.0f / 32768.0f) * fm_sc))
                                 : base_hz;
        float g = per_sample_fm ? fm_tanf(UL_PI * hz / (float)FS) : base_g;
#endif
        float y = x;

        if (ty == F2_OBXD12) {
#if !defined(__PI32V2__)
            y = ul_nr2_sem_tick(&s1, &s2, x, g, reso, 0.0f, 0) * 0.74f;
#else
            /* OB-Xd 2-Pole 12dB Multimode with Diode Pair nonlinearity */
            float R12 = 1.0f - reso;
            float tCfb = diode_res_approx(s1 * 0.0876f) - (reso > 0.78f ? 1.035f : 1.0f);
            float Rtot = R12 + tCfb;
            float v = (x - 2.0f * (s1 * Rtot) - g * s1 - s2) / (1.0f + g * (2.0f * Rtot + g));
            float y1 = v * g + s1;
            s1 = v * g + y1;
            float y2 = y1 * g + s2;
            s2 = y1 * g + y2;
            y = y2 * 0.74f;
#endif
        } else if (ty == F2_OBXD24) {
#if !defined(__PI32V2__)
            y = ul_nr2_ladder_tick(&s1, &s2, &s3, &s4, x, g, reso, 1.0f, 0.35f) * 0.85f;
#else
            /* OB-Xd 4-Pole 24dB Ladder with atan damping + NewtonRaphson24dB */
            float R24 = 3.5f * reso;
            float lpc = g / (1.0f + g);
            float ml = 1.0f / (1.0f + g);
            float S = (lpc * (lpc * (lpc * s1 + s2) + s3) + s4) * ml;
            float G4 = lpc * lpc * lpc * lpc;
            float y0 = (x - R24 * S) / (1.0f + R24 * G4);
            float v = (y0 - s1) * lpc;
            float y1 = v + s1;
            s1 = ul_atanf_approx((y1 + v) * rcor24) * rcor24_inv;
            float y2 = ul_tptpc(&s2, y1, g);
            float y3 = ul_tptpc(&s3, y2, g);
            float y4 = ul_tptpc(&s4, y3, g);
            y = y4 * 0.85f;
#endif
        } else if (ty == F2_K35) {
#if !defined(__PI32V2__)
            y = ul_nr2_k35_tick(&s1, &s2, &s3, x, g, reso, 1.0f, 0.08f, 0u);
#else
            /* K35 MS-20 Sallen-Key ZDF with saturation inside resonance loop */
            float gp1 = 1.0f + g;
            float G = g / gp1;
            float mk = ul_clampf(reso * 1.96f, 0.01f, 1.96f);
            float lb = (mk - mk * G) / gp1;
            float hb = -1.0f / gp1;
            float alpha = 1.0f / (1.0f - mk * G + mk * G * G);
            float v1 = (x - s1) * G;
            float y1 = v1 + s1; s1 = y1 + v1;
            float s35 = lb * s3 + hb * s2;
            float u = fm_tanhf(alpha * (y1 + s35) * (1.0f + reso * 1.2f));
            float v2 = (u - s3) * G;
            float y2 = v2 + s3; s3 = y2 + v2;
            float v3 = (y2 * mk - s2) * G;
            s2 = y2 * mk + v3 + v3; /* HPF feedback z-1 */
            y = y2;
#endif
        } else if (ty == F2_DIODE) {
#if !defined(__PI32V2__)
            y = ul_nr2_diode_tick(&s1, &s2, &s3, &s4, &fb1, &fb2, &fb3, x, g, reso, 1.0f, 0.14f);
#else
            /* Diode Ladder 24dB ZDF */
            float G4 = 0.5f * g / (1.0f + g);
            float G3 = 0.5f * g / (1.0f + g - 0.5f * g * G4);
            float G2 = 0.5f * g / (1.0f + g - 0.5f * g * G3);
            float G1 = g / (1.0f + g - g * G2);
            float gamma = G4 * G3 * G2 * G1;
            float G = g / (1.0f + g);
            float km = reso * 16.0f;
            float gp1 = 1.0f + g;
            float hg = 0.5f * g;
            float beta1 = 1.0f / (gp1 - g * G2);
            float beta2 = 1.0f / (gp1 - hg * G3);
            float beta3 = 1.0f / (gp1 - hg * G4);
            float beta4 = 1.0f / gp1;
            float gamma1 = G1 * G2 + 1.0f, gamma2 = G2 * G3 + 1.0f, gamma3 = G3 * G4 + 1.0f;
            float sg3 = G4, sg2 = sg3 * G3, sg1 = sg2 * G2;
            float nfb3 = s4 * beta4;
            float nfb2 = (fb3 * hg + s3) * beta3;
            float nfb1 = (fb2 * hg + s2) * beta2;
            float sigma = sg1 * ((fb1 * g + s1) * beta1) + sg2 * nfb1 + sg3 * nfb2 + nfb3;
            fb3 = nfb3; fb2 = nfb2; fb1 = nfb1;
            float comp = (1.0f + 0.3f * km) * x;
            float u = (comp - km * sigma) / (km * gamma + 1.0f);
            float r1 = (((u * gamma1 + fb1 + G2 * ((fb1 * g + s1) * beta1)) - s1) * G) + s1;
            s1 = r1 + (r1 - s1);
            float r2 = (((r1 * gamma2 + fb2 + G3 * ((fb2 * hg + s2) * beta2)) * 0.5f - s2) * G) + s2;
            s2 = r2 + (r2 - s2);
            float r3 = (((r2 * gamma3 + fb3 + G4 * ((fb3 * hg + s3) * beta3)) * 0.5f - s3) * G) + s3;
            s3 = r3 + (r3 - s3);
            float r4 = (((r3 * 0.5f) - s4) * G) + s4;
            s4 = r4 + (r4 - s4);
            y = ul_clampf(fm_tanhf(r4 * 1.2f), -1.8f, 1.8f);
#endif
        } else if (ty == F2_ZPLANE) {
            /* Airwindows ZLowpass2 Op-Amp 4-stage cascaded biquads (MIT) */
            float freq01 = ul_clampf(hz / (float)FS, 0.00162f, 0.43f);
            float clipFactor = 1.212f - (1.0f - ul_clampf(freq01 * 2.3f, 0.0f, 1.0f)) * 0.496f;
            float Q = 0.7071f + reso * 2.4f;
            float K = g;
            float norm = 1.0f / (1.0f + K / Q + K * K);
            float a0 = K * K * norm, a1 = 2.0f * a0, a2 = a0;
            float b1 = 2.0f * (K * K - 1.0f) * norm;
            float b2 = (1.0f - K / Q + K * K) * norm;
            float in_drv = 1.0f + reso * 2.0f;
            float samp = x * in_drv;
            uint32_t stg;
            for (stg = 0; stg < 4u; stg++) {
                float xi = fm_tanhf(samp / clipFactor) * clipFactor;
                float os = ul_clampf(xi * a0 + zv->z_s1[stg], -1.2f, 1.2f);
                zv->z_s1[stg] = xi * a1 - os * b1 + zv->z_s2[stg];
                zv->z_s2[stg] = xi * a2 - os * b2;
                samp = os;
            }
            y = samp * (1.0f / (0.85f + 0.35f * in_drv));
        } else if (ty == F2_CWARP) {
            /* Surge Cutoff Warp (sst-filters): nonlinear tanh integrator frequency warp */
            float R = 3.7f * reso;
            float drv = 1.0f + reso * 0.9f;
            float u = fm_tanhf((x - R * fm_tanhf(s4)) * drv);
            float y1 = ul_tptpc(&s1, fm_tanhf(u), g);
            float y2 = ul_tptpc(&s2, fm_tanhf(y1 * 1.15f), g);
            float y3 = ul_tptpc(&s3, fm_tanhf(y2 * 1.15f), g);
            float y4 = ul_tptpc(&s4, fm_tanhf(y3), g);
            y = y4 * 0.92f;
        } else if (ty == F2_RWARP) {
            /* Surge Resonance Warp (sst-filters): asymmetric cubic/diode shaper inside feedback loop */
            float fb_raw = s4 * (0.8f + reso * 0.65f) + 0.16f * s2;
            float fb_sh = fm_tanhf(fb_raw + 0.18f * fb_raw * fb_raw);
            float u = x - (3.65f * reso) * fb_sh;
            float y1 = ul_tptpc(&s1, u, g);
            float y2 = ul_tptpc(&s2, y1, g);
            float y3 = ul_tptpc(&s3, y2, g);
            float y4 = ul_tptpc(&s4, y3, g);
            y = fm_tanhf(y4 * 1.1f) * 0.90f;
        } else if (ty == F2_TRIPL) {
            /* Surge Tri-Pole (sst-filters): 3-pole asymmetric ZDF multimode */
            float fb = reso * 3.05f * fm_tanhf(s3 - 0.32f * s1);
            float u = fm_tanhf(x - fb);
            float y1 = ul_tptpc(&s1, u, g);
            float y2 = ul_tptpc(&s2, y1, g);
            float y3 = ul_tptpc(&s3, y2, g);
            y = ul_clampf(0.75f * y3 + 0.25f * (y1 - y2), -1.5f, 1.5f);
        } else if (ty == F2_VOWEL) {
            /* Morphing 3-Band Vowel Formant Resonator (A -> E -> I -> O -> U via cutoff + FM) */
            static const float VW_F[5][3] = {
                { 800.0f, 1150.0f, 2900.0f }, /* A */
                { 400.0f, 1600.0f, 2700.0f }, /* E */
                { 350.0f, 1700.0f, 2700.0f }, /* I */
                { 450.0f,  800.0f, 2830.0f }, /* O */
                { 325.0f,  700.0f, 2700.0f }  /* U */
            };
            static const float VW_G[3] = { 0.80f, 0.55f, 0.32f };
            int32_t vcq8 = per_sample_fm ? clamp(base_cut_q8 + (int32_t)((float)fm_sig[i] * (1.0f / 32768.0f) * fm_sc), 0, 127 << 8)
                                         : base_cut_q8;
            float morph = ul_clampf((float)vcq8 * (4.0f / (float)(127 << 8)), 0.0f, 4.0f);
            uint32_t v0 = (uint32_t)morph;
            if (v0 > 3u) v0 = 3u;
            float fr = morph - (float)v0;
            float kq = 1.0f / (2.4f + reso * 13.5f);
            float sum = 0.0f;
            uint32_t bnd;
            for (bnd = 0u; bnd < 3u; bnd++) {
                float fhz = VW_F[v0][bnd] + (VW_F[v0 + 1u][bnd] - VW_F[v0][bnd]) * fr;
                float fg = fm_tanf(UL_PI * fhz / (float)FS);
                float a1 = 1.0f / (1.0f + fg * (fg + kq));
                float a2 = fg * a1;
                float a3 = fg * a2;
                float v3 = x - zv->z_s2[bnd];
                float v1 = a1 * zv->z_s1[bnd] + a2 * v3;
                float v2 = zv->z_s2[bnd] + a2 * zv->z_s1[bnd] + a3 * v3;
                zv->z_s1[bnd] = 2.0f * v1 - zv->z_s1[bnd];
                zv->z_s2[bnd] = 2.0f * v2 - zv->z_s2[bnd];
                sum += v1 * VW_G[bnd];
            }
            y = fm_tanhf(sum * 1.15f);
        } else if (ty == F2_LPG) {
            /* West Coast Vactrol Low-Pass Gate: asymmetrical strike + organic tail closing filter & VCA */
            float ax = x < 0.0f ? -x : x;
            float strike = ul_clampf(ax * 2.8f, 0.0f, 1.0f);
            if (strike > fb1) fb1 += (strike - fb1) * 0.30f;
            else fb1 *= (0.99935f - reso * 0.0022f);
            float open = ul_clampf(0.08f + fb1 * 1.10f, 0.0f, 1.2f);
            float lhz = ul_clampf(hz * (0.10f + open * 1.75f), 32.0f, (float)FS * 0.42f);
            float lg = fm_tanf(UL_PI * lhz / (float)FS);
            float k = 1.1f - reso * 0.85f;
            float a1 = 1.0f / (1.0f + lg * (lg + k));
            float a2 = lg * a1;
            float a3 = lg * a2;
            float v3 = x - s2;
            float v1 = a1 * s1 + a2 * v3;
            float v2 = s2 + a2 * s1 + a3 * v3;
            s1 = 2.0f * v1 - s1;
            s2 = 2.0f * v2 - s2;
            y = fm_tanhf(v2 * (0.20f + 0.92f * open));
        } else if (ty == F2_8POLE) {
            /* 48 dB/oct 8-pole Zero-Delay Feedback cascade ladder (Stage 1 + Stage 2) */
            float k1 = reso * 3.55f;
            float u1 = fm_tanhf(x - k1 * fm_tanhf(s4));
            float y1 = ul_tptpc(&s1, u1, g);
            float y2 = ul_tptpc(&s2, y1, g);
            float y3 = ul_tptpc(&s3, y2, g);
            float y4 = ul_tptpc(&s4, y3, g);
            float k2 = reso * 1.15f;
            float u2 = fm_tanhf(y4 - k2 * fm_tanhf(zv->z_s1[3]));
            float y5 = ul_tptpc(&zv->z_s1[0], u2, g);
            float y6 = ul_tptpc(&zv->z_s1[1], y5, g);
            float y7 = ul_tptpc(&zv->z_s1[2], y6, g);
            float y8 = ul_tptpc(&zv->z_s1[3], y7, g);
            y = y8 * (1.0f + reso * 0.45f);
        }
        if (!(y >= -4.0f && y <= 4.0f)) y = 0.0f;
        out[i] = clamp((int32_t)(ul_clampf(y, -2.0f, 2.0f) * 32768.0f), -65535, 65535);
    }

    zv->s1 = (s1 >= -16.0f && s1 <= 16.0f) ? s1 : 0.0f;
    zv->s2 = (s2 >= -16.0f && s2 <= 16.0f) ? s2 : 0.0f;
    zv->s3 = (s3 >= -16.0f && s3 <= 16.0f) ? s3 : 0.0f;
    zv->s4 = (s4 >= -16.0f && s4 <= 16.0f) ? s4 : 0.0f;
    zv->fb1 = (fb1 >= -16.0f && fb1 <= 16.0f) ? fb1 : 0.0f;
    zv->fb2 = (fb2 >= -16.0f && fb2 <= 16.0f) ? fb2 : 0.0f;
    zv->fb3 = (fb3 >= -16.0f && fb3 <= 16.0f) ? fb3 : 0.0f;
    if (ty == F2_8POLE) {
        uint32_t zi;
        for (zi = 0u; zi < 4u; zi++)
            if (!(zv->z_s1[zi] >= -16.0f && zv->z_s1[zi] <= 16.0f)) zv->z_s1[zi] = 0.0f;
    }
}

static void ul_svf_fm_block(duell_f2_state_t *s, const int32_t *in, int32_t *out, uint32_t n,
                            int32_t base_cut_q8, int32_t res, uint32_t mode,
                            const int32_t *fm_sig, int32_t fm_amt)
{
#if !defined(__PI32V2__)
    float reso = ul_clampf((float)res * (1.0f / 127.0f), 0.0f, 0.99f);
    float s1 = (float)s->ic1 * (1.0f / 16777216.0f);
    float s2 = (float)s->ic2 * (1.0f / 16777216.0f);
    int32_t fm_sc = fm_amt * (48 * 256) / 100;
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t cq8 = clamp(base_cut_q8 + ((fm_sig[i] * fm_sc) >> 15), 0, 127 << 8);
        float hz = ul_cutq8_to_hz(cq8);
        float g = fm_tanf(UL_PI * hz / (float)FS);
        float x = (float)in[i] * (1.0f / 32768.0f);
        float y = ul_nr2_sem_tick(&s1, &s2, x, g, reso, 0.0f, (int)(mode & 3u));
        if (!(y >= -4.0f && y <= 4.0f)) y = 0.0f;
        out[i] = clamp((int32_t)(ul_clampf(y, -2.0f, 2.0f) * 32768.0f), -65535, 65535);
    }
    s->ic1 = clamp((int32_t)(s1 * 16777216.0f), -134217728, 134217728);
    s->ic2 = clamp((int32_t)(s2 * 16777216.0f), -134217728, 134217728);
#else
    int32_t k = 8192 - clamp(res, 0, 127) * 7400 / 127;
    int32_t ic1 = s->ic1, ic2 = s->ic2;
    int32_t fm_sc = fm_amt * (48 * 256) / 100;
    uint32_t i;
    for (i = 0; i < n; i++) {
        tsvf_t coef;
        int32_t cq8 = clamp(base_cut_q8 + ((fm_sig[i] * fm_sc) >> 15), 0, 127 << 8);
        int32_t v0 = clamp(in[i], -131072, 131072);
        int32_t v3 = v0 - ic2;
        tsvf_coef_k(&coef, cq8, k);
        int32_t v1 = (int32_t)(((int64_t)coef.a1 * ic1 + (int64_t)coef.a2 * v3) >> 14);
        int32_t v2 = ic2 + (int32_t)(((int64_t)coef.a2 * ic1 + (int64_t)coef.a3 * v3) >> 14);
        ic1 = clamp(v1 + v1 - ic1, -131072, 131072);
        ic2 = clamp(v2 + v2 - ic2, -131072, 131072);
        switch (mode) {
        case 0:  out[i] = v2; break;
        case 1:  out[i] = clamp(v1, -65535, 65535); break;
        case 2:  out[i] = v0 - ((k * v1) >> 12) - v2; break;
        default: out[i] = v0 - ((k * v1) >> 12); break;
        }
    }
    s->ic1 = ic1; s->ic2 = ic2;
#endif
}

static void ul_ladder_fm_block(duell_f2_state_t *s, const int32_t *in, int32_t *out, uint32_t n,
                               int32_t base_cut_q8, int32_t res, const int32_t *fm_sig, int32_t fm_amt)
{
#if !defined(__PI32V2__)
    float reso = ul_clampf((float)res * (1.0f / 127.0f), 0.0f, 0.99f);
    float s1 = (float)s->lp[0] * (1.0f / 16777216.0f);
    float s2 = (float)s->lp[1] * (1.0f / 16777216.0f);
    float s3 = (float)s->lp[2] * (1.0f / 16777216.0f);
    float s4 = (float)s->lp[3] * (1.0f / 16777216.0f);
    int32_t fm_sc = fm_amt * (48 * 256) / 100;
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t cq8 = clamp(base_cut_q8 + ((fm_sig[i] * fm_sc) >> 15), 0, 127 << 8);
        float hz = ul_cutq8_to_hz(cq8);
        float g = fm_tanf(UL_PI * hz / (float)FS);
        float x = (float)in[i] * (1.0f / 32768.0f);
        float y = ul_nr2_ladder_tick(&s1, &s2, &s3, &s4, x, g, reso, 1.0f, 0.25f);
        if (!(y >= -4.0f && y <= 4.0f)) y = 0.0f;
        out[i] = clamp((int32_t)(ul_clampf(y, -2.0f, 2.0f) * 32768.0f), -65535, 65535);
    }
    s->lp[0] = clamp((int32_t)(s1 * 16777216.0f), -134217728, 134217728);
    s->lp[1] = clamp((int32_t)(s2 * 16777216.0f), -134217728, 134217728);
    s->lp[2] = clamp((int32_t)(s3 * 16777216.0f), -134217728, 134217728);
    s->lp[3] = clamp((int32_t)(s4 * 16777216.0f), -134217728, 134217728);
    s->lp[4] = s->lp[3];
#else
    int32_t kf = clamp(res, 0, 127) * 17600 / 127;
    int32_t fb_comp = 4096 + (kf >> 2);
    int32_t fm_sc = fm_amt * (48 * 256) / 100;
    int32_t s1 = s->lp[0], s2 = s->lp[1], s3 = s->lp[2], s4 = s->lp[3], y4 = s->lp[4];
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t ci = clamp(base_cut_q8 + ((fm_sig[i] * fm_sc) >> 15), 0, 127 << 8);
        int32_t idx = ci >> 8, fr = ci & 255;
        int32_t gv = SVF_G[idx] + (idx < 127 ? (((SVF_G[idx + 1] - SVF_G[idx]) * fr) >> 8) : 0);
        int32_t G = clamp(gv * 65536 / (4096 + gv), 64, 60000);
        int32_t x = clamp(in[i], -65535, 65535);
        int32_t fb = (int32_t)(((int64_t)kf * (y4 >> 6)) >> 12);
        int32_t u = clamp(softclip(clamp((((x * fb_comp) >> 12) - fb) >> 1, -65535, 65535)), -32767, 32767) << 6;
        int32_t v, y1, y2, y3;
        v = (int32_t)(((int64_t)(u - s1) * G + 32768) >> 16); y1 = v + s1; s1 = y1 + v;
        v = (int32_t)(((int64_t)(y1 - s2) * G + 32768) >> 16); y2 = v + s2; s2 = y2 + v;
        v = (int32_t)(((int64_t)(y2 - s3) * G + 32768) >> 16); y3 = v + s3; s3 = y3 + v;
        v = (int32_t)(((int64_t)(y3 - s4) * G + 32768) >> 16);
        y4 = clamp(v + s4, -65536 * 64, 65536 * 64); s4 = y4 + v;
        out[i] = clamp(((y4 + 32) >> 6) << 1, -65535, 65535);
    }
    s->lp[0] = s1; s->lp[1] = s2; s->lp[2] = s3; s->lp[3] = s4; s->lp[4] = y4;
#endif
}

static void ul_render_mod_src(const track_t *t, voice_t *v, uint32_t ti, uint32_t vi, const vmod_t *m,
                              int ownenv, const int32_t *raw_osc, int32_t *mod_sig, uint32_t n)
{
    const ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    ul_zdf_voice_t *zv = &ul_zdf_v[ti][vi];
    uint32_t i;
    if (ar->fm_src == AR_FMS_OSC) {
        for (i = 0; i < n; i++) mod_sig[i] = clamp(raw_osc[i], -32767, 32767);
    } else if (ar->fm_src == AR_FMS_SUB) {
        const ul_duell_trk_t *d = &ul_ext.duell[ti];
        uint32_t o = clamp(d->sub_oct, 0, 2);
        uint32_t w = d->sub_wave & 3u;
        uint32_t inc = (m->inc >> 2) << o;
        uint32_t ph = zv->aux_ph;
        for (i = 0; i < n; i++) {
            int32_t s = 0;
            switch (w) {
            case 0:  s = sine_i(ph); break;
            case 1:  s = ul_osc_tri_blamp(ph + 0x40000000u, inc); break;
            case 2:  s = osc_pulse(ph, inc, 0x80000000u); break;
            default: s = (osc_pulse(ph, inc, 0x40000000u) * 21845) >> 14; break;
            }
            int32_t env_a = ownenv ? (v->gate ? 32767 : m->amp0) : amp_at(m, i);
            mod_sig[i] = mulq15(s, env_a);
            ph += inc;
        }
        zv->aux_ph = ph;
    } else if (ar->fm_src == AR_FMS_TIDES) {
        if (ar->t2_mode == T2M_CLASSIC)
            ul_tides2_block(t, v, ti, vi, n);
        for (i = 0; i < n; i++)
            mod_sig[i] = clamp((int32_t)(ul_t2_blk[ti][vi][i] * 32767.0f), -32767, 32767);
    } else if (ar->fm_src == AR_FMS_NOISE) {
        uint32_t r = zv->rng ? zv->rng : (0x9E3779B9u ^ (ti * 733u + vi * 37u + v->note));
        for (i = 0; i < n; i++) {
            r ^= r << 13; r ^= r >> 17; r ^= r << 5;
            mod_sig[i] = (int32_t)(int16_t)(r >> 16);
        }
        zv->rng = r;
    } else {
        memset(mod_sig, 0, sizeof(int32_t) * n);
    }
}

#endif /* UNLEASHED_UL_ZDF_DSP_C */
