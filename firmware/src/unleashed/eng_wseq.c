/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Clipper), Optimist contributors */
/* WSEQ: wave sequencing (Wavestation-style, Clipper 1.1 via Optimist).
 * EDIT 1 (SEQUENCE): SEQ, RATE, XFADE, LOOP   EDIT 2 (TONE): START, PITCH, CUT, RES */
#define WSEQ_NSEQ 16u
#define WSEQ_MAXST 16u
enum { FXW_SINE, FXW_TRI, FXW_SAW, FXW_SQR, FXW_HALF, FXW_ABS, FXW_QUART, FXW_PULSE, FXW_SIN8, FXW_NOISE };

AINL int32_t wseq_wave(uint32_t w, uint32_t ph, uint32_t inc, uint32_t *rnd)
{
    int32_t s;
    switch (w) {
    case FXW_TRI:
        return ul_osc_tri_blamp(ph - 0x40000000u, inc);
    case FXW_SAW:
        return osc_saw(ph, inc);
    case FXW_SQR:
        return osc_pulse(ph, inc, 0x80000000u);
    case FXW_PULSE:
        return osc_pulse(ph, inc, 0x40000000u);
    case FXW_HALF:
        s = osc_sine(ph);
        return (((s > 0 ? s : 0) - 10430) * 24010) >> 14;
    case FXW_ABS:
        return ((osc_sine(ph >> 1) - 20860) * 25736) >> 14;
    case FXW_QUART:
        s = ph < 0x40000000u ? osc_sine(ph << 1) : 0;
        return ((s - 5215) * 19484) >> 14;
    case FXW_SIN8: {
        int32_t q = osc_sine(ph) >> 12;
        q = clamp(q, -8, 7);
        return (2 * q + 1) * 32767 / 15;
    }
    case FXW_NOISE:
        *rnd = *rnd * 1664525u + 1013904223u;
        return (int32_t)(*rnd >> 16) - 32768;
    default:
        return osc_sine(ph);
    }
}

AINL uint32_t wseq_inc(int32_t pitch16, const vmod_t *m)
{
    return fine_inc(pitch_inc((uint32_t)clamp(pitch16, 0, 2047)), m->fine);
}

typedef struct {
    uint8_t wave;
    int8_t semi;
    uint8_t lvl;
} wseq_step_t;

typedef struct {
    uint8_t n;
    wseq_step_t st[WSEQ_MAXST];
} wseq_seq_t;

#define S_(w, p, l) {FXW_##w, p, l}
static const wseq_seq_t WSEQ_SEQ[WSEQ_NSEQ] = {
    {8, {S_(SAW, 0, 15), S_(SQR, 12, 12), S_(PULSE, 7, 13), S_(TRI, 0, 11), S_(SAW, 12, 14), S_(SQR, 0, 12), S_(PULSE, 19, 11), S_(TRI, 7, 12)}},
    {8, {S_(SAW, 0, 15), S_(SAW, 0, 6), S_(SQR, 0, 12), S_(SAW, 0, 6), S_(PULSE, 0, 14), S_(SAW, 0, 6), S_(SQR, 0, 12), S_(HALF, 0, 9)}},
    {6, {S_(SINE, 0, 14), S_(TRI, 0, 14), S_(ABS, 0, 13), S_(PULSE, 0, 12), S_(SQR, 0, 12), S_(SAW, 0, 12)}},
    {4, {S_(TRI, 0, 15), S_(TRI, 7, 13), S_(SINE, 12, 13), S_(TRI, 19, 11)}},
    {8, {S_(SAW, 0, 15), S_(SAW, 3, 13), S_(SAW, 7, 13), S_(SAW, 10, 12), S_(SAW, 12, 14), S_(SAW, 10, 12), S_(SAW, 7, 13), S_(SAW, 3, 13)}},
    {8, {S_(SQR, 0, 15), S_(SQR, 4, 13), S_(SQR, 7, 13), S_(SQR, 11, 12), S_(SQR, 12, 14), S_(SQR, 11, 12), S_(SQR, 7, 13), S_(SQR, 4, 13)}},
    {6, {S_(PULSE, 0, 15), S_(PULSE, 12, 12), S_(SQR, 0, 14), S_(PULSE, 12, 12), S_(PULSE, 24, 10), S_(SQR, 12, 12)}},
    {8, {S_(SAW, 0, 15), S_(SAW, 0, 0), S_(SAW, 0, 15), S_(SAW, 0, 0), S_(SAW, 0, 15), S_(SAW, 0, 15), S_(SAW, 0, 0), S_(SAW, 0, 12)}},
    {4, {S_(SINE, 0, 15), S_(HALF, 12, 12), S_(ABS, 19, 10), S_(SINE, 24, 9)}},
    {8, {S_(SIN8, 0, 15), S_(SQR, 12, 11), S_(SIN8, 7, 13), S_(SQR, 5, 11), S_(SIN8, 0, 14), S_(SQR, 12, 11), S_(SIN8, 3, 13), S_(SQR, 7, 11)}},
    {4, {S_(SINE, 0, 15), S_(ABS, 0, 14), S_(HALF, 0, 14), S_(TRI, 0, 14)}},
    {6, {S_(QUART, 0, 15), S_(HALF, 0, 13), S_(ABS, 12, 12), S_(QUART, 7, 13), S_(HALF, 5, 12), S_(ABS, 0, 13)}},
    {8, {S_(SAW, 0, 15), S_(NOISE, 0, 5), S_(SQR, 0, 13), S_(NOISE, 0, 7), S_(SAW, 0, 15), S_(NOISE, 0, 4), S_(SQR, 0, 13), S_(NOISE, 0, 8)}},
    {4, {S_(SQR, 0, 15), S_(SQR, -12, 14), S_(SQR, 0, 13), S_(SQR, -5, 13)}},
    {8, {S_(SAW, 0, 14), S_(SAW, 2, 13), S_(SAW, 3, 13), S_(SAW, 5, 13), S_(SAW, 7, 14), S_(SAW, 9, 13), S_(SAW, 10, 13), S_(SAW, 12, 14)}},
    {4, {S_(TRI, 0, 15), S_(PULSE, 7, 12), S_(SAW, 12, 13), S_(PULSE, 7, 12)}},
};
#undef S_

static const char *const N_WSEQ[WSEQ_NSEQ] = {
    "STEPS", "RHYTHM", "SWEEP", "FIFTHS", "MINOR", "MAJOR", "OCTAVE", "GATE",
    "BELLS", "8BIT",   "MORPH", "VOX",    "NOISY", "DUB",   "DORIAN", "PING"
};
static const char *const N_WSEQ_RATE[] = {"1/32", "16T", "1/16", "8T", "1/8", "1/4", "1/2", "BAR", 0};
/* Step duration in 1/24ths of a quarter note: 1/32, 16T, 1/16, 8T, 1/8, 1/4, 1/2, BAR */
static const uint8_t WSEQ_Q24[8] = {3, 4, 6, 8, 12, 24, 48, 96};
static const char *const N_WSEQ_LOOP[] = {"FWD", "BACK", "PING", "ONCE"};
enum { WL_FWD, WL_BACK, WL_PING, WL_ONCE };
#define WSEQ_STOP 0x100

static int32_t wseq_next(int32_t k, int32_t n, uint32_t lp, int32_t *dir)
{
    switch (lp) {
    case WL_BACK:
        return k ? k - 1 : n - 1;
    case WL_PING:
        if (n < 2)
            return 0;
        if (k + *dir < 0 || k + *dir >= n)
            *dir = -*dir;
        return k + *dir;
    case WL_ONCE:
        return k + 1 < n ? k + 1 : k;
    default:
        return k + 1 < n ? k + 1 : 0;
    }
}

static void wseq_note_on(track_t *t, voice_t *v)
{
    const wseq_seq_t *q = &WSEQ_SEQ[(uint32_t)clamp(t->p[P_E0], 0, (int32_t)WSEQ_NSEQ - 1)];
    v->ph[0] = v->ph[1] = 0;
    v->ph[2] = 0;
    v->s[2] = clamp(t->p[P_E4], 0, 127) * q->n / 128;
    v->s[3] = 1;
    v->s[5] = q->st[v->s[2]].lvl * 2184;
    if (!v->env && !v->env_out)
        v->s[0] = v->s[1] = 0;
    if (!v->s[4])
        v->s[4] = (int32_t)(0x2545F491u ^ ((uint32_t)v->note * 2654435761u));
}

static void wseq_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const wseq_seq_t *q = &WSEQ_SEQ[(uint32_t)clamp(p[P_E0], 0, (int32_t)WSEQ_NSEQ - 1)];
    uint32_t lp = (uint32_t)clamp(p[P_E3], 0, 3), i, rate = (uint32_t)clamp(p[P_E1], 0, 127) * 8u / 128u;
    uint32_t len = (uint32_t)(((uint64_t)beat_samples() * WSEQ_Q24[rate]) / 24u);
    uint32_t xf, xinv = 0, pos = v->ph[2], into;
    int32_t k = v->s[2], dir = v->s[3] & 0x80 ? -1 : 1, stopped = (v->s[3] & WSEQ_STOP) != 0;
    int32_t pscale = clamp(p[P_E5], 0, 127), ic1 = v->s[0], ic2 = v->s[1], nk, gs = v->s[5];
    uint32_t pa = v->ph[0], pb = v->ph[1], ia, ib, rnd = (uint32_t)v->s[4];
    tsvf_t flt;
    if (len < 64u)
        len = 64u;
    xf = len * (uint32_t)clamp(p[P_E2], 0, 127) / 128u;
    if (xf)
        xinv = (256u << 16) / xf;
    into = len - xf;
    if (k >= q->n || k < 0)
        k = 0;
    {
        int32_t d2 = dir;
        nk = stopped ? k : wseq_next(k, q->n, lp, &d2);
    }
    ia = wseq_inc(m->pitch16 + q->st[k].semi * 16 * pscale / 64, m);
    ib = wseq_inc(m->pitch16 + q->st[nk].semi * 16 * pscale / 64, m);
    tsvf_coef(&flt, (p[P_E6] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 3), p[P_E7]);
    for (i = 0; i < n; i++) {
        int32_t ya = wseq_wave(q->st[k].wave, pa, ia, &rnd), y, x;
        int32_t ga = q->st[k].lvl * 2184;
        if (xf && pos >= into && !stopped) {
            int32_t f = (int32_t)(((pos - into) * xinv) >> 16), gb = q->st[nk].lvl * 2184;
            int32_t yb = wseq_wave(q->st[nk].wave, pb, ib, &rnd);
            f = f > 256 ? 256 : f;
            y = ((ya * ((gs * (256 - f)) >> 8)) >> 15) + ((yb * ((gb * f) >> 8)) >> 15);
            pb += ib;
        } else {
            gs += (ga - gs) >> 5;
            y = (ya * gs) >> 15;
        }
        pa += ia;
        if (++pos >= len) {
            pos = 0;
            if (!stopped) {
                int32_t d2 = dir, k2 = wseq_next(k, q->n, lp, &d2);
                if (lp == WL_ONCE && k2 == k) {
                    stopped = 1;
                } else {
                    dir = d2;
                    k = k2;
                    if (xf) {
                        pa = pb;
                        gs = q->st[k].lvl * 2184;
                    }
                    pb = 0;
                    ia = ib;
                    {
                        int32_t d3 = dir;
                        nk = wseq_next(k, q->n, lp, &d3);
                    }
                    ib = wseq_inc(m->pitch16 + q->st[nk].semi * 16 * pscale / 64, m);
                }
            }
        }
        x = tsvf_lp(&flt, y * 3 >> 2, &ic1, &ic2);
        if (x > 16000 || x < -16000)
            x = soft_knee(x, 16000);
        out[i] += VOICE_OUT(x << 1, amp_at(m, i), 1);
    }
    v->ph[0] = pa;
    v->ph[1] = pb;
    v->ph[2] = pos;
    v->s[0] = ic1;
    v->s[1] = ic2;
    v->s[2] = k;
    v->s[3] = (dir < 0 ? 0x80 : 0x01) | (stopped ? WSEQ_STOP : 0);
    v->s[4] = (int32_t)rnd;
    v->s[5] = gs;
}

static const preset_t WSEQ_PRESETS[] = {
    /* {SEQ, RATE, XFADE, LOOP, START, PITCH, CUT, RES}, {A D S R}, fenv, mono */
    {"WAVE STEPS",  { 0,  40,  20, WL_FWD,  0, 64, 110, 10}, { 0,  90, 110,  50},  0, 0, FX( 0, 20, 30, 40), PAT(5)},
    {"RHYTHM SEQ",  { 1,  40,  10, WL_FWD,  0, 64, 104, 20}, { 0,  90, 120,  40},  0, 0, FX( 0, 10, 30, 30), PAT(5)},
    {"SWEEP PAD",   { 2, 110, 127, WL_PING, 0, 64, 100, 10}, {80, 100, 120, 100},  0, 0, FX( 0, 50, 20, 70), PAT(5)},
    {"FIFTH STAB",  { 3,  40,   0, WL_FWD,  0, 64, 112, 10}, { 0,  80, 100,  40},  0, 0, FX( 0, 20, 30, 40), PAT(6)},
    {"MINOR SEQ",   { 4,  40,   0, WL_FWD,  0, 64, 100, 30}, { 0,  90, 110,  40}, 10, 1, FX( 0, 10, 40, 30), PAT(5)},
    {"MAJOR SEQ",   { 5,  40,   0, WL_FWD,  0, 64, 104, 20}, { 0,  90, 110,  40},  0, 0, FX( 0, 20, 40, 40), PAT(5)},
    {"OCTAVE BASS", { 6,  40,   0, WL_FWD,  0, 64,  84, 30}, { 0,  80, 110,  20}, 10, 1, FX(10,  0,  0, 10), PAT(8)},
    {"TRANCE GATE", { 7,  40,   8, WL_FWD,  0, 64, 110, 10}, {20,  90, 120,  60},  0, 0, FX( 0, 30, 30, 50), PAT(5)},
    {"BELL STEPS",  { 8,  40,  20, WL_FWD,  0, 64, 120,  0}, { 0,  90,  90,  70},  0, 0, FX( 0, 10, 40, 60), PAT(7)},
    {"8BIT SEQ",    { 9,  24,   0, WL_FWD,  0, 64, 127,  0}, { 0,  80, 110,  30},  0, 1, FX( 0,  0, 30, 20), PAT(13)},
    {"MORPH PAD",   {10, 127, 127, WL_PING, 0, 64,  96, 10}, {90, 100, 120, 110},  0, 0, FX( 0, 50, 20, 80), PAT(5)},
    {"VOX STEPS",   {11,  56,  60, WL_FWD,  0, 64, 104, 20}, {10,  90, 110,  60},  0, 0, FX( 0, 30, 30, 60), PAT(5)},
    {"NOISY SEQ",   {12,  40,   0, WL_FWD,  0, 64, 110, 10}, { 0,  80, 110,  30},  0, 0, FX( 0,  0, 30, 30), PAT(5)},
    {"DUB STEPS",   {13,  56,  30, WL_FWD,  0, 64,  90, 40}, { 0,  80, 110,  30}, 10, 1, FX(10,  0, 40, 30), PAT(2)},
    {"DORIAN RUN",  {14,  24,   0, WL_PING, 0, 64, 108, 10}, { 0,  80, 110,  30},  0, 1, FX( 0, 10, 40, 30), PAT(4)},
    {"PING PONG",   {15,  40,  30, WL_PING, 0, 64, 110, 10}, { 0,  90, 110,  50},  0, 0, FX( 0, 20, 40, 50), PAT(5)},
#ifdef STALLION_BANK_WSEQ
    STALLION_BANK_WSEQ
#endif
};

static const engine_t ENG_WSEQ = {
    .name = "WSEQ",
    .page_title = {"SEQUENCE", "TONE"},
    .edit = {
        PN("SEQ",   F_ENUM,   0, WSEQ_NSEQ - 1, 0, N_WSEQ),
        PN("RATE",  F_INT,    0, 127,          40, N_WSEQ_RATE),
        PU("XFADE", F_PCT,    0, 127,          20, 0),
        PN("LOOP",  F_ENUM,   0, 3,             0, N_WSEQ_LOOP),
        PU("START", F_INT,    0, 127,           0, 0),
        PU("PITCH", F_PCT,    0, 127,          64, 0),
        PU("CUT",   F_CUTOFF, 0, 127,         110, 0),
        PU("RES",   F_PCT,    0, 127,          10, 0),
    },
    .presets = WSEQ_PRESETS,
    .npresets = NELEM(WSEQ_PRESETS),
    .knob = {P_E0, P_E1, P_E2, P_E6},
    .keep = 0x03,
    .note_on = wseq_note_on,
    .render = wseq_render,
};
