/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * VA PRO Wave Digital Filter (WDF) & Nonlinear Differential-Equation Filter Suite
 * Cleanly adapted under GPL-3.0-only from:
 *   - Surge Synth Team sst-filters (DiodeLadder.h, VintageLadders.h, K35Filter.h, OBXDFilter.h)
 *   - Fettweis Wave Digital Filter (WDF) series/parallel scattering & nonlinear diode/core theory
 *
 * Zero heap allocations, zero libm calls (uses dsp_float.h), NaN/denormal safe.
 */
#ifndef UNLEASHED_UL_VAPRO_WDF_H
#define UNLEASHED_UL_VAPRO_WDF_H

#include "../dsp_float.h"

enum {
    VP_FLT_LAD = 0,  /* 0: WDF-LAD  - 4-stage RK2 nonlinear transistor ladder */
    VP_FLT_DIODE,    /* 1: DIODE    - WDF/ZDF 4-stage diode ladder (acid/EMS) */
    VP_FLT_K35,      /* 2: K35-SK   - WDF Sallen-Key Korg MS-20 K35 diode clipper */
    VP_FLT_OBOTA,    /* 3: OB-OTA   - 2p/4p OTA SVF (OB-Xd multi-pole/slope morph) */
    VP_FLT_LP12,     /* 4: WDF-LP12 - Fettweis WDF 2-pole LC/RC + transformer hysteresis */
    VP_FLT_COMB,       /* 5: COMB     - Odin 2 damped interpolated resonator comb filter */
    VP_FLT_FORMNT,     /* 6: FORMNT   - Odin 2 3-band parallel vocal formant filter (A-E-I-O-U) */
    VP_FLT_STATE_MRPH, /* 7: ST-MRPH  - Clean-room 2p/4p TPT SVF (LP -> BP -> HP -> NOTCH morph) */
    VP_FLT_N
};

typedef struct {
    float    s[4];       /* Integrator / WDF reactive port states */
    float    fb[4];      /* Inter-stage feedback / hysteresis / previous-input state */
    float    dc_x;       /* DC blocker input memory */
    float    dc_y;       /* DC blocker output memory */
    float    adaa_x1[3]; /* ADAA1 previous input memory */
    float    adaa_F1[3]; /* ADAA1 previous antiderivative memory */
    float    comb[256];  /* Safe bounded 256-sample COMB delay ring buffer */
    uint16_t comb_pos;   /* Ring buffer write cursor (0..255) */
} ul_vapro_wdf_state_t;

typedef struct {
    uint8_t model;
    uint8_t ftype;   /* 0 = LP, 1 = BP, 2 = HP */
    float   fc_hz;
    float   g;       /* prewarped bilinear tan(pi*fc/fs) */
    float   G;       /* g / (1 + g) */
    float   wc_os;   /* 4x oversampled RK2 step coefficient for WDF-LAD */
    float   res_k;   /* topology-specific resonance factor */
    float   drive;   /* nonlinear stage drive (1.0 .. ~5.0) */
    float   bias;    /* asymmetric bias offset (-0.50 .. +0.50) */
    float   bass;    /* bass compensation factor (0.0 .. 1.0) */
    float   slope;   /* pole/slope morph (0.0 .. 1.0) */
    /* Diode ladder precomputed ZDF coefficients */
    float   dl_G1, dl_G2, dl_G3, dl_G4;
    float   dl_gamma;
    float   dl_b1, dl_b2, dl_b3, dl_b4;
    float   dl_g1, dl_g2, dl_g3;
    /* K35 precomputed ZDF coefficients */
    float   k35_lb, k35_hb, k35_alpha;
    /* OB-OTA precomputed damping constants */
    float   ob_rcor, ob_rcor_inv;
    /* WDF-LP12 series loop impedance reciprocal */
    float   wdf_inv_rsum, wdf_rl, wdf_rc, wdf_rd;
    /* COMB resonator coefficients */
    float   comb_delay, comb_damp, comb_fb;
    /* FORMNT 3-band parallel vocal SVF coefficients */
    float   fmt_a1[3], fmt_a2[3], fmt_a3[3];
    float   fmt_k[3], fmt_amp[3];
    float   fmt_morph;
    /* STATE-MRPH 2p/4p TPT SVF coefficients */
    float   sm_a1[2], sm_a2[2], sm_a3[2];
    float   sm_k[2];
    float   sm_wlp, sm_wbp, sm_whp;
    float   sm_morph;
} ul_vapro_wdf_coef_t;

static inline float vp_clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

/* Flush NaN, Inf, runaway values, and subnormal/denormal numbers to exact 0.0f */
static inline float vp_flushf(float x)
{
    if (!(x >= -24.0f && x <= 24.0f))
        return 0.0f;
    return fm_flush(x);
}

/* Smooth C1 Pade tanh approximant: exact slope 1 at 0, saturates cleanly to +-1 at |x| >= 3 */
static inline float vp_tanhf(float x)
{
    if (x >= 3.0f)  return 1.0f;
    if (x <= -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* Zero-DC, unit-small-signal-gain asymmetric diode/transformer saturation:
 * f(0) = 0, f'(0) = 1 (preserves filter Q / self-oscillation threshold across bias sweeps) */
static inline float vp_asym_tanh(float x, float bias)
{
    if (bias > -1e-4f && bias < 1e-4f)
        return vp_tanhf(x);
    float b = vp_clampf(bias, -0.55f, 0.55f);
    float tb = vp_tanhf(b);
    float d0 = 1.0f - tb * tb;
    if (d0 < 0.25f) d0 = 0.25f;
    return (vp_tanhf(x + b) - tb) / d0;
}

/* Fast rational atan(x) for OTA transconductance saturation (OBXDFilter.h) */
static inline float vp_atanf(float x)
{
    float ax = x < 0.0f ? -x : x;
    if (ax > 4.0f) return x > 0.0f ? 1.3258f : -1.3258f;
    return x / (1.0f + 0.28125f * x * x);
}

static inline float vp_cutq8_to_hz(int32_t cut_q8, float fs)
{
    float c = vp_clampf((float)cut_q8 * (1.0f / 256.0f), 0.0f, 127.0f);
    float hz = 20.0f * fm_exp2f(c * (9.85f / 127.0f));
    return vp_clampf(hz, 16.0f, fs * 0.42f);
}

static inline void ul_vapro_wdf_reset(ul_vapro_wdf_state_t *st)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        st->s[i] = 0.0f;
        st->fb[i] = 0.0f;
    }
    st->dc_x = 0.0f;
    st->dc_y = 0.0f;
    for (i = 0; i < 3u; i++) {
        st->adaa_x1[i] = 0.0f;
        st->adaa_F1[i] = 0.0f;
    }
    st->comb_pos = 0u;
    for (i = 0; i < 256u; i++)
        st->comb[i] = 0.0f;
}

static inline void ul_vapro_wdf_flush(ul_vapro_wdf_state_t *st)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        st->s[i] = vp_flushf(st->s[i]);
        st->fb[i] = vp_flushf(st->fb[i]);
    }
    st->dc_x = vp_flushf(st->dc_x);
    st->dc_y = vp_flushf(st->dc_y);
    for (i = 0; i < 3u; i++) {
        st->adaa_x1[i] = vp_flushf(st->adaa_x1[i]);
        st->adaa_F1[i] = vp_flushf(st->adaa_F1[i]);
    }
}

static void ul_vapro_wdf_setup(ul_vapro_wdf_coef_t *c, uint8_t model, uint8_t ftype,
                               int32_t cut_q8, float res01, float drv01,
                               float bias_bi, float bass01, float slope01, float fs)
{
    float fc = vp_cutq8_to_hz(cut_q8, fs);
    float r = vp_clampf(res01, 0.0f, 1.0f);
    float d = vp_clampf(drv01, 0.0f, 1.0f);
    float g = fm_tanf(FM_PI * fc / fs);
    if (g < 0.0005f) g = 0.0005f;
    if (g > 2.25f)   g = 2.25f;

    c->model = (uint8_t)(model % VP_FLT_N);
    c->ftype = (uint8_t)(ftype % 3u);
    c->fc_hz = fc;
    c->g     = g;
    c->G     = g / (1.0f + g);
    c->drive = 1.0f + d * 3.4f;
    c->bias  = vp_clampf(bias_bi, -1.0f, 1.0f) * 0.48f;
    c->bass  = vp_clampf(bass01, 0.0f, 1.0f);
    c->slope = vp_clampf(slope01, 0.0f, 1.0f);

    if (c->model == VP_FLT_LAD) {
        /* 4x oversampled RK2 ladder: step wc_os = 2 * tan(pi * fc / (4 * fs)) */
        float wc = 2.0f * fm_tanf(FM_PI * fc / (4.0f * fs));
        if (wc > 0.66f) wc = 0.66f;
        c->wc_os = wc;
        /* Self-oscillation threshold is r = 4.0; reach ~4.05 at 85% res, ~4.65 at 100% */
        c->res_k = (r <= 0.85f) ? (r * (4.05f / 0.85f)) : (4.05f + (r - 0.85f) * 4.0f);
    } else if (c->model == VP_FLT_DIODE) {
        float gp1 = 1.0f + g;
        float hg = 0.5f * g;
        c->dl_G4 = 0.5f * g / gp1;
        c->dl_G3 = 0.5f * g / (gp1 - hg * c->dl_G4);
        c->dl_G2 = 0.5f * g / (gp1 - hg * c->dl_G3);
        c->dl_G1 = g / (gp1 - g * c->dl_G2);
        c->dl_gamma = c->dl_G4 * c->dl_G3 * c->dl_G2 * c->dl_G1;
        c->dl_b1 = 1.0f / (gp1 - g * c->dl_G2);
        c->dl_b2 = 1.0f / (gp1 - hg * c->dl_G3);
        c->dl_b3 = 1.0f / (gp1 - hg * c->dl_G4);
        c->dl_b4 = 1.0f / gp1;
        c->dl_g1 = c->dl_G1 * c->dl_G2 + 1.0f;
        c->dl_g2 = c->dl_G2 * c->dl_G3 + 1.0f;
        c->dl_g3 = c->dl_G3 * c->dl_G4 + 1.0f;
        /* Diode ladder self-oscillates around k = 17.0; reach ~17.4 at 85%, ~20.2 at 100% */
        c->res_k = (r <= 0.85f) ? (r * (17.4f / 0.85f)) : (17.4f + (r - 0.85f) * 18.6f);
    } else if (c->model == VP_FLT_K35) {
        float gp1 = 1.0f + g;
        float G = c->G;
        /* K35 self-oscillates at k = 2.0; reach ~1.99 at 85% res, ~2.16 at 100% (den >= 0.46) */
        float mk = (r <= 0.85f) ? (0.01f + r * (1.98f / 0.85f)) : (1.99f + (r - 0.85f) * 1.15f);
        if (mk > 2.16f) mk = 2.16f;
        c->res_k = mk;
        if (c->ftype == 2u) {
            c->k35_lb = 1.0f / gp1;
            c->k35_hb = -G / gp1;
        } else {
            c->k35_lb = (mk - mk * G) / gp1;
            c->k35_hb = -1.0f / gp1;
        }
        float den = 1.0f - mk * G + mk * G * G;
        c->k35_alpha = 1.0f / (den > 0.02f ? den : 0.02f);
    } else if (c->model == VP_FLT_OBOTA) {
        float rcrate = fm_sqrtf(44000.0f / fs);
        c->ob_rcor = (970.0f / 44000.0f) * rcrate;
        c->ob_rcor_inv = 1.0f / c->ob_rcor;
        /* 4-pole OTA self-oscillates around R24 = 4.0; reach ~4.05 at 85%, ~4.45 at 100% */
        c->res_k = (r <= 0.85f) ? (r * (4.05f / 0.85f)) : (4.05f + (r - 0.85f) * 2.66f);
    } else if (c->model == VP_FLT_LP12) {
        /* VP_FLT_LP12: Fettweis WDF 2-pole RLC (R_L = 1/g, R_C = g, R_d = k_damp) */
        float kd = (r <= 0.84f) ? (1.80f - r * (1.76f / 0.84f)) : (0.04f - (r - 0.84f) * 0.65f);
        c->wdf_rl = 1.0f / g;
        c->wdf_rc = g;
        c->wdf_rd = kd;
        float rsum = kd + c->wdf_rl + c->wdf_rc;
        c->wdf_inv_rsum = 1.0f / (rsum > 0.25f ? rsum : 0.25f);
        c->res_k = kd;
    } else if (c->model == VP_FLT_COMB) {
        /* VP_FLT_COMB: Odin 2 damped interpolated resonator comb filter */
        float fb = (r <= 0.85f) ? (0.12f + r * (0.86f / 0.85f)) : (0.98f + (r - 0.85f) * (0.18f / 0.15f));
        c->comb_delay = vp_clampf(fs / fc, 4.0f, 252.0f);
        c->comb_damp  = 0.45f + 0.45f * (0.4f + 0.6f * c->slope);
        c->comb_fb    = (c->ftype == 2u) ? -fb : fb;
        c->res_k      = fb;
    } else if (c->model == VP_FLT_FORMNT) {
        /* VP_FLT_FORMNT: Odin 2 3-band parallel vocal formant resonator (A -> E -> I -> O -> U) */
        static const float FMT_HZ[5][3] = {
            { 730.0f, 1090.0f, 2440.0f }, /* A */
            { 530.0f, 1840.0f, 2480.0f }, /* E */
            { 270.0f, 2290.0f, 3010.0f }, /* I */
            { 570.0f,  840.0f, 2410.0f }, /* O */
            { 300.0f,  870.0f, 2240.0f }  /* U */
        };
        static const float FMT_AMP[5][3] = {
            { 1.00f, 0.56f, 0.30f },
            { 1.00f, 0.52f, 0.32f },
            { 1.00f, 0.46f, 0.26f },
            { 1.00f, 0.52f, 0.22f },
            { 1.00f, 0.42f, 0.18f }
        };
        float morph = vp_clampf((float)cut_q8 * (4.0f / (127.0f * 256.0f)), 0.0f, 4.0f);
        uint32_t v0 = (uint32_t)morph;
        if (v0 > 3u) v0 = 3u;
        uint32_t v1 = v0 + 1u, b;
        float frac = morph - (float)v0;
        float q_base = 3.2f + r * r * 18.0f;
        c->fmt_morph = morph;
        c->res_k = q_base;
        for (b = 0u; b < 3u; b++) {
            float fhz = FMT_HZ[v0][b] + frac * (FMT_HZ[v1][b] - FMT_HZ[v0][b]);
            float amp = FMT_AMP[v0][b] + frac * (FMT_AMP[v1][b] - FMT_AMP[v0][b]);
            fhz = vp_clampf(fhz, 80.0f, fs * 0.38f);
            float gb = fm_tanf(FM_PI * fhz / fs);
            float qb = q_base * (1.0f + (float)b * 0.15f);
            float kb = 1.0f / qb;
            float a1 = 1.0f / (1.0f + gb * (gb + kb));
            c->fmt_a1[b]  = a1;
            c->fmt_a2[b]  = gb * a1;
            c->fmt_a3[b]  = gb * gb * a1;
            c->fmt_k[b]   = kb;
            c->fmt_amp[b] = amp;
        }
    } else {
        /* VP_FLT_STATE_MRPH: Clean-room 2p/4p TPT SVF with continuous LP->BP->HP->NOTCH morph */
        float k1 = (r <= 0.85f) ? (1.41421356f - r * (1.422f / 0.85f))
                                : (-0.00778644f - (r - 0.85f) * (0.042f / 0.15f));
        float k2 = (k1 >= 0.35f) ? k1 : (0.35f + (k1 - 0.35f) * 0.12f);
        float den1 = 1.0f + g * (g + k1);
        float den2 = 1.0f + g * (g + k2);
        float a1_1 = 1.0f / (den1 > 0.05f ? den1 : 0.05f);
        float a1_2 = 1.0f / (den2 > 0.05f ? den2 : 0.05f);
        c->sm_k[0]  = k1;
        c->sm_k[1]  = k2;
        c->sm_a1[0] = a1_1;
        c->sm_a2[0] = g * a1_1;
        c->sm_a3[0] = g * g * a1_1;
        c->sm_a1[1] = a1_2;
        c->sm_a2[1] = g * a1_2;
        c->sm_a3[1] = g * g * a1_2;
        c->res_k    = k1;

        /* Continuous angular morph across LP (0) -> BP (1) -> HP (2) -> NOTCH (3) via wdf_bias */
        float u = 1.5f * (vp_clampf(bias_bi, -1.0f, 1.0f) + 1.0f) + (float)c->ftype;
        if (u >= 4.0f) u -= 4.0f;
        if (u < 0.0f)  u = 0.0f;
        c->sm_morph = u;

        float half_pi = FM_PI * 0.5f;
        if (u < 1.0f) {
            float ang = u * half_pi;
            c->sm_wlp = fm_cosf(ang);
            c->sm_wbp = fm_sinf(ang);
            c->sm_whp = 0.0f;
        } else if (u < 2.0f) {
            float ang = (u - 1.0f) * half_pi;
            c->sm_wlp = 0.0f;
            c->sm_wbp = fm_cosf(ang);
            c->sm_whp = fm_sinf(ang);
        } else if (u < 3.0f) {
            float ang = (u - 2.0f) * half_pi;
            c->sm_wlp = fm_sinf(ang);
            c->sm_wbp = 0.0f;
            c->sm_whp = 1.0f;
        } else {
            float ang = (u - 3.0f) * half_pi;
            c->sm_wlp = 1.0f;
            c->sm_wbp = 0.0f;
            c->sm_whp = fm_cosf(ang);
        }
    }
}

/* Model 0: 4-Stage RK2 Nonlinear Transistor Ladder (VintageLadders.h / Huovilainen) */
static inline void vp_lad_deriv(const float *y, float in, float r, float gcomp,
                                float drv, float bias, float wc, float *dy)
{
    float th0 = vp_tanhf(y[0]);
    float th1 = vp_tanhf(y[1]);
    float th2 = vp_tanhf(y[2]);
    float th3 = vp_tanhf(y[3]);
    float fb = y[3] - gcomp * in;
    float u = in * (1.0f + 0.35f * gcomp * r) - r * fb;
    float su = vp_asym_tanh(u * drv, bias) / drv;
    dy[0] = wc * (su - th0);
    dy[1] = wc * (th0 - th1);
    dy[2] = wc * (th1 - th2);
    dy[3] = wc * (th2 - th3);
}

static inline float vp_tick_lad(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    float prev_in = st->fb[0];
    float k1[4], k2[4], tmp[4];
    float *y = st->s;
    float wc = c->wc_os;
    float r = c->res_k;
    float gcomp = c->bass * 0.55f;
    float drv = 0.45f + 0.35f * (c->drive - 1.0f);
    uint32_t os;

    st->fb[0] = in;
    for (os = 0; os < 4u; os++) {
        float frac = (float)(os + 1u) * 0.25f;
        float x = prev_in + (in - prev_in) * frac;
        vp_lad_deriv(y, x, r, gcomp, drv, c->bias, wc, k1);
        tmp[0] = y[0] + k1[0];
        tmp[1] = y[1] + k1[1];
        tmp[2] = y[2] + k1[2];
        tmp[3] = y[3] + k1[3];
        vp_lad_deriv(tmp, x, r, gcomp, drv, c->bias, wc, k2);
        y[0] = vp_clampf(y[0] + 0.5f * (k1[0] + k2[0]), -3.5f, 3.5f);
        y[1] = vp_clampf(y[1] + 0.5f * (k1[1] + k2[1]), -3.5f, 3.5f);
        y[2] = vp_clampf(y[2] + 0.5f * (k1[2] + k2[2]), -3.5f, 3.5f);
        y[3] = vp_clampf(y[3] + 0.5f * (k1[3] + k2[3]), -3.5f, 3.5f);
    }

    if (c->ftype == 1u)
        return 2.4f * (y[1] - y[3]);
    if (c->ftype == 2u)
        return (in - 4.0f * y[0] + 6.0f * y[1] - 4.0f * y[2] + y[3]);
    return y[3];
}

/* Model 1: WDF / ZDF Diode Ladder (DiodeLadder.h + asymmetric diode clipper) */
static inline float vp_diode_lpf(float input, float alpha, float gamma, float eps,
                                 float ma0, float fb, float fo, float *z)
{
    float i = input * gamma + fb + eps * fo;
    float v = (ma0 * i - *z) * alpha;
    float res = v + *z;
    *z = v + res;
    return res;
}

static inline float vp_tick_diode(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    float *z = st->s;
    float g = c->g;
    float hg = 0.5f * g;
    float sg3 = c->dl_G4;
    float sg2 = sg3 * c->dl_G3;
    float sg1 = sg2 * c->dl_G2;

    float fo4 = z[3] * c->dl_b4;
    float fb3 = fo4;
    float fo3 = (fb3 * hg + z[2]) * c->dl_b3;
    float fb2 = fo3;
    float fo2 = (fb2 * hg + z[1]) * c->dl_b2;
    float fb1 = fo2;
    float fo1 = (fb1 * g + z[0]) * c->dl_b1;

    float sigma = sg1 * fo1 + sg2 * fo2 + sg3 * fo3 + fo4;
    /* Diode ladder passive attenuation ~1/6 at output; normalize to match WDF-LAD */
    float comp = (1.0f + c->bass * 0.055f * c->res_k) * in;
    float u_lin = (comp - c->res_k * sigma) / (c->res_k * c->dl_gamma + 1.0f);

    /* Asymmetric diode soft-clipper in feedback junction (unit small-signal gain, ADAA1) */
    float d_scl = 0.50f + 0.42f * (c->drive - 1.0f);
    float d_bias = 0.14f + c->bias;
    float u = fm_asym_tanh_adaa1(u_lin * d_scl, d_bias, &st->adaa_x1[0], &st->adaa_F1[0]) / d_scl;

    float r1 = vp_diode_lpf(u,  c->G, c->dl_g1, c->dl_G2, 1.0f, fb1, fo1, &z[0]);
    float r2 = vp_diode_lpf(r1, c->G, c->dl_g2, c->dl_G3, 0.5f, fb2, fo2, &z[1]);
    float r3 = vp_diode_lpf(r2, c->G, c->dl_g3, c->dl_G4, 0.5f, fb3, fo3, &z[2]);
    float r4 = vp_diode_lpf(r3, c->G, 1.0f,     0.0f,     0.5f, 0.0f, fo4, &z[3]);

    /* Gentle bounding inside diode ladder integrators to prevent runaway at high drive */
    z[0] = vp_clampf(z[0], -6.0f, 6.0f);
    z[1] = vp_clampf(z[1], -6.0f, 6.0f);
    z[2] = vp_clampf(z[2], -6.0f, 6.0f);
    z[3] = vp_clampf(z[3], -6.0f, 6.0f);

    if (c->ftype == 1u)
        return (r2 - r4) * 5.2f;
    if (c->ftype == 2u)
        return (u - r2) * 1.25f;
    return r4 * 5.8f;
}

/* Model 2: WDF Sallen-Key Korg MS-20 K35 Filter (K35Filter.h + feedback diode clipper) */
static inline float vp_k35_lpf(float G, float input, float *z)
{
    float v = (input - *z) * G;
    float r = v + *z;
    *z = v + r;
    return r;
}

static inline float vp_tick_k35(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    float G = c->G;
    float mk = c->res_k;
    float sat = 0.50f + 0.55f * (c->drive - 1.0f);
    float *lz = &st->s[0];
    float *hz = &st->s[1];
    float *z2 = &st->s[2];

    if (c->ftype == 2u) {
        /* K35 Highpass topology */
        float y1 = in - vp_k35_lpf(G, in, hz);
        float s35 = c->k35_hb * (*z2) + c->k35_lb * (*lz);
        float u = c->k35_alpha * (y1 + s35);
        float y_clean = mk * u;
        float y = fm_asym_tanh_adaa1(y_clean * sat, 0.08f + c->bias, &st->adaa_x1[0], &st->adaa_F1[0]) / sat;
        float hp2 = y - vp_k35_lpf(G, y, z2);
        vp_k35_lpf(G, hp2, lz);
        return y / mk;
    }

    /* K35 Lowpass (and Bandpass tap) */
    float y1 = vp_k35_lpf(G, in * (1.0f + c->bass * 0.25f * mk), lz);
    float s35 = c->k35_lb * (*z2) + c->k35_hb * (*hz);
    float u_clean = c->k35_alpha * (y1 + s35);
    float u = fm_asym_tanh_adaa1(u_clean * sat, 0.08f + c->bias, &st->adaa_x1[0], &st->adaa_F1[0]) / sat;
    float lp2 = vp_k35_lpf(G, u, z2);
    float y = mk * lp2;
    (void)(y - vp_k35_lpf(G, y, hz));

    *lz = vp_clampf(*lz, -6.0f, 6.0f);
    *hz = vp_clampf(*hz, -6.0f, 6.0f);
    *z2 = vp_clampf(*z2, -6.0f, 6.0f);

    if (c->ftype == 1u)
        return (y1 - lp2) * 1.65f;
    return (y / mk) * 1.18f;
}

/* Model 3: 2-Pole / 4-Pole OTA SVF (OBXDFilter.h + multi-pole morph) */
static inline float vp_tpt_lp(float *s, float in, float G)
{
    float v = (in - *s) * G;
    float res = v + *s;
    *s = res + v;
    return res;
}

static inline float vp_tick_obota(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    float *s = st->s;
    float G = c->G;
    float ml = 1.0f / (1.0f + c->g);
    float S = (G * (G * (G * s[0] + s[1]) + s[2]) + s[3]) * ml;
    float G4 = G * G * G * G;
    float R24 = c->res_k;
    float in_c = in * (1.0f + c->bass * 0.42f * (R24 * 0.25f));
    float y0 = (in_c - R24 * S) / (1.0f + R24 * G4);

    /* Stage 1 with warm OTA atan transconductance saturation + bias */
    float v1 = (y0 - s[0]) * G;
    float y1 = v1 + s[0];
    s[0] = y1 + v1;
    float ota_drv = 0.85f + 0.55f * (c->drive - 1.0f);
    float s1_sc = s[0] * (c->ob_rcor * 2.2f) * ota_drv + c->bias * 0.25f;
    s[0] = (vp_atanf(s1_sc) - vp_atanf(c->bias * 0.25f)) * (c->ob_rcor_inv / (2.2f * ota_drv));

    float y2 = vp_tpt_lp(&s[1], y1, G);
    float y3 = vp_tpt_lp(&s[2], y2, G);
    float y4 = vp_tpt_lp(&s[3], y3, G);

    s[0] = vp_clampf(s[0], -5.0f, 5.0f);
    s[1] = vp_clampf(s[1], -5.0f, 5.0f);
    s[2] = vp_clampf(s[2], -5.0f, 5.0f);
    s[3] = vp_clampf(s[3], -5.0f, 5.0f);

    float mc;
    if (c->ftype == 1u) {
        /* Morph BP2 (12dB) <-> BP4 (24dB) */
        float bp2 = 2.0f * (y2 - y1);
        float bp4 = 2.0f * ((y2 - y3) + (y4 - y3));
        mc = bp2 + c->slope * (bp4 - bp2);
    } else if (c->ftype == 2u) {
        /* Morph HP2 <-> HP3 */
        float hp2 = y0 - 2.0f * y1 + y2;
        float hp3 = y0 - 3.0f * y1 + 3.0f * y2 - y3;
        mc = hp2 + c->slope * (hp3 - hp2);
    } else {
        /* Continuous 1-pole -> 2-pole -> 3-pole -> 4-pole LP morph (OB-Xd Xpander) */
        float fsub = c->slope * 3.0f;
        if (fsub < 1.0f)      mc = y1 + fsub * (y2 - y1);
        else if (fsub < 2.0f) mc = y2 + (fsub - 1.0f) * (y3 - y2);
        else                  mc = y3 + (fsub - 2.0f) * (y4 - y3);
    }
    return mc * (1.0f + R24 * 0.14f) * 0.72f;
}

/* Model 4: Fettweis WDF 2-Pole LC/RC Ladder + Pre-Filter Transformer Hysteresis */
static inline float vp_tick_lp12(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    /* 1. Pre-filter transformer magnetic hysteresis & bias saturation (zero DC at rest) */
    float hyst = st->fb[0];
    hyst += 0.16f * (in - hyst);
    st->fb[0] = hyst;
    float xf_drv = 0.65f + 0.55f * (c->drive - 1.0f);
    float x_xfmr = fm_asym_tanh_adaa1(in * xf_drv + 0.18f * hyst, c->bias, &st->adaa_x1[0], &st->adaa_F1[0]) / xf_drv + 0.06f * (in - hyst);

    /* 2. Fettweis WDF Series Loop: V_in, R_d, L (R_L = 1/g), C (R_C = g) */
    float b_L = -st->s[0];
    float b_C =  st->s[1];
    float i_loop = (x_xfmr * (1.0f + c->bass * 0.25f) - b_L - b_C) * c->wdf_inv_rsum;
    float v_C = b_C + c->wdf_rc * i_loop;
    float v_L = b_L + c->wdf_rl * i_loop;
    float a_L = b_L + 2.0f * c->wdf_rl * i_loop;
    float a_C = b_C + 2.0f * c->wdf_rc * i_loop;

    /* Nonlinear magnetic inductor core saturation scaled by g (current/flux domain, cutoff-invariant) */
    float l_scl = 0.48f * c->g;
    if (l_scl < 1e-4f) l_scl = 1e-4f;
    st->s[0] = vp_asym_tanh(a_L * l_scl, c->bias * 0.35f) / l_scl;
    st->s[1] = vp_tanhf(a_C * 0.48f) * (1.0f / 0.48f);

    if (c->ftype == 1u)
        return i_loop * 1.15f;
    if (c->ftype == 2u)
        return v_L;
    return v_C * 0.92f;
}

/* Model 5: Odin 2 Damped Interpolated Resonator Comb Filter (Cubic Hermite4 fractional delay) */
static inline float vp_tick_comb(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    uint32_t wr = (uint32_t)st->comb_pos & 255u;
    float rpos = (float)wr - c->comb_delay;
    if (rpos < 0.0f) rpos += 256.0f;
    if (rpos < 0.0f) rpos = 0.0f;
    uint32_t i1 = (uint32_t)rpos & 255u;
    uint32_t i0 = (i1 - 1u) & 255u;
    uint32_t i2 = (i1 + 1u) & 255u;
    uint32_t i3 = (i1 + 2u) & 255u;
    float frac = rpos - (float)(uint32_t)rpos;
    float del = fm_hermite4(frac, st->comb[i0], st->comb[i1], st->comb[i2], st->comb[i3]);

    float lp = st->s[0] + c->comb_damp * (del - st->s[0]);
    st->s[0] = vp_flushf(lp);

    float drv = 0.72f + 0.38f * (c->drive - 1.0f);
    float fb_sig = fm_asym_tanh_adaa1(lp * drv, c->bias * 0.45f, &st->adaa_x1[0], &st->adaa_F1[0]) / drv;
    /* Block DC accumulation in positive comb feedback so resonance stays AC */
    st->s[1] = vp_flushf(st->s[1] + 0.0004f * (fb_sig - st->s[1]));
    fb_sig -= st->s[1];
    float next = in * 0.55f + c->comb_fb * fb_sig;
    next = vp_flushf(fm_tanh_adaa1(next * 0.80f, &st->adaa_x1[1], &st->adaa_F1[1]) * 1.25f);
    st->comb[wr] = next;
    st->comb_pos = (uint16_t)((wr + 1u) & 255u);

    if (c->ftype == 1u)
        return (next - in * 0.30f) * 0.80f;
    return next * 0.72f;
}

/* Model 6: Odin 2 3-Band Parallel Vocal Formant Resonator (A -> E -> I -> O -> U) */
static inline float vp_tick_formnt(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    float drv = 0.65f + 0.42f * (c->drive - 1.0f);
    float x = fm_asym_tanh_adaa1(in * drv, c->bias * 0.40f, &st->adaa_x1[0], &st->adaa_F1[0]) / drv;
    float *ic1[3] = { &st->s[0], &st->s[2], &st->fb[0] };
    float *ic2[3] = { &st->s[1], &st->s[3], &st->fb[1] };
    float bp[3], lp0 = 0.0f;
    uint32_t b;

    for (b = 0u; b < 3u; b++) {
        float s1 = *ic1[b];
        float s2 = *ic2[b];
        float v3 = x - s2;
        float v1 = c->fmt_a1[b] * s1 + c->fmt_a2[b] * v3;
        float v2 = s2 + c->fmt_a2[b] * s1 + c->fmt_a3[b] * v3;
        *ic1[b] = vp_clampf(2.0f * v1 - s1, -6.0f, 6.0f);
        *ic2[b] = vp_clampf(2.0f * v2 - s2, -6.0f, 6.0f);
        bp[b] = v1 * c->fmt_k[b] * c->fmt_amp[b];
        if (b == 0u) lp0 = v2;
    }

    float sum;
    if (c->ftype == 1u)
        sum = (bp[0] + bp[1] + bp[2]) * 1.55f;
    else if (c->ftype == 2u)
        sum = (bp[0] * 0.55f + bp[1] * 1.15f + bp[2] * 1.35f) * 1.45f;
    else
        sum = (bp[0] + bp[1] + bp[2]) * 1.35f + lp0 * (0.10f + 0.16f * c->bass);
    return sum * 1.05f;
}

/* Model 7: Clean-Room 2p/4p TPT State-Variable Filter with Continuous LP->BP->HP->NOTCH Morph */
static inline float vp_tick_state_mrph(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    float *s = st->s;
    float r_norm = vp_clampf((1.41421356f - c->sm_k[0]) * (1.0f / 1.422f), 0.0f, 1.0f);
    float in_comp = in * (1.0f + c->bass * 0.25f * r_norm);
    float drv = 0.55f + 0.50f * (c->drive - 1.0f);
    float x = (c->drive > 1.02f) ? (fm_tanh_adaa1(in_comp * drv, &st->adaa_x1[0], &st->adaa_F1[0]) / drv) : in_comp;
    float s_drv = 0.35f + 0.16f * (c->drive - 1.0f);

    /* Stage 1 (2-pole TPT SVF) */
    float v3_1 = x - s[1];
    float v1_1 = c->sm_a1[0] * s[0] + c->sm_a2[0] * v3_1;
    float v2_1 = s[1] + c->sm_a2[0] * s[0] + c->sm_a3[0] * v3_1;
    float v0_1 = x - c->sm_k[0] * v1_1 - v2_1;
    s[0] = vp_clampf(vp_tanhf((2.0f * v1_1 - s[0]) * s_drv) / s_drv, -4.0f, 4.0f);
    s[1] = vp_clampf(vp_tanhf((2.0f * v2_1 - s[1]) * s_drv) / s_drv, -4.0f, 4.0f);
    float y_1 = c->sm_wlp * v2_1 + c->sm_wbp * v1_1 + c->sm_whp * v0_1;

    if (c->slope <= 0.002f) {
        s[2] = 0.0f;
        s[3] = 0.0f;
        return y_1 * 0.77f;
    }

    /* Stage 2 (cascaded 2-pole TPT SVF -> 4-pole response) */
    float v3_2 = y_1 - s[3];
    float v1_2 = c->sm_a1[1] * s[2] + c->sm_a2[1] * v3_2;
    float v2_2 = s[3] + c->sm_a2[1] * s[2] + c->sm_a3[1] * v3_2;
    float v0_2 = y_1 - c->sm_k[1] * v1_2 - v2_2;
    s[2] = vp_clampf(vp_tanhf((2.0f * v1_2 - s[2]) * s_drv) / s_drv, -4.0f, 4.0f);
    s[3] = vp_clampf(vp_tanhf((2.0f * v2_2 - s[3]) * s_drv) / s_drv, -4.0f, 4.0f);
    float y_2 = c->sm_wlp * v2_2 + c->sm_wbp * v1_2 + c->sm_whp * v0_2;

    float y = y_1 + c->slope * (y_2 - y_1);
    return y * 0.77f;
}

/* Unified per-sample WDF filter tick + soft post-limiting + zero-DC blocker */
static inline float ul_vapro_wdf_tick(ul_vapro_wdf_state_t *st, const ul_vapro_wdf_coef_t *c, float in)
{
    float y;
    switch (c->model) {
    case VP_FLT_LAD:        y = vp_tick_lad(st, c, in);        break;
    case VP_FLT_DIODE:      y = vp_tick_diode(st, c, in);      break;
    case VP_FLT_K35:        y = vp_tick_k35(st, c, in);        break;
    case VP_FLT_OBOTA:      y = vp_tick_obota(st, c, in);      break;
    case VP_FLT_LP12:       y = vp_tick_lp12(st, c, in);       break;
    case VP_FLT_COMB:       y = vp_tick_comb(st, c, in);       break;
    case VP_FLT_FORMNT:     y = vp_tick_formnt(st, c, in);     break;
    default:                y = vp_tick_state_mrph(st, c, in); break;
    }
    /* Gentle 10 Hz DC blocker so asymmetric bias never introduces DC offset */
    float dc = y - st->dc_x + 0.9985f * st->dc_y;
    st->dc_x = y;
    st->dc_y = vp_clampf(dc, -4.0f, 4.0f);
    return fm_tanh_adaa1(st->dc_y * 0.75f, &st->adaa_x1[2], &st->adaa_F1[2]) * 1.25f;
}

/* Transfer curve evaluator for GR_VAPRO_PRO UI graph (x in [-1, 1]) */
static inline float ul_vapro_wdf_transfer_eval(uint8_t model, float x, uint8_t wdf_drive, uint8_t wdf_bias)
{
    float drv = 0.70f + ((float)wdf_drive * (1.0f / 127.0f)) * 2.8f;
    float bias = ((float)wdf_bias - 64.0f) * (0.48f / 64.0f);
    switch (model % VP_FLT_N) {
    case VP_FLT_DIODE:  return vp_asym_tanh(x * drv, 0.14f + bias);
    case VP_FLT_K35:    return vp_asym_tanh(x * drv * 1.15f, 0.08f + bias);
    case VP_FLT_OBOTA:  return vp_atanf(x * drv * 0.85f + bias * 0.35f) * 0.85f;
    case VP_FLT_LP12:   return vp_asym_tanh(x * drv * 1.05f, bias);
    case VP_FLT_COMB:       return vp_asym_tanh(x * drv * 0.85f, bias * 0.45f);
    case VP_FLT_FORMNT:     return vp_asym_tanh(x * drv * 0.75f, bias * 0.40f);
    case VP_FLT_STATE_MRPH: return vp_tanhf(x * drv * 0.90f);
    default:                return vp_asym_tanh(x * drv, bias * 0.5f);
    }
}

/* Magnitude response approximation (0.0 .. 1.85) for GR_VAPRO_PRO Bode plot (with optional bias) */
static inline float ul_vapro_wdf_mag_eval_ex(uint8_t model, float f_norm, float fc_norm,
                                             float res01, uint8_t ftype, uint8_t bass_comp,
                                             uint8_t slope, uint8_t wdf_bias)
{
    uint8_t mdl = (uint8_t)(model % VP_FLT_N);
    if (mdl == VP_FLT_STATE_MRPH) {
        float r = f_norm / (fc_norm > 0.02f ? fc_norm : 0.02f);
        float r2 = r * r;
        float k = 1.41421356f - res01 * 1.38f;
        if (k < 0.08f) k = 0.08f;
        float d2 = (1.0f - r2) * (1.0f - r2) + (k * k) * r2;
        float inv_d = 1.0f / fm_sqrtf(d2 > 0.02f ? d2 : 0.02f);
        float bias_bi = ((float)wdf_bias - 64.0f) * (1.0f / 64.0f);
        float u = 1.5f * (vp_clampf(bias_bi, -1.0f, 1.0f) + 1.0f) + (float)(ftype % 3u);
        if (u >= 4.0f) u -= 4.0f;
        float half_pi = FM_PI * 0.5f;
        float wlp = 0.0f, wbp = 0.0f, whp = 0.0f;
        if (u < 1.0f)      { float a = u * half_pi; wlp = fm_cosf(a); wbp = fm_sinf(a); }
        else if (u < 2.0f) { float a = (u - 1.0f) * half_pi; wbp = fm_cosf(a); whp = fm_sinf(a); }
        else if (u < 3.0f) { float a = (u - 2.0f) * half_pi; wlp = fm_sinf(a); whp = 1.0f; }
        else               { float a = (u - 3.0f) * half_pi; wlp = 1.0f; whp = fm_cosf(a); }
        /* Complex numerator |wlp - whp*r^2 + j*(wbp*r)| */
        float re = wlp - whp * r2;
        float im = wbp * r;
        float mag1 = fm_sqrtf(re * re + im * im) * inv_d;
        float slp = (float)slope * (1.0f / 127.0f);
        float mag = mag1 + slp * (mag1 * mag1 - mag1);
        return vp_clampf(mag, 0.0f, 1.85f);
    }
    if (mdl == VP_FLT_COMB) {
        float fc = fc_norm > 0.04f ? fc_norm : 0.04f;
        float ph = (f_norm / fc) * FM_TWO_PI;
        float fb = (0.20f + res01 * 0.68f) * (ftype == 2u ? -1.0f : 1.0f);
        float den = fm_sqrtf(1.0f + fb * fb - 2.0f * fb * fm_cosf(ph));
        float mag = (1.0f - (fb < 0.0f ? -fb : fb) * 0.45f) / (den > 0.14f ? den : 0.14f);
        return vp_clampf(mag, 0.0f, 1.85f);
    }
    if (mdl == VP_FLT_FORMNT) {
        static const float FN[5][3] = {
            { 0.14f, 0.24f, 0.54f }, { 0.10f, 0.40f, 0.55f },
            { 0.06f, 0.50f, 0.67f }, { 0.11f, 0.18f, 0.53f }, { 0.07f, 0.19f, 0.49f }
        };
        float m = vp_clampf(((fc_norm - 0.04f) / 0.90f) * 4.0f, 0.0f, 4.0f);
        uint32_t v0 = (uint32_t)m;
        if (v0 > 3u) v0 = 3u;
        float fr = m - (float)v0;
        float bw = 0.07f - res01 * 0.045f;
        float sum = 0.0f;
        uint32_t b;
        for (b = 0u; b < 3u; b++) {
            float fp = FN[v0][b] + fr * (FN[v0 + 1u][b] - FN[v0][b]);
            float d = (f_norm - fp) / bw;
            float w = (b == 0u) ? 1.15f : (b == 1u ? 0.80f : 0.55f);
            sum += w / (1.0f + d * d);
        }
        return vp_clampf(sum, 0.0f, 1.85f);
    }

    float r = f_norm / (fc_norm > 0.02f ? fc_norm : 0.02f);
    float r2 = r * r;
    float q = 0.707f + res01 * res01 * 5.5f;
    float poles = 4.0f;
    if (model == VP_FLT_LP12) poles = 2.0f;
    else if (model == VP_FLT_OBOTA) poles = 1.0f + ((float)slope * (3.0f / 127.0f));
    else if (model == VP_FLT_K35) poles = 2.5f;

    float num = 1.0f;
    if (ftype == 1u) num = r;
    else if (ftype == 2u) num = r2;

    float d2 = (1.0f - r2) * (1.0f - r2) + (r2 / (q * q));
    float mag2 = num / (d2 > 0.02f ? d2 : 0.02f);
    if (poles > 2.2f && ftype == 0u && r > 1.0f)
        mag2 /= (1.0f + 0.35f * (poles - 2.0f) * (r2 - 1.0f));
    float mag = fm_sqrtf(mag2);
    if (ftype == 0u && r < 0.7f && res01 > 0.2f) {
        float droop = 1.0f - (1.0f - (float)bass_comp * (1.0f / 127.0f)) * 0.38f * res01;
        mag *= droop;
    }
    return vp_clampf(mag, 0.0f, 1.85f);
}

static inline float ul_vapro_wdf_mag_eval(uint8_t model, float f_norm, float fc_norm,
                                          float res01, uint8_t ftype, uint8_t bass_comp, uint8_t slope)
{
    return ul_vapro_wdf_mag_eval_ex(model, f_norm, fc_norm, res01, ftype, bass_comp, slope, 64u);
}

#endif /* UNLEASHED_UL_VAPRO_WDF_H */
