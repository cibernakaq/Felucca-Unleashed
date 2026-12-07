/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Wave 3A / v1.00 Clean-Room Serum 2 DSP Core Implementation:
 *   - Deterministic Lorenz & Rossler Chaotic Attractors (RK2)
 *   - 16-Node 2D Path Spline LFO (8 factory path shapes + custom nodes)
 *   - 16-Band Drawable Peaking EQ (DRAW FLT) using dsp_float.h (zero libm)
 *   - 8 Compact Mathematical FIR IRs (CONVL) + 2-Layer Tanh MLP Weights (NN-TUBE/TAPE)
 *   - Scene Matrix 4x4 state management & #63 USER DSP config bridge
 */
#ifndef UNLEASHED_UL_V100_SERUM2_C
#define UNLEASHED_UL_V100_SERUM2_C

#include "ul_v100_serum2.h"
#if !defined(__PI32V2__)
#include "../ul_vapro_wdf.h"
#endif

/* -------------------------------------------------------------------------
 * 1. LFO Chaos (Lorenz / Rossler) & PATH 2D
 * ------------------------------------------------------------------------- */
static void ul_lfo_v100_set_preset(uint32_t ti, uint32_t li, uint32_t preset)
{
    uint32_t i;
    ul_lfo_v100_t *st = &ul_lfo_v100[ti % NTRK][li & 1u];
    preset %= UL_PATH2D_PRESETS;
    st->preset = (uint8_t)preset;
    for (i = 0u; i < UL_PATH2D_NODES; i++) {
        float ph = (float)i * (1.0f / (float)UL_PATH2D_NODES);
        float px = 50.0f, py = 50.0f;
        switch (preset) {
        case 0u: /* Circle Orbit */
            px = 50.0f + 44.0f * fm_cosf(ph * FM_TWO_PI);
            py = 50.0f + 44.0f * fm_sin_turns(ph);
            break;
        case 1u: /* Lissajous Figure-8 */
            px = 50.0f + 44.0f * fm_sin_turns(ph);
            py = 50.0f + 44.0f * fm_sin_turns(ph * 2.0f);
            break;
        case 2u: { /* Diamond */
            uint32_t q = i & 3u;
            float s = (float)(i >> 2) * 0.25f;
            float ax[4] = {94.0f, 50.0f, 6.0f, 50.0f};
            float ay[4] = {50.0f, 94.0f, 50.0f, 6.0f};
            uint32_t c0 = i >> 2, c1 = (c0 + 1u) & 3u;
            float f = (float)q * 0.25f;
            (void)s;
            px = ax[c0] + (ax[c1] - ax[c0]) * f;
            py = ay[c0] + (ay[c1] - ay[c0]) * f;
            break;
        }
        case 3u: /* 3-Lobe Rose */
            px = 50.0f + 44.0f * fm_cosf(ph * FM_TWO_PI * 3.0f) * fm_cosf(ph * FM_TWO_PI);
            py = 50.0f + 44.0f * fm_cosf(ph * FM_TWO_PI * 3.0f) * fm_sin_turns(ph);
            break;
        case 4u: { /* Square Step */
            uint32_t seg = i >> 2;
            float f = (float)(i & 3u) * 0.25f;
            if (seg == 0u)      { px = 10.0f + 80.0f * f; py = 10.0f; }
            else if (seg == 1u) { px = 90.0f;             py = 10.0f + 80.0f * f; }
            else if (seg == 2u) { px = 90.0f - 80.0f * f; py = 90.0f; }
            else                { px = 10.0f;             py = 90.0f - 80.0f * f; }
            break;
        }
        case 5u: /* Spiral Sweep */
            px = 50.0f + (12.0f + 34.0f * ph) * fm_cosf(ph * FM_TWO_PI * 2.0f);
            py = 50.0f + (12.0f + 34.0f * ph) * fm_sin_turns(ph * 2.0f);
            break;
        case 6u: /* Ramp / Zigzag */
            px = 6.0f + (float)i * (88.0f / 15.0f);
            py = (i & 1u) ? 88.0f : 12.0f;
            break;
        case 7u: /* Pendulum Bowtie */
        default:
            px = 50.0f + 44.0f * fm_sin_turns(ph);
            py = 50.0f + 42.0f * fm_sin_turns(ph * 3.0f);
            break;
        }
        st->x[i] = (uint8_t)clamp((int32_t)(px + 0.5f), 0, 100);
        st->y[i] = (uint8_t)clamp((int32_t)(py + 0.5f), 0, 100);
    }
    /* Re-seed chaos attractors deterministically on preset change */
    st->lx = 0.1f + 0.05f * (float)((preset + ti + li) & 7u);
    st->ly = -0.1f + 0.03f * (float)preset;
    st->lz = 1.0f + 0.2f * (float)preset;
    st->rx = 0.15f + 0.04f * (float)((preset + ti) & 7u);
    st->ry = 0.0f;
    st->rz = 0.0f;
}

static void ul_lfo_v100_ensure(uint32_t ti, uint32_t li)
{
    ul_lfo_v100_t *st = &ul_lfo_v100[ti % NTRK][li & 1u];
    if (st->inited)
        return;
    st->inited = 1u;
    st->rate = 64u;
    ul_lfo_v100_set_preset(ti % NTRK, li & 1u, 0u);
}

static inline float ul_catmull(float p0, float p1, float p2, float p3, float t)
{
    float t2 = t * t;
    float t3 = t2 * t;
    return 0.5f * ((2.0f * p1) +
                   (-p0 + p2) * t +
                   (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                   (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

static void ul_lfo_path2d_eval(const ul_lfo_v100_t *st, uint32_t ph, int32_t *out_x, int32_t *out_y)
{
    uint32_t p1 = (ph >> 28) & 15u;
    uint32_t p0 = (p1 + 15u) & 15u;
    uint32_t p2 = (p1 + 1u) & 15u;
    uint32_t p3 = (p1 + 2u) & 15u;
    float frac = (float)(ph & 0x0FFFFFFFu) * (1.0f / 268435456.0f);
    float vx = ul_catmull((float)st->x[p0], (float)st->x[p1], (float)st->x[p2], (float)st->x[p3], frac);
    float vy = ul_catmull((float)st->y[p0], (float)st->y[p1], (float)st->y[p2], (float)st->y[p3], frac);
    int32_t qx = (int32_t)((vx - 50.0f) * 655.34f);
    int32_t qy = (int32_t)((vy - 50.0f) * 655.34f);
    *out_x = clamp(qx, -32767, 32767);
    *out_y = clamp(qy, -32767, 32767);
}

static void ul_lfo_v100_tick(uint32_t ti, uint32_t li, int32_t rate_p, uint32_t ph, int32_t wave)
{
    ul_lfo_v100_t *st;
    uint32_t k;
    int32_t px, py;
    float r_norm, dt_l, dt_r;

    ti %= NTRK;
    li &= 1u;
    ul_lfo_v100_ensure(ti, li);
    st = &ul_lfo_v100[ti][li];

    /* 1. Evaluate PATH 2D */
    ul_lfo_path2d_eval(st, ph, &px, &py);
    st->path_x_q15 = (int16_t)px;
    st->path_y_q15 = (int16_t)py;

    /* 2. Step Lorenz & Rossler deterministically with RK2 (4 substeps per block) */
    r_norm = fm_clampf(((float)clamp(rate_p, 0, 127) + (float)st->rate) * (0.5f / 127.0f), 0.0f, 1.0f);
    dt_l = (0.0012f + 0.0110f * r_norm) * 0.25f;
    dt_r = (0.0040f + 0.0320f * r_norm) * 0.25f;

    /* Guard against any NaN/inf or runaway */
    if (!(st->lx > -60.0f && st->lx < 60.0f && st->ly > -60.0f && st->ly < 60.0f && st->lz > -10.0f && st->lz < 85.0f)) {
        st->lx = 0.1f; st->ly = 0.0f; st->lz = 1.0f;
    }
    if (!(st->rx > -35.0f && st->rx < 35.0f && st->ry > -35.0f && st->ry < 35.0f && st->rz > -5.0f && st->rz < 50.0f)) {
        st->rx = 0.15f; st->ry = 0.0f; st->rz = 0.0f;
    }

    for (k = 0u; k < 4u; k++) {
        /* Lorenz: sigma=10, rho=28, beta=8/3 */
        float x = st->lx, y = st->ly, z = st->lz;
        float k1x = 10.0f * (y - x);
        float k1y = x * (28.0f - z) - y;
        float k1z = x * y - 2.6666667f * z;
        float mx = x + dt_l * k1x;
        float my = y + dt_l * k1y;
        float mz = z + dt_l * k1z;
        float k2x = 10.0f * (my - mx);
        float k2y = mx * (28.0f - mz) - my;
        float k2z = mx * my - 2.6666667f * mz;
        st->lx = fm_clampf(x + 0.5f * dt_l * (k1x + k2x), -50.0f, 50.0f);
        st->ly = fm_clampf(y + 0.5f * dt_l * (k1y + k2y), -50.0f, 50.0f);
        st->lz = fm_clampf(z + 0.5f * dt_l * (k1z + k2z), -5.0f, 75.0f);

        /* Rossler: a=0.2, b=0.2, c=5.7 */
        x = st->rx; y = st->ry; z = st->rz;
        k1x = -y - z;
        k1y = x + 0.2f * y;
        k1z = 0.2f + z * (x - 5.7f);
        mx = x + dt_r * k1x;
        my = y + dt_r * k1y;
        mz = z + dt_r * k1z;
        k2x = -my - mz;
        k2y = mx + 0.2f * my;
        k2z = 0.2f + mz * (mx - 5.7f);
        st->rx = fm_clampf(x + 0.5f * dt_r * (k1x + k2x), -30.0f, 30.0f);
        st->ry = fm_clampf(y + 0.5f * dt_r * (k1y + k2y), -30.0f, 30.0f);
        st->rz = fm_clampf(z + 0.5f * dt_r * (k1z + k2z), -2.0f, 45.0f);
    }

    st->lorenz_q15  = (int16_t)clamp((int32_t)(fm_clampf(st->lx * (1.0f / 21.0f), -1.0f, 1.0f) * 32767.0f), -32767, 32767);
    st->rossler_q15 = (int16_t)clamp((int32_t)(fm_clampf(st->rx * (1.0f / 11.5f), -1.0f, 1.0f) * 32767.0f), -32767, 32767);
    st->chaos_q15   = (wave == 9) ? st->rossler_q15 : st->lorenz_q15;
}

static int32_t ul_lfo_v100_wave_lorenz(uint32_t ti, uint32_t li, uint32_t ph)
{
    (void)ph;
    ul_lfo_v100_ensure(ti, li);
    return ul_lfo_v100[ti % NTRK][li & 1u].lorenz_q15;
}

static int32_t ul_lfo_v100_wave_rossler(uint32_t ti, uint32_t li, uint32_t ph)
{
    (void)ph;
    ul_lfo_v100_ensure(ti, li);
    return ul_lfo_v100[ti % NTRK][li & 1u].rossler_q15;
}

static int32_t ul_lfo_v100_wave_path2d(uint32_t ti, uint32_t li, uint32_t ph)
{
    int32_t px, py;
    ti %= NTRK;
    li &= 1u;
    ul_lfo_v100_ensure(ti, li);
    ul_lfo_path2d_eval(&ul_lfo_v100[ti][li], ph, &px, &py);
    return px;
}

static int32_t ul_lfo_v100_get_pathx(uint32_t ti)
{
    ul_lfo_v100_ensure(ti, 0u);
    return ul_lfo_v100[ti % NTRK][0].path_x_q15;
}

static int32_t ul_lfo_v100_get_pathy(uint32_t ti)
{
    ul_lfo_v100_ensure(ti, 0u);
    return ul_lfo_v100[ti % NTRK][0].path_y_q15;
}

static int32_t ul_lfo_v100_get_chaos(uint32_t ti)
{
    ul_lfo_v100_ensure(ti, 0u);
    return ul_lfo_v100[ti % NTRK][0].chaos_q15;
}

/* -------------------------------------------------------------------------
 * 2. DRAW FLT 16-Band Peaking EQ
 * ------------------------------------------------------------------------- */
static const float UL_DRAW_FLT_HZ[UL_DRAW_FLT_BANDS] = {
    45.0f, 70.0f, 110.0f, 175.0f, 275.0f, 430.0f, 680.0f, 1050.0f,
    1650.0f, 2550.0f, 4000.0f, 6200.0f, 9200.0f, 12500.0f, 15500.0f, 18500.0f
};

#if !defined(__PI32V2__)
static ul_vicanek_bq_t ul_df_cur_bq[NTRK][UL_DRAW_FLT_BANDS];
static ul_vicanek_bq_t ul_df_cur_bq_sd[NTRK][UL_DRAW_FLT_BANDS];

static void ul_draw_flt_update_band(ul_draw_flt_t *df, uint32_t b)
{
    float g_l, g_m, g_r, eff_p50, q_l, q_m, q_r, eff_q, db, Q;
    ul_vicanek_bq_t bq;
    if (b >= UL_DRAW_FLT_BANDS)
        return;
    df->dirty_mask &= (uint16_t)~(1u << b);

    g_m = (float)df->gain_p50[b];
    g_l = (b > 0u) ? (float)df->gain_p50[b - 1u] : g_m;
    g_r = (b + 1u < UL_DRAW_FLT_BANDS) ? (float)df->gain_p50[b + 1u] : g_m;
    eff_p50 = 0.15f * g_l + 0.70f * g_m + 0.15f * g_r;

    db = (eff_p50 - 50.0f) * 0.36f; /* -18..+18 dB */
    if (fm_fabsf(db) < 0.04f) {
        df->active_mask &= (uint16_t)~(1u << b);
        df->b0[b] = 1.0f; df->b1[b] = 0.0f; df->b2[b] = 0.0f;
        df->a1[b] = 0.0f; df->a2[b] = 0.0f;
        return;
    }

    q_m = (float)df->q[b];
    q_l = (b > 0u) ? (float)df->q[b - 1u] : q_m;
    q_r = (b + 1u < UL_DRAW_FLT_BANDS) ? (float)df->q[b + 1u] : q_m;
    eff_q = 0.15f * q_l + 0.70f * q_m + 0.15f * q_r;
    Q = 0.65f + (eff_q * 0.01f) * 5.35f;

    df->active_mask |= (uint16_t)(1u << b);
    ul_vicanek_peaking(&bq, UL_DRAW_FLT_HZ[b], (float)FS, db, Q);
    df->b0[b] = bq.b0;
    df->b1[b] = bq.b1;
    df->b2[b] = bq.b2;
    df->a1[b] = bq.a1;
    df->a2[b] = bq.a2;
}
#else
static void ul_draw_flt_update_band(ul_draw_flt_t *df, uint32_t b)
{
    float db, A, w0, sn, cs, alpha, b0, b1, b2, a0, a1, a2, inv_a0, Q;
    if (b >= UL_DRAW_FLT_BANDS)
        return;
    df->dirty_mask &= (uint16_t)~(1u << b);
    if (df->gain_p50[b] == 50u) {
        df->active_mask &= (uint16_t)~(1u << b);
        df->b0[b] = 1.0f; df->b1[b] = 0.0f; df->b2[b] = 0.0f;
        df->a1[b] = 0.0f; df->a2[b] = 0.0f;
        return;
    }
    df->active_mask |= (uint16_t)(1u << b);
    db = ((float)df->gain_p50[b] - 50.0f) * 0.36f; /* -18..+18 dB */
    A = fm_exp2f(db * (0.166096405f * 0.5f));       /* 10^(db/40) */
    Q = 0.6f + ((float)df->q[b] * 0.01f) * 5.4f;
    w0 = FM_TWO_PI * UL_DRAW_FLT_HZ[b] * (1.0f / 44100.0f);
    sn = fm_sinf(w0);
    cs = fm_cosf(w0);
    alpha = sn / (2.0f * Q);

    b0 = 1.0f + alpha * A;
    b1 = -2.0f * cs;
    b2 = 1.0f - alpha * A;
    a0 = 1.0f + alpha / A;
    a1 = -2.0f * cs;
    a2 = 1.0f - alpha / A;
    inv_a0 = 1.0f / (a0 > 1e-6f ? a0 : 1.0f);

    df->b0[b] = b0 * inv_a0;
    df->b1[b] = b1 * inv_a0;
    df->b2[b] = b2 * inv_a0;
    df->a1[b] = a1 * inv_a0;
    df->a2[b] = a2 * inv_a0;
}
#endif

static void ul_draw_flt_ensure(uint32_t ti)
{
    uint32_t b;
    ul_draw_flt_t *df = &ul_draw_flt[ti % NTRK];
    if (df->inited)
        return;
    df->inited = 1u;
    df->on = 0u;
    df->active_mask = 0u;
    df->dirty_mask = 0u;
    for (b = 0u; b < UL_DRAW_FLT_BANDS; b++) {
        df->gain_p50[b] = 50u;
        df->q[b] = 50u;
        df->b0[b] = 1.0f;
        df->b1[b] = df->b2[b] = df->a1[b] = df->a2[b] = 0.0f;
        df->z1[b] = df->z2[b] = df->z1_sd[b] = df->z2_sd[b] = 0.0f;
#if !defined(__PI32V2__)
        ul_df_cur_bq[ti % NTRK][b].b0 = 1.0f;
        ul_df_cur_bq[ti % NTRK][b].b1 = 0.0f;
        ul_df_cur_bq[ti % NTRK][b].b2 = 0.0f;
        ul_df_cur_bq[ti % NTRK][b].a1 = 0.0f;
        ul_df_cur_bq[ti % NTRK][b].a2 = 0.0f;
        ul_df_cur_bq_sd[ti % NTRK][b] = ul_df_cur_bq[ti % NTRK][b];
#endif
    }
}

static void ul_draw_flt_set_band(uint32_t ti, uint32_t band, uint8_t gain_p50, uint8_t q)
{
    ul_draw_flt_t *df = &ul_draw_flt[ti % NTRK];
    ul_draw_flt_ensure(ti);
    if (band >= UL_DRAW_FLT_BANDS)
        return;
    df->gain_p50[band] = gain_p50 > 100u ? 100u : gain_p50;
    df->q[band] = q > 100u ? 100u : q;
#if !defined(__PI32V2__)
    if (band > 0u)
        ul_draw_flt_update_band(df, band - 1u);
    ul_draw_flt_update_band(df, band);
    if (band + 1u < UL_DRAW_FLT_BANDS)
        ul_draw_flt_update_band(df, band + 1u);
#else
    ul_draw_flt_update_band(df, band);
#endif
}

#if !defined(__PI32V2__)
static void ul_draw_flt_run_buf(ul_draw_flt_t *df, ul_vicanek_bq_t *cur_arr,
                                float *z1_arr, float *z2_arr, int32_t *buf, uint32_t n)
{
    uint32_t i, b;
    uint16_t mask = df->active_mask;
    float c_slew = 1.0f - fm_expf(-2.0f * UL_VAPRO_PI * 240.0f / (float)FS);
    for (b = 0u; b < UL_DRAW_FLT_BANDS; b++) {
        int active = (mask >> b) & 1;
        float tb0 = active ? df->b0[b] : 1.0f;
        float tb1 = active ? df->b1[b] : 0.0f;
        float tb2 = active ? df->b2[b] : 0.0f;
        float ta1 = active ? df->a1[b] : 0.0f;
        float ta2 = active ? df->a2[b] : 0.0f;
        ul_vicanek_bq_t *cb = &cur_arr[b];
        float b0 = cb->b0, b1 = cb->b1, b2 = cb->b2, a1 = cb->a1, a2 = cb->a2;
        int need_ramp = (fm_fabsf(b0 - tb0) > 1e-5f || fm_fabsf(b1 - tb1) > 1e-5f ||
                         fm_fabsf(b2 - tb2) > 1e-5f || fm_fabsf(a1 - ta1) > 1e-5f ||
                         fm_fabsf(a2 - ta2) > 1e-5f);
        if (!active && !need_ramp) {
            z1_arr[b] = 0.0f;
            z2_arr[b] = 0.0f;
            continue;
        }
        {
            float z1 = z1_arr[b], z2 = z2_arr[b];
            for (i = 0u; i < n; i++) {
                float x = (float)buf[i] * (1.0f / 32768.0f);
                float y;
                if (need_ramp) {
                    b0 += c_slew * (tb0 - b0);
                    b1 += c_slew * (tb1 - b1);
                    b2 += c_slew * (tb2 - b2);
                    a1 += c_slew * (ta1 - a1);
                    a2 += c_slew * (ta2 - a2);
                }
                y = b0 * x + z1;
                z1 = b1 * x - a1 * y + z2;
                z2 = b2 * x - a2 * y;
                y = fm_clampf(y, -8.0f, 8.0f);
                buf[i] = clamp((int32_t)(y * 32768.0f), -262144, 262144);
            }
            z1_arr[b] = fm_flush(z1);
            z2_arr[b] = fm_flush(z2);
            if (need_ramp) {
                cb->b0 = b0; cb->b1 = b1; cb->b2 = b2;
                cb->a1 = a1; cb->a2 = a2;
            } else {
                cb->b0 = tb0; cb->b1 = tb1; cb->b2 = tb2;
                cb->a1 = ta1; cb->a2 = ta2;
            }
        }
    }
}
#else
static void ul_draw_flt_run_buf(ul_draw_flt_t *df, float *z1_arr, float *z2_arr, int32_t *buf, uint32_t n)
{
    uint32_t i, b;
    uint16_t mask = df->active_mask;
    for (b = 0u; b < UL_DRAW_FLT_BANDS; b++) {
        if (!((mask >> b) & 1u))
            continue;
        float b0 = df->b0[b], b1 = df->b1[b], b2 = df->b2[b];
        float a1 = df->a1[b], a2 = df->a2[b];
        float z1 = z1_arr[b], z2 = z2_arr[b];
        for (i = 0u; i < n; i++) {
            float x = (float)buf[i] * (1.0f / 32768.0f);
            float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            y = fm_clampf(y, -8.0f, 8.0f);
            buf[i] = clamp((int32_t)(y * 32768.0f), -262144, 262144);
        }
        z1_arr[b] = fm_flush(z1);
        z2_arr[b] = fm_flush(z2);
    }
}
#endif

static void ul_draw_flt_process(uint32_t ti, int32_t *buf, int32_t *sd, uint32_t n)
{
    uint32_t tr = ti % NTRK;
    ul_draw_flt_t *df = &ul_draw_flt[tr];
    ul_draw_flt_ensure(tr);
    if (!df->on)
        return;
    if (df->dirty_mask) {
        uint32_t b;
#if !defined(__PI32V2__)
        uint16_t dm = (uint16_t)(df->dirty_mask | ((df->dirty_mask << 1) & 0xFFFFu) | (df->dirty_mask >> 1));
        for (b = 0u; b < UL_DRAW_FLT_BANDS; b++)
            if ((dm >> b) & 1u)
                ul_draw_flt_update_band(df, b);
#else
        for (b = 0u; b < UL_DRAW_FLT_BANDS; b++)
            if ((df->dirty_mask >> b) & 1u)
                ul_draw_flt_update_band(df, b);
#endif
    }
#if !defined(__PI32V2__)
    if (buf)
        ul_draw_flt_run_buf(df, ul_df_cur_bq[tr], df->z1, df->z2, buf, n);
    if (sd)
        ul_draw_flt_run_buf(df, ul_df_cur_bq_sd[tr], df->z1_sd, df->z2_sd, sd, n);
#else
    if (!df->active_mask)
        return;
    if (buf)
        ul_draw_flt_run_buf(df, df->z1, df->z2, buf, n);
    if (sd)
        ul_draw_flt_run_buf(df, df->z1_sd, df->z2_sd, sd, n);
#endif
}

/* -------------------------------------------------------------------------
 * 3. Mathematical FIR IRs for IT_CONVL & 2-Layer Tanh MLP for IT_NNTUBE
 * ------------------------------------------------------------------------- */
/* 8 compact 32-tap mathematical FIR impulse responses in Q14 (sum |h| <= ~16384) */
static const int16_t UL_CONVL_IRS[UL_CONVL_IR_N][UL_CONVL_TAPS] = {
    /* 0: ROOM (exponential early reflection cluster) */
    { 6400, 0, -1800, 2900, 0, -1400, 2100, -900, 1500, 700, -1100, 950, -620, 820, -450, 610,
      -340, 460, -250, 340, -190, 260, -140, 190, -100, 135, -75, 95, -50, 65, -35, 45 },
    /* 1: HALL (diffuse rising-then-decaying reflections) */
    { 3200, 1800, 2400, -1900, 2100, 1400, -1700, 1850, -1200, 1500, 950, -1150, 1050, -820, 880, 560,
      -710, 640, -490, 440, -350, 320, -250, 230, -180, 165, -130, 115, -90, 80, -60, 50 },
    /* 2: SPRING (chirp dispersive bounce) */
    { 4800, -2600, 2900, -2400, 1200, 1900, -2100, 1800, -900, -1300, 1750, -1400, 850, 720, -1200, 980,
      -620, -480, 820, -690, 430, 310, -560, 460, -290, -210, 380, -300, 190, 140, -240, 180 },
    /* 3: PLATE (bright dense metallic alternating taps) */
    { 5400, -3200, 3000, -2600, 2300, -2000, 1750, -1550, 1350, -1180, 1020, -890, 770, -670, 580, -500,
      430, -370, 320, -275, 235, -200, 170, -145, 125, -105, 90, -75, 65, -55, 45, -35 },
    /* 4: CAB 4x12 (resonant speaker cone bandpass) */
    { 2400, 4200, 3800, 1200, -2200, -3100, -1800, 400, 1900, 1800, 450, -1100, -1350, -650, 450, 980,
      720, -120, -620, -580, -120, 350, 420, 140, -190, -270, -110, 110, 180, 80, -60, -90 },
    /* 5: BODY (acoustic wooden body resonance) */
    { 4100, 2800, -1400, -2200, 1600, 2100, -900, -1600, 1100, 1400, -650, -1050, 750, 900, -450, -680,
      500, 560, -300, -430, 320, 350, -200, -270, 200, 220, -130, -170, 125, 135, -80, -100 },
    /* 6: THROAT (vocal cavity formant FIR) */
    { 3800, 1900, -1600, -2400, -900, 1700, 2100, 700, -1400, -1650, -500, 1150, 1300, 350, -900, -980,
      -260, 700, 740, 190, -540, -550, -130, 400, 410, 90, -290, -300, -60, 210, 210, -40 },
    /* 7: METAL (inharmonic comb plate) */
    { 5000, 0, 0, -2900, 0, 0, 2400, 0, 0, -1900, 0, 1600, 0, 0, -1300, 0,
      1100, 0, 0, -900, 0, 750, 0, -620, 0, 500, 0, -400, 0, 310, -220, 150 },
};

/* 2-Layer Tanh MLP Weights for NN-TUBE (0), NN-TAPE (1), NN-TRANS (2), NN-FUZZ (3), NN-CRISP / Custom (4) */
static float UL_NN_W1[UL_NN_MODEL_N][4][2] = {
    /* 0: NN-TUBE (warm asymmetric triode curve + mild slew) */
    { { 1.35f,  0.12f}, {-0.95f,  0.08f}, { 1.80f, -0.15f}, { 0.65f,  0.22f} },
    /* 1: NN-TAPE (hysteresis bias + HF compression) */
    { { 1.15f, -0.35f}, { 0.90f,  0.32f}, {-1.40f,  0.18f}, { 0.75f, -0.24f} },
    /* 2: NN-TRANS (transformer core saturation + low-end punch) */
    { { 1.60f,  0.28f}, {-1.25f, -0.20f}, { 0.85f,  0.40f}, { 1.10f, -0.12f} },
    /* 3: NN-FUZZ (high-gain asymmetric fuzz clipper + harmonic fold) */
    { { 2.85f,  0.42f}, {-2.40f, -0.35f}, { 3.10f,  0.55f}, {-1.95f,  0.30f} },
    /* 4: NN-CRISP (tight modern presence/exciter; user-updatable via ul_nn_set_custom_weights) */
    { { 1.25f,  0.58f}, {-1.10f,  0.46f}, { 1.45f, -0.42f}, { 0.90f,  0.64f} },
};
static float UL_NN_B1[UL_NN_MODEL_N][4] = {
    {  0.18f, -0.12f,  0.08f, -0.05f },
    {  0.04f, -0.04f,  0.10f, -0.08f },
    {  0.12f,  0.06f, -0.10f,  0.05f },
    {  0.32f, -0.28f,  0.16f, -0.18f },
    {  0.06f, -0.06f,  0.14f, -0.10f },
};
static float UL_NN_W2[UL_NN_MODEL_N][4] = {
    {  0.46f, -0.34f,  0.28f,  0.22f },
    {  0.42f,  0.32f, -0.26f,  0.24f },
    {  0.44f, -0.30f,  0.26f,  0.24f },
    {  0.52f, -0.44f,  0.38f, -0.30f },
    {  0.38f, -0.26f,  0.32f,  0.28f },
};
static float UL_NN_SKIP[UL_NN_MODEL_N] = { 0.25f, 0.30f, 0.22f, 0.14f, 0.34f };

static inline float ul_nn_sanf(float x, float lo, float hi)
{
    if (!(x >= -1e6f && x <= 1e6f))
        return 0.0f;
    return fm_clampf(x, lo, hi);
}

static void ul_nn_set_custom_weights(const float w1[4][2], const float b1[4],
                                     const float w2[4], float skip)
{
    uint32_t h;
    for (h = 0u; h < 4u; h++) {
        if (w1) {
            UL_NN_W1[UL_NN_CUSTOM_SLOT][h][0] = ul_nn_sanf(w1[h][0], -16.0f, 16.0f);
            UL_NN_W1[UL_NN_CUSTOM_SLOT][h][1] = ul_nn_sanf(w1[h][1], -16.0f, 16.0f);
        }
        if (b1)
            UL_NN_B1[UL_NN_CUSTOM_SLOT][h] = ul_nn_sanf(b1[h], -8.0f, 8.0f);
        if (w2)
            UL_NN_W2[UL_NN_CUSTOM_SLOT][h] = ul_nn_sanf(w2[h], -8.0f, 8.0f);
    }
    UL_NN_SKIP[UL_NN_CUSTOM_SLOT] = ul_nn_sanf(skip, -4.0f, 4.0f);
}

static void ul_nn_reset_custom_weights(void)
{
    static const float DEF_W1[4][2] = {
        { 1.25f, 0.58f }, { -1.10f, 0.46f }, { 1.45f, -0.42f }, { 0.90f, 0.64f }
    };
    static const float DEF_B1[4] = { 0.06f, -0.06f, 0.14f, -0.10f };
    static const float DEF_W2[4] = { 0.38f, -0.26f, 0.32f, 0.28f };
    ul_nn_set_custom_weights(DEF_W1, DEF_B1, DEF_W2, 0.34f);
}

/* -------------------------------------------------------------------------
 * 4. Config Defaults & Scene Matrix 4x4 & #63 USER DSP
 * ------------------------------------------------------------------------- */
static void ul_ins_v100_ensure(uint32_t ti)
{
    ul_ins_v100_t *ic = &ul_ins_v100[ti % NTRK];
    if (ic->inited)
        return;
    ic->inited = 1u;
    ic->splt_mode = 0u;
    ic->splt_freq = 64u;
    ic->lo_byp = 1u;
    ic->convl_ir = 0u;
    ic->convl_damp = 32u;
    ic->nn_model = 0u;
    ic->nn_drive = 50u;
    ic->nn_bias = 50u;
}

static void ul_scene_mat_ensure(void)
{
    uint32_t t, c;
    if (ul_scene_mat.inited)
        return;
    ul_scene_mat.inited = 1u;
    ul_scene_mat.active_scene = 0x7Fu;
    ul_scene_mat.quant = 0u;
    for (t = 0u; t < NTRK; t++) {
        ul_scene_mat.playing_col[t] = 0x7Fu;
        ul_scene_mat.queued_col[t] = 0x7Fu;
        for (c = 0u; c < UL_SMAT4_SCENES; c++)
            ul_scene_mat.clip_pat[t][c] = 0u;
    }
}

static uint32_t ul_scene_mat_launch_clip(uint32_t ti, uint32_t col)
{
    ul_scene_mat_ensure();
    if (ti >= NTRK || col >= UL_SMAT4_SCENES)
        return 1u;
    if (ul_scene_mat.quant == 0u) {
        ul_scene_mat.playing_col[ti] = (uint8_t)col;
        ul_scene_mat.queued_col[ti] = 0x7Fu;
        trk[ti].p[P_MUTE] = 0;
    } else {
        ul_scene_mat.queued_col[ti] = (uint8_t)col;
    }
    return 0u;
}

static uint32_t ul_scene_mat_launch_scene(uint32_t scene)
{
    uint32_t t;
    ul_scene_mat_ensure();
    if (scene >= UL_SMAT4_SCENES)
        return 1u;
    ul_scene_mat.active_scene = (uint8_t)scene;
    for (t = 0u; t < NTRK; t++)
        ul_scene_mat_launch_clip(t, scene);
    return 0u;
}

static uint32_t ul_scene_mat_stop_trk(uint32_t ti)
{
    ul_scene_mat_ensure();
    if (ti >= NTRK)
        return 1u;
    ul_scene_mat.playing_col[ti] = 0x7Fu;
    ul_scene_mat.queued_col[ti] = 0x7Fu;
    trk[ti].p[P_MUTE] = 1;
    return 0u;
}

static void ul_user_dsp_ensure(uint32_t ti)
{
    static const uint8_t DEF_SYNTH[8] = { 0u, 48u, 40u, 64u, 92u, 28u, 36u, 72u };
    static const uint8_t DEF_INS[8]   = { 64u, 64u, 112u, 64u, 64u, 64u, 64u, 64u };
    uint32_t k;
    ul_user_dsp_cfg_t *uc = &ul_user_dsp_cfg[ti % NTRK];
    if (uc->inited)
        return;
    uc->inited = 1u;
    uc->bypass = 0u;
    uc->prog_hash = 0x1337u;
    for (k = 0u; k < 8u; k++) {
        uc->synth_p[k] = DEF_SYNTH[k];
        uc->ins_p[k] = DEF_INS[k];
    }
}

static void ul_v100_ensure_defaults(void)
{
    uint32_t ti;
    ul_scene_mat_ensure();
    for (ti = 0u; ti < NTRK; ti++) {
        ul_lfo_v100_ensure(ti, 0u);
        ul_lfo_v100_ensure(ti, 1u);
        ul_draw_flt_ensure(ti);
        ul_ins_v100_ensure(ti);
        ul_user_dsp_ensure(ti);
    }
}

#endif /* UNLEASHED_UL_V100_SERUM2_C */
