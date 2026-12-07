/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Engine #50 GRNSM (GrainSampler) — Lote 06 (v0.23):
 *   8 Polyphonic Sample / Granular / WSOLA Stretch / Live Audio-In Modes:
 *     0 SAMPLE   - Chromatic multi-bank PCM sampler w/ programmable loop
 *     1 SCAN     - Position scrub cursor (modulatable via LFO/MSEG/XYZ)
 *     2 CLOUD    - 4-grain overlapping polyphonic ambient cloud
 *     3 HIT      - Transient-locked percussive micro-grain bursts
 *     4 FREEZE   - Infinite stationary harmonic freeze window
 *     5 SPLAT    - Bidirectional scatter grains + harmonic octave spray
 *     6 STRETCH  - WSOLA overlap-add time-stretch decoupled from pitch
 *     7 LIVE IN  - Real-time polyphonic host ain1 sampler/granulator (freeze w/ DENS>=96) */
#ifndef UNLEASHED_ENG_GRNSM_C
#define UNLEASHED_ENG_GRNSM_C

#include "ul_multisample.h"
#include "../ul_wave3_bridge.h"

enum {
    GRM_SAMPLE = 0, GRM_SCAN, GRM_CLOUD, GRM_HIT,
    GRM_FREEZE, GRM_SPLAT, GRM_STRETCH, GRM_LIVEIN,
    GRM_MODE_N
};

static const char *const N_GRN_MODE[GRM_MODE_N] = {
    "SAMPLE", "SCAN", "CLOUD", "HIT", "FREEZE", "SPLAT", "STRTCH", "LIVEIN"
};

#define GRN_SRC_N      13u
#define GRN_PCM_LEN    16384u
#define GRN_POLY_GR    4u

static const char *const N_GRN_SRC[GRN_SRC_N] = {
    "PIANO", "FLUTE", "SAX", "BASS", "VIBES", "HORNS", "STRGS", "LIVEIN",
    "USR1", "USR2", "USR3", "USR4", "SFZ1"
};
static const uint8_t GRN_SET_MAP[7] = { 0u, 2u, 3u, 5u, 6u, 7u, 8u };

/* Decoded linear PCM cache in .pool (7 built-in banks x 16384 x 2 B = 224 KiB) */
static int16_t  grn_bank_pcm[7][GRN_PCM_LEN] __attribute__((section(".pool")));
static uint16_t grn_bank_len[7] __attribute__((section(".pool")));
static int32_t  grn_bank_root16[7] __attribute__((section(".pool")));
static uint32_t grn_bank_rate[7] __attribute__((section(".pool")));

/* Live audio-in snapshot buffer per track for LIVE IN + FREEZE */
static int16_t  grn_live_buf[NTRK][UL_AIN_LEN] __attribute__((section(".pool")));
static uint32_t grn_live_w[NTRK] __attribute__((section(".pool")));

static int ul_usr_capture_livein(uint32_t slot, uint32_t ti, const char *name)
{
    uint32_t i, wp;
    if (slot >= UL_USR_SMP_SLOTS) return 0;
    ti %= NTRK;
    wp = grn_live_w[ti];
    for (i = 0u; i < UL_AIN_LEN; i++)
        ul_usr_pcm[slot][i] = grn_live_buf[ti][(wp + i) & (UL_AIN_LEN - 1u)];
    ul_usr_meta_t *m = &ul_usr_meta[slot];
    m->len      = UL_AIN_LEN;
    m->loop_s   = 0u;
    m->loop_e   = UL_AIN_LEN;
    m->sr_hz    = FS;
    m->rate_q16 = 65536u;
    m->root16   = 60 * 16;
    m->loaded   = 1u;
    m->loop_on  = 0u;
    if (name && name[0]) {
        ul_usr_copy_name(m->name, UL_USR_NAME_LEN, name);
    } else {
        char def[16] = "LIVE_T1.wav";
        def[6] = (char)('1' + ti);
        ul_usr_copy_name(m->name, UL_USR_NAME_LEN, def);
    }
    memset(&ul_usr_pend[slot], 0, sizeof(ul_usr_proj_t));
    return 1;
}

static inline int grn_src_is_usr(uint32_t src)
{
    return src >= 8u && src < 8u + UL_USR_SMP_SLOTS &&
           ul_usr_meta[src - 8u].loaded && ul_usr_meta[src - 8u].len >= 32u;
}

static inline const ul_sfz_zone_t *grn_sfz_zone_for(const voice_t *v)
{
    uint8_t vel = v->mvel ? v->mvel : v->vel;
    const ul_sfz_zone_t *z = ul_sfz_find_zone(v->note, vel);
    if (!z)
        z = ul_sfz_first_loaded_zone();
    return z;
}

typedef struct {
    uint32_t pos_q12;
    uint32_t ph_q12;
    uint32_t len_q12;
    uint32_t t_step_q16;
    int32_t  step_q12;
    int16_t  rev;
    uint8_t  active;
    int8_t   pan;
} grn_grain_t;

static grn_grain_t grn_grains[NTRK][NVOICE][GRN_POLY_GR] __attribute__((section(".pool")));
static int32_t     grn_ic1[NTRK][NVOICE] __attribute__((section(".pool")));
static int32_t     grn_ic2[NTRK][NVOICE] __attribute__((section(".pool")));
static int32_t     grn_fb[NTRK][NVOICE]  __attribute__((section(".pool")));
static int32_t     grn_ic1_r[NTRK][NVOICE] __attribute__((section(".pool")));
static int32_t     grn_ic2_r[NTRK][NVOICE] __attribute__((section(".pool")));
static int32_t     grn_fb_r[NTRK][NVOICE]  __attribute__((section(".pool")));
static adaa1_q15_t grn_adaa[NTRK][NVOICE]   __attribute__((section(".pool")));
static adaa1_q15_t grn_adaa_r[NTRK][NVOICE] __attribute__((section(".pool")));
static uint32_t    grn_spawn_cd[NTRK][NVOICE] __attribute__((section(".pool")));
static uint32_t    grn_scan_q12[NTRK][NVOICE] __attribute__((section(".pool")));
static uint32_t    grn_rng_st = 0x5A3C91D7u;
#if !defined(__PI32V2__)
static float       grn_w3_src[NTRK][GRN_PCM_LEN] __attribute__((section(".pool")));
static const int16_t *grn_w3_ptr[NTRK] __attribute__((section(".pool")));
static uint32_t    grn_w3_len[NTRK] __attribute__((section(".pool")));
static double      grn_w3_pos[NTRK][NVOICE] __attribute__((section(".pool")));
static uint8_t     grn_w3_reset[NTRK][NVOICE] __attribute__((section(".pool")));
#endif

static inline uint32_t grn_rand(void)
{
    grn_rng_st = grn_rng_st * 1664525u + 1013904223u;
    return grn_rng_st;
}

static void grn_ensure_bank(uint32_t b)
{
    uint32_t i, n;
    if (b >= 7u || grn_bank_len[b]) return;
    uint32_t si = GRN_SET_MAP[b];
    if (!smp_set_missing(si)) {
        const smp_set_t *set = &SMP_SETS[si];
        uint32_t zi = set->z0;
        uint32_t best_dist = 999u;
        for (i = 0u; i < set->nz; i++) {
            const smp_zone_t *zc = &SMP_ZONES[set->z0 + i];
            uint32_t mid = (zc->lo + zc->hi) >> 1;
            uint32_t dist = mid > 60u ? mid - 60u : 60u - mid;
            if (zc->n >= 64u && dist < best_dist) {
                best_dist = dist;
                zi = set->z0 + i;
            }
        }
        const smp_zone_t *z = &SMP_ZONES[zi];
        n = z->n > GRN_PCM_LEN ? GRN_PCM_LEN : z->n;
        if (n >= 64u) {
            int32_t pred = 0, idx = 0;
            for (i = 0u; i < n; i++) {
                uint32_t byte = SMP_DATA[z->off + (i >> 1)];
                uint32_t code = (i & 1u) ? (byte >> 4) : (byte & 15u);
                int32_t step = IMA_STEP[(uint32_t)idx <= 88u ? idx : 88u];
                int32_t vd = step >> 3;
                if (code & 4u) vd += step;
                if (code & 2u) vd += step >> 1;
                if (code & 1u) vd += step >> 2;
                pred = clamp(pred + ((code & 8u) ? -vd : vd), -32768, 32767);
                idx = clamp(idx + IMA_IDX[code & 7u], 0, 88);
                grn_bank_pcm[b][i] = (int16_t)pred;
            }
            grn_bank_len[b]    = (uint16_t)n;
            grn_bank_root16[b] = z->root16;
            grn_bank_rate[b]   = z->rate ? z->rate : (22050u << 16) / FS;
            return;
        }
    }
    /* Clean harmonic synth waveform fallback (note 60 = C4) */
    for (i = 0u; i < 4096u; i++) {
        uint32_t ph = i * (1u << 24);
        int32_t sw = ((int32_t)(ph >> 17) - 16384) + (sine_i(ph) >> 1);
        grn_bank_pcm[b][i] = (int16_t)clamp(sw, -32767, 32767);
    }
    grn_bank_len[b]    = 4096u;
    grn_bank_root16[b] = 60 * 16;
    grn_bank_rate[b]   = 65536u;
}

static inline int32_t grn_hann_q15(uint32_t ph_q12, uint32_t t_step_q16)
{
    uint32_t pos = (ph_q12 >> 12) * t_step_q16;
    uint32_t t = pos >> 16;
    if (t >= 256u) return 0;
    int32_t fr = (int32_t)(pos & 0xFFFFu);
    int32_t a = GR_HANN[t], b = GR_HANN[t + 1u];
    return a + (int32_t)(((int64_t)(b - a) * fr) >> 16);
}

static inline int32_t grn_read_pcm_nowrap(const int16_t *pcm, uint32_t len, uint32_t pos_q12, int use_sinc8)
{
    uint32_t i1 = pos_q12 >> 12;
    if (i1 >= len) i1 = 0u;
    uint32_t f_q15 = (pos_q12 & 4095u) << 3;
#if !defined(__PI32V2__)
    if (use_sinc8)
        return ul_sinc8_loop_q15(pcm, 0u, len, i1, f_q15);
#else
    (void)use_sinc8;
#endif
    uint32_t i0 = i1 > 0u ? (i1 - 1u) : (len - 1u);
    uint32_t i2 = (i1 + 1u < len) ? (i1 + 1u) : 0u;
    uint32_t i3 = (i2 + 1u < len) ? (i2 + 1u) : 0u;
    return hermite4_q15((int32_t)f_q15, pcm[i0], pcm[i1], pcm[i2], pcm[i3]);
}

static inline int32_t grn_read_pcm_clamp(const int16_t *pcm, uint32_t len, uint32_t pos_q12, int use_sinc8)
{
    uint32_t i1 = pos_q12 >> 12;
    if (i1 >= len) i1 = len - 1u;
    uint32_t f_q15 = (pos_q12 & 4095u) << 3;
#if !defined(__PI32V2__)
    if (use_sinc8)
        return ul_sinc8_q15(pcm, len, i1, f_q15);
#else
    (void)use_sinc8;
#endif
    uint32_t i0 = i1 > 0u ? (i1 - 1u) : 0u;
    uint32_t i2 = (i1 + 1u < len) ? (i1 + 1u) : (len - 1u);
    uint32_t i3 = (i2 + 1u < len) ? (i2 + 1u) : (len - 1u);
    return hermite4_q15((int32_t)f_q15, pcm[i0], pcm[i1], pcm[i2], pcm[i3]);
}

static void grn_spawn(uint32_t ti, uint32_t vi, uint32_t len, uint32_t center_s,
                      uint32_t glen_s, int32_t step_q12, uint32_t mode, int32_t dens)
{
    uint32_t k, pick = 0u, max_ph = 0u;
    for (k = 0u; k < GRN_POLY_GR; k++) {
        if (!grn_grains[ti][vi][k].active) { pick = k; break; }
        if (grn_grains[ti][vi][k].ph_q12 >= max_ph) {
            max_ph = grn_grains[ti][vi][k].ph_q12;
            pick = k;
        }
    }
    grn_grain_t *g = &grn_grains[ti][vi][pick];
    uint32_t r = grn_rand();
    int32_t jitter = 0;
    if (mode == GRM_CLOUD || mode == GRM_SPLAT) {
        int32_t span = (int32_t)((len * (uint32_t)(16 + dens * 2)) >> 9);
        if (span > 0) jitter = ((int32_t)(r % (uint32_t)(span * 2 + 1)) - span);
    }
    int32_t st = (int32_t)center_s + jitter;
    while (st < 0) st += (int32_t)len;
    st %= (int32_t)len;

    int32_t ratio = step_q12;
    int16_t rev = 0;
    if (mode == GRM_CLOUD && dens > 10) {
        int32_t dt = (int32_t)((r >> 12) & 63u) - 32;
        ratio = (int32_t)(((int64_t)ratio * (4096 + (dt * dens >> 6))) >> 12);
    } else if (mode == GRM_SPLAT) {
        if (((r >> 8) & 127u) < (uint32_t)(dens >> 1)) rev = 1;
        if (((r >> 16) & 127u) < (uint32_t)(dens >> 2))
            ratio = ((r >> 23) & 1u) ? (ratio << 1) : (ratio >> 1);
    }
    if (ratio < 256) ratio = 256;
    if (ratio > 16384) ratio = 16384;

    uint32_t glen = glen_s < 128u ? 128u : glen_s;
    int32_t spread = (mode == GRM_CLOUD || mode == GRM_SPLAT || mode == GRM_FREEZE) ? ((dens >> 2) + 8) : 12;
    g->pos_q12    = (uint32_t)st << 12;
    g->ph_q12     = 0u;
    g->len_q12    = glen << 12;
    g->t_step_q16 = (256u << 16) / glen;
    g->step_q12   = ratio;
    g->rev        = rev;
    g->active     = 1u;
    g->pan        = (int8_t)((pick & 1u ? 1 : -1) * spread);
}

static void grnsm_block(track_t *t)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, av = 0u;
    uint32_t mode = (uint32_t)clamp(t->p[P_E0], 0, GRM_MODE_N - 1);
    uint32_t src  = (uint32_t)clamp(t->p[P_E1], 0, (int32_t)GRN_SRC_N - 1);
    int32_t  dens = clamp(t->p[P_E4], 0, 127);

    if (src < 7u) grn_ensure_bank(src);
    else if (src == 12u && !ul_sfz_first_loaded_zone()) grn_ensure_bank(0u);

    /* Update live ain1 snapshot continuously unless frozen */
    if (!(mode == GRM_FREEZE || (mode == GRM_LIVEIN && dens >= 96))) {
        uint32_t wp = grn_live_w[ti];
        for (i = 0u; i < CTL; i++) {
            grn_live_buf[ti][(wp + i) & (UL_AIN_LEN - 1u)] = ul_ain_ring[(ul_ain_w - CTL + i) & (UL_AIN_LEN - 1u)];
        }
        grn_live_w[ti] = wp + CTL;
    }

    for (i = 0u; i < NVOICE; i++)
        if (t->v[i].active) av++;
    ul_grn_active_v[ti] = (uint8_t)av;
    ul_grn_cur_bank[ti] = (uint8_t)src;
}

static void grnsm_note_on(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, vi = (uint32_t)(v - t->v) % NVOICE, k;
    uint32_t mode = (uint32_t)clamp(t->p[P_E0], 0, GRM_MODE_N - 1);
    uint32_t src = (uint32_t)clamp(t->p[P_E1], 0, (int32_t)GRN_SRC_N - 1);
    uint32_t use_live = (mode == GRM_LIVEIN || src == 7u);
    uint32_t is_usr = (!use_live) && grn_src_is_usr(src);
    const ul_sfz_zone_t *sfz = (!use_live && src == 12u) ? grn_sfz_zone_for(v) : 0;
    if (!is_usr && !sfz) grn_ensure_bank(src < 7u ? src : 0u);

    for (k = 0u; k < GRN_POLY_GR; k++)
        memset(&grn_grains[ti][vi][k], 0, sizeof(grn_grain_t));
    grn_ic1[ti][vi] = grn_ic2[ti][vi] = grn_fb[ti][vi] = 0;
    grn_ic1_r[ti][vi] = grn_ic2_r[ti][vi] = grn_fb_r[ti][vi] = 0;
    grn_adaa[ti][vi].x1 = 0;   grn_adaa[ti][vi].F1 = 0;
    grn_adaa_r[ti][vi].x1 = 0; grn_adaa_r[ti][vi].F1 = 0;
    grn_spawn_cd[ti][vi] = 0u;

    uint32_t len = use_live ? UL_AIN_LEN
                 : (sfz ? sfz->len
                        : (is_usr ? ul_usr_meta[src - 8u].len
                                  : (grn_bank_len[src < 7u ? src : 0u] ? grn_bank_len[src < 7u ? src : 0u] : 4096u)));
    if (!len) len = 4096u;
    uint32_t off_s = sfz ? (sfz->offset < len ? sfz->offset : 0u) : 0u;
    uint32_t span_s = len > off_s ? (len - off_s) : 1u;
    uint32_t start_s = off_s + ((uint32_t)clamp(t->p[P_E2], 0, 127) * (span_s - 1u)) / 127u;
    grn_scan_q12[ti][vi] = start_s << 12;
#if !defined(__PI32V2__)
    grn_w3_pos[ti][vi] = (double)start_s;
    grn_w3_reset[ti][vi] = 1u;
#endif
    v->ph[0] = start_s << 12;
    v->s[0] = 0;
    v->s[1] = 0;
}

static inline int32_t grn_post_sample_val(int32_t dry, int32_t fb_q15, const tsvf_t *fc,
                                          const vmod_t *m, uint32_t i,
                                          int32_t *ic1, int32_t *ic2, int32_t *fbs,
                                          adaa1_q15_t *adaa, int32_t *pk)
{
    if (fb_q15) {
        dry = clamp(dry + mulq15(*fbs, fb_q15), -32767, 32767);
        *fbs = softclip_adaa1(dry, adaa);
    }
    int32_t smp = voice_amp(dry, m, i);
    int32_t v3 = smp - *ic2;
    int32_t v1 = (int32_t)(((int64_t)fc->a1 * *ic1 + (int64_t)fc->a2 * v3) >> 14);
    int32_t v2 = *ic2 + (int32_t)(((int64_t)fc->a2 * *ic1 + (int64_t)fc->a3 * v3) >> 14);
    *ic1 = clamp(v1 + v1 - *ic1, -131072, 131072);
    *ic2 = clamp(v2 + v2 - *ic2, -131072, 131072);
    int32_t y = clamp(v2, -65535, 65535);
    int32_t ay = y < 0 ? -y : y;
    if (ay > *pk) *pk = ay;
    return y;
}

static void grnsm_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, vi = (uint32_t)(v - t->v) % NVOICE, i, k;
    const int16_t *p = t->p;
    uint32_t mode = (uint32_t)clamp(p[P_E0], 0, GRM_MODE_N - 1);
    uint32_t src  = (uint32_t)clamp(p[P_E1], 0, (int32_t)GRN_SRC_N - 1);
    uint32_t use_live = (mode == GRM_LIVEIN || src == 7u);
    uint32_t is_usr = (!use_live) && grn_src_is_usr(src);
    const ul_sfz_zone_t *sfz = (!use_live && src == 12u) ? grn_sfz_zone_for(v) : 0;
    uint32_t is_sfz = (sfz != 0);
    uint32_t uslot  = is_usr ? (src - 8u) : 0u;
    uint32_t rbank  = src < 7u ? src : 0u;
    if (!use_live && !is_usr && !is_sfz) grn_ensure_bank(rbank);

    const int16_t *pcm = use_live ? grn_live_buf[ti]
                       : (is_sfz ? &ul_sfz_pool[sfz->pcm_off]
                                 : (is_usr ? ul_usr_pcm[uslot] : grn_bank_pcm[rbank]));
    uint32_t len = use_live ? UL_AIN_LEN
                 : (is_sfz ? sfz->len
                           : (is_usr ? ul_usr_meta[uslot].len : (uint32_t)grn_bank_len[rbank]));
    if (!len) len = 4096u;

    int32_t start_p = clamp(p[P_E2] + ((m->shape - (64 << 8)) >> 8), 0, 127);
    uint32_t size_s = 180u + (uint32_t)clamp(p[P_E3], 0, 127) * 72u; /* ~4 ms .. 210 ms */
    if (size_s > len) size_s = len;
    int32_t dens = clamp(p[P_E4], 0, 127);
    int32_t root16 = use_live ? (60 * 16)
                   : (is_sfz ? ((int32_t)sfz->pitch_keycenter * 16)
                             : (is_usr ? ul_usr_meta[uslot].root16 : grn_bank_root16[rbank]));
    int32_t tune_c   = is_sfz ? (int32_t)sfz->tune_cents : 0;
    int32_t tune16   = (tune_c * 16) / 100;
    int32_t tune_rem = tune_c * 16 - tune16 * 100;
    uint32_t brate = use_live ? 65536u
                   : (is_sfz ? (sfz->rate_q16 ? sfz->rate_q16 : 65536u)
                             : (is_usr ? (ul_usr_meta[uslot].rate_q16 ? ul_usr_meta[uslot].rate_q16 : 65536u)
                                       : (grn_bank_rate[rbank] ? grn_bank_rate[rbank] : 32768u)));
    int32_t d16 = clamp((m->pitch16 + tune16) - root16, -2304, 1152);
    uint32_t step_q16 = (uint32_t)(((uint64_t)pow2_q16(d16) * brate) >> 16);
    if (tune_rem != 0) {
        int32_t fine_4096 = (tune_rem * 2367) / 16000;
        int32_t adj = (int32_t)(((int64_t)step_q16 * fine_4096) >> 12);
        if ((int32_t)step_q16 + adj > 0)
            step_q16 = (uint32_t)((int32_t)step_q16 + adj);
    }
    int32_t step_q12 = (int32_t)(step_q16 >> 4);
    if (step_q12 < 256) step_q12 = 256;
    if (step_q12 > 32768) step_q12 = 32768;

    uint32_t off_s  = is_sfz ? (sfz->offset < len ? sfz->offset : 0u) : 0u;
    uint32_t span_s = len > off_s ? (len - off_s) : 1u;
    uint32_t center_s = use_live
        ? ((grn_live_w[ti] + UL_AIN_LEN - 256u - (((uint32_t)start_p * (UL_AIN_LEN - 512u)) / 127u)) & (UL_AIN_LEN - 1u))
        : (off_s + (((uint32_t)start_p * (span_s - 1u)) / 127u));
    uint32_t interval_s = (uint32_t)clamp(2200 - dens * 16, 128, 2200);
    if (mode == GRM_STRETCH) interval_s = size_s >> 1;
    else if (mode == GRM_FREEZE) interval_s = size_s >> 1;
    else if (mode == GRM_SCAN) interval_s = size_s >> 1;

    tsvf_t fc;
    int32_t cut_q8 = (clamp(p[P_E5], 0, 127) << 8) + m->cutoff;
    int32_t res_k  = 8192 - clamp(p[P_E6], 0, 127) * 7400 / 127;
    int32_t fb_q15 = (clamp(p[P_E7], 0, 127) * 24000) / 127;
    int32_t ic1 = grn_ic1[ti][vi], ic2 = grn_ic2[ti][vi], fbs = grn_fb[ti][vi];
    int32_t ic1_r = grn_ic1_r[ti][vi], ic2_r = grn_ic2_r[ti][vi], fbs_r = grn_fb_r[ti][vi];
    adaa1_q15_t adaa = grn_adaa[ti][vi], adaa_r = grn_adaa_r[ti][vi];
    int32_t pk = 0;
    uint32_t is_stereo = (is_sfz && sfz->is_stereo && sfz->pcm_off_r + len <= UL_SFZ_POOL_SAMPLES) ? 1u : 0u;
    const int16_t *pcm_r = is_stereo ? &ul_sfz_pool[sfz->pcm_off_r] : pcm;
#if !defined(__PI32V2__)
    int use_sinc8 = (step_q12 > 6144 || d16 > 112); /* > 1.5x or > +7 st */
#else
    int use_sinc8 = 0;
#endif

    tsvf_coef_k(&fc, clamp(cut_q8, 0, 127 << 8), res_k);

    uint32_t usr_smpl_loop = (is_usr && mode == GRM_SAMPLE && ul_usr_meta[uslot].loop_on && start_p == 0 &&
                              ul_usr_meta[uslot].loop_e > ul_usr_meta[uslot].loop_s + 16u &&
                              ul_usr_meta[uslot].loop_e <= len);
    uint32_t sfz_loop_on = 0u, sfz_oneshot = 0u;
    uint32_t sfz_ls = 0u, sfz_le = len;
    if (is_sfz) {
        if (sfz->loop_mode == UL_SFZ_LOOP_CONTINUOUS)
            sfz_loop_on = 1u;
        else if (sfz->loop_mode == UL_SFZ_LOOP_SUSTAIN && v->gate && v->stage < 3u)
            sfz_loop_on = 1u;
        else
            sfz_oneshot = 1u;

        if (sfz_loop_on) {
            uint32_t ls = sfz->loop_start < len ? sfz->loop_start : 0u;
            uint32_t le = (sfz->loop_end > ls + 1u && sfz->loop_end <= len) ? sfz->loop_end : len;
            if (le > ls + 1u) {
                sfz_ls = ls;
                sfz_le = le;
            } else {
                sfz_loop_on = 0u;
                sfz_oneshot = 1u;
            }
        }
    }
    uint32_t any_smpl_loop = usr_smpl_loop || (is_sfz && mode == GRM_SAMPLE && sfz_loop_on);
    uint32_t sl_s = usr_smpl_loop ? ul_usr_meta[uslot].loop_s : (is_sfz ? sfz_ls : 0u);
    uint32_t sl_e = usr_smpl_loop ? ul_usr_meta[uslot].loop_e : (is_sfz ? sfz_le : len);
    uint32_t sl_len = sl_e - sl_s;
    uint32_t xf = 0u, xf_inv_q16 = 0u;
    if (any_smpl_loop && sl_len >= 16u) {
        xf = sl_len >> 2;
        if (xf > 32u) xf = 32u;
        if (sl_s < xf) xf = sl_s;
        if (xf > 0u) xf_inv_q16 = (256u << 16) / (xf << 12);
    }

    uint32_t len_q12 = len << 12;
    grn_grain_t *gr = grn_grains[ti][vi];
    uint32_t spawn_cd = grn_spawn_cd[ti][vi];
    uint32_t scan_q12 = grn_scan_q12[ti][vi];
    uint32_t adv = (uint32_t)(dens * 64);
    int32_t *vside = (is_stereo || mode != GRM_SAMPLE) ? ul_voice_side_ptr() : 0;

#if !defined(__PI32V2__)
    if (ul_w3_hooks.stretch_f32 && (mode == GRM_STRETCH || mode == GRM_FREEZE) && n <= CTL) {
        uint32_t wlen = len > GRN_PCM_LEN ? GRN_PCM_LEN : len;
        if (use_live || grn_w3_ptr[ti] != pcm || grn_w3_len[ti] != wlen) {
            for (i = 0u; i < wlen; i++)
                grn_w3_src[ti][i] = (float)pcm[i] * (1.0f / 32768.0f);
            grn_w3_ptr[ti] = pcm;
            grn_w3_len[ti] = wlen;
        }
        double base_r = (double)brate / 65536.0;
        double time_ratio = (mode == GRM_FREEZE) ? 0.0 : ((double)dens * 64.0 / 4096.0) * base_r;
        float pitch_st = (float)d16 * (1.0f / 16.0f) + 12.0f * fm_log2f((float)(base_r > 0.0625 ? base_r : 0.0625));
        int formant_keep = (p[P_E3] >= 64) ? 1 : 0;
        float w3_buf[CTL];
        uint32_t vid = 16u + ((ti * NVOICE + vi) & 15u);
        ul_w3_hooks.stretch_f32(vid, grn_w3_src[ti], wlen, grn_w3_reset[ti][vi], &grn_w3_pos[ti][vi],
                                time_ratio, pitch_st, formant_keep, 1, w3_buf, n);
        grn_w3_reset[ti][vi] = 0u;
        for (i = 0u; i < n; i++) {
            int32_t dry = (int32_t)(w3_buf[i] * 24000.0f);
            int32_t y_l = grn_post_sample_val(dry, fb_q15, &fc, m, i, &ic1, &ic2, &fbs, &adaa, &pk);
            out[i] += y_l;
            if (vside) {
                int32_t pan_s = ((vi & 1u) ? 1 : -1) * (y_l >> 2);
                vside[i] = clamp(pan_s, -28000, 28000);
            }
        }
        if (vside)
            ul_voice_side_commit();
        grn_ic1[ti][vi] = ic1;
        grn_ic2[ti][vi] = ic2;
        grn_fb[ti][vi]  = fbs;
        grn_adaa[ti][vi] = adaa;
        if (pk > ul_grn_peak[ti]) ul_grn_peak[ti] = (int16_t)clamp(pk, 0, 32767);
        return;
    }
#endif

    if (mode == GRM_SAMPLE) {
        uint32_t pos = v->ph[0];
        uint32_t l_start = center_s;
        uint32_t l_len = size_s < 64u ? 64u : size_s;
        uint32_t end_q12 = (l_start + l_len) << 12;
        uint32_t sl_s_q12 = sl_s << 12, sl_e_q12 = sl_e << 12, sl_len_q12 = sl_len << 12;
        for (i = 0u; i < n; i++) {
            int32_t dry = 0, dry_r = 0;
            if (is_sfz && sfz_oneshot) {
                if (!v->s[1] && pos < len_q12) {
                    dry = grn_read_pcm_clamp(pcm, len, pos, use_sinc8);
                    if (is_stereo)
                        dry_r = grn_read_pcm_clamp(pcm_r, len, pos, use_sinc8);
                    pos += (uint32_t)step_q12;
                    if (pos >= len_q12) {
                        pos = len_q12;
                        v->s[1] = 1;
                    }
                }
            } else if (any_smpl_loop) {
                uint32_t rel = pos >> 12;
                if (rel >= sl_e)
                    rel = sl_s + ((rel - sl_s) % sl_len);
                uint32_t pq = (rel << 12) | (pos & 4095u);
                if (pq >= len_q12) pq %= len_q12;
                dry = grn_read_pcm_nowrap(pcm, len, pq, use_sinc8);
                if (is_stereo)
                    dry_r = grn_read_pcm_nowrap(pcm_r, len, pq, use_sinc8);
                if (xf > 0u && rel >= sl_e - xf && pq >= sl_len_q12) {
                    uint32_t alt_pq = pq - sl_len_q12;
                    int32_t dry2 = grn_read_pcm_nowrap(pcm, len, alt_pq, use_sinc8);
                    int32_t a = (int32_t)(((pq - ((sl_e - xf) << 12)) * xf_inv_q16) >> 16);
                    if (a < 0) a = 0; else if (a > 256) a = 256;
                    dry = dry + (((dry2 - dry) * a) >> 8);
                    if (is_stereo) {
                        int32_t dry2_r = grn_read_pcm_nowrap(pcm_r, len, alt_pq, use_sinc8);
                        dry_r = dry_r + (((dry2_r - dry_r) * a) >> 8);
                    }
                }
                pos += (uint32_t)step_q12;
                if (pos >= sl_e_q12)
                    pos = sl_s_q12 + ((pos - sl_e_q12) % sl_len_q12);
            } else {
                uint32_t rel = pos >> 12;
                if (rel >= l_start + l_len || rel < l_start)
                    rel = l_start + ((rel - l_start) % l_len);
                uint32_t pq = (rel << 12) | (pos & 4095u);
                if (pq >= len_q12) pq %= len_q12;
                dry = grn_read_pcm_nowrap(pcm, len, pq, use_sinc8);
                if (is_stereo)
                    dry_r = grn_read_pcm_nowrap(pcm_r, len, pq, use_sinc8);
                pos += (uint32_t)step_q12;
                if (pos >= end_q12)
                    pos = (l_start << 12) + (pos - end_q12);
            }
            int32_t y_l = grn_post_sample_val(dry, fb_q15, &fc, m, i, &ic1, &ic2, &fbs, &adaa, &pk);
            if (is_stereo) {
                int32_t y_r = grn_post_sample_val(dry_r, fb_q15, &fc, m, i, &ic1_r, &ic2_r, &fbs_r, &adaa_r, &pk);
                out[i] += (y_l + y_r) >> 1;
                vside[i] = clamp((y_r - y_l) >> 1, -28000, 28000);
            } else {
                out[i] += y_l;
            }
        }
        v->ph[0] = pos;
    } else {
        uint32_t gr_lo = (is_sfz && sfz_loop_on) ? sfz_ls : (is_sfz ? off_s : 0u);
        uint32_t gr_hi = (is_sfz && sfz_loop_on) ? sfz_le : len;
        if (gr_hi <= gr_lo + 1u) { gr_lo = 0u; gr_hi = len; }
        uint32_t gr_lo_q12 = gr_lo << 12;
        uint32_t gr_hi_q12 = gr_hi << 12;
        uint32_t gr_span_q12 = gr_hi_q12 - gr_lo_q12;
        for (i = 0u; i < n; i++) {
            int32_t acc = 0, acc_r = 0, acc_pan = 0;
            if (mode == GRM_STRETCH) {
                scan_q12 += adv;
                if (scan_q12 >= gr_hi_q12 || scan_q12 < gr_lo_q12)
                    scan_q12 = gr_lo_q12 + ((scan_q12 - gr_lo_q12) % gr_span_q12);
                center_s = scan_q12 >> 12;
            }
            if (spawn_cd == 0u) {
                if (mode != GRM_HIT || v->s[0] < 1 + (dens >> 4)) {
                    grn_spawn(ti, vi, len, center_s, size_s, step_q12, mode, dens);
                    v->s[0]++;
                }
                spawn_cd = interval_s;
            } else {
                spawn_cd--;
            }
            for (k = 0u; k < GRN_POLY_GR; k++) {
                grn_grain_t *g = &gr[k];
                if (!g->active) continue;
                int32_t w = grn_hann_q15(g->ph_q12, g->t_step_q16);
                uint32_t gp = g->pos_q12;
                if (gp < gr_lo_q12 || gp >= gr_hi_q12)
                    gp = gr_lo_q12 + ((gp - gr_lo_q12) % gr_span_q12);
#if !defined(__PI32V2__)
                int g_sinc8 = use_sinc8 || (g->step_q12 > 6144);
#else
                int g_sinc8 = 0;
#endif
                int32_t sp = grn_read_pcm_nowrap(pcm, len, gp, g_sinc8);
                int32_t gw = (sp * w) >> 15;
                acc += gw;
                if (is_stereo) {
                    int32_t spr = grn_read_pcm_nowrap(pcm_r, len, gp, g_sinc8);
                    int32_t gwr = (spr * w) >> 15;
                    acc_r += gwr;
                    acc_pan += (((gw + gwr) >> 1) * (int32_t)g->pan) >> 6;
                } else {
                    acc_pan += (gw * (int32_t)g->pan) >> 6;
                }
                if (g->rev) {
                    uint32_t stp = (uint32_t)g->step_q12;
                    if (gp >= gr_lo_q12 + stp) {
                        gp -= stp;
                    } else {
                        uint32_t under = (gr_lo_q12 + stp) - gp;
                        gp = gr_hi_q12 - (under % gr_span_q12);
                        if (gp >= gr_hi_q12) gp = gr_lo_q12;
                    }
                } else {
                    gp += (uint32_t)g->step_q12;
                    if (gp >= gr_hi_q12)
                        gp = gr_lo_q12 + ((gp - gr_lo_q12) % gr_span_q12);
                }
                g->pos_q12 = gp;
                g->ph_q12 += 4096u;
                if (g->ph_q12 >= g->len_q12) g->active = 0u;
            }
            int32_t y_l = grn_post_sample_val(acc, fb_q15, &fc, m, i, &ic1, &ic2, &fbs, &adaa, &pk);
            if (is_stereo) {
                int32_t y_r = grn_post_sample_val(acc_r, fb_q15, &fc, m, i, &ic1_r, &ic2_r, &fbs_r, &adaa_r, &pk);
                out[i] += (y_l + y_r) >> 1;
                vside[i] = clamp(((y_r - y_l) >> 1) + (voice_amp(acc_pan, m, i) >> 1), -28000, 28000);
            } else {
                out[i] += y_l;
                vside[i] = clamp(voice_amp(acc_pan, m, i), -28000, 28000);
            }
        }
        grn_spawn_cd[ti][vi] = spawn_cd;
        grn_scan_q12[ti][vi] = scan_q12;
    }
    if (vside)
        ul_voice_side_commit();
    grn_ic1[ti][vi] = ic1;
    grn_ic2[ti][vi] = ic2;
    grn_fb[ti][vi]  = fbs;
    grn_ic1_r[ti][vi] = ic1_r;
    grn_ic2_r[ti][vi] = ic2_r;
    grn_fb_r[ti][vi]  = fbs_r;
    grn_adaa[ti][vi]  = adaa;
    grn_adaa_r[ti][vi] = adaa_r;
    if (pk > ul_grn_peak[ti]) ul_grn_peak[ti] = (int16_t)clamp(pk, 0, 32767);
}

static const preset_t GRNSM_PRESETS[] = {
    /* MODE, SRC, START, SIZE, DENS, CUT, RES, FBK | {A D S R}, fenv, mono, FX */
    {"INIT",      {GRM_SAMPLE,  0,  0, 48, 32, 127,  0,  0}, {  0,  64, 127,  24},  0, 0, FX(0,  0,  0,  0), PAT(0)},
    {"CLOUD PNO", {GRM_CLOUD,   0, 28, 86, 68, 108, 16, 24}, { 38,  92, 104,  76}, 16, 0, FX(0, 28, 30, 56), PAT(5)},
    {"FLUTE SCN", {GRM_SCAN,    1, 36, 72, 48, 114, 18, 18}, { 24,  88, 102,  60}, 20, 0, FX(0, 20, 24, 48), PAT(5)},
    {"FREEZ PAD", {GRM_FREEZE,  6, 44, 64, 52, 100, 26, 36}, { 46,  96, 112,  82}, 14, 0, FX(0, 36, 22, 64), PAT(5)},
    {"SPLAT BEL", {GRM_SPLAT,   4, 24, 44, 88, 118, 22, 28}, {  0,  78,  44,  68}, 26, 0, FX(4, 18, 36, 52), PAT(7)},
    {"WSOLA STR", {GRM_STRETCH, 6, 12, 80, 24, 110, 14, 12}, { 30,  90, 108,  64}, 18, 0, FX(0, 32, 20, 54), PAT(5)},
    {"HIT VIBES", {GRM_HIT,     4,  8, 28, 64, 116, 20, 14}, {  0,  62,  16,  38}, 32, 0, FX(6,  0, 28, 36), PAT(7)},
    {"SAX CLOUD", {GRM_CLOUD,   2, 42, 76, 62, 102, 28, 32}, { 20,  86,  96,  62}, 22, 0, FX(8, 24, 26, 48), PAT(5)},
    {"SUB SAMP",  {GRM_SAMPLE,  3,  6, 54, 20,  82, 34,  8}, {  0,  68,  96,  24}, 34, 1, FX(14, 0, 10, 16), PAT(1)},
    {"HRNS WASH", {GRM_STRETCH, 5, 18, 90, 18, 104, 16, 22}, { 22,  92, 104,  58}, 24, 0, FX(4, 26, 28, 52), PAT(5)},
    {"CRYSTL GR", {GRM_SPLAT,   0, 56, 36, 96, 122, 24, 44}, { 12,  84,  86,  72}, 20, 0, FX(0, 24, 38, 62), PAT(7)},
    {"SHIMR SCN", {GRM_SCAN,    4, 30, 60, 74, 116, 32, 48}, { 28,  90, 100,  70}, 28, 0, FX(0, 30, 34, 66), PAT(5)},
    {"STUTTER H", {GRM_HIT,     3, 14, 22, 92, 108, 24, 20}, {  0,  58,  20,  28}, 36, 1, FX(10, 0, 22, 24), PAT(1)},
    {"TIME DRFT", {GRM_STRETCH, 1, 26, 70, 10, 106, 22, 30}, { 36,  94, 108,  74}, 16, 0, FX(0, 28, 30, 58), PAT(5)},
    {"CLOUD STR", {GRM_CLOUD,   6, 34, 92, 58, 104, 14, 20}, { 44,  96, 112,  80}, 14, 0, FX(0, 42, 24, 62), PAT(5)},
    {"LIVE SAMP", {GRM_LIVEIN,  7, 16, 68, 44, 118, 12, 16}, {  6,  86, 110,  46}, 12, 0, FX(0, 18, 24, 44), PAT(0)},
    {"UL GRNLSH", {GRM_CLOUD,   0, 32, 88, 72, 116, 20, 32}, { 28,  92, 118,  72}, 18, 0, FX(0, 32, 30, 66), PAT(5)},
    {"UL SPLATX", {GRM_SPLAT,   4, 24, 52, 92, 120, 24, 36}, { 10,  82,  96,  64}, 24, 0, FX(0, 28, 34, 60), PAT(7)},
};

static const engine_t ENG_GRNSM = {
    .name = "GRNSM",
    .page_title = {"GRAIN", "FILTER / FB"},
    .edit = {
        {"MODE",  F_ENUM,   0, GRM_MODE_N - 1, 0, N_GRN_MODE, 0},
        {"SRC",   F_ENUM,   0, GRN_SRC_N - 1,  0, N_GRN_SRC,  0},
        {"START", F_PCT,    0, 127,  0, 0, 0},
        {"SIZE",  F_PCT,    0, 127, 48, 0, 0},
        {"DENS",  F_PCT,    0, 127, 32, 0, 0},
        {"CUT",   F_CUTOFF, 0, 127, 127, 0, 0},
        {"RES",   F_PCT,    0, 127,  0, 0, 0},
        {"FBK",   F_PCT,    0, 127,  0, 0, 0},
    },
    .presets = GRNSM_PRESETS,
    .npresets = NELEM(GRNSM_PRESETS),
    .note_on = grnsm_note_on,
    .render = grnsm_render,
    .block = grnsm_block,
    .knob = {P_E2, P_E3, P_E5, P_E4},
    .keep = 0x3C,
    .mem = 0u,
};

#endif /* UNLEASHED_ENG_GRNSM_C */
