/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Clipper), Optimist contributors */
/* TERRAIN: wave terrain synthesis (Clipper 1.1 via Optimist, ported to Felucca Unleashed).
 * EDIT 1 (ORBIT): TERR, RAD, X, Y   EDIT 2 (MOTION): ORB, DRIFT, CUT, RES */
#include "terrain_tables.h"

AINL int32_t ter_at(const int16_t *T, uint32_t x, uint32_t y)
{
    uint32_t xi = x >> 27, yi = y >> 27, xj = (xi + 1u) & 31u, yj = ((yi + 1u) & 31u) << 5;
    int32_t fx = (int32_t)((x >> 12) & 32767u), fy = (int32_t)((y >> 12) & 32767u);
    int32_t a = T[(yi << 5) + xi], b = T[(yi << 5) + xj], c = T[yj + xi], d = T[yj + xj];
    int32_t ab = a + mulq15(b - a, fx), cd = c + mulq15(d - c, fx);
    return ab + mulq15(cd - ab, fy);
}

static void terrain_note_on(track_t *t, voice_t *v)
{
    (void)t;
    if (!v->env && !v->env_out) {
        v->ph[0] = 0;
        v->ph[1] = (uint32_t)v->note * 0x9E3779B9u;
        v->s[0] = v->s[1] = v->s[2] = 0;
        v->s[3] = 1400;
    }
}

static void terrain_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const int16_t *T = TERRAIN[(uint32_t)p[P_E0] % TER_COUNT];
    int32_t r = p[P_E1] * 129 + (m->shape - (64 << 8)), orb = p[P_E4], ry, a8 = 0;
    int32_t ic1 = v->s[0], ic2 = v->s[1], dc = v->s[2], over = m->pitch16 - 84 * 16;
    int32_t env_abs = v->s[3] > 350 ? v->s[3] : 1400;
    int32_t gain_q8 = clamp((7600 * 256) / env_abs, 128, 2800);
    int32_t abs_sum = 0;
    uint32_t i, ph = v->ph[0], inc = m->inc, cx = (uint32_t)p[P_E2] << 25, cy = (uint32_t)p[P_E3] << 25;
    tsvf_t flt;
    if (p[P_E5]) {
        uint32_t dinc = (uint32_t)p[P_E5] * (uint32_t)p[P_E5] * 6u + 2400u;
        v->ph[1] += dinc * n;
        cx += (uint32_t)(osc_sine(v->ph[1]) * 16384);
        cy += (uint32_t)(osc_sine(v->ph[1] + 0x40000000u) * 16384);
    }
    r = clamp(r, 0, 16383);
    if (over > 0) {
        uint32_t oc = (uint32_t)over / 192u, ro = oc >= 15u ? 0u : (uint32_t)r >> oc;
        r = (int32_t)(ro - ro * ((uint32_t)over % 192u) / 384u);
    }
    if (orb <= 64) {
        ry = r * orb >> 6;
    } else {
        ry = r;
        a8 = (orb - 64) * 4;
    }
    tsvf_coef(&flt, (p[P_E6] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 3), p[P_E7]);
    for (i = 0; i < n; i++, ph += inc) {
        int32_t sy = osc_sine(ph), y, x;
        if (a8)
            sy += ((osc_sine(ph << 1) - sy) * a8) >> 8;
        y = ter_at(T, cx + ((uint32_t)(osc_sine(ph + 0x40000000u) * r) << 1), cy + ((uint32_t)(sy * ry) << 1));
        dc += y - (dc >> 8);
        x = tsvf_lp(&flt, y - (dc >> 8), &ic1, &ic2);
        abs_sum += (x < 0 ? -x : x);
        x = (softclip((x * gain_q8) >> 7) * 5) >> 3;
        int32_t amp = amp_at(m, i);
        if (v->stage != 3u && amp > 0 && amp < 32768)
            amp = clamp(amp + ((amp * (32768 - amp)) >> 14), 0, 32768);
        out[i] += VOICE_OUT(x << 1, amp, 1);
    }
    v->ph[0] = ph;
    v->s[0] = ic1;
    v->s[1] = ic2;
    v->s[2] = dc;
    if (n > 0u)
        v->s[3] = env_abs + (((abs_sum / (int32_t)n) - env_abs) >> 3);
}

static const preset_t TERRAIN_PRESETS[] = {
    /* {TERR, RAD, X, Y, ORB, DRIFT, CUT, RES}, {A D S R}, fenv, mono */
    {"TERRAIN",     {0,  50,  0,  0,  64,  20, 110,  0}, {60, 100, 120,  90},  0, 0, FX( 0, 20, 10, 60), PAT(5)},
    {"RIPPLE PAD",  {1,  70, 20, 40,  64,  30, 100, 10}, {80, 100, 120, 100},  0, 0, FX( 0, 30, 10, 70), PAT(5)},
    {"CRYSTAL",     {2,  60, 10, 30,  64,  10, 120,  0}, { 0,  80,  40,  70},  0, 0, FX( 0, 10, 20, 50), PAT(7)},
    {"BUMPY BASS",  {3,  70,  0,  0,  40,   0,  84, 20}, { 0,  70, 100,  30}, 10, 1, FX(10,  0,  0, 10), PAT(2)},
    {"SADDLE LEAD", {4,  70, 30, 20,  90,   0, 110, 10}, { 0,  80, 110,  40},  0, 1, FX( 0,  0, 20, 30), PAT(4)},
    {"FOLD DRONE",  {5,  90,  0, 64, 100,  60, 100, 20}, {24, 100, 125, 110},  0, 0, FX( 0, 20, 20, 80), PAT(5)},
    {"TWISTER",     {6,  80, 40, 10, 120,  40, 110, 10}, {20,  90, 110,  60},  0, 0, FX( 0, 10, 20, 50), PAT(4)},
    {"CHAOS FX",    {7, 110,  0,  0, 127, 100, 127, 30}, {40, 100, 110,  90},  0, 0, FX(10,  0, 30, 70), PAT(5)},
    {"ORBIT KEYS",  {2,  75, 20, 44,  50,  15, 104,  0}, { 0,  80,  70,  50},  0, 0, FX( 0, 20, 10, 40), PAT(6)},
    {"TERRA PLUCK", {1,  60, 40,  0,  80,   0, 115, 10}, { 0,  74,  20,  56},  0, 0, FX( 0,  0, 20, 40), PAT(3)},
#ifdef STALLION_BANK_TERRAIN
    STALLION_BANK_TERRAIN
#endif
};

static const engine_t ENG_TERRAIN = {
    .name = "TERRAIN",
    .page_title = {"ORBIT", "MOTION"},
    .edit = {
        PN("TERR",  F_ENUM,   0, TER_COUNT - 1,   0, N_TERRAIN),
        PU("RAD",   F_PCT,    0, 127,            50, 0),
        PU("X",     F_PCT,    0, 127,             0, 0),
        PU("Y",     F_PCT,    0, 127,             0, 0),
        PU("ORB",   F_PCT,    0, 127,            64, 0),
        PU("DRIFT", F_PCT,    0, 127,            20, 0),
        PU("CUT",   F_CUTOFF, 0, 127,           110, 0),
        PU("RES",   F_PCT,    0, 127,             0, 0),
    },
    .presets = TERRAIN_PRESETS,
    .npresets = NELEM(TERRAIN_PRESETS),
    .knob = {P_E1, P_E2, P_E3, P_E5},
    .keep = 0x03,
    .note_on = terrain_note_on,
    .render = terrain_render,
};
