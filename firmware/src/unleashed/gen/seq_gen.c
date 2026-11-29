/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Portions Copyright (C) 2011-2021 Emilie Gillet (Mutable Instruments Grids 5x5 drum map, GPL-3.0-or-later;
 *   Marbles Deja Vu stochastic concept, MIT)
 * Portions Copyright (C) 2026 Charles Vestal / djphazer / Ariel Muchnik (TB-3PO acid generator, GPL-3.0)
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (JIANT FM Harmony composer, GPL-3.0-only)
 *
 * Generative Sequencer Suite (SEQ > GEN & SEQ > GEN 2, plus ED_GEN cmd 98):
 *   0: GRIDS  - Mutable Instruments Grids 5x5 topographic drum pattern generator
 *   1: MARBL  - Mutable Instruments Marbles Deja Vu stochastic melody & rhythm generator
 *   2: TB3PO  - TB-3PO Acid 303 line generator (notes, accents, slides, octaves)
 *   3: HARM   - Multi-Track Harmony Composer (BASS + voice-led poly CHRD + motif LEAD) */
#ifndef UNLEASHED_SEQ_GEN_H
#define UNLEASHED_SEQ_GEN_H

#include "grids_maps.h"

enum { SGEN_GRIDS, SGEN_MARBL, SGEN_TB3PO, SGEN_HARM, SGEN_N };

static const char *const N_SGEN[SGEN_N] = {"GRIDS", "MARBL", "TB3PO", "HARM"};
static const char *const N_HPROG[6] = {"DRONE", "SWAY", "DEEP", "EPIC", "POP", "MOOD"};

/* Per-generator parameters (live state; generated patterns persist in track_t.step[]) */
static struct {
    uint8_t mode;      /* 0..3: SGEN_GRIDS .. SGEN_HARM */
    /* GRIDS */
    uint8_t g_x, g_y, g_fill, g_chaos;
    /* MARBLES */
    uint8_t m_deja, m_bias, m_steps, m_seed;
    /* TB-3PO */
    uint8_t t_dens, t_acc, t_slide, t_oct, t_seed;
    /* HARMONY */
    uint8_t h_prog, h_dens, h_oct, h_seed, h_all;
    uint8_t inited;
} sgen;

static void sgen_ensure_defaults(void)
{
    if (!sgen.inited) {
        sgen.mode = SGEN_GRIDS;
        sgen.g_x = 48; sgen.g_y = 64; sgen.g_fill = 76; sgen.g_chaos = 16;
        sgen.m_deja = 80; sgen.m_bias = 64; sgen.m_steps = 88; sgen.m_seed = 1;
        sgen.t_dens = 68; sgen.t_acc = 32; sgen.t_slide = 24; sgen.t_oct = 2; sgen.t_seed = 1;
        sgen.h_prog = 4; /* POP i-bVI-III-bVII */
        sgen.h_dens = 72; sgen.h_oct = 3; sgen.h_seed = 1; sgen.h_all = 1;
        sgen.inited = 1;
    }
}

static inline uint32_t sgen_xorshift(uint32_t *st)
{
    uint32_t x = *st ? *st : 0xA341316Cu;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *st = x;
    return x;
}

static inline float sgen_randf(uint32_t *st)
{
    return (float)(sgen_xorshift(st) & 0xFFFFFFu) * (1.0f / 16777216.0f);
}

static inline float sgen_fabsf(float x) { return x < 0.0f ? -x : x; }

/* 7-note musical modes mapped from Felucca's P_SCALE (0..15) */
static const uint8_t SGEN_MODES[6][7] = {
    {0, 2, 3, 5, 7, 8, 10},  /* 0: Natural Minor */
    {0, 2, 4, 5, 7, 9, 11},  /* 1: Major */
    {0, 2, 3, 5, 7, 9, 10},  /* 2: Dorian */
    {0, 1, 3, 5, 7, 8, 10},  /* 3: Phrygian */
    {0, 2, 4, 5, 7, 9, 10},  /* 4: Mixolydian */
    {0, 2, 3, 5, 7, 8, 11},  /* 5: Harmonic Minor */
};

static uint32_t sgen_mode_of_scale(int32_t scl)
{
    static const uint8_t M[16] = {0, 1, 0, 2, 4, 0, 1, 0, 3, 1, 5, 2, 0, 0, 0, 0};
    return M[(uint32_t)scl & 15u];
}

static uint8_t sgen_scale_note(uint32_t root, uint32_t mode, int32_t deg, int32_t base_oct)
{
    int32_t o = deg >= 0 ? deg / 7 : -((6 - deg) / 7);
    int32_t idx = deg - 7 * o;
    int32_t semi = (int32_t)(root % 12u) + 12 * (base_oct + 1 + o) + (int32_t)SGEN_MODES[mode % 6u][idx];
    return (uint8_t)clamp(semi, 24, 108);
}

static void sgen_mark_active(track_t *t)
{
    uint32_t i, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP);
    uint8_t any = 0;
    for (i = 0; i < len; i++) {
        if (t->step[i].time == ST_NOTE && (t->step[i].n || t->step[i].hit)) {
            any = 1;
            break;
        }
    }
    t->seq_active = any;
}

/* ============================================================================
 * 1. GRIDS — Mutable Instruments Grids 5x5 topographic drum map
 * ============================================================================ */
static uint32_t grids_read_map(uint32_t part, uint32_t step32, uint32_t x, uint32_t y)
{
    /* x, y in 0..255 -> 4x4 cell grid over 5x5 nodes (bilinear interpolation as Grids) */
    uint32_t ix = x >> 6, iy = y >> 6;
    uint32_t fx = (x & 63u) << 2, fy = (y & 63u) << 2;
    uint32_t ix1 = ix < 4u ? ix + 1u : 4u;
    uint32_t iy1 = iy < 4u ? iy + 1u : 4u;
    uint32_t off = part * 32u + (step32 & 31u);
    uint32_t a = DG_NODE[DG_MAP[ix][iy]][off];
    uint32_t b = DG_NODE[DG_MAP[ix1][iy]][off];
    uint32_t c = DG_NODE[DG_MAP[ix][iy1]][off];
    uint32_t d = DG_NODE[DG_MAP[ix1][iy1]][off];
    uint32_t top = a + (((int32_t)(b - a) * (int32_t)fx) >> 8);
    uint32_t bot = c + (((int32_t)(d - c) * (int32_t)fx) >> 8);
    return top + (((int32_t)(bot - top) * (int32_t)fy) >> 8);
}

static void sgen_run_grids(track_t *t)
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), i;
    uint32_t x = (uint32_t)sgen.g_x * 2u;
    uint32_t y = (uint32_t)sgen.g_y * 2u;
    uint32_t fill = (uint32_t)sgen.g_fill;
    uint32_t chaos = (uint32_t)sgen.g_chaos;
    uint32_t rng = 0x517CC1B7u ^ (x << 16) ^ (y << 8) ^ (chaos * 2654435761u);
    int is_drum = drum_track(t);
    uint32_t root = (uint32_t)clamp(t->p[P_ROOT], 0, 11);
    uint32_t mode = sgen_mode_of_scale(t->p[P_SCALE]);
    /* Per-part thresholds: lower threshold = denser hits (Grids convention: 255 - density) */
    int32_t thr_bd = 255 - (int32_t)(fill * 2u);
    int32_t thr_sd = 255 - (int32_t)((fill * 195u) / 100u);
    int32_t thr_hh = 255 - (int32_t)(clamp((int32_t)fill * 2 + 24, 0, 250));
    int32_t acc_thr = 192;

    if (x > 255u) x = 255u;
    if (y > 255u) y = 255u;

    for (i = 0; i < len; i++) {
        step_t *s = &t->step[i];
        uint32_t st32 = (i * 2u) & 31u; /* 16th-note grid over Grids' 32-step map */
        int32_t p0 = chaos ? (int32_t)((sgen_xorshift(&rng) & 127u) * chaos / 127u) : 0;
        int32_t p1 = chaos ? (int32_t)((sgen_xorshift(&rng) & 127u) * chaos / 127u) : 0;
        int32_t p2 = chaos ? (int32_t)((sgen_xorshift(&rng) & 127u) * chaos / 127u) : 0;
        int32_t l_bd = clamp((int32_t)grids_read_map(0u, st32, x, y) + p0 - (int32_t)(chaos >> 2), 0, 255);
        int32_t l_sd = clamp((int32_t)grids_read_map(1u, st32, x, y) + p1 - (int32_t)(chaos >> 2), 0, 255);
        int32_t l_hh = clamp((int32_t)grids_read_map(2u, st32, x, y) + p2 - (int32_t)(chaos >> 2), 0, 255);

        memset(s, 0, sizeof *s);
        if (is_drum) {
            uint8_t hit = 0, acc = 0;
            if (l_bd > thr_bd) {
                hit |= (1u << DV_KICK);
                if (l_bd >= acc_thr) acc |= (1u << DV_KICK);
            }
            if (l_sd > thr_sd) {
                hit |= (1u << DV_SNARE);
                if (l_sd >= acc_thr) {
                    acc |= (1u << DV_SNARE);
                    if ((i & 7u) == 4u && fill >= 64u)
                        hit |= (1u << DV_CLAP);
                }
            }
            if (l_hh > thr_hh) {
                if ((i & 3u) == 2u && l_hh >= 210 && fill >= 56u) {
                    hit |= (1u << DV_HATO);
                } else {
                    hit |= (1u << DV_HATC);
                    if (l_hh >= acc_thr) acc |= (1u << DV_HATC);
                }
            }
            if (hit) {
                s->time = ST_NOTE;
                s->hit = hit;
                s->acc = acc;
                s->vel = 104;
            } else {
                s->time = ST_REST;
            }
        } else {
            /* Melodic fallback: percussive bass/chord hits from Grids rhythm */
            if (l_bd > thr_bd || l_sd > thr_sd) {
                int32_t deg = (l_bd > thr_bd) ? 0 : ((l_hh > thr_hh) ? 4 : 2);
                s->time = ST_NOTE;
                s->n = 1;
                s->note[0] = sgen_scale_note(root, mode, deg, 3);
                s->vel = (uint8_t)(l_bd >= acc_thr || l_sd >= acc_thr ? 120 : 92);
                if (l_bd >= acc_thr)
                    s->flags = SF_ACCENT;
            } else {
                s->time = ST_REST;
            }
        }
    }
    /* Guarantee at least step 0 plays if density > 0 */
    if (fill > 0u) {
        if (is_drum && !t->step[0].hit) {
            t->step[0].time = ST_NOTE;
            t->step[0].hit = (1u << DV_KICK);
            t->step[0].acc = (1u << DV_KICK);
            t->step[0].vel = 112;
        } else if (!is_drum && !t->step[0].n) {
            t->step[0].time = ST_NOTE;
            t->step[0].n = 1;
            t->step[0].note[0] = sgen_scale_note(root, mode, 0, 3);
            t->step[0].vel = 104;
        }
    }
    sgen_mark_active(t);
}

/* ============================================================================
 * 2. MARBLES — Deja Vu stochastic melody & rhythm generator
 * ============================================================================ */
static void sgen_run_marbles(track_t *t)
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), i;
    uint32_t root = (uint32_t)clamp(t->p[P_ROOT], 0, 11);
    uint32_t mode = sgen_mode_of_scale(t->p[P_SCALE]);
    uint32_t rng = 0x9E3779B9u ^ ((uint32_t)sgen.m_seed * 2654435761u) ^ ((uint32_t)sgen.m_bias << 9);
    float deja = (float)sgen.m_deja * (1.0f / 127.0f);
    float bias = (float)sgen.m_bias * (1.0f / 127.0f);
    float steps_q = (float)sgen.m_steps * (1.0f / 127.0f);
    /* Deja Vu loop length: 8 steps (classic Marbles lock) when deja >= 0.5, else 16 */
    uint32_t loop_n = (sgen.m_deja >= 64u) ? 8u : 16u;
    uint8_t dv_note[16], dv_gate[16], dv_vel[16];
    int32_t last_deg = 0;
    int is_drum = drum_track(t);

    /* Fill initial Deja Vu circular register */
    for (i = 0; i < 16u; i++) {
        float u = sgen_randf(&rng);
        float v = sgen_randf(&rng);
        /* Skew distribution via BIAS (low -> low degrees, high -> high degrees) */
        float skewed = (u + v) * 0.5f * (1.0f - 0.5f * sgen_fabsf(bias - 0.5f)) + (bias - 0.5f) * 0.85f;
        int32_t deg;
        if (skewed < 0.0f) skewed = 0.0f;
        if (skewed > 1.0f) skewed = 1.0f;
        deg = (int32_t)(skewed * 14.0f); /* 2-octave span */
        /* STEPS quantizes toward triad/pentatonic gravity when high */
        if (steps_q > 0.55f) {
            int32_t rem = deg % 7;
            if (rem == 1 || rem == 5) deg -= 1;
            else if (rem == 6) deg += 1;
        }
        dv_note[i] = sgen_scale_note(root, mode, deg, 3);
        dv_gate[i] = (sgen_randf(&rng) < (0.30f + bias * 0.55f)) ? 1u : 0u;
        dv_vel[i] = (uint8_t)(72 + (sgen_xorshift(&rng) % 52u));
        last_deg = deg;
    }
    dv_gate[0] = 1u;

    for (i = 0; i < len; i++) {
        step_t *s = &t->step[i];
        uint32_t slot = i % loop_n;
        uint8_t note = dv_note[slot];
        uint8_t gate = dv_gate[slot];
        uint8_t vel = dv_vel[slot];

        /* Beyond loop_n: Deja Vu probability locks vs mutates fresh draws */
        if (i >= loop_n) {
            float lock_p = (deja <= 0.5f) ? (deja * 2.0f) : 1.0f;
            if (sgen_randf(&rng) > lock_p) {
                int32_t step_d = ((int32_t)(sgen_xorshift(&rng) % 5u)) - 2;
                last_deg = clamp(last_deg + step_d, 0, 14);
                note = sgen_scale_note(root, mode, last_deg, 3);
                gate = (sgen_randf(&rng) < (0.30f + bias * 0.55f)) ? 1u : 0u;
                vel = (uint8_t)(72 + (sgen_xorshift(&rng) % 52u));
            } else if (deja > 0.75f && sgen_randf(&rng) < (deja - 0.75f) * 2.0f) {
                /* High Deja Vu (>75%): Marbles shuffles order inside the locked loop! */
                uint32_t perm = sgen_xorshift(&rng) % loop_n;
                note = dv_note[perm];
                vel = dv_vel[perm];
            }
        }

        memset(s, 0, sizeof *s);
        if (is_drum) {
            if (gate) {
                uint32_t lane = (i % 4u == 0u) ? DV_KICK : ((i % 4u == 2u) ? DV_SNARE : (DV_HATC + (note & 3u)));
                if (lane >= DV_NLANE) lane = DV_TOM;
                s->time = ST_NOTE;
                s->hit = (uint8_t)(1u << lane);
                if (vel > 108u) s->acc = s->hit;
                s->vel = vel;
            } else {
                s->time = ST_REST;
            }
        } else {
            if (gate) {
                s->time = ST_NOTE;
                s->n = 1;
                s->note[0] = note;
                s->vel = vel;
                if (vel > 112u) s->flags |= SF_ACCENT;
                if (steps_q < 0.35f && sgen_randf(&rng) < 0.25f)
                    s->flags |= SF_SLIDE;
            } else {
                s->time = ST_REST;
                s->note[0] = note;
            }
        }
    }
    sgen_mark_active(t);
}

/* ============================================================================
 * 3. TB-3PO — Acid 303 pattern generator (KARMA acid_gen.c / X0X tb3po.c)
 * ============================================================================ */
static void sgen_run_tb3po(track_t *t)
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), i;
    uint32_t root = (uint32_t)clamp(t->p[P_ROOT], 0, 11);
    uint32_t mode = sgen_mode_of_scale(t->p[P_SCALE]);
    uint32_t rng = sgen.t_seed ? (uint32_t)sgen.t_seed * 0x45D9F3Bu : 1u;
    int32_t oct_range = clamp((int32_t)sgen.t_oct, 1, 3);
    float dens = (float)clamp((int32_t)sgen.t_dens, 5, 100) * 0.01f;
    float acc_p = (float)clamp((int32_t)sgen.t_acc, 0, 100) * 0.01f;
    float sld_p = (float)clamp((int32_t)sgen.t_slide, 0, 100) * 0.01f;
    int any = 0;

    for (i = 0; i < len; i++) {
        step_t *s = &t->step[i];
        memset(s, 0, sizeof *s);
        if (sgen_randf(&rng) > dens) {
            s->time = ST_REST;
            s->note[0] = sgen_scale_note(root, mode, 0, 2);
            continue;
        }
        {
            int32_t deg = (i % 4u == 0u && sgen_randf(&rng) < 0.35f) ? 0 : (int32_t)(sgen_randf(&rng) * 7.0f);
            int32_t oct = (int32_t)(sgen_randf(&rng) * (float)oct_range);
            uint8_t flags = 0;
            if (deg >= 7) deg = 6;
            if (oct >= oct_range) oct = oct_range - 1;
            if (sgen_randf(&rng) < acc_p)
                flags = SF_ACCENT;
            if (sgen_randf(&rng) < sld_p)
                flags = SF_SLIDE;
            s->time = ST_NOTE;
            s->n = 1;
            s->note[0] = sgen_scale_note(root, mode, deg, 2 + oct);
            s->flags = flags;
            s->vel = (flags & SF_ACCENT) ? 124u : 96u;
            any = 1;
        }
    }
    if (!any) {
        t->step[0].time = ST_NOTE;
        t->step[0].n = 1;
        t->step[0].note[0] = sgen_scale_note(root, mode, 0, 2);
        t->step[0].vel = 112;
    }
    /* Strip slides that lead into a rest */
    for (i = 0; i < len; i++) {
        if ((t->step[i].flags & SF_SLIDE) && t->step[(i + 1u) % len].time == ST_REST)
            t->step[i].flags &= (uint8_t)~SF_SLIDE;
    }
    sgen_mark_active(t);
}

/* ============================================================================
 * 4. HARMONY — Multi-Track Chord Progression Composer (KARMA / JIANT FM)
 * ============================================================================ */
static const uint8_t HARM_PROG[6][4] = {
    {0, 0, 0, 0}, /* 0: DRONE i */
    {0, 6, 0, 6}, /* 1: SWAY  i-bVII */
    {0, 3, 0, 3}, /* 2: DEEP  i-iv */
    {0, 5, 6, 6}, /* 3: EPIC  i-bVI-bVII */
    {0, 5, 2, 6}, /* 4: POP   i-bVI-III-bVII */
    {0, 3, 5, 4}, /* 5: MOOD  i-iv-bVI-v */
};
static const uint8_t HARM_PN[6] = {1, 2, 2, 3, 4, 4};

static void sgen_harmony_track(track_t *t, uint32_t role, uint32_t root, uint32_t mode, uint32_t *rng)
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), i;
    uint32_t prog = (uint32_t)(sgen.h_prog % 6u);
    uint32_t nch = HARM_PN[prog];
    uint32_t cst = (len / nch) & ~1u;
    int32_t base_oct = clamp((int32_t)sgen.h_oct, 1, 5);
    float dens = (float)clamp((int32_t)sgen.h_dens, 16, 127) * (1.0f / 127.0f);

    if (!cst) cst = 1u;
    if (drum_track(t))
        return;

    if (role == 0u) {
        /* BASS: consistent 16-step rhythmic cell following the bar's chord root/5th/oct */
        uint16_t mask = 1u;
        uint8_t pick[16];
        static const uint8_t BTONE[5] = {0, 0, 7, 4, 2};
        for (i = 0; i < 16u; i++) {
            if (i > 0u && sgen_randf(rng) < (0.20f + dens * 0.55f))
                mask |= (uint16_t)(1u << i);
            pick[i] = (uint8_t)(sgen_xorshift(rng) % 5u);
        }
        for (i = 0; i < len; i++) {
            step_t *s = &t->step[i];
            uint32_t ci = (i / cst) < nch ? (i / cst) : (nch - 1u);
            uint32_t cdeg = HARM_PROG[prog][ci];
            memset(s, 0, sizeof *s);
            if ((i % cst) == 0u || ((mask >> (i & 15u)) & 1u)) {
                int32_t deg = (int32_t)cdeg + ((i % cst) == 0u ? 0 : (int32_t)BTONE[pick[i & 15u]]);
                s->time = ST_NOTE;
                s->n = 1;
                s->note[0] = sgen_scale_note(root, mode, deg, base_oct - 1);
                s->vel = (i % cst) == 0u ? 118u : 96u;
                if ((i % cst) == 0u) s->flags = SF_ACCENT;
            } else {
                s->time = ST_REST;
            }
        }
    } else if (role == 1u) {
        /* CHRD: voice-led polyphonic 3-note triads (root, 3rd, 5th) on chord boundaries */
        for (i = 0; i < len; i++) {
            step_t *s = &t->step[i];
            uint32_t ci = (i / cst) < nch ? (i / cst) : (nch - 1u);
            uint32_t cdeg = HARM_PROG[prog][ci];
            memset(s, 0, sizeof *s);
            if ((i % cst) == 0u || (dens > 0.65f && cst >= 4u && (i % cst) == (cst >> 1))) {
                uint8_t n0 = sgen_scale_note(root, mode, (int32_t)cdeg, base_oct);
                uint8_t n1 = sgen_scale_note(root, mode, (int32_t)cdeg + 2, base_oct);
                uint8_t n2 = sgen_scale_note(root, mode, (int32_t)cdeg + 4, base_oct);
                /* Fold top voice down if above C5 for smooth voice leading */
                if (n2 > 76u) n2 = (uint8_t)(n2 - 12u);
                s->time = ST_NOTE;
                s->n = 3;
                s->note[0] = n0;
                s->note[1] = n1;
                s->note[2] = n2;
                s->vel = 96;
            } else {
                s->time = ST_TIE;
            }
        }
    } else {
        /* LEAD: 1-bar motif developed over the loop (A A B A'), landing on chord tones on beats */
        uint16_t cell = 1u;
        int8_t moff[16];
        for (i = 0; i < 16u; i++) {
            if (i > 0u && sgen_randf(rng) < (0.18f + dens * 0.48f))
                cell |= (uint16_t)(1u << i);
            moff[i] = (int8_t)((int32_t)(sgen_xorshift(rng) % 7u) - 2);
        }
        for (i = 0; i < len; i++) {
            step_t *s = &t->step[i];
            uint32_t ci = (i / cst) < nch ? (i / cst) : (nch - 1u);
            uint32_t cdeg = HARM_PROG[prog][ci];
            uint32_t sl = i & 15u;
            memset(s, 0, sizeof *s);
            if ((cell >> sl) & 1u) {
                int32_t deg;
                if (i + 1u == len)
                    deg = 0; /* Phrase resolves to tonic */
                else if ((sl & 3u) == 0u)
                    deg = (int32_t)cdeg + ((sl == 0u) ? 4 : 2); /* Chord tone on the beat */
                else
                    deg = (int32_t)cdeg + (int32_t)moff[sl] + ((i >= (len >> 1)) ? 1 : 0);
                s->time = ST_NOTE;
                s->n = 1;
                s->note[0] = sgen_scale_note(root, mode, deg, base_oct + 1);
                s->vel = (sl & 3u) == 0u ? 114u : 94u;
                if (sl == 0u) s->flags = SF_ACCENT;
            } else {
                s->time = ST_REST;
            }
        }
    }
    sgen_mark_active(t);
}

static void sgen_run_harmony(track_t *sel_t)
{
    uint32_t root = (uint32_t)clamp(trk[0].p[P_ROOT], 0, 11);
    uint32_t mode = sgen_mode_of_scale(trk[0].p[P_SCALE]);
    uint32_t rng = 0xD1B54A32u ^ ((uint32_t)sgen.h_seed * 2654435761u) ^ ((uint32_t)sgen.h_prog << 11);
    if (sgen.h_all) {
        uint32_t ti;
        for (ti = 0; ti < 3u; ti++) {
            if (!drum_track(&trk[ti]))
                sgen_harmony_track(&trk[ti], ti, root, mode, &rng);
        }
    } else {
        uint32_t ti = (uint32_t)(sel_t - trk) % NTRK;
        sgen_harmony_track(sel_t, ti % 3u, root, mode, &rng);
    }
}

static void sgen_apply(track_t *t)
{
    sgen_ensure_defaults();
    switch (sgen.mode) {
    case SGEN_GRIDS: sgen_run_grids(t); break;
    case SGEN_MARBL: sgen_run_marbles(t); break;
    case SGEN_TB3PO: sgen_run_tb3po(t); break;
    case SGEN_HARM:  sgen_run_harmony(t); break;
    default: break;
    }
}

#endif /* UNLEASHED_SEQ_GEN_H */
