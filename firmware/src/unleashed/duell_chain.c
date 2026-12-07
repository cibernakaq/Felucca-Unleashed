/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hugelton Instruments
 * Copyright (C) 2026 OSCILL/R (DUELL 1.5.1)
 * Adapted for Felucca Unleashed v0.14:
 * Universal Per-Voice Synthesis Chain across all engines:
 *   1. SUB OSC (SINE / TRI / SQR / PULSE, -2/-1/0 octaves, HARM +2/+4 octaves, UNISON-centered)
 *   2. TWIN FILTER (LP / BP / HP / NOTCH Simper SVF, 4-pole LADDER w/ tanh, pitch-tracked COMB,
 *      DRIVE soft saturation, SERIES/PARALLEL, BLEND, LINK, ENV AMT, KEY TRK, Matrix CUT2/RES2)
 *   3. CYCLE Envelope (LOOP / ONCE, RISE / FALL, quadratic CURVE -64..+63, tempo SYNC -> MS_CYC)
 *   4. ANALOG DRIFT (organic per-voice pitch, cutoff, and envelope timing variation) */
#ifndef UNLEASHED_DUELL_CHAIN_C
#define UNLEASHED_DUELL_CHAIN_C

#define DUELL_COMB_LEN 1024u

enum {
    F2_OFF = 0, F2_LP = 1, F2_BP = 2, F2_HP = 3, F2_NOTCH = 4, F2_LADDER = 5, F2_COMB = 6,
    F2_OBXD12 = 7, F2_OBXD24 = 8, F2_K35 = 9, F2_DIODE = 10, F2_ZPLANE = 11, F2_COMB_BIP = 12,
    F2_CWARP = 13, F2_RWARP = 14, F2_TRIPL = 15, F2_VOWEL = 16, F2_LPG = 17, F2_8POLE = 18,
    F2_N = 19
};

static const char *const N_F2_TYPE[] = {
    "OFF", "LP", "BP", "HP", "NOTCH", "LADDR", "COMB",
    "OBX12", "OBX24", "K35", "DIODE", "ZPLAN", "COMBB",
    "CWARP", "RWARP", "TRIPL", "VOWEL", "V.LPG", "8P-48"
};
static const char *const N_F2_ROUTE[] = {"SERI", "PARA"};
enum { F2L_OFF = 0, F2L_TWIN, F2L_ESC, F2L_OPP, F2L_BST, F2L_N };
static const char *const N_F2_LINK[F2L_N] = {"OFF", "TWIN", "ESC", "OPPOS", "BOOST"};
static const char *const N_F2_LINK_LONG[F2L_N] = {"OFF", "TWIN PK", "ESCAPING", "OPPOSITN", "BOOST"};
static const char *const N_SUB_WAVE[] = {"SINE", "TRI", "SQR", "PLS"};
static const char *const N_SUB_OCT[] = {"-2 OCT", "-1 OCT", "0 OCT"};
static const char *const N_CYC_MODE[] = {"LOOP", "ONCE"};

static inline int32_t duell_f2_cut_get(const ul_duell_trk_t *d) { return clamp(90 + (int32_t)d->f2_cut_off, 0, 127); }
static inline void duell_f2_cut_set(ul_duell_trk_t *d, int32_t v) { d->f2_cut_off = (int8_t)(clamp(v, 0, 127) - 90); }
static inline int32_t duell_cyc_rise_get(const ul_duell_trk_t *d) { return clamp(32 + (int32_t)d->cyc_rise_off, 0, 127); }
static inline void duell_cyc_rise_set(ul_duell_trk_t *d, int32_t v) { d->cyc_rise_off = (int8_t)(clamp(v, 0, 127) - 32); }
static inline int32_t duell_cyc_fall_get(const ul_duell_trk_t *d) { return clamp(48 + (int32_t)d->cyc_fall_off, 0, 127); }
static inline void duell_cyc_fall_set(ul_duell_trk_t *d, int32_t v) { d->cyc_fall_off = (int8_t)(clamp(v, 0, 127) - 48); }
static inline int32_t duell_trim_get(const ul_duell_trk_t *d) { return clamp(64 + (int32_t)d->trim_off, 0, 127); }
static inline void duell_trim_set(ul_duell_trk_t *d, int32_t v) { d->trim_off = (int8_t)(clamp(v, 0, 127) - 64); }

/* --------------------------------------------------------- integer utils --- */
static uint32_t duell_isqrt(uint64_t v)
{
    uint64_t r = 0, bit = 1ull << 62;
    while (bit > v)
        bit >>= 2;
    while (bit) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (uint32_t)r;
}

static inline int32_t duell_comb_tanh(int32_t x)
{
    return clamp(softclip(clamp(x, -65535, 65535)), -32767, 32767);
}

/* ---------------------------------------------------------- CYCLE env --- */
static int32_t cy_lin[NTRK][NVOICE];
static uint16_t cy_y[NTRK][NVOICE];
static uint8_t cy_st[NTRK][NVOICE];

static int32_t cy_curve(int32_t x, int32_t c)
{
    return x + ((c * (((x * x) >> 15) - x)) >> 15);
}

static int32_t cy_inv(int32_t y, int32_t c)
{
    int64_t a = 32768 - c;
    uint32_t s, num, den;
    if (!c)
        return y;
    s = duell_isqrt((uint64_t)(a * a + 4 * (int64_t)c * y));
    num = s > (uint32_t)a ? s - (uint32_t)a : (uint32_t)a - s;
    den = (uint32_t)(c < 0 ? -2 * c : 2 * c);
    return den ? clamp((int32_t)(((uint64_t)num << 15) / den), 0, 32768) : y;
}

static uint32_t duell_beat_samples(void)
{
    int32_t bpm = clamp(song.g[G_BPM], 40, 300);
    return (uint32_t)(FS * 60u / (uint32_t)bpm);
}

static void cy_steps(const ul_duell_trk_t *d, uint32_t *kr, uint32_t *kf)
{
    uint32_t r = (uint32_t)duell_cyc_rise_get(d);
    uint32_t f = (uint32_t)duell_cyc_fall_get(d);
    if (d->cyc_sync) {
        uint32_t q = duell_beat_samples();
        *kr = esync_one(q, (int32_t)r, 0);
        *kf = esync_one(q, (int32_t)f, 0);
        return;
    }
    *kr = ENV_LIN[r];
    *kf = ENV_LIN[f];
}

static void duell_cycle_start(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    const ul_duell_trk_t *d = &ul_ext.duell[ti];
    int32_t c = (int32_t)d->cyc_curve * 512;
    int32_t y0 = cy_st[ti][vi] ? (int32_t)cy_y[ti][vi] : 0;
    cy_st[ti][vi] = 1u;
    cy_lin[ti][vi] = y0 ? (cy_inv(y0, c) << 9) : 0;
    cy_y[ti][vi] = (uint16_t)clamp(y0, 0, 32767);
}

static void duell_cycle_tick(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    const ul_duell_trk_t *d = &ul_ext.duell[ti];
    uint32_t st = cy_st[ti][vi], kr, kf;
    int32_t lin = cy_lin[ti][vi], x, y, c = (int32_t)d->cyc_curve * 512;
    if (!st) {
        cy_y[ti][vi] = 0;
        return;
    }
    cy_steps(d, &kr, &kf);
    if (st == 1u) {
        lin += (int32_t)kr;
        if (lin >= (1 << 24)) {
            lin = 1 << 24;
            st = 2u;
        }
    } else {
        lin -= (int32_t)kf;
        if (lin <= 0) {
            lin = 0;
            st = d->cyc_mode ? 0u : 1u;   /* 0 = LOOP, 1 = ONCE */
        }
    }
    x = lin >> 9;
    y = st == 2u ? 32768 - cy_curve(32768 - x, c) : cy_curve(x, c);
    if (!st)
        y = 0;
    cy_lin[ti][vi] = lin;
    cy_st[ti][vi] = (uint8_t)st;
    cy_y[ti][vi] = (uint16_t)clamp(y, 0, 32767);
}

static int32_t duell_cycle_value(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    return cy_y[ti][vi];
}

/* --------------------------------------------------------- ANALOG DRIFT --- */
static uint32_t drift_clk[NTRK];

static inline int32_t drift_hash_s16(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    return (int32_t)(int16_t)(x >> 16);
}

static inline uint32_t drift_hash_u32(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x9E3779B9u;
    x ^= x >> 15;
    return x;
}

static void duell_drift_voice(uint32_t ti, const voice_t *v, uint32_t slot, int32_t amt,
                              int32_t *fine, int32_t *cut, int32_t *ef)
{
    uint32_t s = ((uint32_t)(uint16_t)v->mrnd << 8 | slot << 1 | ti) * 0x9E3779B9u;
    uint32_t vs = slot * 2u + ti;
    uint32_t len = 1024u + (drift_hash_u32(vs + 7u) & 511u);
    uint32_t tt = drift_clk[ti] + (drift_hash_u32(vs + 101u) & 1023u);
    uint32_t k = tt / len;
    uint32_t x = ((tt - k * len) << 12) / len;
    uint32_t sm = (((x * x) >> 12) * (3u * 4096u - 2u * x)) >> 12;
    int32_t a = drift_hash_s16(vs * 0x85EBCA6Bu + k * 0xC2B2AE35u);
    int32_t b = drift_hash_s16(vs * 0x85EBCA6Bu + (k + 1u) * 0xC2B2AE35u);
    int32_t w = a + (((b - a) * (int32_t)sm) >> 12);
    *fine = (drift_hash_s16(s + 1u) + w) * amt * 14 / 4161536;
    *cut = drift_hash_s16(s + 2u) * amt * 320 / 4161536;
    *ef = 4096 + (drift_hash_s16(s + 3u) >> 2) * amt * 655 / 1040384;
}

static uint32_t drift_scale_step(uint32_t step, uint32_t inv_ef)
{
    return (uint32_t)(((uint64_t)step * inv_ef) >> 12);
}

/* ----------------------------------------------------------- SUB OSC --- */
static uint32_t duell_sub_ph[NTRK][NVOICE];
static uint16_t duell_sub_g[NTRK][NVOICE];

static const uint16_t DUELL_SUB_CURVE[18] = {
    0, 388, 1176, 2250, 3566, 5096, 6822, 8730, 10809, 13051, 15447, 17992, 20680, 23505, 26464, 29553, 32768, 32768
};

static int32_t duell_sub_gain(const ul_duell_trk_t *d, const track_t *t, const voice_t *v)
{
    int32_t lvl = clamp(d->sub_lvl, 0, 127);
    int32_t x, i, y, g;
    if (!lvl || (t->p[P_VOICE] == V_UNISON && v != t->v))
        return 0;
    x = lvl + (lvl >> 6);
    i = x >> 3;
    y = DUELL_SUB_CURVE[i] + (((DUELL_SUB_CURVE[i + 1] - DUELL_SUB_CURVE[i]) * (x & 7)) >> 3);
    g = (y * VOICE_FS) >> 15;
    if (t->p[P_VOICE] == V_UNISON && v->vel)
        g = g * v->mvel / v->vel;
    return clamp(g, 1, 65535);
}

static uint32_t duell_sub_step(const track_t *t, const voice_t *v, const vmod_t *m)
{
    uint32_t inc = m->inc;
    if (t->p[P_VOICE] == V_UNISON) {
        int32_t f = m->fine - v->fine;
        inc = pitch_inc((uint32_t)clamp(m->pitch16, 0, 2047));
        if (f)
            inc += (uint32_t)((int32_t)(inc >> 12) * f);
    }
    return inc >> 2;
}

static inline int32_t duell_sub_osc(uint32_t w, uint32_t p, uint32_t inc)
{
    switch (w & 3u) {
    case 0:  return sine_i(p);
    case 1:  return ul_osc_tri_blamp(p + 0x40000000u, inc);
    case 2:  return osc_pulse(p, inc, 0x80000000u);
    default: return (osc_pulse(p, inc, 0x40000000u) * 21845) >> 14;
    }
}

static void duell_sub_mix(track_t *t, voice_t *v, int32_t *tmp, uint32_t n, const vmod_t *m, int ownenv)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    const ul_duell_trk_t *d = &ul_ext.duell[ti];
    int32_t g1 = duell_sub_gain(d, t, v);
    int32_t g0 = duell_sub_g[ti][vi];
    uint32_t o = clamp(d->sub_oct, 0, 2);
    uint32_t w = d->sub_wave & 3u;
    int32_t hm = clamp(d->sub_harm, 0, 127);
    int32_t h1 = hm ? clamp(hm * 256, 0, 16384) : 0;
    int32_t h2 = hm > 64 ? clamp((hm - 64) * 260, 0, 16384) : 0;
    uint32_t st = duell_sub_step(t, v, m);
    uint32_t inc = st << o, ph = duell_sub_ph[ti][vi] << o, i;
    int32_t gq = g0 << 8, dg = n ? ((g1 - g0) << 8) / (int32_t)n : 0;
    if (!g0 && !g1)
        return;
    if (inc >= 0x40000000u)
        h1 = 0;
    if (inc >= 0x20000000u)
        h2 = 0;
    for (i = 0; i < n; i++) {
        int32_t s = duell_sub_osc(w, ph, inc);
        int32_t env_a = ownenv ? (v->gate ? (int32_t)v->vel * 258 : mulq15((int32_t)v->vel * 258, m->amp0)) : amp_at(m, i);
        int32_t sub_s;
        if (h1)
            s += mulq15(duell_sub_osc(w, ph << 1, inc << 1), h1);
        if (h2)
            s += mulq15(duell_sub_osc(w, ph << 2, inc << 2), h2);
        gq += dg;
        sub_s = (s * (gq >> 9)) >> 14;
        tmp[i] += mulq15(sub_s, env_a);
        ph += inc;
    }
    duell_sub_ph[ti][vi] += st * n;
    duell_sub_g[ti][vi] = (uint16_t)clamp(g1, 0, 65535);
}

/* --------------------------------------------------------- TWIN FILTER --- */
typedef struct {
    int32_t ic1, ic2;     /* SVF state */
    int32_t lp[5];        /* 4-pole ladder Q6 TPT state s1..s4 + y4 */
    int32_t c_lp;         /* comb damping state */
    int32_t drv_c0;       /* cached DRIVE makeup gain */
    adaa1_q15_t drv_adaa; /* DRIVE ADAA1 anti-aliased saturator state */
    adaa1_q15_t lad_adaa; /* LADDER feedback ADAA1 saturator state */
    uint16_t c_w;         /* comb buffer write index */
    uint8_t active_ty;    /* last running filter type + 1 */
    uint8_t drv_d0;       /* last drive value */
} duell_f2_state_t;

static duell_f2_state_t duell_f2s[NTRK][NVOICE];
static int16_t duell_comb_buf[NTRK][NVOICE][DUELL_COMB_LEN];

static int32_t duell_drv_comp(uint32_t d)
{
    uint32_t g = 4096u + 2u * d * d;
    uint32_t q = duell_isqrt((uint64_t)g << 16);
    uint32_t q4 = duell_isqrt((uint64_t)q << 8);
    uint32_t den = (q * q4) >> 6;
    return den ? (int32_t)(0x80000000u / den) : 4096;
}

static void duell_apply_drive(duell_f2_state_t *st, int32_t *b, uint32_t n, uint32_t drv)
{
    uint32_t i;
    int32_t g = 4096 + (int32_t)(2u * drv * drv);
    int32_t c;
    if (!drv) {
        st->drv_d0 = 0;
        st->drv_c0 = 4096;
        st->drv_adaa.x1 = 0;
        st->drv_adaa.F1 = 0;
        return;
    }
    if (st->drv_d0 != drv || !st->drv_c0) {
        st->drv_d0 = (uint8_t)drv;
        st->drv_c0 = duell_drv_comp(drv);
    }
    c = st->drv_c0;
    for (i = 0; i < n; i++) {
        int32_t x = clamp(b[i], -65535, 65535);
        int32_t y = (softclip_adaa1((x * g) >> 12, &st->drv_adaa) * c) >> 12;
        b[i] = y;
    }
}

static void duell_f2_svf(duell_f2_state_t *s, const int32_t *in, int32_t *out, uint32_t n,
                         int32_t cut_q8, int32_t res, uint32_t mode)
{
    tsvf_t coef;
    int32_t k = 8192 - clamp(res, 0, 127) * 7400 / 127;
    int32_t ic1 = s->ic1, ic2 = s->ic2;
    uint32_t i;
    tsvf_coef_k(&coef, clamp(cut_q8, 0, 127 << 8), k);
    for (i = 0; i < n; i++) {
        int32_t v0 = clamp(in[i], -131072, 131072);
        int32_t v3 = v0 - ic2;
        int32_t v1 = (int32_t)(((int64_t)coef.a1 * ic1 + (int64_t)coef.a2 * v3) >> 14);
        int32_t v2 = ic2 + (int32_t)(((int64_t)coef.a2 * ic1 + (int64_t)coef.a3 * v3) >> 14);
        ic1 = clamp(v1 + v1 - ic1, -131072, 131072);
        ic2 = clamp(v2 + v2 - ic2, -131072, 131072);
        switch (mode) {
        case 0:  out[i] = v2; break;                      /* LP */
        case 1:  out[i] = clamp(v1, -65535, 65535); break;/* BP */
        case 2:  out[i] = v0 - ((k * v1) >> 12) - v2; break; /* HP */
        default: out[i] = v0 - ((k * v1) >> 12); break;   /* NOTCH */
        }
    }
    s->ic1 = ic1;
    s->ic2 = ic2;
}

static void duell_f2_ladder(duell_f2_state_t *s, const int32_t *in, int32_t *out, uint32_t n,
                            int32_t cut_q8, int32_t res)
{
    int32_t ci = clamp(cut_q8, 0, 127 << 8), idx = ci >> 8, fr = ci & 255;
    int32_t gv = SVF_G[idx] + (idx < 127 ? (((SVF_G[idx + 1] - SVF_G[idx]) * fr) >> 8) : 0);
    int32_t G = clamp(gv * 65536 / (4096 + gv), 64, 60000);
    int32_t kf = clamp(res, 0, 127) * 17600 / 127; /* Q12: 0..4.3 */
    int32_t fb_comp = 4096 + (kf >> 2);
    int32_t s1 = s->lp[0], s2 = s->lp[1], s3 = s->lp[2], s4 = s->lp[3], y4 = s->lp[4];
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t x = clamp(in[i], -65535, 65535);
        int32_t fb = (int32_t)(((int64_t)kf * (y4 >> 6)) >> 12);
        int32_t u = softclip_adaa1(clamp((((x * fb_comp) >> 12) - fb) >> 1, -65535, 65535), &s->lad_adaa) << 6;
        int32_t v, y1, y2, y3;
        v = (int32_t)(((int64_t)(u - s1) * G + 32768) >> 16);
        y1 = v + s1; s1 = y1 + v;
        v = (int32_t)(((int64_t)(y1 - s2) * G + 32768) >> 16);
        y2 = v + s2; s2 = y2 + v;
        v = (int32_t)(((int64_t)(y2 - s3) * G + 32768) >> 16);
        y3 = v + s3; s3 = y3 + v;
        v = (int32_t)(((int64_t)(y3 - s4) * G + 32768) >> 16);
        y4 = clamp(v + s4, -65536 * 64, 65536 * 64);
        s4 = y4 + v;
        out[i] = clamp(((y4 + 32) >> 6) << 1, -65535, 65535);
    }
    s->lp[0] = s1; s->lp[1] = s2; s->lp[2] = s3; s->lp[3] = s4; s->lp[4] = y4;
}

static void duell_f2_comb(duell_f2_state_t *s, int16_t *line, const int32_t *in, int32_t *out, uint32_t n,
                          int32_t pitch16, int32_t cut_q8, int32_t res, int bip)
{
    int32_t tuned_q8 = pitch16 * 16 + (((cut_q8 >> 8) - 64) * 3) * 128;
    uint32_t inc = pitch_inc((uint32_t)clamp(tuned_q8 >> 4, 0, 2047));
    uint32_t d_q8 = inc > 4096u ? (uint32_t)((0x100000000ull << 8) / inc) : ((DUELL_COMB_LEN - 4u) << 8);
    int32_t fb = clamp(res * 3800 / 127, 0, 3850);
    int32_t c_lp = s->c_lp;
    uint32_t w = s->c_w, i;
    d_q8 = (uint32_t)clamp((int32_t)d_q8, 4 << 8, (int32_t)((DUELL_COMB_LEN - 4u) << 8));
    for (i = 0; i < n; i++) {
        uint32_t ds = d_q8 >> 8;
        int32_t fr = (int32_t)(d_q8 & 255u);
        int32_t y0 = line[(w - ds + 1u) & (DUELL_COMB_LEN - 1u)];
        int32_t c0 = line[(w - ds) & (DUELL_COMB_LEN - 1u)];
        int32_t c1 = line[(w - ds - 1u) & (DUELL_COMB_LEN - 1u)];
        int32_t y3 = line[(w - ds - 2u) & (DUELL_COMB_LEN - 1u)];
        int32_t dly = hermite4_q15(fr << 7, y0, c0, c1, y3);
        int32_t x = clamp(in[i], -65535, 65535);
        int32_t y;
        c_lp += ((dly - c_lp) * 3) >> 2;
        y = clamp(x + ((((bip ? -c_lp : c_lp) * fb) >> 12)), -65535, 65535);
        line[w & (DUELL_COMB_LEN - 1u)] = (int16_t)clamp(duell_comb_tanh(y), -32767, 32767);
        out[i] = y;
        w++;
    }
    s->c_lp = c_lp;
    s->c_w = (uint16_t)(w & (DUELL_COMB_LEN - 1u));
}

#include "lote02/ul_zdf_dsp.c"

static uint8_t duell_f1_cut_cache[NENGINES];

static int duell_lbl_has(const char *s, const char *sub)
{
    uint32_t i, j;
    if (!s || !sub) return 0;
    for (i = 0; s[i]; i++) {
        for (j = 0; sub[j] && s[i + j]; j++) {
            char a = s[i + j], b = sub[j];
            if (a >= 'a' && a <= 'z') a = (char)(a - 32);
            if (b >= 'a' && b <= 'z') b = (char)(b - 32);
            if (a != b) break;
        }
        if (!sub[j]) return 1;
    }
    return 0;
}

static int32_t duell_f1_cut_get(const track_t *t)
{
    uint32_t e = t->engine % NENGINES, k;
    uint8_t c;
    if (!duell_f1_cut_cache[e]) {
        const engine_t *g = ENGINES[e];
        uint8_t found = 0xFEu;
        for (k = 0u; k < 8u && g && g->edit[k].label; k++) {
            const param_desc_t *pd = &g->edit[k];
            if (pd->max - pd->min <= 8) continue;
            if (duell_lbl_has(pd->label, "CUT") || duell_lbl_has(pd->label, "LPF") ||
                duell_lbl_has(pd->label, "FILT") || duell_lbl_has(pd->label, "BRIG")) {
                found = (uint8_t)(k + 1u);
                break;
            }
        }
        duell_f1_cut_cache[e] = found;
    }
    c = duell_f1_cut_cache[e];
    if (c == 0xFEu || c == 0u || c > 8u) return 64;
    const param_desc_t *pd = &ENGINES[e]->edit[c - 1u];
    int32_t span = pd->max - pd->min;
    if (span <= 0) return 64;
    return clamp(((int32_t)t->p[P_E0 + (c - 1u)] - pd->min) * 127 / span, 0, 127);
}

static void duell_f2_block_ar(track_t *t, voice_t *v, int32_t *buf, const int32_t *fm_sig, int has_fm,
                              uint32_t n, const vmod_t *m, int32_t dcut)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    const ul_duell_trk_t *d = &ul_ext.duell[ti];
    const ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    duell_f2_state_t *st = &duell_f2s[ti][vi];
    uint32_t ty = clamp(d->f2_type, 0, F2_N - 1);
    uint32_t lmode = d->f2_link < F2L_N ? d->f2_link : (uint32_t)F2L_TWIN;
    int32_t wet_b[CTL], dry_b[CTL];
    uint32_t i;
    int32_t cut_q8, res, blend, wt;
    int32_t link_cut = 0, link_res = 0, link_drv = 0;

    if (!ty) {
        st->active_ty = 0;
        return;
    }
    if (st->active_ty != (uint8_t)ty) {
        memset(st, 0, sizeof *st);
        memset(ul_zdf_v[ti][vi].z_s1, 0, sizeof ul_zdf_v[ti][vi].z_s1);
        memset(ul_zdf_v[ti][vi].z_s2, 0, sizeof ul_zdf_v[ti][vi].z_s2);
        ul_zdf_v[ti][vi].s1 = ul_zdf_v[ti][vi].s2 = ul_zdf_v[ti][vi].s3 = ul_zdf_v[ti][vi].s4 = 0.0f;
        ul_zdf_v[ti][vi].fb1 = ul_zdf_v[ti][vi].fb2 = ul_zdf_v[ti][vi].fb3 = 0.0f;
        if (ty == F2_COMB || ty == F2_COMB_BIP)
            memset(duell_comb_buf[ti][vi], 0, sizeof duell_comb_buf[ti][vi]);
        st->active_ty = (uint8_t)ty;
    }
    for (i = 0; i < n; i++)
        dry_b[i] = buf[i];

    if (lmode) {
        int32_t f1_dev_q8 = (duell_f1_cut_get(t) - 64) << 8;
        switch (lmode) {
        case F2L_TWIN:
            link_cut = m->cutoff + (f1_dev_q8 >> 1);
            break;
        case F2L_ESC:
            link_cut = -(f1_dev_q8 >> 1) - (m->cutoff >> 1);
            break;
        case F2L_OPP:
            link_cut = -f1_dev_q8 - m->cutoff - ((m->envq15 * 40) >> 7);
            break;
        case F2L_BST:
            link_cut = m->cutoff + (f1_dev_q8 >> 1) + (7 << 8);
            link_res = 18;
            link_drv = 18;
            break;
        default:
            break;
        }
    }

    {
        uint32_t eff_drv = (uint32_t)clamp((int32_t)d->f2_drv + link_drv, 0, 127);
        if (d->f2_route && eff_drv) {   /* PARALLEL: DRIVE before split */
            duell_apply_drive(st, dry_b, n, eff_drv);
        }

        cut_q8 = (duell_f2_cut_get(d) << 8)
               + link_cut
               + ((int32_t)d->f2_env * (m->envq15 >> 7))
               + (((int32_t)d->f2_ktrk * ((int32_t)v->note - 60)) << 2)
               + ul_f2_mod_cut[ti] + dcut;
        res = clamp((int32_t)d->f2_res + (int32_t)ul_f2_mod_res[ti] + link_res, 0, 127);

        if (!d->f2_route && eff_drv) {  /* SERIES: DRIVE feeds Twin Filter */
            duell_apply_drive(st, dry_b, n, eff_drv);
        }
    }

    int32_t eff_fm = (int32_t)ar->fm_amt;
    if (ul_dual_cfg[ti].eng != DU_OFF && ul_dual_cfg[ti].topo == DTOPO_FLTFM)
        eff_fm = clamp(eff_fm + (int32_t)ul_dual_cfg[ti].xmod, -100, 100);

    switch (ty) {
    case F2_LP:
    case F2_BP:
    case F2_HP:
    case F2_NOTCH:
        if (has_fm && fm_sig)
            ul_svf_fm_block(st, dry_b, wet_b, n, cut_q8, res, ty - 1u, fm_sig, (int8_t)eff_fm);
        else
            duell_f2_svf(st, dry_b, wet_b, n, cut_q8, res, ty - 1u);
        break;
    case F2_LADDER:
        if (has_fm && fm_sig)
            ul_ladder_fm_block(st, dry_b, wet_b, n, cut_q8, res, fm_sig, (int8_t)eff_fm);
        else
            duell_f2_ladder(st, dry_b, wet_b, n, cut_q8, res);
        break;
    case F2_COMB:
    case F2_COMB_BIP:
        duell_f2_comb(st, duell_comb_buf[ti][vi], dry_b, wet_b, n, m->pitch16, cut_q8, res, ty == F2_COMB_BIP);
        break;
    case F2_OBXD12:
    case F2_OBXD24:
    case F2_K35:
    case F2_DIODE:
    case F2_ZPLANE:
    case F2_CWARP:
    case F2_RWARP:
    case F2_TRIPL:
    case F2_VOWEL:
    case F2_LPG:
    case F2_8POLE:
        ul_zdf_filter_block(&ul_zdf_v[ti][vi], ty, dry_b, wet_b, n, cut_q8, res, has_fm ? fm_sig : 0, has_fm ? (int8_t)eff_fm : 0);
        break;
    default:
        for (i = 0; i < n; i++)
            wet_b[i] = dry_b[i];
        break;
    }

    /* BLEND: 0 stored = +63 (100% Twin), stored -127..-1 maps -64..+62 -> 0..100% wet */
    blend = clamp(63 + (int32_t)d->f2_blend, -64, 63);
    wt = clamp((blend + 64) * 32768 / 127, 0, 32768);
    for (i = 0; i < n; i++) {
        if (d->f2_route) { /* PARALLEL sum */
            int32_t sum = ((dry_b[i] * (32768 - wt)) >> 15) + ((wet_b[i] * wt) >> 15);
            buf[i] = sum;
        } else {
            buf[i] = dry_b[i] + (((wet_b[i] - dry_b[i]) * wt) >> 15);
        }
    }
}

static void duell_f2_block(track_t *t, voice_t *v, int32_t *buf, uint32_t n, const vmod_t *m, int32_t dcut)
{
    duell_f2_block_ar(t, v, buf, 0, 0, n, m, dcut);
}

static void duell_chain_voice_start(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    duell_sub_ph[ti][vi] = 0;
    duell_sub_g[ti][vi] = 0;
    memset(&duell_f2s[ti][vi], 0, sizeof duell_f2s[ti][vi]);
    memset(&ul_zdf_v[ti][vi], 0, sizeof ul_zdf_v[ti][vi]);
    ul_zdf_v[ti][vi].last_gate = (uint8_t)(v->gate != 0);
    if (ul_ext.duell[ti].f2_type == F2_COMB || ul_ext.duell[ti].f2_type == F2_COMB_BIP)
        memset(duell_comb_buf[ti][vi], 0, sizeof duell_comb_buf[ti][vi]);
    duell_cycle_start(t, v);
}

#endif /* UNLEASHED_DUELL_CHAIN_C */
