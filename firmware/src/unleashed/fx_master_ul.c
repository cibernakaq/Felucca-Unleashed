/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Master bus feed-forward compressor + lookahead brickwall limiter (ported from
 * Optimist master_comp.c, after Giannoulis/Massberg/Reiss JAES 2012 and
 * Signalsmith Audio) and tempo-synced kick sidechain DUCK. */
#ifndef UNLEASHED_FX_MASTER_UL_H
#define UNLEASHED_FX_MASTER_UL_H

#include "master_comp.h"

static const uint16_t MC_LOG2[65] = {
    0, 92, 182, 271, 358, 445, 530, 613, 696, 778, 858, 937, 1016, 1093, 1169, 1244, 1319, 1392, 1465, 1536, 1607,
    1677, 1746, 1814, 1882, 1949, 2015, 2080, 2145, 2208, 2272, 2334, 2396, 2457, 2518, 2578, 2637, 2696, 2754, 2812,
    2869, 2926, 2982, 3037, 3092, 3146, 3200, 3254, 3307, 3359, 3412, 3463, 3514, 3565, 3615, 3665, 3715, 3764, 3812,
    3861, 3908, 3956, 4003, 4050, 4096};
static const uint32_t MC_EXP2[65] = {
    32768, 33125, 33486, 33850, 34219, 34591, 34968, 35349, 35734, 36123, 36516, 36914, 37316, 37722, 38133, 38548,
    38968, 39392, 39821, 40255, 40693, 41136, 41584, 42037, 42495, 42958, 43425, 43898, 44376, 44859, 45348, 45842,
    46341, 46846, 47356, 47871, 48393, 48920, 49452, 49991, 50535, 51085, 51642, 52204, 52773, 53347, 53928, 54515,
    55109, 55709, 56316, 56929, 57549, 58176, 58809, 59449, 60097, 60751, 61413, 62081, 62757, 63441, 64132, 64830,
    65536};
static const uint16_t MC_SLOPE[8] = {5461, 8192, 10923, 12288, 13653, 14336, 15565, 16384};
static const int32_t MC_KATK[6] = {625243, 273590, 90923, 31228, 9468, 3166};
static const int32_t MC_KREL[6] = {1900, 951, 475, 317, 158, 79};
#define MC_KFAST 1584
#define MC_KSLOW 79
#define MC_KCHG 238
#define MC_KNEE 256
#define MC_FLOOR8 (4 << 8)
static const int16_t MLIM_C8[7] = {3833, 3825, 3816, 3795, 3752, 3710, 3582};
static const int32_t MLIM_CLIN[7] = {32152, 31463, 30706, 29009, 25820, 23045, 16295};
#define MLIM_K20 297

AINL int32_t mc_log2(uint32_t a)
{
    uint32_t e = 0, n, i, f;
    if (a < 16u)
        return MC_FLOOR8;
    if (a >> 16) e = 16u;
    if (a >> (e + 8u)) e += 8u;
    if (a >> (e + 4u)) e += 4u;
    if (a >> (e + 2u)) e += 2u;
    if (a >> (e + 1u)) e += 1u;
    n = e > 15u ? a >> (e - 15u) : a << (15u - e);
    i = (n >> 9) & 63u;
    f = n & 511u;
    return (int32_t)(e << 8) + (int32_t)((MC_LOG2[i] + (((MC_LOG2[i + 1u] - MC_LOG2[i]) * f) >> 9) + 8u) >> 4);
}

AINL int32_t mc_exp2(int32_t x)
{
    int32_t n = x >> 16, sh = 2 - n;
    uint32_t f = (uint32_t)x & 0xFFFFu, i = f >> 10;
    uint32_t m = MC_EXP2[i] + (((MC_EXP2[i + 1u] - MC_EXP2[i]) * (f & 1023u)) >> 10);
    return sh >= 31 ? 0 : sh < 0 ? (int32_t)(m << -sh) : (int32_t)(m >> sh);
}

AINL int32_t mc_mul13(int32_t x, int32_t g)
{
    return (((x >> 8) * g) >> 5) + (((x & 255) * g) >> 13);
}

static void mc_settings(mc_set_t *s, int32_t thr, int32_t rat, int32_t atk, int32_t rel, int32_t gain)
{
    s->on = thr < 0;
    s->thr8 = (15 << 8) + ((thr * 10885) >> 8);
    s->slope14 = MC_SLOPE[rat & 7];
    s->katk = MC_KATK[clamp(atk, 0, 5)];
    s->krel = rel >= 6 ? 0 : MC_KREL[clamp(rel, 0, 5)];
    s->gain16 = gain * 10885;
}

AINL int32_t mc_curve(const mc_set_t *s, int32_t x8)
{
    int32_t d = x8 - s->thr8;
    if (2 * d <= -MC_KNEE)
        return 0;
    if (2 * d < MC_KNEE) {
        int32_t u = d + MC_KNEE / 2;
        return (u * u * s->slope14) >> 15;
    }
    return (d * s->slope14) >> 6;
}

AINL int32_t mc_rise(int32_t y, int32_t to, int32_t k) { return y + ((((to - y) >> 8) * k) >> 12); }
AINL int32_t mc_fall(int32_t y, int32_t to, int32_t k)
{
    y += ((((to - y) >> 8) * k) >> 12) - 1;
    return y < to ? to : y;
}

static __attribute__((noinline)) void mc_run(mc_t *c, const mc_set_t *s, const int32_t *kl, const int32_t *kr,
                                             int32_t *l, int32_t *r, uint32_t n)
{
    uint32_t i, j;
    int32_t gr = c->gr16, slow = c->slow16, g0 = c->g13, pk = c->gr_pk, oq = 0x7FFFFFFF, gq = 0;
    for (i = 0; i < n; i += MC_SUB) {
        uint32_t a = 0;
        int32_t want, o, g1, dg;
        if (kr == kl) {
            for (j = i; j < i + MC_SUB; j++) {
                uint32_t x = (uint32_t)(kl[j] < 0 ? -kl[j] : kl[j]);
                a = x > a ? x : a;
            }
        } else {
            for (j = i; j < i + MC_SUB; j++) {
                uint32_t x = (uint32_t)(kl[j] < 0 ? -kl[j] : kl[j]);
                uint32_t y = (uint32_t)(kr[j] < 0 ? -kr[j] : kr[j]);
                x = x > y ? x : y;
                a = x > a ? x : a;
            }
        }
        want = s->on ? mc_curve(s, mc_log2(a < 0xFFFFFu ? a : 0xFFFFFu)) : 0;
        if (want > gr)
            gr = mc_rise(gr, want, s->katk);
        else if (gr > want)
            gr = mc_fall(gr, want, s->krel ? s->krel : MC_KFAST);
        o = gr;
        if (!s->krel) {
            if (gr > slow)
                slow = mc_rise(slow, gr, MC_KCHG);
            else if (slow > gr)
                slow = mc_fall(slow, gr, MC_KSLOW);
            o = slow > gr ? slow : gr;
        } else {
            slow = 0;
        }
        if (o > pk)
            pk = o;
        if (o != oq)
            oq = o, gq = mc_exp2(s->gain16 - o);
        g1 = gq;
        dg = (g1 - g0) / (int32_t)MC_SUB;
        if ((g0 != 8192 || g1 != 8192) && r)
            for (j = 0; j < MC_SUB; j++) {
                int32_t g = j + 1u == MC_SUB ? g1 : g0 + dg * (int32_t)(j + 1u);
                l[i + j] = mc_mul13(l[i + j], g);
                r[i + j] = mc_mul13(r[i + j], g);
            }
        else if (g0 != 8192 || g1 != 8192)
            for (j = 0; j < MC_SUB; j++) {
                int32_t g = j + 1u == MC_SUB ? g1 : g0 + dg * (int32_t)(j + 1u);
                l[i + j] = mc_mul13(l[i + j], g);
            }
        g0 = g1;
    }
    c->gr16 = gr, c->slow16 = slow, c->g13 = g0, c->gr_pk = pk;
}

static mlim_t ul_mlim;
static mc_t ul_mc = {0, 0, 8192, 0};

AINL void ul_mlim_reset(mlim_t *m)
{
    uint32_t i;
    for (i = 0; i < MLIM_N; i++) {
        m->ring[i] = 0;
        m->dl[i] = m->dr[i] = 0;
    }
    m->hold = m->m2 = m->env16 = m->sum = 0;
    m->cnt = MLIM_HOLD;
    m->pos = 0;
    m->s8 = 0;
    m->g13 = 8192;
}

AINL void ul_mlim_set(mlim_t *m, int32_t ceil)
{
    if (ceil > 0 && ceil <= 7) {
        if (!m->on || m->c8 != MLIM_C8[ceil - 1]) {
            if (!m->on)
                ul_mlim_reset(m);
            m->c8 = MLIM_C8[ceil - 1];
            m->clin = MLIM_CLIN[ceil - 1];
        }
        m->on = 1;
    } else {
        m->on = 0;
    }
}

AINL void ul_mlim_step(mlim_t *m, int32_t *l, int32_t *r)
{
    int32_t al = *l < 0 ? -*l : *l, ar = *r < 0 ? -*r : *r, a = al > ar ? al : ar, q = 0, h16, e, s8, ol, orr;
    uint32_t p = m->pos;
    if (a <= m->clin && !(m->hold | m->env16 | m->sum)) {
        ol = m->dl[p], orr = m->dr[p];
        m->dl[p] = *l, m->dr[p] = *r;
        m->pos = (p + 1u) & (MLIM_N - 1u);
        m->cnt = MLIM_HOLD;
        *l = clamp(ol, -32767, 32767);
        *r = clamp(orr, -32767, 32767);
        return;
    }
    if (a > m->clin) {
        q = mc_log2((uint32_t)a) - m->c8;
        q = q < 0 ? 0 : q;
    }
    if (q >= m->hold) {
        m->hold = q;
        m->cnt = MLIM_HOLD;
        m->m2 = 0;
    } else {
        if (q > m->m2)
            m->m2 = q;
        if (--m->cnt == 0) {
            m->hold = m->m2;
            m->cnt = MLIM_HOLD;
            m->m2 = 0;
        }
    }
    h16 = m->hold << 8;
    e = m->env16;
    if (h16 >= e)
        e = h16;
    else
        e -= (((e - h16) >> 4) * MLIM_K20 >> 16) + 1;
    e = e < h16 ? h16 : e;
    m->env16 = e;
    e = (e + 255) >> 8;
    m->sum += e - m->ring[p];
    m->ring[p] = (uint16_t)e;
    s8 = (m->sum + (int32_t)MLIM_N - 1) >> 6;
    ol = m->dl[p], orr = m->dr[p];
    m->dl[p] = *l, m->dr[p] = *r;
    m->pos = (p + 1u) & (MLIM_N - 1u);
    if (s8) {
        if (s8 != m->s8) {
            m->s8 = s8;
            m->g13 = mc_exp2(-(s8 << 8));
        }
        ol = mc_mul13(ol, m->g13);
        orr = mc_mul13(orr, m->g13);
    }
    *l = clamp(ol, -32767, 32767);
    *r = clamp(orr, -32767, 32767);
}

/* Curated master bus compressor + brickwall limiter modes (G_DRLVL: 0..5)
 * {thr_dB, ratio_idx, atk_idx, rel_idx (6=AUTO), gain_dB, ceil_idx (0=off, 1=-0.1, 2=-0.3, 3=-0.5, 4=-1.0 dB)} */
static const int8_t UL_MCOMP_PRESET[6][6] = {
    {  0, 0, 0, 6, 0, 0},   /* 0 OFF */
    {-12, 1, 4, 6, 2, 4},   /* 1 GLUE: 2:1, 10 ms, AUTO, +2 dB, -1.0 dB ceil */
    {-16, 3, 5, 1, 4, 4},   /* 2 PUNCH: 4:1, 30 ms, 100 ms, +4 dB, -1.0 dB ceil */
    {-22, 5, 3, 1, 6, 3},   /* 3 PUMP: 8:1, 3 ms, 100 ms, +6 dB, -0.5 dB ceil */
    {  0, 0, 0, 6, 2, 4},   /* 4 LIMIT: lookahead brickwall +2 dB, -1.0 dB ceil */
    {-14, 3, 3, 6, 6, 2},   /* 5 MAX: 4:1, 3 ms, AUTO, +6 dB, -0.3 dB ceil */
};

static int ul_master_comp_block(int32_t *l, int32_t *r, uint32_t n)
{
    int32_t mode = clamp(song.g[G_DRLVL], 0, 5);
    mc_set_t s;
    if (!mode) {
        ul_mlim.on = 0;
        ul_mc.gr16 = ul_mc.slow16 = 0;
        ul_mc.g13 = 8192;
        return 0;
    }
    ul_mlim_set(&ul_mlim, UL_MCOMP_PRESET[mode][5]);
    mc_settings(&s, UL_MCOMP_PRESET[mode][0], UL_MCOMP_PRESET[mode][1], UL_MCOMP_PRESET[mode][2],
                UL_MCOMP_PRESET[mode][3], UL_MCOMP_PRESET[mode][4]);
    if (s.on || s.gain16)
        mc_run(&ul_mc, &s, l, r, l, r, n);
    return ul_mlim.on;
}

/* Kick-triggered / MIDI Note / beat-PUMP tempo-synced sidechain ducking (G_DRREV: 0..127) */
static uint8_t ul_duck_trig;
static uint32_t ul_duck_pump_acc;
static int32_t ul_duck_env;       /* 0..32768: 32768 at trigger, decays to 0 over 1/8 note */
static int32_t ul_duck_gain = 32768;

static void ul_duck_hit(void)
{
    if (ul_ext.duck_src == 0u || ul_ext.duck_src == 2u)
        ul_duck_trig = 1;
}

static void duell_duck_midi(uint32_t ch, uint32_t note)
{
    if (ul_ext.duck_src != 1u && ul_ext.duck_src != 2u)
        return;
    if (ul_ext.duck_ch && ul_ext.duck_ch != (uint8_t)((ch & 15u) + 1u))
        return;
    if (ul_ext.duck_note && ul_ext.duck_note != (uint8_t)((note & 127u) + 1u))
        return;
    ul_duck_trig = 1;
}

static void ul_duck_block(uint32_t n)
{
    int32_t amt = clamp(song.g[G_DRREV], 0, 127);
    if (!amt) {
        ul_duck_trig = 0;
        ul_duck_pump_acc = 0;
        ul_duck_env = 0;
        ul_duck_gain = 32768;
        return;
    }
    if (ul_ext.duck_src == 3u && song.playing) {
        uint32_t q = beat_samples();
        ul_duck_pump_acc += n;
        if (ul_duck_pump_acc >= q) {
            ul_duck_pump_acc -= q;
            ul_duck_trig = 1;
        }
    } else if (!song.playing) {
        ul_duck_pump_acc = 0;
    }
    if (ul_duck_trig) {
        ul_duck_trig = 0;
        ul_duck_env = 32768;
    } else if (ul_duck_env > 0) {
        uint32_t rel_blks = (beat_samples() >> 1) / (n ? n : CTL);
        int32_t step = rel_blks > 0u ? (int32_t)(32768u / rel_blks) : 4096;
        ul_duck_env -= step > 0 ? step : 1;
        if (ul_duck_env < 0)
            ul_duck_env = 0;
    }
    /* Smooth quadratic curve: deeper dip at hit, musical lift */
    {
        int32_t c = (ul_duck_env * ul_duck_env) >> 15;
        int32_t dip = (c * amt * 230) >> 15;             /* up to ~-20 dB at DUCK 127 */
        ul_duck_gain = 32768 - clamp(dip, 0, 29491);
    }
}

#endif /* UNLEASHED_FX_MASTER_UL_H */
