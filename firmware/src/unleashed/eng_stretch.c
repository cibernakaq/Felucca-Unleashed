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

enum { SP_IDLE, SP_DEC, SP_BREV_A, SP_FFT_A, SP_SPLIT, SP_MAP, SP_ISPLIT, SP_BREV_B, SP_FFT_B, SP_OLA, SP_DONE };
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
    uint32_t beat, seen[NPART], miss[NPART];
    uint32_t age;
    uint32_t last;
    int32_t gt;
    int16_t *play, *next, *tail;
    uint8_t owner;
    uint8_t phase, ready, zl, src;
    pst_voice_t sv[ST_POLY];
} pst_state_t;

static int32_t pst_a[2u * ST_M] __attribute__((section(".pool")));
static int32_t pst_b[2u * ST_M + 2u] __attribute__((section(".pool")));
static int16_t pst_buf[3][ST_HOP] __attribute__((section(".pool")));
static pst_state_t pstx;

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
    }
    while (pstx.dp < ST_N && done < budget) {
        uint32_t i = pstx.dp;
        int32_t s;
        if (i == adv) {
            pstx.scan = pstx.dpos, pstx.pred = pstx.dpred, pstx.idx = pstx.didx;
        }
        s = pst_dec(z, pstx.dpos++, &pstx.dpred, &pstx.didx);
        pst_wrap(z, &pstx.dpos, &pstx.dpred, &pstx.didx);
        pst_a[i] = (int32_t)(((int64_t)(s << ST_IN_SH) * pst_win(i)) >> 15);
        pstx.dp++, done++;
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
static uint32_t sp_split(uint32_t budget, uint32_t smear)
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
        if (smear)
            pst_turn(&xr, &xi, smear);
        pst_a[2u * k] = xr, pst_a[2u * k + 1u] = xi;
        if (mk != k) {
            if (smear)
                pst_turn(&yr, &yi, smear);
            pst_a[2u * mk] = yr, pst_a[2u * mk + 1u] = yi;
        }
        pstx.cur++, done += U_SPLIT;
    }
    return done;
}

static uint32_t pst_passes(void) { return ST_POLY * 3u; }
static uint32_t sp_map(uint32_t budget, const int16_t *p, int32_t mcut)
{
    uint32_t done = 0;
    int32_t tone = clamp((p[P_E4] << 8) + mcut, 0, 127 << 8), ecut = (tone * 11) >> 15;
    uint32_t kc = 1u << ecut, blur = (uint32_t)clamp(p[P_E7], 0, 127);
    int32_t dec = clamp(32767 - ((32767 * 8) >> ecut), 0, 32767);
    if (pstx.cur == 0 && pstx.pass == 0) {
        memset(pst_b, 0, sizeof(pst_b));
        done += ST_M / 4u;
    }
    while (pstx.pass < pst_passes() && done < budget) {
        const pst_voice_t *w = &pstx.sv[pstx.pass / 3u];
        uint32_t kind = pstx.pass % 3u, ratio = kind == 0u ? w->ratio : kind == 1u ? w->ratio >> 1 : w->ratio << 1;
        int32_t g = kind == 0u ? w->amp : mulq15(w->amp, (kind == 1u ? p[P_E5] : p[P_E6]) * 258);
        uint32_t k, last = pstx.cur ? pstx.last : 0u, kk = 0;
        int32_t gt = pstx.cur ? pstx.gt : 32767;
        if (!w->ratio || !g || ratio > (64u << 16)) {
            pstx.pass++, pstx.cur = 0;
            continue;
        }
        for (k = pstx.cur ? pstx.cur : 1u; k < ST_M && done < budget; k++, done += U_MAP) {
            uint32_t q = k * (ratio >> 4), f;
            int32_t xr = pst_a[2u * k], xi = pst_a[2u * k + 1u], gg;
            if (blur)
                q += ((noise32(&pstx.rng) >> 24) * blur) >> 2;
            kk = q >> 12, f = (q & 4095u) << 3;
            if (kk + 1u > ST_M)
                break;
            while (last < kk) {
                if (last >= kc)
                    gt = mulq15(gt, dec);
                last++;
            }
            gg = mulq15(g, gt);
            if (!gg)
                break;
            xr = mulq15(xr, gg), xi = mulq15(xi, gg);
            pst_b[2u * kk] += mulq15(xr, 32767 - (int32_t)f), pst_b[2u * kk + 1u] += mulq15(xi, 32767 - (int32_t)f);
            pst_b[2u * kk + 2u] += mulq15(xr, (int32_t)f), pst_b[2u * kk + 3u] += mulq15(xi, (int32_t)f);
        }
        if (k >= ST_M || kk + 1u > ST_M || done < budget)
            pstx.pass++, pstx.cur = 0;
        else
            pstx.cur = k, pstx.last = last, pstx.gt = gt;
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
static uint32_t sp_isplit(uint32_t budget)
{
    uint32_t done = 0;
    if (pstx.cur == 0) {
        int32_t y0 = pst_b[0], ym = pst_b[2u * ST_M];
        pst_b[0] = (y0 + ym) >> 1, pst_b[1] = (y0 - ym) >> 1;
        pstx.cur = 1;
    }
    while (pstx.cur <= ST_M / 2u && done < budget) {
        uint32_t k = pstx.cur, mk = ST_M - k;
        int32_t ar = pst_b[2u * k], ai = pst_b[2u * k + 1u], br = pst_b[2u * mk], bi = pst_b[2u * mk + 1u], zr, zi, yr, yi;
        pst_isplit1(ar, ai, br, bi, k, &zr, &zi);
        pst_isplit1(br, bi, ar, ai, mk, &yr, &yi);
        pst_b[2u * k] = zr, pst_b[2u * k + 1u] = zi;
        pst_b[2u * mk] = yr, pst_b[2u * mk + 1u] = yi;
        pstx.cur++, done += U_ISPLIT;
    }
    return done;
}

AINL int16_t pst_sat(int32_t x) { return (int16_t)clamp(x, -32767, 32767); }
static uint32_t sp_ola(uint32_t budget)
{
    uint32_t done = 0;
    while (pstx.cur < ST_HOP && done < budget) {
        uint32_t i = pstx.cur, j = i + ST_HOP;
        int32_t lo = pst_b[i] >> ST_OUT_SH, hi = pst_b[j] >> ST_OUT_SH;
        lo = mulq15(clamp(lo, -65535, 65535), pst_win(i));
        hi = mulq15(clamp(hi, -65535, 65535), pst_win(j));
        pstx.next[i] = pst_sat(pstx.tail[i] + lo);
        pstx.tail[i] = pst_sat(hi);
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
    return ST_N * U_DEC + ST_M * U_BREV + 2u * ST_LOG * (ST_M / 2u) * U_BFLY + (ST_M / 2u) * (U_SPLIT + U_ISPLIT) +
           ST_M / 4u + passes * ST_M * U_MAP + ST_HOP * U_OLA;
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
    uint32_t smear = (uint32_t)clamp(p[P_E3], 0, 127), adv = pstx.advq >> 16;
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
            d = sp_split(budget, smear);
            if (pstx.cur > ST_M / 2u)
                pstx.phase = SP_MAP, pstx.cur = 0, pstx.pass = 0;
            break;
        case SP_MAP:
            d = sp_map(budget, p, pstx.cut);
            if (pstx.pass >= pst_passes())
                pstx.phase = SP_ISPLIT, pstx.cur = 0;
            break;
        case SP_ISPLIT:
            d = sp_isplit(budget);
            if (pstx.cur > ST_M / 2u)
                pstx.phase = SP_BREV_B, pstx.cur = 0;
            break;
        case SP_BREV_B:
            d = sp_brev(pst_b, budget);
            if (pstx.cur >= ST_M)
                pstx.phase = SP_FFT_B, pstx.cur = 0, pstx.stage = 0;
            break;
        case SP_FFT_B:
            d = sp_fft(pst_b, 1, budget);
            if (pstx.stage >= ST_LOG)
                pstx.phase = SP_OLA, pstx.cur = 0;
            break;
        case SP_OLA:
            d = sp_ola(budget);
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
    for (i = 0; i < ST_HOP; i++)
        pst_buf[0][i] = pst_buf[1][i] = pst_buf[2][i] = 0;
    pstx.play = pst_buf[0], pstx.next = pst_buf[1], pstx.tail = pst_buf[2];
    pstx.ready = 0, pstx.pp = 0;
    pst_frame(t);
}

static void stretch_note_on(track_t *t, voice_t *v)
{
    uint32_t src = (uint32_t)t->p[P_E0] % SMP_NALL, part = pst_part(t);
    int32_t zl = pst_find(src, v->note);
    v->s[0] = zl;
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
            int16_t *q = pstx.play;
            pstx.play = pstx.next, pstx.next = q, pstx.ready = 1;
            pst_frame(t);
        } else {
            for (i = 0; i < ST_HOP; i++)
                pstx.play[i] = 0;
            pstx.ready = 0;
            pstx.blk = 0;
            pstx.total += pst_units(t->p);
            pstx.work = 0;
        }
        pstx.pp = 0;
    }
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
    if (v->age >= pstx.age)
        pstx.age = v->age, pstx.cut = m->cutoff;
}

static uint32_t stretch_post(track_t *t, int32_t *out, uint32_t n)
{
    uint32_t i, vi;
    for (vi = 0; vi < ST_POLY; vi++)
        if (!t->v[vi].active)
            pstx.sv[vi].ratio = 0;
    if (pstx.owner != pst_part(t) + 1u || pstx.phase == SP_IDLE || !pstx.ready)
        return 0u;
    for (i = 0; i < n && pstx.pp + i < ST_HOP; i++)
        out[i] += mulq15(pstx.play[pstx.pp + i], VOICE_FS) << 3;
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
