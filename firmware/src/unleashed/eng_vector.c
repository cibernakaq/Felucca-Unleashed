/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Clipper), Optimist contributors */
/* VECTOR: 4-corner vector synthesis (Clipper 1.1 via Optimist, ported to Felucca Unleashed).
 * EDIT 1 (WAVES): A, B, C, D   EDIT 2 (JOYSTICK): X, Y, MOVE, CUT */
AINL int32_t vec_lo(int32_t w) { return (int32_t)(int16_t)(w & 0xFFFF); }
AINL int32_t vec_hi(int32_t w) { return w >> 16; }
AINL int32_t vec_pk(int32_t x, int32_t y) { return (int32_t)((uint32_t)(uint16_t)x | (uint32_t)y << 16); }
#include "vector_tables.h"

enum { VM_OFF, VM_CIRC, VM_CIRCF, VM_EIGHT, VM_EIGHTF, VM_SWEEP, VM_SWEEPF, VM_LOOP, VM_LOOPF, VM_RND, VM_RNDF, VM_N };
static const char *const N_VMOVE[VM_N] = {"OFF", "CIRC", "CIRC+", "8", "8+", "SWEEP", "SWP+", "LOOP", "LOOP+", "RND",
                                          "RND+"};
static const uint16_t VEC_OFF[3] = {0, 512, 640};
#define VEC_RADIUS 13107

static void vector_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->ph[1] = 0;
    v->s[4] = v->s[5] = 0;
    v->s[6] = -1;
    if (!v->ph[2])
        v->ph[2] = 0x2545F491u ^ ((uint32_t)v->note * 2654435761u);
    if (!v->env && !v->env_out)
        v->s[0] = v->s[1] = v->s[2] = v->s[3] = 0;
}

static void vector_point(const track_t *t, voice_t *v, const vmod_t *m, uint32_t n, int32_t *px, int32_t *py)
{
    const int16_t *p = t->p;
    uint32_t mv = (uint32_t)clamp(p[P_E6], 0, VM_N - 1), fast = mv && !(mv & 1u);
    uint32_t inc = ((fast ? 6233054u : 779132u) >> CTL_LOG2) * n, ph = v->ph[1];
    int32_t x = (clamp(p[P_E4], -64, 63) + 64) * 258 + (m->shape - (64 << 8)), y = (clamp(p[P_E5], -64, 63) + 64) * 258;
    int32_t dx = 0, dy = 0;
    switch (mv) {
    case VM_CIRC: case VM_CIRCF:
        dx = mulq15(osc_sine(ph + 0x40000000u), VEC_RADIUS), dy = mulq15(osc_sine(ph), VEC_RADIUS);
        break;
    case VM_EIGHT: case VM_EIGHTF:
        dx = mulq15(osc_sine(ph), VEC_RADIUS), dy = mulq15(osc_sine(ph << 1), VEC_RADIUS * 3 / 4);
        break;
    case VM_SWEEP: case VM_SWEEPF: {
        int32_t q = (int32_t)(ph >> 17), e = 32767 - ((int32_t)(32767 - q) * (32767 - q) >> 15);
        x = mulq15(clamp(x, 0, 32767), e), y = mulq15(clamp(y, 0, 32767), e);
        if (ph + inc < ph)
            inc = 0xFFFFFFFFu - ph;
        break;
    }
    case VM_LOOP: case VM_LOOPF: {
        uint32_t side = ph >> 30;
        int32_t f = (int32_t)((ph >> 15) & 0x7FFFu) - 16384;
        dx = side == 0 ? f : side == 1 ? 16384 : side == 2 ? -f : -16384;
        dy = side == 0 ? -16384 : side == 1 ? f : side == 2 ? 16384 : -f;
        break;
    }
    case VM_RND: case VM_RNDF:
        if (ph + inc < ph || v->s[6] < 0) {
            uint32_t r = v->ph[2] = v->ph[2] * 1664525u + 1013904223u;
            v->s[5] = vec_pk(mulq15((int32_t)(r >> 16) - 32768, VEC_RADIUS), mulq15((int32_t)(r & 0xFFFFu) - 32768, VEC_RADIUS));
        }
        dx = vec_lo(v->s[4]), dy = vec_hi(v->s[4]);
        dx += (vec_lo(v->s[5]) - dx) >> (fast ? 2 : 5);
        dy += (vec_hi(v->s[5]) - dy) >> (fast ? 2 : 5);
        v->s[4] = vec_pk(dx, dy);
        break;
    default:
        break;
    }
    v->ph[1] = ph + inc;
    *px = clamp(x + dx, 0, 32767);
    *py = clamp(y + dy, 0, 32767);
}

static void vector_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t i, ph = v->ph[0], inc = m->inc, lv = inc < 20270000u ? 0u : inc < 81100000u ? 1u : 2u;
    uint32_t sh = 23u + 2u * lv, mask = (512u >> (2u * lv)) - 1u, fsh = sh - 15u;
    const int16_t *wa = VEC_WAVE[(uint32_t)clamp(p[P_E0], 0, VEC_NW - 1)] + VEC_OFF[lv];
    const int16_t *wb = VEC_WAVE[(uint32_t)clamp(p[P_E1], 0, VEC_NW - 1)] + VEC_OFF[lv];
    const int16_t *wc = VEC_WAVE[(uint32_t)clamp(p[P_E2], 0, VEC_NW - 1)] + VEC_OFF[lv];
    const int16_t *wd = VEC_WAVE[(uint32_t)clamp(p[P_E3], 0, VEC_NW - 1)] + VEC_OFF[lv];
    int32_t x1, y1, x0, y0, st[2] = {v->s[0], v->s[1]};
    int32_t a0, b0, c0, d0, a1, b1, c1, d1, da, db, dc, dd;
    tsvf_t flt;
    if (n == 0 || n > CTL)
        return;
    vector_point(t, v, m, n, &x1, &y1);
    x0 = v->s[6] < 0 ? x1 : v->s[6], y0 = v->s[6] < 0 ? y1 : v->s[7];
    a0 = ((32767 - x0) * (32767 - y0)) >> 16, b0 = (x0 * (32767 - y0)) >> 16, c0 = ((32767 - x0) * y0) >> 16;
    d0 = 16383 - a0 - b0 - c0;
    a1 = ((32767 - x1) * (32767 - y1)) >> 16, b1 = (x1 * (32767 - y1)) >> 16, c1 = ((32767 - x1) * y1) >> 16;
    d1 = 16383 - a1 - b1 - c1;
    da = (a1 - a0) / (int32_t)n, db = (b1 - b0) / (int32_t)n, dc = (c1 - c0) / (int32_t)n, dd = (d1 - d0) / (int32_t)n;
    tsvf_coef(&flt, (p[P_E7] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 3), 24);
    for (i = 0; i < n; i++, ph += inc) {
        uint32_t k = ph >> sh, k0 = (k - 1u) & mask, k2 = (k + 1u) & mask, k3 = (k + 2u) & mask;
        int32_t fr = (int32_t)((ph >> fsh) & 0x7FFFu), s, y;
        s = hermite4_q15(fr, wa[k0], wa[k], wa[k2], wa[k3]) * a0;
        s += hermite4_q15(fr, wb[k0], wb[k], wb[k2], wb[k3]) * b0;
        s += hermite4_q15(fr, wc[k0], wc[k], wc[k2], wc[k3]) * c0;
        s += hermite4_q15(fr, wd[k0], wd[k], wd[k2], wd[k3]) * d0;
        a0 += da, b0 += db, c0 += dc, d0 += dd;
        y = (s >> 14) * 3 >> 2;
        y = tsvf_lp(&flt, y, &st[0], &st[1]);
        if (y > 16000 || y < -16000)
            y = soft_knee(y, 16000);
        out[i] += VOICE_OUT(y << 1, amp_at(m, i), 1);
    }
    v->ph[0] = ph;
    v->s[0] = st[0], v->s[1] = st[1];
    v->s[6] = x1;
    v->s[7] = y1;
}

static const preset_t VECTOR_PRESETS[] = {
    /* {A, B, C, D, X, Y, MOVE, CUT}, {A D S R}, fenv, mono */
    {"VS PAD",       { 2,  7, 14,  9,   0,   0, VM_CIRC,   100}, { 70, 100, 115,  95},  0, 0, FX( 0, 30, 20, 60), PAT(5)},
    {"VECTOR SWEEP", { 0, 11, 13, 12,  30,  30, VM_SWEEP,  110}, { 40, 100, 115,  90},  0, 0, FX( 0, 20, 30, 50), PAT(5)},
    {"VS BRASS",     {11,  2,  3, 12, -40, -20, VM_OFF,     84}, { 16,  84, 100,  50}, 30, 0, FX( 0,  0, 10, 30), PAT(6)},
    {"GLASS VS",     { 9, 15,  0,  6, -20,  10, VM_EIGHT,  118}, { 10, 100,  90,  80},  0, 0, FX( 0, 40, 30, 60), PAT(6)},
    {"VOX MORPH",    { 7,  8, 10,  1,   0, -10, VM_LOOP,   104}, { 50, 100, 115,  90},  0, 0, FX( 0, 30, 20, 60), PAT(5)},
    {"DIGI BELLS",   {13,  9, 15,  0,  20,  20, VM_RND,    120}, {  0,  96,  50,  80},  0, 0, FX( 0, 30, 40, 60), PAT(7)},
    {"VS BASS",      { 2,  3,  4,  0, -50, -50, VM_SWEEPF,  70}, {  0,  76, 100,  24}, 30, 1, FX(10,  0,  0, 10), PAT(2)},
    {"WAVE LOOP",    { 3, 13, 12,  5,   0,   0, VM_LOOPF,  108}, { 10,  90, 110,  60},  0, 0, FX( 0, 20, 40, 40), PAT(4)},
    {"ORGAN DRIFT",  { 6, 10,  1,  0, -30,  20, VM_RND,    112}, {  6,  60, 127,  40},  0, 0, FX( 0, 20,  0, 40), PAT(6)},
    {"STRING VS",    {14,  2,  7, 10,  10, -10, VM_CIRC,    96}, { 80, 100, 120, 100},  0, 0, FX( 0, 40, 20, 70), PAT(5)},
    {"METAL HIT",    {15,  9, 13, 12,  40, -30, VM_SWEEPF, 120}, {  0,  80,   0,  70},  0, 0, FX( 0, 20, 30, 60), PAT(7)},
    {"HOLLOW KEYS",  {10,  1,  6,  4, -20, -20, VM_OFF,     98}, {  0,  88,  60,  60}, 20, 0, FX( 0, 20, 20, 40), PAT(6)},
    {"RESO VECTOR",  {12,  2,  5, 11,   0,   0, VM_EIGHTF, 100}, {  0,  90, 110,  50}, 10, 0, FX( 0,  0, 30, 40), PAT(4)},
    {"SPACE DRONE",  { 9, 13,  7, 15,   0,   0, VM_RND,    110}, {110, 100, 127, 110},  0, 0, FX( 0, 50, 30, 90), PAT(5)},
    {"VS LEAD",      { 2, 11,  4, 12, -10, -40, VM_CIRCF,  104}, {  0,  80, 110,  40}, 10, 1, FX(10,  0, 30, 30), PAT(4)},
    {"CHOIR VS",     { 7,  8,  0, 10,   0,  20, VM_SWEEP,  100}, { 90, 100, 120, 100},  0, 0, FX( 0, 40, 20, 80), PAT(5)},
#ifdef STALLION_BANK_VECTOR
    STALLION_BANK_VECTOR
#endif
};

static const engine_t ENG_VECTOR = {
    .name = "VECTOR",
    .page_title = {"WAVES", "JOYSTICK"},
    .edit = {
        PN("A",    F_ENUM,   0, VEC_NW - 1, 2, N_VEC_WAVE),
        PN("B",    F_ENUM,   0, VEC_NW - 1, 7, N_VEC_WAVE),
        PN("C",    F_ENUM,   0, VEC_NW - 1, 14, N_VEC_WAVE),
        PN("D",    F_ENUM,   0, VEC_NW - 1, 9, N_VEC_WAVE),
        PU("X",    F_BIPCT,-64, 63,         0, 0),
        PU("Y",    F_BIPCT,-64, 63,         0, 0),
        PN("MOVE", F_ENUM,   0, VM_N - 1,   VM_CIRC, N_VMOVE),
        PU("CUT",  F_CUTOFF, 0, 127,      100, 0),
    },
    .presets = VECTOR_PRESETS,
    .npresets = NELEM(VECTOR_PRESETS),
    .knob = {P_E4, P_E5, P_E7, P_E6},
    .keep = 0x03,
    .note_on = vector_note_on,
    .render = vector_render,
};
