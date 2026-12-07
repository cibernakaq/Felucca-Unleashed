/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host Spectral Aliasing & DSP Frontier Modernization Audit (Lote 1E):
 *   1. Direct A/B spectral comparisons at C6 (1046.5 Hz) / A6 (1760.0 Hz):
 *      - PolyBLAMP ul_osc_tri_blamp(ph, inc) vs naive ul_osc_tri_blamp(ph, 0)
 *      - Interpolated sine_i(ph) vs raw SINE[ph >> 22]
 *      - fm_tanh_adaa1 vs naive fm_tanhf on 3.5x overdriven A6 saw
 *      - hermite4_q15 vs linear interpolation on 256-sample wavetable
 *      - Constant-power Q12 panning (-3 dB center, constant L^2 + R^2)
 *      - VITALIS PADsynth Gaussian-spread spectral mode (VTL_SPCT_PADSNT)
 *   2. High-note C6 / A6 spectral SFDR, click, NaN, and RMS verification across:
 *      ANALOG, BS-MONO, VITALIS, FRODHES, HYPER8, FMX, VA PRO, WHEEL, USER DSP, DRUM, PHYS 2.
 */
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef __GNUC__
#define __attribute__(x)
#endif

#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "felucca_tables.h"
#include "../firmware/bsp/chip/libc.c"
#undef memset
#undef memcpy
#undef memcmp

static struct { volatile uint32_t notes, buttons; } fm1_in;
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
static uint32_t up_pat_count(void) { return 0u; }
static int ul_up_pat_read(uint32_t rank, uint32_t step, uint8_t *note, uint8_t *flags, char *name12)
{
    (void)rank; (void)step; (void)note; (void)flags; (void)name12;
    return 0;
}

#define FELUCCA_OTA 1
#define FELUCCA_FLASH 0
#define FELUCCA_ID "FM-1_100"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) <= (hi) && (n) <= (hi) - (o))
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v1.00"
#endif

#include "../firmware/src/core.h"
#include "../firmware/src/engines.c"
#include "../firmware/src/params.c"
#include "../firmware/src/mod.c"
#include "../firmware/src/voice.c"
#include "../firmware/src/slicer.c"
#include "../firmware/src/fx.c"

static void events_block(uint32_t n) { (void)n; }
static void ts_longform_tick(uint32_t n) { (void)n; (void)up_pat_count; (void)ul_up_pat_read; (void)fm1_delay_ms; }
static void ts_land_push(uint32_t ti, uint8_t note, uint8_t vel) { (void)ti; (void)note; (void)vel; }
static void part_silence_track(uint32_t ti) { (void)ti; }

/* Minimal Mutable Instruments DSP stubs */
void mi_cld_init(void) {}
void mi_cld_clear(void) {}
void mi_cld_process(int32_t m, const int32_t *i, int32_t *wl, int32_t *wr, uint32_t n, float a, float b, float c, float d, float e, float f, float g, int32_t h)
{ (void)m; (void)i; (void)wl; (void)wr; (void)n; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; }
void mi_bds_init(void) {}
void mi_bds_clear(void) {}
void mi_bds_process(int32_t m, const int32_t *i, int32_t *wl, int32_t *wr, uint32_t n, float a, float b, float c, float d, float e, float f, float g, float h, int32_t k)
{ (void)m; (void)i; (void)wl; (void)wr; (void)n; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)k; }
void mi_wrp_reset(uint32_t ti) { (void)ti; }
void mi_wrp_process(uint32_t ti, int32_t ee, const int32_t *in, int32_t *om, int32_t *os, uint32_t n, float a, float b, float c, float nm)
{ (void)ti; (void)ee; (void)in; (void)om; (void)os; (void)n; (void)a; (void)b; (void)c; (void)nm; }
void mi_wrp_vocoder_reset(uint32_t ti) { (void)ti; }
void mi_wrp_vocoder(uint32_t ti, const int32_t *c, const int32_t *m, int32_t *ol, int32_t *or_, uint32_t n, float r, float f, float mg, float cg)
{ (void)ti; (void)c; (void)m; (void)ol; (void)or_; (void)n; (void)r; (void)f; (void)mg; (void)cg; }
void mi_bsv_init(void *mem) { (void)mem; }
void mi_bsv_render(void *mem, int32_t b, int32_t rm, float nm, float wp, float gs, float gsh, float gd, float gw, int32_t fr, float *ol, float *or_, uint32_t n)
{ (void)mem; (void)b; (void)rm; (void)nm; (void)wp; (void)gs; (void)gsh; (void)gd; (void)gw; (void)fr; (void)ol; (void)or_; (void)n; }
void mi_bsv_rev_init(uint32_t p) { (void)p; }
void mi_bsv_rev_process(uint32_t p, float ra, float *il, float *ir, uint32_t n)
{ (void)p; (void)ra; (void)il; (void)ir; (void)n; }
unsigned mi_plx_size(int model) { (void)model; return 64u; }
int mi_plx_init(int model, void *mem, unsigned n) { (void)model; (void)mem; (void)n; return 0; }
void mi_plx_render(void *mem, const mi_plx_params_t *p, float *out, float *aux, unsigned n)
{ (void)mem; (void)p; (void)out; (void)aux; (void)n; }
unsigned mi_elx_size(void) { return 64u; }
void mi_elx_init(void *mem) { (void)mem; }
void mi_elx_render(void *mem, const mi_elx_params_t *q, int gate, float *out, unsigned n)
{ (void)mem; (void)q; (void)gate; (void)out; (void)n; }
unsigned mi_rgx_size(void) { return 64u; }
void mi_rgx_init(void *mem) { (void)mem; }
void mi_rgx_render(void *mem, const mi_rgx_params_t *p, float *out, float *aux, unsigned n)
{ (void)mem; (void)p; (void)out; (void)aux; (void)n; }
unsigned mi_brx_size(void) { return 64u; }
void mi_brx_init(void *mem) { (void)mem; }
void mi_brx_render(void *mem, const mi_brx_params_t *p, int16_t *out, unsigned n)
{ (void)mem; (void)p; (void)out; (void)n; }

static int g_pass = 0, g_fail = 0;

static void check(const char *name, int cond)
{
    if (cond) {
        g_pass++;
    } else {
        g_fail++;
        printf("  [FAIL] %s\n", name);
    }
}

#define SPEC_N 2048

static void measure_spectrum(const float *buf, float f0_hz, float *out_harm_db, float *out_alias_db, float *out_sfdr_db)
{
    double e_harm = 1e-18, e_alias = 1e-18;
    int bin_min = (int)(250.0 * SPEC_N / (double)FS);
    int bin_max = (int)(20000.0 * SPEC_N / (double)FS);
    static double win[SPEC_N];
    static int win_ready = 0;
    if (!win_ready) {
        for (int n = 0; n < SPEC_N; n++) {
            double a = 6.283185307179586 * n / (SPEC_N - 1);
            win[n] = 0.35875 - 0.48829 * cos(a) + 0.14128 * cos(2.0 * a) - 0.01168 * cos(3.0 * a);
        }
        win_ready = 1;
    }

    for (int k = bin_min; k <= bin_max; k++) {
        double re = 0.0, im = 0.0;
        double w = 6.283185307179586 * k / SPEC_N;
        for (int n = 0; n < SPEC_N; n++) {
            double s = (double)buf[n] * win[n];
            re += s * cos(w * n);
            im -= s * sin(w * n);
        }
        double pwr = re * re + im * im;
        double fk = (double)k * (double)FS / (double)SPEC_N;
        int is_harm = 0;
        for (int h = 1; h * f0_hz < 20500.0; h++) {
            if (fabs(fk - h * f0_hz) <= 95.0) {
                is_harm = 1;
                break;
            }
        }
        if (is_harm) e_harm += pwr;
        else         e_alias += pwr;
    }

    double h_db = 10.0 * log10(e_harm);
    double a_db = 10.0 * log10(e_alias);
    *out_harm_db = (float)h_db;
    *out_alias_db = (float)a_db;
    *out_sfdr_db = (float)(h_db - a_db);
}

static void host_tracks_init(void)
{
    uint32_t i, k;
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (k = 0; k < NTRK; k++) {
        for (i = 0; i < P_E0; i++)
            trk[k].p[i] = TP[i].def;
        for (i = 0; i < NSTEP; i++)
            trk[k].step[i].time = ST_REST;
    }
    song.master_q12 = 4096;
}

static void host_preset(track_t *t, uint32_t e, uint32_t pi)
{
    const engine_t *eng = ENGINES[e];
    uint32_t i;
    t->eng_req = (uint8_t)e;
    t->engine = (uint8_t)e;
    t->preset = (uint8_t)pi;
    if (pi < eng->npresets) {
        const preset_t *p = &eng->presets[pi];
        for (i = 0; i < 8u; i++)
            t->p[P_E0 + i] = p->e[i];
        t->p[P_ATK] = p->env[0];
        t->p[P_DEC] = p->env[1];
        t->p[P_SUS] = p->env[2];
        t->p[P_REL] = p->env[3];
        t->p[P_ED_FLT] = p->fenv;
        t->p[P_VOICE] = p->mono ? V_MONO : V_POLY;
    } else {
        for (i = 0; i < 8u; i++)
            t->p[P_E0 + i] = eng->edit[i].def;
        t->p[P_ATK] = TP[P_ATK].def;
        t->p[P_DEC] = TP[P_DEC].def;
        t->p[P_SUS] = TP[P_SUS].def;
        t->p[P_REL] = TP[P_REL].def;
        t->p[P_ED_FLT] = 0;
        t->p[P_VOICE] = V_POLY;
    }
    t->p[P_LEVEL] = 104;
    t->p[P_PAN]   = 0;
    t->p[P_SPRD]  = 0;
    t->p[P_DIST]  = 0;
    t->p[P_CHOR]  = 0;
    t->p[P_DLY]   = 0;
    t->p[P_REV]   = 0;
}

static void reset_all(void)
{
    memset(&song, 0, sizeof song);
    memset(trk, 0, sizeof trk);
    memset(&fx, 0, sizeof fx);
    memset(&hl, 0, sizeof hl);
    memset(dly_buf, 0, sizeof dly_buf);
    memset(eng_mem, 0, sizeof eng_mem);
    memset(eng_mem_owner, 0, sizeof eng_mem_owner);
    memset(ins, 0, sizeof ins);
    memset(ins_ul, 0, sizeof ins_ul);
    memset(ul_vitalis_dual, 0, sizeof ul_vitalis_dual);
    memset(ul_lfo_v100, 0, sizeof ul_lfo_v100);
    memset(ul_draw_flt, 0, sizeof ul_draw_flt);
    memset(ul_ins_v100, 0, sizeof ul_ins_v100);
    memset(&ul_ext, 0, sizeof ul_ext);
    ul_ext_ins2_normalize();
    host_tracks_init();
    song.master_q12 = MASTER_FULL;
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    ul_blk_id = 1u;
    ul_curve_pro = 0u;
}

static uint32_t find_engine_idx(const char *name)
{
    for (uint32_t i = 0; i < NENG_SHOWN; i++) {
        if (strcmp(ENGINES[i]->name, name) == 0)
            return i;
    }
    return 0xFFFFFFFFu;
}

static void render_engine_note(uint32_t eng_idx, uint8_t note, int open_filter,
                               float *spec_buf, uint32_t spec_off, uint32_t total_smp,
                               float *out_rms, float *out_pk, float *out_step, int *out_nans)
{
    reset_all();
    track_t *t = &trk[0];
    host_preset(t, eng_idx, 0u);
    t->p[P_ATK] = 0;
    t->p[P_SUS] = 118;
    if (open_filter) {
        if (eng_idx == 0u)           { t->p[P_E0] = 2; t->p[P_E4] = 127; }
        if (eng_idx == ENGI_VAPRO)   { t->p[P_E4] = 127; t->p[P_E5] = 10; }
        if (eng_idx == ENGI_BSMONO)  { t->p[P_E1] = 0; t->p[P_E2] = 0; t->p[P_E4] = 127; t->p[P_E5] = 20; }
        if (eng_idx == ENGI_VITALIS) { t->p[P_E0] = 0; t->p[P_E1] = 0; t->p[P_E3] = VTL_WARP_SYNC; t->p[P_E4] = 51; t->p[P_E5] = 1; t->p[P_E6] = 127; }
        if (strcmp(ENGINES[eng_idx]->name, "WHEEL") == 0) { t->p[P_E1] = -8; t->p[P_E6] = 0; t->p[P_E7] = 0; }
        if (eng_idx == ENGI_USERDSP) { t->p[P_E0] = UDSP_VA_FOLD; t->p[P_E2] = 0; t->p[P_E3] = 0; t->p[P_E4] = 127; }
    }
    if (ENGINES[eng_idx]->block)
        ENGINES[eng_idx]->block(t);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }

    trk_note_on(t, note, 112u);

    double sq = 0.0;
    float pk = 0.0f, max_step = 0.0f, prev = 0.0f;
    int nans = 0;

    for (uint32_t pos = 0; pos < total_smp; pos += CTL) {
        int32_t blk[2 * CTL];
        mix_block(blk, CTL);
        for (uint32_t i = 0; i < CTL; i++) {
            int32_t s = blk[2u * i];
            float f = (float)s * (1.0f / 32768.0f);
            if (!isfinite(f)) { nans++; f = 0.0f; }
            float af = fabsf(f);
            if (af > pk) pk = af;
            sq += (double)f * (double)f;
            if (pos + i >= 64u) {
                float d = fabsf(f - prev);
                if (d > max_step) max_step = d;
            }
            prev = f;
            if (pos + i >= spec_off && pos + i < spec_off + SPEC_N)
                spec_buf[pos + i - spec_off] = f;
        }
    }
    *out_rms = (float)sqrt(sq / (double)total_smp);
    *out_pk = pk;
    *out_step = max_step;
    *out_nans = nans;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("=== 1. Direct DSP Primitive Spectral A/B Tests (C6 / A6) ===\n");
    static float buf_a[SPEC_N], buf_b[SPEC_N];

    /* A. PolyBLAMP ul_osc_tri_blamp(ph, inc) vs naive ul_osc_tri_blamp(ph, 0) at A6 (1760 Hz) */
    {
        uint32_t inc = (uint32_t)((1760.0 / (double)FS) * 4294967296.0);
        uint32_t ph1 = 0u, ph2 = 0u;
        for (int i = 0; i < SPEC_N; i++) {
            buf_a[i] = (float)ul_osc_tri_blamp(ph1, 0u) * (1.0f / 32768.0f);
            buf_b[i] = (float)ul_osc_tri_blamp(ph2, inc) * (1.0f / 32768.0f);
            ph1 += inc;
            ph2 += inc;
        }
        float h1, a1, s1, h2, a2, s2;
        measure_spectrum(buf_a, 1760.0f, &h1, &a1, &s1);
        measure_spectrum(buf_b, 1760.0f, &h2, &a2, &s2);
        printf("  PolyBLAMP tri A6: naive SFDR=%.1f dB -> BLAMP SFDR=%.1f dB (gain=+%.1f dB)\n", s1, s2, s2 - s1);
        check("PolyBLAMP osc_tri reduces A6 aliasing floor >= 12 dB", (s2 - s1) >= 12.0f);
    }

    /* B. sine_i(ph) vs raw SINE[ph >> 22] at C6 (1046.5 Hz) */
    {
        uint32_t inc = (uint32_t)((1046.5 / (double)FS) * 4294967296.0);
        uint32_t ph1 = 0u, ph2 = 0u;
        for (int i = 0; i < SPEC_N; i++) {
            buf_a[i] = (float)SINE[ph1 >> 22] * (1.0f / 32768.0f);
            buf_b[i] = (float)sine_i(ph2) * (1.0f / 32768.0f);
            ph1 += inc;
            ph2 += inc;
        }
        float h1, a1, s1, h2, a2, s2;
        measure_spectrum(buf_a, 1046.5f, &h1, &a1, &s1);
        measure_spectrum(buf_b, 1046.5f, &h2, &a2, &s2);
        printf("  sine_i C6: raw SINE SFDR=%.1f dB -> sine_i SFDR=%.1f dB (gain=+%.1f dB)\n", s1, s2, s2 - s1);
        check("sine_i improves C6 SFDR >= 15 dB and achieves >= 70 dB", (s2 - s1) >= 15.0f && s2 >= 70.0f);
    }

    /* C. fm_tanh_adaa1 vs naive fm_tanhf on 3.5x overdriven A6 sawtooth */
    {
        uint32_t inc = (uint32_t)((1760.0 / (double)FS) * 4294967296.0);
        uint32_t ph = 0u;
        float x1 = 0.0f, F1 = 0.0f;
        for (int i = 0; i < SPEC_N; i++) {
            float saw = (float)osc_saw(ph, inc) * (1.0f / 32768.0f);
            buf_a[i] = fm_tanhf(saw * 3.5f);
            buf_b[i] = fm_tanh_adaa1(saw * 3.5f, &x1, &F1);
            ph += inc;
        }
        float h1, a1, s1, h2, a2, s2;
        measure_spectrum(buf_a, 1760.0f, &h1, &a1, &s1);
        measure_spectrum(buf_b, 1760.0f, &h2, &a2, &s2);
        printf("  ADAA1 tanh 3.5x A6 saw: naive SFDR=%.1f dB -> ADAA1 SFDR=%.1f dB (gain=+%.1f dB)\n", s1, s2, s2 - s1);
        check("fm_tanh_adaa1 reduces A6 overdrive aliasing >= 6 dB", (s2 - s1) >= 6.0f);
    }

    /* D. hermite4_q15 vs linear interpolation on A6 64-pt harmonic wavetable */
    {
        int16_t wt[64];
        for (int i = 0; i < 64; i++) {
            double th = 6.283185307179586 * i / 64.0;
            wt[i] = (int16_t)(16000.0 * (sin(th) + 0.5 * sin(2.0 * th) + 0.25 * sin(3.0 * th)));
        }
        uint32_t inc = (uint32_t)((1760.0 / (double)FS) * 4294967296.0);
        uint32_t ph = 0u;
        for (int i = 0; i < SPEC_N; i++) {
            uint32_t i1 = ph >> 26, i0 = (i1 - 1u) & 63u, i2 = (i1 + 1u) & 63u, i3 = (i1 + 2u) & 63u;
            int32_t f = (int32_t)((ph >> 11) & 0x7FFFu);
            buf_a[i] = (float)(wt[i1] + (((wt[i2] - wt[i1]) * f) >> 15)) * (1.0f / 32768.0f);
            buf_b[i] = (float)hermite4_q15(f, wt[i0], wt[i1], wt[i2], wt[i3]) * (1.0f / 32768.0f);
            ph += inc;
        }
        float h1, a1, s1, h2, a2, s2;
        measure_spectrum(buf_a, 1760.0f, &h1, &a1, &s1);
        measure_spectrum(buf_b, 1760.0f, &h2, &a2, &s2);
        printf("  Hermite4 A6 wt64: linear SFDR=%.1f dB -> Hermite4 SFDR=%.1f dB (gain=+%.1f dB)\n", s1, s2, s2 - s1);
        check("hermite4_q15 improves A6 wavetable SFDR >= 10 dB", (s2 - s1) >= 10.0f);
    }

    /* E. Constant-power panning (-3 dB center, constant L^2 + R^2) */
    {
        int32_t gl0, gr0, glL, grL, glR, grR;
        ul_pan_q12(0, &gl0, &gr0);
        ul_pan_q12(-64, &glL, &grL);
        ul_pan_q12(63, &glR, &grR);
        double p0 = (double)gl0 * gl0 + (double)gr0 * gr0;
        double pL = (double)glL * glL + (double)grL * grL;
        printf("  Constant-power pan: center=(%d,%d) L=(%d,%d) R=(%d,%d) ratio=%.4f\n",
               gl0, gr0, glL, grL, glR, grR, p0 / pL);
        check("Constant-power pan center is -3 dB (2896,2896)", gl0 == 2896 && gr0 == 2896);
        check("Constant-power pan preserves L^2+R^2 within 0.5%", fabs(p0 / pL - 1.0) < 0.005);
    }

    /* F. VITALIS PADsynth mode check */
    {
        reset_all();
        track_t *t = &trk[0];
        host_preset(t, ENGI_VITALIS, 0u);
        t->p[P_E1] = VTL_SPCT_PADSNT;
        t->p[P_E2] = 96;
        if (ENGINES[ENGI_VITALIS]->block)
            ENGINES[ENGI_VITALIS]->block(t);
        { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
        trk_note_on(t, 60u, 110u);
        double sq = 0.0;
        int nans = 0;
        for (int b = 0; b < 64; b++) {
            int32_t blk[2 * CTL];
            mix_block(blk, CTL);
            for (int i = 0; i < CTL; i++) {
                float f = (float)blk[2 * i] * (1.0f / 32768.0f);
                if (!isfinite(f)) nans++;
                else sq += f * f;
            }
        }
        float rms = (float)sqrt(sq / (64.0 * CTL));
        printf("  VITALIS PADsynth (VTL_SPCT_PADSNT): rms=%.4f nan=%d\n", rms, nans);
        check("VITALIS PADsynth renders audible non-NaN audio", rms > 0.05f && nans == 0);
    }

    printf("\n=== 2. Upgraded Engines High-Note (C6 / A6) Spectral & Stability Audit ===\n");
    static const char *const ENG_NAMES[11] = {
        "ANALOG", "BS-MONO", "VITALIS", "FRODHES", "HYPER8", "FMX", "VA PRO", "WHEEL", "USER DSP", "DRUM", "PHYS 2"
    };
    const uint8_t NOTES[2] = { 84u, 93u }; /* C6, A6 */
    const float FREQS[2]   = { 1046.502f, 1760.000f };

    for (uint32_t ei = 0; ei < 11u; ei++) {
        uint32_t idx = find_engine_idx(ENG_NAMES[ei]);
        check("Engine exists in ENGINES[]", idx != 0xFFFFFFFFu);
        if (idx == 0xFFFFFFFFu) continue;
        int is_perc = (strcmp(ENG_NAMES[ei], "DRUM") == 0 || strcmp(ENG_NAMES[ei], "PHYS 2") == 0);

        for (int ni = 0; ni < 2; ni++) {
            float rms = 0.0f, pk = 0.0f, mstep = 0.0f;
            int nans = 0;
            uint32_t spec_off = is_perc ? 256u : 2048u;
            uint32_t total_smp = spec_off + SPEC_N;
            render_engine_note(idx, NOTES[ni], 1, buf_a, spec_off, total_smp, &rms, &pk, &mstep, &nans);
            float hdb = 0.0f, adb = 0.0f, sfdr = 0.0f;
            measure_spectrum(buf_a, FREQS[ni], &hdb, &adb, &sfdr);
            printf("  %-8s %s: rms=%.4f pk=%.4f max_step=%.4f nan=%d SFDR=%.1f dB\n",
                   ENG_NAMES[ei], ni == 0 ? "C6" : "A6", rms, pk, mstep, nans, sfdr);

            char msg[128];
            snprintf(msg, sizeof msg, "%s %s zero NaNs & zero clip (pk<0.98)", ENG_NAMES[ei], ni == 0 ? "C6" : "A6");
            check(msg, nans == 0 && pk < 0.98f && rms > 0.004f);
            if (!is_perc) {
                snprintf(msg, sizeof msg, "%s %s click-free & high-note SFDR >= 24 dB", ENG_NAMES[ei], ni == 0 ? "C6" : "A6");
                check(msg, mstep < 0.65f && sfdr >= 24.0f);
            }
        }
    }

    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
