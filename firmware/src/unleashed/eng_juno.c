/* SPDX-License-Identifier: GPL-3.0-only */
/* JUNO: Juno-106 style DCO + IR3109/BA662 4-pole OTA ladder + HPF (fm-106 / KR-106 via Optimist,
 * ported to Felucca Unleashed).
 * EDIT 1 (DCO): WAVE, PW, SUB, NOIS   EDIT 2 (VCF): CUT, RES, KEY, HPF */
#include "juno_dsp.h"

#define JUNO_POLY 16u
typedef struct {
    juno_vs_t v[NVOICE];
    juno_hpf_t h;
    struct { juno_rset_t r; uint8_t res1; } rc;
} juno_mem_t;
ENG_MEM_FITS("JUNO", sizeof(juno_mem_t));
AINL juno_mem_t *juno_mem(uint32_t p) { return (juno_mem_t *)ENG_MEM(p); }

FAST(juno) AINL juno_vs_t *juno_vs(const track_t *t, const voice_t *v)
{
    return &juno_mem((uint32_t)(t - trk) % NPART)->v[(uint32_t)(v - t->v) % NVOICE];
}

static void juno_note_on(track_t *t, voice_t *v)
{
    juno_vs_t *s = juno_vs(t, v);
    const int16_t *p = t->p;
    if (!v->env && !v->env_out) {
        memset(s, 0, sizeof *s);
        s->nseed = 123456789u + (uint32_t)v->note * 987654321u;
        s->vseed = 123456789u + (uint32_t)v->note * 31u;
    }
    if (!p[P_E0] && !p[P_E2] && !p[P_E3] && p[P_E5] > 80 && !s->z[0] && !s->z[1])
        s->z[0] = 50 << 9;
}

static FAST(juno) int32_t juno_amp(track_t *t, voice_t *v, int32_t adsr)
{
    uint32_t i = (uint32_t)adsr >> 7, f = (uint32_t)adsr & 127u;
    int32_t a;
    (void)t, (void)v;
    if (i >= 255u)
        return JUNO_DTAB(VCA_HW, 255u);
    a = JUNO_DTAB(VCA_HW, i);
    return a + (((JUNO_DNEXT(VCA_HW, a, i) - a) * (int32_t)f) >> 7);
}

static FAST(juno) void juno_render(track_t *t, voice_t *v, int32_t *__restrict out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    juno_vs_t *s = juno_vs(t, v);
    juno_ctl_t c;
    int32_t y[CTL], ea = ENV1_FLT_AMT(p), envp = (m->envq15 * ea) >> 8, pw;
    uint32_t wave = (uint32_t)p[P_E0] & 3u, i;
    if (n > CTL)
        n = CTL;
    c.inc = m->inc;
    c.saw = (uint8_t)(wave & 1u);
    c.pulse = (uint8_t)(wave >> 1);
    c.sub = (uint8_t)clamp(p[P_E2], 0, 127);
    c.noise = (uint8_t)clamp(p[P_E3], 0, 127);
    pw = p[P_E1] + (m->shape >> 8) - 64;
    c.pw = (uint8_t)clamp(pw, 0, 105);
    c.res = (uint8_t)clamp(p[P_E5], 0, 127);
    {
        juno_mem_t *jm = juno_mem((uint32_t)(t - trk) % NPART);
        if (jm->rc.res1 != c.res + 1u) {
            juno_res_at(&jm->rc.r, c.res);
            jm->rc.res1 = (uint8_t)(c.res + 1u);
        }
        c.r = jm->rc.r;
    }
    c.dac = (uint16_t)juno_dac(clamp(p[P_E4], 0, 127) << 7, (m->cutoff - envp) >> 1, (uint32_t)m->envq15 >> 1, ea * 2,
                               (uint32_t)clamp(p[P_E6], 0, 127) * 2u, (uint32_t)v->pitch16 << 4);
    juno_run(s, &c, y, n);
    {
        int32_t acc = m->amp0 * (int32_t)CTL, step = m->amp1 - m->amp0;
        for (i = 0; i < n; i++, acc += step)
            out[i] += ((y[i] >> 3) * (acc >> CTL_LOG2)) >> 12;
    }
}

static FAST(juno) uint32_t juno_post(track_t *t, int32_t *out, uint32_t n)
{
    juno_hpf_t *h = &juno_mem((uint32_t)(t - trk) % NPART)->h;
    juno_couple(&h->cpl, out, n);
    juno_hpf(h, (uint32_t)t->p[P_E7] & 3u, out, n);
    return 0u;
}

static const char *const N_JUNO_WAVE[] = {"OFF", "SAW", "PULSE", "BOTH"};
static const char *const N_JUNO_HPF[] = {"BOOST", "FLAT", "236", "754"};

static const preset_t JUNO_PRESETS[] = {
    /* {WAVE, PW, SUB, NOIS, CUT, RES, KEY, HPF}, {A D S R}, fenv, mono */
    {"JUNO INIT",   {1,  0,  0,  0, 127,  0,  0, 1}, { 0, 64, 127, 30},   0, 0, FX(0,  0,  0,  0), PAT(4)},
    {"JUNO STRNG",  {1,  0,  0,  0,  62, 10, 40, 2}, {70, 80, 110, 80},  10, 0, FX(0, 60, 10, 40), PAT(5)},
    {"JUNO PWM PD", {2, 40, 30,  0,  58, 18, 30, 1}, {90, 90, 115, 95},   8, 0, FX(0, 70, 15, 55), PAT(5)},
    {"JUNO BRASS",  {1,  0, 40,  0,  38, 20, 50, 1}, {18, 70,  80, 40},  40, 0, FX(0, 35, 10, 25), PAT(6)},
    {"JUNO BASS",   {3, 60, 90,  0,  30, 40, 60, 0}, { 0, 58,  40, 20},  44, 1, FX(0,  0,  0,  5), PAT(2)},
    {"JUNO SYNCL",  {2, 90,  0,  0,  48, 70, 80, 2}, { 0, 50,  30, 30},  50, 0, FX(0, 30, 35, 30), PAT(4)},
    {"JUNO HOLLOW", {2, 20,  0, 10,  70, 90, 64, 3}, {30, 70,  90, 70}, -20, 0, FX(0, 55, 20, 50), PAT(5)},
    {"JUNO ORGAN",  {2,  0, 80,  0,  90,  0,  0, 1}, { 0, 64, 127, 12},   0, 0, FX(0, 50,  0, 25), PAT(6)},
    {"UL TWIN JN",  {3, 36,  0, 18,  84, 34, 24, 1}, { 8, 86, 110, 54},  28, 0, FX(0, 32, 24, 52), PAT(5)},
    {"UL DUAL JN",  {2, 28,  4, 22,  92, 26, 16, 1}, {20, 90, 118, 66},  20, 0, FX(0, 40, 28, 60), PAT(5)},
};

static const engine_t ENG_JUNO = {
    .name = "JUNO",
    .page_title = {"DCO", "VCF"},
    .edit = {
        PN("WAVE", F_ENUM,   0, 3,   1, N_JUNO_WAVE),
        PU("PW",   F_PCT,    0, 127, 0, 0),
        PU("SUB",  F_PCT,    0, 127, 0, 0),
        PU("NOIS", F_PCT,    0, 127, 0, 0),
        PU("CUT",  F_CUTOFF, 0, 127, 127, 0),
        PU("RES",  F_PCT,    0, 127, 0, 0),
        PU("KEY",  F_PCT,    0, 127, 0, 0),
        PN("HPF",  F_ENUM,   0, 3,   1, N_JUNO_HPF),
    },
    .presets = JUNO_PRESETS,
    .npresets = NELEM(JUNO_PRESETS),
    .knob = {P_E4, P_E5, P_E1, P_REL},
    .poly = JUNO_POLY,
    .mem = sizeof(juno_mem_t),
    .note_on = juno_note_on,
    .render = juno_render,
    .amp = juno_amp,
    .post = juno_post,
};
