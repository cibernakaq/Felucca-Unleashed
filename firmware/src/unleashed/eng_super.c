/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Thiago Goncalves (Jangada), Leo Kuroshita, Optimist contributors */
/* SUPER: polyphonic 7-saw superwave per voice (JP-8000 style, Jangada via Optimist).
 * EDIT 1 (SAW): SUPR, SDTN, MIX, DRFT   EDIT 2 (TONE): SUB, CUT, RES, FTYP */
static const char *const N_SUPER_FTYP[] = {"LP12", "LP24", "BP", "HP"};

AINL int32_t super_k(int32_t reso) { return 8192 - reso * 7600 / 127; }

static int32_t super_side_svf[NPART][NVOICE][4];

static void super_note_on(track_t *t, voice_t *v)
{
    uint32_t part = (uint32_t)(t - trk) % NPART;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    if (!v->env && !v->env_out) {
        v->ph[0] = 0;
        v->ph[2] = 0;
        super_side_svf[part][vi][0] = super_side_svf[part][vi][1] = 0;
        super_side_svf[part][vi][2] = super_side_svf[part][vi][3] = 0;
    }
    v->s[0] = v->s[1] = 0;
    v->s[4] = v->s[5] = 0;
    v->s[6] = 0;
    v->s[3] = 0;
    if (!v->s[2])
        v->s[2] = 0x1234567 + (int32_t)v->age;
}

static uint8_t super_nv;
static void super_block(track_t *t)
{
    (void)t;
    super_nv = (uint8_t)voices_busy();
}

AINL uint32_t super_copies(uint32_t want)
{
    if (want > 6u)
        want = 6u;
    if (want > 4u && super_nv > 12u)
        want = 4u;
    if (want > 2u && super_nv > 20u)
        want = 2u;
    return want;
}

static void super_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    static const uint32_t COPY_PH[6] = {0x2B7E1516u, 0x9E3779B9u, 0x6A09E667u, 0xBB67AE85u, 0x3C6EF372u, 0xA54FF53Au};
    static const int8_t COPY_AT[6] = {1, -1, 2, -2, 3, -3};
    static const int16_t COPY_PAN[6] = {10923, -10923, 18204, -18204, 24576, -24576};
    const int16_t *p = t->p;
    uint32_t part = (uint32_t)(t - trk) % NPART, vi = (uint32_t)(v - t->v) % NVOICE;
    uint32_t ncopy = super_copies((uint32_t)clamp(p[P_E0], 0, 6)), ftyp = (uint32_t)p[P_E7], i, k;
    int32_t sd = p[P_E1], gc = p[P_E2] * 258, drift = p[P_E3], sg = p[P_E4] * 200;
    int32_t cut = (p[P_E5] << 8) + m->cutoff + (64 * (v->pitch16 - 60 * 16) >> 4);
    int32_t kq = super_k(p[P_E6]), cg, gcg;
    uint32_t inc = m->inc, dinc, subinc, cph[6], cinc[6];
    int32_t cs[CTL], cs_side[CTL], sb[CTL];
    uint32_t ph0 = v->ph[0], spr = v->ph[2], sph = (uint32_t)v->s[6];
    int32_t ic1 = v->s[0], ic2 = v->s[1], jc1 = v->s[4], jc2 = v->s[5], nst = v->s[2], dft = v->s[3];
    tsvf_t flt;
    if (n > CTL)
        n = CTL;
    if (drift)
        inc = fine_inc(inc, super_drift(&dft, &nst, drift));
    sd = clamp(sd, 0, 127);
    dinc = (inc >> 16) * (uint32_t)(sd * 60 * 2367 * 16 / (127 * 3 * 1000));
    subinc = inc >> 1;
    cg = (32767 * 1024) / (1024 + (((int32_t)ncopy * gc) >> 5));
    gcg = mulq15(gc, cg);
    for (k = 0; k < ncopy; k++) {
        cph[k] = ph0 + (uint32_t)(int32_t)COPY_AT[k] * spr + COPY_PH[k];
        cinc[k] = inc + (uint32_t)(int32_t)COPY_AT[k] * dinc;
    }
    tsvf_coef(&flt, cut, p[P_E6]);
    if (ncopy) {
        uint32_t ph = cph[0], ci = cinc[0];
        int32_t pan0 = COPY_PAN[0];
        for (i = 0; i < n; i++, ph += ci) {
            int32_t sw = osc_saw(ph, ci);
            cs[i] = sw;
            cs_side[i] = mulq15(sw, pan0);
        }
        for (k = 1; k < ncopy; k++) {
            int32_t pank = COPY_PAN[k];
            for (i = 0, ph = cph[k], ci = cinc[k]; i < n; i++, ph += ci) {
                int32_t sw = osc_saw(ph, ci);
                cs[i] += sw;
                cs_side[i] += mulq15(sw, pank);
            }
        }
    }
    for (i = 0; i < n; i++) {
        int32_t s = mulq15(osc_saw(ph0, inc), cg);
        if (ncopy)
            s += ((cs[i] >> 2) * gcg) >> 13;
        ph0 += inc;
        if (sg) {
            s += mulq15(osc_pulse(sph, subinc, 0x80000000u), sg);
            sph += subinc;
        }
        sb[i] = s;
    }
    if (ncopy && gcg) {
        int32_t *vside = ul_voice_side_ptr();
        int32_t sc1 = super_side_svf[part][vi][0], sc2 = super_side_svf[part][vi][1];
        int32_t sj1 = super_side_svf[part][vi][2], sj2 = super_side_svf[part][vi][3];
        for (i = 0; i < n; i++) {
            int32_t s = sb[i], y, bp;
            int32_t sd_in = ((cs_side[i] >> 2) * gcg) >> 13;
            int32_t ys, bps;
            int32_t amp = amp_at(m, i);
            y = tsvf_tick(&flt, s >> 1, &ic1, &ic2, &bp);
            ys = tsvf_tick(&flt, sd_in >> 1, &sc1, &sc2, &bps);
            if (ftyp == 1) {
                y = tsvf_lp(&flt, clamp(y, -100000, 100000), &jc1, &jc2);
                ys = tsvf_lp(&flt, clamp(ys, -100000, 100000), &sj1, &sj2);
            } else if (ftyp == 2) {
                y = bp;
                ys = bps;
            } else if (ftyp == 3) {
                y = (s >> 1) - ((kq * bp) >> 12) - y;
                ys = (sd_in >> 1) - ((kq * bps) >> 12) - ys;
            }
            y = soft_knee(y, 16000);
            ys = soft_knee(ys, 16000);
            out[i] += VOICE_OUT(y << 1, amp, 1);
            vside[i] = VOICE_OUT(ys << 1, amp, 1);
        }
        super_side_svf[part][vi][0] = sc1;
        super_side_svf[part][vi][1] = sc2;
        super_side_svf[part][vi][2] = sj1;
        super_side_svf[part][vi][3] = sj2;
        ul_voice_side_commit();
    } else {
        for (i = 0; i < n; i++) {
            int32_t s = sb[i], y, bp;
            y = tsvf_tick(&flt, s >> 1, &ic1, &ic2, &bp);
            if (ftyp == 1)
                y = tsvf_lp(&flt, clamp(y, -100000, 100000), &jc1, &jc2);
            else if (ftyp == 2)
                y = bp;
            else if (ftyp == 3)
                y = (s >> 1) - ((kq * bp) >> 12) - y;
            y = soft_knee(y, 16000);
            out[i] += VOICE_OUT(y << 1, amp_at(m, i), 1);
        }
    }
    v->ph[0] = ph0;
    v->ph[2] = spr + dinc * n;
    v->s[0] = ic1;
    v->s[1] = ic2;
    v->s[2] = nst;
    v->s[3] = dft;
    v->s[4] = jc1;
    v->s[5] = jc2;
    v->s[6] = (int32_t)sph;
}

static const preset_t SUPER_PRESETS[] = {
    /* {SUPR, SDTN, MIX, DRFT, SUB, CUT, RES, FTYP}, {A D S R}, fenv, mono */
    {"SUPER LEAD", {6,  40,  80, 12,  0, 100, 18, 0}, { 2, 80, 110,  50}, 12, 1, FX( 0, 20, 40, 45), PAT(4)},
    {"SUPER PAD",  {6,  56,  90, 30,  0,  64, 12, 1}, {90, 90, 118, 100},  8, 0, FX( 0, 50, 25, 80), PAT(5)},
    {"SUPER CHRD", {6,  44,  85,  8,  0,  70, 22, 0}, { 0, 72,  70,  40}, 30, 0, FX( 0, 25, 45, 50), PAT(6)},
    {"SUPER PLCK", {4,  29,  70,  0,  0,  60, 30, 0}, { 0, 82,  24,  50}, 40, 0, FX( 0, 15, 50, 40), PAT(3)},
    {"HOOVER SAW", {6, 102, 100, 20, 70,  92, 20, 0}, { 6, 70, 110,  40},  0, 1, FX(35, 40, 20, 30), PAT(1)},
    {"UL OTT LD",  {5,  64,  68, 16, 42, 104, 34, 1}, { 0, 76, 118,  36}, 26, 0, FX( 6, 28, 24, 42), PAT(4)},
    {"UL XFM SP",  {7,  48,  84, 24, 18,  96, 40, 0}, {12, 84, 112,  54}, 22, 0, FX( 0, 32, 30, 56), PAT(5)},
};

static const engine_t ENG_SUPER = {
    .name = "SUPER",
    .page_title = {"SAW", "TONE"},
    .edit = {
        PU("SUPR", F_INT,    0, 6,     6, 0),
        PU("SDTN", F_PCT,    0, 127,  34, 0),
        PU("MIX",  F_PCT,    0, 127,  80, 0),
        PU("DRFT", F_PCT,    0, 127,  10, 0),
        PU("SUB",  F_PCT,    0, 127,   0, 0),
        PU("CUT",  F_CUTOFF, 0, 127, 100, 0),
        PU("RES",  F_PCT,    0, 127,  20, 0),
        PN("FTYP", F_ENUM,   0, 3,     0, N_SUPER_FTYP),
    },
    .presets = SUPER_PRESETS,
    .npresets = NELEM(SUPER_PRESETS),
    .knob = {P_E1, P_E5, P_E6, P_REL},
    .keep = 0x73,
    .note_on = super_note_on,
    .render = super_render,
    .block = super_block,
};
