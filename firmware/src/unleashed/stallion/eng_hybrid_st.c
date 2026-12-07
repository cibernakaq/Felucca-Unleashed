/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Clipper), Eberon Limited (John Gorman / Stallion)
 * Ported to Felucca Unleashed (#47 HYBRID, 16 voices).
 *
 * 3-oscillator + dual-filter + 16-slot modulation matrix hybrid synthesizer:
 *   - 3 oscillators, each selectable across 10 engines (SAW, PULSE, TRI, SINE w/ feedback,
 *     MORPH, SUPER 7-saw, FM, hard SYNC, sine FOLD, filtered NOISE) + Ring Mod + Drive
 *   - 2 filters (LP12, LP24, BP, HP, NOTCH, PEAK, 4-pole ZDF LADDER) in SER / PAR / SPLIT
 *   - Per-voice ENV2, ENV3, LFO2, LFO3 + 16-slot modulation matrix + 4 Macro knobs (M1..M4)
 *   - 27 factory 128-byte patches + 32 curated performance presets (INIT at index 0). */
#ifndef UNLEASHED_STALLION_HYBRID_C
#define UNLEASHED_STALLION_HYBRID_C

#include "../dsp_float.h"

#define HY_MAX_V 16u
#define HY_NOSC  3u
#define HY_NSLOT 16u
#define HY_SUPER 7u

enum { HO_OFF, HO_SAW, HO_PULSE, HO_TRI, HO_SINE, HO_MORPH, HO_SUPER, HO_FM, HO_SYNC, HO_FOLD, HO_NOISE, HO_N };
enum { HYF_OFF, HYF_LP12, HYF_LP24, HYF_BP, HYF_HP, HYF_NOTCH, HYF_PEAK, HYF_LADDER, HYF_N };
enum { HR_SER, HR_PAR, HR_SPLIT, HR_N };
enum { HYW_SINE, HYW_TRI, HYW_SAW, HYW_SQR, HYW_SH, HYW_SMOOTH, HYW_N };
enum {
    HS_NONE, HS_ENV2, HS_ENV3, HS_AENV, HS_LFO1, HS_LFO2, HS_LFO3, HS_VEL, HS_KEY, HS_MW, HS_AT, HS_BEND,
    HS_EXPR, HS_RAND, HS_M1, HS_M2, HS_M3, HS_M4, HS_ONE, HS_N
};
enum {
    HD_NONE, HD_PITCH, HD_P1, HD_P2, HD_P3, HD_SH1, HD_SH2, HD_SH3, HD_LV1, HD_LV2, HD_LV3, HD_RING,
    HD_CUT, HD_CUT1, HD_CUT2, HD_RES1, HD_RES2, HD_DRIVE, HD_AMP, HD_LR2, HD_LR3, HD_FBAL, HD_N
};
#define HL_KEY    1u
#define HL_SYNC   2u
#define HOF_RESET 1u
#define HOF_FIXED 2u

typedef struct {
    uint8_t type;
    int8_t coarse, fine;
    uint8_t level, shape, flags;
} hy_osc_t;

typedef struct {
    uint8_t type, cut, res;
    int8_t env, key;
    uint8_t vel;
} hy_flt_t;

typedef struct {
    uint8_t wave, rate, flags, fade;
} hy_lfo_t;

typedef struct {
    uint8_t src, via, dst;
    int8_t amt;
} hy_slot_t;

typedef struct {
    hy_osc_t osc[HY_NOSC];
    uint8_t ring, drift, drive, route, fbal;
    hy_flt_t flt[2];
    uint8_t env2[4], env3[4];
    hy_lfo_t lfo[2];
    hy_slot_t mod[HY_NSLOT];
    uint8_t bend, level, rsv;
    char name[10];
} hy_patch_t;

typedef struct {
    uint32_t ph[HY_NOSC];
    uint32_t sph[HY_NOSC][HY_SUPER - 1u];
    int32_t fb[HY_NOSC];
    int32_t nlp[HY_NOSC];
    int32_t f[2][4];
    int32_t e[2];
    uint8_t est[2];
    uint8_t ftype[2];
    int32_t lrm[2];
    uint32_t lph[2];
    int32_t lval[2], lprev[2], lnext[2], lfade[2];
    int32_t rnd;
    int32_t drift, dtgt;
    uint32_t rs;
    int32_t nz;
    fm_adaa2_t fold_adaa[HY_NOSC];
    fm_adaa2_t drv_adaa[2];
#if !defined(__PI32V2__)
    dsp_hiir_2x_t osc_hiir[HY_NOSC];
#endif
} hy_voice_t;

typedef struct {
    hy_voice_t v[HY_MAX_V];
} hy_part_t;

ENG_MEM_FITS("HYBRID", sizeof(hy_part_t));

static hy_patch_t hy_cur[NPART];
static int16_t hy_slot_seen[NPART];
static struct {
    uint8_t n, slot[HY_NSLOT];
    uint32_t src;
} hy_act[NPART];

#define HY_SYNC_K ((uint32_t)(((uint64_t)CTL * 96u << 32) / (60u * (uint64_t)FS)))
static const uint16_t HY_SYNC_DIV[] = {12, 16, 24, 32, 48, 64, 96, 128, 192, 288, 384, 576, 768, 1536, 3072};
#define HY_NSYNC NELEM(HY_SYNC_DIV)

#include "hybrid_patches.h"

typedef struct { int32_t a1, a2, a3, k; } hsvf_t;

static inline void hsvf_coef(hsvf_t *c, int32_t cut, int32_t k)
{
    int32_t i, g, den;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    den = 4096 + ((g * (g + k)) >> 12);
    c->a1 = (int32_t)((4096u << 13) / (uint32_t)den);
    c->a2 = (c->a1 * g) >> 12;
    c->a3 = (c->a2 * g) >> 12;
    c->k = k;
}

static inline int32_t hy_damp(int32_t res)
{
    return 8192 - clamp(res, 0, 127) * 7600 / 127;
}

static inline int32_t hsvf_sat(int32_t x)
{
    int32_t a = x < 0 ? -x : x;
    if (a <= 96000)
        return x;
    a = 96000 + ((softclip(((a - 96000) * 155) >> 8) * 54000) >> 15);
    return x < 0 ? -a : a;
}

#define HSVF_LOOP(OUT) \
    for (i = 0; i < n; i++) { \
        int32_t in = x[i], v3 = in - ic2; \
        int32_t v1 = (a1 * ic1 + a2 * v3) >> 13; \
        int32_t v2 = ic2 + ((a2 * ic1 + a3 * v3) >> 13); \
        ic1 = hsvf_sat(2 * v1 - ic1); \
        ic2 = hsvf_sat(2 * v2 - ic2); \
        x[i] = (OUT); \
    }

static void hsvf_run(const hsvf_t *c, int32_t *x, uint32_t n, int32_t *st, uint32_t mode)
{
    int32_t ic1 = st[0], ic2 = st[1], a1 = c->a1, a2 = c->a2, a3 = c->a3, k = c->k;
    uint32_t i;
    switch (mode) {
    case 0: HSVF_LOOP(v2) break;
    case 1: HSVF_LOOP(v1) break;
    case 2: HSVF_LOOP(in - ((k * v1) >> 12) - v2) break;
    case 3: HSVF_LOOP(in - ((k * v1) >> 12)) break;
    default: HSVF_LOOP(2 * v2 - in + ((k * v1) >> 12)) break;
    }
    st[0] = ic1;
    st[1] = ic2;
}
#undef HSVF_LOOP

static void hy_ladder(const st_ladder_t *c, int32_t *x, uint32_t n, int32_t *st)
{
    int32_t s[4] = {st[0], st[1], st[2], st[3]};
    uint32_t i;
    for (i = 0; i < n; i++)
        x[i] = st_ladder_tick(c, x[i], s);
    st[0] = s[0]; st[1] = s[1]; st[2] = s[2]; st[3] = s[3];
}

static void hy_filter(uint32_t type, const hsvf_t *c, const hsvf_t *c2, const st_ladder_t *lc,
                      int32_t *x, uint32_t n, int32_t *st)
{
    switch (type) {
    case HYF_LADDER: hy_ladder(lc, x, n, st); break;
    case HYF_LP12:   hsvf_run(c, x, n, st, 0); break;
    case HYF_LP24:
        hsvf_run(c2, x, n, st, 0);
        hsvf_run(c, x, n, st + 2, 0);
        break;
    case HYF_BP:     hsvf_run(c, x, n, st, 1); break;
    case HYF_HP:     hsvf_run(c, x, n, st, 2); break;
    case HYF_NOTCH:  hsvf_run(c, x, n, st, 3); break;
    case HYF_PEAK:   hsvf_run(c, x, n, st, 4); break;
    default: break;
    }
}

static inline uint32_t hy_vr(hy_voice_t *hv)
{
    hv->rs = hv->rs * 1664525u + 1013904223u;
    return hv->rs;
}

static int32_t hy_lfo(const hy_lfo_t *L, hy_voice_t *hv, uint32_t k, int32_t rate_mod)
{
    uint32_t inc, old = hv->lph[k];
    int32_t r = clamp((int32_t)L->rate + rate_mod, 0, 127), y;
    if (L->flags & HL_SYNC) {
        uint32_t d = HY_SYNC_DIV[(uint32_t)r * HY_NSYNC / 128u];
        inc = HY_SYNC_K * (uint32_t)song.g[G_BPM] / d;
    } else {
        inc = LFO_INC[r];
    }
    hv->lph[k] += inc;
    if (hv->lph[k] < old) {
        hv->lprev[k] = hv->lnext[k];
        hv->lnext[k] = (int32_t)(hy_vr(hv) >> 16) - 32768;
    }
    switch (L->wave) {
    case HYW_TRI:    y = ul_osc_tri_blamp(hv->lph[k], 0u); break;
    case HYW_SAW:    y = (int32_t)(hv->lph[k] >> 16) - 32768; break;
    case HYW_SQR:    y = hv->lph[k] < 0x80000000u ? 32767 : -32767; break;
    case HYW_SH:     y = hv->lnext[k]; break;
    case HYW_SMOOTH: y = hv->lprev[k] + mulq15(hv->lnext[k] - hv->lprev[k], (int32_t)(hv->lph[k] >> 17)); break;
    default:        y = osc_sine(hv->lph[k]); break;
    }
    if (hv->lfade[k] < 32767) {
        int32_t s = (int32_t)(ENV_LIN[L->fade & 127u] >> 9);
        hv->lfade[k] = L->fade ? clamp(hv->lfade[k] + (s ? s : 1), 0, 32767) : 32767;
    }
    return mulq15(y, hv->lfade[k]);
}

static const int32_t HY_SUPER_OFF[HY_SUPER - 1u] = {-7210, -4121, -1279, 1305, 4074, 7042};

static int32_t hy_super_detune(uint32_t shape)
{
    int32_t x = (int32_t)shape * 516;
    return (int32_t)((((int64_t)x * x >> 16) * 3 + x) >> 2);
}

static inline int32_t hy_saw(uint32_t ph, uint32_t inc)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    if (ph + inc < (inc << 1))
        s -= blep(ph, inc);
    return s;
}

#define HY_FM_K 10
#define HY_FB_K 90

static int32_t hy_index_max(uint32_t inc, int32_t k)
{
    int32_t r = (int32_t)(1948000000u / (inc >> 8));
    return r > 256 ? ((r - 256) * k) >> 8 : 0;
}

static void hy_osc_run(const hy_osc_t *o, hy_voice_t *hv, uint32_t k, uint32_t inc, int32_t shape,
                       int32_t *y, uint32_t n, const int32_t *prev, uint32_t m1ph, uint32_t m1inc)
{
    uint32_t ph = hv->ph[k], i;
    int32_t sh = clamp(shape, 0, 127 << 8);
    switch (o->type) {
    case HO_SAW:
        for (i = 0; i < n; i++, ph += inc)
            y[i] = hy_saw(ph, inc);
        break;
    case HO_PULSE: {
        uint32_t pw = 0x80000000u + (uint32_t)sh * 0x7000u;
        for (i = 0; i < n; i++, ph += inc)
            y[i] = (hy_saw(ph, inc) - hy_saw(ph + pw, inc)) >> 1;
        break;
    }
    case HO_TRI:
        for (i = 0; i < n; i++, ph += inc)
            y[i] = st_osc_tri_bl(ph, inc);
        break;
    case HO_SINE: {
        int32_t fb = hv->fb[k], last = hv->nlp[k], g = sh >> 3;
        if (inc >= 65536u)
            g = clamp(g, 0, hy_index_max(inc, HY_FB_K));
#if !defined(__PI32V2__)
        {
            uint32_t inc2 = inc >> 1;
            for (i = 0; i < n; i++) {
                int32_t s0 = osc_sine(ph + ((uint32_t)(((fb + last) >> 1) * g) << 4));
                last = fb; fb = s0; ph += inc2;
                int32_t s1 = osc_sine(ph + ((uint32_t)(((fb + last) >> 1) * g) << 4));
                last = fb; fb = s1; ph += inc2;
                y[i] = (int32_t)dsp_hiir_2x_down(&hv->osc_hiir[k], (float)s0, (float)s1);
            }
        }
#else
        for (i = 0; i < n; i++, ph += inc) {
            int32_t s = osc_sine(ph + ((uint32_t)(((fb + last) >> 1) * g) << 4));
            last = fb;
            fb = s;
            y[i] = s;
        }
#endif
        hv->fb[k] = fb;
        hv->nlp[k] = last;
        break;
    }
    case HO_MORPH: {
        int32_t seg = sh / (43 << 8), x = ((sh - seg * (43 << 8)) * 762) >> 8;
        if (seg > 2) { seg = 2; x = 32767; }
        if (seg == 0) {
            for (i = 0; i < n; i++, ph += inc) {
                int32_t a = osc_sine(ph);
                y[i] = a + mulq15(st_osc_tri_bl(ph, inc) - a, x);
            }
        } else if (seg == 1) {
            for (i = 0; i < n; i++, ph += inc) {
                int32_t a = st_osc_tri_bl(ph, inc);
                y[i] = a + mulq15(hy_saw(ph, inc) - a, x);
            }
        } else {
            for (i = 0; i < n; i++, ph += inc) {
                int32_t a = hy_saw(ph, inc);
                y[i] = a + mulq15(((a - hy_saw(ph + 0x80000000u, inc)) >> 1) - a, x);
            }
        }
        break;
    }
    case HO_SUPER: {
        int32_t d = hy_super_detune((uint32_t)sh >> 8), dq = d >> 1;
        int32_t cg = 32767 - mulq15(dq, 18000), sg = 2000 + mulq15(dq, 16000);
        uint32_t sinc[HY_SUPER - 1u], j;
        int32_t acc[CTL];
        for (j = 0; j < HY_SUPER - 1u; j++)
            sinc[j] = inc + (uint32_t)(int32_t)(((int64_t)(int32_t)(inc >> 4) * mulq16(HY_SUPER_OFF[j], (uint32_t)d)) >> 12);
        for (i = 0; i < n; i++)
            acc[i] = 0;
        for (j = 0; j < HY_SUPER - 1u; j++) {
            uint32_t q = hv->sph[k][j], qi = sinc[j];
            for (i = 0; i < n; i++, q += qi)
                acc[i] += hy_saw(q, qi);
            hv->sph[k][j] = q;
        }
        for (i = 0; i < n; i++, ph += inc)
            y[i] = mulq15(hy_saw(ph, inc), cg) + mulq15(acc[i] >> 1, sg);
        break;
    }
    case HO_FM: {
        int32_t g = sh >> 8;
        if (inc >= 65536u)
            g = clamp(g, 0, hy_index_max(inc, HY_FM_K));
#if !defined(__PI32V2__)
        {
            uint32_t inc2 = inc >> 1;
            int32_t p_last = hv->nlp[k];
            for (i = 0; i < n; i++) {
                int32_t p_cur = prev[i];
                int32_t m0 = (p_last + p_cur) >> 1;
                int32_t s0 = osc_sine(ph + ((uint32_t)(m0 * g) << 11));
                ph += inc2;
                int32_t s1 = osc_sine(ph + ((uint32_t)(p_cur * g) << 11));
                ph += inc2;
                p_last = p_cur;
                y[i] = (int32_t)dsp_hiir_2x_down(&hv->osc_hiir[k], (float)s0, (float)s1);
            }
            hv->nlp[k] = p_last;
        }
#else
        for (i = 0; i < n; i++, ph += inc)
            y[i] = osc_sine(ph + ((uint32_t)(prev[i] * g) << 11));
#endif
        break;
    }
    case HO_SYNC:
        if (k == 0) {
            for (i = 0; i < n; i++, ph += inc)
                y[i] = hy_saw(ph, inc);
            break;
        }
        for (i = 0; i < n; i++) {
            uint32_t was = m1ph;
            m1ph += m1inc;
            if (m1ph < was && m1inc >= 4096u) {
                uint32_t q12 = m1ph / (m1inc >> 12), at = ph - (inc >> 12) * q12;
                int32_t h = (int32_t)(at >> 16), tq = (int32_t)(q12 << 3), a = 32768 - tq;
                ph = (inc >> 12) * q12;
                y[i] = (int32_t)(ph >> 16) - 32768 + ((((a * a) >> 16) * h) >> 15);
                if (i)
                    y[i - 1] -= (((tq * tq) >> 16) * h) >> 15;
            } else {
                y[i] = hy_saw(ph, inc);
            }
            ph += inc;
        }
        break;
    case HO_FOLD: {
        int32_t g = 256 + ((sh * 7) >> 7);
        if (inc >= 65536u) {
            int32_t b = (int32_t)(1948000000u / (inc >> 8)) - 512;
            int32_t gl = (b * 163) >> 8;
            g = clamp(g, 256, gl > 256 ? gl : 256);
        }
        {
            float gf = (float)g * (1.0f / (256.0f * 32768.0f));
#if !defined(__PI32V2__)
            uint32_t inc2 = inc >> 1;
            for (i = 0; i < n; i++) {
                float f0 = fm_fold_adaa2((float)osc_sine(ph) * gf, &hv->fold_adaa[k]);
                ph += inc2;
                float f1 = fm_fold_adaa2((float)osc_sine(ph) * gf, &hv->fold_adaa[k]);
                ph += inc2;
                y[i] = (int32_t)(dsp_hiir_2x_down(&hv->osc_hiir[k], f0, f1) * 32767.0f);
            }
#else
            for (i = 0; i < n; i++, ph += inc) {
                float fy = fm_fold_adaa2((float)osc_sine(ph) * gf, &hv->fold_adaa[k]);
                y[i] = (int32_t)(fy * 32767.0f);
            }
#endif
        }
        break;
    }
    case HO_NOISE: {
        int32_t st = hv->nz, lp = hv->nlp[k], c = 32767 - ((sh >> 8) * 250);
        for (i = 0; i < n; i++) {
            int32_t w = (int32_t)(noise32(&st) >> 17) - 16384;
            lp += mulq15((w << 1) - lp, c);
            y[i] = lp;
        }
        hv->nz = st;
        hv->nlp[k] = lp;
        break;
    }
    default:
        for (i = 0; i < n; i++)
            y[i] = 0;
        break;
    }
    hv->ph[k] = ph;
    if (o->type != HO_SINE)
        hv->fb[k] = y[n - 1u];
}

static void hy_compile(uint32_t p)
{
    const hy_patch_t *P = &hy_cur[p];
    uint32_t k, n = 0, src = 0;
    for (k = 0; k < HY_NSLOT; k++) {
        const hy_slot_t *s = &P->mod[k];
        if (!s->src || !s->dst || !s->amt)
            continue;
        hy_act[p].slot[n++] = (uint8_t)k;
        src |= (1u << s->src) | (1u << s->via);
    }
    hy_act[p].n = (uint8_t)n;
    hy_act[p].src = src;
}

static void hy_block(track_t *t)
{
    uint32_t p = (uint32_t)(t - trk);
    int16_t slot = (int16_t)clamp(t->p[P_E3], 0, (int32_t)HY_NFACTORY - 1);
    if (p >= NPART)
        return;
    if (hy_slot_seen[p] != slot + 1) {
        hy_cur[p] = HY_FACTORY[slot];
        hy_slot_seen[p] = (int16_t)(slot + 1);
        hy_compile(p);
    }
}

static inline hy_voice_t *hy_voice(track_t *t, voice_t *v)
{
    uint32_t part = (uint32_t)(t - trk), i = (uint32_t)(v - t->v);
    hy_part_t *P = part < NPART ? (hy_part_t *)ENG_MEM(part) : 0;
    return P ? &P->v[i % HY_MAX_V] : 0;
}

static void hybrid_note_on(track_t *t, voice_t *v)
{
    uint32_t part = (uint32_t)(t - trk) % NPART, k, j;
    const hy_patch_t *P;
    hy_voice_t *hv;
    int fresh = !v->env && !v->env_out;
    uint32_t seed = 0x9E3779B9u * ((uint32_t)v->age + 1u) ^ ((uint32_t)v->note * 0x85EBCA6Bu) ^ (part * 0x27D4EB2Fu);

    hy_block(t);
    P = &hy_cur[part];
    hv = hy_voice(t, v);
    if (!hv)
        return;
    hv->rs = seed ? seed : 0x13579BDFu;
    if (fresh) {
        for (k = 0; k < 2u; k++) {
            for (j = 0; j < 4u; j++)
                hv->f[k][j] = 0;
            hv->e[k] = 0;
        }
        if (!hv->nz)
            hv->nz = 0x2468ACE + (int32_t)v->age;
        for (k = 0; k < HY_NOSC; k++) {
            hv->ph[k] = hy_vr(hv);
            for (j = 0; j < HY_SUPER - 1u; j++)
                hv->sph[k][j] = hy_vr(hv);
            hv->fb[k] = hv->nlp[k] = 0;
            fm_adaa2_init(&hv->fold_adaa[k]);
#if !defined(__PI32V2__)
            dsp_hiir_2x_init(&hv->osc_hiir[k]);
#endif
        }
        fm_adaa2_init(&hv->drv_adaa[0]);
        fm_adaa2_init(&hv->drv_adaa[1]);
        hv->drift = hv->dtgt = 0;
    }
    for (k = 0; k < HY_NOSC; k++)
        if (P->osc[k].flags & HOF_RESET)
            hv->ph[k] = 0;
    hv->est[0] = hv->est[1] = 1;
    for (k = 0; k < 2u; k++) {
        if ((P->lfo[k].flags & HL_KEY) || fresh) {
            hv->lph[k] = (P->lfo[k].flags & HL_KEY) ? 0u : hy_vr(hv);
            hv->lfade[k] = 0;
            if (fresh)
                hv->lprev[k] = hv->lnext[k] = (int32_t)(hy_vr(hv) >> 16) - 32768;
        }
    }
    hv->rnd = (int32_t)(hy_vr(hv) >> 16) - 32768;
}

static void hy_sources(const track_t *t, const voice_t *v, const hy_voice_t *hv, const vmod_t *m,
                       int32_t e2, int32_t e3, int32_t l2, int32_t l3, int32_t *s)
{
    const int16_t *ev = t->p + P_E0;
    s[HS_NONE] = 0;
    s[HS_ENV2] = e2;
    s[HS_ENV3] = e3;
    s[HS_AENV] = m->envq15;
    s[HS_LFO1] = mulq15(t->lfo_val, t->lfo_fade);
    s[HS_LFO2] = l2;
    s[HS_LFO3] = l3;
    s[HS_VEL]  = v->vel * 258;
    s[HS_KEY]  = clamp(((int32_t)v->note - 60) * 546, -32768, 32767);
    s[HS_MW]   = t->mw * 258;
    s[HS_AT]   = t->at * 258;
    s[HS_BEND] = 0;
    s[HS_EXPR] = (127 - t->ex_off) * 258;
    s[HS_RAND] = hv->rnd;
    s[HS_M1]   = ev[4] * 258;
    s[HS_M2]   = ev[5] * 258;
    s[HS_M3]   = ev[6] * 258;
    s[HS_M4]   = ev[7] * 258;
    s[HS_ONE]  = 32767;
}

static void hybrid_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *ev = t->p + P_E0;
    uint32_t part = (uint32_t)(t - trk) % NPART, k, i;
    const hy_patch_t *P = &hy_cur[part];
    hy_voice_t *hv = hy_voice(t, v);
    int32_t src[HS_N], md[HD_N], e2, e3, l2, l3;
    int32_t buf[HY_NOSC][CTL], a[CTL], b[CTL];
    uint32_t inc[HY_NOSC];
    hsvf_t fc[2], fc2[2];
    st_ladder_t lc[2];
    int32_t lv[HY_NOSC], gain, ring, drive, dw, bal;

    if (!hv || n > CTL || !n)
        return;
    for (k = 0; k < HD_N; k++)
        md[k] = 0;

    e2 = st_hy_env(&hv->e[0], &hv->est[0], P->env2, v->gate);
    e3 = st_hy_env(&hv->e[1], &hv->est[1], P->env3, v->gate);
    l2 = ((hy_act[part].src >> HS_LFO2) & 1u) ? hy_lfo(&P->lfo[0], hv, 0, hv->lrm[0]) : 0;
    l3 = ((hy_act[part].src >> HS_LFO3) & 1u) ? hy_lfo(&P->lfo[1], hv, 1, hv->lrm[1]) : 0;
    hy_sources(t, v, hv, m, e2, e3, l2, l3, src);

    for (k = 0; k < hy_act[part].n; k++) {
        const hy_slot_t *s = &P->mod[hy_act[part].slot[k]];
        int32_t x, am = s->amt * 520;
        if (s->dst <= HD_P3)
            am = (s->amt * (s->amt < 0 ? -s->amt : s->amt)) * 8;
        x = mulq15(src[s->src], clamp(am, -32768, 32767));
        if (s->via)
            x = mulq15(x, src[s->via]);
        md[s->dst] += x;
    }
    hv->lrm[0] = (md[HD_LR2] * 127) >> 15;
    hv->lrm[1] = (md[HD_LR3] * 127) >> 15;

    if (P->drift) {
        if (!(hy_vr(hv) & 63u))
            hv->dtgt = (int32_t)((hy_vr(hv) >> 16) & 0xFFFFu) - 32768;
        hv->drift += (hv->dtgt - hv->drift) >> 6;
    } else {
        hv->drift = 0;
    }

    {
        int32_t pall = md[HD_PITCH] * 3 + ((hv->drift * (int32_t)P->drift) >> 12);
        for (k = 0; k < HY_NOSC; k++) {
            const hy_osc_t *o = &P->osc[k];
            int32_t off = pall + md[HD_P1 + k] * 3 + o->coarse * 4096 + o->fine * 41;
            int32_t p16 = (o->flags & HOF_FIXED) ? 60 * 16 : m->pitch16;
            if (k && P->drift)
                off += (hv->drift * (int32_t)P->drift * (int32_t)(k == 1u ? 3 : -2)) >> 16;
            if (o->type == HO_SYNC && k)
                off += ((int32_t)o->shape * 48 * 4096) / 127 + ((md[HD_SH1 + k] * 48) >> 3);
            inc[k] = st_hy_inc(p16, m->fine, off);
            lv[k] = clamp((int32_t)o->level * 129 + md[HD_LV1 + k], 0, 16384);
        }
    }
    ring = clamp((int32_t)P->ring * 258 + md[HD_RING], 0, 32767);

    {
        uint32_t ph1 = hv->ph[0];
        int32_t f3[CTL];
        for (k = 0; k < HY_NOSC; k++) {
            const hy_osc_t *o = &P->osc[k];
            int32_t shp = ((int32_t)o->shape << 8) + ((md[HD_SH1 + k] * 127) >> 7);
            const int32_t *prev = k ? buf[k - 1u] : 0;
            if (!o->type || (!lv[k] && !(k < 2u && ring) && !(k + 1u < HY_NOSC && P->osc[k + 1u].type == HO_FM))) {
                if (o->type) {
                    hv->ph[k] += inc[k] * n;
                    lv[k] = 0;
                } else if (k + 1u < HY_NOSC && P->osc[k + 1u].type == HO_FM) {
                    for (i = 0; i < n; i++)
                        buf[k][i] = 0;
                }
                continue;
            }
            if (!k && o->type == HO_FM) {
                for (i = 0; i < n; i++)
                    f3[i] = hv->fb[2];
                prev = f3;
            }
            hy_osc_run(o, hv, k, inc[k], shp, buf[k], n, prev, ph1, inc[0]);
        }
    }

    drive = clamp((int32_t)P->drive + ((md[HD_DRIVE] * 127) >> 15), 0, 127);
    dw = drive * 258;
    {
        uint32_t na = 0, nb = 0;
        for (k = 0; k < HY_NOSC; k++) {
            int32_t g = lv[k] >> 1, *d;
            if (!P->osc[k].type || !g)
                continue;
            d = (P->route == HR_SPLIT && k) ? b : a;
            if (d == a ? !na++ : !nb++)
                for (i = 0; i < n; i++)
                    d[i] = mulq15(buf[k][i], g);
            else
                for (i = 0; i < n; i++)
                    d[i] += mulq15(buf[k][i], g);
        }
        if (ring && P->osc[0].type && P->osc[1].type) {
            int32_t g = ring >> 2;
            if (!na++)
                for (i = 0; i < n; i++)
                    a[i] = mulq15(mulq15(clamp(buf[0][i], -32767, 32767), clamp(buf[1][i], -32767, 32767)), g);
            else
                for (i = 0; i < n; i++)
                    a[i] += mulq15(mulq15(clamp(buf[0][i], -32767, 32767), clamp(buf[1][i], -32767, 32767)), g);
        }
        if (!na)
            for (i = 0; i < n; i++)
                a[i] = 0;
        if (P->route == HR_SPLIT && !nb)
            for (i = 0; i < n; i++)
                b[i] = 0;
    }

    if (drive) {
        int32_t dg = 32768 + drive * 1536;
        float dg_f = (float)dg * (1.0f / (32768.0f * 16384.0f));
        for (i = 0; i < n; i++) {
            int32_t sat = (int32_t)(fm_tanh_adaa2((float)a[i] * dg_f, &hv->drv_adaa[0]) * 16384.0f);
            a[i] += mulq15(sat - a[i], dw);
        }
        if (P->route == HR_SPLIT)
            for (i = 0; i < n; i++) {
                int32_t sat = (int32_t)(fm_tanh_adaa2((float)b[i] * dg_f, &hv->drv_adaa[1]) * 16384.0f);
                b[i] += mulq15(sat - b[i], dw);
            }
    }

    for (k = 0; k < 2u; k++) {
        const hy_flt_t *f = &P->flt[k];
        int32_t cut, res, env = f->env + ev[2];
        if (!f->type)
            continue;
        if (hv->ftype[k] != f->type) {
            hv->ftype[k] = f->type;
            hv->f[k][0] = hv->f[k][1] = hv->f[k][2] = hv->f[k][3] = 0;
        }
        cut = ((int32_t)f->cut << 8) + (ev[0] << 8) + ((e2 * env) >> 6) +
              (((m->pitch16 - 60 * 16) * f->key * 75) >> 8) + ((v->vel * (int32_t)f->vel) >> 1) + m->cutoff +
              (((md[HD_CUT] + md[k ? HD_CUT2 : HD_CUT1]) * 127) >> 7);
        res = (int32_t)f->res + ev[1] + ((md[k ? HD_RES2 : HD_RES1] * 127) >> 15);
        if (f->type == HYF_LADDER) {
            st_ladder_coef(&lc[k], cut, clamp(res, 0, 127));
            continue;
        }
        hsvf_coef(&fc[k], cut, hy_damp(res));
        if (f->type == HYF_LP24)
            hsvf_coef(&fc2[k], cut, 5793);
    }

    bal = clamp((int32_t)P->fbal * 258 + md[HD_FBAL], 0, 32767);
    if (P->route == HR_SER) {
        hy_filter(P->flt[0].type, &fc[0], &fc2[0], &lc[0], a, n, hv->f[0]);
        if (P->flt[1].type) {
            if (P->flt[0].type)
                for (i = 0; i < n; i++)
                    a[i] = clamp(a[i], -60000, 60000);
            hy_filter(P->flt[1].type, &fc[1], &fc2[1], &lc[1], a, n, hv->f[1]);
        }
    } else {
        if (P->route == HR_PAR)
            for (i = 0; i < n; i++)
                b[i] = a[i];
        hy_filter(P->flt[0].type, &fc[0], &fc2[0], &lc[0], a, n, hv->f[0]);
        hy_filter(P->flt[1].type, &fc[1], &fc2[1], &lc[1], b, n, hv->f[1]);
        if (P->route == HR_PAR) {
            for (i = 0; i < n; i++) {
                int32_t x = clamp(a[i], -65535, 65535), y = clamp(b[i], -65535, 65535);
                a[i] = x + (mulq15((y - x) >> 2, bal) << 2);
            }
        } else {
            for (i = 0; i < n; i++)
                a[i] += b[i];
        }
    }

    gain = mulq15(clamp((int32_t)P->level * 328, 0, 41600), clamp(32767 + md[HD_AMP], 0, 32767));
    {
        int32_t h0 = mulq15(mulq15(m->amp0, gain), VOICE_FS);
        int32_t h1 = mulq15(mulq15(m->amp1, gain), VOICE_FS);
        int32_t hq = h0 << CTL_LOG2, dh = h1 - h0;
        for (i = 0; i < n; i++, hq += dh) {
            int32_t y = a[i];
            if (y > 16000 || y < -16000)
                y = soft_knee(y, 16000);
            out[i] += (y * (hq >> CTL_LOG2)) >> 13;
        }
    }
}

static const engine_t ENG_HYBRID = {
    .name = "HYBRID",
    .page_title = {"FILT", "MACRO"},
    .edit = {
        {"CUT",  F_BIPCT, -64, 63, 0, 0, 0},
        {"RES",  F_BIPCT, -64, 63, 0, 0, 0},
        {"FENV", F_BIPCT, -64, 63, 0, 0, 0},
        {"PTCH", F_ENUM,    0, HY_NFACTORY - 1, 0, N_HY_PATCH, 0},
        {"M1",   F_PCT,     0, 127, 0, 0, 0},
        {"M2",   F_PCT,     0, 127, 0, 0, 0},
        {"M3",   F_PCT,     0, 127, 0, 0, 0},
        {"M4",   F_PCT,     0, 127, 0, 0, 0},
    },
    .presets = HY_PRESETS,
    .npresets = NELEM(HY_PRESETS),
    .knob = {P_E0, P_E1, P_E4, P_E5},
    .poly = HY_MAX_V,
    .note_on = hybrid_note_on,
    .render = hybrid_render,
    .block = hy_block,
    .mem = (uint16_t)sizeof(hy_part_t),
};

#endif /* UNLEASHED_STALLION_HYBRID_C */
