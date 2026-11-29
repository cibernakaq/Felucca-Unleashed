/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Non-duplicate per-track INSERT FX ported from Optimist:
 *   9  SFLD  - Sine wavefolder (in ins_shape)
 *   10 RECT  - Octavia rectifier (in ins_shape)
 *   11 HARM  - Harmonic exciter v + v^2/2 + v^3/4 (in ins_shape)
 *   12 RING  - Sine ring modulator (26 Hz .. 2.6 kHz)
 *   13 SUB   - Analog-style Schmitt-trigger sub-octave generator
 *   14 SLEW  - Peak-tracking slew rate limiter
 *   15 FRMT  - Melodee 3-band vowel formant filter (A E I O U)
 *   16 TAPE  - Melodee 3-SVF wandering mid-inversion & tape roll-off
 *   17 SPIT  - Melodee random resonant BP + peak-tracking crunch
 *   18 JUNO  - Roland Juno-106 MN3009 stereo BBD chorus (fm-106 / KR-106)
 *   19 EQ3   - Ableton-style 3-band Linkwitz-Riley 12 dB/oct DJ EQ
 *   20 WIDE  - Melodee 4-stage swept allpass stereo widener
 *   21 COMP  - Feed-forward track glue compressor (mc_run) */
#ifndef UNLEASHED_FX_INS_UL_H
#define UNLEASHED_FX_INS_UL_H

#define JUNO_CHO_WIDE 1
#include "juno_cho.h"

/* 2^(-i / 16), Q16 (SLEW) */
static const uint16_t IUL_EXPN[16] = {
    65535, 62757, 60097, 57549, 55109, 52773, 50535, 48393,
    46341, 44376, 42495, 40693, 38968, 37316, 35734, 34219,
};

/* Melodee 5-vowel 3-formant SVF table (A E I O U, 33 places, Q13), from Optimist insfx.c */
static const int16_t IUL_FMT[33][9] = {
    {8052, 458, 26, 7975, 654, 53, 7473, 1565, 327}, {8065, 421, 21, 7962, 686, 59, 7486, 1546, 319},
    {8077, 386, 18, 7947, 719, 65, 7499, 1526, 310}, {8089, 355, 15, 7932, 753, 71, 7511, 1509, 303},
    {8099, 326, 13, 7915, 790, 78, 7525, 1489, 294}, {8106, 298, 10, 7898, 827, 86, 7536, 1471, 287},
    {8114, 273, 9, 7880, 867, 95, 7548, 1453, 279},  {8122, 251, 7, 7860, 909, 105, 7560, 1435, 272},
    {8128, 230, 6, 7837, 952, 115, 7572, 1417, 265}, {8130, 222, 6, 7823, 981, 123, 7557, 1440, 274},
    {8134, 214, 5, 7806, 1013, 131, 7542, 1465, 284}, {8136, 206, 5, 7792, 1044, 139, 7526, 1488, 294},
    {8138, 200, 4, 7774, 1076, 148, 7509, 1512, 304}, {8140, 192, 4, 7756, 1109, 158, 7493, 1538, 315},
    {8142, 186, 4, 7736, 1144, 169, 7476, 1562, 326}, {8144, 178, 3, 7717, 1179, 180, 7458, 1587, 337},
    {8146, 173, 3, 7697, 1215, 191, 7440, 1612, 349}, {8142, 184, 4, 7772, 1079, 149, 7448, 1601, 344},
    {8138, 196, 4, 7836, 956, 116, 7456, 1589, 338}, {8134, 210, 5, 7889, 847, 90, 7466, 1576, 332},
    {8130, 224, 6, 7934, 751, 71, 7474, 1563, 327}, {8126, 238, 6, 7972, 663, 55, 7483, 1552, 322},
    {8120, 253, 7, 8002, 588, 43, 7491, 1539, 316}, {8116, 269, 8, 8029, 519, 33, 7499, 1528, 311},
    {8110, 287, 10, 8052, 458, 26, 7506, 1517, 306}, {8114, 275, 9, 8056, 446, 24, 7511, 1511, 303},
    {8118, 263, 8, 8060, 434, 23, 7514, 1504, 301}, {8122, 251, 7, 8064, 425, 22, 7520, 1498, 298},
    {8124, 241, 7, 8067, 413, 21, 7525, 1491, 295}, {8128, 230, 6, 8071, 403, 20, 7528, 1485, 292},
    {8132, 220, 5, 8075, 392, 19, 7531, 1480, 290}, {8134, 210, 5, 8079, 382, 18, 7536, 1473, 288},
    {8136, 202, 5, 8083, 372, 17, 7540, 1467, 285},
};

/* EQ3 gain curve: knob 0..127 -> Q15 gain (0=KILL, 64=1.0 (32768), 127=+6 dB (65380)) */
static inline uint32_t iul_eq_gain(int32_t v)
{
    if (v <= 0)
        return 0u;
    if (v <= 64)
        return (uint32_t)(v * v) << 3;                   /* 0 .. 32768 (square law to 0 dB) */
    return 32768u + (uint32_t)(v - 64) * 518u;           /* 32768 .. ~65402 (+6 dB) */
}

AINL int32_t iul_eq_lp(int32_t *z, int32_t x, uint32_t k)
{
    int32_t v = mulq16(x - *z, k), lp = v + *z;
    *z = lp + v;
    return lp;
}

/* Per-track extended insert state */
typedef struct {
    int32_t z[3][2];         /* SVF states (FRMT, TAPE, SPIT) */
    int32_t c[3];            /* gliding cutoffs (TAPE, SPIT) */
    int32_t bl, tb;          /* TAPE mid inversion */
    int32_t env, g, kq;      /* SUB / SLEW / SPIT detector & state */
    int32_t lo, l1;          /* SUB / SLEW filter & held output */
    int32_t eq[5];           /* EQ3: y1, lo, z1, mid, c */
    int32_t rnd, r;          /* TAPE / SPIT random place */
    uint32_t ph;             /* RING / TAPE / SPIT / WIDE phase */
    int32_t wpx[4], wpy[4];  /* WIDE 4-stage allpass state */
    juno_cho_t jc;           /* JUNO BBD chorus state */
    mc_t comp;               /* COMP track dynamics state */
    uint8_t init;            /* nonzero once initialised for current type */
} ins_ul_t;

static ins_ul_t ins_ul[NTRK];
static juno_cho_s ins_ul_jbuf[NTRK][JUNO_CHO_LEN];
static int16_t ins_ul_comb[NTRK][512];
static uint16_t ins_ul_cw[NTRK];
static int32_t ins_ul_side[NPART][CTL];
static uint8_t ins_ul_sd[NPART];

static void ins_ul_reset(uint32_t ti)
{
    if (ti >= NTRK)
        return;
    memset(&ins_ul[ti], 0, sizeof(ins_ul_t));
    memset(ins_ul_jbuf[ti], 0, sizeof(ins_ul_jbuf[ti]));
    memset(ins_ul_comb[ti], 0, sizeof(ins_ul_comb[ti]));
    ins_ul_cw[ti] = 0;
    ins_ul[ti].jc.ln = ins_ul_jbuf[ti];
    ins_ul[ti].comp.g13 = 8192;
    mi_wrp_reset(ti);
    if (ti < NPART)
        ins_ul_sd[ti] = 0;
}

static __attribute__((noinline)) void ins_ul_run(ins_t *s, const track_t *t, uint32_t ti, int32_t *b, uint32_t n,
                                                 int32_t tw, uint32_t ty)
{
    ins_ul_t *u = &ins_ul[ti];
    int32_t a = clamp(t->p[P_IA], 0, 127), pb = clamp(t->p[P_IB], 0, 127), pc = clamp(t->p[P_IC], 0, 127);
    uint32_t i;

    if (!u->init) {
        ins_ul_reset(ti);
        u->init = 1;
    }

    switch (ty) {
    case 12: { /* RING: A = FREQ (26 Hz..2.6 kHz), B = TONE, C = LEVEL */
        uint32_t inc = (LFO_INC[clamp(40 + ((a * 177) >> 8), 0, 127)] >> CTL_LOG2) << 6;
        int32_t k = ins_lpk(pb), lvl = LEVEL_Q12[pc & 127];
        for (i = 0; i < n; i++) {
            int32_t x = b[i], y, v;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            y = 2 * mulq16(x, (uint32_t)(sine_i(u->ph) + 32768)) - x;
            u->ph += inc;
            y <<= 4;
            v = mulq16(y - s->lp1, (uint32_t)k);
            y = v + s->lp1;
            s->lp1 = y + v;
            y = (((y + 8) >> 4) * lvl) >> 12;
            b[i] = pf_mix(x, y, s->w);
        }
        break;
    }
    case 13: { /* SUB: A = SUB LVL, B = TONE, C = DRY/SUB BALANCE (LEVEL) */
        uint32_t ksub = (uint32_t)a << 9;
        int32_t k = ins_lpk(pb), lvl = LEVEL_Q12[pc & 127];
        int32_t lp = u->lo, l1 = u->l1, e = u->env;
        uint32_t ph = u->ph;
        for (i = 0; i < n; i++) {
            int32_t x = b[i], al, y, v;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            lp += (x - lp) >> 4;
            al = lp < 0 ? -lp : lp;
            e += al > e ? (al - e) >> 3 : -((e - al) >> 10);
            if (!(ph & 2u) && lp > (e >> 3))
                ph ^= 3u;
            else if ((ph & 2u) && lp < -(e >> 3))
                ph &= ~2u;
            l1 += ((ph & 1u ? e : -e) - l1) >> 5;
            y = x + mulq16(l1, ksub);
            y <<= 4;
            v = mulq16(y - s->lp1, (uint32_t)k);
            y = v + s->lp1;
            s->lp1 = y + v;
            y = (((y + 8) >> 4) * lvl) >> 12;
            b[i] = pf_mix(x, y, s->w);
        }
        u->lo = lp; u->l1 = l1; u->env = e; u->ph = ph;
        break;
    }
    case 14: { /* SLEW: A = AMOUNT, B = TONE, C = LEVEL */
        int32_t m = 0, e = u->env, z = u->l1, aa, lim;
        int32_t k = ins_lpk(pb), lvl = LEVEL_Q12[pc & 127];
        for (i = 0; i < n; i++) {
            int32_t v = b[i] < 0 ? -b[i] : b[i];
            if (v > m) m = v;
        }
        e -= e >> 6;
        if (m > e) e = m;
        aa = (a * 21) >> 4;
        lim = mulq16(e, IUL_EXPN[aa & 15]) >> (aa >> 4);
        if (lim < 1) lim = 1;
        for (i = 0; i < n; i++) {
            int32_t x = b[i], y, v;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            z += clamp(x - z, -lim, lim);
            y = z << 4;
            v = mulq16(y - s->lp1, (uint32_t)k);
            y = v + s->lp1;
            s->lp1 = y + v;
            y = (((y + 8) >> 4) * lvl) >> 12;
            b[i] = pf_mix(x, y, s->w);
        }
        u->env = e; u->l1 = z;
        break;
    }
    case 15: { /* FRMT: A = VOWEL (A..U), B = TONE, C = LEVEL */
        tsvf_t c[3];
        uint32_t p = (uint32_t)(a * 2081) >> 8, j = p >> 5, f = p & 31u, kk;
        int32_t lpk = ins_lpk(pb), lvl = LEVEL_Q12[pc & 127];
        if (j > 32u) j = 32u;
        for (kk = 0; kk < 3u; kk++) {
            const int16_t *t0 = &IUL_FMT[j][3u * kk], *t1 = &IUL_FMT[j < 32u ? j + 1u : 32u][3u * kk];
            c[kk].a1 = t0[0] + (((t1[0] - t0[0]) * (int32_t)f) >> 5);
            c[kk].a2 = t0[1] + (((t1[1] - t0[1]) * (int32_t)f) >> 5);
            c[kk].a3 = t0[2] + (((t1[2] - t0[2]) * (int32_t)f) >> 5);
        }
        for (i = 0; i < n; i++) {
            int32_t x = b[i], xs = clamp(x >> 3, -37500, 37500), sum = 0, bp, y, v;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            for (kk = 0; kk < 3u; kk++) {
                tsvf_tick(&c[kk], xs, &u->z[kk][0], &u->z[kk][1], &bp);
                sum += bp;
            }
            y = (x >> 1) + ((((sum >> 2) * 9175) >> 13) << 3);
            y <<= 4;
            v = mulq16(y - s->lp1, (uint32_t)lpk);
            y = v + s->lp1;
            s->lp1 = y + v;
            y = (((y + 8) >> 4) * lvl) >> 12;
            b[i] = pf_mix(x, y, s->w);
        }
        break;
    }
    case 16:   /* TAPE: A = CHAR, B = RATE, C = TONE */
    case 17: { /* SPIT: A = AMT, B = RATE, C = TONE */
        uint32_t spit = (ty == 17u), old = u->ph, kk;
        int32_t rate_idx = spit ? (40 + (pb >> 1)) : (18 + (pb >> 2));
        int32_t tv[3], pk = 0, drv = 1 + (a >> 3), m = 64 + (a >> 1);
        tsvf_t c[3];
        int fresh = (u->rnd == 0);
        if (fresh)
            u->rnd = (int32_t)(0x2545F491u ^ (ti * 2654435761u));
        u->ph += (LFO_INC[clamp(rate_idx, 0, 127)] >> CTL_LOG2) * n;
        if (fresh || u->ph < old)
            u->r = (int32_t)(noise32(&u->rnd) >> 25);
        for (i = 0; spit && i < n; i++) {
            int32_t v = clamp(b[i] >> 3, -37500, 37500);
            if (v < 0) v = -v;
            if (v > pk) pk = v;
        }
        if (spit) {
            tv[0] = 9277 + ((u->r * 18074) >> 7);
            tv[1] = tv[2] = tv[0];
            u->kq = 81920 / (20 + 3 * a);
            u->env = fresh ? pk : u->env - (u->env >> 4);
            if (pk > u->env) u->env = pk;
            u->g = (int32_t)(0x80000000u / (uint32_t)(u->env > 256 ? u->env : 256));
        } else {
            int32_t d = (u->r - 64) * a;
            tv[0] = 9823 + ((d * 45) >> 8);
            tv[1] = 19901 + ((d * 161) >> 8);
            if (tv[1] < tv[0] + 2048) tv[1] = tv[0] + 2048;
            tv[2] = clamp(18000 + pc * 95 - a * 40, 8000, 30000);
            u->tb = a > 32 && (u->r & 64) ? -8192 : 0;
        }
        for (kk = 0; kk < 3u; kk++) {
            u->c[kk] = fresh ? tv[kk] : u->c[kk] + ((tv[kk] - u->c[kk]) >> 3);
            tsvf_coef_k(&c[kk], u->c[kk], spit ? u->kq : 8192);
        }
        if (fresh)
            u->bl = u->tb;
        for (i = 0; i < n; i++) {
            int32_t x = b[i], xs = clamp(x >> 3, -37500, 37500), y, bp;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            if (spit) {
                int32_t uu;
                tsvf_tick(&c[0], xs >> 3, &u->z[0][0], &u->z[0][1], &bp);
                uu = clamp(((bp * u->kq) >> 9), -100000, 100000) * drv;
                y = (int32_t)(((int64_t)softclip((int32_t)(((int64_t)uu * u->g) >> 16)) * u->env) >> 15);
                y = xs + (((y - xs) * m) >> 7);
            } else {
                int32_t lo = tsvf_tick(&c[0], xs, &u->z[0][0], &u->z[0][1], &bp);
                int32_t up = tsvf_tick(&c[1], xs, &u->z[1][0], &u->z[1][1], &bp);
                u->bl += clamp(u->tb - u->bl, -12, 12);
                y = tsvf_tick(&c[2], clamp(xs + (((up - lo) * u->bl) >> 12), -120000, 120000),
                              &u->z[2][0], &u->z[2][1], &bp);
            }
            b[i] = pf_mix(x, y << 3, s->w);
        }
        break;
    }
    case 18: { /* JUNO: A = MODE (0..42 I, 43..84 II, 85..127 I+II), B = DEPTH, C = LEVEL */
        int32_t mid[CTL], sd[CTL];
        uint32_t mode = a < 43 ? 0u : a < 85 ? 1u : 2u;
        int32_t lvl = LEVEL_Q12[pc & 127];
        for (i = 0; i < n; i++)
            mid[i] = b[i];
        juno_cho_ms(&u->jc, mode, (uint32_t)pb, mid, sd, n, 0);
        for (i = 0; i < n; i++) {
            int32_t x = b[i];
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            b[i] = pf_mix(x, (mid[i] * lvl) >> 12, s->w);
            if (ti < NPART)
                ins_ul_side[ti][i] = mulq16((sd[i] * lvl) >> 12, (uint32_t)s->w << 1);
        }
        if (ti < NPART)
            ins_ul_sd[ti] = 1;
        break;
    }
    case 19: { /* EQ3: A = LOW, B = MID, C = HIGH (0=KILL, 64=0dB, 127=+6dB) */
        uint32_t kl = (uint32_t)ins_lpk(42), kh = (uint32_t)ins_lpk(88);   /* ~250 Hz and ~2.5 kHz */
        uint32_t gl = iul_eq_gain(a), gm = iul_eq_gain(pb), gh = iul_eq_gain(pc);
        for (i = 0; i < n; i++) {
            int32_t x = b[i], y1, lo, hs, z1, mid, hi, lo2, y;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            y1 = iul_eq_lp(&u->eq[0], x, kl);
            lo = iul_eq_lp(&u->eq[1], y1, kl);
            hs = 2 * y1 - x - lo;
            z1 = iul_eq_lp(&u->eq[2], hs, kh);
            mid = iul_eq_lp(&u->eq[3], z1, kh);
            hi = 2 * z1 - hs - mid;
            lo2 = 2 * iul_eq_lp(&u->eq[4], lo, kh) - lo;
            y = (int32_t)((((int64_t)lo2 * gl + (int64_t)mid * gm + (int64_t)hi * gh)) >> 15);
            b[i] = pf_mix(x, y, s->w);
        }
        break;
    }
    case 20: { /* WIDE: A = WIDTH, B = RATE, C = LEVEL (Melodee 4-stage swept allpass stereo) */
        uint32_t inc = LFO_INC[clamp(pb >> 2, 0, 127)] >> CTL_LOG2;
        uint32_t q = 16384u + (pf_tri(u->ph + (n >> 1) * inc) >> 1);
        int32_t c = PH_A[q >> 11] + (((PH_A[(q >> 11) + 1u] - PH_A[q >> 11]) * (int32_t)(q & 2047u)) >> 11);
        int32_t lvl = LEVEL_Q12[pc & 127];
        for (i = 0; i < n; i++) {
            int32_t x = b[i], uu = clamp(x, -3000000, 3000000), st, d;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            for (st = 0; st < 4; st++) {
                int32_t y = clamp(u->wpx[st] + (int32_t)(((int64_t)c * (uu - u->wpy[st]) + 8192) >> 14), -3000000, 3000000);
                u->wpx[st] = uu;
                u->wpy[st] = y;
                uu = y;
            }
            d = mulq15(uu - x, a * 258);
            d = mulq16((d * lvl) >> 12, (uint32_t)s->w << 1);
            b[i] = x + (d >> 1);
            if (ti < NPART)
                ins_ul_side[ti][i] = d >> 1;
        }
        u->ph += n * inc;
        if (ti < NPART)
            ins_ul_sd[ti] = 1;
        break;
    }
    case 21: { /* COMP: A = THRS (0..127 -> 0..-36 dB), B = RATIO (0..127 -> 1.5:1..inf), C = MAKEUP (0..+15 dB) */
        int32_t wetb[CTL];
        mc_set_t cs;
        int32_t thr = -(a * 36 / 127);
        int32_t rat = (pb * 7) / 127;
        int32_t gain = (pc * 15) / 127;
        for (i = 0; i < n; i++)
            wetb[i] = b[i];
        mc_settings(&cs, thr < 0 ? thr : -1, rat, 3, 6, gain);
        mc_run(&u->comp, &cs, wetb, wetb, wetb, 0, n);
        for (i = 0; i < n; i++) {
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            b[i] = pf_mix(b[i], wetb[i], s->w);
        }
        break;
    }
    case 22: { /* HRTH (Quantum GammaWave Hearth): tube heat + HF sparks + sub weight */
        int32_t g = 4096 + a * a * 3, b0 = softclip(4800);
        int32_t k = ins_lpk(pb), lvl = LEVEL_Q12[pc & 127];
        for (i = 0; i < n; i++) {
            int32_t x = b[i], v, h, dx, sp, ax, wt, y, f;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            s->hp += ((x << 8) - s->hp) >> 8;
            v = clamp(x - (s->hp >> 8), -230000, 230000);
            h = softclip((((v >> 3) * g) >> 9) + 4800) - b0;
            dx = v - u->l1;
            u->l1 = v;
            sp = softclip(((dx >> 2) * g) >> 10) >> 2;
            ax = v < 0 ? -v : v;
            u->env += (ax - u->env) >> 7;
            wt = (v >= 0 ? u->env : -u->env) >> 3;
            y = clamp(h + sp + wt, -28000, 28000) << 4;
            f = mulq16(y - s->lp1, (uint32_t)k);
            y = f + s->lp1; s->lp1 = y + f;
            f = mulq16(y - s->lp2, (uint32_t)k);
            y = f + s->lp2; s->lp2 = y + f;
            y = (((y + 8) >> 4) * lvl) >> 12;
            s->dc += ((y << 8) - s->dc) >> 9;
            y -= s->dc >> 8;
            b[i] = pf_mix(x, y, s->w);
        }
        break;
    }
    case 23: { /* FLUX (Quantum GammaWave Flux): thermal bias drift + stochastic quantization + tape roll-off */
        int32_t g = 4096 + a * a * 2, k = ins_lpk(pb), lvl = LEVEL_Q12[pc & 127];
        uint32_t qm = (1u << (3u + (uint32_t)a / 20u)) - 1u;
        if (!u->rnd)
            u->rnd = 0x2545F491;
        for (i = 0; i < n; i++) {
            int32_t x = b[i], v, jit, q, y, f;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            s->hp += ((x << 8) - s->hp) >> 8;
            v = clamp(((x - (s->hp >> 8)) >> 3) * g >> 9, -65000, 65000);
            if (((u->ph++) & 7u) == 0u)
                u->rnd = (int32_t)((uint32_t)u->rnd * 1664525u + 1013904223u);
            jit = (u->rnd >> 19) * a >> 6;
            q = (v + jit) & ~(int32_t)qm;
            y = softclip(q + (jit >> 1)) << 4;
            f = mulq16(y - s->lp1, (uint32_t)k);
            y = f + s->lp1; s->lp1 = y + f;
            f = mulq16(y - s->lp2, (uint32_t)k);
            y = f + s->lp2; s->lp2 = y + f;
            y = (((y + 8) >> 4) * lvl) >> 12;
            s->dc += ((y << 8) - s->dc) >> 9;
            y -= s->dc >> 8;
            b[i] = pf_mix(x, y, s->w);
        }
        break;
    }
    case 24: { /* COMB (Quantum Comb Filter): A = FREQ (pitch/delay), B = FDBK, C = DAMP */
        uint32_t inc = pitch_inc((uint32_t)clamp((36 + (a * 60 / 127)) * 16, 0, 2047));
        uint32_t dl = clamp((int32_t)(0xFFFFFFFFu / ((inc >> 4) | 1u)) >> 4, 16, 500);
        int32_t fb = (pb * 30400) / 127, dk = 32767 - pc * 220;
        int16_t *cb = ins_ul_comb[ti];
        uint16_t wp = ins_ul_cw[ti];
        for (i = 0; i < n; i++) {
            int32_t x = b[i], o = cb[(wp - dl) & 511u], v;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            u->lo = o + mulq15(u->lo - o, 32767 - dk);
            v = clamp((x >> 1) + mulq15(u->lo, fb), -32767, 32767);
            cb[wp] = (int16_t)v;
            wp = (uint16_t)((wp + 1u) & 511u);
            b[i] = pf_mix(x, clamp((x >> 1) + o, -32767, 32767), s->w);
        }
        ins_ul_cw[ti] = wp;
        break;
    }
    case 25: { /* SCRM (Quantum Scream SVF): A = CUT, B = RES, C = DRIVE (self-saturating integrator) */
        tsvf_t c;
        int32_t drv = 4096 + (pc * pc * 2), ic1 = u->z[0][0], ic2 = u->z[0][1];
        tsvf_coef(&c, a << 8, pb);
        for (i = 0; i < n; i++) {
            int32_t x = b[i], xi = clamp(((x >> 2) * drv) >> 10, -100000, 100000);
            int32_t v3 = xi - ic2;
            int32_t v1 = (c.a1 * ic1 + c.a2 * v3) >> 13;
            int32_t v2 = ic2 + ((c.a2 * ic1 + c.a3 * v3) >> 13);
            int32_t s1 = softclip((2 * v1 - ic1) >> 1) << 1;
            int32_t y;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            ic1 = clamp(s1, -150000, 150000);
            ic2 = clamp(2 * v2 - ic2, -150000, 150000);
            y = soft_knee(v2 + (softclip(v1) >> 1), 28000);
            b[i] = pf_mix(x, y, s->w);
        }
        u->z[0][0] = ic1; u->z[0][1] = ic2;
        break;
    }
    case 26: { /* NTCH (Quantum Notch <-> Shelf SVF): A = FREQ, B = RES, C = SHLF morph (0=notch, 127=shelf) */
        tsvf_t c;
        int32_t k = 8192 - pb * 7600 / 127, ic1 = u->z[0][0], ic2 = u->z[0][1], sh = pc * 258;
        tsvf_coef_k(&c, a << 8, k);
        for (i = 0; i < n; i++) {
            int32_t x = b[i], v3 = x - ic2;
            int32_t v1 = (c.a1 * ic1 + c.a2 * v3) >> 13;
            int32_t v2 = ic2 + ((c.a2 * ic1 + c.a3 * v3) >> 13);
            int32_t bp = (k * v1) >> 12;
            int32_t yn = x - bp, ys = soft_knee(x + v2, 30000);
            int32_t y = yn + mulq15(ys - yn, sh);
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            ic1 = clamp(2 * v1 - ic1, -150000, 150000);
            ic2 = clamp(2 * v2 - ic2, -150000, 150000);
            b[i] = pf_mix(x, y, s->w);
        }
        u->z[0][0] = ic1; u->z[0][1] = ic2;
        break;
    }
    case 27: { /* APAN (Quantum Auto-Pan): A = RATE, B = DEPTH, C = WAVE (SIN/TRI/SQR/RND) */
        uint32_t inc = LFO_INC[a & 127] >> CTL_LOG2, wv = (uint32_t)pc >> 5;
        int32_t dep = pb * 258;
        if (!u->rnd)
            u->rnd = 0x517CC1B7;
        for (i = 0; i < n; i++) {
            uint32_t old = u->ph;
            int32_t x = b[i], lv, pan, sd;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            u->ph += inc;
            if (wv == 3u && u->ph < old) {
                u->rnd = (int32_t)((uint32_t)u->rnd * 1664525u + 1013904223u);
                u->r = u->rnd >> 16;
            }
            lv = wv == 0u ? osc_sine(u->ph)
               : wv == 1u ? osc_tri(u->ph)
               : wv == 2u ? (u->ph < 0x80000000u ? 32767 : -32767)
               : u->r;
            pan = mulq15(lv, dep);
            sd = mulq16(mulq15(x, pan), (uint32_t)s->w << 1);
            if (ti < NPART)
                ins_ul_side[ti][i] = sd;
        }
        if (ti < NPART)
            ins_ul_sd[ti] = 1;
        break;
    }
    case 28:   /* WARPS (Mutable Instruments Warps: 6x-OS Xmod + 20-Band Vocoder) */
    case 29: { /* FREQS (Mutable Instruments Warps Easter Egg: Bode Frequency Shifter) */
        int32_t mid[CTL], sd[CTL];
        float note = (t->m_key >= 24u && t->m_key <= 96u) ? (float)t->m_key : 60.0f;
        mi_wrp_process(ti, ty == 29u ? 1 : 0, b, mid, sd, n,
                       (float)a * (1.0f / 127.0f),
                       (float)pb * (1.0f / 127.0f),
                       (float)pc * (1.0f / 127.0f),
                       note);
        for (i = 0; i < n; i++) {
            int32_t x = b[i];
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            b[i] = pf_mix(x, mid[i], s->w);
            if (ti < NPART)
                ins_ul_side[ti][i] = mulq16(sd[i], (uint32_t)s->w << 1);
        }
        if (ti < NPART)
            ins_ul_sd[ti] = 1;
        break;
    }
    default:
        break;
    }
}

#endif /* UNLEASHED_FX_INS_UL_H */
