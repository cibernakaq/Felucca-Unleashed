/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Clean-room physical-modeling Electric Piano & Tuned Mallet engine for Felucca Unleashed:
 *   #58 FRODHES (ENG_FRODHES, ENGI_FRODHES = 58u)
 *   Credits: inspired by and crediting leonardoMirabal/frodhes (GPL-3.0-only)
 *
 * Zero samples, zero heap, zero libm calls (uses dsp_float.h), NaN/denormal guarded:
 *   - 5 Physical Models: MK1 TINE, DYNO, WURLI REED, VIBES, MARIMBA
 *   - Nonlinear Hertzian felt/brass hammer exciter (velocity-dependent contact width)
 *   - Asymmetric 4-mode struck tine/beam complex-phasor modal resonator
 *   - Magnetic/electrostatic pickup nonlinearity + asymmetric bark + DC blocker
 *   - Key-tracked ZDF tone filter + motor tremolo / suitcase stereo autopan
 *
 * Stereo Integration Note:
 *   frodhes_post() outputs Mid (L+R)/2 into out[] and writes Side (L-R)/2 into
 *   frodhes_side[part][CTL] (guarded by frodhes_sd[part]) for fx.c stereo mixing.
 */
#ifndef UNLEASHED_ENG_FRODHES_C
#define UNLEASHED_ENG_FRODHES_C

#include "../dsp_float.h"

#ifndef ENGI_FRODHES
#define ENGI_FRODHES 58u
#endif

#define FRODHES_POLY  16u
#if !defined(__PI32V2__)
#define FRODHES_MODES 10u
#else
#define FRODHES_MODES 4u
#endif

enum {
    FRD_MDL_MK1 = 0,
    FRD_MDL_DYNO,
    FRD_MDL_WURLI,
    FRD_MDL_VIBES,
    FRD_MDL_MARIMBA,
    FRD_MDL_N
};

static const char *const N_FRODHES_MODEL[FRD_MDL_N] = {
    "MK1 TINE", "DYNO", "WURLI", "VIBES", "MARIMBA"
};

typedef struct {
    float ratio[FRODHES_MODES];
    float amp[FRODHES_MODES];
    float decay[FRODHES_MODES];
    float asym;
    float click_lvl;
    float mono_trem;
    float pan_trem;
    float out_gain;
} frodhes_spec_t;

static const frodhes_spec_t FRODHES_SPEC[FRD_MDL_N] = {
#if !defined(__PI32V2__)
    /* 0: MK1 TINE — warm Rhodes fork/tonebar + 10 Euler-Bernoulli cantilever partials */
    { { 1.000f, 2.001f, 3.005f, 4.012f, 6.267f, 7.015f, 11.18f, 15.62f, 17.55f, 22.80f },
      { 0.86f,  0.34f,  0.14f,  0.10f,  0.18f,  0.32f,  0.20f,  0.10f,  0.08f,  0.05f  },
      { 1.00f,  0.42f,  0.22f,  0.14f,  0.085f, 0.065f, 0.028f, 0.016f, 0.011f, 0.007f },
      0.30f, 0.16f, 0.34f, 0.66f, 0.90f },
    /* 1: DYNO — Dyno-My-Piano bright scooped bell & crystal overtones */
    { { 1.000f, 2.002f, 3.010f, 4.085f, 6.280f, 8.320f, 10.65f, 13.85f, 17.58f, 21.90f },
      { 0.76f,  0.40f,  0.16f,  0.44f,  0.20f,  0.34f,  0.18f,  0.12f,  0.09f,  0.06f  },
      { 1.00f,  0.56f,  0.26f,  0.130f, 0.078f, 0.052f, 0.030f, 0.018f, 0.012f, 0.008f },
      0.24f, 0.22f, 0.32f, 0.68f, 0.88f },
    /* 2: WURLI REED — 200A struck steel reed + barky electrostatic pickup */
    { { 1.000f, 2.004f, 2.985f, 4.420f, 5.840f, 7.620f, 9.150f, 12.40f, 16.25f, 20.50f },
      { 0.88f,  0.18f,  0.44f,  0.16f,  0.30f,  0.14f,  0.18f,  0.10f,  0.07f,  0.04f  },
      { 0.86f,  0.48f,  0.36f,  0.14f,  0.075f, 0.042f, 0.026f, 0.015f, 0.010f, 0.006f },
      0.42f, 0.24f, 0.78f, 0.22f, 0.90f },
    /* 3: VIBES — arch-tuned aluminum bar (1:4:10) + mallet impact */
    { { 1.000f, 2.000f, 3.998f, 6.240f, 8.930f, 9.960f, 12.15f, 14.80f, 18.20f, 21.40f },
      { 0.92f,  0.10f,  0.34f,  0.22f,  0.12f,  0.16f,  0.09f,  0.07f,  0.05f,  0.03f  },
      { 1.25f,  0.45f,  0.30f,  0.028f, 0.020f, 0.045f, 0.014f, 0.010f, 0.007f, 0.005f },
      0.06f, 0.12f, 0.76f, 0.24f, 0.92f },
    /* 4: MARIMBA — rosewood bar + woody mallet strike + fast resonance */
    { { 1.000f, 2.758f, 3.988f, 5.420f, 7.120f, 9.450f, 11.80f, 14.20f, 17.50f, 20.80f },
      { 0.96f,  0.26f,  0.32f,  0.20f,  0.12f,  0.09f,  0.06f,  0.05f,  0.03f,  0.02f  },
      { 0.42f,  0.020f, 0.090f, 0.012f, 0.009f, 0.007f, 0.005f, 0.004f, 0.003f, 0.003f },
      0.08f, 0.26f, 0.68f, 0.32f, 1.02f },
#else
    /* 0: MK1 TINE — warm Rhodes fork/tonebar + bell tine transient */
    { { 1.000f, 2.001f, 7.015f, 11.18f }, { 0.86f, 0.34f, 0.42f, 0.24f }, { 1.00f, 0.42f, 0.065f, 0.028f }, 0.30f, 0.16f, 0.34f, 0.66f, 0.92f },
    /* 1: DYNO — Dyno-My-Piano bright scooped bell & crystal overtones */
    { { 1.000f, 2.002f, 4.085f,  8.32f }, { 0.76f, 0.40f, 0.48f, 0.38f }, { 1.00f, 0.56f, 0.130f, 0.052f }, 0.24f, 0.22f, 0.32f, 0.68f, 0.90f },
    /* 2: WURLI REED — 200A struck steel reed + barky electrostatic pickup */
    { { 1.000f, 2.985f, 5.840f,  9.15f }, { 0.88f, 0.46f, 0.32f, 0.20f }, { 0.86f, 0.36f, 0.075f, 0.026f }, 0.42f, 0.24f, 0.78f, 0.22f, 0.92f },
    /* 3: VIBES — arch-tuned aluminum bar (1:4:10) + mallet impact */
    { { 1.000f, 3.998f, 9.960f,  6.24f }, { 0.92f, 0.34f, 0.18f, 0.24f }, { 1.25f, 0.30f, 0.045f, 0.012f }, 0.06f, 0.12f, 0.76f, 0.24f, 0.94f },
    /* 4: MARIMBA — rosewood bar + woody mallet strike + fast resonance */
    { { 1.000f, 3.988f, 2.758f,  5.42f }, { 0.96f, 0.32f, 0.28f, 0.22f }, { 0.42f, 0.09f, 0.018f, 0.008f }, 0.08f, 0.26f, 0.68f, 0.32f, 1.05f },
#endif
};

typedef struct {
    float    re[FRODHES_MODES];
    float    im[FRODHES_MODES];
    float    cs[FRODHES_MODES];
    float    sn[FRODHES_MODES];
    float    rad[FRODHES_MODES];
    float    mgain[FRODHES_MODES];
    float    ham_pos;
    float    ham_step;
    float    ham_amp;
    float    ham_click;
    float    svf_s1, svf_s2;
    float    dc_x, dc_y;
    float    adaa_pk_x1, adaa_pk_F1;
    float    adaa_out_x1, adaa_out_F1;
    float    sum_prev;
#if !defined(__PI32V2__)
    dsp_hiir_2x_t hiir;
    fm_adaa2_t adaa2_pk;
    fm_adaa2_t adaa2_out;
#endif
    uint32_t rng;
    uint8_t  model;
    uint8_t  inited;
} frodhes_vst_t;

typedef struct {
    frodhes_vst_t v[FRODHES_POLY];
    uint32_t trem_ph;
    float    trem_lfo_prev;
    float    trem_lfo_cur;
    uint8_t  inited;
} frodhes_mem_t;

#ifdef ENG_MEM_FITS
ENG_MEM_FITS("FRODHES", sizeof(frodhes_mem_t));
#else
_Static_assert(sizeof(frodhes_mem_t) <= 34816u, "FRODHES state over ENG_MEM_PART");
#endif

static int32_t frodhes_side[NPART][CTL];
static uint8_t frodhes_sd[NPART];

static inline float frodhes_clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline float frodhes_flushf(float x)
{
    if (!(x >= -16.0f && x <= 16.0f))
        return 0.0f;
    return fm_flush(x);
}

static inline uint32_t frodhes_rng(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x46524F44u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static inline float frodhes_tanhf(float x)
{
    if (x >= 3.0f) return 1.0f;
    if (x <= -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static void frodhes_setup_modes(frodhes_vst_t *vs, uint32_t model, float f0_hz, float hard01, float bell01, float dec01)
{
    const frodhes_spec_t *sp = &FRODHES_SPEC[model % FRD_MDL_N];
    /* Key-tracked modal decay time: lower notes ring longer, upper notes decay faster */
    float key_scale = frodhes_clampf(261.63f / (f0_hz > 25.0f ? f0_hz : 25.0f), 0.25f, 2.2f);
    float key_pow   = fm_sqrtf(key_scale);
    float base_tau  = (0.28f + 4.40f * dec01 * dec01) * key_pow;
    float inv_fs    = 1.0f / (float)FS;
    uint32_t k;

    for (k = 0; k < FRODHES_MODES; k++) {
        float fk = f0_hz * sp->ratio[k];
        float nyq = (float)FS * 0.44f;
        float nyq_atten = 1.0f;
        if (fk > (float)FS * 0.36f)
            nyq_atten = frodhes_clampf((nyq - fk) / ((float)FS * 0.08f), 0.0f, 1.0f);
        if (fk > nyq)
            fk = nyq;
        float w = FM_TWO_PI * fk * inv_fs;
        vs->cs[k] = fm_cosf(w);
        vs->sn[k] = fm_sinf(w);

        float tau = base_tau * sp->decay[k];
        if (k >= 2u)
            tau *= (0.75f + 0.55f * bell01);
        if (tau < 0.004f) tau = 0.004f;
        vs->rad[k] = fm_expf(-inv_fs / tau);

        float g = sp->amp[k];
        if (k == 1u)
            g *= (0.70f + 0.65f * bell01);
        else if (k >= 2u)
            g *= (0.20f + 1.55f * bell01) * (0.55f + 0.85f * hard01);
        vs->mgain[k] = g * nyq_atten;
    }
}

static void frodhes_note_on(track_t *t, voice_t *v)
{
    uint32_t p_idx = (uint32_t)(t - trk) % NPART;
    uint32_t vi = (uint32_t)(v - t->v);
    frodhes_mem_t *fm = (frodhes_mem_t *)ENG_MEM(p_idx);
    frodhes_vst_t *vs;
    uint32_t model = (uint32_t)clamp(t->p[P_E0], 0, FRD_MDL_N - 1);
    float hard01   = (float)clamp(t->p[P_E1], 0, 127) * (1.0f / 127.0f);
    float bell01   = (float)clamp(t->p[P_E2], 0, 127) * (1.0f / 127.0f);
    float dec01    = (float)clamp(t->p[P_E3], 0, 127) * (1.0f / 127.0f);
    float vel01    = frodhes_clampf((float)v->vel * (1.0f / 127.0f), 0.08f, 1.0f);
    float f0_hz;
    uint32_t k;

    if (vi >= FRODHES_POLY)
        return;
    vs = &fm->v[vi];

    /* Preserve residual modal ring on retrigger for natural piano repeat, clear filter/hammer */
    if (!vs->inited || vs->model != (uint8_t)model) {
        memset(vs, 0, sizeof *vs);
        vs->inited = 1u;
#if !defined(__PI32V2__)
        dsp_hiir_2x_init(&vs->hiir);
        fm_adaa2_init(&vs->adaa2_pk);
        fm_adaa2_init(&vs->adaa2_out);
#endif
    } else {
        for (k = 0; k < FRODHES_MODES; k++) {
            vs->re[k] *= 0.35f;
            vs->im[k] *= 0.35f;
        }
    }
    vs->model = (uint8_t)model;
    vs->rng = (v->age * 2654435761u) ^ ((p_idx + 1u) * 0x9E3779B9u) ^ ((vi + 1u) * 0x85EBCA6Bu) ^ 0x46524401u;
    if (!vs->rng) vs->rng = 0x46524401u;

    /* Pitch in Hz from MIDI note (note 69 = A4 = 440 Hz) */
    f0_hz = 440.0f * fm_exp2f(((float)v->pitch16 * (1.0f / 16.0f) - 69.0f) * (1.0f / 12.0f));
    frodhes_setup_modes(vs, model, f0_hz, hard01, bell01, dec01);

    /* Nonlinear Hertzian hammer contact duration: harder/louder strike = shorter, brighter pulse */
    {
        float contact_ms = (3.8f - 2.4f * hard01) * (1.0f - 0.35f * vel01);
        if (model == FRD_MDL_MARIMBA)
            contact_ms *= 0.72f;
        else if (model == FRD_MDL_DYNO)
            contact_ms *= 0.82f;
        if (contact_ms < 0.45f) contact_ms = 0.45f;
        float contact_smp = contact_ms * 0.001f * (float)FS;
        vs->ham_pos   = 0.0f;
        vs->ham_step  = 1.0f / contact_smp;
        vs->ham_amp   = fm_powf(vel01, 1.15f) * (0.85f + 0.50f * hard01);
        vs->ham_click = FRODHES_SPEC[model].click_lvl * (0.35f + 0.90f * hard01) * vel01;
    }
}

static void frodhes_block(track_t *t)
{
    uint32_t p_idx = (uint32_t)(t - trk) % NPART;
    frodhes_mem_t *fm = (frodhes_mem_t *)ENG_MEM(p_idx);
    float rate01 = (float)clamp(t->p[P_E4], 0, 127) * (1.0f / 127.0f);
    float hz = 0.40f + 11.10f * rate01 * rate01;
    uint32_t inc = (uint32_t)(hz * ((float)CTL / (float)FS) * 4294967296.0f);

    if (!fm->inited) {
        fm->trem_ph = 0u;
        fm->trem_lfo_prev = 0.0f;
        fm->trem_lfo_cur = 0.0f;
        fm->inited = 1u;
    }
    fm->trem_lfo_prev = fm->trem_lfo_cur;
    fm->trem_ph += inc;
    fm->trem_lfo_cur = fm_sin_turns((float)fm->trem_ph * (1.0f / 4294967296.0f));
}

static void frodhes_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t p_idx = (uint32_t)(t - trk) % NPART;
    uint32_t vi = (uint32_t)(v - t->v);
    frodhes_mem_t *fm = (frodhes_mem_t *)ENG_MEM(p_idx);
    frodhes_vst_t *vs;
    const int16_t *p = t->p;

    if (vi >= FRODHES_POLY || n == 0u || n > CTL)
        return;
    vs = &fm->v[vi];

    uint32_t model = (uint32_t)clamp(p[P_E0], 0, FRD_MDL_N - 1);
    const frodhes_spec_t *sp = &FRODHES_SPEC[model];
    float hard01 = (float)clamp(p[P_E1], 0, 127) * (1.0f / 127.0f);
    float bell01 = (float)clamp(p[P_E2], 0, 127) * (1.0f / 127.0f);
    float dec01  = (float)clamp(p[P_E3], 0, 127) * (1.0f / 127.0f);
    float tone_p = frodhes_clampf((float)p[P_E6] + (float)m->cutoff * (1.0f / 256.0f), 0.0f, 127.0f);
    float drv01  = frodhes_clampf(((float)p[P_E7] + (float)(m->shape - (64 << 8)) * (1.0f / 256.0f)) * (1.0f / 127.0f), 0.0f, 1.0f);

    /* Update modal rotation & decay per block so pitch bend, LFO vibrato & live pots track smoothly */
    {
        uint32_t base_inc = m->inc ? m->inc : 1u;
        float f0_hz = ((float)base_inc * (1.0f / 4294967296.0f)) * (float)FS;
        frodhes_setup_modes(vs, model, f0_hz, hard01, bell01, dec01);
    }

    /* Key-tracked ZDF 2-pole tone filter */
    float tone01 = tone_p * (1.0f / 127.0f);
    float fc_hz = 220.0f * fm_exp2f(tone01 * 6.2f);
    if (fc_hz > (float)FS * 0.42f) fc_hz = (float)FS * 0.42f;
    float g_svf = fm_tanf(FM_PI * fc_hz / (float)FS);
    float k_svf = (model == FRD_MDL_WURLI) ? 1.35f : 1.72f;
    float a1_svf = 1.0f / (1.0f + g_svf * (g_svf + k_svf));
    float a2_svf = g_svf * a1_svf;
    float a3_svf = g_svf * a2_svf;

    float pickup_drv = 1.05f + 2.85f * drv01;
    float asym_bias  = sp->asym * (0.45f + 0.85f * drv01);
    float drv_comp   = 1.0f / (1.0f + 0.55f * drv01);

    float svf_s1 = vs->svf_s1, svf_s2 = vs->svf_s2;
    float dc_x = vs->dc_x, dc_y = vs->dc_y;
    uint32_t i, k;

    for (i = 0; i < n; i++) {
        /* 1. Nonlinear felt/brass hammer exciter pulse */
        float ex = 0.0f;
        if (vs->ham_pos < 1.0f) {
            float u = vs->ham_pos;
            float s = fm_sin_pi(u * FM_PI);
            float pulse = s * s;
            float wn = ((int32_t)(frodhes_rng(&vs->rng) >> 16) - 32768) * (1.0f / 32768.0f);
            float mallet = wn * vs->ham_click * (1.0f - u);
            ex = pulse * vs->ham_amp * 0.14f + mallet * 0.045f;
            vs->ham_pos += vs->ham_step;
        }

        /* 2. Asymmetric struck tine/beam 4-mode damped complex-phasor resonator */
        float sum = 0.0f;
        for (k = 0; k < FRODHES_MODES; k++) {
            float ex_k = ex * (k >= 2u ? (0.55f + 0.80f * hard01) : 1.0f);
            float re_n = vs->rad[k] * (vs->cs[k] * vs->re[k] - vs->sn[k] * vs->im[k]) + ex_k;
            float im_n = vs->rad[k] * (vs->sn[k] * vs->re[k] + vs->cs[k] * vs->im[k]);
            vs->re[k] = re_n;
            vs->im[k] = im_n;
            sum += re_n * vs->mgain[k];
        }

        /* 3. Asymmetric tine displacement & magnetic/electrostatic pickup nonlinearity */
#if !defined(__PI32V2__)
        float sum_mid = 0.5f * (vs->sum_prev + sum);
        vs->sum_prev = sum;
        float asym0 = sum_mid + asym_bias * (sum_mid * sum_mid);
        float asym1 = sum     + asym_bias * (sum     * sum);
        float p0 = fm_tanh_adaa2(asym0 * pickup_drv, &vs->adaa2_pk) * drv_comp;
        float p1 = fm_tanh_adaa2(asym1 * pickup_drv, &vs->adaa2_pk) * drv_comp;
        float picked = dsp_hiir_2x_down(&vs->hiir, p0, p1);
#else
        float asym_sig = sum + asym_bias * (sum * sum);
        float picked = fm_tanh_adaa1(asym_sig * pickup_drv, &vs->adaa_pk_x1, &vs->adaa_pk_F1) * drv_comp;
#endif

        /* 4. Tone SVF (lowpass + gentle midrange presence on Wurli/Dyno) */
        float v3 = picked - svf_s2;
        float v1 = a1_svf * svf_s1 + a2_svf * v3;
        float v2 = svf_s2 + a2_svf * svf_s1 + a3_svf * v3;
        svf_s1 = 2.0f * v1 - svf_s1;
        svf_s2 = 2.0f * v2 - svf_s2;
        float filtered = v2 + ((model == FRD_MDL_WURLI || model == FRD_MDL_DYNO) ? 0.16f * v1 : 0.0f);

        /* 5. Clean DC blocker + final soft limiter */
        float dc = filtered - dc_x + 0.9965f * dc_y;
        dc_x = filtered;
        dc_y = dc;
#if !defined(__PI32V2__)
        float y = fm_tanh_adaa2(dc * sp->out_gain, &vs->adaa2_out);
#else
        float y = fm_tanh_adaa1(dc * sp->out_gain, &vs->adaa_out_x1, &vs->adaa_out_F1);
#endif
        int32_t samp = (int32_t)(y * 32100.0f);
        out[i] += voice_amp(samp, m, i);
    }

    for (k = 0; k < FRODHES_MODES; k++) {
        vs->re[k] = frodhes_flushf(vs->re[k]);
        vs->im[k] = frodhes_flushf(vs->im[k]);
    }
    vs->svf_s1 = frodhes_flushf(svf_s1);
    vs->svf_s2 = frodhes_flushf(svf_s2);
    vs->dc_x   = frodhes_flushf(dc_x);
    vs->dc_y   = frodhes_flushf(dc_y);
}

static uint32_t frodhes_post(track_t *t, int32_t *out, uint32_t n)
{
    uint32_t p_idx = (uint32_t)(t - trk) % NPART;
    frodhes_mem_t *fm = (frodhes_mem_t *)ENG_MEM(p_idx);
    uint32_t model = (uint32_t)clamp(t->p[P_E0], 0, FRD_MDL_N - 1);
    const frodhes_spec_t *sp = &FRODHES_SPEC[model];
    float dep01 = (float)clamp(t->p[P_E5], 0, 127) * (1.0f / 127.0f);
    uint32_t i;
    int any = 0;

    frodhes_sd[p_idx] = 0u;
    if (n == 0u || n > CTL || dep01 <= 0.004f)
        return 0u;

    for (i = 0; i < n; i++) {
        if (out[i] != 0) {
            any = 1;
            break;
        }
    }
    if (!any)
        return 0u;

    float lfo0 = fm->trem_lfo_prev;
    float d_lfo = (fm->trem_lfo_cur - lfo0) / (float)n;
    float mono_d = dep01 * sp->mono_trem * 0.55f;
    float pan_d  = dep01 * sp->pan_trem  * 0.85f;

    for (i = 0; i < n; i++) {
        float lfo = lfo0 + d_lfo * (float)i;
        float x = (float)out[i];
        /* Mono AM tremolo component (0.45..1.0) + Stereo autopan side component */
        float am = 1.0f - mono_d * (0.5f * (1.0f - lfo));
        float mid = x * am;
        float side = x * (pan_d * lfo * 0.65f);
        out[i] = (int32_t)mid;
        frodhes_side[p_idx][i] = (int32_t)side;
    }
    frodhes_sd[p_idx] = 1u;
    return 0u;
}

/* ---------------------------------------------------------------------------
 * 24 Curated Showcase Presets (MK1 TINE, DYNO, WURLI, VIBES, MARIMBA)
 * {MODEL, HARD, BELL, DECAY, TRM RT, TRM DP, TONE, DRIVE}, {A,D,S,R}, fenv, mono, FX, PAT
 * --------------------------------------------------------------------------- */
static const preset_t FRODHES_PRESETS[24] = {
    { "SUITCASE", { FRD_MDL_MK1,     62, 58, 78, 42, 48,  86, 26 }, { 0,  94,  92, 52 }, 16, 0, FX(0, 22, 18, 38), PAT(6) },
    { "MK1 BARK", { FRD_MDL_MK1,     96, 74, 68, 36, 20,  94, 78 }, { 0,  88,  84, 44 }, 22, 0, FX(8, 12, 14, 28), PAT(6) },
    { "RHODE LO", { FRD_MDL_MK1,     42, 36, 86, 28, 34,  66, 18 }, { 0,  98,  98, 58 }, 10, 0, FX(0, 28, 22, 46), PAT(5) },
    { "NEOSOUL",  { FRD_MDL_MK1,     54, 64, 82, 46, 62,  82, 32 }, { 0,  92,  94, 54 }, 14, 0, FX(0, 32, 24, 42), PAT(6) },
    { "BELL TNE", { FRD_MDL_MK1,     82, 96, 74, 52, 28, 108, 22 }, { 0,  90,  80, 50 }, 18, 0, FX(0, 24, 28, 44), PAT(7) },

    { "DYNO 80S", { FRD_MDL_DYNO,    84, 88, 76, 48, 44, 114, 24 }, { 0,  92,  88, 52 }, 18, 0, FX(0, 44, 24, 48), PAT(6) },
    { "CHOR EP",  { FRD_MDL_DYNO,    68, 76, 84, 38, 54, 102, 18 }, { 0,  96,  94, 58 }, 14, 0, FX(0, 52, 26, 52), PAT(5) },
    { "GLASS DY", { FRD_MDL_DYNO,   102,108, 72, 58, 30, 120, 30 }, { 0,  88,  76, 48 }, 20, 0, FX(0, 36, 32, 50), PAT(7) },
    { "VELVET D", { FRD_MDL_DYNO,    48, 60, 88, 32, 42,  84, 16 }, { 0,  96,  96, 60 }, 12, 0, FX(0, 30, 22, 46), PAT(5) },
    { "STUDIO 5", { FRD_MDL_DYNO,    76, 72, 74, 44, 36, 106, 42 }, { 0,  90,  86, 48 }, 18, 0, FX(0, 28, 20, 38), PAT(6) },

    { "WURLI200", { FRD_MDL_WURLI,   74, 62, 66, 58, 52,  92, 46 }, { 0,  84,  84, 40 }, 20, 0, FX(0, 16, 14, 30), PAT(6) },
    { "SUPRTRMP", { FRD_MDL_WURLI,   98, 78, 64, 64, 60, 104, 82 }, { 0,  82,  82, 38 }, 24, 0, FX(10, 8, 12, 24), PAT(6) },
    { "REED GRT", { FRD_MDL_WURLI,   88, 68, 60, 50, 32,  88, 96 }, { 0,  80,  78, 36 }, 26, 0, FX(14, 0, 10, 22), PAT(4) },
    { "WARM WRL", { FRD_MDL_WURLI,   50, 44, 72, 48, 44,  76, 28 }, { 0,  88,  90, 44 }, 14, 0, FX(0, 22, 18, 36), PAT(5) },
    { "SOUL RED", { FRD_MDL_WURLI,   72, 58, 68, 70, 68,  96, 58 }, { 0,  84,  86, 42 }, 20, 0, FX(4, 18, 16, 32), PAT(6) },

    { "JAZZ VIB", { FRD_MDL_VIBES,   58, 62, 92, 38, 64,  96,  8 }, { 0, 102,  88, 68 }, 10, 0, FX(0, 14, 24, 52), PAT(7) },
    { "SLOW VIB", { FRD_MDL_VIBES,   46, 54,104, 24, 72,  88,  6 }, { 0, 106,  94, 76 },  8, 0, FX(0, 18, 30, 60), PAT(5) },
    { "MOTOR VB", { FRD_MDL_VIBES,   72, 74, 96, 62, 84, 106, 12 }, { 0, 100,  86, 66 }, 12, 0, FX(0, 16, 26, 50), PAT(7) },
    { "CRYST VB", { FRD_MDL_VIBES,   92, 92, 98, 46, 48, 118, 10 }, { 0, 104,  84, 70 }, 14, 0, FX(0, 22, 34, 58), PAT(7) },

    { "ROSE MAR", { FRD_MDL_MARIMBA, 64, 56, 52,  0,  0,  86, 10 }, { 0,  76,  64, 42 }, 16, 0, FX(0,  8, 18, 36), PAT(3) },
    { "WOOD MAR", { FRD_MDL_MARIMBA, 48, 42, 46,  0,  0,  72,  8 }, { 0,  72,  58, 38 }, 12, 0, FX(0,  6, 16, 32), PAT(3) },
    { "BALAFON",  { FRD_MDL_MARIMBA, 88, 82, 58, 34, 24, 102, 22 }, { 0,  78,  62, 44 }, 20, 0, FX(0, 12, 22, 38), PAT(3) },
    { "DARK MAR", { FRD_MDL_MARIMBA, 36, 34, 62, 20, 28,  60, 14 }, { 0,  82,  70, 48 }, 10, 0, FX(0, 18, 28, 48), PAT(3) },
    { "DREAM EP", { FRD_MDL_MK1,     66, 82, 96, 34, 78,  92, 34 }, { 2, 100,  96, 72 }, 16, 0, FX(0, 46, 36, 62), PAT(5) },
};

static const engine_t ENG_FRODHES = {
    .name       = "FRODHES",
    .page_title = { "TINE MDL", "PICKUP" },
    .edit = {
        { "MODEL",  F_ENUM,   0, FRD_MDL_N - 1,  0, N_FRODHES_MODEL, 0 },
        { "HARD",   F_PCT,    0, 127,           64, 0,               0 },
        { "BELL",   F_PCT,    0, 127,           56, 0,               0 },
        { "DECAY",  F_PCT,    0, 127,           74, 0,               0 },
        { "TRM RT", F_LFOHZ,  0, 127,           44, 0,               0 },
        { "TRM DP", F_PCT,    0, 127,           42, 0,               0 },
        { "TONE",   F_CUTOFF, 0, 127,           92, 0,               0 },
        { "DRIVE",  F_PCT,    0, 127,           26, 0,               0 },
    },
    .presets  = FRODHES_PRESETS,
    .npresets = NELEM(FRODHES_PRESETS),
    .knob     = { P_E0, P_E1, P_E5, P_E6 },
    .poly     = FRODHES_POLY,
    .mem      = (uint16_t)sizeof(frodhes_mem_t),
    .keep     = 0u,
    .note_on  = frodhes_note_on,
    .render   = frodhes_render,
    .block    = frodhes_block,
    .post     = frodhes_post,
};

#endif /* UNLEASHED_ENG_FRODHES_C */
