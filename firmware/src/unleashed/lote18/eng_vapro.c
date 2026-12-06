/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Engine #56 VA PRO (ENG_VAPRO, ENGI_VAPRO = 56u):
 *   16-voice nonlinear Virtual Analog Synthesizer powered by Wave Digital Filter (WDF)
 *   and Runge-Kutta / trapezoidal ZDF differential-equation circuit models:
 *     - 2 PolyBLEP / PolyBLAMP analog VCOs per voice (TRI -> SAW -> PULSE + PWM, Hard-Sync, -24..+24 st)
 *     - Sub-oscillator (-1 oct TRI->SQR) + 3-pole Pink/White analog noise + per-voice thermal drift
 *     - 8 Nonlinear WDF/ZDF, Odin 2 & TPT Filter Topologies:
 *         0 WDF-LAD  : 4-stage RK2 nonlinear transistor ladder (self-osc > ~85% res)
 *         1 DIODE    : WDF/ZDF 4-stage diode ladder (asymmetric clipping + bass comp)
 *         2 K35-SK   : WDF Sallen-Key Korg MS-20 K35 filter with diode clipper
 *         3 OB-OTA   : 2-pole / 4-pole OTA SVF (OB-Xd pole morph + OTA saturation)
 *         4 WDF-LP12 : Fettweis WDF 2-pole LC/RC ladder + transformer hysteresis
 *         5 COMB     : Odin 2 damped interpolated resonator comb filter
 *         6 FORMNT   : Odin 2 3-band parallel vocal formant filter (A -> E -> I -> O -> U)
 *         7 ST-MRPH  : Clean-room 2p/4p TPT SVF (continuous LP -> BP -> HP -> NOTCH morph)
 *     - Per-track extended state ul_vapro_cfg[NTRK] + GR_VAPRO_PRO UI + ED_CRV op 106 SysEx
 *     - 24 calibrated open-source presets
 *
 * Zero heap allocations, zero malloc, safe fp32 NaN/denormal flushing.
 */
#ifndef UNLEASHED_VAPRO_DSP_DONE
#define UNLEASHED_VAPRO_DSP_DONE

#include "ul_vapro_wdf.h"

#ifndef ENGI_VAPRO
#define ENGI_VAPRO 56u
#endif

static const char *const N_VAPRO_MODEL[VP_FLT_N] = {
    "WDF-LAD", "DIODE", "K35-SK", "OB-OTA", "WDF-12", "COMB", "FORMNT", "ST-MRPH"
};

static const char *const N_VAPRO_FULL[VP_FLT_N] = {
    "WDF-LAD", "DIODE", "K35-SK", "OB-OTA", "WDF-LP12", "COMB", "FORMNT", "ST-MRPH"
};

_Static_assert(VP_FLT_STATE_MRPH == 7 && VP_FLT_N == 8, "VP_FLT_STATE_MRPH must be #7 (VP_FLT_N=8)");

typedef struct {
    uint8_t flt_model;  /* 0..7: WDF-LAD, DIODE, K35-SK, OB-OTA, WDF-LP12, COMB, FORMNT, ST-MRPH */
    uint8_t wdf_drive;  /* 0..127: extra nonlinear WDF stage saturation */
    uint8_t wdf_bias;   /* 0..127: 64 = symmetric, <64 / >64 = asymmetric bias */
    uint8_t drift;      /* 0..127: analog VCO pitch + filter thermal drift */
    uint8_t bass_comp;  /* 0..127: resonance bass compensation */
    uint8_t slope;      /* 0..127: OB-OTA multi-pole morph / WDF slope */
    uint8_t sub_pg;     /* 0..1: GR_VAPRO_PRO sub-page */
    uint8_t inited;     /* 1 = defaults initialized */
} ul_vapro_cfg_t;

typedef struct {
    uint32_t ph1, ph2, sub_ph;
    uint32_t rng;
    float    pink_b0, pink_b1, pink_b2;
    float    drift_pit1, drift_pit2, drift_cut;
    float    sync_next_blep;
    float    rms_sq;
    float    agc_g;
    float    agc_tgt;
    float    dc_x, dc_y;
    ul_vapro_wdf_state_t wdf;
} vp_vstate_t;

typedef struct {
    int16_t  last_pe7;
    uint8_t  synced;
} vp_trk_rt_t;

static ul_vapro_cfg_t ul_vapro_cfg[NTRK] __attribute__((section(".pool")));
#define vp_cfg ul_vapro_cfg
static vp_vstate_t vp_v[NTRK][NVOICE] __attribute__((section(".pool")));
static vp_trk_rt_t vp_rt[NTRK] __attribute__((section(".pool")));
static uint8_t ul_vapro_dirty;

static void ul_vapro_ensure_defaults(void)
{
    uint32_t ti;
    for (ti = 0; ti < NTRK; ti++) {
        ul_vapro_cfg_t *c = &ul_vapro_cfg[ti];
        if (!c->inited) {
            c->flt_model = (uint8_t)clamp(trk[ti].p[P_E7], 0, VP_FLT_N - 1);
            c->wdf_drive = 28u;
            c->wdf_bias  = 64u;
            c->drift     = 24u;
            c->bass_comp = 48u;
            c->slope     = 96u; /* 18-24dB OB-OTA default */
            c->sub_pg    = 0u;
            c->inited    = 1u;
            vp_rt[ti].last_pe7 = (int16_t)c->flt_model;
            vp_rt[ti].synced = 1u;
        }
    }
}

/* Keep P_E7 and ul_vapro_cfg[ti].flt_model synchronized across preset loads and UI/SysEx */
static uint8_t vapro_sync_model(track_t *t, uint32_t ti)
{
    ul_vapro_ensure_defaults();
    ul_vapro_cfg_t *c = &ul_vapro_cfg[ti];
    int16_t pe7 = (int16_t)clamp(t->p[P_E7], 0, VP_FLT_N - 1);
    if (!vp_rt[ti].synced || pe7 != vp_rt[ti].last_pe7) {
        c->flt_model = (uint8_t)pe7;
        vp_rt[ti].last_pe7 = pe7;
        vp_rt[ti].synced = 1u;
    }
    return (uint8_t)(c->flt_model % VP_FLT_N);
}

static inline uint32_t vp_rng(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static inline float vp_polyblep(float p, float dt)
{
    if (dt <= 1e-6f)
        return 0.0f;
    if (p < dt) {
        float t = p / dt;
        return t + t - t * t - 1.0f;
    }
    if (p > 1.0f - dt) {
        float t = (p - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

/* Band-limited triangle via C1 PolyBLAMP at p = 0 and p = 0.5 */
static inline float vp_tri_blamp(float p, float dt)
{
    float raw = (p < 0.5f) ? (4.0f * p - 1.0f) : (3.0f - 4.0f * p);
    if (dt <= 1e-6f || dt >= 0.25f)
        return raw;
    if (p < dt) {
        float u = 1.0f - p / dt;
        raw += 2.0f * dt * u * u;
    } else if (p > 1.0f - dt) {
        float u = 1.0f - (1.0f - p) / dt;
        raw += 2.0f * dt * u * u;
    }
    float d5 = p - 0.5f;
    if (d5 < 0.0f) d5 = -d5;
    if (d5 < dt) {
        float u = 1.0f - d5 / dt;
        raw -= 2.0f * dt * u * u;
    }
    return raw;
}

static inline float vp_saw_blep(float p, float dt)
{
    return (2.0f * p - 1.0f) - vp_polyblep(p, dt);
}

static inline float vp_pulse_blep(float p, float dt, float pw)
{
    float s = (p < pw) ? 1.0f : -1.0f;
    float p2 = p - pw;
    if (p2 < 0.0f) p2 += 1.0f;
    s += vp_polyblep(p, dt);
    s -= vp_polyblep(p2, dt);
    return s;
}

/* Continuous analog VCO morph: 0..0.5 TRI->SAW, 0.5..1.0 SAW->PULSE with PWM */
static inline float vp_eval_vco(float p, float dt, float shp01, float pw)
{
    if (shp01 <= 0.5f) {
        float t = shp01 * 2.0f;
        float tri = vp_tri_blamp(p, dt);
        if (t <= 0.002f) return tri;
        float saw = vp_saw_blep(p, dt);
        return tri + t * (saw - tri);
    } else {
        float u = (shp01 - 0.5f) * 2.0f;
        float mix_p = vp_clampf(u * 2.5f, 0.0f, 1.0f);
        float pulse = vp_pulse_blep(p, dt, pw);
        if (mix_p >= 0.998f) return pulse;
        float saw = vp_saw_blep(p, dt);
        return saw + mix_p * (pulse - saw);
    }
}

static void vapro_note_on(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    vp_vstate_t *vs = &vp_v[ti][vi];

    (void)vapro_sync_model(t, ti);
    memset(vs, 0, sizeof *vs);
    vs->ph1 = v->ph[0];
    vs->ph2 = v->ph[0] + 0x40000000u; /* 90 deg analog offset prevents comb dip at unison */
    vs->sub_ph = v->ph[0] >> 1;
    vs->rng = (v->age * 2654435761u) ^ ((ti + 1u) * 0x9E3779B9u) ^ ((vi + 1u) * 0x85EBCA6Bu) ^ 0xA5123457u;
    if (!vs->rng) vs->rng = 0x12345679u;
    vs->rms_sq  = 0.045f;
    vs->agc_g   = 1.65f;
    vs->agc_tgt = 1.65f;
    ul_vapro_wdf_reset(&vs->wdf);
}

static void vapro_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    vp_vstate_t *vs = &vp_v[ti][vi];
    const int16_t *p = t->p;
    uint8_t model = vapro_sync_model(t, ti);
    const ul_vapro_cfg_t *cfg = &ul_vapro_cfg[ti];

    if (n == 0u || n > CTL)
        return;

    /* Core parameters (P_E0..P_E7) + Modulation */
    float shp_p = vp_clampf((float)p[P_E0] + (float)(m->shape - (64 << 8)) * (1.0f / 256.0f), 0.0f, 127.0f);
    float shp01 = shp_p * (1.0f / 127.0f);
    float pw = (shp01 > 0.5f) ? vp_clampf(0.50f - (shp01 - 0.5f) * 0.84f, 0.08f, 0.50f) : 0.50f;

    int32_t osc2_semi = clamp(p[P_E1], -24, 24);
    int32_t det_sy    = clamp(p[P_E2], -64, 63);
    int32_t sub_nz    = clamp(p[P_E3], -64, 63);
    int32_t res_i     = clamp(p[P_E5], 0, 127);
    int32_t drv_i     = clamp(p[P_E6], 0, 127);

    /* Per-voice thermal pitch & filter drift (0 when cfg->drift == 0) */
    int32_t d_fine1 = 0, d_fine2 = 0, d_cut = 0;
    if (cfg->drift > 0u) {
        float da = (float)cfg->drift * (1.0f / 127.0f);
        float r1 = ((int32_t)(vp_rng(&vs->rng) >> 16) - 32768) * (1.0f / 32768.0f);
        float r2 = ((int32_t)(vp_rng(&vs->rng) >> 16) - 32768) * (1.0f / 32768.0f);
        float r3 = ((int32_t)(vp_rng(&vs->rng) >> 16) - 32768) * (1.0f / 32768.0f);
        vs->drift_pit1 = vp_clampf(vs->drift_pit1 * 0.996f + r1 * 0.036f, -1.0f, 1.0f);
        vs->drift_pit2 = vp_clampf(vs->drift_pit2 * 0.996f + r2 * 0.036f, -1.0f, 1.0f);
        vs->drift_cut  = vp_clampf(vs->drift_cut  * 0.997f + r3 * 0.030f, -1.0f, 1.0f);
        /* Up to +-10 cents independent thermal drift per VCO, +-2.5 units filter drift */
        d_fine1 = (int32_t)(vs->drift_pit1 * da * 24.0f);
        d_fine2 = (int32_t)(vs->drift_pit2 * da * 24.0f);
        d_cut   = (int32_t)(vs->drift_cut  * da * 640.0f);
    } else {
        vs->drift_pit1 = vs->drift_pit2 = vs->drift_cut = 0.0f;
    }

    /* VCO1, VCO2, and Sub increments */
    uint32_t inc1 = fine_inc(m->inc ? m->inc : 1u, d_fine1);
    uint32_t sub_inc = inc1 >> 1;

    int sync_on = (det_sy < 0);
    int32_t o2_pitch16;
    int32_t o2_fine = m->fine + d_fine2;
    if (sync_on) {
        /* Hard-sync: VCO2 offset by OSC2 semitones + (-det_sy) sweep + shape mod */
        int32_t sy_st16 = (-det_sy) * 6 + (((m->shape - (64 << 8)) * 3) >> 8);
        o2_pitch16 = clamp(m->pitch16 + osc2_semi * 16 + sy_st16, 0, 2047);
    } else {
        /* Analog detune: 0..48 cents */
        int32_t det_ct = (det_sy * 48) / 63;
        int32_t d16 = det_ct * 16 / 100;
        int32_t rem = det_ct * 16 - d16 * 100;
        o2_pitch16 = clamp(m->pitch16 + osc2_semi * 16 + d16, 0, 2047);
        o2_fine += rem * 2367 / 16000;
    }
    uint32_t inc2 = fine_inc(pitch_inc((uint32_t)o2_pitch16), o2_fine);
    if (inc1 < 1u) inc1 = 1u;
    if (inc2 < 1u) inc2 = 1u;

    /* Key-tracking + env/LFO filter cutoff + thermal drift */
    int32_t cut_q8 = (p[P_E4] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 3) + d_cut;
    cut_q8 = clamp(cut_q8, 0, 127 << 8);

    float res01  = (float)res_i * (1.0f / 127.0f);
    float drv01  = vp_clampf(((float)drv_i + (float)cfg->wdf_drive * 0.65f) * (1.0f / 127.0f), 0.0f, 1.35f);
    float bias_b = ((float)cfg->wdf_bias - 64.0f) * (1.0f / 64.0f);
    float bass01 = (float)cfg->bass_comp * (1.0f / 127.0f);
    float slp01  = (float)cfg->slope * (1.0f / 127.0f);

    ul_vapro_wdf_coef_t wcoef;
    ul_vapro_wdf_setup(&wcoef, model, (uint8_t)p[P_FTYPE], cut_q8, res01, drv01, bias_b, bass01, slp01, (float)FS);

    float dt1 = (float)inc1 * (1.0f / 4294967296.0f);
    float dt2 = (float)inc2 * (1.0f / 4294967296.0f);
    float dts = (float)sub_inc * (1.0f / 4294967296.0f);

    /* Sub-oscillator & Analog Noise mix weights */
    float sub_lvl = 0.0f, sub_sq = 0.0f, nz_lvl = 0.0f;
    if (sub_nz > 0) {
        float s01 = (float)sub_nz * (1.0f / 63.0f);
        sub_lvl = s01 * 0.58f;
        sub_sq  = vp_clampf((s01 - 0.25f) * 1.35f, 0.0f, 1.0f);
        if (sub_nz > 48) nz_lvl = (float)(sub_nz - 48) * (0.08f / 15.0f);
    } else if (sub_nz < 0) {
        float n01 = (float)(-sub_nz) * (1.0f / 64.0f);
        nz_lvl = n01 * 0.45f;
        if (sub_nz < -48) sub_lvl = (float)(-sub_nz - 48) * (0.28f / 16.0f);
    }

    static const float VP_MDL_GAIN[VP_FLT_N] = {
        1.15f, 1.60f, 1.00f, 1.35f, 1.32f, 1.45f, 1.68f, 1.45f
    };
    float mdl_gain = VP_MDL_GAIN[model % VP_FLT_N];
    float inv_n = 1.0f / (float)n;
    float agc = vs->agc_g;
    float dagc = (vs->agc_tgt - agc) * inv_n;
    float blk_sq = 0.0f;
    float dc_x = vs->dc_x, dc_y = vs->dc_y;

    float v1_w = sync_on ? 0.36f : 0.48f;
    float v2_w = sync_on ? 0.68f : 0.48f;
    float pre_drv = 0.85f + drv01 * 1.15f;
    int seed_res = (res_i >= 100);

    uint32_t i;
    for (i = 0; i < n; i++) {
        uint32_t ph1_cur = vs->ph1;
        uint32_t ph2_cur = vs->ph2;
        float p1 = (float)ph1_cur * (1.0f / 4294967296.0f);
        float p2 = (float)ph2_cur * (1.0f / 4294967296.0f);

        float vco1 = vp_eval_vco(p1, dt1, shp01, pw);
        float vco2;
        if (sync_on) {
            /* Hard-synced VCO2 with sub-sample PolyBLEP restart correction */
            vco2 = vp_eval_vco(p2, dt2, shp01, pw) + vs->sync_next_blep;
            vs->sync_next_blep = 0.0f;
        } else {
            vco2 = vp_eval_vco(p2, dt2, shp01, pw);
        }

        uint32_t ph1_next = ph1_cur + inc1;
        uint32_t ph2_next = ph2_cur + inc2;

        if (sync_on && ph1_next < ph1_cur) {
            /* Master VCO1 wrapped: reset slave VCO2 at exact fractional offset */
            float frac = (float)ph1_next / (float)(inc1 ? inc1 : 1u);
            float f_before = 1.0f - frac;
            uint32_t ph2_wrap = ph2_next - (uint32_t)(frac * (float)inc2);
            float jump = ((float)ph2_wrap * (2.0f / 4294967296.0f));
            if (jump > 1.8f) jump = 1.8f;
            vco2 -= jump * (f_before * f_before * 0.5f);
            vs->sync_next_blep = -jump * (0.5f * frac * frac - frac + 0.5f);
            ph2_next = (uint32_t)(frac * (float)inc2);
        }

        vs->ph1 = ph1_next;
        vs->ph2 = ph2_next;

        float sig = v1_w * vco1 + v2_w * vco2;

        if (sub_lvl > 0.001f) {
            float ps = (float)vs->sub_ph * (1.0f / 4294967296.0f);
            float st = vp_tri_blamp(ps, dts);
            float sq = (sub_sq > 0.001f) ? vp_pulse_blep(ps, dts, 0.5f) : st;
            sig += sub_lvl * (st + sub_sq * (sq - st));
            vs->sub_ph += sub_inc;
        }

        if (nz_lvl > 0.001f || seed_res) {
            float wn = ((int32_t)(vp_rng(&vs->rng) >> 16) - 32768) * (1.0f / 32768.0f);
            if (nz_lvl > 0.001f) {
                /* Paul Kellet 3-pole Pink + White analog noise */
                vs->pink_b0 = 0.99765f * vs->pink_b0 + wn * 0.0990460f;
                vs->pink_b1 = 0.96300f * vs->pink_b1 + wn * 0.2965164f;
                vs->pink_b2 = 0.57000f * vs->pink_b2 + wn * 1.0526913f;
                float pink = (vs->pink_b0 + vs->pink_b1 + vs->pink_b2 + wn * 0.1848f) * 0.22f;
                sig += nz_lvl * (pink * 0.72f + wn * 0.28f);
            }
            if (seed_res)
                sig += wn * 1.5e-4f;
        }

        float filt = ul_vapro_wdf_tick(&vs->wdf, &wcoef, sig * pre_drv) * mdl_gain;
        blk_sq += filt * filt;
        float y_sat = vp_tanhf(filt * agc);
        float dc = y_sat - dc_x + 0.9965f * dc_y;
        dc_x = y_sat;
        dc_y = dc;
        int32_t samp = (int32_t)(vp_clampf(dc, -1.05f, 1.05f) * 34800.0f);
        out[i] += voice_amp(samp, m, i);
        agc += dagc;
    }

    {
        float blk_ms = blk_sq * inv_n;
        if (!(blk_ms >= 0.0f && blk_ms <= 64.0f)) blk_ms = 0.045f;
        vs->rms_sq = vp_flushf(vs->rms_sq + 0.10f * (blk_ms - vs->rms_sq));
        float rms_est = fm_sqrtf(vs->rms_sq + 1e-6f);
        float tgt = 0.365f / (rms_est > 0.04f ? rms_est : 0.04f);
        vs->agc_tgt = vp_clampf(tgt, 1.00f, 5.40f);
        vs->agc_g = vp_flushf(agc);
    }

    vs->dc_x = vp_flushf(dc_x);
    vs->dc_y = vp_flushf(dc_y);
    ul_vapro_wdf_flush(&vs->wdf);
    vs->pink_b0 = vp_flushf(vs->pink_b0);
    vs->pink_b1 = vp_flushf(vs->pink_b1);
    vs->pink_b2 = vp_flushf(vs->pink_b2);
    vs->sync_next_blep = vp_flushf(vs->sync_next_blep);
}

/* ---------------------------------------------------------------------------
 * GR_VAPRO_PRO UI Cards, Knobs, Graph & ED_CRV op 106 SysEx
 * --------------------------------------------------------------------------- */
static void vp_fmt_signed(char *val, int32_t v)
{
    if (v > 0) {
        char tmp[8];
        fmt_int(tmp, v);
        val[0] = '+';
        str_cpy(val + 1, tmp, 6);
    } else {
        fmt_int(val, v);
    }
}

static int ul_vapro_ui_card(uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    uint8_t mdl = vapro_sync_model(&trk[ti], ti);
    const ul_vapro_cfg_t *cfg = &ul_vapro_cfg[ti];

    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;
    c &= 3u;

    if (c == 0u) {
        *lb = "MODEL";
        str_cpy(val, N_VAPRO_MODEL[mdl], 8);
        *ratio = (int32_t)mdl * 1000 / (VP_FLT_N - 1);
        return 1;
    }
    if ((cfg->sub_pg & 1u) == 0u) {
        if (c == 1u) {
            *lb = "WDFDRV";
            fmt_int(val, cfg->wdf_drive);
            *ratio = (int32_t)cfg->wdf_drive * 1000 / 127;
            return cfg->wdf_drive > 0u;
        }
        if (c == 2u) {
            int32_t b = (int32_t)cfg->wdf_bias - 64;
            *lb = (mdl == VP_FLT_STATE_MRPH) ? "MORPH" : "BIAS";
            vp_fmt_signed(val, b);
            *ratio = (int32_t)cfg->wdf_bias * 1000 / 127;
            return (mdl == VP_FLT_STATE_MRPH) ? 1 : (b != 0);
        }
        *lb = "DRIFT";
        fmt_int(val, cfg->drift);
        *ratio = (int32_t)cfg->drift * 1000 / 127;
        return cfg->drift > 0u;
    } else {
        if (c == 1u) {
            *lb = "BASS";
            fmt_int(val, cfg->bass_comp);
            *ratio = (int32_t)cfg->bass_comp * 1000 / 127;
            return cfg->bass_comp > 0u;
        }
        if (c == 2u) {
            *lb = "SLOPE";
            fmt_int(val, cfg->slope);
            *ratio = (int32_t)cfg->slope * 1000 / 127;
            return (mdl == VP_FLT_OBOTA) || (mdl == VP_FLT_STATE_MRPH);
        }
        *lb = "DRIFT";
        fmt_int(val, cfg->drift);
        *ratio = (int32_t)cfg->drift * 1000 / 127;
        return cfg->drift > 0u;
    }
}

static void ul_vapro_ui_knob(uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_vapro_cfg_t *cfg = &ul_vapro_cfg[ti];
    int32_t dir = s > 0 ? 1 : -1;
    if (!s) return;
    ul_vapro_ensure_defaults();
    c &= 3u;

    if (c == 0u) {
        cfg->flt_model = (uint8_t)((cfg->flt_model + VP_FLT_N + dir) % VP_FLT_N);
        trk[ti].p[P_E7] = (int16_t)cfg->flt_model;
        vp_rt[ti].last_pe7 = (int16_t)cfg->flt_model;
        vp_rt[ti].synced = 1u;
    } else if ((cfg->sub_pg & 1u) == 0u) {
        if (c == 1u)      cfg->wdf_drive = (uint8_t)clamp((int32_t)cfg->wdf_drive + s * 4, 0, 127);
        else if (c == 2u) cfg->wdf_bias  = (uint8_t)clamp((int32_t)cfg->wdf_bias  + s * 4, 0, 127);
        else              cfg->drift     = (uint8_t)clamp((int32_t)cfg->drift     + s * 4, 0, 127);
    } else {
        if (c == 1u)      cfg->bass_comp = (uint8_t)clamp((int32_t)cfg->bass_comp + s * 4, 0, 127);
        else if (c == 2u) cfg->slope     = (uint8_t)clamp((int32_t)cfg->slope     + s * 4, 0, 127);
        else              cfg->drift     = (uint8_t)clamp((int32_t)cfg->drift     + s * 4, 0, 127);
    }
    ul_vapro_dirty = 1u;
}

/* ED_CRV (cmd 99) op 106u handler for VA PRO extended state */
static void vp_syx_push(uint8_t *out, uint32_t max_out, uint32_t *pos, uint32_t v)
{
    if (out && *pos < max_out)
        out[(*pos)++] = (uint8_t)(v & 0x7Fu);
}

static int ul_vapro_sysex(uint32_t op, const uint8_t *d, uint32_t len,
                          uint8_t *out, uint32_t max_out, uint32_t *out_len)
{
    uint32_t sub, ti, pos = 0u;
    ul_vapro_cfg_t *cfg;

    if (op != 106u)
        return 0;
    ul_vapro_ensure_defaults();
    if (len > 0u && d && d[0] == op) {
        d++;
        len--;
    }
    sub = (len >= 1u && d) ? d[0] : 0u;
    ti  = (len >= 2u && d) ? (d[1] % NTRK) : (song.sel % NTRK);
    cfg = &ul_vapro_cfg[ti];

    if (sub == 3u) {
        uint32_t mask = 0u, k;
        for (k = 0; k < NTRK; k++)
            if (ul_vapro_cfg[k].inited) mask |= 1u << k;
        vp_syx_push(out, max_out, &pos, 106u);
        vp_syx_push(out, max_out, &pos, 3u);
        vp_syx_push(out, max_out, &pos, mask);
        for (k = 0; k < NTRK; k++)
            vp_syx_push(out, max_out, &pos, ul_vapro_cfg[k].flt_model % VP_FLT_N);
        if (out_len) *out_len = pos;
        return 1;
    }

    if (sub == 1u && len >= 7u && d) {
        cfg->flt_model = (uint8_t)((d[2] & 127u) % VP_FLT_N);
        cfg->wdf_drive = (uint8_t)clamp((int32_t)(d[3] & 127u), 0, 127);
        cfg->wdf_bias  = (uint8_t)clamp((int32_t)(d[4] & 127u), 0, 127);
        cfg->drift     = (uint8_t)clamp((int32_t)(d[5] & 127u), 0, 127);
        cfg->bass_comp = (uint8_t)clamp((int32_t)(d[6] & 127u), 0, 127);
        if (len >= 8u) cfg->slope  = (uint8_t)clamp((int32_t)(d[7] & 127u), 0, 127);
        if (len >= 9u) cfg->sub_pg = (uint8_t)((d[8] & 127u) ? 1u : 0u);
        cfg->inited = 1u;
        trk[ti].p[P_E7] = (int16_t)cfg->flt_model;
        vp_rt[ti].last_pe7 = (int16_t)cfg->flt_model;
        vp_rt[ti].synced = 1u;
        ul_vapro_dirty = 1u;
    } else if (sub == 2u) {
        cfg->flt_model = (uint8_t)clamp(trk[ti].p[P_E7], 0, VP_FLT_N - 1);
        cfg->wdf_drive = 28u;
        cfg->wdf_bias  = 64u;
        cfg->drift     = 24u;
        cfg->bass_comp = 48u;
        cfg->slope     = 96u;
        cfg->sub_pg    = 0u;
        cfg->inited    = 1u;
        vp_rt[ti].last_pe7 = (int16_t)cfg->flt_model;
        vp_rt[ti].synced = 1u;
        ul_vapro_dirty = 1u;
    } else {
        (void)vapro_sync_model(&trk[ti], ti);
    }

    vp_syx_push(out, max_out, &pos, 106u);
    vp_syx_push(out, max_out, &pos, ti);
    vp_syx_push(out, max_out, &pos, cfg->flt_model % VP_FLT_N);
    vp_syx_push(out, max_out, &pos, cfg->wdf_drive & 127u);
    vp_syx_push(out, max_out, &pos, cfg->wdf_bias  & 127u);
    vp_syx_push(out, max_out, &pos, cfg->drift     & 127u);
    vp_syx_push(out, max_out, &pos, cfg->bass_comp & 127u);
    vp_syx_push(out, max_out, &pos, cfg->slope     & 127u);
    vp_syx_push(out, max_out, &pos, cfg->sub_pg    & 1u);
    vp_syx_push(out, max_out, &pos, (uint32_t)clamp(trk[ti].p[P_E4], 0, 127));
    vp_syx_push(out, max_out, &pos, (uint32_t)clamp(trk[ti].p[P_E5], 0, 127));
    vp_syx_push(out, max_out, &pos, (uint32_t)clamp(trk[ti].p[P_E6], 0, 127));
    if (out_len) *out_len = pos;
    return 1;
}

static int ul_vapro_sysex_emit(uint32_t op, const uint8_t *d, uint32_t len, void (*emit)(uint32_t))
{
    uint8_t buf[32];
    uint32_t n = 0u, i;
    if (!ul_vapro_sysex(op, d, len, buf, sizeof buf, &n))
        return 0;
    if (emit) {
        for (i = 0; i < n; i++)
            emit((uint32_t)buf[i]);
    }
    return 1;
}

#endif /* UNLEASHED_VAPRO_DSP_DONE */

#if defined(T_SURF) && !defined(UNLEASHED_VAPRO_UI_DONE)
#define UNLEASHED_VAPRO_UI_DONE
#ifndef UL_VAPRO_PAGES_IN_PARAMS
#ifndef GR_VAPRO_PRO
#define GR_VAPRO_PRO 250u
#endif
#endif
/* Draws frequency response + nonlinear saturation curve + active WDF topology diagram */
static void ul_vapro_ui_graph(uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    const track_t *t = &trk[ti];
    uint8_t mdl = vapro_sync_model((track_t *)t, ti);
    const ul_vapro_cfg_t *cfg = &ul_vapro_cfg[ti];
    int32_t h = (int32_t)(cv_h ? cv_h : 100u);
    int32_t wide = (h >= 150);
    uint16_t tc = T_TRK(ti);
    int32_t cut_p = clamp(t->p[P_E4], 0, 127);
    int32_t res_p = clamp(t->p[P_E5], 0, 127);
    int32_t drv_p = clamp(t->p[P_E6], 0, 127);
    uint8_t ftype = (uint8_t)clamp(t->p[P_FTYPE], 0, 2);
    (void)c;
    cv_oy = 0;

    cv_text_on(8, 3, &AF_S, "VA PRO WDF", tc, T_SURF);
    cv_text_r(232, 3, &AF_S, N_VAPRO_FULL[mdl], T_ACCENT, T_SURF);

    /* 1. Bode Frequency Response Plot (left pane) */
    {
        int32_t bx = 8, by = 20, bw = 128, bh = wide ? 86 : (h - 46);
        int32_t px = bx + 2, py = by + bh - 6;
        float fc_norm = 0.04f + 0.90f * ((float)cut_p * (1.0f / 127.0f));
        float res01 = (float)res_p * (1.0f / 127.0f);
        cv_rrect(bx, by, bw, bh, 3, T_BG, T_SURF);
        int32_t cut_x = bx + 4 + (cut_p * (bw - 8)) / 127;
        cv_rect(cut_x, by + 3, 1, bh - 6, T_DIM);
        for (i = 0; i <= 32u; i++) {
            float fn = 0.03f + 0.94f * ((float)i * (1.0f / 32.0f));
            float mag = ul_vapro_wdf_mag_eval_ex(mdl, fn, fc_norm, res01, ftype,
                                                 cfg->bass_comp, cfg->slope, cfg->wdf_bias);
            int32_t x = bx + 4 + (int32_t)((i * (uint32_t)(bw - 8)) / 32u);
            int32_t y = by + bh - 5 - (int32_t)(vp_clampf(mag * 0.54f, 0.0f, 1.0f) * (float)(bh - 10));
            if (i > 0u) cv_line(px, py, x, y, tc);
            px = x;
            py = y;
        }
    }

    /* 2. Nonlinear Saturation Transfer Curve (right pane) */
    {
        int32_t sx = 142, sy = 20, sw = 90, sh = wide ? 86 : (h - 46);
        int32_t midx = sx + sw / 2, midy = sy + sh / 2;
        int32_t px = sx + 4, py = midy;
        uint8_t eff_drv = (uint8_t)clamp(drv_p + (int32_t)cfg->wdf_drive / 2, 0, 127);
        cv_rrect(sx, sy, sw, sh, 3, T_BG, T_SURF);
        cv_line(sx + 4, midy, sx + sw - 4, midy, T_DIM);
        cv_line(midx, sy + 4, midx, sy + sh - 4, T_DIM);
        for (i = 0; i <= 24u; i++) {
            float xv = -1.0f + 2.0f * ((float)i * (1.0f / 24.0f));
            float yv = ul_vapro_wdf_transfer_eval(mdl, xv, eff_drv, cfg->wdf_bias);
            int32_t x = sx + 4 + (int32_t)((i * (uint32_t)(sw - 8)) / 24u);
            int32_t y = midy - (int32_t)(vp_clampf(yv, -1.0f, 1.0f) * (float)(sh / 2 - 6));
            if (i > 0u) cv_line(px, py, x, y, T_ACCENT);
            px = x;
            py = y;
        }
    }

    /* 3. Active WDF Topology Diagram */
    {
        static const char *const B1[VP_FLT_N] = {"VCO", "VCO", "VCO", "VCO", "XFMR", "VCO", "VCO", "VCO"};
        static const char *const B2[VP_FLT_N] = {"4xTH", "DIOD", "LP1", "OTA4", "WDF-L", "DLY", "F1-3", "TPT-M"};
        static const char *const B3[VP_FLT_N] = {"RK2", "ZDF", "K35", "POLE", "WDF-C", "COMB", "VOWL", "MRPH"};
        int32_t dy = wide ? 114 : (h - 22);
        int32_t bh = wide ? 24 : 18;
        int32_t ty = dy + (bh - 12) / 2;
        cv_rrect(8, dy, 54, bh, 3, T_BG, T_SURF);
        cv_text_on(16, ty, &AF_S, B1[mdl], T_TEXT, T_BG);
        cv_line(64, dy + bh / 2, 82, dy + bh / 2, T_THEME);
        cv_rrect(84, dy, 64, bh, 3, T_RAISE, T_SURF);
        cv_text_on(94, ty, &AF_S, B2[mdl], T_ACCENT, T_RAISE);
        cv_line(150, dy + bh / 2, 168, dy + bh / 2, T_THEME);
        cv_rrect(170, dy, 62, bh, 3, T_BG, T_SURF);
        cv_text_on(182, ty, &AF_S, B3[mdl], tc, T_BG);
        if (wide)
            cv_text_on(8, h - 16, &AF_S, res_p >= 108 ? "SELF-OSC ACTIVE (WDF LOOP)" : "ZDF / WDF NONLINEAR CIRCUIT",
                       res_p >= 108 ? T_ACCENT : T_DIM, T_SURF);
    }
}
#endif

#ifndef UNLEASHED_ENG_VAPRO_PRESETS_DONE
#define UNLEASHED_ENG_VAPRO_PRESETS_DONE

/* ---------------------------------------------------------------------------
 * 24 Calibrated Open-Source Presets
 * {SHAPE, OSC2, DET/SY, SUB/NZ, CUT, RES, DRIVE, MODEL}, {A,D,S,R}, fenv, mono, FX, PAT
 * --------------------------------------------------------------------------- */
static const preset_t VAPRO_PRESETS[24] = {
    { "VA INIT",   { 64,   0,   8,   0, 108,  16,  16, VP_FLT_LAD   }, {  0,  64, 127,  36 },  0, 0, FX( 6,  0,  0,  0), PAT(4) },
    { "MOOG SUB",  { 62, -12,  12,  48,  46,  38,  44, VP_FLT_LAD   }, {  0,  76, 104,  24 }, 48, 1, FX(12, 18,  0,  0), PAT(2) },
    { "DIODE ACD", { 78,   0,   6,  28,  62,  92,  86, VP_FLT_DIODE }, {  0,  86, 108,  24 }, 54, 1, FX(12, 12, 12,  0), PAT(1) },
    { "MS20 GRT",  { 86, -12,  14,  36,  48,  76,  78, VP_FLT_K35   }, {  0,  76, 102,  26 }, 50, 1, FX(12, 16,  0,  0), PAT(2) },
    { "SH BASS",   { 94,   0,   4,  56,  48,  42,  38, VP_FLT_LAD   }, {  0,  70, 104,  20 }, 52, 1, FX(14, 22,  0,  0), PAT(2) },
    { "ARP MONO",  { 64,  12,  10,  28,  62,  54,  52, VP_FLT_K35   }, {  0,  74, 102,  24 }, 44, 1, FX(12, 16, 14, 18), PAT(3) },
    { "PRO SYNC",  { 64,   7, -34,   0,  96,  32,  40, VP_FLT_LAD   }, {  0,  76, 114,  38 }, 26, 1, FX(14, 22, 26, 28), PAT(4) },
    { "MINI LD",   { 66,   0,  16,  24,  84,  44,  52, VP_FLT_LAD   }, {  2,  74, 114,  36 }, 30, 1, FX(14, 22, 24, 26), PAT(4) },
    { "OB SAW",    { 64,   0,  22,   0,  92,  34,  32, VP_FLT_OBOTA }, {  2,  78, 116,  44 }, 24, 0, FX( 6, 26, 22, 34), PAT(4) },
    { "K35 SCRM",  { 74,   7, -24,  16,  68,  98,  84, VP_FLT_K35   }, {  0,  74, 108,  34 }, 38, 1, FX(14, 14, 20, 22), PAT(4) },
    { "CS BRASS",  { 64,   0,  18,  10,  56,  26,  28, VP_FLT_LP12  }, { 18,  82, 108,  48 }, 40, 0, FX( 4, 24, 18, 38), PAT(5) },
    { "OBX PAD",   {102,   0,  26,  18,  64,  30,  22, VP_FLT_OBOTA }, { 24,  96, 118,  88 }, 24, 0, FX( 6, 34, 26, 52), PAT(5) },
    { "JUNO STR",  { 98,   0,  14,  34,  78,  18,  18, VP_FLT_OBOTA }, { 26,  90, 118,  82 }, 14, 0, FX( 4, 44, 22, 48), PAT(5) },
    { "WARM POL",  { 46,   0,  16,  16,  72,  22,  26, VP_FLT_LP12  }, { 14,  84, 106,  62 }, 22, 0, FX( 6, 28, 24, 42), PAT(6) },
    { "TAPE KEY",  { 36,  12,  12, -12,  84,  28,  54, VP_FLT_LP12  }, {  0,  82,  74,  52 }, 28, 0, FX( 8, 22, 28, 44), PAT(6) },
    { "LADDER5",   { 64,   7,  14,  14,  68,  52,  36, VP_FLT_LAD   }, {  4,  80,  96,  56 }, 36, 0, FX( 8, 24, 26, 40), PAT(6) },
    { "WDF BELL",  { 12,  19, -20, -14, 102,  66,  42, VP_FLT_DIODE }, {  0,  94,  54,  72 }, 24, 0, FX( 8, 18, 32, 54), PAT(7) },
    { "DRIFT PL",  { 72,   0,  24,  24,  86,  32,  56, VP_FLT_LP12  }, {  0,  90,  78,  54 }, 36, 0, FX( 6, 24, 28, 44), PAT(3) },
    { "SELF OSC",  {  0,   0,   4,   0,  54, 116,  24, VP_FLT_LAD   }, {  4,  84, 110,  64 }, 22, 1, FX(14, 24, 34, 52), PAT(7) },
    { "TAURUS B",  { 64, -12,  18,  58,  40,  32,  54, VP_FLT_LAD   }, {  0,  76,  84,  30 }, 46, 1, FX(12, 18,  0, 18), PAT(8) },
    { "SYNC SWP",  { 64,  12, -48,   0,  94,  42,  42, VP_FLT_OBOTA }, {  0,  86,  98,  46 }, 36, 0, FX( 8, 26, 28, 42), PAT(4) },
    { "ACID SQR",  { 92,   0,   4,  32,  56,  96,  78, VP_FLT_DIODE }, {  0,  74,  62,  20 }, 52, 1, FX(14,  0, 14,  0), PAT(1) },
    { "OBX CHRD",  { 64,   7,  20,  12,  80,  28,  26, VP_FLT_OBOTA }, { 10,  84, 102,  58 }, 28, 0, FX( 6, 30, 24, 46), PAT(6) },
    { "SUB PULS",  {106, -12,  10,  48,  66,  38,  48, VP_FLT_LP12  }, {  0,  78,  98,  32 }, 40, 1, FX( 8, 16,  0,  0), PAT(2) },
};

static const engine_t ENG_VAPRO = {
    .name       = "VA PRO",
    .page_title = { "VAPRO OSC", "WDF VCF" },
    .edit = {
        { "SHAPE",  F_PCT,    0, 127,          64, 0,             0 },
        { "OSC2",   F_SEMI, -24,  24,           0, 0,             0 },
        { "DET/SY", F_BIPCT,-64,  63,           8, 0,             0 },
        { "SUB/NZ", F_BIPCT,-64,  63,           0, 0,             0 },
        { "CUT",    F_CUTOFF, 0, 127,          96, 0,             0 },
        { "RES",    F_PCT,    0, 127,          20, 0,             0 },
        { "DRIVE",  F_PCT,    0, 127,          24, 0,             0 },
        { "MODEL",  F_ENUM,   0, VP_FLT_N - 1,  0, N_VAPRO_MODEL, 0 },
    },
    .presets  = VAPRO_PRESETS,
    .npresets = NELEM(VAPRO_PRESETS),
    .knob     = { P_E4, P_E5, P_E6, P_E0 },
    .poly     = 16u,
    .keep     = 0u,
    .note_on  = vapro_note_on,
    .render   = vapro_render,
};

#endif /* UNLEASHED_ENG_VAPRO_PRESETS_DONE */
