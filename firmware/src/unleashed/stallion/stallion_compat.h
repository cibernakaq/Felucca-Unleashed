/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Eberon Limited (John Gorman), 3dSam (Clipper), Felucca Unleashed Contributors
 *
 * Shared fixed-point DSP helpers for Stallion 1.1 synthesis engines (#44 RODEO, #45 MARE,
 * #46 FMX, #47 HYBRID). Keeps firmware/engines/src/dsp.c completely untouched. */
#ifndef UNLEASHED_STALLION_COMPAT_H
#define UNLEASHED_STALLION_COMPAT_H

/* Pitch increment at pitch16 (1/16 semitone) + off (1/4096 semitone), with voice fine factor */
static inline uint32_t st_hy_inc(int32_t pitch16, int32_t fine, int32_t off)
{
    int32_t q = (pitch16 << 8) + off, f;
    uint32_t inc;
    if (q < 0)
        q = 0;
    if (q > (2047 << 8))
        q = 2047 << 8;
    inc = pitch_inc((uint32_t)(q >> 8));
    f = fine + (((q & 255) * 3792) >> 16);
    if (f)
        inc += (uint32_t)((int32_t)(inc >> 12) * f);
    return inc;
}

/* Phase turn scaled by interval d16 (1/16 semitone) relative to note pitch16 */
static inline uint32_t st_uni_turns(uint32_t r, int32_t p16, int32_t d16)
{
    uint32_t b = pitch_inc((uint32_t)clamp(p16, 0, 2047));
    return b ? (uint32_t)(((uint64_t)r * pitch_inc((uint32_t)clamp(p16 + d16, 0, 2047))) / b) : r;
}

/* PolyBLAMP band-limited triangle (Clipper / Stallion dsp.c) */
static inline int32_t st_blamp_res(uint32_t dist, uint32_t d)
{
    int32_t c = 32768 - (int32_t)(dist / d);
    c = (((c * c) >> 15) * c) >> 15;
    return (c * 5461) >> 15;
}

static inline int32_t st_osc_tri_bl(uint32_t ph, uint32_t inc)
{
    int32_t s = osc_tri(ph), D = (int32_t)(inc >> 14);
    uint32_t d = inc >> 15, q;
    if (!d)
        return s;
    q = ph;
    if (q < inc)
        s += (D * st_blamp_res(q, d)) >> 15;
    else if (~q < inc)
        s += (D * st_blamp_res(~q, d)) >> 15;
    q = ph - 0x80000000u;
    if (q < inc)
        s -= (D * st_blamp_res(q, d)) >> 15;
    else if (~q < inc)
        s -= (D * st_blamp_res(~q, d)) >> 15;
    return s;
}

/* Zavalishin TPT 4-pole transistor ladder (Clipper / Stallion dsp.c) */
typedef struct { int32_t G, H, G4, inv, k; } st_ladder_t;

static inline int32_t st_mul_sh(int32_t a, int32_t b, int sh)
{
    return (int32_t)(((int64_t)a * b) >> sh);
}

static inline void st_ladder_coef(st_ladder_t *c, int32_t cut, int32_t res)
{
    int32_t i, g, G, G2;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    g = clamp(g, 1, 3 * 4096);
    G = (int32_t)(((uint32_t)g << 16) / (uint32_t)(4096 + g));
    G2 = st_mul_sh(G, G, 16);
    c->G = G;
    c->H = 65536 - G;
    c->G4 = st_mul_sh(G2, G2, 16);
    c->k = clamp(res, 0, 127) * 16900 / 127; /* 0 .. 4.13 */
    c->inv = (int32_t)(0xFFFFFFFFu / (uint32_t)(65536 + st_mul_sh(c->k, c->G4, 12)));
}

static inline int32_t st_ladder_tap(const st_ladder_t *c, int32_t x, int32_t *s, int tap)
{
    int64_t in = (int64_t)clamp(x, -131072, 131072) << 12, S, y, u;
    int32_t G = c->G, uq, v, j, out = 0;
    in += (in * c->k) >> 13;
    S = ((int64_t)G * s[0] >> 16) + s[1];
    S = ((G * S) >> 16) + s[2];
    S = ((G * S) >> 16) + s[3];
    S = (c->H * S) >> 16;
    y = ((((int64_t)c->G4 * in) >> 16) + S) * c->inv >> 16;
    u = in - ((c->k * y) >> 12);
    {
        int64_t h = u >> 13;
        if (h <= -65536 || h >= 65536)
            uq = softclip(h < 0 ? -65536 : 65536) << 13;
        else
            uq = (softclip((int32_t)h) << 13) + (int32_t)(u - (h << 13));
    }
    for (j = 0; j < 4; j++) {
        v = (int32_t)(((int64_t)G * (uq - s[j]) + 32768) >> 16);
        uq = v + s[j];
        s[j] = uq + v;
        if (j == 1)
            out = uq;
    }
    return ((tap ? out : uq) + 2048) >> 12;
}

static inline int32_t st_ladder_tick(const st_ladder_t *c, int32_t x, int32_t *s)
{
    return st_ladder_tap(c, x, s, 0);
}

/* Auxiliary ADSR envelope (shared by FMX operators and HYBRID ENV2/ENV3); Q15 out */
static inline int32_t st_hy_env(int32_t *e, uint8_t *st, const uint8_t *adsr, int gate)
{
    int32_t sus = (int32_t)(adsr[2] & 127u) << 17;
    if (!gate && *st && *st != 3u)
        *st = 3;
    switch (*st) {
    case 1:
        *e += (int32_t)ENV_LIN[adsr[0] & 127u];
        if (*e >= (1 << 24)) {
            *e = 1 << 24;
            *st = 2;
        }
        break;
    case 2:
        *e += mulq16(sus - *e, ENV_EXP[adsr[1] & 127u]);
        break;
    case 3:
        *e -= mulq16(*e, ENV_EXP[adsr[3] & 127u]);
        if (*e < (1 << 12)) {
            *e = 0;
            *st = 0;
        }
        break;
    default:
        *e = 0;
        break;
    }
    return *e >> 9;
}

#endif /* UNLEASHED_STALLION_COMPAT_H */
