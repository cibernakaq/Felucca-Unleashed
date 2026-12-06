/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Engine #51 PHYS 2 (WGUIDE) — Lote C (v0.27):
 *   Polyphonic Extended Physical Modeling Waveguide + Modal + Acoustic Body Synthesizer
 *   4 Physical Topologies:
 *     0 STR BOW - Nonlinear McIntyre-Smith stick-slip bowed string (continuous sustain)
 *     1 AIR JET - Breath + delayed tanh edge-tone jet flute / bamboo pipe
 *     2 PLUCK+  - Dispersion-allpass stiff plucked string + bridge pickup comb
 *     3 BAR/BEL - Mallet-excited waveguide + 4-mode inharmonic bar/bell bank
 *   Plus shared Acoustic Body Resonator (.post) & Sympathetic String Coupling */
#ifndef UNLEASHED_ENG_WGUIDE_C
#define UNLEASHED_ENG_WGUIDE_C

#define WG_POLY  8u
#define WG_DLEN  1536u
#define WG_SYM_N 512u

enum { WG_BOW = 0, WG_JET, WG_PLK, WG_BAR, WG_MOD_N };
static const char *const N_WG_MODEL[WG_MOD_N] = { "STRBOW", "AIRJET", "PLUCK+", "BARBEL" };

typedef struct {
    int32_t ap_x, ap_y;
    int32_t lp_z, dc_x, dc_y;
    int32_t jet_lp;
    int32_t bar_s1[4], bar_s2[4];
    int32_t bow_vel;
    uint32_t wp, ex_rem, rng;
} wg_vst_t;

typedef struct {
    int16_t  dl[WG_POLY][WG_DLEN];
    wg_vst_t vst[WG_POLY];
    int16_t  sym[WG_SYM_N];
    uint32_t sym_wp;
    int32_t  body_b1[3], body_b2[3];
    int32_t  sym_lp;
    uint32_t tail_env;
} wg_mem_t;
ENG_MEM_FITS("PHYS 2", sizeof(wg_mem_t));

static inline uint32_t wg_rng(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *s = x;
    return x;
}

static inline int32_t wg_bow_pump(int32_t y_ac, int32_t target_amp, int32_t drive)
{
    /* Positive small-signal regeneration + smooth kinetic saturation -> stable Helmholtz limit cycle */
    int32_t ay = y_ac < 0 ? -y_ac : y_ac;
    int32_t norm = (ay * 128) / (target_amp > 256 ? target_amp : 256);
    int32_t denom = 256 + ((norm * norm) >> 6);
    int32_t pump = (y_ac * drive) / (denom > 32 ? denom : 32);
    /* Asymmetric bow rosin 2nd-harmonic bite (zero DC mean) */
    int32_t bite = ((y_ac * (ay - (target_amp >> 2))) >> 17);
    return clamp(pump + (bite >> 2), -12000, 12000);
}

static void wg_note_on(track_t *t, voice_t *v)
{
    uint32_t p = (uint32_t)(t - trk);
    wg_mem_t *wm = (wg_mem_t *)ENG_MEM(p);
    uint32_t vi = (uint32_t)(v - t->v);
    if (vi >= WG_POLY) return;
    wg_vst_t *st = &wm->vst[vi];
    int model = clamp(t->p[P_E0], 0, WG_MOD_N - 1);
    uint32_t i;

    st->rng = (v->age * 2654435761u) ^ ((uint32_t)v->note * 40503u) ^ 0xA55A1234u;
    int32_t d_q8 = (int32_t)((1ULL << 40) / (pitch_inc(v->pitch16) ? pitch_inc(v->pitch16) : 65536u));
    uint32_t ex_len = (uint32_t)clamp(d_q8 >> 8, 24, 1200);

    if (model == WG_PLK || model == WG_BAR) {
        for (i = 0; i < WG_DLEN; i++) wm->dl[vi][i] >>= 2;
    } else {
        /* Continuous models seed warm initial cycle so bow bite / flute breath speaks immediately */
        int32_t seed_amp = (model == WG_BOW) ? 14000 : 10000;
        for (i = 0; i < ex_len && i < WG_DLEN; i++) {
            int32_t ramp = (int32_t)((i * 2u * (uint32_t)seed_amp) / (ex_len ? ex_len : 1u)) - seed_amp;
            int32_t nz = ((int32_t)(wg_rng(&st->rng) & 4095u) - 2048);
            int32_t idx = (int32_t)st->wp - (int32_t)i;
            while (idx < 0) idx += (int32_t)WG_DLEN;
            wm->dl[vi][idx] = (int16_t)clamp(ramp + nz, -28000, 28000);
        }
    }
    st->ap_x = st->ap_y = 0;
    st->lp_z = st->dc_x = st->dc_y = st->jet_lp = 0;
    for (i = 0; i < 4u; i++) st->bar_s1[i] = st->bar_s2[i] = 0;

    st->ex_rem = (model == WG_PLK) ? ex_len : (model == WG_BAR ? clamp(128 - t->p[P_E1], 16, 160) : 64u);
    st->bow_vel = 0;

    /* Pre-seed KS/Mallet burst right into the delay line for instant snappy transient */
    if (model == WG_PLK || model == WG_BAR) {
        uint32_t pos = (uint32_t)clamp((t->p[P_E3] * (int32_t)ex_len) >> 8, 2, (int32_t)(ex_len - 1u));
        int32_t b_gain = (model == WG_PLK) ? (140 + ((t->p[P_E1] * 3) >> 2)) : (120 + ((t->p[P_E1] * 3) >> 2));
        int32_t prev = 0;
        for (i = 0; i < ex_len && i < WG_DLEN; i++) {
            int32_t nz = (int32_t)(wg_rng(&st->rng) & 0xFFFFu) - 32768;
            prev = prev + (((nz - prev) * (1000 + t->p[P_E1] * 14)) >> 12);
            int32_t shaped = prev - (i >= pos ? (prev >> 1) : 0);
            int32_t idx = (int32_t)st->wp - (int32_t)i;
            while (idx < 0) idx += (int32_t)WG_DLEN;
            wm->dl[vi][idx] = (int16_t)clamp((wm->dl[vi][idx] + ((shaped * b_gain) >> 8)), -18000, 18000);
        }
        int32_t imp = (11000 * b_gain) >> 7;
        for (i = 0; i < 4u; i++) st->bar_s1[i] += imp >> (i > 1u ? 1u : 0u);
    }
    v->s[0] = 1;
}

static void wg_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t p = (uint32_t)(t - trk);
    wg_mem_t *wm = (wg_mem_t *)ENG_MEM(p);
    uint32_t vi = (uint32_t)(v - t->v);
    if (vi >= WG_POLY) return;
    wg_vst_t *st = &wm->vst[vi];
    int16_t *dl = wm->dl[vi];

    int model = clamp(t->p[P_E0], 0, WG_MOD_N - 1);
    int32_t exct = clamp(t->p[P_E1], 0, 127);
    int32_t disp = clamp(t->p[P_E2], 0, 127);
    int32_t pos_p = clamp(t->p[P_E3], 0, 127);
    int32_t damp_p = clamp((t->p[P_E4] + ((m->cutoff >> 8) - 64) / 2), 0, 127);
    int32_t timb = clamp(((m->shape >> 8) + t->p[P_E5]) >> 1, 0, 127);
    int32_t symp = clamp(t->p[P_E7], 0, 127);

    /* Exact fractional delay in Q8 from vmod pitch phase increment */
    uint32_t inc = m->inc ? m->inc : 65536u;
    uint32_t d_q8 = (uint32_t)clamp((int32_t)((1ULL << 40) / inc), 10u << 8, (WG_DLEN - 4u) << 8);
    if (model == WG_JET) d_q8 = clamp(d_q8 >> 1, 8u << 8, (WG_DLEN - 4u) << 8); /* open-closed/octave bore balance */

    /* Allpass dispersion coefficient Q14 */
    int32_t ap_a = (disp * 11000) / 127;
    /* One-pole loop lowpass: higher damp_p = brighter sustain */
    int32_t lp_g = 3600 + ((damp_p * 12000) / 127);
    if (lp_g > 15800) lp_g = 15800;
    /* Feedback decay: continuous models high while gate down; release attenuates cleanly */
    int32_t fb_q14 = (model == WG_BOW || model == WG_JET)
        ? (v->gate ? 16260 : 15600)
        : (16180 + (symp * 180) / 127);
    if (fb_q14 > 16360) fb_q14 = 16360;

    /* Bar/Bell modal ratios (4 modes interpolated marimba -> gamelan bell via timb) */
    static const uint16_t MAR_R[4] = { 256u, 706u, 1383u, 2286u }; /* 1.0, 2.756, 5.40, 8.93 Q8 */
    static const uint16_t BEL_R[4] = { 256u, 512u, 624u,  986u  }; /* 1.0, 2.0, 2.44, 3.85 Q8 */
    int32_t bar_g[4], bar_q;
    uint32_t k, i;
    bar_q = 16320 - ((127 - damp_p) * 180) / 127;
    for (k = 0; k < 4u; k++) {
        uint32_t ratio = ((uint32_t)MAR_R[k] * (127u - (uint32_t)timb) + (uint32_t)BEL_R[k] * (uint32_t)timb) / 127u;
        uint32_t mf = ((uint64_t)inc * ratio) >> 24; /* Q16 normalized */
        int32_t f = clamp((int32_t)(mf >> 2), 16, 12000);
        bar_g[k] = f;
    }

    int32_t bridge_tap = clamp((int32_t)(((d_q8 >> 8) * (uint32_t)(16 + pos_p)) >> 8), 2, (int32_t)WG_DLEN - 4);
    uint32_t wp = st->wp;

    for (i = 0; i < n; i++) {
        /* Read main fractional delay tap with linear interpolation */
        uint32_t rd_i = (d_q8 >> 8);
        uint32_t frac = d_q8 & 255u;
        uint32_t p0 = (wp + WG_DLEN - rd_i) % WG_DLEN;
        uint32_t p1 = (p0 + WG_DLEN - 1u) % WG_DLEN;
        int32_t y_dl = ((int32_t)dl[p0] * (int32_t)(256u - frac) + (int32_t)dl[p1] * (int32_t)frac) >> 8;

        /* Pickup comb tap at bridge position */
        uint32_t pc_i = (wp + WG_DLEN - (uint32_t)bridge_tap) % WG_DLEN;
        int32_t y_pick = (y_dl * 3 - (int32_t)dl[pc_i]) >> 2;

        /* Loop lowpass + first-order allpass dispersion */
        st->lp_z += ((y_dl - st->lp_z) * lp_g) >> 14;
        int32_t ap_in = st->lp_z;
        int32_t ap_out = ((-ap_a * ap_in) >> 14) + st->ap_x + ((ap_a * st->ap_y) >> 14);
        st->ap_x = ap_in;
        st->ap_y = clamp(ap_out, -32000, 32000);

        /* DC blocker */
        int32_t dc = st->ap_y - st->dc_x + ((st->dc_y * 16300) >> 14);
        st->dc_x = st->ap_y;
        st->dc_y = clamp(dc, -32000, 32000);
        int32_t loop_s = (st->dc_y * fb_q14) >> 14;

        /* Excitation injection per topology (limit-cycle sustained bow & air-jet) */
        int32_t ex = 0;
        int32_t nz = (int32_t)(wg_rng(&st->rng) & 0xFFFFu) - 32768;
        if (model == WG_BOW) {
            if (v->gate) {
                int32_t amp_tgt = 6500 + exct * 110;
                int32_t drv = 10 + (exct >> 3) + (timb >> 4);
                ex = wg_bow_pump(y_pick, amp_tgt, drv) + ((nz * (20 + timb)) >> 11);
            }
            loop_s = softclip(clamp(loop_s + ex, -32767, 32767));
        } else if (model == WG_JET) {
            if (v->gate) {
                int32_t amp_tgt = 5500 + exct * 95;
                int32_t inv_loop = -((loop_s * 15950) >> 14);
                st->jet_lp += ((inv_loop - st->jet_lp) * 7200) >> 14;
                int32_t drv = 14 + (exct >> 3) + (disp >> 4);
                ex = wg_bow_pump(st->jet_lp, amp_tgt, drv) + ((nz * (48 + exct * 2)) >> 10);
                loop_s = softclip(clamp(inv_loop + ex, -32767, 32767));
            } else {
                loop_s = softclip(clamp(-((loop_s * 15400) >> 14), -32767, 32767));
            }
        } else {
            /* PLUCK+ and BAR/BEL smoothed tapered noise excitation during initial strike burst */
            if (st->ex_rem > 0u) {
                int32_t taper = (int32_t)(st->ex_rem > 32u ? 32u : st->ex_rem);
                st->ex_rem--;
                ex = (((nz * (24 + (exct >> 1))) >> 11) * taper) >> 5;
            }
            loop_s = softclip(clamp(loop_s + ex, -32767, 32767));
        }

        dl[wp] = (int16_t)clamp(loop_s, -32000, 32000);
        wp = (wp + 1u) % WG_DLEN;

        int32_t dry = y_pick;
        if (model == WG_BAR) {
            /* Mix 4-mode resonant bar/bell bank driven by waveguide impulse */
            int32_t b_acc = 0;
            int32_t drv = y_dl >> 1;
            for (k = 0; k < 4u; k++) {
                int32_t s1 = st->bar_s1[k] + (((drv - ((st->bar_s2[k] * bar_g[k]) >> 14)) * bar_g[k]) >> 14);
                int32_t s2 = st->bar_s2[k] + ((s1 * bar_g[k]) >> 14);
                st->bar_s1[k] = clamp((s1 * bar_q) >> 14, -32000, 32000);
                st->bar_s2[k] = clamp((s2 * bar_q) >> 14, -32000, 32000);
                b_acc += st->bar_s2[k] >> (k == 0u ? 0 : 1);
            }
            dry = (dry * (127 - (timb >> 1)) + b_acc * (80 + (timb >> 1))) >> 7;
        }
        /* Healthy musical level normalization into host ADSR + ModMatrix ramp */
        dry = (dry * 3) >> 1;
        out[i] += voice_amp(softclip(dry), m, i);
    }
    st->wp = wp;
}

static uint32_t wg_post(track_t *t, int32_t *out, uint32_t n)
{
    uint32_t p = (uint32_t)(t - trk);
    wg_mem_t *wm = (wg_mem_t *)ENG_MEM(p);
    int32_t body = clamp(t->p[P_E6], 0, 127);
    int32_t symp = clamp(t->p[P_E7], 0, 127);
    uint32_t i;
    int active = 0;

    if (!body && !symp) return 0u;
    /* 3-mode wooden/metallic body frequencies + sympathetic tail */
    static const int32_t B_G[3] = { 1600, 3700, 8100 };
    static const int32_t B_Q[3] = { 15400, 15100, 14600 };
    int32_t sym_g = (symp * 9500) / 127;
    int32_t sym_tap = 140 + (clamp(t->p[P_E3], 0, 127) * 2);

    for (i = 0; i < n; i++) {
        int32_t x = clamp(out[i], -65535, 65535);
        int32_t acc = x;

        if (symp) {
            uint32_t r = (wm->sym_wp + WG_SYM_N - (uint32_t)sym_tap) % WG_SYM_N;
            int32_t sy = wm->sym[r];
            wm->sym_lp += ((sy - wm->sym_lp) * 9000) >> 14;
            int32_t nw = clamp((x >> 2) + ((wm->sym_lp * sym_g) >> 14), -30000, 30000);
            wm->sym[wm->sym_wp] = (int16_t)nw;
            wm->sym_wp = (wm->sym_wp + 1u) % WG_SYM_N;
            acc += (sy * symp) >> 7;
        }
        if (body) {
            int32_t b_sum = 0, k;
            for (k = 0; k < 3; k++) {
                int32_t b1 = wm->body_b1[k] + ((((acc >> 2) - wm->body_b2[k]) * B_G[k]) >> 14);
                int32_t b2 = wm->body_b2[k] + ((b1 * B_G[k]) >> 14);
                wm->body_b1[k] = clamp((b1 * B_Q[k]) >> 14, -32000, 32000);
                wm->body_b2[k] = clamp((b2 * B_Q[k]) >> 14, -32000, 32000);
                b_sum += wm->body_b1[k];
            }
            acc = acc + ((b_sum * body) >> 8);
        }
        out[i] = clamp(acc, -65535, 65535);
        int32_t ax = out[i] < 0 ? -out[i] : out[i];
        if (ax > 24) active = 1;
    }
    wm->tail_env = active ? 1u : 0u;
    return active ? 1u : 0u;
}

static const preset_t PHYS2_PRESETS[] = {
    /* MODEL, EXCT, DISP, POS, DAMP, TIMB, BODY, SYMP | {A D S R}, fenv, mono, FX */
    {"INIT",      {WG_PLK, 80,  24, 32, 92,  48,  64, 24}, { 0, 72,  64, 34}, 16, 0, FX(0,  0,  0,  0), PAT(3)},
    {"SOLO CELO", {WG_BOW, 88,  18, 26, 78,  42,  96, 36}, {32, 86, 118, 48}, 18, 1, FX(0, 14, 16, 44), PAT(4)},
    {"VIOLN BOW", {WG_BOW, 96,  22, 20, 94,  58,  84, 28}, {28, 84, 116, 42}, 22, 0, FX(0, 18, 18, 48), PAT(4)},
    {"ERHU SILK", {WG_BOW, 92,  30, 18, 88,  72,  76, 40}, {24, 80, 120, 44}, 24, 1, FX(0, 16, 28, 52), PAT(4)},
    {"SHAKUHACH", {WG_JET, 94,  34, 48, 82,  68,  62, 20}, {18, 78, 112, 38}, 20, 1, FX(0, 10, 32, 58), PAT(4)},
    {"CONCRT FL", {WG_JET, 84,  24, 40, 92,  44,  54, 18}, {14, 76, 116, 36}, 16, 0, FX(0, 12, 22, 46), PAT(3)},
    {"BAMBOO PP", {WG_JET, 78,  42, 60, 72,  80,  88, 32}, {10, 74, 108, 34}, 14, 0, FX(0, 18, 28, 44), PAT(6)},
    {"NYLON GTR", {WG_PLK, 68,  14, 44, 74,  36,  92, 22}, { 0, 68,  32, 42}, 18, 0, FX(0,  8, 18, 36), PAT(3)},
    {"12-STRING", {WG_PLK, 86,  38, 28, 98,  64,  78, 72}, { 0, 74,  28, 48}, 24, 0, FX(0, 26, 20, 38), PAT(3)},
    {"SITAR SYM", {WG_PLK, 92,  62, 16, 94,  88,  68, 98}, { 0, 78,  36, 54}, 26, 1, FX(4, 12, 26, 44), PAT(4)},
    {"KOTO PLK2", {WG_PLK, 96,  48, 22, 90,  76,  72, 64}, { 0, 64,  18, 38}, 28, 0, FX(0, 14, 24, 42), PAT(3)},
    {"HARPSCHRD", {WG_PLK, 108, 44, 12, 112, 74,  60, 34}, { 0, 70,  16, 28}, 30, 0, FX(0, 10, 14, 30), PAT(13)},
    {"BOWD BASS", {WG_BOW, 98,  12, 34, 62,  32, 108, 44}, {26, 82, 116, 40}, 20, 1, FX(6,  8, 10, 26), PAT(8)},
    {"GAMELAN 2", {WG_BAR, 102, 54, 40, 96,  96,  48, 52}, { 0, 82,  14, 68}, 22, 0, FX(0, 20, 30, 56), PAT(7)},
    {"MARIMBA W", {WG_BAR, 72,  18, 56, 70,  18,  98, 20}, { 0, 58,   8, 36}, 16, 0, FX(0,  8, 20, 34), PAT(6)},
    {"JAZZ VIBE", {WG_BAR, 82,  28, 46, 86,  44,  62, 36}, { 0, 76,  18, 56}, 18, 0, FX(0, 24, 26, 44), PAT(6)},
    {"TIBET BWL", {WG_BOW, 76,  68, 50, 98,  84,  44, 88}, {38, 92, 110, 78}, 12, 0, FX(0, 28, 34, 68), PAT(5)},
    {"TUBL BELL", {WG_BAR, 112, 62, 32, 104, 108, 38, 60}, { 0, 88,  12, 74}, 24, 0, FX(0, 18, 32, 64), PAT(7)},
    {"KALIMBA 2", {WG_BAR, 78,  22, 38, 80,  30,  94, 28}, { 0, 52,  10, 32}, 14, 0, FX(0, 12, 24, 40), PAT(3)},
    {"HURDY DRN", {WG_BOW, 102, 46, 20, 84,  78,  86, 86}, {16, 88, 122, 46}, 20, 0, FX(8, 22, 18, 42), PAT(5)},
    {"GLASS FL",  {WG_JET, 88,  48, 36, 106, 56,  40, 56}, {24, 86, 112, 62}, 16, 0, FX(0, 26, 36, 62), PAT(5)},
    {"PEDAL STL", {WG_PLK, 76,  32, 42, 88,  40,  72, 68}, {12, 84,  68, 52}, 18, 0, FX(0, 30, 32, 54), PAT(4)},
    {"BOTTLE BW", {WG_JET, 70,  16, 64, 68,  34,  90, 24}, {10, 74, 110, 38}, 14, 0, FX(0, 10, 26, 48), PAT(6)},
    {"ICE CELST", {WG_BAR, 88,  42, 26, 108, 92,  32, 48}, { 0, 74,  14, 64}, 22, 0, FX(0, 22, 34, 60), PAT(7)},
    {"UL HELMHZ", {WG_BOW, 96,  28, 22, 94,  68,  96, 68}, {24, 88, 118, 56}, 20, 0, FX(0, 26, 30, 62), PAT(5)},
    {"UL SHKCLD", {WG_JET, 94,  38, 42, 88,  72,  76, 48}, {20, 86, 116, 54}, 18, 0, FX(0, 24, 32, 64), PAT(4)},
};

static const engine_t ENG_PHYS2 = {
    .name = "PHYS 2",
    .page_title = {"WAVEGUIDE", "BODY / SYM"},
    .edit = {
        {"MODEL", F_ENUM, 0, WG_MOD_N - 1, WG_PLK, N_WG_MODEL, 0},
        {"EXCT",  F_PCT,  0, 127, 80, 0, 0},
        {"DISP",  F_PCT,  0, 127, 24, 0, 0},
        {"POS",   F_PCT,  0, 127, 32, 0, 0},
        {"DAMP",  F_PCT,  0, 127, 92, 0, 0},
        {"TIMB",  F_PCT,  0, 127, 48, 0, 0},
        {"BODY",  F_PCT,  0, 127, 64, 0, 0},
        {"SYMP",  F_PCT,  0, 127, 24, 0, 0},
    },
    .presets = PHYS2_PRESETS,
    .npresets = NELEM(PHYS2_PRESETS),
    .knob = {P_E1, P_E4, P_E6, P_E7},
    .poly = WG_POLY,
    .keep = 0,
    .note_on = wg_note_on,
    .render = wg_render,
    .mem = (uint16_t)sizeof(wg_mem_t),
    .post = wg_post,
};

#endif /* UNLEASHED_ENG_WGUIDE_C */
