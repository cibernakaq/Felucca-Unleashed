/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote L3: #55 HYPER8 — 8-Operator Hybrid FM / PM / PW-Mod / HTE-Sync / PD1-3 / Algo-Morph Synth */
#ifndef UNLEASHED_UL_HYPER8_STATE_H
#define UNLEASHED_UL_HYPER8_STATE_H

#define H8_NOP    8u
#define H8_POLY   16u
#define H8_NALG   32u
#define H8_MORPH_SLOTS 8u

#ifndef H8_WAVE_WT
#define H8_WAVE_WT 1
#endif
#ifndef H8_KERNEL_EXT
#define H8_KERNEL_EXT 1
#endif

enum {
    H8M_PM = 0,    /* Phase Modulation */
    H8M_FM,        /* True Linear Frequency Modulation */
    H8M_PW,        /* Pulse-Width / Duty Phase Warping on any waveform */
    H8M_SYNC,      /* Edge Hard-Sync driven by modulator phase wrap */
    H8M_PD1,       /* Phase Distortion Square/Pulse resonant knee */
    H8M_PD2,       /* Phase Distortion Sawtooth asymmetry */
    H8M_PD3,       /* Phase Distortion Double-Pulse/Formant */
    H8M_N
};

enum {
    H8W_SINE = 0,
    H8W_TRI,
    H8W_SAW,
    H8W_SQR,
    H8W_HALF,
    H8W_ABS,
    H8W_QUART,
    H8W_PULSE,
    H8W_BENT,      /* Asymmetric bent sine */
    H8W_HOLLOW,    /* Odd-harmonic organ hollow wave */
    H8W_SUPERSW,   /* Harmonic rich saw blend */
    H8W_NOISE,     /* Deterministic crisp noise */
#if H8_WAVE_WT
    H8W_KFOLD,     /* K-FOLD: Iridium Kernel self-warped sine-fold */
    H8W_KHYPR,     /* K-HYPR: Iridium Kernel rich asymmetric harmonic operator */
#endif
    H8W_N
};

typedef struct {
    uint8_t wave;      /* H8W_* */
    uint8_t mode;      /* H8M_* | (bit7: fixed_freq) */
    uint8_t coarse;    /* ratio step 0..31 (0 = 0.5x, 1 = 1x, 2 = 2x, ...) or fixed freq band */
    uint8_t fine;      /* 0..99 (+detune factor) */
    uint8_t level;     /* 0..127 */
    uint8_t env_lvl;   /* 0..127 envelope target level bias */
    uint8_t adsr[4];   /* A, D, S, R 0..127 */
    uint8_t vel_sens;  /* 0..127 */
    uint8_t delay;     /* 0..127: 0..2s pre-attack delay */
    uint8_t hold;      /* 0..127: 0..2s peak hold before decay */
    uint8_t env_loop;  /* 0=OFF, 1=STAGE (D->A), 2=FULL (A..D while gate held) */
    uint8_t env_quant; /* 0..15: 0=OFF, 1..15=step-quantize env to N discrete amplitude steps */
} h8_op_t;

typedef struct {
    uint8_t active_custom;                 /* 0 = use preset template/morph, 1 = custom 8x8 matrix */
    uint8_t morph_algs[H8_MORPH_SLOTS];    /* 8 algorithm template IDs (0..H8_NALG-1) */
    uint8_t mat[H8_NOP][H8_NOP];           /* [dst][src] modulation depth 0..127 */
    uint8_t direct_out[H8_NOP];            /* 0..127 explicit carrier/Direct-Out level */
    h8_op_t op[H8_NOP];
#if H8_KERNEL_EXT
    uint8_t kernel_fb;                     /* 0..127: Kernel per-op cross-feedback boost (0 = bit-exact classic) */
#endif
} ul_h8_trk_t;

static ul_h8_trk_t ul_h8_cfg[NTRK] __attribute__((section(".pool")));

#endif /* UNLEASHED_UL_HYPER8_STATE_H */
