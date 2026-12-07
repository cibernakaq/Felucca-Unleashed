/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 the Optimist contributors */
/* STRETCH: PaulStretch-style 4096-pt real FFT extreme time stretching over SAMPLE material
 * (via Optimist, ported to Felucca Unleashed).
 * EDIT 1 (SRC): SRC, POS, STRCH, SMEAR   EDIT 2 (SPEC): TONE, SUB, SHIM, BLUR */
#define ST_N 4096u
#define ST_M 2048u
#define ST_LOG 11u
#define ST_HOP 2048u
#define ST_BLK (ST_HOP / CTL)
#define ST_POLY 8u
#define ST_IN_SH 8
#define ST_OUT_SH 8
_Static_assert(ST_HOP % CTL == 0 && ST_BLK > 8u, "a frame is whole blocks");
#include "ul_wave3_bridge.h"

enum { SP_IDLE, SP_DEC, SP_BREV_A, SP_FFT_A, SP_SPLIT, SP_MAP, SP_ISPLIT, SP_ISPLIT_S, SP_BREV_B, SP_BREV_BS, SP_FFT_B, SP_FFT_BS, SP_OLA, SP_OLA_S, SP_DONE };
typedef struct {
    uint32_t ratio;
    int32_t amp;
} pst_voice_t;
typedef struct {
    const smp_zone_t *z;
    uint32_t scan;
    int32_t pred, idx;
    uint32_t skip;
    uint32_t advq;
    uint32_t dp;
    int32_t dpred, didx;
    uint32_t dpos;
    uint32_t cur, stage, pass;
    uint32_t work, total, blk, pp;
    int32_t rng, nyq;
    int32_t cut;
    uint32_t frm_eng, prev_eng;
    uint32_t beat, seen[NPART], miss[NPART];
    uint32_t age;
    uint32_t last;
    int32_t gt;
    int16_t *play, *next, *tail;
    int16_t *play_side, *next_side, *tail_side;
    uint8_t owner;
    uint8_t phase, ready, zl, src, transient;
    pst_voice_t sv[ST_POLY];
} pst_state_t;

static int32_t pst_a[2u * ST_M] __attribute__((section(".pool")));
static int32_t pst_b[2u * ST_M + 2u] __attribute__((section(".pool")));
static int32_t pst_b_side[2u * ST_M + 2u] __attribute__((section(".pool")));
static int16_t pst_buf[3][ST_HOP] __attribute__((section(".pool")));
static int16_t pst_buf_side[3][ST_HOP] __attribute__((section(".pool")));
static pst_state_t pstx;
#if !defined(__PI32V2__)
#define PST_W3_MAX_SRC 131072u
static float    pst_w3_src[PST_W3_MAX_SRC] __attribute__((section(".pool")));
static uint32_t pst_w3_len __attribute__((section(".pool")));
static double   pst_w3_pos[ST_POLY] __attribute__((section(".pool")));
static double   pst_w3_sub_pos[ST_POLY] __attribute__((section(".pool")));
static double   pst_w3_shm_pos[ST_POLY] __attribute__((section(".pool")));
static float    pst_w3_pitch_st[ST_POLY] __attribute__((section(".pool")));
static uint8_t  pst_w3_reset[ST_POLY] __attribute__((section(".pool")));
static uint8_t  pst_w3_sub_on[ST_POLY] __attribute__((section(".pool")));
static uint8_t  pst_w3_shm_on[ST_POLY] __attribute__((section(".pool")));
static uint8_t  pst_w3_ready __attribute__((section(".pool")));
static float    pst_w3_lp_l __attribute__((section(".pool")));
static float    pst_w3_lp_r __attribute__((section(".pool")));
static fm_adaa2_t pst_w3_adaa __attribute__((section(".pool")));
#endif

AINL int32_t pst_ima_nibble(uint32_t code, int32_t step, int32_t *pred, int32_t *idx)
{
    int32_t vd = step >> 3;
    if (code & 4u) vd += step;
    if (code & 2u) vd += step >> 1;
    if (code & 1u) vd += step >> 2;
    *pred = clamp(*pred + ((code & 8u) ? -vd : vd), -32768, 32767);
    *idx = clamp(*idx + IMA_IDX[code & 7u], 0, 88);
    return *pred;
}
AINL int32_t pst_dec(const smp_zone_t *z, uint32_t pos, int32_t *pred, int32_t *idx)
{
    uint32_t b = SMP_DATA[z->off + (pos >> 1)], code = (pos & 1u) ? (b >> 4) : (b & 15u);
    return pst_ima_nibble(code, IMA_STEP[*idx], pred, idx);
}
AINL void pst_wrap(const smp_zone_t *z, uint32_t *pos, int32_t *pred, int32_t *idx)
{
    if (*pos < z->n)
        return;
    if (z->looped && z->ls < z->n) {
        *pos = z->ls, *pred = z->pred, *idx = z->idx;
    } else {
        *pos = 0, *pred = 0, *idx = 0;
    }
}
AINL uint32_t pst_part(const track_t *t) { return (uint32_t)(t - trk) % NPART; }
AINL uint32_t pst_nz(uint32_t src)
{
    return src < SMP_NSETS ? SMP_SETS[src].nz : usr_nz[(src - SMP_NSETS) % SMP_USER_SLOTS];
}
AINL const smp_zone_t *pst_zone(uint32_t src, uint32_t zl)
{
    return src < SMP_NSETS ? &SMP_ZONES[SMP_SETS[src].z0 + zl] : &usr_zone[(src - SMP_NSETS) % SMP_USER_SLOTS][zl & 15u];
}
static int32_t pst_find(uint32_t src, uint32_t note)
{
    uint32_t i, nz = pst_nz(src);
    int32_t zl = src < SMP_NSETS && nz ? 0 : -1;
    for (i = 0; i < nz && i < 32u; i++) {
        const smp_zone_t *z = pst_zone(src, i);
        if (note >= z->lo && note <= z->hi)
            zl = (int32_t)i;
    }
    return zl;
}

AINL int32_t pst_win(uint32_t i) { return sine_i(((i << 1) + 1u) << 18); }
AINL uint32_t pst_rev(uint32_t i)
{
    i = ((i & 0x555u) << 1) | ((i >> 1) & 0x555u);
    i = ((i & 0x333u) << 2) | ((i >> 2) & 0x333u);
    i = ((i & 0x0F0Fu) << 4) | ((i >> 4) & 0x0F0Fu);
    i = ((i & 0x00FFu) << 8) | ((i >> 8) & 0x00FFu);
    return (i >> 5) & 0x7FFu;
}
AINL int32_t pst_mul14(int32_t a, int32_t w) { return (int32_t)(((int64_t)a * w) >> 14); }

#define U_DEC 1u
#define U_BREV 1u
#define U_BFLY 2u
#define U_SPLIT 6u
#define U_MAP 1u
#define U_ISPLIT 4u
#define U_OLA 1u

static uint32_t sp_dec(uint32_t budget, uint32_t adv)
{
    const smp_zone_t *z = pstx.z;
    uint32_t done = 0;
    while (pstx.skip && done < budget) {
        pst_dec(z, pstx.scan++, &pstx.pred, &pstx.idx);
        pst_wrap(z, &pstx.scan, &pstx.pred, &pstx.idx);
        pstx.skip--, done++;
    }
    if (pstx.skip)
        return done;
    if (pstx.dp == 0) {
        pstx.dpos = pstx.scan, pstx.dpred = pstx.pred, pstx.didx = pstx.idx;
        pstx.frm_eng = 0u;
    }
    while (pstx.dp < ST_N && done < budget) {
        uint32_t i = pstx.dp;
        int32_t s;
        if (i == adv) {
            pstx.scan = pstx.dpos, pstx.pred = pstx.dpred, pstx.idx = pstx.didx;
        }
        s = pst_dec(z, pstx.dpos++, &pstx.dpred, &pstx.didx);
        pst_wrap(z, &pstx.dpos, &pstx.dpred, &pstx.didx);
        pstx.frm_eng += (uint32_t)((s * s) >> 12);
        pst_a[i] = (int32_t)(((int64_t)(s << ST_IN_SH) * pst_win(i)) >> 15);
        pstx.dp++, done++;
    }
    if (pstx.dp >= ST_N) {
        uint32_t avg = pstx.frm_eng >> 10;
        pstx.transient = (avg > (pstx.prev_eng + (pstx.prev_eng >> 1) + 512u)) ? 1u : 0u;
        pstx.prev_eng = avg;
    }
    return done;
}

static uint32_t sp_brev(int32_t *x, uint32_t budget)
{
    uint32_t done = 0;
    while (pstx.cur < ST_M && done < budget) {
        uint32_t i = pstx.cur, j = pst_rev(i);
        if (j > i) {
            int32_t r = x[2u * i], m = x[2u * i + 1u];
            x[2u * i] = x[2u * j], x[2u * i + 1u] = x[2u * j + 1u];
            x[2u * j] = r, x[2u * j + 1u] = m;
        }
        pstx.cur++;
        if (!(pstx.cur & 1u))
            done += U_BREV;
    }
    return done;
}

static uint32_t sp_fft(int32_t *x, int inv, uint32_t budget)
{
    uint32_t done = 0;
    while (pstx.stage < ST_LOG && done < budget) {
        uint32_t s = pstx.stage, half = 1u << s, j = pstx.cur, k = j & (half - 1u);
        uint32_t top = ((j >> s) << (s + 1u)) + k, bot = top + half, ph = k << (31u - s);
        /* Stages 0..9 align with exact 1024-pt SINE entries; only stage 10 needs interpolation */
        int32_t wr, wi;
        if (s < 10u) {
            uint32_t si = ph >> 22;
            wr = SINE[(si + 256u) & 1023u] >> 1;
            wi = SINE[si] >> 1;
        } else {
            wr = sine_i(ph + 0x40000000u) >> 1;
            wi = sine_i(ph) >> 1;
        }
        int32_t br = x[2u * bot], bi = x[2u * bot + 1u], ar = x[2u * top], ai = x[2u * top + 1u], tr, ti;
        if (!inv)
            wi = -wi;
        tr = (int32_t)((((int64_t)br * wr) - ((int64_t)bi * wi)) >> 14);
        ti = (int32_t)((((int64_t)br * wi) + ((int64_t)bi * wr)) >> 14);
        if (inv) {
            x[2u * top] = ar + tr, x[2u * top + 1u] = ai + ti;
            x[2u * bot] = ar - tr, x[2u * bot + 1u] = ai - ti;
        } else {
            x[2u * top] = (ar + tr) >> 1, x[2u * top + 1u] = (ai + ti) >> 1;
            x[2u * bot] = (ar - tr) >> 1, x[2u * bot + 1u] = (ai - ti) >> 1;
        }
        done += U_BFLY;
        if (++pstx.cur == ST_M / 2u)
            pstx.cur = 0, pstx.stage++;
    }
    return done;
}

AINL void pst_turn(int32_t *r, int32_t *i, uint32_t smear)
{
    uint32_t ph = (noise32(&pstx.rng) >> 7) * smear;
    uint32_t si = ph >> 22;
    int32_t c = SINE[(si + 256u) & 1023u] >> 1, s = SINE[si] >> 1, a = *r, b = *i;
    *r = pst_mul14(a, c) - pst_mul14(b, s);
    *i = pst_mul14(a, s) + pst_mul14(b, c);
}
AINL void pst_split1(int32_t ar, int32_t ai, int32_t br, int32_t bi, uint32_t k, int32_t *xr, int32_t *xi)
{
    int32_t er = (ar + br) >> 1, ei = (ai - bi) >> 1, dr = (ar - br) >> 1, di = (ai + bi) >> 1;
    uint32_t ph = k << 20;
    int32_t wr = sine_i(ph + 0x40000000u) >> 1, wi = -(sine_i(ph) >> 1);
    int32_t orr = di, oi = -dr;
    *xr = er + pst_mul14(orr, wr) - pst_mul14(oi, wi);
    *xi = ei + pst_mul14(orr, wi) + pst_mul14(oi, wr);
}
static uint32_t sp_split(uint32_t budget)
{
    uint32_t done = 0;
    if (pstx.cur == 0) {
        int32_t r = pst_a[0], i = pst_a[1];
        pst_a[0] = r + i, pst_a[1] = 0;
        pstx.nyq = r - i;
        pstx.cur = 1;
    }
    while (pstx.cur <= ST_M / 2u && done < budget) {
        uint32_t k = pstx.cur, mk = ST_M - k;
        int32_t ar = pst_a[2u * k], ai = pst_a[2u * k + 1u], br = pst_a[2u * mk], bi = pst_a[2u * mk + 1u], xr, xi, yr, yi;
        pst_split1(ar, ai, br, bi, k, &xr, &xi);
        pst_split1(br, bi, ar, ai, mk, &yr, &yi);
        pst_a[2u * k] = xr, pst_a[2u * k + 1u] = xi;
        if (mk != k) {
            pst_a[2u * mk] = yr, pst_a[2u * mk + 1u] = yi;
        }
        pstx.cur++, done += U_SPLIT;
    }
    return done;
}

AINL void pst_a_bin(int32_t b, int32_t *re, int32_t *im)
{
    if (b < 0) {
        int32_t ab = -b;
        if (ab >= (int32_t)ST_M) { *re = 0; *im = 0; }
        else { *re = pst_a[2 * ab]; *im = -pst_a[2 * ab + 1]; }
    } else if (b == 0) {
        *re = pst_a[0]; *im = 0;
    } else if (b < (int32_t)ST_M) {
        *re = pst_a[2 * b]; *im = pst_a[2 * b + 1];
    } else if (b == (int32_t)ST_M) {
        *re = pstx.nyq; *im = 0;
    } else {
        *re = 0; *im = 0;
    }
}

#if !defined(__PI32V2__) && defined(UNLEASHED_UL_DSP_COMPAT_H)
static inline int32_t pst_sinc8_i32(const int32_t *t, uint32_t frac_q15)
{
    uint32_t p = (frac_q15 >> 9) & 63u, k;
    int32_t sub = (int32_t)(frac_q15 & 511u);
    const int16_t *c0 = UL_SINC8_TAB[p];
    static const int16_t LAST[8] = {0, 0, 0, 0, 16384, 0, 0, 0};
    const int16_t *c1 = (p < 63u) ? UL_SINC8_TAB[p + 1u] : LAST;
    int64_t acc = 0;
    for (k = 0u; k < 8u; k++) {
        int32_t w = (int32_t)c0[k] + ((((int32_t)c1[k] - (int32_t)c0[k]) * sub) >> 9);
        acc += (int64_t)t[k] * w;
    }
    return (int32_t)((acc + 8192) >> 14);
}
#endif

static uint32_t pst_passes(void) { return ST_POLY * 3u; }
static uint32_t sp_map(uint32_t budget, const int16_t *p, int32_t mcut)
{
    uint32_t done = 0;
    int32_t tone = clamp((p[P_E4] << 8) + mcut, 0, 127 << 8), ecut = (tone * 11) >> 15;
    uint32_t kc = 1u << ecut, blur = (uint32_t)clamp(p[P_E7], 0, 127);
    uint32_t smear = (uint32_t)clamp(p[P_E3], 0, 127);
    uint32_t smear_eff = pstx.transient ? (smear >> 2) : smear;
    int32_t dec = clamp(32767 - ((32767 * 8) >> ecut), 0, 32767);
    if (pstx.cur == 0 && pstx.pass == 0) {
        memset(pst_b, 0, sizeof(pst_b));
        memset(pst_b_side, 0, sizeof(pst_b_side));
        done += ST_M / 2u;
    }
    while (pstx.pass < pst_passes() && done < budget) {
        const pst_voice_t *w = &pstx.sv[pstx.pass / 3u];
        uint32_t kind = pstx.pass % 3u, ratio = kind == 0u ? w->ratio : kind == 1u ? w->ratio >> 1 : w->ratio << 1;
        int32_t g = kind == 0u ? w->amp : mulq15(w->amp, (kind == 1u ? p[P_E5] : p[P_E6]) * 258);
        uint32_t m;
        int32_t gt = pstx.cur ? pstx.gt : 32767;
        if (!w->ratio || !g || ratio > (64u << 16) || ratio < 2048u) {
            pstx.pass++, pstx.cur = 0;
            continue;
        }
        uint32_t inv_ratio_q16 = (uint32_t)(((uint64_t)1u << 32) / ratio);
#if !defined(__PI32V2__) && defined(UNLEASHED_UL_DSP_COMPAT_H)
        int use_sinc8 = (ratio > 98304u || inv_ratio_q16 > 98304u);
#else
        int use_sinc8 = 0;
#endif
        for (m = pstx.cur ? pstx.cur : 1u; m < ST_M && done < budget; m++, done += U_MAP) {
            if (m >= kc)
                gt = mulq15(gt, dec);
            int32_t gg = mulq15(g, gt);
            if (!gg)
                break;
            uint32_t q_q12 = (uint32_t)(((uint64_t)m * inv_ratio_q16) >> 4);
            if (blur)
                q_q12 += ((noise32(&pstx.rng) >> 24) * blur) >> 2;
            uint32_t k = q_q12 >> 12;
            if (k >= ST_M)
                break;
            uint32_t f_q15 = (q_q12 & 4095u) << 3;
            int32_t xr = 0, xi = 0;
            if (use_sinc8) {
#if !defined(__PI32V2__) && defined(UNLEASHED_UL_DSP_COMPAT_H)
                int32_t tr[8], ti[8], idx;
                for (idx = 0; idx < 8; idx++)
                    pst_a_bin((int32_t)k + idx - 3, &tr[idx], &ti[idx]);
                xr = pst_sinc8_i32(tr, f_q15);
                xi = pst_sinc8_i32(ti, f_q15);
#endif
            } else {
                int32_t r0, i0, r1, i1, r2, i2, r3, i3;
                pst_a_bin((int32_t)k - 1, &r0, &i0);
                pst_a_bin((int32_t)k,     &r1, &i1);
                pst_a_bin((int32_t)k + 1, &r2, &i2);
                pst_a_bin((int32_t)k + 2, &r3, &i3);
                xr = hermite4_q15((int32_t)f_q15, r0, r1, r2, r3);
                xi = hermite4_q15((int32_t)f_q15, i0, i1, i2, i3);
            }
            xr = mulq15(xr, gg);
            xi = mulq15(xi, gg);
            int32_t sr, si;
            if (smear_eff) {
                uint32_t ph = (noise32(&pstx.rng) >> 7) * smear_eff;
                uint32_t si_m = ph >> 22;
                int32_t cm = SINE[(si_m + 256u) & 1023u] >> 1, sm = SINE[si_m] >> 1;
                uint32_t ph_s = ph + 0x40000000u + (m * 0x01234567u);
                uint32_t si_s = ph_s >> 22;
                int32_t cs = SINE[(si_s + 256u) & 1023u] >> 1, ss = SINE[si_s] >> 1;
                int32_t mr = pst_mul14(xr, cm) - pst_mul14(xi, sm);
                int32_t mi = pst_mul14(xr, sm) + pst_mul14(xi, cm);
                sr = pst_mul14(xr, cs) - pst_mul14(xi, ss);
                si = pst_mul14(xr, ss) + pst_mul14(xi, cs);
                sr = mulq15(sr, 20480);
                si = mulq15(si, 20480);
                xr = mr;
                xi = mi;
            } else {
                int32_t sgn = (m & 1u) ? 9000 : -9000;
                sr = mulq15(-xi, sgn);
                si = mulq15(xr, sgn);
            }
            pst_b[2u * m]      += xr;
            pst_b[2u * m + 1u] += xi;
            pst_b_side[2u * m]      += sr;
            pst_b_side[2u * m + 1u] += si;
        }
        if (m >= ST_M || (done < budget))
            pstx.pass++, pstx.cur = 0;
        else
            pstx.cur = m, pstx.gt = gt;
    }
    return done;
}

AINL void pst_isplit1(int32_t ar, int32_t ai, int32_t br, int32_t bi, uint32_t k, int32_t *zr, int32_t *zi)
{
    int32_t er = (ar + br) >> 1, ei = (ai - bi) >> 1, dr = (ar - br) >> 1, di = (ai + bi) >> 1;
    uint32_t ph = k << 20;
    int32_t wr = sine_i(ph + 0x40000000u) >> 1, wi = sine_i(ph) >> 1;
    int32_t orr = pst_mul14(dr, wr) - pst_mul14(di, wi), oi = pst_mul14(dr, wi) + pst_mul14(di, wr);
    *zr = er - oi;
    *zi = ei + orr;
}
static uint32_t sp_isplit(int32_t *xb, uint32_t budget)
{
    uint32_t done = 0;
    if (pstx.cur == 0) {
        int32_t y0 = xb[0], ym = xb[2u * ST_M];
        xb[0] = (y0 + ym) >> 1, xb[1] = (y0 - ym) >> 1;
        pstx.cur = 1;
    }
    while (pstx.cur <= ST_M / 2u && done < budget) {
        uint32_t k = pstx.cur, mk = ST_M - k;
        int32_t ar = xb[2u * k], ai = xb[2u * k + 1u], br = xb[2u * mk], bi = xb[2u * mk + 1u], zr, zi, yr, yi;
        pst_isplit1(ar, ai, br, bi, k, &zr, &zi);
        pst_isplit1(br, bi, ar, ai, mk, &yr, &yi);
        xb[2u * k] = zr, xb[2u * k + 1u] = zi;
        xb[2u * mk] = yr, xb[2u * mk + 1u] = yi;
        pstx.cur++, done += U_ISPLIT;
    }
    return done;
}

AINL int16_t pst_sat(int32_t x) { return (int16_t)clamp(x, -32767, 32767); }
static uint32_t sp_ola(const int32_t *xb, int16_t *next_buf, int16_t *tail_buf, uint32_t budget)
{
    uint32_t done = 0;
    while (pstx.cur < ST_HOP && done < budget) {
        uint32_t i = pstx.cur, j = i + ST_HOP;
        int32_t lo = xb[i] >> ST_OUT_SH, hi = xb[j] >> ST_OUT_SH;
        lo = mulq15(clamp(lo, -65535, 65535), pst_win(i));
        hi = mulq15(clamp(hi, -65535, 65535), pst_win(j));
        next_buf[i] = pst_sat(tail_buf[i] + lo);
        tail_buf[i] = pst_sat(hi);
        pstx.cur++, done += U_OLA;
    }
    return done;
}

static uint32_t pst_units(const int16_t *p)
{
    uint32_t v, passes = 0;
    for (v = 0; v < ST_POLY; v++)
        if (pstx.sv[v].ratio)
            passes += 1u + (p[P_E5] ? 1u : 0u) + (p[P_E6] ? 1u : 0u);
    return ST_N * U_DEC + ST_M * U_BREV * 3u + 3u * ST_LOG * (ST_M / 2u) * U_BFLY + (ST_M / 2u) * (U_SPLIT + 2u * U_ISPLIT) +
           ST_M / 2u + passes * ST_M * U_MAP + 2u * ST_HOP * U_OLA;
}

static uint32_t pst_adv_q16(int32_t v)
{
    if (v >= 127)
        return 0;
    return ((ST_HOP << 16) / (pow2_q16(clamp(v, 0, 126) * 13 * 192 / 126) >> 8)) << 8;
}

static void pst_work(const track_t *t)
{
    const int16_t *p = t->p;
    uint32_t want = (uint32_t)((uint64_t)pstx.total * (pstx.blk + 1u) / (ST_BLK - 4u)), budget, cap = pstx.total / (ST_BLK / 2u);
    uint32_t adv = pstx.advq >> 16;
    budget = want > pstx.work ? want - pstx.work : 0;
    if (budget > cap)
        budget = cap;
    while (budget && pstx.phase != SP_DONE) {
        uint32_t d = 0;
        switch (pstx.phase) {
        case SP_DEC:
            d = sp_dec(budget, adv);
            if (pstx.dp >= ST_N)
                pstx.phase = SP_BREV_A, pstx.cur = 0, pstx.advq &= 0xFFFFu;
            break;
        case SP_BREV_A:
            d = sp_brev(pst_a, budget);
            if (pstx.cur >= ST_M)
                pstx.phase = SP_FFT_A, pstx.cur = 0, pstx.stage = 0;
            break;
        case SP_FFT_A:
            d = sp_fft(pst_a, 0, budget);
            if (pstx.stage >= ST_LOG)
                pstx.phase = SP_SPLIT, pstx.cur = 0;
            break;
        case SP_SPLIT:
            d = sp_split(budget);
            if (pstx.cur > ST_M / 2u)
                pstx.phase = SP_MAP, pstx.cur = 0, pstx.pass = 0;
            break;
        case SP_MAP:
            d = sp_map(budget, p, pstx.cut);
            if (pstx.pass >= pst_passes())
                pstx.phase = SP_ISPLIT, pstx.cur = 0;
            break;
        case SP_ISPLIT:
            d = sp_isplit(pst_b, budget);
            if (pstx.cur > ST_M / 2u)
                pstx.phase = SP_ISPLIT_S, pstx.cur = 0;
            break;
        case SP_ISPLIT_S:
            d = sp_isplit(pst_b_side, budget);
            if (pstx.cur > ST_M / 2u)
                pstx.phase = SP_BREV_B, pstx.cur = 0;
            break;
        case SP_BREV_B:
            d = sp_brev(pst_b, budget);
            if (pstx.cur >= ST_M)
                pstx.phase = SP_BREV_BS, pstx.cur = 0;
            break;
        case SP_BREV_BS:
            d = sp_brev(pst_b_side, budget);
            if (pstx.cur >= ST_M)
                pstx.phase = SP_FFT_B, pstx.cur = 0, pstx.stage = 0;
            break;
        case SP_FFT_B:
            d = sp_fft(pst_b, 1, budget);
            if (pstx.stage >= ST_LOG)
                pstx.phase = SP_FFT_BS, pstx.cur = 0, pstx.stage = 0;
            break;
        case SP_FFT_BS:
            d = sp_fft(pst_b_side, 1, budget);
            if (pstx.stage >= ST_LOG)
                pstx.phase = SP_OLA, pstx.cur = 0;
            break;
        case SP_OLA:
            d = sp_ola(pst_b, pstx.next, pstx.tail, budget);
            if (pstx.cur >= ST_HOP)
                pstx.phase = SP_OLA_S, pstx.cur = 0;
            break;
        case SP_OLA_S:
            d = sp_ola(pst_b_side, pstx.next_side, pstx.tail_side, budget);
            if (pstx.cur >= ST_HOP)
                pstx.phase = SP_DONE;
            break;
        default:
            break;
        }
        if (!d)
            d = 1;
        pstx.work += d;
        budget = d >= budget ? 0 : budget - d;
    }
}

static void pst_frame(const track_t *t)
{
    pstx.advq = (pstx.advq & 0xFFFFu) + pst_adv_q16(t->p[P_E2]);
    pstx.phase = SP_DEC, pstx.dp = 0, pstx.cur = 0, pstx.stage = 0, pstx.pass = 0, pstx.work = 0, pstx.blk = 0;
    pstx.total = pst_units(t->p) + pstx.skip * U_DEC;
}

static void pst_start(const track_t *t, uint32_t src, uint32_t zl)
{
    uint32_t i;
    const smp_zone_t *z = pst_zone(src, zl);
    pstx.z = z, pstx.src = (uint8_t)src, pstx.zl = (uint8_t)zl;
    pstx.scan = 0, pstx.pred = 0, pstx.idx = 0;
    pstx.skip = z->n > ST_N ? (uint32_t)(((uint64_t)(z->n - ST_N) * (uint32_t)clamp(t->p[P_E1], 0, 127)) >> 7) : 0u;
    pstx.advq = 0;
    pstx.frm_eng = 0u;
    pstx.prev_eng = 0u;
    pstx.transient = 0u;
    for (i = 0; i < ST_HOP; i++) {
        pst_buf[0][i] = pst_buf[1][i] = pst_buf[2][i] = 0;
        pst_buf_side[0][i] = pst_buf_side[1][i] = pst_buf_side[2][i] = 0;
    }
    pstx.play = pst_buf[0], pstx.next = pst_buf[1], pstx.tail = pst_buf[2];
    pstx.play_side = pst_buf_side[0], pstx.next_side = pst_buf_side[1], pstx.tail_side = pst_buf_side[2];
    pstx.ready = 0, pstx.pp = 0;
#if !defined(__PI32V2__)
    if (ul_w3_hooks.stretch_f32 && z && z->n) {
        uint32_t wlen = z->n > PST_W3_MAX_SRC ? PST_W3_MAX_SRC : z->n;
        uint32_t dpos = 0u;
        int32_t dpred = 0, didx = 0;
        for (i = 0; i < wlen; i++) {
            int32_t s = pst_dec(z, dpos++, &dpred, &didx);
            pst_w3_src[i] = (float)s * (1.0f / 32768.0f);
        }
        pst_w3_len = wlen;
        double init_pos = (wlen > ST_N) ? (double)(wlen - ST_N) * ((double)clamp(t->p[P_E1], 0, 127) / 128.0) : 0.0;
        for (i = 0; i < ST_POLY; i++) {
            pst_w3_pos[i] = init_pos;
            pst_w3_sub_pos[i] = init_pos;
            pst_w3_shm_pos[i] = init_pos;
            pst_w3_reset[i] = 1u;
            pst_w3_sub_on[i] = 0u;
            pst_w3_shm_on[i] = 0u;
        }
        pst_w3_lp_l = 0.0f;
        pst_w3_lp_r = 0.0f;
        fm_adaa2_init(&pst_w3_adaa);
        pst_w3_ready = 1u;
    } else {
        pst_w3_ready = 0u;
    }
#endif
    pst_frame(t);
}

static void stretch_note_on(track_t *t, voice_t *v)
{
    uint32_t src = (uint32_t)t->p[P_E0] % SMP_NALL, part = pst_part(t);
    uint32_t vi = (uint32_t)(v - t->v);
    int32_t zl = pst_find(src, v->note);
    v->s[0] = zl;
#if !defined(__PI32V2__)
    if (vi < ST_POLY) {
        double init_pos = (pst_w3_len > ST_N) ? (double)(pst_w3_len - ST_N) * ((double)clamp(t->p[P_E1], 0, 127) / 128.0) : 0.0;
        pst_w3_pos[vi] = init_pos;
        pst_w3_sub_pos[vi] = init_pos;
        pst_w3_shm_pos[vi] = init_pos;
        pst_w3_reset[vi] = 1u;
        pst_w3_sub_on[vi] = 0u;
        pst_w3_shm_on[vi] = 0u;
    }
#endif
    if (zl < 0 || pstx.owner != part + 1u)
        return;
    if (pstx.phase == SP_IDLE || pstx.src != src || pstx.zl != (uint32_t)zl || !pstx.z)
        pst_start(t, src, (uint32_t)zl);
}

static void stretch_block(track_t *t)
{
    uint32_t part = pst_part(t), i, any = 0;
    if (pstx.owner != part + 1u) {
        if (pstx.owner && pstx.seen[part] != pstx.beat) {
            pstx.seen[part] = pstx.beat, pstx.miss[part] = 0;
            return;
        }
        if (pstx.owner && ++pstx.miss[part] < 4u)
            return;
        pstx.owner = (uint8_t)(part + 1u);
        pstx.phase = SP_IDLE;
        for (i = 0; i < ST_POLY; i++)
            pstx.sv[i].ratio = 0;
    }
    for (i = 0; i < ST_POLY; i++)
        any |= t->v[i].active;
    if (!any) {
        pstx.phase = SP_IDLE;
        return;
    }
    pstx.beat++;
    if (pstx.phase == SP_IDLE) {
        uint32_t src = (uint32_t)t->p[P_E0] % SMP_NALL, best = 0, age = 0;
        int32_t zl;
        for (i = 0; i < ST_POLY; i++)
            if (t->v[i].active && t->v[i].age >= age)
                age = t->v[i].age, best = i;
        zl = pst_find(src, t->v[best].note);
        if (zl < 0)
            return;
        pst_start(t, src, (uint32_t)zl);
    }
    if (pstx.blk >= ST_BLK) {
        if (pstx.phase == SP_DONE) {
            int16_t *q = pstx.play, *qs = pstx.play_side;
            pstx.play = pstx.next, pstx.next = q;
            pstx.play_side = pstx.next_side, pstx.next_side = qs;
            pstx.ready = 1;
            pst_frame(t);
        } else {
            for (i = 0; i < ST_HOP; i++) {
                pstx.play[i] = 0;
                pstx.play_side[i] = 0;
            }
            pstx.ready = 0;
            pstx.blk = 0;
            pstx.total += pst_units(t->p);
            pstx.work = 0;
        }
        pstx.pp = 0;
    }
#if !defined(__PI32V2__)
    if (ul_w3_hooks.stretch_f32 && pst_w3_ready) {
        pstx.blk++;
        return;
    }
#endif
    pst_work(t);
    pstx.blk++;
}

static void stretch_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t vi = (uint32_t)(v - t->v);
    const smp_zone_t *z = pstx.z;
    (void)out, (void)n;
    if (pstx.owner != pst_part(t) + 1u || !z || vi >= ST_POLY)
        return;
    pstx.sv[vi].ratio = (uint32_t)(((uint64_t)pow2_q16(clamp(m->pitch16 - z->root16, -2304, 1152)) * z->rate) >> 16);
    pstx.sv[vi].amp = m->amp1;
#if !defined(__PI32V2__)
    {
        float zrate_f = (float)(z->rate ? z->rate : 65536u) * (1.0f / 65536.0f);
        pst_w3_pitch_st[vi] = (float)clamp(m->pitch16 - z->root16, -2304, 1152) * (1.0f / 16.0f)
                            + 12.0f * fm_log2f(zrate_f > 0.0625f ? zrate_f : 0.0625f);
    }
#endif
    if (v->age >= pstx.age)
        pstx.age = v->age, pstx.cut = m->cutoff;
}

static uint32_t stretch_post(track_t *t, int32_t *out, uint32_t n)
{
    uint32_t i, vi, pi = pst_part(t);
    for (vi = 0; vi < ST_POLY; vi++)
        if (!t->v[vi].active)
            pstx.sv[vi].ratio = 0;
    if (pstx.owner != pi + 1u || pstx.phase == SP_IDLE)
        return 0u;
#if !defined(__PI32V2__)
    if (ul_w3_hooks.stretch_f32 && pst_w3_ready && pst_w3_len > 0u && n <= CTL) {
        const int16_t *p = t->p;
        const smp_zone_t *z = pstx.z;
        double base_r = z && z->rate ? ((double)z->rate / 65536.0) : 1.0;
        double time_ratio = (p[P_E2] >= 127) ? 0.0 : (base_r * 65536.0 / (double)pow2_q16(clamp(p[P_E2], 0, 126) * 13 * 192 / 126));
        float sub_g = (float)clamp(p[P_E5], 0, 127) * (0.55f / 127.0f);
        float shm_g = (float)clamp(p[P_E6], 0, 127) * (0.45f / 127.0f);
        int formant_keep = (p[P_E3] < 64) ? 1 : 0;
        float mix_l[CTL], mix_r[CTL];
        float tone01 = (float)clamp((p[P_E4] << 8) + pstx.cut, 0, 127 << 8) * (1.0f / (float)(127 << 8));
        float lp_g = fm_clampf(0.04f + 0.94f * tone01 * tone01, 0.02f, 0.98f);
        int any_v = 0;
        memset(mix_l, 0, n * sizeof(float));
        memset(mix_r, 0, n * sizeof(float));
        for (vi = 0; vi < ST_POLY; vi++) {
            float tmp[CTL], sub_b[CTL], shm_b[CTL];
            float amp_f;
            if (!pstx.sv[vi].ratio || pstx.sv[vi].amp <= 0)
                continue;
            any_v = 1;
            amp_f = (float)pstx.sv[vi].amp * (1.0f / 32768.0f);
            ul_w3_hooks.stretch_f32(vi, pst_w3_src, pst_w3_len, pst_w3_reset[vi], &pst_w3_pos[vi],
                                    time_ratio, pst_w3_pitch_st[vi], formant_keep, 0, tmp, n);
            if (sub_g > 0.02f) {
                uint32_t sub_rst = pst_w3_reset[vi] || !pst_w3_sub_on[vi];
                if (!pst_w3_sub_on[vi]) pst_w3_sub_pos[vi] = pst_w3_pos[vi];
                ul_w3_hooks.stretch_f32(8u + vi, pst_w3_src, pst_w3_len, sub_rst, &pst_w3_sub_pos[vi],
                                        time_ratio, pst_w3_pitch_st[vi] - 12.0f, 0, 0, sub_b, n);
                for (i = 0; i < n; i++) tmp[i] += sub_b[i] * sub_g;
                pst_w3_sub_on[vi] = 1u;
            } else {
                pst_w3_sub_on[vi] = 0u;
            }
            if (shm_g > 0.02f) {
                uint32_t shm_rst = pst_w3_reset[vi] || !pst_w3_shm_on[vi];
                if (!pst_w3_shm_on[vi]) pst_w3_shm_pos[vi] = pst_w3_pos[vi];
                ul_w3_hooks.stretch_f32(16u + vi, pst_w3_src, pst_w3_len, shm_rst, &pst_w3_shm_pos[vi],
                                        time_ratio, pst_w3_pitch_st[vi] + 12.0f, 0, 0, shm_b, n);
                for (i = 0; i < n; i++) tmp[i] += shm_b[i] * shm_g;
                pst_w3_shm_on[vi] = 1u;
            } else {
                pst_w3_shm_on[vi] = 0u;
            }
            pst_w3_reset[vi] = 0u;
            float pan = (vi & 1u) ? 0.25f : -0.25f;
            for (i = 0; i < n; i++) {
                float s = tmp[i] * amp_f;
                mix_l[i] += s * (1.0f - pan);
                mix_r[i] += s * (1.0f + pan);
            }
        }
        if (!any_v)
            return 0u;
        for (i = 0; i < n; i++) {
            float m_f = 0.5f * (mix_l[i] + mix_r[i]);
            float s_f = 0.5f * (mix_l[i] - mix_r[i]);
            pst_w3_lp_l += lp_g * (m_f - pst_w3_lp_l);
            pst_w3_lp_r += lp_g * (s_f - pst_w3_lp_r);
            float y_m = fm_tanh_adaa2(pst_w3_lp_l * 3.4f, &pst_w3_adaa);
            int32_t m_s = (int32_t)(y_m * (float)VOICE_FS);
            int32_t s_s = clamp((int32_t)(pst_w3_lp_r * 3.4f * (float)VOICE_FS), -24000, 24000);
            out[i] += m_s;
            if (sk_dpan_on[pi])
                sk_dpan_side[pi][i] += s_s;
            else
                sk_dpan_side[pi][i] = s_s;
        }
        if (!sk_dpan_on[pi])
            sk_dpan_on[pi] = 1u;
        return 0u;
    }
#endif
    if (!pstx.ready)
        return 0u;
    for (i = 0; i < n && pstx.pp + i < ST_HOP; i++) {
        int32_t m_s = mulq15(pstx.play[pstx.pp + i], VOICE_FS) << 3;
        int32_t s_s = mulq15(pstx.play_side[pstx.pp + i], VOICE_FS) << 3;
        out[i] += m_s;
        if (sk_dpan_on[pi])
            sk_dpan_side[pi][i] += clamp(s_s, -24000, 24000);
        else
            sk_dpan_side[pi][i] = clamp(s_s, -24000, 24000);
    }
    if (!sk_dpan_on[pi]) {
        uint32_t j;
        for (j = i; j < n; j++)
            sk_dpan_side[pi][j] = 0;
        sk_dpan_on[pi] = 1u;
    }
    pstx.pp += n;
    return 0u;
}

static const preset_t STRETCH_PRESETS[] = {
    /* {SRC, POS, STRCH, SMEAR, TONE, SUB, SHIM, BLUR}, {A D S R}, fenv, mono */
    {"GLACIER", {0,  0,  52, 127, 110,  0,  0,   0}, { 90, 100, 127, 100}, 0, 0, FX(0,  0,  0, 60), PAT(5)},
    {"FROZEN",  {0, 64, 127, 127,  96, 20, 30,  40}, {100, 100, 127, 110}, 0, 0, FX(0,  0,  0, 70), PAT(5)},
    {"FOG",     {0, 30,  80, 127,  80, 40,  0,  60}, { 90, 100, 127,  96}, 0, 0, FX(0,  0, 10, 60), PAT(5)},
    {"TIDE",    {0, 10,  40, 100, 100,  0, 20,  10}, { 80, 100, 127,  96}, 0, 0, FX(0, 20, 20, 50), PAT(5)},
    {"DEEP",    {0, 20,  70, 127,  70, 80,  0,  20}, { 90, 100, 127, 100}, 0, 0, FX(0,  0,  0, 50), PAT(5)},
    {"HALO",    {0, 50,  90, 127, 120,  0, 60,  30}, {100, 100, 127, 110}, 0, 0, FX(0, 30, 10, 70), PAT(5)},
    {"PHASEY",  {0,  0,  30,   0, 110,  0,  0,   0}, { 40, 100, 127,  80}, 0, 0, FX(0,  0, 10, 40), PAT(5)},
    {"DUST",    {0, 40, 100, 127,  90,  0,  0, 127}, { 90, 100, 127, 100}, 0, 0, FX(0,  0, 10, 60), PAT(5)},
};

static const engine_t ENG_STRETCH = {
    .name = "STRETCH",
    .page_title = {"SRC", "SPEC"},
    .edit = {
        PN("SRC",   F_ENUM,   0, SMP_NALL - 1,   0, SMP_ALL_NAMES),
        PU("POS",   F_PCT,    0, 127,            0, 0),
        PU("STRCH", F_INT,    0, 127,           52, 0),
        PU("SMEAR", F_PCT,    0, 127,          127, 0),
        PU("TONE",  F_CUTOFF, 0, 127,          110, 0),
        PU("SUB",   F_PCT,    0, 127,            0, 0),
        PU("SHIM",  F_PCT,    0, 127,            0, 0),
        PU("BLUR",  F_PCT,    0, 127,            0, 0),
    },
    .presets = STRETCH_PRESETS,
    .npresets = NELEM(STRETCH_PRESETS),
    .knob = {P_E4, P_E3, P_E2, P_E7},
    .note_on = stretch_note_on,
    .render = stretch_render,
    .block = stretch_block,
    .post = stretch_post,
    .poly = ST_POLY,
};
