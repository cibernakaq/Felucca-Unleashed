/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Engine #53 SURGE (v0.30, Lote 12 - Surge XT Integration Suite):
 *   16-voice multi-algorithm hybrid synthesizer inspired by Surge XT's core oscillators:
 *     0 CLAS  : Classic dual-shape saw/pulse morph + unison spread
 *     1 MODRN : Modern PolyBLEP hard-sync dual oscillator + sub
 *     2 WINDW : Surge Windowed formant/sinc-window wavetable synthesis
 *     3 ALIAS : Surge phase-quantized metallic/digital Alias oscillator
 *     4 FM3   : 3-operator linear/feedback Surge FM stack
 *     5 WTBL  : 4-frame harmonic spectral wavetable morph
 *   Zero heap usage; filter + 5-voice micro-unison state resides cleanly in .pool. */
#ifndef UNLEASHED_ENG_SURGE_C
#define UNLEASHED_ENG_SURGE_C

enum {
    SG_CLAS = 0,
    SG_MODRN,
    SG_WINDW,
    SG_ALIAS,
    SG_FM3,
    SG_WTBL,
    SG_MODE_N
};

typedef struct {
    uint32_t ph[5];      /* Unison/carrier oscillator phases */
    uint32_t sync_ph;    /* Sync / window / op2 phase */
    uint32_t mod2_ph;    /* FM3 op3 phase */
    uint32_t sub_ph;     /* Sub-oscillator phase */
    int32_t  fb;         /* FM feedback state */
    float    s1, s2, s3; /* 3-pole ZDF state-variable / ladder filter state */
} sg_vstate_t;

static sg_vstate_t sg_v[NTRK][NVOICE] __attribute__((section(".pool")));

static const char *const N_SG_MODE[SG_MODE_N] = {
    "CLAS", "MODRN", "WINDW", "ALIAS", "FM3", "WTBL"
};

static inline float sg_clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline int32_t sg_polyblep(uint32_t ph, uint32_t inc)
{
    if (inc < 256u) return 0;
    if (ph < inc) {
        int32_t t = (int32_t)(((uint64_t)ph << 15) / inc);
        return (t + t) - ((t * t) >> 15) - 32768;
    }
    uint32_t tail = 0xFFFFFFFFu - ph;
    if (tail < inc) {
        int32_t t = -(int32_t)(((uint64_t)tail << 15) / inc);
        return (t + t) + ((t * t) >> 15) + 32768;
    }
    return 0;
}

static inline int32_t sg_saw(uint32_t ph, uint32_t inc)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    return s - sg_polyblep(ph, inc);
}

static inline int32_t sg_pulse(uint32_t ph, uint32_t inc, uint32_t pw)
{
    int32_t s = ph < pw ? 32767 : -32767;
    s += sg_polyblep(ph, inc);
    s -= sg_polyblep(ph - pw, inc);
    return s;
}

static void sg_note_on(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    sg_vstate_t *vs = &sg_v[ti][vi];
    uint32_t k;
    memset(vs, 0, sizeof *vs);
    for (k = 0; k < 5u; k++)
        vs->ph[k] = v->ph[0] + k * 0x33333333u;
    vs->sync_ph = v->ph[0];
    vs->mod2_ph = v->ph[0] + 0x40000000u;
    vs->sub_ph = v->ph[0] >> 1;
}

static void sg_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    sg_vstate_t *vs = &sg_v[ti][vi];

    uint32_t mode = (uint32_t)clamp(t->p[P_E0], 0, (int32_t)SG_MODE_N - 1);
    int32_t shp_p = clamp(t->p[P_E1] + ((m->shape - (64 << 8)) >> 8), 0, 127);
    int32_t sub_amt = clamp(t->p[P_E2], 0, 127);
    int32_t unis = clamp(t->p[P_E3], 0, 127);
    int32_t cut_i = clamp(t->p[P_E4] + (m->cutoff >> 8), 0, 127);
    int32_t res_i = clamp(t->p[P_E5], 0, 127);
    int32_t drv_i = clamp(t->p[P_E6], 0, 127);
    int32_t flt_m = clamp(t->p[P_E7], 0, 127);

    uint32_t inc = m->inc ? m->inc : 1u;
    uint32_t sub_inc = inc >> 1;
    uint32_t n_un = (unis >= 24) ? (uint32_t)(2 + ((unis - 24) * 3) / 103) : 1u;
    if (n_un > 5u) n_un = 5u;

    /* Symmetrical detune table around center (-2, -1, 0, +1, +2) */
    static const int8_t DET_MUL[5] = { 0, -2, 2, -1, 1 };
    uint32_t det_step = (uint32_t)(((uint64_t)inc * (uint32_t)unis * 11u) >> 14);
    uint32_t uinc[5];
    uint32_t k, i;
    for (k = 0; k < n_un; k++) {
        int32_t di = (int32_t)det_step * DET_MUL[k];
        int64_t s = (int64_t)inc + di;
        uinc[k] = s > 64 ? (uint32_t)s : 64u;
    }

    float hz = 20.0f * fm_exp2f((float)cut_i * (9.80f / 127.0f));
    if (hz > (float)FS * 0.42f) hz = (float)FS * 0.42f;
    float g = fm_tanf(3.14159265f * hz / (float)FS);
    float k_svf = 2.0f - ((float)res_i * (1.0f / 127.0f)) * 1.90f;
    float a1 = 1.0f / (1.0f + g * (g + k_svf));
    float a2 = g * a1;
    float a3 = g * a2;
    float g3 = g / (1.0f + g);
    float drv = 1.0f + ((float)drv_i * (1.0f / 127.0f)) * 3.2f;
    float s1 = vs->s1, s2 = vs->s2, s3 = vs->s3;

    for (i = 0; i < n; i++) {
        int32_t osc_acc = 0;
        if (mode == SG_CLAS) {
            uint32_t pw = (uint32_t)clamp(10 + (shp_p * 107 / 127), 8, 120) << 25;
            for (k = 0; k < n_un; k++) {
                int32_t sw = sg_saw(vs->ph[k], uinc[k]);
                int32_t sq = sg_pulse(vs->ph[k] + 0x10000000u, uinc[k], pw);
                osc_acc += sw + (((sq - sw) * shp_p) >> 7);
                vs->ph[k] += uinc[k];
            }
            osc_acc /= (int32_t)n_un;
        } else if (mode == SG_MODRN) {
            uint32_t sync_inc = (uint32_t)(((uint64_t)inc * (uint32_t)(128 + shp_p * 3)) >> 7);
            for (k = 0; k < n_un; k++) {
                uint32_t prev = vs->ph[k];
                vs->ph[k] += uinc[k];
                if (k == 0u && vs->ph[0] < prev)
                    vs->sync_ph = 0u;
                int32_t s = sg_saw(vs->sync_ph + k * 0x20000000u, sync_inc);
                int32_t base_s = sg_saw(vs->ph[k], uinc[k]);
                osc_acc += (s * 3 + base_s) >> 2;
                vs->sync_ph += sync_inc;
            }
            osc_acc /= (int32_t)n_un;
        } else if (mode == SG_WINDW) {
            /* Surge Windowed oscillator: high-formant sine wrapped by raised-cosine window */
            uint32_t form_inc = (uint32_t)(((uint64_t)inc * (uint32_t)(128 + shp_p * 7)) >> 7);
            for (k = 0; k < n_un; k++) {
                uint32_t prev = vs->ph[k];
                vs->ph[k] += uinc[k];
                if (k == 0u && vs->ph[0] < prev)
                    vs->sync_ph = 0u;
                int32_t win = (32767 - sine_i(vs->ph[k] + 0x40000000u)) >> 1;
                int32_t car = sine_i(vs->sync_ph + k * 0x18000000u);
                osc_acc += (car * win) >> 14;
                vs->sync_ph += form_inc;
            }
            osc_acc /= (int32_t)n_un;
        } else if (mode == SG_ALIAS) {
            /* Surge Alias / bit-crush phase-quantized metallic oscillator */
            uint32_t sh = (uint32_t)(25 + ((shp_p * 5) / 127));
            if (sh > 30u) sh = 30u;
            for (k = 0; k < n_un; k++) {
                uint32_t qph = (vs->ph[k] >> sh) << sh;
                int32_t v1 = sine_i(qph);
                int32_t v2 = (int32_t)(qph >> 16) - 32768;
                osc_acc += (v1 + v2) >> 1;
                vs->ph[k] += uinc[k];
            }
            osc_acc /= (int32_t)n_un;
        } else if (mode == SG_FM3) {
            /* 3-Op Surge FM stack with self-feedback */
            uint32_t m1_inc = inc << 1;
            uint32_t m2_inc = (inc * 3u) >> 1;
            int32_t fb_amt = (sub_amt * 1024);
            int32_t m1 = sine_i(vs->sync_ph + (uint32_t)(vs->fb * fb_amt));
            int32_t m2 = sine_i(vs->mod2_ph);
            int32_t idx = (shp_p * 32000) >> 7;
            int32_t pm = ((m1 + (m2 >> 1)) * idx);
            vs->fb = (vs->fb + m1) >> 1;
            osc_acc = sine_i(vs->ph[0] + (uint32_t)pm);
            vs->ph[0] += inc;
            vs->sync_ph += m1_inc;
            vs->mod2_ph += m2_inc;
        } else {
            /* SG_WTBL: 4-frame harmonic morph (Warm -> Nasal -> Brass -> Metallic) */
            int32_t w = shp_p;
            for (k = 0; k < n_un; k++) {
                uint32_t ph = vs->ph[k];
                int32_t f0 = (sine_i(ph) * 3 + sine_i(ph * 2u)) >> 2;
                int32_t f1 = (sine_i(ph) * 2 + sine_i(ph * 3u) + sine_i(ph * 5u)) >> 2;
                int32_t f2 = sg_saw(ph, uinc[k]);
                int32_t f3 = (sine_i(ph) + sine_i(ph * 4u) + sine_i(ph * 7u)) / 3;
                int32_t s;
                if (w < 43)      s = f0 + (((f1 - f0) * (w * 3)) >> 7);
                else if (w < 85) s = f1 + (((f2 - f1) * ((w - 43) * 3)) >> 7);
                else             s = f2 + (((f3 - f2) * ((w - 85) * 3)) >> 7);
                osc_acc += s;
                vs->ph[k] += uinc[k];
            }
            osc_acc /= (int32_t)n_un;
        }

        /* Optional sub-oscillator mix (mode != FM3) */
        if (mode != SG_FM3 && sub_amt > 0) {
            int32_t sub = sine_i(vs->sub_ph);
            osc_acc = ((osc_acc * (256 - sub_amt)) >> 8) + ((sub * sub_amt) >> 8);
            vs->sub_ph += sub_inc;
        }

        /* ZDF resonant Simper SVF + gentle 3rd pole + nonlinear drive */
        float xf = ((float)osc_acc * (1.0f / 32768.0f)) * drv;
        if (drv_i > 0)
            xf = fm_tanhf(xf);
        float v3 = xf - s2;
        float v1 = a1 * s1 + a2 * v3;
        float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        s3 += g3 * (v2 - s3);
        float lp = (res_i > 48) ? v2 : s3;
        float bp = v1;
        float hp = xf - k_svf * v1 - v2;
        float fout;
        if (flt_m < 43) {
            float m1 = (float)flt_m * (1.0f / 42.0f);
            fout = lp + m1 * (bp - lp);
        } else {
            float m2 = (float)(flt_m - 43) * (1.0f / 84.0f);
            fout = bp + m2 * (hp - bp);
        }
        int32_t samp = (int32_t)(sg_clampf(fout, -1.5f, 1.5f) * 28000.0f);
        out[i] += voice_amp(samp, m, i);
    }

    vs->s1 = (s1 >= -12.0f && s1 <= 12.0f) ? s1 : 0.0f;
    vs->s2 = (s2 >= -12.0f && s2 <= 12.0f) ? s2 : 0.0f;
    vs->s3 = (s3 >= -12.0f && s3 <= 12.0f) ? s3 : 0.0f;
}

#include "ul_surge_pack.h"

static const preset_t SURGE_PRESETS[] = {
    { "INIT",      { SG_CLAS,  0,   0,   0, 120,   0,   0,   0 }, { 0,  64, 127,  40 }, 0, 0, FX(0,  0,  0,  0), PAT(0) },
    { "SX REESE",  { SG_CLAS, 44,  68,  96,  62,  34,  48,   0 }, { 4,  88, 120,  52 }, 18, 1, FX(0, 18, 30,  0), PAT(2) },
    { "MODRN SYNC",{ SG_MODRN,72,  24,  48,  94,  52,  42,   0 }, { 0,  72, 108,  48 }, 24, 0, FX(0,  0,  0,  0), PAT(4) },
    { "WINDW VOX", { SG_WINDW,58,  20,  40, 104,  38,  16,   0 }, {48,  86, 118,  72 }, 12, 0, FX(0, 28, 36,  0), PAT(5) },
    { "ALIAS MTL", { SG_ALIAS,64,  18,  52, 110,  44,  32,   0 }, { 0,  58,  45,  56 }, 16, 0, FX(0,  0,  0,  0), PAT(3) },
    { "FM3 BELLS", { SG_FM3,  84,  28,  32, 118,  12,   8,   0 }, { 0,  82,  24,  78 }, 14, 0, FX(0, 32, 44,  0), PAT(7) },
    { "WT ACID",   { SG_WTBL, 76,  42,  18,  48,  84,  68,   0 }, { 0,  44,  20,  34 }, 46, 1, FX(0,  0,  0,  0), PAT(1) },
    { "CLAS PWM",  { SG_CLAS, 88,  36,  72,  96,  24,  18,   0 }, {28,  82, 116,  68 }, 14, 0, FX(0, 24, 34,  0), PAT(5) },
    { "HYPER SAW", { SG_CLAS, 16,  32, 114, 108,  26,  36,   0 }, { 6,  76, 120,  56 }, 20, 0, FX(0, 20, 38,  0), PAT(4) },
    { "SUB PUNCH", { SG_MODRN,18, 104,  20,  56,  32,  56,   0 }, { 0,  52,  68,  32 }, 22, 1, FX(0,  0,  0,  0), PAT(8) },
    { "FORMT PAD", { SG_WINDW,44,  38,  84,  88,  30,  14,   0 }, {74,  96, 116,  86 }, 16, 0, FX(0, 32, 54,  0), PAT(5) },
    { "CYBER PLK", { SG_ALIAS,42,  48,  36,  92,  48,  44,   0 }, { 0,  62,  24,  42 }, 36, 0, FX(0,  0,  0,  0), PAT(3) },
    { "GLASS KEY", { SG_FM3,  56,  32,  24, 114,  10,  20,   0 }, { 0,  74,  76,  60 }, 12, 0, FX(0,  0,  0,  0), PAT(6) },
    { "DARK DRFT", { SG_WTBL, 32,  58,  78,  58,  40,  40,   0 }, {48,  90, 114,  82 }, 18, 0, FX(0, 24, 48,  0), PAT(5) },
    { "WARP LEAD", { SG_MODRN,92,  44,  64, 102,  58,  52,  16 }, { 0,  72, 114,  42 }, 22, 0, FX(0, 28, 32,  0), PAT(4) },
    { "VOWL CHRD", { SG_WINDW,68,  36,  76,  98,  46,  32,  18 }, {12,  82, 112,  64 }, 16, 0, FX(0, 30, 40,  0), PAT(6) },
    { "BAND SWP",  { SG_CLAS, 52,  48,  82,  64,  68,  44,  28 }, {12,  78, 104,  58 }, 18, 0, FX(0,  0,  0,  0), PAT(3) },
    { "FM3 BRASS", { SG_FM3,  68,  44,  48,  90,  22,  28,   0 }, {14,  68, 108,  46 }, 28, 0, FX(0,  0,  0,  0), PAT(4) },
    { "METL PLK",  { SG_ALIAS,88,  38,  28, 104,  56,  52,  14 }, { 0,  64,  28,  44 }, 22, 0, FX(0,  0,  0,  0), PAT(3) },
    { "HOOVR WT",  { SG_WTBL, 98,  64, 118, 100,  38,  46,   0 }, {18,  80, 112,  62 }, 20, 0, FX(0, 22, 34,  0), PAT(4) },
    { "HIGH STAB", { SG_MODRN,60,  46,  92,  48,  36,  48,  52 }, { 0,  64,  32,  36 }, 14, 0, FX(0, 26, 36,  0), PAT(6) },
    { "TALK BASS", { SG_WINDW,86,  78,  28,  62,  66,  62,   0 }, { 0,  62,  84,  36 }, 34, 1, FX(0,  0,  0,  0), PAT(2) },
    { "GLITCH FX", { SG_ALIAS,108, 48,  86,  72,  76,  74,  28 }, { 4,  68,  84,  72 }, 18, 0, FX(0, 38, 48,  0), PAT(13) },
    { "AIR CHOIR", { SG_WTBL, 48,  40, 108, 102,  20,  24,  12 }, {42,  92, 118,  88 }, 12, 0, FX(0, 28, 56,  0), PAT(5) },
    { "SX TAPRTR", { SG_CLAS, 56,  36,  92, 108,  38,  34,   0 }, { 8,  86, 114,  62 }, 24, 0, FX(0, 22, 32,  0), PAT(5) },
    { "SX CWARP",  { SG_MODRN,74,  48,  64, 112,  36,  44,   0 }, { 4,  78, 108,  46 }, 28, 1, FX(0,  0, 18,  0), PAT(4) },
    { "SX RWARP",  { SG_WINDW,68,  32,  56, 116,  30,  46,   0 }, {10,  92, 118,  70 }, 18, 0, FX(0, 26, 44,  0), PAT(5) },
    { "SX TRIPL",  { SG_WTBL, 64,  52,  84, 114,  28,  42,   0 }, {12,  88, 114,  68 }, 22, 0, FX(0, 28, 48,  0), PAT(5) },
    UL_SURGE_PACK_ENTRIES
};

static const engine_t ENG_SURGE = {
    .name       = "SURGE",
    .page_title = { "SURGE OSC", "FILT / DRV" },
    .edit = {
        { "MODE",  F_ENUM, 0, SG_MODE_N - 1, 0,   N_SG_MODE, 0 },
        { "SHAPE", F_PCT,  0, 127,           36,  0,         0 },
        { "SUB",   F_PCT,  0, 127,           24,  0,         0 },
        { "UNIS",  F_PCT,  0, 127,           32,  0,         0 },
        { "CUT",   F_PCT,  0, 127,           108, 0,         0 },
        { "RES",   F_PCT,  0, 127,           18,  0,         0 },
        { "DRIVE", F_PCT,  0, 127,           12,  0,         0 },
        { "FLT",   F_PCT,  0, 127,           0,   0,         0 },
    },
    .presets  = SURGE_PRESETS,
    .npresets = NELEM(SURGE_PRESETS),
    .knob     = { P_E1, P_E3, P_E4, P_E5 },
    .poly     = 16u,
    .keep     = 0u,
    .note_on  = sg_note_on,
    .render   = sg_render,
};

#endif /* UNLEASHED_ENG_SURGE_C */
