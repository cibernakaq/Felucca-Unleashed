/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Ported / Adapted from:
 *   - Mutable Instruments Warps XMOD kernels (MIT License, Emilie Gillet)
 *   - Karplus-Strong physical waveguide + Band-limited PolyBLEP VA / 2-Op FM / Wavetable / Supersaw
 *
 * Lote 04 (v0.21): True Dual-Engine Per-Voice Synthesis across all 49 Felucca Unleashed engines. */
#ifndef UNLEASHED_UL_DUAL_DSP_C
#define UNLEASHED_UL_DUAL_DSP_C

#include "../dsp_float.h"

static inline float du_clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline float fm_tan_pi_approx(float f)
{
    float x = f * 3.14159265f;
    return x + x * x * x * 0.3333333f;
}

static inline uint32_t du_rng_step(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static inline float du_rand_bi(uint32_t *s)
{
    return (float)(int32_t)(du_rng_step(s) >> 1) * (1.0f / 1073741824.0f) - 1.0f;
}

static inline float du_polyblep(float t, float dt)
{
    if (dt <= 1e-5f) return 0.0f;
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

static float du_prism_x1[NTRK][NVOICE], du_prism_F1[NTRK][NVOICE];
static float du_warps_x1[NTRK][NVOICE][3], du_warps_F1[NTRK][NVOICE][3];

static inline float du_nyq_gain(float fh)
{
    if (fh >= 0.48f) return 0.0f;
    if (fh <= 0.42f) return 1.0f;
    return (0.48f - fh) * (1.0f / 0.06f);
}

static void ul_dual_voice_start(uint32_t ti, uint32_t vi, uint32_t note, int retrig)
{
    ti %= NTRK;
    vi %= NVOICE;
    const ul_dual_trk_t *cfg = &ul_dual_cfg[ti];
    ul_dual_voice_t *dv = &ul_dual_v[ti][vi];
    uint32_t k;
    if (cfg->eng == DU_OFF) return;

    if (retrig) {
        memset(dv->ph, 0, sizeof dv->ph);
        for (k = 1u; k < 5u; k++) dv->ph[k] = (float)k * 0.193f;
        dv->blep = 0.0f;
        dv->fb = 0.0f;
        dv->svf_ic1 = dv->svf_ic2 = 0.0f;
        dv->pm_w = 0u;
        memset(ul_dual_pm[ti][vi], 0, sizeof ul_dual_pm[ti][vi]);
        du_prism_x1[ti][vi] = du_prism_F1[ti][vi] = 0.0f;
        du_warps_x1[ti][vi][0] = du_warps_x1[ti][vi][1] = du_warps_x1[ti][vi][2] = 0.0f;
        du_warps_F1[ti][vi][0] = du_warps_F1[ti][vi][1] = du_warps_F1[ti][vi][2] = 0.0f;
    }
    dv->rng = 0x51A79B13u ^ (ti * 0x9E3779B9u) ^ (vi * 0x85EBCA6Bu) ^ (note * 0xC2B2AE35u);

    if (cfg->eng == DU_PLUCK && retrig) {
        /* Filtered white-noise burst shaped smoothly for physical pluck onset */
        float lp = 0.0f;
        float k_lp = 0.25f + 0.70f * ((float)cfg->shape * 0.01f);
        dv->ks_w = 0u;
        for (k = 0u; k < UL_DUAL_KS_LEN; k++) {
            float nz = du_rand_bi(&dv->rng);
            lp += (nz - lp) * k_lp;
            ul_dual_ks[ti][vi][k] = (int16_t)clamp((int32_t)(lp * 28000.0f), -32767, 32767);
        }
    }
}

/* Mutable Instruments Warps Diode nonlinear approximation (MIT, Julian Parker DAFx-11) */
static inline float du_warps_diode(float x)
{
    float sgn = x > 0.0f ? 1.0f : -1.0f;
    float dz = (x < 0.0f ? -x : x) - 0.667f;
    if (dz < 0.0f) dz = 0.0f;
    return 0.043247658f * (dz * dz * 4.0f) * sgn;
}

static inline float du_warps_fold(float a, float b, float param, float *x1, float *F1)
{
    float sum = (a + b + a * b * 0.25f) * (0.65f + param * 3.8f);
    return fm_sinf(sum * 1.5707963f) * (1.0f - 0.2f * param) + fm_tanh_adaa1(sum * 0.7f, x1, F1) * (0.2f * param);
}

static inline float du_warps_xmod(float a, float b, float alg01, float *wx1, float *wF1)
{
    /* Morph smoothly across Warps 4 core algorithms */
    float pos = du_clampf(alg01, 0.0f, 1.0f) * 3.0f;
    uint32_t seg = (uint32_t)pos;
    float frac = pos - (float)seg;
    float x0 = 0.0f, x1 = 0.0f;

    float fold = du_warps_fold(a, b, 0.75f, &wx1[2], &wF1[2]);
    float ring_d = fm_tanh_adaa1((du_warps_diode(b + 2.0f * a) + du_warps_diode(b - 2.0f * a)) * 18.0f, &wx1[0], &wF1[0]);
    float ring_x = fm_tanh_adaa1(a * b * 5.0f, &wx1[1], &wF1[1]);
    float w_cmp = ((b < 0.0f ? -b : b) > (a < 0.0f ? -a : a)) ? b : -a;

    if (seg == 0u)      { x0 = fold; x1 = ring_d; }
    else if (seg == 1u) { x0 = ring_d; x1 = ring_x; }
    else                { x0 = ring_x; x1 = w_cmp; frac = pos - 2.0f; if (frac > 1.0f) frac = 1.0f; }
    return x0 + (x1 - x0) * frac;
}

static float du_render_sample(ul_dual_voice_t *dv, int16_t *ks_buf, uint8_t eng, float freq, float sh01,
                              float *ax1, float *aF1)
{
    float p = dv->ph[0];
    float twopi = 6.28318530718f;
    float out = 0.0f;

    switch (eng) {
    case DU_VA: {
        /* Continuous morph: 0..0.33 Sine->Tri, 0.33..0.66 Tri->Saw, 0.66..1.0 Saw->Narrow PWM */
        float sinw = fm_sinf(p * twopi);
        uint32_t ph_u = (uint32_t)(p * 4294967296.0f);
        uint32_t inc_u = (uint32_t)(freq * 4294967296.0f);
        float triw = (float)ul_osc_tri_blamp(ph_u + 0x40000000u, inc_u) * (1.0f / 32768.0f);
        float saw = (2.0f * p - 1.0f) - du_polyblep(p, freq);
        float pw = 0.5f - (sh01 - 0.66f) * 1.1f;
        if (pw < 0.08f) pw = 0.08f;
        float sqr = (p < pw ? 1.0f : -1.0f) + du_polyblep(p, freq) - du_polyblep(p - pw >= 0.0f ? p - pw : p - pw + 1.0f, freq);
        if (sh01 < 0.333f) {
            float f = sh01 * 3.0f;
            out = sinw + (triw - sinw) * f;
        } else if (sh01 < 0.666f) {
            float f = (sh01 - 0.333f) * 3.0f;
            out = triw + (saw - triw) * f;
        } else {
            float f = (sh01 - 0.666f) * 3.0f;
            out = saw + (sqr - saw) * f;
        }
        p += freq;
        if (p >= 1.0f) p -= 1.0f;
        dv->ph[0] = p;
        return out;
    }

    case DU_WTBL: {
        /* 4-band additive spectral wavetable with Nyquist partial cap across shape 0..1 */
        float g2 = du_nyq_gain(freq * 2.0f), g3 = du_nyq_gain(freq * 3.0f);
        float g4 = du_nyq_gain(freq * 4.0f), g5 = du_nyq_gain(freq * 5.0f);
        float g6 = du_nyq_gain(freq * 6.0f), g7 = du_nyq_gain(freq * 7.0f), g9 = du_nyq_gain(freq * 9.0f);
        float w1 = fm_sinf(p * twopi);
        float w2 = w1 * 0.7f + fm_sinf(p * twopi * 2.0f) * (0.45f * g2) + fm_sinf(p * twopi * 3.0f) * (0.25f * g3);
        float w3 = w1 * 0.5f + fm_sinf(p * twopi * 3.0f) * (0.4f * g3) + fm_sinf(p * twopi * 5.0f) * (0.35f * g5) + fm_sinf(p * twopi * 7.0f) * (0.2f * g7);
        float w4 = fm_sinf(p * twopi * 4.0f) * (0.45f * g4) + fm_sinf(p * twopi * 6.0f) * (0.35f * g6) - fm_sinf(p * twopi * 9.0f) * (0.28f * g9) + w1 * 0.35f;
        float sc = sh01 * 3.0f;
        uint32_t s = sc >= 2.999f ? 2u : (uint32_t)sc;
        float f = sc - (float)s;
        if (s == 0u) out = w1 + (w2 - w1) * f;
        else if (s == 1u) out = w2 + (w3 - w2) * f;
        else out = w3 + (w4 - w3) * f;
        p += freq;
        if (p >= 1.0f) p -= 1.0f;
        dv->ph[0] = p;
        return out * 0.85f;
    }

    case DU_FM2: {
        /* 2-Operator feedback FM: shape sweeps mod ratio (1:1..4:1 harmonic) + index */
        static const float RATIOS[4] = {1.0f, 2.0f, 3.0f, 4.0f};
        uint32_t ri = (uint32_t)(sh01 * 3.99f) & 3u;
        float pm = dv->ph[1];
        float idx = 0.2f + sh01 * 2.8f;
        float mod = fm_sinf((pm + dv->fb * 0.14f) * twopi);
        dv->fb = mod;
        out = fm_sinf((p + mod * idx * 0.25f) * twopi);
        p += freq;
        if (p >= 1.0f) p -= 1.0f;
        pm += freq * RATIOS[ri];
        while (pm >= 1.0f) pm -= 1.0f;
        dv->ph[0] = p;
        dv->ph[1] = pm;
        return out;
    }

    case DU_PLUCK: {
        /* Karplus-Strong circular delay line with fractional read & brightness LP */
        float period = 1.0f / (freq > 0.0011f ? freq : 0.0011f);
        if (period > (float)(UL_DUAL_KS_LEN - 2u)) period = (float)(UL_DUAL_KS_LEN - 2u);
        if (period < 2.0f) period = 2.0f;
        float rpos = (float)dv->ks_w - period;
        while (rpos < 0.0f) rpos += (float)UL_DUAL_KS_LEN;
        uint32_t i1 = (uint32_t)rpos & (UL_DUAL_KS_LEN - 1u);
        uint32_t i0 = (i1 - 1u) & (UL_DUAL_KS_LEN - 1u);
        uint32_t i2 = (i1 + 1u) & (UL_DUAL_KS_LEN - 1u);
        uint32_t i3 = (i1 + 2u) & (UL_DUAL_KS_LEN - 1u);
        float frac = rpos - (float)(uint32_t)rpos;
        int32_t f_q15 = (int32_t)(frac * 32768.0f);
        float y = (float)hermite4_q15(f_q15, ks_buf[i0], ks_buf[i1], ks_buf[i2], ks_buf[i3]) * (1.0f / 32768.0f);
        float damp = 0.965f + 0.032f * sh01;
        float lpf = dv->fb + (y - dv->fb) * (0.25f + 0.65f * sh01);
        dv->fb = lpf * damp;
        ks_buf[dv->ks_w] = (int16_t)clamp((int32_t)(dv->fb * 32767.0f), -32767, 32767);
        dv->ks_w = (uint16_t)((dv->ks_w + 1u) & (UL_DUAL_KS_LEN - 1u));
        return y;
    }

    case DU_PRISM: {
        /* Plaits-style formant/harmonic cluster: phase warped through Chebyshev & harmonic fold */
        float pw_s = fm_sinf(p * twopi);
        float c2 = 2.0f * pw_s * pw_s - 1.0f;
        float c3 = 4.0f * pw_s * pw_s * pw_s - 3.0f * pw_s;
        float harm = (pw_s * (1.0f - 0.5f * sh01) + c2 * (sh01 * 0.65f) + c3 * (sh01 * sh01 * 0.55f));
        out = fm_tanh_adaa1(harm * (1.0f + sh01 * 2.5f), ax1, aF1);
        p += freq;
        if (p >= 1.0f) p -= 1.0f;
        dv->ph[0] = p;
        return out;
    }

    case DU_SAWS: {
        /* 5-voice detuned Supersaw (shape controls spread) */
        static const float DET[5] = {0.0f, -0.0085f, 0.0085f, -0.021f, 0.021f};
        float spr = 0.1f + sh01 * 1.6f;
        float sum = 0.0f;
        uint32_t k;
        for (k = 0u; k < 5u; k++) {
            float fk = freq * (1.0f + DET[k] * spr);
            float pk = dv->ph[k];
            sum += (2.0f * pk - 1.0f) - du_polyblep(pk, fk);
            pk += fk;
            if (pk >= 1.0f) pk -= 1.0f;
            dv->ph[k] = pk;
        }
        return sum * 0.32f;
    }

    case DU_NOISE: {
        /* Tuned SVF resonant noise tracked cleanly by pitch */
        float nz = du_rand_bi(&dv->rng);
        float g = du_clampf(freq * (2.0f + sh01 * 8.0f), 0.02f, 0.8f);
        float k_q = 1.6f - sh01 * 1.45f; /* high resonance as shape approaches 1 */
        float a1 = 1.0f / (1.0f + g * (g + k_q));
        float a2 = g * a1, a3 = g * a2;
        float v3 = nz - dv->svf_ic2;
        float v1 = a1 * dv->svf_ic1 + a2 * v3;
        float v2 = dv->svf_ic2 + a2 * dv->svf_ic1 + a3 * v3;
        dv->svf_ic1 = 2.0f * v1 - dv->svf_ic1;
        dv->svf_ic2 = 2.0f * v2 - dv->svf_ic2;
        return fm_tanhf(v1 * (1.2f + sh01 * 1.8f));
    }

    default:
        return 0.0f;
    }
}

static void ul_dual_process_voice(const track_t *t, const voice_t *v, uint32_t ti, uint32_t vi,
                                  const vmod_t *m, int ownenv, int32_t *a_buf, int32_t *b_mod_out, uint32_t n)
{
    ti %= NTRK;
    vi %= NVOICE;
    const ul_dual_trk_t *cfg = &ul_dual_cfg[ti];
    ul_dual_voice_t *dv = &ul_dual_v[ti][vi];
    if (cfg->eng == DU_OFF || !n) return;

    float base_note = (cfg->flags & DU_F_NOKEY) ? 60.0f : ((float)m->pitch16 * (1.0f / 16.0f));
    float midi_note = base_note + (float)cfg->coarse + ((float)cfg->fine * 0.01f);
    if (midi_note < 12.0f) midi_note = 12.0f;
    if (midi_note > 118.0f) midi_note = 118.0f;
    float freq = 440.0f * fm_exp2f((midi_note - 69.0f) * (1.0f / 12.0f)) * (1.0f / (float)FS);
    if (freq > 0.44f) freq = 0.44f;

    float env_bi = ownenv ? (v->gate ? 1.0f : 0.25f) : ((float)m->envq15 * (1.0f / 32768.0f));
    float sh01 = du_clampf((float)cfg->shape * 0.01f + ((float)cfg->env_amt * 0.01f) * env_bi * 0.6f, 0.0f, 1.0f);
    float mix01 = du_clampf((float)cfg->mix * 0.01f, 0.0f, 1.0f);
    float xmod01 = du_clampf((float)cfg->xmod * 0.01f, 0.0f, 1.0f);
    float norm_scale = (float)VOICE_FS * (1.0f + (float)cfg->trim * 0.01f);
    int16_t *ks = ul_dual_ks[ti][vi];
    int32_t *pm_ring = ul_dual_pm[ti][vi];

    int32_t b_pcm[CTL];
    float b_norm[CTL];
    float max_b = 0.0f;
    uint32_t i;

    for (i = 0u; i < n; i++) {
        int32_t env_a = ownenv ? (v->gate ? (int32_t)v->vel * 258 : mulq15((int32_t)v->vel * 258, m->amp0)) : amp_at(m, i);
        float b = du_render_sample(dv, ks, cfg->eng, freq, sh01, &du_prism_x1[ti][vi], &du_prism_F1[ti][vi]);
        float ab = b < 0.0f ? -b : b;
        if (ab > max_b) max_b = ab;
        b_norm[i] = b;
        float amp_f = (float)env_a * (1.0f / 32768.0f);
        b_pcm[i] = (int32_t)(b * norm_scale * amp_f);
        if (b_mod_out)
            b_mod_out[i] = clamp((int32_t)(b * 32767.0f), -32767, 32767);
    }
    if (vi == (t->m_vi % NVOICE))
        ul_dual_telem[ti] = (int16_t)clamp((int32_t)(max_b * 32767.0f), 0, 32767);

    switch (cfg->topo) {
    case DTOPO_LAYER: {
        float ga = 1.0f - 0.65f * mix01;
        for (i = 0u; i < n; i++)
            a_buf[i] = (int32_t)((float)a_buf[i] * ga + (float)b_pcm[i] * mix01);
        break;
    }

    case DTOPO_FLTFM: {
        /* Modulator already stored in b_mod_out for Twin Filter; if Twin Filter OFF, run integrated SVF LP FM! */
        if (ul_ext.duell[ti].f2_type == 0) {
            float cut_base = du_clampf(220.0f * fm_exp2f((midi_note - 36.0f) * 0.0833333f + 2.5f), 80.0f, 12000.0f);
            for (i = 0u; i < n; i++) {
                float af = (float)a_buf[i] * (1.0f / 32768.0f);
                float fm_f = cut_base * fm_exp2f(b_norm[i] * (xmod01 * 4.0f));
                float g = fm_tan_pi_approx(du_clampf(fm_f / (float)FS, 0.002f, 0.42f));
                float a1 = 1.0f / (1.0f + g * (g + 0.65f));
                float a2 = g * a1, a3 = g * a2;
                float v3 = af - dv->svf_ic2;
                float v1 = a1 * dv->svf_ic1 + a2 * v3;
                float v2 = dv->svf_ic2 + a2 * dv->svf_ic1 + a3 * v3;
                dv->svf_ic1 = 2.0f * v1 - dv->svf_ic1;
                dv->svf_ic2 = 2.0f * v2 - dv->svf_ic2;
                a_buf[i] = (int32_t)(v2 * 32768.0f) + (int32_t)((float)b_pcm[i] * (mix01 * 0.35f));
            }
        } else if (mix01 > 0.01f) {
            for (i = 0u; i < n; i++)
                a_buf[i] += (int32_t)((float)b_pcm[i] * (mix01 * 0.5f));
        }
        break;
    }

    case DTOPO_XFM: {
        /* 44.1 kHz Through-Zero Phase Modulation / Fractional Delay Warp of Engine A driven by Engine B */
        float dep = 0.5f + xmod01 * 13.5f;
        for (i = 0u; i < n; i++) {
            uint32_t w = dv->pm_w & (UL_DUAL_PM_LEN - 1u);
            pm_ring[w] = a_buf[i];
            float dly = 16.0f + b_norm[i] * dep;
            if (dly < 1.0f) dly = 1.0f;
            if (dly > (float)(UL_DUAL_PM_LEN - 3u)) dly = (float)(UL_DUAL_PM_LEN - 3u);
            uint32_t d0 = (uint32_t)dly;
            float frac = dly - (float)d0;
            int32_t f_q15 = (int32_t)(frac * 32768.0f);
            int32_t s0 = pm_ring[(w - d0 + 1u) & (UL_DUAL_PM_LEN - 1u)];
            int32_t s1 = pm_ring[(w - d0) & (UL_DUAL_PM_LEN - 1u)];
            int32_t s2 = pm_ring[(w - d0 - 1u) & (UL_DUAL_PM_LEN - 1u)];
            int32_t s3 = pm_ring[(w - d0 - 2u) & (UL_DUAL_PM_LEN - 1u)];
            int32_t pm_s = hermite4_q15(f_q15, s0, s1, s2, s3);
            a_buf[i] = (int32_t)((float)pm_s * (1.0f - 0.35f * mix01) + (float)b_pcm[i] * mix01);
            dv->pm_w = (uint8_t)((w + 1u) & (UL_DUAL_PM_LEN - 1u));
        }
        break;
    }

    case DTOPO_WARPS: {
        float inv_v = 1.0f / (norm_scale > 1.0f ? norm_scale : 1.0f);
        float wet = 0.25f + 0.75f * mix01;
        for (i = 0u; i < n; i++) {
            float af = du_clampf((float)a_buf[i] * inv_v, -1.5f, 1.5f);
            float bf = b_norm[i];
            float env_a = ownenv ? ((float)(v->gate ? v->vel * 258 : mulq15(v->vel * 258, m->amp0)) * (1.0f / 32768.0f))
                                 : ((float)amp_at(m, i) * (1.0f / 32768.0f));
            float xw = du_warps_xmod(af, bf, xmod01, du_warps_x1[ti][vi], du_warps_F1[ti][vi]);
            int32_t w_pcm = (int32_t)(xw * norm_scale * env_a);
            a_buf[i] += (int32_t)((float)(w_pcm - a_buf[i]) * wet);
        }
        break;
    }

    case DTOPO_VELKEY: {
        float wb;
        if (cfg->xmod < 50u) {
            float piv = 0.15f + ((float)cfg->xmod / 49.0f) * 0.70f;
            float vn = (float)v->vel * (1.0f / 127.0f);
            wb = du_clampf((vn - piv) * 3.0f + 0.5f, 0.0f, 1.0f);
        } else {
            float piv = 36.0f + ((float)(cfg->xmod - 50u) * (48.0f / 50.0f));
            wb = du_clampf(((float)v->note - piv) * 0.20f + 0.5f, 0.0f, 1.0f);
        }
        wb *= (0.4f + 0.6f * mix01);
        float wa = 1.0f - wb;
        for (i = 0u; i < n; i++)
            a_buf[i] = (int32_t)((float)a_buf[i] * wa + (float)b_pcm[i] * wb);
        break;
    }

    default:
        break;
    }
}

#endif /* UNLEASHED_UL_DUAL_DSP_C */
