/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 02 (v0.19) State & Data Model:
 *   - Audio-Rate Filter FM (per-sample Twin Filter modulation up to +-48 st)
 *   - Polyphonic Ring Mod + ADAA Wavefolder per voice (after sst-waveshapers)
 *   - Tides2 PolySlopeGenerator (AD / AR / LOOP / AUDIO kHz 1V/oct, MIT pichenettes)
 *   - Nonlinear ZDF & Z-Plane Twin Filters (OB-Xd 12/24, K35, Diode, Airwindows Z-Plane, Comb-) */
#ifndef UNLEASHED_UL_AR_STATE_H
#define UNLEASHED_UL_AR_STATE_H

enum {
    AR_FMS_OFF = 0,
    AR_FMS_OSC,     /* Pre-filter audio of the voice itself */
    AR_FMS_SUB,     /* Sub-oscillator / dedicated aux sine-tri oscillator */
    AR_FMS_TIDES,   /* Tides2 PolySlopeGenerator per-sample output */
    AR_FMS_NOISE,   /* White noise source for Filter FM / Ring Mod */
    AR_FMS_N
};

enum {
    T2M_CLASSIC = 0, /* Stock DUELL Cycle Env (0 = bit-exact backward compat) */
    T2M_AD,          /* Tides2 Attack-Decay one-shot */
    T2M_AR,          /* Tides2 Attack-Release held while v->gate */
    T2M_LOOP,        /* Tides2 continuous LFO / cycling slope */
    T2M_AUDIO,       /* Tides2 audio-rate oscillator (~20 Hz .. 10 kHz, 1V/oct) */
    T2M_N
};

enum {
    AR_SHP_FOLD = 0, /* Surge FolderADAA<4> (0 = Lote 02 bit-identical default) */
    AR_SHP_ASYM,     /* Surge Asymmetric Diode / Tube */
    AR_SHP_SIN,      /* Surge Sin West-Coast Fold */
    AR_SHP_WEST,     /* Surge Dual West-Coast Wavefolder */
    AR_SHP_CHEB,     /* Surge Chebyshev Harmonic Shaper */
    AR_SHP_SOFT,     /* Surge Cubic ADAA Soft Clipper */
    AR_SHP_N
};

typedef struct {
    uint8_t fm_src;    /* AR_FMS_* */
    int8_t  fm_amt;    /* -100..+100%: audio-rate Filter FM depth */
    uint8_t fold_amt;  /* 0..100%: ADAA wavefolder intensity */
    uint8_t ring_amt;  /* 0..100%: per-voice audio-rate Ring Mod depth */
    uint8_t t2_mode;   /* T2M_* (0 = CLASSIC DUELL passthrough) */
    uint8_t t2_shape;  /* 0..100: slope curve (0=exp, 50=lin, 100=log) */
    uint8_t t2_slope;  /* 0..100: symmetry/tilt (pw = slope/100) */
    uint8_t t2_smooth; /* 0..100: <50 = 2-pole smooth LP, >50 = Tides wavefold */
    uint8_t t2_ktrk;   /* 0..100%: pitch key tracking for Tides2 */
    int8_t  t2_tune;   /* -60..+60: semitone/rate tuning offset */
    uint8_t fold_type; /* AR_SHP_* (uses previously reserved byte 0; size unchanged) */
    uint8_t bit_crush; /* 0..127: Digital Former bit-depth / sample-rate decimation (0=bypass) */
} ul_ar_trk_t;
_Static_assert(sizeof(ul_ar_trk_t) == 12u, "ul_ar_trk_t: zero struct size change");

typedef struct {
    /* Tides2 voice phase + filters */
    float phase;
    float next_blep;
    float lp1, lp2;
    float env_y;
    uint32_t aux_ph;
    uint32_t rng;
    /* ZDF nonlinear & Z-Plane biquad states */
    float s1, s2, s3, s4;
    float fb1, fb2, fb3;
    float z_s1[4], z_s2[4];
    /* ADAA prev state & Digital Former bitcrush state */
    float adaa_x1, adaa_ad1;
    float crush_hold;
    uint8_t crush_cnt;
    uint8_t last_gate;
    uint8_t active_ar;
} ul_zdf_voice_t;

static ul_ar_trk_t    ul_ar_cfg[NTRK] __attribute__((section(".pool")));
static ul_zdf_voice_t ul_zdf_v[NTRK][NVOICE] __attribute__((section(".pool")));
static float          ul_t2_blk[NTRK][NVOICE][CTL] __attribute__((section(".pool")));

#endif /* UNLEASHED_UL_AR_STATE_H */
