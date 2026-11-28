/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic (Caravel), Optimist contributors */
/* DRONE: coupled 4-generator drone network with binaural beats & HOLD (Caravel/LYRA-8 inspired).
 * EDIT 1 (NETWORK): SPREAD, COUPLE, TOPO, CHAR   EDIT 2 (MOVE): DRIFT, TONE, BEAT, HOLD */
enum { DR_CPL, DR_TOPO, DR_CHR, DR_DRF, DR_TONE, DR_NC };

typedef struct {
    uint32_t ph[2][4];
    int32_t prev[2][4];
    int32_t low[2], dci[2], dco[2];
    uint32_t dph[4];
    int32_t inc[4], ctl[DR_NC];
    uint32_t ready;
    uint32_t latched;
    uint8_t lnote[NVOICE];
} drone_pt_t;

typedef struct {
    drone_pt_t pt;
    int32_t side[CTL];
    uint8_t sd;
} drone_mem_t;

static drone_mem_t drone_st[NPART];

static const char *const N_DRONE_TOPO[] = {"PAIRS", "CHAIN", "RING"};
static const char *const N_DRONE_OFF[] = {"OFF", 0};
static const param_desc_t DRONE_BEAT_OFF = PN("BEAT", F_INT, 0, 127, 0, N_DRONE_OFF);

#define DRONE_BEAT_K ((uint32_t)((4294967296ull + 50ull * FS) / (100ull * FS)))
#define DRONE_MAXINC 0x60000000

static const param_desc_t *drone_desc(const track_t *t, uint32_t k)
{
    return k == 6u && t->p[P_E6] == 0 ? &DRONE_BEAT_OFF : 0;
}

/* Called from voice.c trk_note_off when t->engine == ENGI_DRONE && t->p[P_E7] (HOLD ON) */
static int drone_latch_off(track_t *t, uint32_t note)
{
    uint32_t k, i;
    drone_pt_t *d;
    if (t >= &trk[NPART] || !t->p[P_E7])
        return 0;
    k = (uint32_t)(t - trk);
    d = &drone_st[k].pt;
    for (i = 0; i < NVOICE; i++) {
        if (t->v[i].gate && t->v[i].note == note) {
            d->latched |= 1u << i;
            d->lnote[i] = (uint8_t)note;
            return 1;
        }
    }
    return 0;
}

/* Called from voice.c trk_note_on when HOLD ON: pressing the already-latched note releases it */
static int drone_latch_toggle(track_t *t, uint32_t note)
{
    uint32_t k, i;
    drone_pt_t *d;
    if (t >= &trk[NPART] || !t->p[P_E7])
        return 0;
    k = (uint32_t)(t - trk);
    d = &drone_st[k].pt;
    for (i = 0; i < NVOICE; i++) {
        if (((d->latched >> i) & 1u) && d->lnote[i] == note && t->v[i].gate) {
            d->latched &= ~(1u << i);
            t->v[i].gate = 0;
            t->v[i].stage = 3;
            if (t->mono_note == note)
                t->mono_note = 0;
            return 1;
        }
    }
    return 0;
}

static void drone_block(track_t *t)
{
    uint32_t k, i;
    drone_mem_t *dm;
    drone_pt_t *d;
    if (t >= &trk[NPART])
        return;
    k = (uint32_t)(t - trk);
    dm = &drone_st[k];
    d = &dm->pt;
    dm->sd = 0;
    if (d->latched && !t->p[P_E7]) {
        for (i = 0; i < NVOICE; i++)
            if ((d->latched >> i) & 1u) {
                uint32_t nt = d->lnote[i], j, n = 0;
                for (j = 0; j < t->nmono; j++)
                    if (t->mono_stack[j] != nt)
                        t->mono_stack[n++] = t->mono_stack[j];
                t->nmono = (uint8_t)n;
                if (t->v[i].gate && t->v[i].note == nt) {
                    if (t->mono_note == nt)
                        t->mono_note = 0;
                    t->v[i].gate = 0;
                    t->v[i].stage = 3;
                }
            }
        d->latched = 0;
    }
}

static void drone_note_on(track_t *t, voice_t *v)
{
    drone_pt_t *d;
    if (t >= &trk[NPART])
        return;
    d = &drone_st[(uint32_t)(t - trk)].pt;
    d->latched &= ~(1u << ((uint32_t)(v - t->v) % NVOICE));
    if (!v->env)
        d->ready = 0;
}

static void drone_targets(const int16_t *p, const vmod_t *m, int32_t *c)
{
    c[DR_CPL] = clamp((p[P_E1] << 8) + m->shape - (64 << 8), 0, 32512);
    c[DR_TOPO] = clamp(p[P_E2], 0, 2) << 15;
    c[DR_CHR] = clamp(p[P_E3], 0, 127) * 258;
    c[DR_DRF] = clamp(p[P_E4], 0, 127) * 258;
    c[DR_TONE] = clamp((p[P_E5] << 8) + m->cutoff, 0, 32512);
}

AINL int32_t drone_follow(int32_t a, int32_t b)
{
    int32_t d = b - a, s = d >> 10;
    return a + (s ? s : (d > 0) - (d < 0));
}

AINL int32_t drone_src(const int32_t *x, uint32_t g, int32_t topo)
{
    static const uint8_t PAIRS[4] = {1, 0, 3, 2}, RING[4] = {3, 0, 1, 2};
    int32_t a = x[PAIRS[g]], b = g ? x[g - 1u] : 0, c = x[RING[g]];
    return topo <= 32768 ? a + mulq15(b - a, topo) : b + mulq15(c - b, topo - 32768);
}

AINL int32_t drone_ear(drone_pt_t *d, uint32_t e, const uint32_t *st, uint32_t off, int32_t g1)
{
    int32_t nx[4], sum = 0, x, hp;
    uint32_t g;
    for (g = 0; g < 4u; g++) {
        int32_t pm = mulq15(drone_src(d->prev[e], g, d->ctl[DR_TOPO]), d->ctl[DR_CPL]);
        int32_t y = sine_i(d->ph[e][g] + (uint32_t)pm * 32768u);
        int32_t cube = mulq15(mulq15(y, y), y);
        nx[g] = y + mulq15((y - cube) >> 1, d->ctl[DR_CHR]);
        sum += nx[g];
        d->ph[e][g] += st[g] + off;
    }
    for (g = 0; g < 4u; g++)
        d->prev[e][g] = nx[g];
    x = sum >> 2;
    hp = x - d->dci[e] + d->dco[e] - (d->dco[e] >> 9);
    d->dci[e] = x;
    d->dco[e] = hp;
    d->low[e] += (int32_t)(((int64_t)(hp - d->low[e]) * g1) >> 15);
    return soft_knee(d->low[e], 16000);
}

static void drone_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    static const uint32_t IV[4] = {0, 16384, 32768, 65536};
    static const int8_t DT[4] = {-3, -1, 1, 3};
    const int16_t *p = t->p;
    uint32_t k = (uint32_t)(t - trk) % NPART, i, g, e;
    drone_mem_t *dm = &drone_st[k];
    drone_pt_t *d = &dm->pt;
    uint32_t bi = p[P_E6] > 0 ? LFO_HZ_X100[p[P_E6] & 127] * DRONE_BEAT_K : 0u, st[4];
    uint32_t spr = (uint32_t)clamp(p[P_E0], 0, 127), det = (uint32_t)clamp(p[P_DETUNE], 0, 127);
    int32_t tg[DR_NC], fq[4], *sd;
    (void)v;
    if (n > CTL)
        n = CTL;
    drone_targets(p, m, tg);
    for (g = 0; g < 4u; g++) {
        uint64_t hz = ((uint64_t)m->inc * (65536u + IV[g] * spr / 127u)) >> 16;
        hz = (hz * (uint32_t)(65536 + DT[g] * (int32_t)det * 252 / 127)) >> 16;
        fq[g] = (int32_t)(hz > DRONE_MAXINC ? DRONE_MAXINC : hz);
    }
    if (!d->ready) {
        memset(d, 0, (uint32_t)((char *)&d->latched - (char *)d));
        for (g = 0; g < 4u; g++) {
            d->ph[0][g] = d->ph[1][g] = g * 0x19234567u;
            d->dph[g] = g * 0x39123457u;
            d->inc[g] = fq[g];
        }
        for (i = 0; i < DR_NC; i++)
            d->ctl[i] = tg[i];
        d->ready = 1;
    }
    sd = dm->side + (CTL - n);
    if (bi && !dm->sd) {
        for (i = 0; i < CTL; i++)
            dm->side[i] = 0;
        dm->sd = 1;
    }
    for (i = 0; i < n; i++) {
        int32_t a = mulq15(amp_at(m, i), VOICE_FS), g1, yl;
        uint32_t rate;
        for (e = 0; e < DR_NC; e++)
            d->ctl[e] = drone_follow(d->ctl[e], tg[e]);
        rate = 1461u + (((uint32_t)d->ctl[DR_DRF] * 9u) >> 5);
        for (g = 0; g < 4u; g++) {
            uint32_t q = d->dph[g] >> 16;
            int32_t tri = q < 32768u ? (int32_t)q * 2 - 32768 : 98303 - (int32_t)q * 2;
            int32_t s;
            d->inc[g] = drone_follow(d->inc[g], fq[g]);
            s = d->inc[g] + (((d->inc[g] >> 16) * mulq15(tri, d->ctl[DR_DRF])) >> 7);
            st[g] = (uint32_t)clamp(s, 0, DRONE_MAXINC);
            d->dph[g] += (rate * (8u + g)) >> 3;
        }
        g1 = 128 + ((d->ctl[DR_TONE] * 30236) >> 15);
        if (bi) {
            int32_t yr;
            yl = drone_ear(d, 0, st, 0u - (bi >> 1), g1);
            yr = drone_ear(d, 1, st, bi >> 1, g1);
            sd[i] += mulq15(yl - yr, a);
            out[i] += mulq15(yl + yr, a);
        } else {
            yl = drone_ear(d, 0, st, 0u, g1);
            out[i] += mulq15(yl * 2, a);
        }
    }
    if (!bi) {
        memcpy(d->ph[1], d->ph[0], sizeof d->ph[0]);
        memcpy(d->prev[1], d->prev[0], sizeof d->prev[0]);
        d->low[1] = d->low[0];
        d->dci[1] = d->dci[0];
        d->dco[1] = d->dco[0];
    }
}

static const preset_t DRONE_PRESETS[] = {
    /* {SPREAD, COUPLE, TOPO, CHAR, DRIFT, TONE, BEAT, HOLD}, {A D S R}, fenv, mono */
    {"STILL AIR",  {  0, 12, 0, 18, 32,  76,   0, 0}, {82, 90, 112,  96}, 0, 1, FX(0,  0, 20, 60), PAT(5)},
    {"OPEN FIFTH", {127, 28, 0, 28, 24,  88,   0, 0}, {76, 88, 116,  94}, 0, 1, FX(0,  0, 20, 60), PAT(5)},
    {"SLOW CHAIN", { 72, 54, 1, 48, 64,  62,   0, 0}, {90, 96, 120, 104}, 0, 1, FX(0, 20,  0, 70), PAT(5)},
    {"DARK RING",  {108, 78, 2, 74, 48,  42,   0, 0}, {72, 92, 110, 100}, 0, 1, FX(0,  0, 30, 80), PAT(5)},
    {"SWARM",      {  8, 42, 0, 40, 90,  80,   0, 0}, {84, 94, 118, 108}, 0, 1, FX(0, 30,  0, 60), PAT(5)},
    {"THETA",      {  0,  0, 0,  0,  0, 100,  91, 0}, {80, 60, 127,  90}, 0, 1, FX(0,  0,  0, 30), PAT(5)},
    {"ALPHA",      {  0, 20, 2,  0, 10,  90, 101, 0}, {80, 60, 127,  90}, 0, 1, FX(0,  0,  0, 40), PAT(5)},
    {"DELTA",      { 64, 10, 1, 10, 10,  70,  70, 0}, {90, 60, 127, 100}, 0, 1, FX(0,  0,  0, 40), PAT(5)},
    {"GAMMA",      {  0,  0, 0, 20,  0, 110, 127, 0}, {60, 60, 127,  80}, 0, 1, FX(0,  0,  0, 20), PAT(5)},
};

static const engine_t ENG_DRONE = {
    .name = "DRONE",
    .page_title = {"NETWORK", "MOVE"},
    .edit = {
        PU("SPREAD", F_PCT,   0, 127,  0, 0),
        PU("COUPLE", F_PCT,   0, 127, 12, 0),
        PN("TOPO",   F_ENUM,  0, 2,    0, N_DRONE_TOPO),
        PU("CHAR",   F_PCT,   0, 127, 18, 0),
        PU("DRIFT",  F_PCT,   0, 127, 32, 0),
        PU("TONE",   F_PCT,   0, 127, 76, 0),
        PU("BEAT",   F_LFOHZ, 0, 127,  0, 0),
        PU("HOLD",   F_ONOFF, 0, 1,    0, 0),
    },
    .presets = DRONE_PRESETS,
    .npresets = NELEM(DRONE_PRESETS),
    .knob = {P_E1, P_E3, P_E4, P_E5},
    .poly = 1,
    .note_on = drone_note_on,
    .render = drone_render,
    .desc = drone_desc,
    .block = drone_block,
};
