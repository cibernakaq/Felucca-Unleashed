/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Clipper), Optimist contributors */
/* VPS: vector phaseshaping (Clipper 1.1 via Optimist, ported to Felucca Unleashed).
 * EDIT 1 (VECTOR): D, V, VENV, OSC2   EDIT 2 (TONE): CUT, RES, DTN, SUB */
typedef struct {
    int32_t d, s1, s2, v;
} vps_seg_t;

static void vps_seg(vps_seg_t *g, int32_t d16, int32_t v8)
{
    g->d = d16;
    g->v = v8;
    g->s1 = (v8 << 16) / d16;
    g->s2 = (256 - v8) * 65536 / (65536 - d16);
}

AINL uint32_t vps_ph(const vps_seg_t *g, uint32_t ph)
{
    int32_t f = (int32_t)(ph >> 16), p;
    if (f < g->d)
        p = (f * g->s1) >> 8;
    else
        p = (g->v << 8) + (((f - g->d) * g->s2) >> 8);
    return (uint32_t)p << 16;
}

AINL int32_t vps_out(const vps_seg_t *a, const vps_seg_t *b, int32_t fr, uint32_t ph)
{
    int32_t y = osc_sine(vps_ph(a, ph) - 0x40000000u);
    if (fr)
        y += ((osc_sine(vps_ph(b, ph) - 0x40000000u) - y) * fr) >> 8;
    return y;
}

static void vps_note_on(track_t *t, voice_t *v)
{
    (void)t;
    if (!v->env && !v->env_out) {
        v->ph[0] = v->ph[2] = 0;
        v->ph[1] = 0x40000000u;
        v->s[0] = v->s[1] = v->s[2] = 0;
    }
}

static void vps_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    vps_seg_t a1, b1, a2, b2;
    int32_t d16 = 1310 + p[P_E0] * 495 + (m->shape - (64 << 8)) * 2;
    int32_t v8 = p[P_E1] * 16 + ((p[P_E2] * m->envq15) >> 11), vmax = 2032, fr, d2;
    int32_t mix2 = p[P_E3] * 258, sub = p[P_E7] * 258, ic1 = v->s[0], ic2 = v->s[1], dc = v->s[2];
    int32_t over = m->pitch16 - 83 * 16;
    uint32_t i, ph0 = v->ph[0], ph1 = v->ph[1], ph2 = v->ph[2], inc = m->inc, inc2 = inc, inc_s = inc >> 1;
    tsvf_t flt;
    if (over > 0) {
        uint32_t oc = (uint32_t)over / 192u, vo = oc >= 11u ? 0u : 2032u >> oc;
        vmax = (int32_t)(vo - vo * ((uint32_t)over % 192u) / 384u);
    }
    v8 = clamp(v8, 0, vmax);
    d16 = clamp(d16, 1310, 64226);
    d2 = 65536 - d16;
    fr = v8 & 255;
    vps_seg(&a1, d16, v8 & ~255);
    vps_seg(&b1, d16, (v8 & ~255) + 256);
    if (mix2) {
        int32_t fq = p[P_E6] * 30;
        inc2 = inc + (uint32_t)(((uint64_t)inc * (uint32_t)fq) >> 16);
        vps_seg(&a2, d2, v8 & ~255);
        vps_seg(&b2, d2, (v8 & ~255) + 256);
    }
    tsvf_coef(&flt, (p[P_E4] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 3), p[P_E5]);
    for (i = 0; i < n; i++) {
        int32_t y = vps_out(&a1, &b1, fr, ph0), x;
        if (mix2)
            y += mulq15(vps_out(&a2, &b2, fr, ph1), mix2);
        if (sub)
            y += mulq15(osc_sine(ph2), sub);
        ph0 += inc;
        ph1 += inc2;
        ph2 += inc_s;
        dc += (y - (dc >> 8));
        x = (y - (dc >> 8)) * 5 >> 3;
        x = tsvf_lp(&flt, x, &ic1, &ic2);
        if (x > 16000 || x < -16000)
            x = soft_knee(x, 16000);
        out[i] += VOICE_OUT(x << 1, amp_at(m, i), 1);
    }
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->ph[2] = ph2;
    v->s[0] = ic1;
    v->s[1] = ic2;
    v->s[2] = dc;
}

static const preset_t VPS_PRESETS[] = {
    /* {D, V, VENV, OSC2, CUT, RES, DTN, SUB}, {A D S R}, fenv, mono */
    {"VPS LEAD",    {40, 40,  0,   0, 112, 10,  0,  0}, { 0,  80, 110,  40},  0, 1, FX( 0,  0, 20, 30), PAT(4)},
    {"FORMANT PAD", {70, 56, 16,  80, 100, 10, 30,  0}, {70, 100, 120,  90},  0, 0, FX( 0, 20, 10, 60), PAT(5)},
    {"VPS BASS",    {20, 24, 30,   0,  80, 30,  0, 90}, { 0,  70,  90,  30}, 10, 1, FX(10,  0,  0, 10), PAT(2)},
    {"SYNC SWEEP",  {50, 64, 40,   0, 120,  0,  0,  0}, { 0,  90, 100,  40},  0, 1, FX( 0,  0, 24, 30), PAT(4)},
    {"VOX PLUCK",   {80, 72, 30,  60, 110, 20, 10,  0}, { 0,  76,  24,  56},  0, 0, FX( 0,  0, 20, 40), PAT(3)},
    {"HOLLOW KEYS", {36, 26, 10, 100, 104, 10,  5, 40}, { 0,  80,  70,  50},  0, 0, FX( 0, 20, 10, 40), PAT(6)},
    {"DIGI BRASS",  {60, 40, 40,  50, 105, 15, 20, 30}, {10,  80, 100,  40}, 10, 0, FX( 0, 10, 10, 40), PAT(6)},
    {"VPS BELL",    {90,100,  0,  90, 127,  0, 80,  0}, { 0,  90,   0,  90},  0, 0, FX( 0,  0, 20, 60), PAT(7)},
    {"WOBBLE VPS",  {30, 48,  0,   0,  90, 30,  0, 80}, { 0,  80, 110,  30},  0, 1, FX(20,  0,  0, 10), PAT(2)},
    {"VPS CHOIR",   {64, 80, 10, 100,  96, 10, 40,  0}, {80, 100, 120, 100},  0, 0, FX( 0, 30, 10, 70), PAT(5)},
#ifdef STALLION_BANK_VPS
    STALLION_BANK_VPS
#endif
};

static const engine_t ENG_VPS = {
    .name = "VPS",
    .page_title = {"VECTOR", "TONE"},
    .edit = {
        PU("D",    F_PCT,    0, 127,  50, 0),
        PU("V",    F_INT,    0, 127,  32, 0),
        PU("VENV", F_BIPCT,-64,  63,   0, 0),
        PU("OSC2", F_PCT,    0, 127,   0, 0),
        PU("CUT",  F_CUTOFF, 0, 127, 110, 0),
        PU("RES",  F_PCT,    0, 127,  10, 0),
        PU("DTN",  F_PCT,    0, 127,  20, 0),
        PU("SUB",  F_PCT,    0, 127,   0, 0),
    },
    .presets = VPS_PRESETS,
    .npresets = NELEM(VPS_PRESETS),
    .knob = {P_E0, P_E1, P_E2, P_E4},
    .keep = 0x03,
    .note_on = vps_note_on,
    .render = vps_render,
};
