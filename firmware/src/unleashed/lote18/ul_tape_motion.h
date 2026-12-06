/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Lote 5 Carril 5B:
 *   Clean-room A22-inspired 4-Track Synchronized Tape Knob Motion Recorder (SAVE > TAPE MOT)
 *   - 4 automation lanes per track: FILT, TIMB, MOD, FX
 *   - 32 quantized steps per loop synced to transport & BPM (1BAR=16, 2BAR=32, 4BAR=64 sub-sampled)
 *   - Linear interpolation between steps for zipper-free parameter sweeps
 *   - Zero-cost bit-identical bypass when OFF or lane empty
 */
#ifndef UNLEASHED_UL_TAPE_MOTION_H
#define UNLEASHED_UL_TAPE_MOTION_H

#include <stdint.h>

#define UL_TAPE_LANES   4u
#define UL_TAPE_STEPS   32u
#define UL_TAPE_BAK_MAX 12u

enum {
    UL_TAPE_LANE_FILT = 0,
    UL_TAPE_LANE_TIMB = 1,
    UL_TAPE_LANE_MOD  = 2,
    UL_TAPE_LANE_FX   = 3
};

enum {
    UL_TAPE_OFF  = 0, /* BYPASS: 100% bit-identical */
    UL_TAPE_PLAY = 1, /* Smooth interpolated playback */
    UL_TAPE_REC  = 2, /* ARM + OVERDUB: plays existing lanes while recording live turns */
    UL_TAPE_MODE_N
};

enum {
    UL_TAPE_LEN_1BAR = 0, /* 16 steps (1 bar of 16ths) */
    UL_TAPE_LEN_2BAR = 1, /* 32 steps (2 bars of 16ths) */
    UL_TAPE_LEN_4BAR = 2, /* 64 steps sub-sampled into 32 tape steps (8ths) */
    UL_TAPE_LEN_N
};

typedef struct {
    int8_t   val[UL_TAPE_LANES][UL_TAPE_STEPS]; /* -64..+63 normalized bipolar offset */
    uint32_t written[UL_TAPE_LANES];            /* bit s = 1 when step s holds recorded motion */
    uint8_t  mode;                              /* UL_TAPE_OFF, UL_TAPE_PLAY, UL_TAPE_REC */
    uint8_t  len_mode;                          /* UL_TAPE_LEN_1BAR..UL_TAPE_LEN_4BAR */
    uint8_t  sel_lane;                          /* 0..3 selected lane in HUD */
    uint8_t  depth;                             /* 0..100 (%) modulation depth */
    uint8_t  rec_latch;                         /* bitmask of lanes latched in active REC pass */
    int8_t   last_rec[UL_TAPE_LANES];           /* last recorded offset per latched lane */
    uint8_t  rec_pid[UL_TAPE_LANES];            /* P_* id latched on lane (0xFF = none) */
    uint8_t  rec_mac[UL_TAPE_LANES];            /* ul_mac_v idx latched on lane (0xFF = none) */
    int16_t  rec_base_p[UL_TAPE_LANES];         /* baseline value of rec_pid before REC turn */
    int8_t   rec_base_m[UL_TAPE_LANES];         /* baseline value of rec_mac before REC turn */
    uint8_t  rsv[2];
} ul_tape_trk_t;

typedef struct {
    uint32_t pos_samp;                          /* sample position inside current step */
    uint8_t  step;                              /* current tape step 0..31 */
    uint8_t  was_playing;                       /* edge detector for transport start/stop */
    uint8_t  bak_n;                             /* saved p[] entries in current block */
    uint8_t  bak_id[UL_TAPE_BAK_MAX];           /* P_* parameter IDs modified this block */
    int16_t  bak_val[UL_TAPE_BAK_MAX];          /* original t->p[] values before block mod */
    int16_t  out_q8[UL_TAPE_LANES];             /* smoothed Q8 output (-64*256..+63*256) */
    uint16_t phase_q15;                         /* 0..32767 loop phase for reel HUD */
    int8_t   touch_prev_step;                   /* -1 or last step touched for stroke fill */
    int8_t   touch_prev_val;                    /* last value touched for stroke fill */
} ul_tape_rt_t;

/* .pool state (zero-initialized at boot = bit-identical OFF bypass) */
static ul_tape_trk_t ul_tape_cfg[NTRK] __attribute__((section(".pool")));
static ul_tape_rt_t  ul_tape_rt[NTRK]  __attribute__((section(".pool")));
static uint8_t       ul_tape_inited    __attribute__((section(".pool")));

/* Forward declarations (implemented in lote18/ul_tape_motion.c) */
static void     ul_tape_ensure_defaults(void);
static uint32_t ul_tape_nsteps(const ul_tape_trk_t *cfg);
static void     ul_tape_set_mode(uint32_t ti, uint8_t new_mode);
static void     ul_tape_clear_lane(uint32_t ti, uint32_t lane);
static void     ul_tape_clear_track(uint32_t ti);
static void     ul_tape_capture_snapshot(uint32_t ti);
static void     ul_tape_record_step(uint32_t ti, uint32_t lane, uint32_t step, int8_t offset);
static void     ul_tape_on_param_edit(track_t *t, uint32_t pid, int32_t old_val, int32_t new_val);
static void     ul_tape_on_macro_edit(uint32_t ti, uint32_t mac_idx, int32_t old_val, int32_t new_val);

static __attribute__((noinline)) void ul_tape_block_end(track_t *t, uint32_t ti);
static __attribute__((noinline)) void ul_tape_block_tick(track_t *t, uint32_t ti, uint32_t n);

static int  ul_tape_sysex_exec(uint32_t op, const uint8_t *d, uint32_t len,
                               uint8_t *out, uint32_t max_out, uint32_t *out_len);
static int  ul_tape_sysex_emit(uint32_t op, const uint8_t *d, uint32_t len,
                               void (*emit)(uint32_t));
#define ul_tape_sysex(op, d, len) (ul_tape_sysex_emit((op), (d), (len), ed_b) ? (ui.force = 1, 1) : 0)

#endif /* UNLEASHED_UL_TAPE_MOTION_H */
