/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Frederic Valente (@fvalente), Guillermo Lauria (Quantum GammaWave)
 * Ported to Felucca Unleashed: DRUM-X Microtonic-style A/B morphable drum voice engine. */
#ifndef UNLEASHED_QG_DRUMX_VOICE_H
#define UNLEASHED_QG_DRUMX_VOICE_H

enum { QDXW_SINE, QDXW_FM, QDXW_METAL, QDXW_BELL };
enum { QDXF_LP, QDXF_BP, QDXF_HP };
#define QDX_MODE(w, f, snap) ((uint8_t)((w) | ((f) << 2) | ((snap) << 4)))
enum { QDXM_DECAY, QDXM_LONG, QDXM_NOISE, QDXM_SINE };
#define QDX_DRIVE 0x80u
enum { QDXP_PITCH, QDXP_PMOD, QDXP_DECAY, QDXP_NOISE, QDXP_COLOR, QDXP_N };
enum { QDXX_CLASSIC, QDXX_SNARE, QDXX_CLAP };

typedef struct {
    uint8_t mode;
    uint8_t a[QDXP_N], b[QDXP_N];
} qdx_lane_t;

typedef struct {
    uint32_t ph, ph2, inc;
    int32_t ea, en, ep;
    int32_t ic1, ic2, rng;
    int32_t mo;
    uint32_t ph3;
    int32_t lp, hl;
    int32_t b1, b2;
    uint32_t ph4;
    uint8_t live, trig, choke;
    int32_t ck, chp, t1, t2, dc, xo, es;
    uint8_t age, gap;
} qdx_voice_t;

static const uint16_t QDX_RATIO[4] = {4096, 4096, 6021, 11305};

static uint32_t qdx_exp2(uint32_t x)
{
    uint32_t f = x & 4095u, m;
    m = 65536u + ((f * (45594u + ((f * (14851u + ((f * 5092u) >> 12))) >> 12))) >> 12);
    return m << (x >> 12);
}

static uint32_t qdx_kb(uint32_t us)
{
    uint32_t x = 47554467u / (us | 1u), x2, x3, x4, k;
    if (x > 46000u)
        x = 46000u;
    x2 = (x * x) >> 16;
    x3 = (x2 * x) >> 16;
    x4 = (x3 * x) >> 16;
    k = 65536u - x + (x2 >> 1) - x3 / 6u + x4 / 24u;
    return k > 65535u ? 65535u : k;
}

static inline void qdx_trigger(qdx_voice_t *v) { v->trig = 1; v->choke = 0; }
static inline void qdx_choke(qdx_voice_t *v)   { if (v->live) v->choke = 1; }
static uint32_t qdx_tau(uint32_t d)            { return ((qdx_exp2(d * 9u * 4096u / 127u) >> 8) * 3000u) >> 8; }

static inline int32_t qdx_tri(uint32_t ph, uint32_t inc)
{
    return ul_osc_tri_blamp(ph, inc);
}

static __attribute__((noinline)) void qdx_layer(qdx_voice_t *v, int32_t *y, uint32_t n, uint32_t *php, uint32_t *ph2p,
                                                int32_t *op, int32_t inc, int32_t dinc, int32_t ga, int32_t dga,
                                                int32_t ix, int32_t dix, uint32_t ratio, int32_t fbk, int32_t lay)
{
    uint32_t i, ph = *php, ph2 = *ph2p, ph4 = v->ph4;
    int32_t o = *op, lx = lay * lay * 600, lm = lay * 3;
    if (ix || dix)
        for (i = 0; i < n; i++, inc += dinc, ga += dga, ix += dix) {
            int32_t o2;
            uint32_t inc4 = ((uint32_t)inc >> 6) * 1448u;
            o = sine_i(ph + (uint32_t)(sine_i(ph2) * ix) * 512u + (uint32_t)(o * fbk));
            o2 = qdx_tri(ph4 + (uint32_t)o * (uint32_t)lx, inc4);
            y[i] = mulq15(o + (((o2 - o) * lm) >> 6), ga >> 8);
            ph += (uint32_t)inc << 4;
            ph2 += ((uint32_t)inc >> 8) * ratio;
            ph4 += inc4;
        }
    else
        for (i = 0; i < n; i++, inc += dinc, ga += dga) {
            int32_t o2;
            uint32_t inc4 = ((uint32_t)inc >> 6) * 1448u;
            o = sine_i(ph + (uint32_t)(o * fbk));
            o2 = qdx_tri(ph4 + (uint32_t)o * (uint32_t)lx, inc4);
            y[i] = mulq15(o + (((o2 - o) * lm) >> 6), ga >> 8);
            ph += (uint32_t)inc << 4;
            ph4 += inc4;
        }
    *php = ph; *ph2p = ph2; *op = o; v->ph4 = ph4;
}

/* GW-1 full-rate trap SNARE / CLAP voice model */
static __attribute__((noinline)) void qdx_run_sn(const qdx_lane_t *L, qdx_voice_t *v, int32_t morph, int32_t tune16,
                                                 int32_t dofs, int32_t cofs, int32_t nofs, uint32_t mdl, int32_t *y,
                                                 uint32_t n)
{
    int32_t q[QDXP_N];
    uint32_t i, snap = (L->mode >> 4) & 1u, hold;
    uint32_t clap = (mdl & 3u) == QDXX_CLAP, ph = v->ph, ph2 = v->ph2, kb, kn;
    int32_t p16, depth, inc, inc1, dinc;
    int32_t eb, en, eb1, en1, deb, den, es, es1, des, ck = v->ck, chp = v->chp, x, xo = v->xo, dc = v->dc;
    int32_t t1 = v->t1, t2 = v->t2, ic1 = v->ic1, ic2 = v->ic2, b1 = v->b1, b2 = v->b2, rng = v->rng, gb, gn;
    int32_t drv = 16 + (int32_t)((mdl >> 2) & 15u) * 8, cf, ct;
    tsvf_t c1, c2, c3;
    if (!v->live && !v->trig) {
        for (i = 0; i < n; i++) y[i] = 0;
        return;
    }
    morph = clamp(morph, 0, 127);
    for (i = 0; i < QDXP_N; i++)
        q[i] = L->a[i] + ((L->b[i] - L->a[i]) * morph) / 127;
    q[QDXP_DECAY] = clamp(q[QDXP_DECAY] + dofs, 0, 127);
    q[QDXP_COLOR] = clamp(q[QDXP_COLOR] + cofs, 0, 127);
    q[QDXP_NOISE] = clamp(q[QDXP_NOISE] + nofs, 0, 127);
    hold = ((uint32_t)q[QDXP_DECAY] * 689u) / 1000u;
    p16 = 384 + q[QDXP_PITCH] * 12 + tune16;
    depth = clap ? 0 : q[QDXP_PMOD] * 192 / 127;
    cf = 15514 + q[QDXP_COLOR] * 85;
    ct = clamp(cf + 6487, 26493, 31026);
    if (v->trig) {
        v->trig = 0; v->live = 1;
        v->ea = v->en = v->es = 1 << 30;
        v->ep = 32767;
        ph = ph2 = 0;
        ic1 = ic2 = b1 = b2 = t1 = t2 = dc = xo = chp = 0;
        ck = 32767;
        if (!rng) rng = 0x2545F491;
        v->age = 0;
        v->gap = (uint8_t)(5u + (uint32_t)q[QDXP_PMOD] * 11u / 127u + ((uint32_t)rng >> 30));
        v->inc = pitch_inc((uint32_t)clamp(p16 + depth, 0, 2047));
    }
    kb = v->choke ? qdx_kb(1500u) : v->age < hold ? 65535u : qdx_kb(snap ? 3000u : 3000u + (uint32_t)q[QDXP_DECAY] * 150u);
    kn = v->choke ? kb : qdx_kb(snap ? 3500u : 3000u + (uint32_t)q[QDXP_DECAY] * 300u);
    eb = v->ea; en = v->en; es = v->es;
    eb1 = kb == 65535u ? eb : mulq16(eb, kb);
    es1 = v->choke ? mulq16(es, kb) : v->age < hold ? es : mulq16(es, qdx_kb(10000u));
    if (clap && !v->choke && v->age < 2u * v->gap) {
        en1 = mulq16(en, qdx_kb(2500u));
        if ((v->age + 1u) % v->gap == 0u) en1 = 1 << 30;
    } else if (!v->choke && v->age < (clap ? 2u * v->gap : 0u) + hold)
        en1 = en;
    else
        en1 = mulq16(en, kn);
    if (v->age < 255u) v->age++;
    v->ep = (int32_t)(((uint32_t)v->ep * qdx_kb(4000u)) >> 16);
    inc = (int32_t)(v->inc >> 1);
    inc1 = (int32_t)(pitch_inc((uint32_t)clamp(p16 + ((depth * v->ep) >> 15), 0, 2047)) >> 1);
    dinc = (inc1 - inc) / (int32_t)n;
    gn = q[QDXP_NOISE] * 45;
    gb = 5734 - gn;
    deb = ((eb1 >> 15) - (eb >> 15)) / (int32_t)n;
    den = ((en1 >> 15) - (en >> 15)) / (int32_t)n;
    des = ((es1 >> 15) - (es >> 15)) / (int32_t)n;
    eb >>= 15; en >>= 15; es >>= 15;
    tsvf_coef_k(&c1, cf, 2731);
    tsvf_coef_k(&c2, cf + 3589, 4096);
    tsvf_coef_k(&c3, ct, 5793);
    for (i = 0; i < n; i++, inc += dinc, eb += deb, en += den, es += des) {
        int32_t r = (int32_t)noise32(&rng) >> 16, body, nz, v1, v2, v3, h, m, a;
        body = mulq15(sine_i(ph), eb) + mulq15((sine_i(ph2) * 3932) >> 15, es);
        ph += (uint32_t)inc << 1;
        ph2 += (uint32_t)inc;
        v3 = r - ic2;
        v1 = (c1.a1 * ic1 + c1.a2 * v3) >> 13;
        v2 = ic2 + ((c1.a2 * ic1 + c1.a3 * v3) >> 13);
        ic1 = clamp(2 * v1 - ic1, -150000, 150000);
        ic2 = clamp(2 * v2 - ic2, -150000, 150000);
        nz = (v1 * 5420) >> 12;
        v3 = r - b2;
        a = (c2.a1 * b1 + c2.a2 * v3) >> 13;
        v2 = b2 + ((c2.a2 * b1 + c2.a3 * v3) >> 13);
        b1 = clamp(2 * a - b1, -150000, 150000);
        b2 = clamp(2 * v2 - b2, -150000, 150000);
        nz += (a * 3584) >> 12;
        h = r - chp;
        chp += (h * 1017) >> 12;
        ck = (ck * 31553) >> 15;
        x = ((body * gb) >> 12) + ((mulq15(nz, en) * gn) >> 12) + (mulq15(h, ck) >> 1);
        x = (x * drv) >> 4;
        m = clamp((xo + x) >> 2, -24576, 24576);
        a = clamp(x >> 1, -24576, 24576);
        xo = x;
        m -= ((((m * m) >> 14) * m) >> 14) * 4855 >> 15;
        a -= ((((a * a) >> 14) * a) >> 14) * 4855 >> 15;
        h = m + a;
        v3 = h - t2;
        v1 = (c3.a1 * t1 + c3.a2 * v3) >> 13;
        v2 = t2 + ((c3.a2 * t1 + c3.a3 * v3) >> 13);
        t1 = clamp(2 * v1 - t1, -150000, 150000);
        t2 = clamp(2 * v2 - t2, -150000, 150000);
        dc += (v2 * 256 - dc) >> 9;
        y[i] = clamp(((v2 - (dc >> 8)) * 23000) >> 15, -32767, 32767);
    }
    v->ph = ph; v->ph2 = ph2; v->ck = ck; v->chp = chp; v->xo = xo; v->dc = dc; v->t1 = t1; v->t2 = t2;
    v->ic1 = ic1; v->ic2 = ic2; v->b1 = b1; v->b2 = b2; v->rng = rng;
    v->ea = eb1; v->en = en1; v->es = es1; v->inc = (uint32_t)inc1 << 1;
    if (v->age > hold + 4u && v->ea < (1 << 19) && v->en < (1 << 19) && v->es < (1 << 19) && ck < 8) {
        v->live = 0; v->hl = 0;
    }
}

/* Classic Microtonic-inspired half-rate A/B morphable drum voice */
static __attribute__((noinline)) void qdx_run(const qdx_lane_t *L, qdx_voice_t *v, int32_t morph, int32_t tune16,
                                              int32_t dofs, int32_t cofs, int32_t nofs, int32_t fold_in, int32_t fm_in,
                                              uint8_t lay_byte, int32_t *y, uint32_t n)
{
    int32_t q[QDXP_N], p16, depth, ea1, en1, ep1, og, ng, ga, dga, gn, dgn, kd, inc, dinc;
    uint32_t i, k, wave = L->mode & 3u, flt = (L->mode >> 2) & 3u, ta, tn, tp, kb, inc1, nf = n;
    int32_t lay = (int32_t)(lay_byte & 15u), lfb = (int32_t)(lay_byte >> 4);
    tsvf_t c;
    if (!v->live && !v->trig) {
        for (i = 0; i < n; i++) y[i] = 0;
        return;
    }
    n >>= 1;
    morph = clamp(morph, 0, 127);
    for (k = 0; k < QDXP_N; k++)
        q[k] = L->a[k] + ((L->b[k] - L->a[k]) * morph) / 127;
    q[QDXP_DECAY] = clamp(q[QDXP_DECAY] + dofs, 0, 127);
    q[QDXP_COLOR] = clamp(q[QDXP_COLOR] + cofs, 0, 127);
    q[QDXP_NOISE] = clamp(q[QDXP_NOISE] + nofs, 0, 127);
    ta = qdx_tau((uint32_t)q[QDXP_DECAY]);
    tn = (L->mode >> 4) & 1u ? ta >> 2 : ta;
    tp = ((L->mode >> 5) & 3u) == QDXM_LONG ? (uint32_t)clamp((int32_t)(ta / 2u), 4000, 250000)
                                            : (uint32_t)clamp((int32_t)(ta / 6u), 1000, 40000);
    p16 = 384 + q[QDXP_PITCH] * 12 + tune16;
    depth = q[QDXP_PMOD] * 6;
    if (v->trig) {
        v->trig = 0; v->live = 1;
        v->ea = v->en = 1 << 30;
        v->ep = 32767;
        v->ph = v->ph2 = v->ph4 = 0;
        v->ic1 = v->ic2 = v->b1 = v->b2 = v->mo = 0;
        if (!v->rng) v->rng = 0x2545F491;
        v->inc = pitch_inc((uint32_t)clamp(p16 + depth, 0, 2047));
    }
    kb = v->choke ? qdx_kb(1500u) : qdx_kb(ta);
    ea1 = mulq16(v->ea, kb);
    en1 = mulq16(v->en, v->choke ? kb : qdx_kb(tn));
    ep1 = (int32_t)(((uint32_t)v->ep * qdx_kb(tp)) >> 16);
    {
        uint32_t pm = (L->mode >> 5) & 3u;
        int32_t off = (depth * ep1) >> 15;
        if (pm == QDXM_NOISE) {
            int32_t r = v->rng ? v->rng : 0x2545F491;
            off = (off * ((int32_t)noise32(&r) >> 17)) >> 14;
            v->rng = r;
        } else if (pm == QDXM_SINE) {
            v->ph3 += v->inc << 2;
            off = (off * sine_i(v->ph3)) >> 15;
        }
        inc1 = pitch_inc((uint32_t)clamp(p16 + off, 0, 2047));
    }
    ng = q[QDXP_NOISE] * 258;
    og = ((32767 - ng) * 11) >> 4;
    ng = (ng * 11) >> 4;
    ga = mulq15(og, v->ea >> 15) << 8;
    dga = ((mulq15(og, ea1 >> 15) << 8) - ga) / (int32_t)n;
    gn = mulq15(ng, v->en >> 15) << 8;
    dgn = ((mulq15(ng, en1 >> 15) << 8) - gn) / (int32_t)n;
    inc = (int32_t)(v->inc >> 4) * 2;
    dinc = ((int32_t)(inc1 >> 4) * 2 - inc) / (int32_t)n;
    if (og) {
        uint32_t ph = v->ph;
        int32_t fold = clamp(fold_in, 0, 127), fm = clamp(fm_in, 0, 127);
        int32_t adv = fm || lfb || lay;
        if (wave == QDXW_SINE && q[QDXP_COLOR] && !adv) {
            int32_t g = 4096 + q[QDXP_COLOR] * 48;
            for (i = 0; i < n; i++, inc += dinc, ga += dga) {
                y[i] = mulq15(softclip((sine_i(ph) * g) >> 12), ga >> 8);
                ph += (uint32_t)inc << 4;
            }
        } else if (wave == QDXW_SINE && !adv) {
            for (i = 0; i < n; i++, inc += dinc, ga += dga) {
                y[i] = mulq15(sine_i(ph), ga >> 8);
                ph += (uint32_t)inc << 4;
            }
        } else if (!adv) {
            uint32_t ph2 = v->ph2, ratio = QDX_RATIO[wave];
            int32_t idx = q[QDXP_COLOR] * 3;
            for (i = 0; i < n; i++, inc += dinc, ga += dga) {
                y[i] = mulq15(sine_i(ph + (uint32_t)(sine_i(ph2) * idx) * 512u), ga >> 8);
                ph += (uint32_t)inc << 4;
                ph2 += ((uint32_t)inc >> 8) * ratio;
            }
            v->ph2 = ph2;
        } else {
            uint32_t ph2 = v->ph2, ratio = wave == QDXW_SINE ? 8192u : QDX_RATIO[wave];
            int32_t base = wave == QDXW_SINE ? 0 : q[QDXP_COLOR] * 3;
            int32_t ix = base + ((fm * 3 * v->ep) >> 15);
            int32_t dix = ((base + ((fm * 3 * ep1) >> 15)) - ix) / (int32_t)n;
            int32_t o = v->mo, fbk = (lfb > 15 ? 15 : lfb) * 4096;
            if (lay) {
                qdx_layer(v, y, n, &ph, &ph2, &o, inc, dinc, ga, dga, ix, dix, ratio, fbk, lay);
            } else {
                for (i = 0; i < n; i++, inc += dinc, ga += dga, ix += dix) {
                    o = sine_i(ph + (uint32_t)(sine_i(ph2) * ix) * 512u + (uint32_t)(o * fbk));
                    y[i] = mulq15(o, ga >> 8);
                    ph += (uint32_t)inc << 4;
                    ph2 += ((uint32_t)inc >> 8) * ratio;
                }
            }
            v->ph2 = ph2;
            v->mo = o;
        }
        v->ph = ph;
        if (L->mode & QDX_DRIVE)
            for (i = 0; i < n; i++)
                y[i] = (softclip(y[i] * 3) * 22000) >> 15;
        if (fold) {
            int32_t g = 16 + ((fold * 5) >> 3);
            for (i = 0; i < n; i++) {
                int32_t vv = clamp((y[i] * g) >> 4, -5 * 16384, 5 * 16384), a;
                for (a = 0; a < 3; a++)
                    vv = vv > 16384 ? 32768 - vv : vv < -16384 ? -32768 - vv : vv;
                y[i] = (vv * 3) >> 1;
            }
        }
    } else {
        for (i = 0; i < n; i++) y[i] = 0;
    }
    if (ng) {
        int32_t ic1 = v->ic1, ic2 = v->ic2, rng = v->rng;
        kd = flt == QDXF_BP ? 2400 : 6000;
        tsvf_coef_k(&c, (q[QDXP_COLOR] + 14) << 8, kd);
#define QDX_NZ(OUT)                                                                         \
        for (i = 0; i < n; i++, gn += dgn) {                                                \
            int32_t r = (((int32_t)noise32(&rng) >> 17) * 23170) >> 15, v3 = r - ic2, v1, v2;\
            v1 = (c.a1 * ic1 + c.a2 * v3) >> 13;                                            \
            v2 = ic2 + ((c.a2 * ic1 + c.a3 * v3) >> 13);                                    \
            ic1 = clamp(2 * v1 - ic1, -150000, 150000);                                     \
            ic2 = clamp(2 * v2 - ic2, -150000, 150000);                                     \
            y[i] += mulq15(clamp((OUT) * 2, -32767, 32767), gn >> 8);                       \
        }
        if (flt == QDXF_LP) QDX_NZ(v2)
        else if (flt == QDXF_BP) QDX_NZ(v1)
        else QDX_NZ(r - ((kd * v1) >> 12) - v2)
#undef QDX_NZ
        v->ic1 = ic1; v->ic2 = ic2; v->rng = rng;
    }
    {
        int32_t lp = v->lp;
        for (i = 0; i < n; i++) {
            lp += ((y[i] - lp) * 29400) >> 15;
            y[i] = lp;
        }
        v->lp = lp;
    }
    for (i = n; i-- > 0;) {
        int32_t a = y[i], b = i ? y[i - 1] : v->hl;
        y[2u * i + 1u] = a;
        y[2u * i] = (a + b) >> 1;
    }
    if (nf & 1u)
        y[nf - 1u] = y[nf - 2u];
    v->hl = y[nf - 1u];
    v->ea = ea1; v->en = en1; v->ep = ep1; v->inc = inc1;
    if (v->ea < (1 << 19) && v->en < (1 << 19)) {
        v->live = 0; v->hl = 0;
    }
}

#endif /* UNLEASHED_QG_DRUMX_VOICE_H */
