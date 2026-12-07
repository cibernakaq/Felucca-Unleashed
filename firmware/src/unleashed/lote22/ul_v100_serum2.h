/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Wave 3A / v1.00 Clean-Room Serum 2 DSP Core & Shared State:
 *   1. VITALIS Dual-Warp & Cubic state (`ul_vitalis_dual[NTRK]`, ED_CRV op 119)
 *   2. LFO Chaos (Lorenz / Rossler attractors) & PATH 2D (16-node XY spline, op 120)
 *   3. DRAW FLT 16-Band Drawable Peaking EQ (op 121 + voice.c track hook)
 *   4. MB-SPLT / CONVL / NN-TUBE Insert FX state & math helpers (op 122 + fx_ins_ul.c)
 *   5. SCENE MATRIX 4x4 Clip & Scene launcher state (op 123)
 *   6. #63 USER DSP & IT_USER config bridge (op 124)
 *
 * Zero heap allocations, zero libm calls (uses dsp_float.h), NaN/denormal guarded.
 */
#ifndef UNLEASHED_UL_V100_SERUM2_H
#define UNLEASHED_UL_V100_SERUM2_H

#include "../dsp_float.h"

#ifndef ENGI_USERDSP
#define ENGI_USERDSP 63u
#endif

/* -------------------------------------------------------------------------
 * 1. VITALIS Dual-Warp & Cubic (op 119 -> wired to eng_vitalis.c in Wave 3B)
 * ------------------------------------------------------------------------- */
typedef struct {
    uint8_t warp_b_mode;   /* 0..15 */
    uint8_t warp_b_amt;    /* 0..100 */
    uint8_t smooth_cubic;  /* 0/1 */
    uint8_t chain_order;   /* 0/1: 0 = WarpA->WarpB, 1 = WarpB->WarpA */
} ul_vitalis_dual_t;

static ul_vitalis_dual_t ul_vitalis_dual[NTRK] __attribute__((section(".pool")));

#ifndef UL_OSC_VIEW_STATE_DEFINED
#define UL_OSC_VIEW_STATE_DEFINED
enum {
    UL_OSC_VIEW_WAVE = 0,
    UL_OSC_VIEW_3DWT = 1,
    UL_OSC_VIEW_SPEC = 2,
    UL_OSC_VIEW_XY   = 3,
    UL_OSC_VIEW_N    = 4
};
static uint8_t ul_osc_view_mode[NTRK] __attribute__((section(".pool")));
#endif

/* -------------------------------------------------------------------------
 * 2. LFO Chaos (LORENZ, ROSSLER) & PATH 2D (op 120 + voice.c + ul_smat.c)
 * ------------------------------------------------------------------------- */
#define UL_PATH2D_NODES   16u
#define UL_PATH2D_PRESETS 8u

typedef struct {
    uint8_t x[UL_PATH2D_NODES]; /* 0..100 */
    uint8_t y[UL_PATH2D_NODES]; /* 0..100 */
    uint8_t preset;             /* 0..7 */
    uint8_t rate;               /* 0..127 */
    uint8_t inited;
    uint8_t rsv;
    float   lx, ly, lz;         /* Lorenz attractor state */
    float   rx, ry, rz;         /* Rossler attractor state */
    int16_t path_x_q15;         /* -32767..+32767 */
    int16_t path_y_q15;         /* -32767..+32767 */
    int16_t lorenz_q15;         /* -32767..+32767 */
    int16_t rossler_q15;        /* -32767..+32767 */
    int16_t chaos_q15;          /* active chaos output -32767..+32767 */
    int16_t rsv2;
} ul_lfo_v100_t;

static ul_lfo_v100_t ul_lfo_v100[NTRK][2] __attribute__((section(".pool")));

/* -------------------------------------------------------------------------
 * 3. DRAW FLT 16-Band Peaking EQ (op 121 + voice.c track buffer hook)
 * ------------------------------------------------------------------------- */
#define UL_DRAW_FLT_BANDS 16u

typedef struct {
    uint8_t  on;
    uint8_t  inited;
    uint16_t active_mask;
    uint16_t dirty_mask;
    uint8_t  gain_p50[UL_DRAW_FLT_BANDS]; /* 0..100 (50 = 0 dB flat) */
    uint8_t  q[UL_DRAW_FLT_BANDS];        /* 0..100 */
    float    b0[UL_DRAW_FLT_BANDS];
    float    b1[UL_DRAW_FLT_BANDS];
    float    b2[UL_DRAW_FLT_BANDS];
    float    a1[UL_DRAW_FLT_BANDS];
    float    a2[UL_DRAW_FLT_BANDS];
    float    z1[UL_DRAW_FLT_BANDS];
    float    z2[UL_DRAW_FLT_BANDS];
    float    z1_sd[UL_DRAW_FLT_BANDS];
    float    z2_sd[UL_DRAW_FLT_BANDS];
} ul_draw_flt_t;

static ul_draw_flt_t ul_draw_flt[NTRK] __attribute__((section(".pool")));

/* -------------------------------------------------------------------------
 * 4. MB-SPLT + CONVL + NN-TUBE/TAPE Config & Buffers (op 122 + fx.c)
 * ------------------------------------------------------------------------- */
#define UL_CONVL_IR_N     8u
#define UL_CONVL_TAPS     32u
#define UL_NN_MODEL_N     5u
#define UL_NN_CUSTOM_SLOT 4u

enum {
    UL_NN_TUBE = 0,
    UL_NN_TAPE,
    UL_NN_TRANS,
    UL_NN_FUZZ,
    UL_NN_CRISP
};

typedef struct {
    uint8_t splt_mode;   /* 0=LR4-LP/HP, 1=LR4-M/S, 2=LR4-SUB */
    uint8_t splt_freq;   /* 0..127 crossover freq */
    uint8_t lo_byp;      /* 0/1: bypass Insert 2/3 on low band */
    uint8_t convl_ir;    /* 0..7 */
    uint8_t convl_damp;  /* 0..100 */
    uint8_t nn_model;    /* 0=NN-TUBE, 1=NN-TAPE, 2=NN-TRANS, 3=NN-FUZZ, 4=NN-CRISP/CUSTOM */
    uint8_t nn_drive;    /* 0..100 */
    uint8_t nn_bias;     /* 0..100 */
    uint8_t inited;
} ul_ins_v100_t;

static ul_ins_v100_t ul_ins_v100[NTRK] __attribute__((section(".pool")));

/* -------------------------------------------------------------------------
 * 5. SCENE MATRIX 4x4 (op 123)
 * ------------------------------------------------------------------------- */
#define UL_SMAT4_SCENES 4u

typedef struct {
    uint8_t clip_pat[NTRK][UL_SMAT4_SCENES]; /* 0 = empty/keep, 1..127 = pattern slot */
    uint8_t playing_col[NTRK];               /* 0..3 or 0x7F = stopped */
    uint8_t queued_col[NTRK];                /* 0..3 or 0x7F = none */
    uint8_t active_scene;                    /* 0..3 or 0x7F = none */
    uint8_t quant;                           /* 0=OFF, 1=1/4, 2=1BAR, 3=2BAR, 4=4BAR */
    uint8_t inited;
} ul_scene_mat_t;

static ul_scene_mat_t ul_scene_mat __attribute__((section(".pool")));

/* -------------------------------------------------------------------------
 * 6. #63 USER DSP & IT_USER Bridge Config (op 124)
 * ------------------------------------------------------------------------- */
typedef struct {
    uint8_t  synth_p[8]; /* 0..127 mirrored to P_E0..P_E7 when on ENGI_USERDSP */
    uint8_t  ins_p[8];   /* 0..127 for IT_USER */
    uint16_t prog_hash;  /* 14-bit DSP program hash */
    uint8_t  bypass;     /* 0/1 */
    uint8_t  inited;
} ul_user_dsp_cfg_t;

static ul_user_dsp_cfg_t ul_user_dsp_cfg[NTRK] __attribute__((section(".pool")));

/* Prototypes implemented in ul_v100_serum2.c */
static void ul_v100_ensure_defaults(void);
static void ul_lfo_v100_ensure(uint32_t ti, uint32_t li);
static void ul_lfo_v100_set_preset(uint32_t ti, uint32_t li, uint32_t preset);
static void ul_lfo_v100_tick(uint32_t ti, uint32_t li, int32_t rate_p, uint32_t ph, int32_t wave);
static int32_t ul_lfo_v100_wave_lorenz(uint32_t ti, uint32_t li, uint32_t ph);
static int32_t ul_lfo_v100_wave_rossler(uint32_t ti, uint32_t li, uint32_t ph);
static int32_t ul_lfo_v100_wave_path2d(uint32_t ti, uint32_t li, uint32_t ph);
static int32_t ul_lfo_v100_get_pathx(uint32_t ti);
static int32_t ul_lfo_v100_get_pathy(uint32_t ti);
static int32_t ul_lfo_v100_get_chaos(uint32_t ti);

static void ul_draw_flt_ensure(uint32_t ti);
static void ul_draw_flt_set_band(uint32_t ti, uint32_t band, uint8_t gain_p50, uint8_t q);
static void ul_draw_flt_process(uint32_t ti, int32_t *buf, int32_t *sd, uint32_t n);

static void ul_ins_v100_ensure(uint32_t ti);
static void ul_nn_set_custom_weights(const float w1[4][2], const float b1[4],
                                     const float w2[4], float skip);
static void ul_nn_reset_custom_weights(void);
static void ul_scene_mat_ensure(void);
static uint32_t ul_scene_mat_launch_clip(uint32_t ti, uint32_t col);
static uint32_t ul_scene_mat_launch_scene(uint32_t scene);
static uint32_t ul_scene_mat_stop_trk(uint32_t ti);
static void ul_user_dsp_ensure(uint32_t ti);

#endif /* UNLEASHED_UL_V100_SERUM2_H */
