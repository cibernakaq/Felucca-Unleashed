/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Wave 3 (Carril 3B) Shared FX & Visualizer Module:
 *   1. Real-Time 128-pt Radix-2 FFT Spectrum Analyzer (28 log-spaced bars + peak hold + L/R meter + dom Hz)
 *   2. 360-Degree Spatial Orbit Panner Insert (IT_ORBIT360 / "ORB360": ILD + fractional ITD + rear pinna LP)
 *   3. FX Slicer Editable User Pattern (SL_PAT #17 = USER) + interactive 16-tile UI & touch
 *   4. Reserved ED_CRV SysEx ops 96..101 */
#ifndef UNLEASHED_UL_WAVE3_FX_H
#define UNLEASHED_UL_WAVE3_FX_H

#include "../dsp_float.h"

#define UL_FFT_N            128u
#define UL_FFT_LOG2         7u
#define UL_FFT_BARS         28u
#define UL_ORBIT360_INS_ID  46u
#define UL_ORBIT360_NAME    "ORB360"
#define UL_ORB360_DLEN      64u
#define UL_SL_PAT_USER      17

typedef struct {
    float    ring[UL_FFT_N];
    float    re[UL_FFT_N];
    float    im[UL_FFT_N];
    float    hann[UL_FFT_N];
    float    tw_cos[UL_FFT_N / 2u];
    float    tw_sin[UL_FFT_N / 2u];
    uint8_t  bitrev[UL_FFT_N];
    float    bar_f[UL_FFT_BARS];
    uint8_t  bar[UL_FFT_BARS];
    uint8_t  peak[UL_FFT_BARS];
    uint8_t  hold[UL_FFT_BARS];
    float    l_env, r_env;
    uint8_t  l_lvl, r_lvl;
    uint16_t dom_hz;
    uint16_t pos;
    uint32_t seq;
    uint8_t  init;
} ul_fft_state_t;

typedef struct {
    float    dly_l[UL_ORB360_DLEN];
    float    dly_r[UL_ORB360_DLEN];
    float    phase;
    float    lp_l, lp_r;
    float    last_theta;
    int16_t  last_itd_q4;
    uint8_t  wp;
    uint8_t  init;
} ul_orb360_t;

static ul_fft_state_t ul_fft __attribute__((section(".pool")));
static ul_orb360_t    ul_orb360[3u * NTRK] __attribute__((section(".pool")));
static uint16_t       ul_slc_user_pat[NTRK] = {0x5555u, 0x5555u, 0x5555u, 0x5555u};

static inline uint16_t ul_slicer_get_user_pat(uint32_t ti)
{
    return ul_slc_user_pat[ti % NTRK];
}

static inline void ul_slicer_set_user_pat(uint32_t ti, uint16_t pat)
{
    ul_slc_user_pat[ti % NTRK] = pat;
}

static inline uint8_t ul_slicer_toggle_step(uint32_t ti, uint32_t step)
{
    uint32_t idx = ti % NTRK;
    uint16_t bit = (uint16_t)(1u << (step & 15u));
    ul_slc_user_pat[idx] ^= bit;
    return (uint8_t)((ul_slc_user_pat[idx] & bit) ? 1u : 0u);
}

static inline uint32_t ul_slicer_pattern_ex(const track_t *t, const uint16_t *factory_pats, uint32_t n_factory)
{
    int32_t pat_id = t->p[P_SLPAT];
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    if (pat_id == UL_SL_PAT_USER)
        return (uint32_t)ul_slc_user_pat[ti];
    if (!factory_pats || !n_factory)
        return 0x5555u;
    return (uint32_t)factory_pats[(uint32_t)(pat_id - 1) % n_factory];
}

static void     ul_fft_reset(void);
static void     ul_fft_push_stereo(const int32_t *L, const int32_t *R, uint32_t n);
static uint8_t  ul_fft_get_bar(uint32_t b);
static uint8_t  ul_fft_get_peak(uint32_t b);
static uint32_t ul_fft_get_dom_hz(void);
static void     ul_fft_get_lr(uint8_t *l_lvl, uint8_t *r_lvl);

static void     ul_orbit360_reset(uint32_t slot_idx);
static void     ul_orbit360_process(uint32_t slot_idx, int32_t *b, int32_t *sd_out, uint32_t n,
                                    int32_t tw, int32_t a, int32_t pb, int32_t pc,
                                    int32_t *w_inout, int write_sd);

static int      ul_slicer_touch(track_t *t, int32_t rx, int32_t ry, int32_t gw, int32_t gh);

static int      ul_wave3_fx_sysex_exec(uint32_t op, const uint8_t *d, uint32_t len,
                                       uint8_t *out, uint32_t max_out, uint32_t *out_len);
static int      ul_wave3_fx_sysex_emit(uint32_t op, const uint8_t *d, uint32_t len,
                                       void (*emit)(uint32_t));

#define ul_wave3_fx_sysex(op, d, len) (ul_wave3_fx_sysex_emit((op), (d), (len), ed_b) ? (ui.force = 1, 1) : 0)

#endif /* UNLEASHED_UL_WAVE3_FX_H */
