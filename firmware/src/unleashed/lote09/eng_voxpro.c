/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Engine #52 VOX PRO (FOF) — Lote C (v0.27):
 *   Extended Formant & FOF (Fonction d'Onde Formantique) Vocal Tract Synthesizer
 *   7 Distinct Vocal Tracts (SOPRAN, ALTO, TENOR, BASS, CHILD, ROBOT, CYBRG),
 *   5-Formant Continuous Vowel Morphing, Diphthong Attack Glide, Nasal Antiresonance,
 *   Consonant/Plosive Onset, Subharmonic Throat Growl & Ensemble Choir. */
#ifndef UNLEASHED_ENG_VOXPRO_C
#define UNLEASHED_ENG_VOXPRO_C

#define VXP_POLY 12u
enum { VXT_SOPR = 0, VXT_ALTO, VXT_TENR, VXT_BASS, VXT_CHLD, VXT_ROBT, VXT_CYBG, VXT_N };
static const char *const N_VXP_TRACT[VXT_N] = {
    "SOPRAN", "ALTO", "TENOR", "BASS", "CHILD", "ROBOT", "CYBRG"
};

/* 8 cardinal/color vowel targets: F1..F5 center freqs (Hz) & relative Q */
static const uint16_t VXP_F[8][5] = {
    { 730, 1090, 2440, 3400, 4400 }, /* 0 AA (Father) */
    { 660, 1720, 2410, 3500, 4500 }, /* 1 AE (Cat)    */
    { 530, 1840, 2480, 3500, 4450 }, /* 2 EH (Bed)    */
    { 270, 2290, 3010, 3700, 4600 }, /* 3 IY (See)    */
    { 570,  840, 2410, 3300, 4200 }, /* 4 OH (More)   */
    { 300,  870, 2240, 3200, 4150 }, /* 5 OO (Moon)   */
    { 640, 1190, 2390, 3400, 4350 }, /* 6 AH (Cup)    */
    { 440, 1020, 2240, 3350, 4250 }, /* 7 ER (Bird)   */
};

/* Per-tract formant frequency scaling Q8 (128 = 0.5x, 256 = 1.0x, 384 = 1.5x) */
static const uint16_t VXP_TRACT_SCL[VXT_N] = { 302u, 276u, 248u, 204u, 338u, 256u, 372u };
static const uint16_t VXP_TRACT_Q[VXT_N]   = { 15450u, 15380u, 15320u, 15280u, 15400u, 15780u, 15920u };

typedef struct {
    int32_t  s1[5], s2[5];       /* 5 parallel formant resonators */
    int32_t  nas_s1, nas_s2;     /* nasal pole resonance */
    int32_t  fof_e1, fof_e2;     /* FOF damped sine envelopes */
    uint32_t fof_p1, fof_p2;     /* FOF carrier phases */
    uint32_t sub_ph, vib_ph;
    int32_t  dip_q12;            /* diphthong attack glide countdown 4096 -> 0 */
    int32_t  cons_env;           /* consonant burst decay envelope */
    uint32_t rng;
} vxp_vst_t;

static vxp_vst_t vxp_vst[NTRK][VXP_POLY] __attribute__((section(".pool")));

static inline uint32_t vxp_rng(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x71D34B9Au;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *s = x;
    return x;
}

static void vxp_note_on(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v);
    if (vi >= VXP_POLY) return;
    vxp_vst_t *st = &vxp_vst[ti][vi];
    uint32_t k;
    for (k = 0; k < 5u; k++) st->s1[k] = st->s2[k] = 0;
    st->nas_s1 = st->nas_s2 = 0;
    st->fof_e1 = st->fof_e2 = 32767;
    st->fof_p1 = st->fof_p2 = 0u;
    st->dip_q12 = t->p[P_E2] ? 4096 : 0;
    st->cons_env = t->p[P_E5] * 256;
    st->rng = (v->age * 1664525u) ^ ((uint32_t)v->note * 2654435761u) ^ 0x55AA1357u;
}

static void vxp_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v);
    if (vi >= VXP_POLY) return;
    vxp_vst_t *st = &vxp_vst[ti][vi];

    int tract = clamp(t->p[P_E0], 0, VXT_N - 1);
    int32_t vow_base = clamp(((m->shape >> 8) + t->p[P_E1]) >> 1, 0, 127);
    int32_t glide_p = clamp(t->p[P_E2], 0, 127);
    int32_t nasal = clamp(t->p[P_E3], 0, 127);
    int32_t fshft = clamp(t->p[P_E4] + ((m->cutoff >> 8) - 64) / 2, 0, 127);
    int32_t cons_p = clamp(t->p[P_E5], 0, 127);
    int32_t growl = clamp(t->p[P_E6], 0, 127);
    int32_t choir = clamp(t->p[P_E7], 0, 127);

    /* Diphthong sweep from initial target toward steady vowel */
    if (st->dip_q12 > 0) {
        int32_t step = 28 + ((127 - glide_p) * 3);
        st->dip_q12 = st->dip_q12 > step ? st->dip_q12 - step : 0;
    }
    int32_t vpos = clamp(vow_base + ((st->dip_q12 * 36) >> 12) - ((glide_p * 18) >> 7), 0, 127);

    /* Interpolate F1..F5 across 8 vowels */
    int32_t v_q8 = (vpos * (7 << 8)) / 127;
    uint32_t idx0 = (uint32_t)clamp(v_q8 >> 8, 0, 6);
    int32_t frac = v_q8 & 255;

    /* Tract scale x Formant Shift multiplier (Q8) */
    uint32_t tract_scl = VXP_TRACT_SCL[tract];
    uint32_t shft_q8 = 150u + ((uint32_t)fshft * 220u) / 127u; /* ~0.58x .. 1.45x */
    uint32_t total_scl = (tract_scl * shft_q8) >> 8;

    int32_t fg[5], fq;
    int32_t f_hz_tab[2] = { 500, 1200 };
    uint32_t k, i;
    fq = (int32_t)VXP_TRACT_Q[tract];
    for (k = 0; k < 5u; k++) {
        int32_t f_hz = ((int32_t)VXP_F[idx0][k] * (256 - frac) + (int32_t)VXP_F[idx0 + 1u][k] * frac) >> 8;
        int32_t scaled_hz = clamp((f_hz * (int32_t)total_scl) >> 8, 80, (int32_t)(FS / 2 - 400));
        if (k < 2u) f_hz_tab[k] = scaled_hz;
        int32_t w_rad = clamp((scaled_hz * 102944) / (int32_t)FS, 400, 13600);
        fg[k] = w_rad;
    }
    /* FOF carrier increments (exact uint64 phase inc for F1 & F2) */
    uint32_t fof_inc1 = (uint32_t)(((uint64_t)(uint32_t)f_hz_tab[0] << 32) / FS);
    uint32_t fof_inc2 = (uint32_t)(((uint64_t)(uint32_t)f_hz_tab[1] << 32) / FS);

    /* Pitch + built-in vocal vibrato from CHOIR */
    uint32_t vib_inc = (uint32_t)(520000 + choir * 2500);
    int32_t det1 = 2 + ((choir * 28) >> 7);

    for (i = 0; i < n; i++) {
        st->vib_ph += vib_inc;
        int32_t vsin = SINE[st->vib_ph >> 22];
        int32_t vmod_d = (vsin * choir) >> 12; /* subtle pitch vibrato */
        uint32_t inc = (uint32_t)clamp((int32_t)m->inc + ((int32_t)(m->inc >> 8) * vmod_d >> 6), 1024, 1 << 30);

        uint32_t prev_ph = v->ph[0];
        v->ph[0] += inc;
        v->ph[1] += inc + (uint32_t)((int32_t)(inc >> 11) * det1);
        v->ph[2] += inc - (uint32_t)((int32_t)(inc >> 11) * det1);
        st->sub_ph += (inc >> 1);

        /* Retrigger FOF wavelets synchronously with fundamental pitch cycle */
        if (v->ph[0] < prev_ph) {
            st->fof_e1 = 32767;
            st->fof_e2 = 32767;
            st->fof_p1 = 0u;
            st->fof_p2 = 0u;
        }
        st->fof_p1 += fof_inc1;
        st->fof_p2 += fof_inc2;
        st->fof_e1 = (st->fof_e1 * 16180) >> 14;
        st->fof_e2 = (st->fof_e2 * 15950) >> 14;

        /* Glottal LF-inspired source (primary + detuned choir pair) */
        int32_t p0 = (int32_t)(v->ph[0] >> 20);
        int32_t glot = (p0 < 1600) ? (SINE[(p0 * 1024) / 1600] >> 1) : -12000;
        if (choir > 0) {
            int32_t p1 = (int32_t)(v->ph[1] >> 20);
            int32_t p2 = (int32_t)(v->ph[2] >> 20);
            int32_t g1 = (p1 < 1600) ? (SINE[(p1 * 1024) / 1600] >> 1) : -12000;
            int32_t g2 = (p2 < 1600) ? (SINE[(p2 * 1024) / 1600] >> 1) : -12000;
            glot = ((glot * (256 - choir)) + ((g1 + g2) >> 1) * choir) >> 8;
        }
        /* Subharmonic vocal-fry growl */
        if (growl > 0) {
            int32_t sub = (st->sub_ph >> 31) ? 16000 : -16000;
            glot += (sub * growl) >> 8;
        }
        /* Consonant/plosive + breath aspiration noise */
        int32_t nz = (int32_t)(vxp_rng(&st->rng) & 0xFFFFu) - 32768;
        if (st->cons_env > 0) {
            st->cons_env = (st->cons_env * 16240) >> 14;
            glot += (nz * st->cons_env) >> 14;
        }
        if (cons_p > 16)
            glot += (nz * (cons_p - 16)) >> 11;

        /* Parallel 5-formant vocal tract SVF bank */
        int32_t form_sum = 0;
        static const int32_t F_WT[5] = { 10, 7, 5, 3, 2 };
        for (k = 0; k < 5u; k++) {
            int32_t s1 = st->s1[k] + ((((glot >> 2) - st->s2[k]) * fg[k]) >> 14);
            int32_t s2 = st->s2[k] + ((s1 * fg[k]) >> 14);
            st->s1[k] = clamp((s1 * fq) >> 14, -32000, 32000);
            st->s2[k] = clamp((s2 * fq) >> 14, -32000, 32000);
            form_sum += (st->s1[k] * F_WT[k]) >> 3;
        }

        /* Add pure FOF wavelets for F1 + F2 clarity */
        int32_t fof1 = (SINE[st->fof_p1 >> 22] * st->fof_e1) >> 16;
        int32_t fof2 = (SINE[st->fof_p2 >> 22] * st->fof_e2) >> 17;
        int32_t out_v = form_sum + ((fof1 + fof2) >> 1);

        /* Nasal pole around ~280 Hz + antiresonant hollow dip */
        if (nasal > 0) {
            int32_t ns1 = st->nas_s1 + ((((glot >> 2) - st->nas_s2) * 1650) >> 14);
            int32_t ns2 = st->nas_s2 + ((ns1 * 1650) >> 14);
            st->nas_s1 = clamp((ns1 * 15600) >> 14, -32000, 32000);
            st->nas_s2 = clamp((ns2 * 15600) >> 14, -32000, 32000);
            out_v += (st->nas_s1 * nasal) >> 7;
        }
        out_v = softclip((out_v * 3) >> 1);
        out[i] += voice_amp(out_v, m, i);
    }
}

static const preset_t VOXPRO_PRESETS[] = {
    /* TRACT, VOWEL, GLIDE, NASAL, FSHFT, CONS, GROWL, CHOIR | {A D S R}, fenv, mono, FX */
    {"INIT",      {VXT_ALTO,  16, 12, 18, 64, 16,  0, 32}, {12, 82, 114, 48}, 18, 0, FX(0,  0,  0,  0), PAT(5)},
    {"SOPR ARIA", {VXT_SOPR,  28, 36, 12, 72, 12,  0, 48}, {24, 88, 120, 62}, 22, 0, FX(0, 22, 24, 62), PAT(5)},
    {"CATHDRAL",  {VXT_ALTO,  76, 18, 28, 60, 18,  8, 96}, {44, 96, 122, 78}, 16, 0, FX(0, 34, 30, 74), PAT(5)},
    {"GREGO BAS", {VXT_BASS,  88,  8, 36, 48, 22, 34, 64}, {36, 94, 118, 68}, 14, 0, FX(0, 18, 22, 68), PAT(5)},
    {"BOY CHOIR", {VXT_CHLD,  48, 24, 16, 80, 14,  0, 88}, {20, 86, 118, 58}, 20, 0, FX(0, 26, 20, 66), PAT(5)},
    {"ALTO SOUL", {VXT_ALTO,   8, 44, 24, 62, 28, 10, 42}, {16, 80, 112, 46}, 24, 0, FX(0, 16, 18, 44), PAT(4)},
    {"THRT TUVA", {VXT_BASS, 118, 20, 68, 56, 36, 96, 22}, {22, 88, 122, 48}, 18, 1, FX(6, 12, 26, 56), PAT(5)},
    {"MONGOL OT", {VXT_TENR,  54, 14, 86, 76, 24, 78, 18}, {26, 90, 120, 52}, 20, 1, FX(4, 14, 28, 58), PAT(4)},
    {"ROBOT KRF", {VXT_ROBT,  38,  0, 42, 66, 32, 46, 12}, { 0, 74, 116, 24}, 26, 0, FX(4, 18, 24, 36), PAT(13)},
    {"CYBORG LD", {VXT_CYBG,  52, 68, 54, 84, 48, 64, 36}, { 4, 78, 114, 32}, 32, 1, FX(8, 20, 28, 42), PAT(4)},
    {"TALKBOX 2", {VXT_TENR,  62, 92, 30, 70, 56, 40, 16}, { 6, 72, 108, 30}, 36, 1, FX(10, 12, 16, 28), PAT(1)},
    {"VOWL BASS", {VXT_BASS,  96, 52, 44, 40, 24, 72, 20}, { 0, 68,  98, 26}, 34, 1, FX(12,  8, 10, 20), PAT(1)},
    {"WHISP GHO", {VXT_SOPR,  68, 28, 10, 78, 108, 0, 72}, {48, 96, 110, 82}, 16, 0, FX(0, 28, 38, 72), PAT(5)},
    {"DIPHTH YA", {VXT_ALTO,  12, 112, 20, 68, 44, 4, 46}, { 8, 82, 116, 44}, 28, 0, FX(0, 20, 24, 48), PAT(3)},
    {"PLOSV PK",  {VXT_TENR,  32, 74, 26, 66, 98, 12, 28}, { 0, 54,  48, 26}, 26, 0, FX(0, 14, 26, 36), PAT(6)},
    {"AMEN PAD",  {VXT_SOPR,  92, 40, 22, 64, 16,  0, 108},{52, 98, 124, 84}, 14, 0, FX(0, 38, 32, 78), PAT(5)},
    {"GOSPEL CH", {VXT_ALTO,   4, 32, 30, 68, 22,  8, 98}, {18, 88, 120, 54}, 20, 0, FX(0, 32, 22, 58), PAT(5)},
    {"BULGAR TR", {VXT_SOPR,  40, 18, 74, 82, 34, 14, 54}, {10, 84, 122, 42}, 22, 0, FX(0, 18, 20, 52), PAT(4)},
    {"DARK MONK", {VXT_BASS, 104, 12, 52, 36, 20, 88, 84}, {46, 96, 120, 76}, 12, 0, FX(6, 24, 26, 70), PAT(5)},
    {"ANGEL HLO", {VXT_CHLD,  58, 26,  8, 90, 18,  0, 114},{40, 94, 122, 80}, 16, 0, FX(0, 34, 36, 76), PAT(5)},
    {"ALIEN OPR", {VXT_CYBG,  72, 84, 62, 96, 26, 38, 76}, {24, 86, 112, 64}, 28, 0, FX(0, 30, 40, 68), PAT(5)},
    {"BRSS VOX",  {VXT_TENR,  24, 22, 48, 58, 40, 44, 52}, {10, 78, 108, 40}, 30, 0, FX(8, 22, 18, 44), PAT(6)},
    {"VOCODROID", {VXT_ROBT,  80, 38, 66, 74, 72, 56, 30}, { 2, 70, 116, 28}, 24, 0, FX(6, 20, 26, 42), PAT(13)},
    {"SOLO TENR", {VXT_TENR,  10, 34, 24, 64, 20,  6, 38}, {18, 84, 118, 46}, 20, 1, FX(0, 16, 20, 50), PAT(4)},
    {"UL VXPDUO", {VXT_SOPR,  44, 28, 22, 72, 18,  8, 88}, {28, 90, 120, 64}, 22, 0, FX(0, 32, 28, 68), PAT(5)},
    {"UL FRMNTP", {VXT_ALTO,  16, 68, 30, 66, 26, 18, 96}, {32, 92, 122, 70}, 20, 0, FX(0, 30, 34, 72), PAT(5)},
};

static const engine_t ENG_VOXPRO = {
    .name = "VOX PRO",
    .page_title = {"FORMANT", "VOCAL PRO"},
    .edit = {
        {"TRACT", F_ENUM, 0, VXT_N - 1, VXT_ALTO, N_VXP_TRACT, 0},
        {"VOWEL", F_PCT,  0, 127, 16, 0, 0},
        {"GLIDE", F_PCT,  0, 127, 12, 0, 0},
        {"NASAL", F_PCT,  0, 127, 18, 0, 0},
        {"FSHFT", F_PCT,  0, 127, 64, 0, 0},
        {"CONS",  F_PCT,  0, 127, 16, 0, 0},
        {"GROWL", F_PCT,  0, 127,  0, 0, 0},
        {"CHOIR", F_PCT,  0, 127, 32, 0, 0},
    },
    .presets = VOXPRO_PRESETS,
    .npresets = NELEM(VOXPRO_PRESETS),
    .knob = {P_E1, P_E4, P_E2, P_E7},
    .poly = VXP_POLY,
    .keep = 0,
    .note_on = vxp_note_on,
    .render = vxp_render,
    .mem = 0u,
};

#endif /* UNLEASHED_ENG_VOXPRO_C */
