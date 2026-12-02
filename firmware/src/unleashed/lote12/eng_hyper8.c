/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Engine #55 HYPER8 — 8-Operator Polyphonic Synthesizer with:
 *   - 7 Modulation Modes per Operator (PM, Linear FM, PW-Mod on any wave, HTE Sync, PD1-3)
 *   - 32 8-Op Topologies + Continuous 8-Slot Algorithm Morph (1.00..8.00) + Custom 8x8 Grid + Direct Out
 *   - Global Osc Env Level & Time Macro Bias + Detune Spread */
#ifndef UNLEASHED_ENG_HYPER8_C
#define UNLEASHED_ENG_HYPER8_C

/* 32 clean 8-Op topologies: [dst 0..7] bitmask of sources (bit s = op s; self-bit = feedback), [8] carrier bitmask */
static const uint16_t H8_ALGS[H8_NALG][9] = {
    /* 1: 8-Carrier Additive Drawbars */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80, 0xFF},
    /* 2: 7-Carriers + Common Sub/Breath Modulator (Op8 -> all 7) */
    {0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80, 0x7F},
    /* 3: 4x 2-Op Stacks (Electric Piano / Brass) */
    {0x02,0x00,0x08,0x00,0x20,0x00,0x80,0x80, 0x55},
    /* 4: Dual 4-Op Cascade Stacks */
    {0x02,0x04,0x08,0x00,0x20,0x40,0x80,0x80, 0x11},
    /* 5: Full 8-Op Serial Cascade (Op8 -> 7 -> 6 -> 5 -> 4 -> 3 -> 2 -> 1) */
    {0x02,0x04,0x08,0x10,0x20,0x40,0x80,0x80, 0x01},
    /* 6: 7-on-1 Star Hub (Op2..8 all modulate Op1) */
    {0xFE,0x00,0x00,0x00,0x00,0x00,0x00,0x80, 0x01},
    /* 7: Cross-Coupled 4x2 Organ + Perc */
    {0x02,0x00,0x08,0x00,0x20,0x40,0x00,0x80, 0xD5},
    /* 8: Bell & Chime Dual 3-Op + Twin Sub */
    {0x06,0x00,0x00,0x30,0x00,0x00,0x80,0x80, 0x49},
    /* 9: Lattice Pyramid (Deep tree into 2 carriers) */
    {0x06,0x18,0x18,0x80,0x00,0x40,0x80,0x80, 0x21},
    /* 10: Sync/PW Twin Tower */
    {0x02,0x0C,0x00,0x00,0x20,0xC0,0x00,0x80, 0x11},
    /* 11: Quad Y-Merge into Carrier Pair */
    {0x0C,0x00,0x10,0x20,0x00,0x40,0x80,0x80, 0x03},
    /* 12: Asymmetric 5-Op + 3-Op Split */
    {0x02,0x04,0x18,0x00,0x10,0xC0,0x00,0x80, 0x21},
    /* 13: Formant Row (3 carriers modulated by 5 stacked drivers) */
    {0x18,0x30,0x60,0x80,0x80,0x80,0x80,0x80, 0x07},
    /* 14: Feedback Ring Cluster */
    {0x02,0x04,0x01,0x20,0x40,0x80,0x10,0x80, 0x09},
    /* 15: Brass & Strings Wide Blend (4 detuned pairs) */
    {0x02,0x02,0x08,0x08,0x20,0x20,0x80,0x80, 0x55},
    /* 16: Deep Metallic Gong (6 mods -> 2 carriers) */
    {0x3C,0xC0,0x40,0x80,0x00,0x00,0x80,0x80, 0x03},
    /* 17..32 procedural extended variations */
    {0x0E,0x00,0x08,0x00,0xE0,0x00,0x80,0x80, 0x11},
    {0x02,0x0C,0x08,0x00,0x20,0xC0,0x80,0x80, 0x11},
    {0x06,0x08,0x10,0x20,0x40,0x80,0x00,0x80, 0x01},
    {0x02,0x00,0x08,0x00,0x20,0x00,0x80,0x00, 0xFF}, /* all direct out + stacks */
    {0x04,0x08,0x10,0x20,0x40,0x80,0x00,0x80, 0x03},
    {0x02,0x14,0x08,0x20,0x40,0x80,0x80,0x80, 0x01},
    {0x0A,0x04,0x18,0x00,0xA0,0x40,0x80,0x80, 0x11},
    {0x3E,0x00,0x00,0x00,0x00,0xC0,0x00,0x80, 0x21},
    {0x02,0x04,0x08,0x80,0x20,0x40,0x80,0x80, 0x05},
    {0x0C,0x30,0x00,0x00,0xC0,0x00,0x00,0x80, 0x13},
    {0x02,0x04,0x00,0x10,0x20,0x00,0x80,0x80, 0x49},
    {0x06,0x18,0x60,0x80,0x00,0x00,0x00,0x80, 0x01},
    {0xFE,0x80,0x80,0x00,0x00,0x00,0x00,0x80, 0x03},
    {0x02,0x04,0x08,0x10,0x20,0x40,0x80,0x00, 0x05},
    {0x02,0x0C,0x10,0x20,0x40,0x80,0x00,0x80, 0x01},
    {0x12,0x24,0x48,0x80,0x00,0x00,0x80,0x80, 0x0F},
};

typedef struct {
    const char *name;
    uint8_t morph_algs[H8_MORPH_SLOTS];
    uint8_t op_wave[H8_NOP];
    uint8_t op_mode[H8_NOP];
    uint8_t op_coarse[H8_NOP];
    uint8_t op_fine[H8_NOP];
    uint8_t op_lvl[H8_NOP];
    uint8_t op_atk[H8_NOP];
    uint8_t op_dec[H8_NOP];
    uint8_t op_sus[H8_NOP];
    uint8_t op_rel[H8_NOP];
    uint8_t direct_out[H8_NOP];
    uint8_t morph_def, mod_def, fb_def, pw_def, mono;
} h8_preset_def_t;

static const h8_preset_def_t H8_PRESETS[] = {
    { "H8 INIT",   {2,3,4,5,8,9,0,1},
      {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {1,1,2,2,1,3,4,1}, {0,2,0,4,0,1,3,0},
      {122,92,108,82,96,74,64,70}, {0,0,0,0,2,2,0,0}, {70,56,64,48,60,44,40,36},
      {110,60,96,40,80,30,20,20}, {36,28,34,24,30,20,18,16}, {100,0,80,0,40,0,0,0},
      0, 68, 12, 64, 0 },
    { "PW MORPH",  {2,14,9,17,3,5,1,0},
      {2,0,1,0,2,0,3,0}, {H8M_PW,0,H8M_PW,0,H8M_PD1,0,H8M_SYNC,0}, {1,1,1,2,2,1,3,1}, {0,6,3,9,0,4,7,12},
      {120,96,112,86,104,78,88,68}, {4,2,8,4,10,6,4,8}, {80,68,78,60,72,54,60,50},
      {116,90,110,80,104,70,84,64}, {44,36,42,32,38,28,30,26}, {100,0,90,0,60,0,40,0},
      42, 84, 18, 86, 0 },
    { "HTE SYNC",  {9,10,4,18,15,2,5,0},
      {2,0,2,0,8,0,1,0}, {H8M_SYNC,0,H8M_SYNC,0,H8M_PD2,0,0,0}, {1,1,2,1,1,3,2,4}, {0,0,5,12,0,6,18,0},
      {124,108,116,96,100,82,76,66}, {0,0,0,0,2,4,0,2}, {66,58,64,52,58,46,44,40},
      {112,92,108,82,94,68,60,48}, {28,24,26,22,24,20,18,16}, {110,0,80,0,50,0,0,0},
      18, 92, 24, 72, 1 },
    { "PD BRASS",  {14,2,3,17,7,1,0,5},
      {0,1,0,2,8,0,0,0}, {H8M_PD2,0,H8M_PD2,0,H8M_PD3,0,0,0}, {1,1,1,2,1,1,2,1}, {0,4,8,2,14,6,10,3},
      {122,98,118,92,110,88,96,74}, {18,24,20,28,22,30,18,26}, {82,76,80,72,78,68,74,64},
      {118,96,116,90,112,84,106,72}, {38,34,36,30,34,28,30,24}, {100,0,90,0,70,0,60,0},
      26, 78, 10, 80, 0 },
    { "CRYSTAL 8", {5,7,15,8,23,27,1,0},
      {0,0,0,0,9,0,0,0}, {0,0,0,H8M_PD1,0,0,0,0}, {1,2,3,5,7,11,13,1}, {0,3,0,7,2,5,8,0},
      {124,96,90,82,76,68,62,74}, {0,0,0,0,0,0,0,0}, {78,68,62,56,48,42,38,54},
      {24,18,12,8,0,0,0,10}, {68,58,52,44,36,30,26,48}, {110,0,60,0,0,0,40,0},
      0, 88, 6, 76, 0 },
    { "NEBULA PD", {0,1,12,20,25,31,14,5},
      {9,0,8,1,2,0,10,0}, {H8M_PD1,0,H8M_PW,0,H8M_PD3,0,H8M_PW,0}, {1,0,1,2,1,3,1,4}, {2,8,12,4,16,6,22,10},
      {116,84,114,82,110,78,104,72}, {48,54,52,60,56,64,48,58}, {96,92,94,88,90,84,86,80},
      {120,108,118,104,114,98,110,90}, {76,72,74,68,70,64,66,60}, {90,60,90,50,80,40,70,30},
      64, 72, 14, 92, 0 },
    { "SUB MONOL", {4,3,11,13,5,2,9,1},
      {0,0,2,0,3,0,11,0}, {H8M_FM,H8M_PW,0,0,H8M_PD1,0,0,0}, {0,1,1,2,1,3,2,4}, {0,4,0,6,2,8,0,0},
      {126,112,102,94,88,76,68,78}, {0,0,0,0,0,0,0,0}, {60,48,44,40,36,32,28,38},
      {112,88,76,60,52,36,24,40}, {24,20,18,16,14,12,10,16}, {115,0,40,0,0,0,0,0},
      12, 96, 36, 70, 1 },
    { "STAR LATT", {5,28,23,15,8,4,2,0},
      {0,1,2,3,8,9,10,11}, {0,H8M_PD1,H8M_PW,H8M_SYNC,0,H8M_FM,H8M_PD2,0}, {1,2,3,4,5,6,7,1}, {0,5,11,17,23,31,37,0},
      {124,94,88,82,78,72,66,76}, {0,2,4,6,8,10,12,0}, {76,70,64,58,52,46,40,60},
      {96,76,68,58,48,38,28,50}, {52,46,42,36,32,28,24,40}, {100,20,20,10,10,0,0,0},
      52, 86, 22, 82, 0 },
    { "GLAS EP 8", {2,19,0,7,14,3,1,5},
      {0,0,0,0,8,0,9,0}, {0,0,H8M_PD1,0,0,0,0,0}, {1,1,1,14,2,4,1,2}, {0,2,0,0,4,0,8,0},
      {124,84,116,68,94,64,86,58}, {0,0,0,0,0,0,0,0}, {72,62,68,36,64,40,60,34},
      {42,18,36,0,24,0,20,0}, {46,38,42,24,38,26,34,22}, {105,0,95,0,50,0,30,0},
      8, 66, 4, 58, 0 },
    { "ORGN DRAW", {0,1,19,6,2,3,14,5},
      {0,0,0,0,9,9,0,0}, {0,0,0,0,0,0,0,0}, {0,1,2,3,4,6,8,12}, {0,0,0,0,0,0,0,0},
      {120,114,96,92,84,72,68,58}, {0,0,0,0,0,0,0,0}, {40,40,40,40,40,40,40,22},
      {124,124,124,124,124,124,124,0}, {22,22,22,22,22,22,22,16}, {100,90,75,70,65,55,48,40},
      0, 54, 0, 64, 0 },
};
#define H8_NPRESET (sizeof(H8_PRESETS) / sizeof(H8_PRESETS[0]))

typedef struct {
    uint32_t ph[H8_NOP];
    int32_t  env[H8_NOP];
    int32_t  g[H8_NOP];
    int16_t  y1[H8_NOP], y2[H8_NOP];
    uint8_t  st[H8_NOP];
    uint8_t  prev_msb[H8_NOP];
    uint8_t  live;
    uint32_t rnd;
} h8_voice_t;

typedef struct {
    h8_voice_t v[H8_POLY];
} h8_part_t;

ENG_MEM_FITS("HYPER8", sizeof(h8_part_t));

typedef struct {
    uint8_t  n[H8_NOP];
    uint8_t  src[H8_NOP][H8_NOP];
    int16_t  amt[H8_NOP][H8_NOP];
    int16_t  outg[H8_NOP];
    uint32_t ratio[H8_NOP];
    uint8_t  wave[H8_NOP];
    uint8_t  mode[H8_NOP];
    uint8_t  adsr[H8_NOP][4];
    int32_t  elvl_bias;
    int32_t  pw_bias;
    uint8_t  carriers;
    uint8_t  ok;
    int16_t  e_cache[8];
} h8_eff_t;

static h8_eff_t h8_eff[NPART];
static int16_t  h8_preset_seen[NPART];

static void h8_load_preset(uint32_t tr, uint32_t pi)
{
    const h8_preset_def_t *hp = &H8_PRESETS[pi % H8_NPRESET];
    ul_h8_trk_t *c = &ul_h8_cfg[tr % NTRK];
    uint32_t i;
    memset(c, 0, sizeof(*c));
    for (i = 0; i < H8_MORPH_SLOTS; i++) c->morph_algs[i] = hp->morph_algs[i] % H8_NALG;
    for (i = 0; i < H8_NOP; i++) {
        c->op[i].wave     = hp->op_wave[i];
        c->op[i].mode     = hp->op_mode[i];
        c->op[i].coarse   = hp->op_coarse[i];
        c->op[i].fine     = hp->op_fine[i];
        c->op[i].level    = hp->op_lvl[i];
        c->op[i].env_lvl  = hp->op_lvl[i];
        c->op[i].adsr[0]  = hp->op_atk[i];
        c->op[i].adsr[1]  = hp->op_dec[i];
        c->op[i].adsr[2]  = hp->op_sus[i];
        c->op[i].adsr[3]  = hp->op_rel[i];
        c->op[i].vel_sens = 24u;
        c->direct_out[i]  = hp->direct_out[i];
    }
}

static void h8_compile(uint32_t tr, const int16_t *e)
{
    const ul_h8_trk_t *c = &ul_h8_cfg[tr % NTRK];
    h8_eff_t *f = &h8_eff[tr % NPART];
    int32_t morph = clamp(e[1], 0, 127);
    int32_t modk  = clamp(e[2], 0, 127);
    int32_t fb    = clamp(e[3], -64, 63);
    int32_t pw_p  = clamp(e[4], 0, 127);
    int32_t elvl  = clamp(e[5], -64, 63);
    int32_t etim  = clamp(e[6], -64, 63);
    int32_t dtn   = clamp(e[7], 0, 127);

    /* Algo Morph interpolation index: 0..127 -> slots 0.00..7.00 */
    int32_t m_q8 = (morph * (int32_t)((H8_MORPH_SLOTS - 1u) << 8)) / 127;
    uint32_t sl0 = (uint32_t)clamp(m_q8 >> 8, 0, (int32_t)H8_MORPH_SLOTS - 2);
    int32_t frac = m_q8 & 255;
    uint32_t a0 = c->morph_algs[sl0] % H8_NALG;
    uint32_t a1 = c->morph_algs[sl0 + 1u] % H8_NALG;

    uint32_t d, s, k;
    uint8_t cars = 0u;

    for (d = 0; d < H8_NOP; d++) {
        f->n[d] = 0u;
        int32_t car0 = ((H8_ALGS[a0][8] >> d) & 1u) ? 100 : (int32_t)c->direct_out[d];
        int32_t car1 = ((H8_ALGS[a1][8] >> d) & 1u) ? 100 : (int32_t)c->direct_out[d];
        int32_t cout = c->active_custom ? (int32_t)c->direct_out[d] : ((car0 * (256 - frac) + car1 * frac) >> 8);
        f->outg[d] = (int16_t)(clamp(cout, 0, 127) * 256);
        if (cout > 4) cars |= (uint8_t)(1u << d);

        for (s = 0; s < H8_NOP; s++) {
            int32_t w;
            if (c->active_custom) {
                w = (int32_t)c->mat[d][s];
            } else {
                int32_t w0 = ((H8_ALGS[a0][d] >> s) & 1u) ? (s == d ? 52 : 96) : 0;
                int32_t w1 = ((H8_ALGS[a1][d] >> s) & 1u) ? (s == d ? 52 : 96) : 0;
                w = (w0 * (256 - frac) + w1 * frac) >> 8;
                if (c->mat[d][s]) w = (w + c->mat[d][s]) >> 1;
            }
            if (s == d) w += fb;
            else w = (w * modk) >> 6;
            if (w <= 0) continue;
            w = clamp(w, 1, 255);
            f->src[d][f->n[d]] = (uint8_t)s;
            f->amt[d][f->n[d]++] = (int16_t)(s == d ? w : (w << 3));
        }

        const h8_op_t *op = &c->op[d];
        f->wave[d] = op->wave % H8W_N;
        f->mode[d] = op->mode;
        uint32_t co = op->coarse > 31u ? 31u : op->coarse;
        uint32_t fn = op->fine > 99u ? 99u : op->fine;
        uint32_t r  = co ? (co << 16) : (1u << 15);
        r += (uint32_t)(((uint64_t)r * fn) * 655u >> 16);
        if (dtn) r += (uint32_t)(((d & 1u) ? -1 : 1) * (int32_t)(r >> 13) * dtn / 28);
        f->ratio[d] = r;

        for (k = 0; k < 4u; k++) {
            int32_t av = (int32_t)op->adsr[k];
            if ((k == 1u || k == 3u) && etim != 0) av += etim; /* Global Env Time Bias */
            f->adsr[d][k] = (uint8_t)clamp(av, 0, 127);
        }
    }

    f->carriers = cars ? cars : 1u;
    f->elvl_bias = elvl;
    f->pw_bias = pw_p;
    for (k = 0; k < 8u; k++) f->e_cache[k] = e[k];
    f->ok = 1u;
}

static void h8_block(track_t *t)
{
    uint32_t tr = (uint32_t)(t - trk), k;
    if (tr >= NPART) return;
    int16_t s = (int16_t)clamp(t->p[P_E0], 0, (int32_t)H8_NPRESET - 1);
    if (h8_preset_seen[tr] != s + 1) {
        h8_preset_seen[tr] = (int16_t)(s + 1);
        if (!ul_h8_cfg[tr].active_custom)
            h8_load_preset(tr, (uint32_t)s);
        h8_eff[tr].ok = 0u;
    }
    int dirty = !h8_eff[tr].ok;
    for (k = 0; k < 8u; k++)
        if (h8_eff[tr].e_cache[k] != t->p[P_E0 + k]) { dirty = 1; break; }
    if (dirty) h8_compile(tr, &t->p[P_E0]);
}

static inline h8_voice_t *h8_voice(track_t *t, voice_t *v)
{
    uint32_t p = (uint32_t)(t - trk);
    h8_part_t *P = p < NPART ? (h8_part_t *)ENG_MEM(p) : 0;
    return P ? &P->v[(uint32_t)(v - t->v) % H8_POLY] : 0;
}

static void h8_note_on(track_t *t, voice_t *v)
{
    h8_voice_t *x = h8_voice(t, v);
    uint32_t tr = (uint32_t)(t - trk), k;
    if (!x) return;
    if (tr < NPART) h8_block(t);
    if (!x->live || (!v->env && !v->env_out)) {
        memset(x, 0, sizeof *x);
        x->rnd = 0x5F3759DFu * ((uint32_t)v->note + 1u);
    }
    x->live = 1u;
    for (k = 0; k < H8_NOP; k++) x->st[k] = 1u;
}

static int h8_done(track_t *t, voice_t *v)
{
    h8_voice_t *x = h8_voice(t, v);
    uint32_t tr = (uint32_t)(t - trk), k;
    if (!x || !x->live || tr >= NPART) return 1;
    uint32_t car = h8_eff[tr].carriers;
    for (k = 0; k < H8_NOP; k++)
        if (((car >> k) & 1u) && x->st[k]) return 0;
    x->live = 0u;
    return 1;
}

static inline int32_t h8_wave_eval(uint32_t w, uint32_t ph, int hi, uint32_t *rnd)
{
    switch (w) {
    case H8W_SINE:   return sine_i(ph);
    case H8W_NOISE:
        *rnd = *rnd * 1664525u + 1013904223u;
        return (int32_t)(*rnd >> 16) - 32768;
    case H8W_BENT: {
        uint32_t warped = ph + (uint32_t)((sine_i(ph) * 28000) >> 0);
        return sine_i(warped);
    }
    case H8W_HOLLOW:
        return (sine_i(ph) * 3 + sine_i(ph * 3u)) >> 2;
    case H8W_SUPERSW: {
        const int16_t *T = FMX_WAVE[hi ? FXW_SAW8 : FXW_SAW];
        uint32_t i0 = ph >> 22, i1 = ((ph + 0x20000000u) >> 22);
        return (T[i0] + T[i1] / 2) * 2 / 3;
    }
    default: {
        uint32_t map = w;
        if (w == H8W_SAW) map = hi ? FXW_SAW8 : FXW_SAW;
        else if (w == H8W_SQR) map = hi ? FXW_SQR8 : FXW_SQR;
        else if (w == H8W_PULSE) map = hi ? FXW_PULS8 : FXW_PULSE;
        const int16_t *T = FMX_WAVE[map < FMX_WN ? map : FXW_SINE];
        uint32_t i = ph >> 22;
        int32_t a = T[i], b = T[(i + 1u) & (FMX_TN - 1u)];
        return a + (((b - a) * (int32_t)((ph >> 7) & 0x7FFFu)) >> 15);
    }
    }
}

/* Pulse-Width & Phase Distortion nonlinear phase remapper */
static inline uint32_t h8_warp_phase(uint32_t mode, uint32_t ph, int32_t mod_acc, int32_t pw_bias)
{
    uint32_t m = mode & 7u;
    int32_t amt = clamp((pw_bias - 64) * 5 + (mod_acc >> 9), -460, 460); /* Q9 +/-90% */
    if (m == H8M_PW) {
        /* Duty = 512 + amt (range ~52..972 out of 1024) */
        uint32_t duty = (uint32_t)(512 + amt);
        uint32_t p10 = ph >> 22;
        if (p10 < duty)
            return (uint32_t)(((uint64_t)ph * 512u) / duty);
        return 0x80000000u + (uint32_t)(((uint64_t)(ph - (duty << 22)) * 512u) / (1024u - duty));
    }
    if (m == H8M_PD1) { /* Resonant Square knee */
        uint32_t knee = (uint32_t)clamp(256 - (amt >> 1), 32, 480);
        uint32_t p10 = ph >> 22;
        if (p10 < knee) return (uint32_t)(((uint64_t)ph * 256u) / knee);
        if (p10 < 512u) return 0x40000000u;
        if (p10 < 512u + knee) return 0x40000000u + (uint32_t)(((uint64_t)(ph - 0x80000000u) * 512u) / knee);
        return 0xC0000000u;
    }
    if (m == H8M_PD2) { /* Sawtooth knee */
        uint32_t knee = (uint32_t)clamp(512 + amt, 64, 960);
        uint32_t p10 = ph >> 22;
        if (p10 < knee) return (uint32_t)(((uint64_t)ph * 512u) / knee);
        return 0x80000000u + (uint32_t)(((uint64_t)(ph - (knee << 22)) * 512u) / (1024u - knee));
    }
    if (m == H8M_PD3) { /* Double-pulse / formant fold */
        int32_t mul = 1024 + (amt < 0 ? -amt * 3 : amt * 3);
        return (uint32_t)(((uint64_t)ph * (uint32_t)mul) >> 10);
    }
    return ph;
}

static void h8_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t tr = (uint32_t)(t - trk), i, k;
    h8_voice_t *x = h8_voice(t, v);
    if (!x || tr >= NPART || !n) return;
    const h8_eff_t *f = &h8_eff[tr];
    const ul_h8_trk_t *cfg = &ul_h8_cfg[tr];
    if (!f->ok) return;

    uint32_t inc[H8_NOP];
    int32_t  g0[H8_NOP], dg[H8_NOP], vel = v->vel;
    uint8_t  hi[H8_NOP];
    uint32_t act = 0u;
    int32_t  shp = clamp(((m->shape - (64 << 8)) >> 8) + (m->cutoff >> 8), -60, 63);
    int16_t  amt[H8_NOP][H8_NOP];

    for (k = 0; k < H8_NOP; k++) {
        const h8_op_t *op = &cfg->op[k];
        int32_t e = st_hy_env(&x->env[k], &x->st[k], f->adsr[k], v->gate);
        uint32_t j;
        for (j = 0; j < f->n[k]; j++) {
            amt[k][j] = (int16_t)(f->src[k][j] == k || !shp ? f->amt[k][j] :
                                  clamp((f->amt[k][j] * (64 + shp)) >> 6, 0, 2040));
        }
        int32_t lv = (int32_t)op->level;
        if (!((f->carriers >> k) & 1u)) lv += f->elvl_bias; /* Osc Env Level Bias */
        int32_t g = FMX_LVL[clamp(lv, 0, 127)];
        g = (g * e) >> 15;
        if (op->vel_sens)
            g = (int32_t)(((int64_t)g * (32768 - (int32_t)op->vel_sens * (127 - vel) * 2)) >> 15);
        g0[k] = x->g[k];
        dg[k] = (g - g0[k]) / (int32_t)n;
        x->g[k] = g;
        inc[k] = (uint32_t)(((uint64_t)m->inc * f->ratio[k]) >> 16);
        if (inc[k] > 0x7FFFFFFFu) inc[k] = 0x7FFFFFFFu;
        hi[k] = inc[k] > 44700000u;
        if (g0[k] | g) {
            act |= (1u << k);
        } else {
            x->ph[k] += inc[k] * n;
            x->y1[k] = x->y2[k] = 0;
        }
    }

    for (i = 0; i < n; i++) {
        int32_t y[H8_NOP], acc, s = 0;
        uint32_t j;
        for (k = H8_NOP; k-- > 0;) {
            uint32_t ph = x->ph[k];
            uint32_t md = f->mode[k] & 7u;
            int32_t w;
            if (!((act >> k) & 1u)) { y[k] = 0; continue; }
            acc = 0;
            for (j = 0; j < f->n[k]; j++) {
                uint32_t q = f->src[k][j];
                int32_t in = q > k ? y[q] : (q == k ? ((x->y1[q] + x->y2[q]) >> 1) : x->y1[q]);
                acc += in * amt[k][j];
            }
            if (md == H8M_FM) {
                x->ph[k] = ph + inc[k] + (uint32_t)(int32_t)(((int64_t)(int32_t)(inc[k] >> 1) * acc) >> 22);
                w = h8_wave_eval(f->wave[k], ph, hi[k], &x->rnd);
            } else if (md == H8M_SYNC) {
                /* HTE Edge Sync driven by dominant modulator zero-crossing */
                uint32_t m_q = f->n[k] ? f->src[k][0] : k;
                int32_t m_sig = (m_q > k ? y[m_q] : x->y1[m_q]);
                uint8_t cur_msb = m_sig >= 0 ? 1u : 0u;
                if (f->n[k] && cur_msb && !x->prev_msb[k])
                    ph = 0u;
                x->prev_msb[k] = cur_msb;
                w = h8_wave_eval(f->wave[k], ph, hi[k], &x->rnd);
                x->ph[k] = ph + inc[k];
            } else if (md >= H8M_PW && md <= H8M_PD3) {
                uint32_t wph = h8_warp_phase(md, ph, acc, f->pw_bias);
                w = h8_wave_eval(f->wave[k], wph, hi[k], &x->rnd);
                x->ph[k] = ph + inc[k];
            } else { /* H8M_PM */
                w = h8_wave_eval(f->wave[k], ph + ((uint32_t)acc << 8), hi[k], &x->rnd);
                x->ph[k] = ph + inc[k];
            }
            w = (w * (g0[k] + dg[k] * (int32_t)i)) >> 15;
            y[k] = w;
            if (f->outg[k]) s += (w * f->outg[k]) >> 15;
        }
        for (k = 0; k < H8_NOP; k++) {
            if ((act >> k) & 1u) {
                x->y2[k] = x->y1[k];
                x->y1[k] = (int16_t)clamp(y[k], -32767, 32767);
            }
        }
        s = (s * 110) >> 8;
        if (s > 20000 || s < -20000) s = soft_knee(s, 20000);
        out[i] += mulq15(mulq15(s << 1, amp_at(m, i)), VOICE_FS) << 1;
    }
}

#define H8P(nm, idx, mrp, mod, fb, pw, elv, etm, dtn, mono) \
    {nm, {idx, mrp, mod, fb, pw, elv, etm, dtn}, {0, 0, 127, 24}, 0, mono, FX(0, 18, 20, 42)}

static const preset_t HYPER8_PRESETS[] = {
    H8P("H8 INIT",   0,   0, 68, 12, 64,   0,   0,  0, 0),
    H8P("PW MORPH",  1,  42, 84, 18, 86,   0,   0, 14, 0),
    H8P("HTE SYNC",  2,  18, 92, 24, 72,   6,   0,  8, 1),
    H8P("PD BRASS",  3,  26, 78, 10, 80,   4,   4, 18, 0),
    H8P("CRYSTAL 8", 4,   0, 88,  6, 76,   0,  10, 12, 0),
    H8P("NEBULA PD", 5,  64, 72, 14, 92,  -4,  18, 24, 0),
    H8P("SUB MONO",  6,  12, 96, 36, 70,  10, -10,  6, 1),
    H8P("STAR LATT", 7,  52, 86, 22, 82,   0,   8, 16, 0),
    H8P("GLAS EP 8", 8,   8, 66,  4, 58,   0,   0,  8, 0),
    H8P("DRAWBARS",  9,   0, 54,  0, 64,   0,   0,  4, 0),
    H8P("MORPH PAD", 1,  96, 76, 12, 96,  -6,  22, 28, 0),
    H8P("SYNC BASS", 2,  48, 98, 30, 84,  12, -16,  8, 1),
};
#undef H8P

static const char *const N_H8_PRST[H8_NPRESET] = {
    "INIT", "PW MRP", "SYNC", "PD BRS", "CRYSTL", "NEBULA", "SUB MN", "STAR", "EP 8", "DRAWBR"
};

static const engine_t ENG_HYPER8 = {
    .name = "HYPER8",
    .page_title = {"HYPER8", "MORPH"},
    .edit = {
        {"MODEL", F_ENUM,  0, (int32_t)H8_NPRESET - 1, 0, N_H8_PRST, 0},
        {"MORPH", F_PCT,   0, 127,  0, 0, 0},
        {"MOD",   F_PCT,   0, 127, 68, 0, 0},
        {"FB",    F_BIPCT,-64, 63, 12, 0, 0},
        {"PW/PD", F_PCT,   0, 127, 64, 0, 0},
        {"E.LVL", F_BIPCT,-64, 63,  0, 0, 0},
        {"E.TIM", F_BIPCT,-64, 63,  0, 0, 0},
        {"DETUN", F_PCT,   0, 127,  0, 0, 0},
    },
    .presets = HYPER8_PRESETS,
    .npresets = NELEM(HYPER8_PRESETS),
    .knob = {P_E1, P_E2, P_E4, P_E5},
    .poly = H8_POLY,
    .note_on = h8_note_on,
    .render = h8_render,
    .block = h8_block,
    .ownenv = 1,
    .done = h8_done,
    .mem = (uint16_t)sizeof(h8_part_t),
};

#endif /* UNLEASHED_ENG_HYPER8_C */
