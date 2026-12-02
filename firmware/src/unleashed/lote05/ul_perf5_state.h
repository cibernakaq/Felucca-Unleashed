/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 05 (v0.22) State & Data Model:
 *   - XYZ Touch Matrix with HOLD freeze, slew interpolation & 3 quick direct mappings + SM_SRC_PADX/Y/Z
 *   - MI Warps 20-Band Polyphonic Vocoder with Inter-Track Sidechain (T1..T4) & Host ain1 Audio-In */
#ifndef UNLEASHED_UL_PERF5_STATE_H
#define UNLEASHED_UL_PERF5_STATE_H

#define UL_AIN_LEN 4096u

enum {
    VOC_OFF = 0,
    VOC_T1  = 1,
    VOC_T2  = 2,
    VOC_T3  = 3,
    VOC_T4  = 4,
    VOC_EXT = 5,
    VOC_SRC_N = 6
};

#define VOC_F_MUTE_MOD 1u

typedef struct {
    int8_t  x_off;     /* -64..+63 (0 stored = center 64 = zero mod) */
    int8_t  y_off;     /* -64..+63 */
    uint8_t z;         /* 0..127 unipolar pressure/Z */
    uint8_t hold;      /* 0=live/release, 1=freeze texture */
    uint8_t x_dst;     /* direct quick destination (SM_DST_*) */
    uint8_t y_dst;
    uint8_t z_dst;
    int8_t  x_amt;     /* -100..+100 */
    int8_t  y_amt;
    int8_t  z_amt;
    uint8_t slew;      /* 0..100 smooth time */
} ul_xyz_trk_t;

typedef struct {
    uint8_t src;       /* VOC_OFF .. VOC_EXT */
    uint8_t mix;       /* 0..100% wet/dry vocoder balance */
    int8_t  formant;   /* -50..+50 formant shift */
    uint8_t release;   /* 0..100 band envelope release/attack clarity */
    int8_t  mod_gain;  /* -50..+50 dB-style modulator trim */
    uint8_t flags;     /* bit 0: VOC_F_MUTE_MOD */
} ul_voc_trk_t;

/* .pool state (all zero = zero CPU & bit-identical defaults) */
static ul_xyz_trk_t ul_xyz_cfg[NTRK] __attribute__((section(".pool")));
static ul_voc_trk_t ul_voc_cfg[NTRK] __attribute__((section(".pool")));
static int32_t      ul_xyz_cur[NTRK][3]; /* slewed Q15 outputs: X(-32767..+32767), Y(-32767..+32767), Z(0..32767) */
static uint8_t      ul_xyz_latched[NTRK];

/* Inter-track modulator buffer & host audio-in (ain1) ring */
static int32_t  ul_voc_trk_buf[NTRK][CTL] __attribute__((section(".pool")));
static int32_t  ul_voc_ext_buf[CTL];
static int16_t  ul_ain_ring[UL_AIN_LEN] __attribute__((section(".pool")));
static uint32_t ul_ain_w, ul_ain_r;
static int16_t  ul_voc_telem[NTRK];

static inline void ul_ain_push_stereo(const int16_t *st, uint32_t frames)
{
    uint32_t i;
    if (!st || !frames) return;
    for (i = 0u; i < frames; i++) {
        int32_t m = ((int32_t)st[2u * i] + (int32_t)st[2u * i + 1u]) >> 1;
        ul_ain_ring[ul_ain_w & (UL_AIN_LEN - 1u)] = (int16_t)(m > 32767 ? 32767 : (m < -32767 ? -32767 : m));
        ul_ain_w++;
    }
}

static void ul_xyz_block_tick(uint32_t ti);
static void ul_ain_consume_block(uint32_t n);
static void ul_vocoder_track_process(uint32_t ti, int32_t *b, int32_t *d, uint32_t n);
static void ul_voc_track_hook(uint32_t ti, int32_t *b, int32_t *d, uint32_t n);
static int  ul_voc_mod_muted(uint32_t ti);
static void ul_voc_clear_buf(uint32_t ti, uint32_t n);

#endif /* UNLEASHED_UL_PERF5_STATE_H */
