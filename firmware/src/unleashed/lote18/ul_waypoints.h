/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Lote 18 (Wave 4 Track 4C) State & Interfaces:
 *   1. Vector Waypoints (Seeds-style 4-corner A/B/C/D bilinear morph + Orbit LFO)
 *   2. HYPER8 Curated Macro Templates (8 templates x 5 non-destructive macro pots)
 *   3. Smart Musical Explorer (ul_mut_smart_apply: bounded FX & ENV style presets)
 *   4. ED_CRV SysEx Opcodes 108 (Waypoints), 109 (H8 Macros), 110 (Smart Explorer) */
#ifndef UNLEASHED_UL_WAYPOINTS_H
#define UNLEASHED_UL_WAYPOINTS_H

#include <stdint.h>

#define UL_WP_CORNERS 4u
#define UL_WP_TRAIL_N 8u
#define UL_FAV_N      8u

enum {
    UL_WP_ORB_CIRCLE = 0,
    UL_WP_ORB_FIG8,
    UL_WP_ORB_DIAMOND,
    UL_WP_ORB_WANDER,
    UL_WP_ORB_N
};

typedef struct {
    int16_t e[8];                   /* P_E0..P_E7 */
    int16_t atk, dec, sus, rel;     /* P_ATK..P_REL */
    int16_t ed_flt, ed_pit, ed_shp; /* P_ED_FLT, P_ED_PIT, P_ED_SHP */
    int16_t dist, chor, dly, rev;   /* P_DIST, P_CHOR, P_DLY, P_REV */
    uint8_t f2_cut;                 /* duell F2 cutoff (0..127) */
    uint8_t f2_res;                 /* duell F2 resonance (0..127) */
    uint8_t valid;                  /* 1 = populated/captured */
    uint8_t rsv;
} ul_wp_corner_t;

typedef struct {
    ul_wp_corner_t corner[UL_WP_CORNERS];
    uint8_t x;                      /* 0..127 (0=A/C, 127=B/D) */
    uint8_t y;                      /* 0..127 (0=A/B, 127=C/D) */
    uint8_t active;                 /* 0=idle, 1=live morphing enabled */
    uint8_t orbit_on;               /* 0=off, 1=Vector Orbit LFO enabled */
    uint8_t orbit_rate;             /* 0..127 */
    uint8_t orbit_amt;              /* 0..100 (%) */
    uint8_t orbit_shape;            /* UL_WP_ORB_* */
    uint8_t sel_corner;             /* 0..3 selected corner for capture/inspect */
    uint8_t eff_x;                  /* effective X after orbit modulation (0..127) */
    uint8_t eff_y;                  /* effective Y after orbit modulation (0..127) */
    uint8_t trail_x[UL_WP_TRAIL_N];
    uint8_t trail_y[UL_WP_TRAIL_N];
    uint8_t trail_head;
    uint8_t eng_sig;                /* last engine seeded for defaults */
} ul_wp_trk_t;

typedef struct {
    uint32_t ph;
    uint32_t trail_div;
} ul_wp_rt_t;

typedef struct {
    int16_t p[8];                   /* P_E0..P_E7 */
    int16_t atk, dec, sus, rel;     /* P_ATK..P_REL */
    int16_t ed_flt, ed_pit, ed_shp; /* P_ED_FLT, P_ED_PIT, P_ED_SHP */
    uint8_t valid;                  /* 1 = populated */
    uint8_t eng;                    /* track engine index (0..NENGINES-1) */
    uint8_t f2_cut;                 /* duell F2 cutoff (0..127) */
    uint8_t f2_res;                 /* duell F2 resonance (0..127) */
    uint8_t wp_x;                   /* Waypoints X (0..127) */
    uint8_t wp_y;                   /* Waypoints Y (0..127) */
    uint8_t preset;                 /* track preset index */
    uint8_t rsv;
    char    label[10];              /* quick performance tag */
} ul_fav_slot_t;

#define UL_H8_TMPL_N    8u
#define UL_H8_TMPL_POTS 5u

enum {
    H8T_CUSTOM = 0,
    H8T_POLY_BRASS,
    H8T_DX_BELLS,
    H8T_ACID_FM,
    H8T_GLASS_PAD,
    H8T_WOOD_PERC,
    H8T_CHOIR_AIR,
    H8T_METL_IND
};

typedef struct {
    uint8_t tmpl;                   /* H8T_CUSTOM..H8T_METL_IND (0..7) */
    int8_t  pot[UL_H8_TMPL_POTS];   /* -64..+63: TIMBRE, BITE/FB, SPACE/PW, PUNCH/ENV, MOTION/DTN */
    int16_t base_e[8];              /* non-destructive baseline P_E0..P_E7 */
    int16_t base_env[4];            /* non-destructive baseline P_ATK..P_REL */
    int16_t app_e[8];               /* last applied P_E0..P_E7 */
    int16_t app_env[4];             /* last applied P_ATK..P_REL */
    uint8_t base_valid;             /* 1 = baseline snapshot valid */
    uint8_t sel_pot;                /* 0..4 UI focus pot */
} ul_h8_tmpl_trk_t;

enum {
    UL_SMART_FX = 0,
    UL_SMART_ENV = 1,
    UL_SMART_BOTH = 2
};

enum {
    UL_SFX_CLEAN_TAPE = 0,
    UL_SFX_LUSH_HALL,
    UL_SFX_DUB_SPACE,
    UL_SFX_GRITTY,
    UL_SFX_SHIMMER,
    UL_SFX_N
};

enum {
    UL_SENV_PLUCK = 0,
    UL_SENV_STAB,
    UL_SENV_PAD,
    UL_SENV_SWELL,
    UL_SENV_ORGAN,
    UL_SENV_N
};

/* Runtime & state arrays in .pool */
static ul_wp_trk_t      ul_wpt_cfg[NTRK]     __attribute__((section(".pool")));
static ul_wp_rt_t       ul_wp_rt[NTRK]       __attribute__((section(".pool")));
static ul_h8_tmpl_trk_t ul_h8_tmpl_cfg[NTRK] __attribute__((section(".pool")));
static ul_fav_slot_t    ul_fav_slots[UL_FAV_N] __attribute__((section(".pool")));
static uint8_t          ul_fav_active[NTRK]  __attribute__((section(".pool")));
static uint32_t         ul_mut_smart_rng     __attribute__((section(".pool")));
static uint8_t          ul_wp_inited         __attribute__((section(".pool")));

static uint8_t ul_wp_ui_sub[NTRK];
static uint8_t ul_wp_fav_mode;
static uint8_t ul_fav_save_arm;
static uint8_t ul_fav_sel;
static uint8_t ul_fav_down_pad_p1;
static uint16_t ul_fav_hold_ticks;
static uint8_t ul_h8_tmpl_ui_bank[NTRK];
static uint8_t ul_mut_smart_fx_sel[NTRK];
static uint8_t ul_mut_smart_env_sel[NTRK];

/* Forward declarations (implemented in lote18/ul_waypoints.c) */
static void ul_wp_ensure_defaults(void);
static void ul_wp_seed_corners(uint32_t ti);
static void ul_wp_capture(uint32_t ti, uint32_t corner);
static void ul_wp_apply_xy(uint32_t ti, uint8_t x, uint8_t y);
static void ul_wp_apply(uint32_t ti);
static void ul_wp_orbit_tick(uint32_t ti);
static void ul_wp_block_tick(uint32_t ti);

static void ul_fav_save(uint32_t ti, uint32_t slot, const char *label);
static int  ul_fav_recall(uint32_t ti, uint32_t slot);
static void ul_wp_set_mode(uint8_t fav_mode);

static void ul_h8_tmpl_reset(uint32_t ti);
static void ul_h8_tmpl_apply(uint32_t ti);
static void ul_h8_tmpl_set(uint32_t ti, uint8_t tmpl, const int8_t *pots);

static void ul_mut_smart_apply(track_t *t, uint32_t kind, uint32_t style, uint32_t amt_127);

static int  ul_wp_sysex_exec(uint32_t op, const uint8_t *d, uint32_t len,
                             uint8_t *out, uint32_t max_out, uint32_t *out_len);
static int  ul_wp_sysex_emit(uint32_t op, const uint8_t *d, uint32_t len,
                             void (*emit)(uint32_t));
#define ul_wp_sysex(op, d, len) (ul_wp_sysex_emit((op), (d), (len), ed_b) ? (ui.force = 1, 1) : 0)

#endif /* UNLEASHED_UL_WAYPOINTS_H */
