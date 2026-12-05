/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 17 (Carril 3A) ModPro State & Data Model:
 *   - 2 Komplex Morph LFOs per track (LFO 3 & LFO 4): Shape A/B morph + Entropy chaos
 *   - Track Flavour Macro (0..100%): subtle analog saturation, micro-drift & cutoff warmth
 *   - Per-Note Parameter Locks (ul_nlock): up to 24 rules/track with O(1) note LUT */
#ifndef UNLEASHED_UL_MODPRO_STATE_H
#define UNLEASHED_UL_MODPRO_STATE_H

#define UL_KMPX_N    2u
#define UL_NLOCK_MAX 24u

enum {
    KMPX_SINE = 0,
    KMPX_TRI,
    KMPX_SAW,
    KMPX_SQR,
    KMPX_EXP,
    KMPX_STEP,
    KMPX_CHAO,
    KMPX_FOLD,
    KMPX_SHP_N
};

typedef struct {
    uint8_t shape_a; /* KMPX_SINE..KMPX_FOLD */
    uint8_t shape_b; /* KMPX_SINE..KMPX_FOLD */
    uint8_t morph;   /* 0..100% morph between shape_a and shape_b */
    uint8_t entropy; /* 0..100% organic drift/chaos */
    uint8_t rate;    /* 0..127 */
    uint8_t sync;    /* 0 = FREE, 1..10 = LSYNC_DIV */
    uint8_t phase;   /* 0..127 start phase */
    uint8_t rsv;
} ul_kmpx_cfg_t;

typedef struct {
    uint32_t ph;
    uint32_t rng;
    int32_t  drift_q15;
    int32_t  chaos_q15;
} ul_kmpx_rt_t;

typedef struct {
    uint8_t note;    /* 0..127 MIDI note */
    int8_t  cut_off; /* -64..+63 */
    int8_t  res_off; /* -64..+63 */
    int8_t  env_off; /* -64..+63 */
    int8_t  pan_off; /* -64..+63 */
    int8_t  tune_st; /* -24..+24 */
    uint8_t active;  /* 0 = empty, 1 = active */
    uint8_t rsv;
} ul_nlock_rule_t;

/* Persistence & runtime state in .pool */
static ul_kmpx_cfg_t   ul_kmpx_cfg[NTRK][UL_KMPX_N] __attribute__((section(".pool")));
static ul_kmpx_rt_t    ul_kmpx_rt[NTRK][UL_KMPX_N]  __attribute__((section(".pool")));
static int16_t         ul_kmpx_out[NTRK][UL_KMPX_N] __attribute__((section(".pool")));
static uint8_t         ul_flav_cfg[NTRK]            __attribute__((section(".pool")));
static int32_t         ul_flav_lp[NTRK]             __attribute__((section(".pool")));
static uint32_t        ul_flav_drift_ph[NTRK]       __attribute__((section(".pool")));
static ul_nlock_rule_t ul_nlock[NTRK][UL_NLOCK_MAX] __attribute__((section(".pool")));
static int8_t          ul_nlock_lut[NTRK][128]      __attribute__((section(".pool")));
static uint8_t         ul_nlock_has[NTRK]           __attribute__((section(".pool")));
static uint8_t         ul_modpro_inited             __attribute__((section(".pool")));

/* Transient per-block modulation offsets (cleared each block) */
static int8_t          ul_kmpx_mrp_off[NTRK];
static int8_t          ul_kmpx_ent_off[NTRK];
static int8_t          ul_flav_mod_off[NTRK];

/* Deterministic SysEx reply buffer for ED_CRV ops 90..95 */
static uint8_t         ul_modpro_syx_rep[32];
static uint8_t         ul_modpro_syx_len;
static uint8_t         ul_modpro_ui_dirty;

/* UI selection state shared with SysEx/Touch diagnostics */
static uint8_t         ul_kmpx_ui_sel[NTRK];
static uint8_t         ul_kmpx_ui_mode[NTRK];
static uint8_t         ul_nlock_ui_note[NTRK];
static uint8_t         ul_nlock_ui_oct[NTRK];
static uint8_t         ul_nlock_ui_page[NTRK];

/* Forward declarations (implemented in lote17/ul_modpro.c) */
static void    ul_modpro_ensure_defaults(void);
static void    ul_modpro_block_tick(uint32_t ti);
static int32_t ul_kmpx_q15(uint32_t ti, uint32_t idx);
static int32_t ul_flav_q15(uint32_t ti);
static int32_t ul_flav_eff(uint32_t ti);
static void    ul_modpro_flavour_block(uint32_t ti, int32_t *buf, uint32_t n);
static void    ul_modpro_voice_nudge(uint32_t ti, uint32_t vi, vmod_t *m);
static void    ul_nlock_rebuild_lut(uint32_t ti);
static int32_t ul_nlock_set(uint32_t ti, uint8_t note, int8_t cut_off, int8_t res_off,
                            int8_t env_off, int8_t pan_off, int8_t tune_st);
static void    ul_nlock_clear_note(uint32_t ti, uint8_t note);
static void    ul_nlock_clear_track(uint32_t ti);
static void    ul_nlock_apply_voice(const track_t *t, const voice_t *v, vmod_t *m, int8_t *vpan);
static void    ul_modpro_voice_hook(const track_t *t, const voice_t *v, vmod_t *m, int8_t *vpan);
static int     ul_modpro_sysex(uint32_t op, const uint8_t *d, uint32_t len);

#endif /* UNLEASHED_UL_MODPRO_STATE_H */
