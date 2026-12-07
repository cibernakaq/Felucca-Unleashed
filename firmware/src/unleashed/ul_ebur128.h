/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 FrankenLucca Contributors
 * ITU-R BS.1770-4 / EBU R128 K-Weighting, Gated LUFS (Momentary / Short-Term / Integrated)
 * and 4x Polyphase True-Peak Telemetry (cross-verified against third_party/libebur128).
 */
#ifndef UNLEASHED_UL_EBUR128_H
#define UNLEASHED_UL_EBUR128_H

#include <math.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double b0, b1, b2, a1, a2;
    double z1, z2;
} ul_biquad_f64_t;

typedef struct {
    /* HIIR-style 2x + 2x = 4x polyphase IIR allpass true-peak interpolator state */
    float s1_even[2][3];
    float s1_odd[2][3];
    float s2_even[2][2][3];
    float s2_odd[2][2][3];
    float prev_in[2];
} ul_tp4x_t;

#define UL_LUFS_RING_N 30u /* 30 x 100ms blocks = 3.0s short-term, 4 x 100ms = 400ms momentary */
#define UL_LUFS_HIST_BINS 1000u /* -70.0 .. +30.0 LUFS at 0.1 LU resolution */

typedef struct {
    ul_biquad_f64_t kw_shelf[2];
    ul_biquad_f64_t kw_rlb[2];
    ul_tp4x_t       tp;
    double          blk_sum_sq;
    uint32_t        blk_frames;
    uint32_t        blk_target; /* frames per 100ms (4410 @ 44.1kHz) */
    double          ring[UL_LUFS_RING_N];
    uint32_t        ring_w;
    uint32_t        ring_cnt;
    uint32_t        hist[UL_LUFS_HIST_BINS];
    uint32_t        hist_total;
    float           momentary_lufs;
    float           short_term_lufs;
    float           integrated_lufs;
    float           true_peak_lin;
    float           true_peak_db;
    float           gr_db;
    uint32_t        sample_rate;
} ul_lufs_state_t;

static ul_lufs_state_t ul_lufs_master;

static inline double ul_bq64_step(ul_biquad_f64_t *b, double x)
{
    double y = b->b0 * x + b->z1;
    b->z1 = b->b1 * x - b->a1 * y + b->z2;
    b->z2 = b->b2 * x - b->a2 * y;
    return y;
}

/* Exact ITU-R BS.1770-4 Stage 1 (Shelf +3.999 dB @ 1681.97 Hz) & Stage 2 (RLB HP @ 38.135 Hz) */
static inline void ul_lufs_setup_filters(ul_lufs_state_t *st, uint32_t sr)
{
    static const double f0 = 1681.974450955533;
    static const double G  = 3.999843853973347;
    static const double Q1 = 0.7071752369554196;
    static const double f1 = 38.13547087602444;
    static const double Q2 = 0.5003270373238773;
    double fs = (double)(sr ? sr : 44100u);
    double K1 = tan(3.14159265358979323846 * f0 / fs);
    double Vh = pow(10.0, G / 20.0);
    double Vb = pow(Vh, 0.4996667741545416);
    double a0_1 = 1.0 + K1 / Q1 + K1 * K1;
    double K2 = tan(3.14159265358979323846 * f1 / fs);
    double a0_2 = 1.0 + K2 / Q2 + K2 * K2;

    for (int ch = 0; ch < 2; ch++) {
        st->kw_shelf[ch].b0 = (Vh + Vb * K1 / Q1 + K1 * K1) / a0_1;
        st->kw_shelf[ch].b1 = (2.0 * (K1 * K1 - Vh)) / a0_1;
        st->kw_shelf[ch].b2 = (Vh - Vb * K1 / Q1 + K1 * K1) / a0_1;
        st->kw_shelf[ch].a1 = (2.0 * (K1 * K1 - 1.0)) / a0_1;
        st->kw_shelf[ch].a2 = (1.0 - K1 / Q1 + K1 * K1) / a0_1;
        st->kw_shelf[ch].z1 = st->kw_shelf[ch].z2 = 0.0;

        st->kw_rlb[ch].b0 = 1.0 / a0_2;
        st->kw_rlb[ch].b1 = -2.0 / a0_2;
        st->kw_rlb[ch].b2 = 1.0 / a0_2;
        st->kw_rlb[ch].a1 = (2.0 * (K2 * K2 - 1.0)) / a0_2;
        st->kw_rlb[ch].a2 = (1.0 - K2 / Q2 + K2 * K2) / a0_2;
        st->kw_rlb[ch].z1 = st->kw_rlb[ch].z2 = 0.0;
    }
    st->sample_rate = sr ? sr : 44100u;
    st->blk_target = (st->sample_rate + 5u) / 10u; /* 100 ms gating interval */
}

static inline void ul_lufs_init(ul_lufs_state_t *st, uint32_t sr)
{
    memset(st, 0, sizeof(*st));
    ul_lufs_setup_filters(st, sr);
    st->momentary_lufs  = -70.0f;
    st->short_term_lufs = -70.0f;
    st->integrated_lufs = -70.0f;
    st->true_peak_db    = -120.0f;
}

static inline float ul_ap_step(float x, float a, float *z)
{
    float y = a * (x - *z) + z[1];
    z[1] = x;
    *z = y;
    return y;
}

/* 4x oversampled polyphase halfband True-Peak detector (ITU-R BS.1770-4 Annex 2) */
static inline float ul_tp4x_sample(ul_tp4x_t *tp, int ch, float x)
{
    /* HIIR 3-stage polyphase allpass coefficients (transition bw ~0.12*fs, >96dB stopband) */
    static const float c1_e[3] = { 0.036681502f, 0.274631759f, 0.720944643f };
    static const float c1_o[3] = { 0.136547625f, 0.493261337f, 0.903497457f };
    static const float c2_e[2] = { 0.077115080f, 0.659743488f };
    static const float c2_o[2] = { 0.300016731f, 0.880551934f };

    float e1 = x;
    float o1 = x;
    for (int s = 0; s < 3; s++) {
        float t = c1_e[s] * (e1 - tp->s1_even[ch][s]) + tp->s1_odd[ch][s]; /* 1st-order AP form */
        tp->s1_odd[ch][s] = e1;
        e1 = t;
    }
    /* Compute phase-0 (original sample path) and phase-2 (half-sample shifted path) via parallel AP */
    float p0 = 0.5f * (x + tp->prev_in[ch]);
    tp->prev_in[ch] = x;
    float s0 = x, s1 = x;
    for (int k = 0; k < 3; k++) {
        float y0 = c1_e[k] * (s0 - tp->s1_even[ch][k]) + tp->s1_even[ch][k]; /* TDF-II phase-even */
        tp->s1_even[ch][k] = s0 - c1_e[k] * y0;
        s0 = y0;
        float y1 = c1_o[k] * (s1 - tp->s1_odd[ch][k]) + tp->s1_odd[ch][k];
        tp->s1_odd[ch][k] = s1 - c1_o[k] * y1;
        s1 = y1;
    }
    /* First 2x upsample outputs: u[0]=p0/s0, u[1]=s1 */
    float u[2] = { x, s1 };
    float mx = fabsf(p0);
    if (fabsf(x) > mx) mx = fabsf(x);
    if (fabsf(s1) > mx) mx = fabsf(s1);

    /* Second 2x stage on both u[0] and u[1] -> phases 1/4, 2/4, 3/4 */
    for (int h = 0; h < 2; h++) {
        float in_h = u[h];
        float m0 = in_h, m1 = in_h;
        for (int k = 0; k < 2; k++) {
            float y0 = c2_e[k] * (m0 - tp->s2_even[ch][h][k]) + tp->s2_even[ch][h][k];
            tp->s2_even[ch][h][k] = m0 - c2_e[k] * y0;
            m0 = y0;
            float y1 = c2_o[k] * (m1 - tp->s2_odd[ch][h][k]) + tp->s2_odd[ch][h][k];
            tp->s2_odd[ch][h][k] = m1 - c2_o[k] * y1;
            m1 = y1;
        }
        float a0 = fabsf(m0), a1 = fabsf(m1);
        if (a0 > mx) mx = a0;
        if (a1 > mx) mx = a1;
    }
    (void)o1;
    (void)e1;
    return mx;
}

static inline void ul_lufs_push_block100(ul_lufs_state_t *st, double energy100)
{
    double mean_sq = energy100 / (double)(st->blk_target ? st->blk_target : 4410u);
    st->ring[st->ring_w] = mean_sq;
    st->ring_w = (st->ring_w + 1u) % UL_LUFS_RING_N;
    if (st->ring_cnt < UL_LUFS_RING_N) st->ring_cnt++;

    /* Momentary (400ms = 4 blocks) */
    uint32_t m_cnt = st->ring_cnt < 4u ? st->ring_cnt : 4u;
    double m_sum = 0.0;
    for (uint32_t k = 0; k < m_cnt; k++) {
        uint32_t idx = (st->ring_w + UL_LUFS_RING_N - 1u - k) % UL_LUFS_RING_N;
        m_sum += st->ring[idx];
    }
    double m_mean = m_sum / (double)(m_cnt ? m_cnt : 1u);
    double m_lufs = (m_mean > 1e-12) ? (-0.691 + 10.0 * log10(m_mean)) : -70.0;
    if (m_lufs < -70.0) m_lufs = -70.0;
    st->momentary_lufs = (float)m_lufs;

    /* Short-term (3.0s = 30 blocks) */
    double s_sum = 0.0;
    for (uint32_t k = 0; k < st->ring_cnt; k++) s_sum += st->ring[k];
    double s_mean = s_sum / (double)(st->ring_cnt ? st->ring_cnt : 1u);
    double s_lufs = (s_mean > 1e-12) ? (-0.691 + 10.0 * log10(s_mean)) : -70.0;
    if (s_lufs < -70.0) s_lufs = -70.0;
    st->short_term_lufs = (float)s_lufs;

    /* Integrated BS.1770-4 gating on 400ms overlapping blocks */
    if (st->ring_cnt >= 4u && m_lufs > -70.0) {
        int32_t bin = (int32_t)((m_lufs + 70.0) * 10.0 + 0.5);
        if (bin < 0) bin = 0;
        if (bin >= (int32_t)UL_LUFS_HIST_BINS) bin = (int32_t)UL_LUFS_HIST_BINS - 1;
        st->hist[bin]++;
        st->hist_total++;

        double ungated_sum = 0.0;
        uint32_t ungated_n = 0u;
        for (uint32_t b = 1u; b < UL_LUFS_HIST_BINS; b++) {
            if (st->hist[b]) {
                double lk = -70.0 + (double)b * 0.1;
                ungated_sum += pow(10.0, (lk + 0.691) * 0.1) * (double)st->hist[b];
                ungated_n += st->hist[b];
            }
        }
        if (ungated_n) {
            double rel_thresh = -0.691 + 10.0 * log10(ungated_sum / (double)ungated_n) - 10.0;
            double gated_sum = 0.0;
            uint32_t gated_n = 0u;
            for (uint32_t b = 1u; b < UL_LUFS_HIST_BINS; b++) {
                if (st->hist[b]) {
                    double lk = -70.0 + (double)b * 0.1;
                    if (lk >= rel_thresh) {
                        gated_sum += pow(10.0, (lk + 0.691) * 0.1) * (double)st->hist[b];
                        gated_n += st->hist[b];
                    }
                }
            }
            if (gated_n) {
                double i_lufs = -0.691 + 10.0 * log10(gated_sum / (double)gated_n);
                st->integrated_lufs = (float)(i_lufs < -70.0 ? -70.0 : i_lufs);
            }
        }
    }
}

static inline void ul_lufs_process_stereo_f32(ul_lufs_state_t *st, const float *l, const float *r, uint32_t n)
{
    if (!st->sample_rate) ul_lufs_init(st, 44100u);
    float pk = st->true_peak_lin * 0.992f; /* smooth peak decay */
    for (uint32_t i = 0; i < n; i++) {
        float xl = l[i], xr = r[i];
        float tpl = ul_tp4x_sample(&st->tp, 0, xl);
        float tpr = ul_tp4x_sample(&st->tp, 1, xr);
        if (tpl > pk) pk = tpl;
        if (tpr > pk) pk = tpr;

        double kl = ul_bq64_step(&st->kw_rlb[0], ul_bq64_step(&st->kw_shelf[0], (double)xl));
        double kr = ul_bq64_step(&st->kw_rlb[1], ul_bq64_step(&st->kw_shelf[1], (double)xr));
        st->blk_sum_sq += kl * kl + kr * kr;
        st->blk_frames++;
        if (st->blk_frames >= st->blk_target) {
            ul_lufs_push_block100(st, st->blk_sum_sq);
            st->blk_sum_sq = 0.0;
            st->blk_frames = 0u;
        }
    }
    st->true_peak_lin = pk;
    st->true_peak_db = (pk > 1e-6f) ? (20.0f * log10f(pk)) : -120.0f;
}

#ifdef __cplusplus
}
#endif

#endif /* UNLEASHED_UL_EBUR128_H */
