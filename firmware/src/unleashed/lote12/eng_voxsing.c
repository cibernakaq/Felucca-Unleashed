/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Engine #54 VOX SING — Bilingual Text-to-Singing Formant & FOF Polyphonic Engine
 * Supports <= 60 char phrases from /data/text/*.txt, on-screen QWERTY editor, or .u1p presets. */
#ifndef UNLEASHED_ENG_VOXSING_C
#define UNLEASHED_ENG_VOXSING_C

#include "ul_sing_g2p.c"

static const char *const N_SING_LANG[SING_LANG_N] = {"ESPA", "ENGL"};
static const char *const N_SING_ADV[SING_ADV_N]   = {"SYLL", "WORD", "PHON", "AUTO"};

/* Vowel formant targets F1..F5 (Hz) matching SV_AA..SV_ER */
static const uint16_t SING_VF[SV_N][5] = {
    { 730, 1090, 2440, 3400, 4400 }, /* SV_AA */
    { 660, 1720, 2410, 3500, 4500 }, /* SV_AE */
    { 530, 1840, 2480, 3500, 4450 }, /* SV_EH */
    { 270, 2290, 3010, 3700, 4600 }, /* SV_IY */
    { 570,  840, 2410, 3300, 4200 }, /* SV_OH */
    { 300,  870, 2240, 3200, 4150 }, /* SV_OO */
    { 640, 1190, 2390, 3400, 4350 }, /* SV_AH */
    { 440, 1020, 1680, 3350, 4250 }, /* SV_ER (lowered F3) */
};

typedef struct {
    int32_t  s1[5], s2[5];
    int32_t  nas_s1, nas_s2;
    int32_t  fric_lp, fric_bp, fric_z;
    int32_t  fof_e1, fof_e2;
    uint32_t fof_p1, fof_p2;
    uint32_t sub_ph, vib_ph;
    int32_t  coart_q12;   /* 4096 -> 0 onset/diphthong transition */
    int32_t  cons_env;    /* onset consonant burst envelope */
    uint32_t smp_age;     /* samples elapsed since note-on */
    uint32_t auto_smp;    /* per-voice counter for WORD/AUTO advancement */
    uint8_t  unit_idx;
    uint8_t  coda_fired;
    uint32_t rng;
} sing_vst_t;

static sing_vst_t sing_vst[NTRK][UL_SING_POLY] __attribute__((section(".pool")));

static inline uint32_t sing_rng(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x5A17C0D3u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *s = x;
    return x;
}

static uint8_t sing_pick_next_unit(uint32_t ti, uint32_t adv, int32_t *c_win_override)
{
    ul_sing_ensure_default(ti);
    const ul_sing_cfg_t *cfg = &ul_sing_cfg[ti];
    ul_sing_rt_t *rt = &ul_sing_rt[ti];
    uint32_t cnt = cfg->unit_cnt ? cfg->unit_cnt : 1u;

    /* Simultaneous chord synchronization (~25 ms): chords sing the same syllable together */
    if (rt->chord_win > 0u) {
        if (c_win_override) *c_win_override = 1;
        return (uint8_t)(rt->chord_unit % cnt);
    }

    uint8_t chosen = (uint8_t)(rt->cursor % cnt);
    if (adv == SING_ADV_WORD) {
        /* Advance cursor to start of next word for the subsequent trigger */
        uint32_t ncur = (chosen + 1u) % cnt, guard = 0u;
        while (guard++ < cnt && !(cfg->units[ncur].coda_flags & 32u))
            ncur = (ncur + 1u) % cnt;
        rt->cursor = (uint8_t)ncur;
    } else {
        rt->cursor = (uint8_t)((chosen + 1u) % cnt);
    }
    rt->chord_unit = chosen;
    rt->chord_win = 1100u; /* ~25 ms @ 44.1 kHz */
    rt->last_unit = chosen;
    return chosen;
}

static void sing_load_unit_voice(sing_vst_t *st, const ul_sing_unit_t *u, int32_t breath_p)
{
    uint8_t onset = u->onset;
    st->coart_q12 = 4096;
    if (onset == SC_NONE) st->cons_env = (breath_p * 64);
    else if (onset >= SC_F && onset <= SC_H) st->cons_env = 16000 + breath_p * 140; /* fricatives */
    else if (onset >= SC_P && onset <= SC_K) st->cons_env = 22000 + breath_p * 120; /* plosives */
    else if (onset >= SC_B && onset <= SC_G) st->cons_env = 14000 + breath_p * 90;  /* voiced stops */
    else st->cons_env = 8000 + breath_p * 70;                                        /* nasals/liquids */
}

static void sing_note_on(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v);
    if (vi >= UL_SING_POLY) return;
    sing_vst_t *st = &sing_vst[ti][vi];
    uint32_t k;

    /* Sync knob language / mode edits before choosing syllable */
    ul_sing_cfg_t *cfg = &ul_sing_cfg[ti];
    uint8_t kl = (uint8_t)(clamp(t->p[P_E2], 0, SING_LANG_N - 1));
    if (cfg->text[0] && cfg->lang != kl) {
        cfg->lang = kl;
        ul_sing_reparse(ti);
    }
    uint8_t adv = (uint8_t)(clamp(t->p[P_E1], 0, SING_ADV_N - 1));
    cfg->adv_mode = adv;
    cfg->speed = (uint8_t)clamp(t->p[P_E3], 0, 127);

    int32_t in_chord = 0;
    uint8_t uidx = sing_pick_next_unit(ti, adv, &in_chord);

    for (k = 0; k < 5u; k++) st->s1[k] = st->s2[k] = 0;
    st->nas_s1 = st->nas_s2 = 0;
    st->fric_lp = st->fric_bp = st->fric_z = 0;
    st->fof_e1 = st->fof_e2 = 32767;
    st->fof_p1 = st->fof_p2 = 0u;
    st->smp_age = 0u;
    st->auto_smp = 0u;
    st->unit_idx = uidx;
    st->coda_fired = 0u;
    st->rng = (v->age * 1664525u) ^ ((uint32_t)v->note * 2654435761u) ^ 0x39A17E21u;
    sing_load_unit_voice(st, &cfg->units[uidx % cfg->unit_cnt], clamp(t->p[P_E5], 0, 127));
    (void)in_chord;
}

static void sing_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v);
    if (vi >= UL_SING_POLY) return;
    sing_vst_t *st = &sing_vst[ti][vi];

    ul_sing_ensure_default(ti);
    ul_sing_cfg_t *cfg = &ul_sing_cfg[ti];
    int tract   = clamp(t->p[P_E0], 0, VXT_N - 1);
    uint8_t adv = (uint8_t)clamp(t->p[P_E1], 0, SING_ADV_N - 1);
    uint8_t kl  = (uint8_t)clamp(t->p[P_E2], 0, SING_LANG_N - 1);
    if (cfg->lang != kl) {
        cfg->lang = kl;
        ul_sing_reparse(ti);
    }
    int32_t spd    = clamp(t->p[P_E3], 0, 127);
    int32_t fshft  = clamp(t->p[P_E4] + ((m->cutoff >> 8) - 64) / 2, 0, 127);
    int32_t breath = clamp(t->p[P_E5], 0, 127);
    int32_t growl  = clamp(t->p[P_E6], 0, 127);
    int32_t choir  = clamp(t->p[P_E7], 0, 127);
    cfg->adv_mode = adv;
    cfg->speed = (uint8_t)spd;

    uint32_t ucnt = cfg->unit_cnt ? cfg->unit_cnt : 1u;
    if (st->unit_idx >= ucnt) st->unit_idx = 0u;

    /* WORD / AUTO intra-note syllable progression while gate stays down */
    st->smp_age += n;
    st->auto_smp += n;
    if (v->gate && (adv == SING_ADV_WORD || adv == SING_ADV_AUTO)) {
        uint32_t step_len = (uint32_t)clamp(26000 - spd * 165, 3600, 28000);
        if (st->auto_smp >= step_len) {
            st->auto_smp = 0u;
            uint32_t nxt = (uint32_t)st->unit_idx + 1u;
            if (adv == SING_ADV_AUTO) {
                st->unit_idx = (uint8_t)(nxt % ucnt);
                if (vi == 0u) ul_sing_rt[ti].last_unit = st->unit_idx;
                sing_load_unit_voice(st, &cfg->units[st->unit_idx], breath);
            } else if (nxt < ucnt && !(cfg->units[nxt].coda_flags & 32u)) {
                /* Still inside the same word */
                st->unit_idx = (uint8_t)nxt;
                if (vi == 0u) ul_sing_rt[ti].last_unit = st->unit_idx;
                sing_load_unit_voice(st, &cfg->units[st->unit_idx], breath);
            }
        }
    }

    const ul_sing_unit_t *ut = &cfg->units[st->unit_idx % ucnt];
    uint8_t coda = (uint8_t)(ut->coda_flags & 31u);

    /* Fire coda consonant puff briefly upon note-off release */
    if (!v->gate && !st->coda_fired && coda != SC_NONE) {
        st->coda_fired = 1u;
        st->cons_env = (coda >= SC_F && coda <= SC_H) ? (12000 + breath * 80) : 10000;
    }

    /* Advance coarticulation ramp 4096 -> 0 across diphthong / consonant-vowel glide */
    int32_t step_q = 45 + (spd * 2);
    if (st->coart_q12 > 0)
        st->coart_q12 = st->coart_q12 > step_q ? st->coart_q12 - step_q : 0;

    uint32_t v_from = ut->v1 % SV_N;
    uint32_t v_to   = (ut->v2 < SV_N) ? ut->v2 : v_from;
    /* Manual vowel bias via modulation matrix SHAPE destination */
    int32_t shp_bias = ((m->shape >> 8) - 64) >> 4;
    int32_t blend_q8 = ((4096 - st->coart_q12) >> 4); /* 0 -> 256 */

    uint32_t tract_scl = VXP_TRACT_SCL[tract];
    uint32_t shft_q8 = 150u + ((uint32_t)fshft * 220u) / 127u;
    uint32_t total_scl = (tract_scl * shft_q8) >> 8;

    int32_t fg[5], fq = (int32_t)VXP_TRACT_Q[tract];
    int32_t f_hz_tab[2] = { 500, 1200 };
    uint32_t k, i;
    for (k = 0; k < 5u; k++) {
        int32_t f0 = (int32_t)SING_VF[v_from][k];
        int32_t f1 = (int32_t)SING_VF[v_to][k];
        int32_t f_hz = ((f0 * (256 - blend_q8) + f1 * blend_q8) >> 8) + shp_bias * 25;
        /* Consonant locus pinch during initial attack (coart_q12 high): labials dip F2, R dips F3 */
        if (st->coart_q12 > 1024 && ut->onset != SC_NONE) {
            int32_t cg = (st->coart_q12 - 1024) >> 4; /* 0..192 */
            if (k == 0u) f_hz = (f_hz * (256 - cg) + 280 * cg) >> 8;
            if (k == 1u && (ut->onset == SC_P || ut->onset == SC_B || ut->onset == SC_M))
                f_hz = (f_hz * (256 - cg) + 750 * cg) >> 8;
            if (k == 2u && ut->onset == SC_R)
                f_hz = (f_hz * (256 - cg) + 1450 * cg) >> 8;
        }
        int32_t scaled_hz = clamp((f_hz * (int32_t)total_scl) >> 8, 80, (int32_t)(FS / 2 - 400));
        if (k < 2u) f_hz_tab[k] = scaled_hz;
        fg[k] = clamp((scaled_hz * 102944) / (int32_t)FS, 400, 13600);
    }

    uint32_t fof_inc1 = (uint32_t)(((uint64_t)(uint32_t)f_hz_tab[0] << 32) / FS);
    uint32_t fof_inc2 = (uint32_t)(((uint64_t)(uint32_t)f_hz_tab[1] << 32) / FS);
    uint32_t vib_inc = (uint32_t)(520000 + choir * 2400);
    int32_t det1 = 2 + ((choir * 26) >> 7);
    int32_t is_nasal = (ut->onset == SC_M || ut->onset == SC_N_CONS) ? (st->coart_q12 >> 5) :
                       ((coda == SC_M || coda == SC_N_CONS) && !v->gate ? 88 : 0);
    uint8_t act_cons = (!v->gate && st->coda_fired && coda) ? coda : ut->onset;
    int32_t c_decay = (act_cons >= SC_F && act_cons <= SC_H) ? (16180 + (127 - spd) * 1) : 15800;

    for (i = 0; i < n; i++) {
        st->vib_ph += vib_inc;
        int32_t vsin = SINE[st->vib_ph >> 22];
        int32_t vmod_d = (vsin * choir) >> 12;
        uint32_t inc = (uint32_t)clamp((int32_t)m->inc + ((int32_t)(m->inc >> 8) * vmod_d >> 6), 1024, 1 << 30);

        uint32_t prev_ph = v->ph[0];
        v->ph[0] += inc;
        v->ph[1] += inc + (uint32_t)((int32_t)(inc >> 11) * det1);
        v->ph[2] += inc - (uint32_t)((int32_t)(inc >> 11) * det1);
        st->sub_ph += (inc >> 1);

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

        /* Glottal source (attenuated during unvoiced plosive/fricative burst, blooming on vowel) */
        int32_t p0 = (int32_t)(v->ph[0] >> 20);
        int32_t glot = (p0 < 1600) ? (SINE[(p0 * 1024) / 1600] >> 1) : -12000;
        if (choir > 0) {
            int32_t p1 = (int32_t)(v->ph[1] >> 20);
            int32_t p2 = (int32_t)(v->ph[2] >> 20);
            int32_t g1 = (p1 < 1600) ? (SINE[(p1 * 1024) / 1600] >> 1) : -12000;
            int32_t g2 = (p2 < 1600) ? (SINE[(p2 * 1024) / 1600] >> 1) : -12000;
            glot = ((glot * (256 - choir)) + ((g1 + g2) >> 1) * choir) >> 8;
        }
        if (growl > 0) {
            int32_t sub = (st->sub_ph >> 31) ? 16000 : -16000;
            glot += (sub * growl) >> 8;
        }

        /* Articulated consonant noise shaping (highpass sibilants vs mid-band ch/sh vs plosive puff) */
        int32_t raw_nz = (int32_t)(sing_rng(&st->rng) & 0xFFFFu) - 32768;
        int32_t hp_nz = raw_nz - st->fric_z;
        st->fric_z = (st->fric_z * 3 + raw_nz) >> 2;
        int32_t cons_nz = 0;
        if (st->cons_env > 16) {
            st->cons_env = (st->cons_env * c_decay) >> 14;
            int32_t shaped_nz = (act_cons == SC_S || act_cons == SC_T) ? hp_nz
                              : (act_cons == SC_SH || act_cons == SC_CH) ? ((raw_nz - (st->fric_z >> 1)) >> 1)
                              : (raw_nz >> 1);
            cons_nz = (shaped_nz * st->cons_env) >> 15;
            glot += cons_nz >> 1;
        }
        if (breath > 16)
            glot += (raw_nz * (breath - 16)) >> 11;

        /* 5-Formant Resonator Bank */
        int32_t form_sum = 0;
        static const int32_t F_WT[5] = { 10, 7, 5, 3, 2 };
        for (k = 0; k < 5u; k++) {
            int32_t s1 = st->s1[k] + ((((glot >> 2) - st->s2[k]) * fg[k]) >> 14);
            int32_t s2 = st->s2[k] + ((s1 * fg[k]) >> 14);
            st->s1[k] = clamp((s1 * fq) >> 14, -32000, 32000);
            st->s2[k] = clamp((s2 * fq) >> 14, -32000, 32000);
            form_sum += (st->s1[k] * F_WT[k]) >> 3;
        }

        int32_t fof1 = (SINE[st->fof_p1 >> 22] * st->fof_e1) >> 16;
        int32_t fof2 = (SINE[st->fof_p2 >> 22] * st->fof_e2) >> 17;
        int32_t out_v = form_sum + ((fof1 + fof2) >> 1) + (cons_nz >> 2);

        if (is_nasal > 0) {
            int32_t ns1 = st->nas_s1 + ((((glot >> 2) - st->nas_s2) * 1650) >> 14);
            int32_t ns2 = st->nas_s2 + ((ns1 * 1650) >> 14);
            st->nas_s1 = clamp((ns1 * 15600) >> 14, -32000, 32000);
            st->nas_s2 = clamp((ns2 * 15600) >> 14, -32000, 32000);
            out_v += (st->nas_s1 * is_nasal) >> 7;
        }

        out_v = softclip((out_v * 3) >> 1);
        out[i] += voice_amp(out_v, m, i);
    }
}

static const preset_t VOXSING_PRESETS[] = {
    /* TRACT, MODE, LANG, SPEED, FSHFT, BREAT, GROWL, CHOIR */
    {"SING INIT", {VXT_ALTO, SING_ADV_SYLL, SING_LANG_ES, 64, 64, 28,  0, 42}, { 8, 86, 118, 46}, 18, 0, FX(0, 18, 22, 54), PAT(5)},
    {"ESPA CORO", {VXT_SOPR, SING_ADV_SYLL, SING_LANG_ES, 58, 70, 24,  0, 88}, {14, 90, 120, 60}, 20, 0, FX(0, 28, 24, 64), PAT(5)},
    {"ENGL CHOR", {VXT_ALTO, SING_ADV_SYLL, SING_LANG_EN, 68, 66, 32,  0, 82}, {12, 88, 118, 56}, 20, 0, FX(0, 24, 22, 60), PAT(5)},
    {"WORD FLOW", {VXT_TENR, SING_ADV_WORD, SING_LANG_ES, 72, 62, 34,  6, 54}, { 6, 92, 122, 48}, 22, 0, FX(0, 20, 26, 52), PAT(5)},
    {"AUTO PHRS", {VXT_SOPR, SING_ADV_AUTO, SING_LANG_ES, 64, 72, 30,  0, 76}, {10, 94, 124, 58}, 20, 0, FX(0, 26, 28, 64), PAT(5)},
    {"ROBOT TXT", {VXT_ROBT, SING_ADV_SYLL, SING_LANG_EN, 96, 68, 42, 48, 12}, { 0, 76, 116, 26}, 24, 0, FX(4, 16, 22, 36), PAT(13)},
    {"CYBRG SNG", {VXT_CYBG, SING_ADV_PHON, SING_LANG_EN, 108, 86, 52, 56, 36},{ 2, 74, 114, 30}, 28, 0, FX(8, 20, 24, 44), PAT(3)},
    {"GREGO TXT", {VXT_BASS, SING_ADV_WORD, SING_LANG_ES, 44, 46, 22, 42, 92}, {22, 94, 122, 68}, 16, 0, FX(0, 32, 30, 72), PAT(5)},
    {"ANGEL SNG", {VXT_CHLD, SING_ADV_AUTO, SING_LANG_EN, 56, 82, 26,  0, 108},{18, 92, 122, 74}, 18, 0, FX(0, 34, 32, 76), PAT(5)},
    {"WHISP SNG", {VXT_SOPR, SING_ADV_SYLL, SING_LANG_ES, 76, 74, 112, 0, 68}, {28, 92, 112, 78}, 16, 0, FX(0, 28, 34, 70), PAT(5)},
};

static const engine_t ENG_VOXSING = {
    .name = "VOX SING",
    .page_title = {"TEXT", "VOX SING"},
    .edit = {
        {"TRACT", F_ENUM, 0, VXT_N - 1,      VXT_ALTO,      N_VXP_TRACT, 0},
        {"MODE",  F_ENUM, 0, SING_ADV_N - 1, SING_ADV_SYLL, N_SING_ADV,  0},
        {"LANG",  F_ENUM, 0, SING_LANG_N - 1,SING_LANG_ES,  N_SING_LANG, 0},
        {"SPEED", F_PCT,  0, 127, 64, 0, 0},
        {"FSHFT", F_PCT,  0, 127, 64, 0, 0},
        {"BREAT", F_PCT,  0, 127, 28, 0, 0},
        {"GROWL", F_PCT,  0, 127,  0, 0, 0},
        {"CHOIR", F_PCT,  0, 127, 42, 0, 0},
    },
    .presets = VOXSING_PRESETS,
    .npresets = NELEM(VOXSING_PRESETS),
    .knob = {P_E1, P_E2, P_E3, P_E4},
    .poly = UL_SING_POLY,
    .keep = 0,
    .note_on = sing_note_on,
    .render = sing_render,
    .mem = 0u,
};

#endif /* UNLEASHED_ENG_VOXSING_C */
