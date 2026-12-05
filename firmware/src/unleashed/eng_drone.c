/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic (Caravel), Optimist contributors, Felucca Unleashed Contributors */
/* DRONE: coupled 4-generator drone network with Caravel CELL modes (CELLPAIR/CELLCHN/CELLRING),
 * binaural beats (BEAT) & HOLD (Caravel 1.2.2 / LYRA-8 inspired).
 * EDIT 1 (NETWORK): SPREAD, COUPLE, TOPO (PAIRS..CELLRING), CHAR
 * EDIT 2 (MOVE):    DRIFT, TONE, BEAT, HOLD */
enum { DR_CPL, DR_TOPO, DR_CHR, DR_DRF, DR_TONE, DR_NC };

typedef struct {
    uint32_t ph[2][4];
    int32_t prev[2][4];
    int32_t low[2], dci[2], dco[2];
    uint32_t dph[4];
    int32_t inc[4], ctl[DR_NC];
    uint32_t ready;
    /* Caravel 1.2.2 CELL mode state (active when TOPO >= 3) */
    int32_t c_drive[4], c_act[4], c_amp[4];
    int32_t c_rough[4], c_pmlp[4], c_fcpl[4], c_chrk[4], c_bred[4];
    uint32_t c_breath[4], c_slow, c_ready;
    /* Latch state (preserved across drone resets) */
    uint32_t latched;
    uint8_t lnote[NVOICE];
} drone_pt_t;

typedef struct {
    drone_pt_t pt;
    int32_t side[CTL];
    uint8_t sd;
} drone_mem_t;

static drone_mem_t drone_st[NPART];

static const char *const N_DRONE_TOPO[] = {"PAIRS", "CHAIN", "RING", "CELLPR", "CELLCH", "CELLRG"};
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
    if (!v->env) {
        d->ready = 0;
        d->c_ready = 0;
    }
}

static void drone_targets(const int16_t *p, const vmod_t *m, int32_t *c)
{
    int32_t topo = clamp(p[P_E2], 0, 5);
    c[DR_CPL] = clamp((p[P_E1] << 8) + m->shape - (64 << 8), 0, 32512);
    c[DR_TOPO] = (topo % 3) << 15;
    c[DR_CHR] = clamp(p[P_E3], 0, 127) * 258;
    c[DR_DRF] = clamp(p[P_E4], 0, 127) * 258;
    c[DR_TONE] = clamp((p[P_E5] << 8) + m->cutoff, 0, 32512);
}

static inline int32_t drone_div2s(int32_t d, uint32_t s)
{
    return (d + ((d >> 31) & (int32_t)((1u << s) - 1u))) >> s;
}

AINL int32_t drone_follow(int32_t a, int32_t b)
{
    int32_t d = b - a, s = d >> 10;
    return a + (s ? s : (d > 0) - (d < 0));
}

static inline int32_t drone_follow_s(int32_t a, int32_t b, uint32_t sh)
{
    int32_t d = b - a, s = drone_div2s(d, sh);
    return a + (s ? s : (d > 0) - (d < 0));
}

static inline int32_t drone_cell_follow(int32_t a, int32_t b, uint32_t s, uint32_t m)
{
    static const uint16_t RECIP[6] = {0, 0, 32768, 21846, 16384, 13108};
    int32_t d = b - a, q = drone_div2s(d, s);
    int32_t step = drone_div2s(q * (int32_t)RECIP[m], 16);
    return a + (step ? step : (d > 0) - (d < 0));
}

AINL int32_t drone_src(const int32_t *x, uint32_t g, int32_t topo)
{
    static const uint8_t PAIRS[4] = {1, 0, 3, 2}, RING[4] = {3, 0, 1, 2};
    int32_t a = x[PAIRS[g]], b = g ? x[g - 1u] : 0, c = x[RING[g]];
    return topo <= 32768 ? a + mulq15(b - a, topo) : b + mulq15(c - b, topo - 32768);
}

static inline int32_t drone_oct_cents(uint32_t f)
{
    static const uint16_t L[17] = {0, 105, 204, 298, 386, 471, 551, 628, 702, 773, 841, 906, 969, 1030, 1088, 1145, 1200};
    uint32_t m = f << __builtin_clz(f | 1u);
    uint32_t i = (m >> 27) & 15u, fr = (m >> 15) & 0xFFFu;
    return L[i] + (int32_t)(((uint32_t)(L[i + 1] - L[i]) * fr) >> 12);
}

static int32_t drone_rough_of(int32_t cents)
{
    static const int16_t R[13] = {0, 32767, 19661, 9830, 8192, 6554, 26214, 3277, 9830, 9830, 19661, 32767, 0};
    int32_t i = (cents * 5243) >> 19, fr = cents - i * 100;
    return R[i] + (((R[i + 1] - R[i]) * fr * 41) >> 12);
}

static void drone_cell_slow_tick(drone_pt_t *d, const int32_t *rough_goal, int32_t drift)
{
    static const uint16_t BREATH_INC[4] = {16556u, 22400u, 30191u, 41878u};
    int32_t bdepth = mulq15(8192, drift);
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        int32_t qb;
        d->c_breath[k] += 8u * BREATH_INC[k];
        qb = (int32_t)(d->c_breath[k] >> 16);
        d->c_bred[k] = mulq15(bdepth, qb < 32768 ? qb : 65535 - qb);
        if (!k)
            continue;
        d->c_rough[k] = drone_follow_s(d->c_rough[k], rough_goal[k], 7);
        d->c_fcpl[k] = 29491 + mulq15(22938, d->c_rough[k]);
        {
            int32_t c = (d->ctl[DR_CHR] * (26214 + mulq15(19661, d->c_rough[k]))) >> 15;
            d->c_chrk[k] = c > 32512 ? 32512 : c;
        }
    }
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

static void drone_cell_render(drone_mem_t *dm, const int16_t *p, const vmod_t *m,
                              int32_t *out, uint32_t n, const int32_t *tg, const int32_t *fq, uint32_t bi)
{
    drone_pt_t *d = &dm->pt;
    int32_t rough_goal[4] = {0, 0, 0, 0};
    int32_t c0 = drone_oct_cents((uint32_t)fq[0]);
    int32_t *sd = dm->side + (CTL - n);
    uint32_t i, g, e;

    if (!d->c_ready) {
        for (g = 0; g < 4u; g++) {
            d->c_drive[g] = 28000 * 192;
            d->c_amp[g] = 28000 * 192;
            d->c_act[g] = 16000 * 192;
            d->c_rough[g] = 0;
            d->c_pmlp[g] = 0;
            d->c_fcpl[g] = 32768;
            d->c_chrk[g] = d->ctl[DR_CHR];
            d->c_bred[g] = 0;
            d->c_breath[g] = g * 0x3A170000u;
        }
        d->c_slow = 0;
        d->c_ready = 1u;
    }
    for (g = 1u; g < 4u; g++) {
        int32_t c = drone_oct_cents((uint32_t)fq[g]) - c0;
        rough_goal[g] = drone_rough_of(c < 0 ? c + 1200 : c);
    }

    const int32_t hold_g = 28000 * 192;
    int32_t dmt = d->ctl[DR_DRF], swing = mulq15(dmt, 22938), pmdep = mulq15(dmt, 19660);
    int32_t sh = (int32_t)(((uint32_t)d->ctl[DR_CHR] * 60791u) >> 16);
    if (sh > 26214) sh = 26214;
    int32_t sdrive = sh > 16384 ? 32768 + 4 * (sh - 16384) : 0;
    int32_t scomp = 32768 - (sh >> 2);
    int32_t g1 = 128 + ((d->ctl[DR_TONE] * 30236) >> 15);
    uint32_t rate = 1461u + (((uint32_t)dmt * 9u) >> 5);

    for (i = 0; i < n; i++) {
        int32_t a = mulq15(amp_at(m, i), VOICE_FS);
        int32_t tri[4], act[4], next[4], pmsrc[4];
        int32_t sum_l = 0, sum_r = 0, x, hp, yl, yr;
        uint32_t st[4];
        int ctl_chg = 0;

        for (e = 0; e < DR_NC; e++) {
            if (d->ctl[e] != tg[e]) {
                d->ctl[e] = drone_follow(d->ctl[e], tg[e]);
                ctl_chg = 1;
            }
        }
        if (ctl_chg) {
            dmt = d->ctl[DR_DRF];
            rate = 1461u + (((uint32_t)dmt * 9u) >> 5);
            swing = mulq15(dmt, 22938);
            pmdep = mulq15(dmt, 19660);
            sh = (int32_t)(((uint32_t)d->ctl[DR_CHR] * 60791u) >> 16);
            if (sh > 26214) sh = 26214;
            sdrive = sh > 16384 ? 32768 + 4 * (sh - 16384) : 0;
            scomp = 32768 - (sh >> 2);
            g1 = 128 + ((d->ctl[DR_TONE] * 30236) >> 15);
        }

        if (!(d->c_slow++ & 7u))
            drone_cell_slow_tick(d, rough_goal, dmt);

        for (g = 0; g < 4u; g++) {
            uint32_t q = d->dph[g] >> 16;
            int32_t s;
            tri[g] = q < 32768u ? (int32_t)q * 2 - 32768 : 98303 - (int32_t)q * 2;
            act[g] = drone_div2s(d->c_act[g], 8);
            if (d->inc[g] != fq[g])
                d->inc[g] = drone_follow(d->inc[g], fq[g]);
            s = d->inc[g] + drone_div2s((d->inc[g] >> 16) * mulq15(tri[g], dmt), 7);
            st[g] = (uint32_t)clamp(s, 0, DRONE_MAXINC);
            d->dph[g] += (rate * (8u + g)) >> 3;
        }

        for (g = 0; g < 4u; g++) {
            int32_t neighbor = clamp(drone_src(act, g, d->ctl[DR_TOPO]), 0, 32767);
            int32_t inhib = drone_div2s(mulq15(neighbor, d->ctl[DR_CPL]), 1);
            int32_t goal, src, cple, chr, pm, val, cube, gain;
            uint32_t ph;

            d->c_drive[g] = drone_cell_follow(d->c_drive[g], hold_g, 15, 2 + g);
            goal = mulq15(drone_div2s(d->c_drive[g], 8), 32767 - inhib) * 256;
            d->c_amp[g] = drone_follow(d->c_amp[g], goal);
            d->c_act[g] = drone_cell_follow(d->c_act[g], d->c_amp[g], 13, 2 + g);

            src = drone_src(d->prev[0], g, d->ctl[DR_TOPO]);
            cple = d->ctl[DR_CPL] - mulq15(d->ctl[DR_CPL], mulq15(pmdep, 32767 - ((tri[g] + 32768) >> 1)));
            chr = d->ctl[DR_CHR];
            if (g) {
                cple = (cple * d->c_fcpl[g]) >> 15;
                if (cple > 32512)
                    cple = 32512;
                chr = d->c_chrk[g];
            }
            pm = mulq15(src, cple);
            ph = d->ph[0][g] + (uint32_t)pm * 32768u;
            val = sine_i(ph);
            if (sh) {
                uint32_t qs = ((ph >> 16) + 16384u) & 0xFFFFu;
                int32_t tw = qs < 32768u ? (int32_t)qs * 2 - 32768 : 98303 - (int32_t)qs * 2;
                if (!sdrive) {
                    val += mulq15(tw - val, sh * 2);
                } else {
                    int32_t y = (tw >> 1) * (sdrive >> 1) >> 13;
                    y = clamp(y, -32767, 32767);
                    val = y + drone_div2s(y - mulq15(mulq15(y, y), y), 1);
                }
                val = mulq15(val, scomp);
            }
            cube = mulq15(mulq15(val, val), val);
            val += mulq15(drone_div2s(val - cube, 1), chr);
            gain = clamp(drone_div2s(d->c_amp[g], 8), 0, 32767);
            gain -= mulq15(gain, mulq15(swing, (tri[(g + 1u) & 3u] + 32768) >> 1));
            gain -= mulq15(gain, d->c_bred[g]);
            next[g] = mulq15(val, gain);
            pmsrc[g] = mulq15(val, gain > 8191 ? 32767 : gain * 4);
            d->c_pmlp[g] += (pmsrc[g] - d->c_pmlp[g]) >> 1;
            pmsrc[g] = d->c_pmlp[g];
            sum_l += next[g];
            d->ph[0][g] += st[g] - (bi >> 1);
            if (bi) {
                uint32_t phr = d->ph[1][g] + (uint32_t)pm * 32768u;
                int32_t vr = sine_i(phr);
                sum_r += mulq15(vr, gain);
                d->ph[1][g] += st[g] + (bi >> 1);
            }
        }
        for (g = 0; g < 4u; g++)
            d->prev[0][g] = pmsrc[g];
        x = drone_div2s(sum_l, 2);
        hp = x - d->dci[0] + d->dco[0] - drone_div2s(d->dco[0], 9);
        d->dci[0] = x;
        d->dco[0] = hp;
        d->low[0] += (int32_t)(((int64_t)(hp - d->low[0]) * g1) >> 15);
        yl = soft_knee(d->low[0], 16000);
        if (bi) {
            int32_t xr = drone_div2s(sum_r, 2);
            int32_t hpr = xr - d->dci[1] + d->dco[1] - drone_div2s(d->dco[1], 9);
            d->dci[1] = xr;
            d->dco[1] = hpr;
            d->low[1] += (int32_t)(((int64_t)(hpr - d->low[1]) * g1) >> 15);
            yr = soft_knee(d->low[1], 16000);
            sd[i] += mulq15(yl - yr, a);
            out[i] += mulq15(yl + yr, a);
        } else {
            out[i] += mulq15(yl * 2, a);
        }
    }
    (void)p;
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
    if (p[P_E2] >= 3) {
        drone_cell_render(dm, p, m, out, n, tg, fq, bi);
        return;
    }
    int32_t g1 = 128 + ((d->ctl[DR_TONE] * 30236) >> 15);
    uint32_t rate = 1461u + (((uint32_t)d->ctl[DR_DRF] * 9u) >> 5);
    for (i = 0; i < n; i++) {
        int32_t a = mulq15(amp_at(m, i), VOICE_FS), yl;
        int ctl_chg = 0;
        for (e = 0; e < DR_NC; e++) {
            if (d->ctl[e] != tg[e]) {
                d->ctl[e] = drone_follow(d->ctl[e], tg[e]);
                ctl_chg = 1;
            }
        }
        if (ctl_chg) {
            rate = 1461u + (((uint32_t)d->ctl[DR_DRF] * 9u) >> 5);
            g1 = 128 + ((d->ctl[DR_TONE] * 30236) >> 15);
        }
        for (g = 0; g < 4u; g++) {
            uint32_t q = d->dph[g] >> 16;
            int32_t tri = q < 32768u ? (int32_t)q * 2 - 32768 : 98303 - (int32_t)q * 2;
            int32_t s;
            if (d->inc[g] != fq[g])
                d->inc[g] = drone_follow(d->inc[g], fq[g]);
            s = d->inc[g] + (((d->inc[g] >> 16) * mulq15(tri, d->ctl[DR_DRF])) >> 7);
            st[g] = (uint32_t)clamp(s, 0, DRONE_MAXINC);
            d->dph[g] += (rate * (8u + g)) >> 3;
        }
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
    {"STILL AIR",  {  0,  12, 0,  18,  32,  76,   0, 0}, { 82,  90, 112,  96}, 0, 1, FX(0,  0, 20, 60), PAT(5)},
    {"OPEN FIFTH", {127,  28, 0,  28,  24,  88,   0, 0}, { 76,  88, 116,  94}, 0, 1, FX(0,  0, 20, 60), PAT(5)},
    {"SLOW CHAIN", { 72,  54, 1,  48,  64,  62,   0, 0}, { 90,  96, 120, 104}, 0, 1, FX(0, 20,  0, 70), PAT(5)},
    {"DARK RING",  {108,  78, 2,  74,  48,  42,   0, 0}, { 72,  92, 110, 100}, 0, 1, FX(0,  0, 30, 80), PAT(5)},
    {"SWARM",      {  8,  42, 0,  40,  90,  80,   0, 0}, { 84,  94, 118, 108}, 0, 1, FX(0, 30,  0, 60), PAT(5)},
    {"THETA",      {  0,   0, 0,   0,   0, 100,  91, 0}, { 80,  60, 127,  90}, 0, 1, FX(0,  0,  0, 30), PAT(5)},
    {"ALPHA",      {  0,  20, 2,   0,  10,  90, 101, 0}, { 80,  60, 127,  90}, 0, 1, FX(0,  0,  0, 40), PAT(5)},
    {"DELTA",      { 64,  10, 1,  10,  10,  70,  70, 0}, { 90,  60, 127, 100}, 0, 1, FX(0,  0,  0, 40), PAT(5)},
    {"GAMMA",      {  0,   0, 0,  20,   0, 110, 127, 0}, { 60,  60, 127,  80}, 0, 1, FX(0,  0,  0, 20), PAT(5)},
    /* Caravel 1.2.2 CELL mode presets (indices 9..19) */
    {"CELL AIR",   {127,  63, 3,   2,  80,  75,   0, 0}, { 96,  90, 118, 110}, 0, 1, FX(0,  0, 20, 65), PAT(5)},
    {"CELL CHN",   { 68,   0, 4,   0,  19,  35,   0, 0}, { 84,  90, 112, 100}, 0, 1, FX(0,  0, 20, 60), PAT(5)},
    {"CELL RNG",   { 31, 107, 5,  20,  33,  31,   0, 0}, { 70,  90, 108,  92}, 0, 1, FX(0,  0, 25, 65), PAT(5)},
    {"GLASS CHIR", {  0,  91, 3,  89,  53, 127,   0, 0}, {100,  90, 118, 112}, 0, 1, FX(0, 12, 24, 70), PAT(5)},
    {"TIDE",       { 78,  24, 5,   0,  23,  59,   0, 0}, {105,  90, 120, 115}, 0, 1, FX(0, 10, 20, 75), PAT(5)},
    {"IRON BELLS", {113, 127, 5,  47,  14, 103,   0, 0}, { 40, 100, 100, 110}, 0, 1, FX(0,  0, 30, 70), PAT(5)},
    {"SUB FOG",    {  0,   8, 4,  70, 127,  15,   0, 0}, { 95,  90, 125, 100}, 0, 1, FX(0,  0, 20, 70), PAT(5)},
    {"CELL SWARM", { 30,  42, 3,  88, 123,  63,   0, 0}, { 80,  90, 112,  90}, 0, 1, FX(0, 15, 20, 60), PAT(5)},
    {"STATIC",     { 15, 127, 3,  90,  13, 120,   0, 0}, { 75,  90, 112,  95}, 0, 1, FX(0,  0, 25, 65), PAT(5)},
    {"RUST",       { 75,  70, 5, 102,  45, 127,   0, 0}, { 60,  90, 110, 100}, 0, 1, FX(0,  0, 20, 60), PAT(5)},
    {"MOON PULSE", {  0,  89, 5,   0,  19,  26,   0, 0}, { 85,  90, 115, 105}, 0, 1, FX(0,  0, 30, 75), PAT(5)},
};

static const engine_t ENG_DRONE = {
    .name = "DRONE",
    .page_title = {"NETWORK", "MOVE"},
    .edit = {
        PU("SPREAD", F_PCT,   0, 127,  0, 0),
        PU("COUPLE", F_PCT,   0, 127, 12, 0),
        PN("TOPO",   F_ENUM,  0, 5,    0, N_DRONE_TOPO),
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
