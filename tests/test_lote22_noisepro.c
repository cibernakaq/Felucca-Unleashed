/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host Verification for Lote A2:
 *   1. #11 NOISE Expansion (16 presets, slots 0..3 preserved, RMS/DC/clipping/determinism)
 *   2. #64 NOISE PRO (core.h, engines.c, category.c, params.c, ui.c, midi_control.c, fx.c, ul_help.c)
 *   3. All 8 NOISE PRO algorithms (VELVET, PERLIN, WDF-NZ, RESO-3, SHPRD, CRACKL, BITGLCH, DUST3D)
 *   4. All 24 NOISE PRO presets (ZERO INIT, RMS, peak, DC, 0 NaN, 0 clip) + corner/polyphony stress
 */
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#pragma section(".pool", read, write)
#endif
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
#include "../firmware/bsp/chip/usb.c"
#include "../firmware/src/midi_uart.c"
#include "../firmware/src/song_chain.c"
#include "../firmware/src/seq.c"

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

/* HAL & Display Stubs */
#define FM1_NCOL 11u
static const int8_t FM1_KEYMAP[6][FM1_NCOL];
static uint8_t fm1_led[FM1_NCOL], fm1_led_dim[FM1_NCOL], fm1_led_breath[FM1_NCOL], fm1_led_mid[FM1_NCOL];
static void fm1_led_dim_level(uint32_t lo) { (void)lo; }
static int fm1_led_anim_on(void) { return 0; }
static void fm1_led_idle_start(uint32_t glow) { (void)glow; }
static int fm1_led_idle_on(void) { return 0; }
static void fm1_led_anim_stop(void) {}
#define FM1_TICKS_PER_US 1u
static uint32_t host_ticks, host_pressed, host_notes;
static int32_t host_enc[7];
static uint32_t fm1_ticks(void) { return host_ticks; }
static uint32_t fm1_input_edges(int x) { uint32_t p = host_pressed; (void)x; host_pressed = 0; return p; }
static uint32_t fm1_input_note_edges(void) { uint32_t n = host_notes; host_notes = 0; return n; }
static int32_t fm1_enc_take(uint32_t e) { int32_t s = host_enc[e % 7u]; host_enc[e % 7u] = 0; return s; }
static void fm1_wdt_feed(void) { fm1_ms++; }
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
static void fm1_enter_update(const uint8_t *parm) { (void)parm; }

static uint16_t host_screen[480 * 360];
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{ (void)x; (void)y; (void)w; (void)h; (void)c; }
static void lcd_sync(void) {}
static void lcd_power(uint32_t s) { (void)s; }
static void lcd_wake_now(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{ (void)x; (void)y; (void)w; (void)h; (void)p; }
static struct { uint32_t stage; } felucca_dbg;

static uint32_t host_slots[3u * 0x14000u / 4u];
#define SMP_USER_XIP(k) ((const uint8_t *)host_slots + (k) * SMP_USER_SIZE)
static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi);

#include "../firmware/src/gfx.c"
#include "../firmware/src/panel.c"
#include "../firmware/src/ui.c"
#include "../firmware/src/menu_items.c"
#include "../firmware/src/icons.c"

static void panel_setup(void) {}
enum { NK_SING_EDIT = 1 };
static void name_open(uint32_t k, uint32_t tr) { (void)k; (void)tr; }
static int ul_edit_row2_knob(uint32_t k, int32_t s) { (void)k; (void)s; return 0; }
static void glo_tap(void) {}
static const char *eng_abbr(const char *s) { return s ? s : ""; }
#define G3_TRACKS 1u
static uint32_t g3_kind(void) { return 0u; }
static uint32_t g3_style(void) { return 0u; }
static void g3_draw(uint32_t k) { (void)k; }
static void sk_notes_resize_span(uint32_t ti, uint32_t st, uint32_t olen, uint32_t nlen, uint32_t nt)
{ (void)ti; (void)st; (void)olen; (void)nlen; (void)nt; }
static int32_t ul_touch_event(uint32_t kind, int32_t x, int32_t y, uint32_t flags)
{ (void)kind; (void)x; (void)y; (void)flags; return 0; }
static void ui_draw(void) {}

static uint32_t flash_ok = 0u;
static void audio_silence(void) {}
static void fl_inval(uint32_t off, uint32_t n) { (void)off; (void)n; }
static int fl_erase4k(uint32_t off, uint32_t *took) { (void)off; *took = 0; return -1; }
static int fl_write(uint32_t off, const void *p, uint32_t n) { (void)off; (void)p; (void)n; return -1; }
static int st_read(uint32_t off, void *p, uint32_t n) { (void)off; (void)p; (void)n; return -1; }
static int st_prog(uint32_t off, const void *p, uint32_t n) { (void)off; (void)p; (void)n; return -1; }
static int st_erase(uint32_t off) { (void)off; return -1; }
#include "../firmware/src/storage.c"
#define up_pat_count up_pat_count_upreset
#define ul_up_pat_read ul_up_pat_read_upreset
#include "../firmware/src/upreset.c"
#undef up_pat_count
#undef ul_up_pat_read
#define ST_PAYLOAD_MAX 3840u
#include "../firmware/src/project.c"
#include "../firmware/src/unleashed/fs1_ul.c"

static uint8_t host_wire[512];
static uint32_t host_wire_n = 0u;
static void host_drain(void)
{
    while (so_r != so_w) {
        uint32_t p = sx_out_q[so_r++ % SXQ], cin = p & 15u, i;
        uint32_t n = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u;
        for (i = 0; i < n && host_wire_n < sizeof host_wire; i++)
            host_wire[host_wire_n++] = (uint8_t)(p >> (8u * (i + 1u)));
    }
}

#include "../firmware/bsp/chip/ota.c"
#include "../firmware/src/ota_hw.c"
#include "../firmware/src/editor.c"

#define UI_W 480u
#define UI_H 360u
#define UL_HELP_TAB_N 3u
#define UL_HELP_TAB_ENG 0u
#define UL_HELP_TAB_FX 1u
static uint8_t ul_help_active_test, ul_help_tab, ul_help_scroll;
static void sound_name(const track_t *t, char *out) { (void)t; out[0] = 0; }
#define ul_help_active ul_help_active_test
#include "../firmware/src/unleashed/lote16/ul_help.c"
#undef ul_help_active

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

static void reset_all(void)
{
    uint32_t i;
    memset(&song, 0, sizeof song);
    memset(trk, 0, sizeof trk);
    memset(&chain, 0, sizeof chain);
    chain_defaults(&chain_config);
    memset(&ed_w, 0, sizeof ed_w);
    memset(&ui, 0, sizeof ui);
    memset(&favorites, 0, sizeof favorites);
    memset(&settings, 0, sizeof settings);
    settings_init();
    memset(&ul_ext, 0, sizeof ul_ext);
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
    memset(&ul_scene_mat, 0, sizeof ul_scene_mat);
    memset(ul_user_dsp_cfg, 0, sizeof ul_user_dsp_cfg);
    memset(ul_smat, 0, sizeof ul_smat);
    memset(ul_smat_has, 0, sizeof ul_smat_has);
    for (i = 0u; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (i = 0u; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk[i].p[P_LEVEL] = (i == 0u) ? 104 : 0;
    }
    song.g[G_BPM] = 120;
    song.g[G_DMIX] = 0;
    song.g[G_RSIZE] = 0;
    song.master_q12 = MASTER_FULL;
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    panic_req = 0u;
    transport_req = 0u;
}

static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi)
{
    int32_t warm[2 * CTL];
    set_engine_of(t, e);
    apply_preset_to(t, pi);
    t->engine = t->eng_req;
    mix_block(warm, CTL);
}

static void audit_mix(uint32_t blocks, float *out_rms, float *out_peak, float *out_dc, int *out_nan, int *out_clip)
{
    int32_t lr[2 * CTL];
    uint32_t b, i;
    double sum = 0.0, sum_sq = 0.0;
    float pk = 0.0f;
    int nan_c = 0, clp_c = 0;
    for (b = 0u; b < blocks; b++) {
        mix_block(lr, CTL);
        for (i = 0u; i < 2u * CTL; i++) {
            float s = (float)lr[i] / 32768.0f;
            int32_t ab = lr[i] < 0 ? -lr[i] : lr[i];
            if (isnan(s) || isinf(s)) nan_c++;
            if (ab > 32767) clp_c++;
            if (fabsf(s) > pk) pk = fabsf(s);
            sum += (double)s;
            sum_sq += (double)s * (double)s;
        }
    }
    *out_rms  = (float)sqrt(sum_sq / (double)(blocks * 2u * CTL));
    *out_peak = pk;
    *out_dc   = (float)fabs(sum / (double)(blocks * 2u * CTL));
    *out_nan  = nan_c;
    *out_clip = clp_c;
}

int main(void)
{
    uint32_t pi, i, fam_sum = 0u;
    printf("=== Lote A2: #11 NOISE (16) & #64 NOISE PRO (24) Verification ===\n");

    reset_all();
    /* 1. Core Wiring Checks */
    check("UNLEASHED_NENG == 56", UNLEASHED_NENG == 56u);
    check("NENGINES == 71", NENGINES == 71u);
    check("NENG_SHOWN == 70", NENG_SHOWN == 70u);
    check("ENGI_NOISEPRO == 64", ENGI_NOISEPRO == 64u);
    check("ENGINES[64] == &ENG_NOISEPRO", ENGINES[ENGI_NOISEPRO] == &ENG_NOISEPRO);
    check("strcmp(N_ENGNAME[64], NOISE PRO) == 0", strcmp(N_ENGNAME[ENGI_NOISEPRO], "NOISE PRO") == 0);
    check("ENG_NOISE_UL.npresets == 16", ENG_NOISE_UL.npresets == 16u);
    check("ENG_NOISEPRO.npresets == 24", ENG_NOISEPRO.npresets == 24u);
    check("ENG_NOISEPRO.poly == 16", ENG_NOISEPRO.poly == 16u);
    check("sizeof(noisepro_mem_t) <= ENG_MEM_PART", sizeof(noisepro_mem_t) <= ENG_MEM_PART);
    check("PRESET_CAT[11] len == 16", strlen(PRESET_CAT[11]) == 16u);
    check("PRESET_CAT[64] len == 24", strlen(PRESET_CAT[ENGI_NOISEPRO]) == 24u);
    check("MIDI_CC_ENG[64] == 0x45", MIDI_CC_ENG[ENGI_NOISEPRO] == 0x45u);
    check("ENG_VCOST[64] > 0", ENG_VCOST[ENGI_NOISEPRO] > 0u);
    check("UL_HELP_ENG[64] non-empty", UL_HELP_ENG[ENGI_NOISEPRO].method[0] != 0);
    check("SMP/VX family includes NOISE PRO", ul_efam_of_eng(ENGI_NOISEPRO) == UL_EFAM_SMP);
    check("duell_eng_cut_id(ENGI_NOISEPRO) == P_E3", duell_eng_cut_id(ENGI_NOISEPRO) == P_E3);
    for (i = 0u; i < UL_EFAM_N; i++)
        fam_sum += UL_ENG_FAM[i].count;
    check("UL_ENG_FAM sum == NENG_SHOWN", fam_sum == NENG_SHOWN);

    /* Slots 0..3 preserved identically on #11 NOISE */
    check("#11 NOISE[0..3] preserved",
          strcmp(ENG_NOISE_UL.presets[0].name, "WIND") == 0 &&
          strcmp(ENG_NOISE_UL.presets[1].name, "RAIN") == 0 &&
          strcmp(ENG_NOISE_UL.presets[2].name, "ARCADE") == 0 &&
          strcmp(ENG_NOISE_UL.presets[3].name, "METAL") == 0);

    /* ZERO INIT in #64 NOISE PRO */
    for (pi = 0u; pi < ENG_NOISEPRO.npresets; pi++) {
        check("NOISE PRO preset not INIT", strcmp(ENG_NOISEPRO.presets[pi].name, "INIT") != 0);
    }

    /* 2. #11 NOISE all 16 presets audio audit */
    {
        uint32_t ok_n = 0u;
        printf("\n-- #11 NOISE (16 presets) --\n");
        for (pi = 0u; pi < ENG_NOISE_UL.npresets; pi++) {
            float rms = 0.0f, pk = 0.0f, dc = 0.0f;
            int nans = 0, clips = 0;
            reset_all();
            trk_init_sound(&trk[0], 11u, pi);
            trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
            trk_note_on(&trk[0], 60u, 110u);
            audit_mix(600u, &rms, &pk, &dc, &nans, &clips);
            printf("  [%2u] %-11s rms=%.4f peak=%.4f dc=%.5f nan=%d clip=%d\n",
                   pi, ENG_NOISE_UL.presets[pi].name, rms, pk, dc, nans, clips);
            if (rms > 0.004f && pk <= 0.99f && dc < 0.02f && nans == 0 && clips == 0)
                ok_n++;
        }
        check("#11 NOISE all 16 presets audible, low-DC, zero NaN/clip", ok_n == 16u);
    }

    /* 3. #64 NOISE PRO all 24 presets audio audit */
    {
        uint32_t ok_p = 0u;
        printf("\n-- #64 NOISE PRO (24 presets) --\n");
        for (pi = 0u; pi < ENG_NOISEPRO.npresets; pi++) {
            float rms = 0.0f, pk = 0.0f, dc = 0.0f;
            int nans = 0, clips = 0;
            reset_all();
            trk_init_sound(&trk[0], ENGI_NOISEPRO, pi);
            trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
            trk_note_on(&trk[0], 60u, 110u);
            audit_mix(240u, &rms, &pk, &dc, &nans, &clips);
            printf("  [%2u] %-11s rms=%.4f peak=%.4f dc=%.5f nan=%d clip=%d\n",
                   pi, ENG_NOISEPRO.presets[pi].name, rms, pk, dc, nans, clips);
            if (rms > 0.01f && pk <= 0.99f && dc < 0.02f && nans == 0 && clips == 0)
                ok_p++;
        }
        check("#64 NOISE PRO all 24 presets audible, low-DC, zero NaN/clip", ok_p == 24u);
    }

    /* 3b. Determinism & MIDI CC74/CC71 verification for #64 NOISE PRO */
    {
        int32_t a[CTL * 16], b[CTL * 16], tmp[CTL];
        int det_ok = 1;
        reset_all();
        trk_init_sound(&trk[0], ENGI_NOISEPRO, 0u);
        trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
        trk[0].p[P_REL] = 10;
        trk_note_on(&trk[0], 62u, 100u);
        for (i = 0u; i < 16u; i++) {
            memset(&a[i * CTL], 0, sizeof tmp);
            track_render(&trk[0], &a[i * CTL], CTL);
        }
        trk_note_off(&trk[0], 62u);
        for (i = 0u; i < 4u * FS / CTL; i++) {
            memset(tmp, 0, sizeof tmp);
            track_render(&trk[0], tmp, CTL);
        }
        trk_note_on(&trk[0], 62u, 100u);
        for (i = 0u; i < 16u; i++) {
            memset(&b[i * CTL], 0, sizeof tmp);
            track_render(&trk[0], &b[i * CTL], CTL);
        }

        if (memcmp(a, b, sizeof a) != 0) det_ok = 0;
        check("#64 NOISE PRO deterministic from silence", det_ok);

        reset_all();
        trk_init_sound(&trk[0], ENGI_NOISEPRO, 0u);
        midi_cc_map_mask(1u, 74u, 24u);
        midi_cc_map_mask(1u, 71u, 99u);
        check("MIDI CC74 maps to P_E3 (CUT) & CC71 maps to P_E4 (RES) on NOISE PRO",
              trk[0].p[P_E3] == 24 && trk[0].p[P_E4] == 99);
    }

    /* 4. #64 NOISE PRO all 8 algorithms corner & polyphony stress */
    {
        uint32_t al, ok_a = 0u;
        printf("\n-- #64 NOISE PRO 8-Algorithm Corner Stress (8 voices, notes 24..108) --\n");
        for (al = 0u; al < NP_ALGO_N; al++) {
            float rms = 0.0f, pk = 0.0f, dc = 0.0f;
            int nans = 0, clips = 0;
            reset_all();
            trk_init_sound(&trk[0], ENGI_NOISEPRO, 0u);
            trk[0].p[P_LEVEL] = 127;
            trk[0].p[P_ATK] = 0; trk[0].p[P_SUS] = 127; trk[0].p[P_REL] = 40;
            trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
            trk[0].p[P_E0] = (int16_t)al;
            trk[0].p[P_E1] = 127; trk[0].p[P_E2] = 127; trk[0].p[P_E3] = 127;
            trk[0].p[P_E4] = 127; trk[0].p[P_E5] = 127; trk[0].p[P_E6] = 127; trk[0].p[P_E7] = 127;
            for (i = 0u; i < 8u; i++)
                trk_note_on(&trk[0], (uint8_t)(24u + i * 12u), 127u);
            audit_mix(200u, &rms, &pk, &dc, &nans, &clips);
            printf("  algo[%u] %-8s (max corners) rms=%.4f peak=%.4f nan=%d clip=%d\n",
                   al, N_NOISEPRO_ALGO[al], rms, pk, nans, clips);
            if (rms > 0.005f && pk <= 1.0f && nans == 0 && clips == 0)
                ok_a++;
        }
        check("#64 NOISE PRO all 8 algorithms clean at 8-voice max corners", ok_a == NP_ALGO_N);
    }

    printf("\n=== Lote A2 Summary: %d passed, %d failed ===\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
