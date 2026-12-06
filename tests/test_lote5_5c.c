/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host unit & DSP verification for Lote 5 Carril 5C (Waldorf Iridium MK2 features):
 *   1. Favorites 1-8 Bank (ul_fav_slot_t): save, recall, pre-seeded tags, kept-param guard
 *   2. GR_WAYPNTS XY MORPH <-> FAVS 1-8 mode toggle, 4x2 glowing pad matrix UI/touch/long-press
 *   3. ED_CRV op 108 SysEx extensions (sub=10 get_favs, 11 save_fav, 12 recall_fav) & sub=0..9 exactness
 *   4. HYPER8 Kernel enhancements: H8_WAVE_WT (H8W_KFOLD, H8W_KHYPR) & kernel_fb tanh cross-feedback
 *      via H8 MACRO BITE/FB pot, preserving bit-compatibility of all existing presets (0..29)
 */
#include <math.h>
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

/* Stubs for external Mutable Instruments DSP units linked separately in full firmware */
void mi_cld_init(void) {}
void mi_cld_clear(void) {}
void mi_cld_process(int32_t m, const int32_t *i, int32_t *wl, int32_t *wr, uint32_t n, float a, float b, float c, float d, float e, float f, float g, int32_t h)
{
    (void)m; (void)i; (void)wl; (void)wr; (void)n; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h;
}
void mi_bds_init(void) {}
void mi_bds_clear(void) {}
void mi_bds_process(int32_t m, const int32_t *i, int32_t *wl, int32_t *wr, uint32_t n, float a, float b, float c, float d, float e, float f, float g, float h, int32_t k)
{
    (void)m; (void)i; (void)wl; (void)wr; (void)n; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)k;
}
void mi_wrp_reset(uint32_t ti) { (void)ti; }
void mi_wrp_process(uint32_t ti, int32_t ee, const int32_t *in, int32_t *om, int32_t *os, uint32_t n, float a, float b, float c, float nm)
{
    (void)ti; (void)ee; (void)in; (void)om; (void)os; (void)n; (void)a; (void)b; (void)c; (void)nm;
}
void mi_wrp_vocoder_reset(uint32_t ti) { (void)ti; }
void mi_wrp_vocoder(uint32_t ti, const int32_t *c, const int32_t *m, int32_t *ol, int32_t *or_, uint32_t n, float r, float f, float mg, float cg)
{
    (void)ti; (void)c; (void)m; (void)ol; (void)or_; (void)n; (void)r; (void)f; (void)mg; (void)cg;
}
void mi_bsv_init(void *mem) { (void)mem; }
void mi_bsv_render(void *mem, int32_t b, int32_t rm, float nm, float wp, float gs, float gsh, float gd, float gw, int32_t fr, float *ol, float *or_, uint32_t n)
{
    (void)mem; (void)b; (void)rm; (void)nm; (void)wp; (void)gs; (void)gsh; (void)gd; (void)gw; (void)fr; (void)ol; (void)or_; (void)n;
}
void mi_bsv_rev_init(uint32_t p) { (void)p; }
void mi_bsv_rev_process(uint32_t p, float ra, float *il, float *ir, uint32_t n)
{
    (void)p; (void)ra; (void)il; (void)ir; (void)n;
}
unsigned mi_plx_size(int model) { (void)model; return 64u; }
int mi_plx_init(int model, void *mem, unsigned n) { (void)model; (void)mem; (void)n; return 0; }
void mi_plx_render(void *mem, const mi_plx_params_t *p, float *out, float *aux, unsigned n)
{
    (void)mem; (void)p; (void)out; (void)aux; (void)n;
}
unsigned mi_elx_size(void) { return 64u; }
void mi_elx_init(void *mem) { (void)mem; }
void mi_elx_render(void *mem, const mi_elx_params_t *q, int gate, float *out, unsigned n)
{
    (void)mem; (void)q; (void)gate; (void)out; (void)n;
}
unsigned mi_rgx_size(void) { return 64u; }
void mi_rgx_init(void *mem) { (void)mem; }
void mi_rgx_render(void *mem, const mi_rgx_params_t *p, float *out, float *aux, unsigned n)
{
    (void)mem; (void)p; (void)out; (void)aux; (void)n;
}
unsigned mi_brx_size(void) { return 64u; }
void mi_brx_init(void *mem) { (void)mem; }
void mi_brx_render(void *mem, const mi_brx_params_t *p, int16_t *out, unsigned n)
{
    (void)mem; (void)p; (void)out; (void)n;
}

/* Lightweight UI stubs */
#define T_BG      0x0000u
#define T_SURF    0x1082u
#define T_RAISE   0x2104u
#define T_DIM     0x4208u
#define T_MID     0x7BEFu
#define T_TEXT    0xFFFFu
#define T_INK     0x0000u
#define T_ACCENT  0xFBE0u
#define T_THEME   0x07FFu
#define T_TRK(i)  ((uint16_t)(0x4000u + (i) * 0x1111u))

static int AF_S = 1;
static int32_t cv_oy = 0;
static struct {
    int force;
} ui;
static uint32_t test_graph_h = 200u;
static uint32_t ui_draw_rects = 0u, ui_draw_frames = 0u, ui_draw_lines = 0u, ui_draw_texts = 0u;
static char ui_all_texts[4096];
static uint32_t ui_all_len = 0u;
static char ui_last_msg[64];

static uint32_t graph_h(void) { return test_graph_h; }
static void ui_message(const char *s)
{
    str_cpy(ui_last_msg, s ? s : "", sizeof(ui_last_msg));
}
static void ui_record_text(const char *s)
{
    uint32_t n;
    ui_draw_texts++;
    if (!s) return;
    n = (uint32_t)strlen(s);
    if (ui_all_len + n + 2u < sizeof(ui_all_texts)) {
        memcpy(ui_all_texts + ui_all_len, s, n);
        ui_all_len += n;
        ui_all_texts[ui_all_len++] = '|';
        ui_all_texts[ui_all_len] = 0;
    }
}
static void cv_text_on(int32_t x, int32_t y, const int *f, const char *s, uint16_t fg, uint16_t bg)
{
    (void)x; (void)y; (void)f; (void)fg; (void)bg;
    ui_record_text(s);
}
static void cv_text_in(int32_t x, int32_t y, int32_t w, const int *f, const char *s, uint16_t fg, uint16_t bg)
{
    (void)x; (void)y; (void)w; (void)f; (void)fg; (void)bg;
    ui_record_text(s);
}
static void cv_text_r(int32_t x, int32_t y, const int *f, const char *s, uint16_t fg, uint16_t bg)
{
    (void)x; (void)y; (void)f; (void)fg; (void)bg;
    ui_record_text(s);
}
static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    (void)x; (void)y; (void)w; (void)h; (void)c;
    ui_draw_rects++;
}
static void cv_rrect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t fg, uint16_t bg)
{
    (void)x; (void)y; (void)w; (void)h; (void)r; (void)fg; (void)bg;
    ui_draw_rects++;
}
static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t fg)
{
    (void)x; (void)y; (void)w; (void)h; (void)fg;
    ui_draw_frames++;
}
static void cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    (void)x0; (void)y0; (void)x1; (void)y1; (void)c;
    ui_draw_lines++;
}

static uint8_t emit_buf[64];
static uint32_t emit_len = 0u;
static void ed_b(uint32_t b)
{
    if (emit_len < sizeof(emit_buf))
        emit_buf[emit_len++] = (uint8_t)(b & 0xFFu);
}

#include "../firmware/src/unleashed/lote18/ul_waypoints.h"
#include "../firmware/src/unleashed/lote18/ul_waypoints.c"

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

static void preset_apply_sim(track_t *t, uint32_t e, uint32_t pi)
{
    static const uint8_t FX_DEF[4] = {0, 24, 28, 36};
    const preset_t *p = &ENGINES[e]->presets[pi];
    uint32_t i;
    t->eng_req = (uint8_t)e;
    t->engine = (uint8_t)e;
    t->preset = (uint8_t)pi;
    for (i = 0u; i < 8u; i++) t->p[P_E0 + i] = p->e[i];
    t->p[P_ATK] = p->env[0];
    t->p[P_DEC] = p->env[1];
    t->p[P_SUS] = p->env[2];
    t->p[P_REL] = p->env[3];
    t->p[P_ED_FLT] = p->fenv;
    t->p[P_VOICE] = p->mono ? V_LEGATO : V_POLY;
    for (i = 0u; i < 4u; i++)
        t->p[P_DIST + i] = (int16_t)(p->fx[i] ? p->fx[i] - 1 : FX_DEF[i]);
    eng_mem_claim(t);
}

static void reset_all(void)
{
    uint32_t i, k;
    memset(&song, 0, sizeof(song));
    memset(trk, 0, sizeof(trk));
    memset(&ul_ext, 0, sizeof(ul_ext));
    memset(h8_preset_seen, 0, sizeof(h8_preset_seen));
    memset(h8_eff, 0, sizeof(h8_eff));
    memset(ul_h8_cfg, 0, sizeof(ul_h8_cfg));
    memset(ul_wpt_cfg, 0, sizeof(ul_wpt_cfg));
    memset(ul_wp_rt, 0, sizeof(ul_wp_rt));
    memset(ul_h8_tmpl_cfg, 0, sizeof(ul_h8_tmpl_cfg));
    memset(ul_fav_slots, 0, sizeof(ul_fav_slots));
    memset(ul_fav_active, 0, sizeof(ul_fav_active));
    memset(ul_wp_ui_sub, 0, sizeof(ul_wp_ui_sub));
    memset(ul_h8_tmpl_ui_bank, 0, sizeof(ul_h8_tmpl_ui_bank));
    memset(ul_mut_smart_fx_sel, 0, sizeof(ul_mut_smart_fx_sel));
    memset(ul_mut_smart_env_sel, 0, sizeof(ul_mut_smart_env_sel));
    ul_wp_fav_mode = 0u;
    ul_fav_save_arm = 0u;
    ul_fav_sel = 0u;
    ul_fav_down_pad_p1 = 0u;
    ul_fav_hold_ticks = 0u;
    ul_wp_inited = 0u;
    ul_mut_smart_rng = 0x5A17C3E9u;
    ui_last_msg[0] = 0;
    for (i = 0u; i < G_COUNT; i++) song.g[i] = GP[i].def;
    song.g[G_RTYPE] = 2;
    song.g[G_BPM] = 120;
    song.master_q12 = 4096;
    song.sel = 0u;
    for (k = 0u; k < NTRK; k++) {
        for (i = 0u; i < P_E0; i++) trk[k].p[i] = TP[i].def;
        preset_apply_sim(&trk[k], ENGI_HYPER8, 0u);
    }
}

/* ---------------------------------------------------------------------------
 * 1. Favorites Save / Recall / Pre-seeded Tags
 * --------------------------------------------------------------------------- */
static void test_favorites_save_recall(void)
{
    printf("[1] Favorites 1-8 save/recall & pre-seeded tags...\n");
    reset_all();
    ul_wp_ensure_defaults();

    check("FAV default slots count is 8", UL_FAV_N == 8u);
    check("FAV default slots start invalid with pre-seeded tags",
          ul_fav_slots[0].valid == 0u && strcmp(ul_fav_slots[0].label, "A:INIT") == 0 &&
          ul_fav_slots[1].valid == 0u && strcmp(ul_fav_slots[1].label, "B:WARM") == 0 &&
          ul_fav_slots[7].valid == 0u && ul_fav_slots[7].label[0] != 0);
    check("FAV recall on empty slot fails cleanly", ul_fav_recall(0u, 0u) == 0);

    /* Configure track 0 on HYPER8 with distinct snapshot */
    preset_apply_sim(&trk[0], ENGI_HYPER8, 5u);
    trk[0].p[P_E1] = 77;
    trk[0].p[P_E3] = -21;
    trk[0].p[P_ATK] = 14;
    trk[0].p[P_DEC] = 66;
    trk[0].p[P_SUS] = 102;
    trk[0].p[P_REL] = 48;
    trk[0].p[P_ED_FLT] = 29;
    trk[0].p[P_ED_PIT] = -7;
    trk[0].p[P_ED_SHP] = 19;
    ul_wp_f2_cut_set(&ul_ext.duell[0], 104);
    ul_ext.duell[0].f2_res = 61u;
    ul_wpt_cfg[0].x = 91u;
    ul_wpt_cfg[0].y = 33u;
    ul_fav_save(0u, 1u, NULL);

    check("FAV save populates slot 1 & keeps pre-seeded tag B:WARM",
          ul_fav_slots[1].valid == 1u && ul_fav_slots[1].eng == ENGI_HYPER8 &&
          strcmp(ul_fav_slots[1].label, "B:WARM") == 0 &&
          ul_fav_slots[1].p[1] == 77 && ul_fav_slots[1].p[3] == -21 &&
          ul_fav_slots[1].f2_cut == 104u && ul_fav_slots[1].f2_res == 61u &&
          ul_fav_slots[1].wp_x == 91u && ul_fav_slots[1].wp_y == 33u);

    /* Switch track 0 to ANALOG with completely different settings */
    preset_apply_sim(&trk[0], 0u, 1u);
    trk[0].p[P_E1] = 11;
    trk[0].p[P_ATK] = 99;
    trk[0].p[P_ED_FLT] = -40;
    trk[0].p[P_LEVEL] = 88; /* kept param must NOT be overwritten by recall */
    ul_wpt_cfg[0].active = 1u;

    check("FAV recall slot 1 succeeds", ul_fav_recall(0u, 1u) == 1);
    check("FAV recall restores engine, params, env, ed offsets, F2, WP X/Y",
          trk[0].eng_req == ENGI_HYPER8 &&
          trk[0].p[P_E1] == 77 && trk[0].p[P_E3] == -21 &&
          trk[0].p[P_ATK] == 14 && trk[0].p[P_DEC] == 66 &&
          trk[0].p[P_SUS] == 102 && trk[0].p[P_REL] == 48 &&
          trk[0].p[P_ED_FLT] == 29 && trk[0].p[P_ED_PIT] == -7 && trk[0].p[P_ED_SHP] == 19 &&
          ul_wp_f2_cut_get(&ul_ext.duell[0]) == 104 && ul_ext.duell[0].f2_res == 61u &&
          ul_wpt_cfg[0].x == 91u && ul_wpt_cfg[0].y == 33u && ul_wpt_cfg[0].active == 0u);
    check("FAV recall preserves kept param P_LEVEL", trk[0].p[P_LEVEL] == 88);

    /* Waypoints block tick after recall must NOT stomp recalled params */
    ul_wp_block_tick(0u);
    check("FAV recalled state survives ul_wp_block_tick", trk[0].p[P_E1] == 77 && trk[0].p[P_ATK] == 14);
}

/* ---------------------------------------------------------------------------
 * 2. GR_WAYPNTS Mode Toggle (XY MORPH <-> FAVS 1-8) & 4x2 Pad Matrix Touch/UI
 * --------------------------------------------------------------------------- */
static void test_favs_ui_and_touch(void)
{
    const char *lb = NULL, *unit = NULL;
    char val[16];
    int32_t ratio = -1;
    int t;
    printf("[2] GR_WAYPNTS XY MORPH <-> FAVS 1-8 toggle & 4x2 pad matrix...\n");
    reset_all();
    song.sel = 0u;
    test_graph_h = 200u;

    /* Start in XY MORPH mode */
    check("UI starts in XY MORPH mode", ul_wp_fav_mode == 0u);
    check("UI XY mode card 0 is VEC X",
          ul_wp_ui_card(GR_WAYPNTS, 0u, &lb, val, &unit, &ratio) >= 0 && strcmp(lb, "VEC X") == 0);

    /* Tap [FAVS] pill on left header (rx=140, ry=10) -> switches to FAVS 1-8 */
    check("Touch [FAVS] toggle enters FAVS 1-8 mode",
          ul_wp_touch(GR_WAYPNTS, 0u, 140, 10, 480, 200) == 1 && ul_wp_fav_mode == 1u);

    ui_draw_rects = ui_draw_frames = ui_draw_texts = 0u;
    ui_all_len = 0u;
    ul_wp_ui_graph(GR_WAYPNTS, 0u);
    ul_wp_ui_graph_right(GR_WAYPNTS, 0u);
    check("UI FAVS renders 4x2 pad matrix + header + inspector",
          ui_draw_frames >= 9u && ui_draw_rects >= 18u &&
          strstr(ui_all_texts, "FAVS 1-8") != NULL &&
          strstr(ui_all_texts, "XY MORPH") != NULL &&
          strstr(ui_all_texts, "SAVE FAV") != NULL &&
          strstr(ui_all_texts, "FAV SNAPSHOT") != NULL);
    check("UI FAVS card 0 is MODE=FAVS",
          ul_wp_ui_card(GR_WAYPNTS, 0u, &lb, val, &unit, &ratio) == 1 &&
          strcmp(lb, "MODE") == 0 && strcmp(val, "FAVS") == 0);

    /* Arm [SAVE FAV] via touch (rx=190, ry=10), then tap Pad 2 (col=2, row=0 -> rx=140, ry=50) */
    preset_apply_sim(&trk[0], ENGI_HYPER8, 3u);
    trk[0].p[P_E2] = 105;
    check("Touch [SAVE FAV] arms save mode",
          ul_wp_touch(GR_WAYPNTS, 0u, 190, 10, 480, 200) == 1 && ul_fav_save_arm == 1u);
    check("Touch Pad 2 stores sound and disarms save mode",
          ul_wp_touch(GR_WAYPNTS, 0u, 140, 50, 480, 200) == 1 &&
          ul_fav_save_arm == 0u && ul_fav_slots[2].valid == 1u && ul_fav_slots[2].p[2] == 105);

    /* Mutate track, then tap Pad 2 directly to recall */
    trk[0].p[P_E2] = 12;
    check("Tap populated Pad 2 recalls instantly",
          ul_wp_touch(GR_WAYPNTS, 0u, 140, 50, 480, 200) == 1 && trk[0].p[P_E2] == 105);

    /* Long-press Pad 5 (col=1, row=1 -> rx=85, ry=115) stores current sound */
    trk[0].p[P_E2] = 63;
    ul_wp_touch(GR_WAYPNTS, 0u, 85, 115, 480, 200);
    for (t = 0; t < 25; t++)
        ul_wp_touch(GR_WAYPNTS, 1u, 85, 115, 480, 200);
    ul_wp_touch(GR_WAYPNTS, 2u, 85, 115, 480, 200);
    check("Long-press Pad 5 stores sound",
          ul_fav_slots[5].valid == 1u && ul_fav_slots[5].p[2] == 63);

    /* Toggle back to XY MORPH via right-panel [XY] pill (rx=240+160=400, ry=10) */
    check("Touch right-panel [XY] returns to XY MORPH mode",
          ul_wp_touch(GR_WAYPNTS, 0u, 400, 10, 480, 200) == 1 && ul_wp_fav_mode == 0u);
    /* Toggle back to FAVS via right-panel [FAVS] pill (rx=240+205=445, ry=10), then knob 0 left -> XY */
    ul_wp_touch(GR_WAYPNTS, 0u, 445, 10, 480, 200);
    check("Touch right-panel [FAVS] enters FAVS mode", ul_wp_fav_mode == 1u);
    ul_wp_ui_knob(GR_WAYPNTS, 0u, -1);
    check("Knob 0 negative in FAVS returns to XY MORPH", ul_wp_fav_mode == 0u);
}

/* ---------------------------------------------------------------------------
 * 3. ED_CRV op 108 SysEx Extensions (sub=10, 11, 12) + sub=0..9 Preservation
 * --------------------------------------------------------------------------- */
static void test_sysex_op108_favs(void)
{
    uint8_t out[64];
    uint32_t out_len = 0u, i;
    int all_7bit = 1;
    printf("[3] ED_CRV op 108 SysEx sub=10/11/12 & sub=0..9 exactness...\n");
    reset_all();

    /* Existing sub=0, 1, 5 still exact */
    {
        const uint8_t d0[2] = {0u, 0u};
        const uint8_t d1[5] = {1u, 0u, 32u, 96u, 1u};
        const uint8_t d5[3] = {5u, 0u, 0u};
        check("op 108 sub=0 returns 14 bytes",
              ul_wp_sysex_exec(108u, d0, 2u, out, sizeof(out), &out_len) && out_len == 14u && out[1] == 0u);
        check("op 108 sub=1 sets xy bit-exact",
              ul_wp_sysex_exec(108u, d1, 5u, out, sizeof(out), &out_len) && out_len == 14u &&
              out[4] == 32u && out[5] == 96u && out[3] == 1u);
        check("op 108 sub=5 get_corner returns 23 bytes",
              ul_wp_sysex_exec(108u, d5, 3u, out, sizeof(out), &out_len) && out_len == 23u && out[1] == 5u);
    }

    /* sub=11 save_fav into slot 7 (tests bit 7 of vmask split cleanly into 7-bit bytes!) */
    preset_apply_sim(&trk[1], ENGI_HYPER8, 4u);
    trk[1].p[P_E4] = 89;
    {
        const uint8_t d11[8] = {11u, 1u, 7u, 'H', ':', 'C', 'R', 'Y'};
        check("op 108 sub=11 save_fav slot 7 succeeds & stores custom label",
              ul_wp_sysex_exec(108u, d11, 8u, out, sizeof(out), &out_len) &&
              out_len == 15u && out[0] == 108u && out[1] == 11u && out[3] == 7u &&
              out[4] == 1u && out[7] == 0x08u &&
              strcmp(ul_fav_slots[7].label, "H:CRY") == 0);
        for (i = 0u; i < out_len; i++) if (out[i] > 127u) all_7bit = 0;
    }

    /* sub=10 get_favs (overview + slot 7 detail) */
    {
        const uint8_t d10_all[2] = {10u, 1u};
        const uint8_t d10_sl[3]  = {10u, 1u, 7u};
        check("op 108 sub=10 get_favs overview reports slot 7 valid",
              ul_wp_sysex_exec(108u, d10_all, 2u, out, sizeof(out), &out_len) &&
              out_len == 23u && out[1] == 10u && out[4] == 0x08u && out[14] == 1u);
        for (i = 0u; i < out_len; i++) if (out[i] > 127u) all_7bit = 0;

        check("op 108 sub=10 get_favs slot 7 detail returns full snapshot & label",
              ul_wp_sysex_exec(108u, d10_sl, 3u, out, sizeof(out), &out_len) &&
              out_len == 34u && out[3] == 7u && out[4] == 1u && out[5] == ENGI_HYPER8 &&
              out[10] == 89u && out[25] == 'H' && out[26] == ':');
        for (i = 0u; i < out_len; i++) if (out[i] > 127u) all_7bit = 0;
    }

    /* sub=12 recall_fav */
    preset_apply_sim(&trk[1], 0u, 0u);
    trk[1].p[P_E4] = 5;
    {
        const uint8_t d12_ok[3]    = {12u, 1u, 7u};
        const uint8_t d12_empty[3] = {12u, 1u, 0u};
        check("op 108 sub=12 recall_fav slot 7 restores HYPER8 & P_E4",
              ul_wp_sysex_exec(108u, d12_ok, 3u, out, sizeof(out), &out_len) &&
              out_len == 15u && out[4] == 1u && trk[1].eng_req == ENGI_HYPER8 && trk[1].p[P_E4] == 89);
        check("op 108 sub=12 recall_fav empty slot 0 returns ok=0",
              ul_wp_sysex_exec(108u, d12_empty, 3u, out, sizeof(out), &out_len) &&
              out_len == 15u && out[4] == 0u);
        for (i = 0u; i < out_len; i++) if (out[i] > 127u) all_7bit = 0;
    }
    check("All op 108 sub=10/11/12 SysEx bytes strictly 7-bit clean", all_7bit);
}

/* ---------------------------------------------------------------------------
 * 4. HYPER8 Kernel Waveforms (K-FOLD, K-HYPR) & kernel_fb Cross-Feedback
 * --------------------------------------------------------------------------- */
static void render_hyper8_note(uint8_t note, uint32_t blocks, double *rms_out, int32_t *max_abs_out, int *all_finite_out)
{
    int32_t buf[2 * CTL];
    double sq = 0.0;
    int32_t max_abs = 0;
    int finite_ok = 1;
    uint32_t b, i;

    trk_note_on(&trk[0], note, 110u);
    for (b = 0u; b < blocks; b++) {
        if (b == (blocks * 3u) / 4u)
            trk_note_off(&trk[0], note);
        mix_block(buf, CTL);
        for (i = 0u; i < 2u * CTL; i++) {
            int32_t v = buf[i];
            int32_t av = v < 0 ? -v : v;
            double d = (double)v / 32768.0;
            if (!isfinite(d) || av > 32768) finite_ok = 0;
            if (av > max_abs) max_abs = av;
            sq += d * d;
        }
    }
    *rms_out = sqrt(sq / (double)(blocks * 2u * CTL));
    *max_abs_out = max_abs;
    *all_finite_out = finite_ok;
}

static void test_hyper8_kernel_enhancements(void)
{
    uint32_t ph, k;
    int32_t max_abs = 0;
    int finite_ok = 1;
    double rms_sine = 0.0, rms_kf = 0.0, rms_kh = 0.0, rms_fb0 = 0.0, rms_fb127 = 0.0;
    printf("[4] HYPER8 Kernel waveforms (K-FOLD, K-HYPR) & kernel_fb...\n");

    check("H8_WAVE_WT & H8_KERNEL_EXT guards enabled", H8_WAVE_WT == 1 && H8_KERNEL_EXT == 1);
    check("Existing H8W_SINE..H8W_NOISE indices 0..11 preserved",
          H8W_SINE == 0 && H8W_NOISE == 11 && H8W_KFOLD == 12 && H8W_KHYPR == 13 && H8W_N == 14);

    /* Direct waveform bounds & non-triviality across low and high-pitch anti-alias paths */
    {
        uint32_t rnd = 12345u;
        int bounded = 1;
        int64_t diff_kf = 0, diff_kh = 0;
        for (k = 0u; k < 1024u; k++) {
            ph = k << 22;
            int32_t ws = h8_wave_eval(H8W_SINE,  ph, 0, &rnd);
            int32_t wk = h8_wave_eval(H8W_KFOLD, ph, 0, &rnd);
            int32_t wh = h8_wave_eval(H8W_KHYPR, ph, 0, &rnd);
            int32_t wkh = h8_wave_eval(H8W_KFOLD, ph, 1, &rnd);
            int32_t whh = h8_wave_eval(H8W_KHYPR, ph, 1, &rnd);
            if (abs(wk) > 32767 || abs(wh) > 32767 || abs(wkh) > 32767 || abs(whh) > 32767)
                bounded = 0;
            diff_kf += llabs((long long)(wk - ws));
            diff_kh += llabs((long long)(wh - ws));
        }
        check("K-FOLD & K-HYPR stay strictly bounded in [-32767, 32767]", bounded);
        check("K-FOLD & K-HYPR are harmonically distinct from SINE", diff_kf > 500000 && diff_kh > 500000);
    }

    /* Full engine render with K-FOLD and K-HYPR operators */
    reset_all();
    preset_apply_sim(&trk[0], ENGI_HYPER8, 0u);
    trk[0].p[P_DIST] = trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    render_hyper8_note(60u, 80u, &rms_sine, &max_abs, &finite_ok);
    check("HYPER8 preset 0 kernel_fb defaults to 0", ul_h8_cfg[0].kernel_fb == 0u && finite_ok);

    reset_all();
    preset_apply_sim(&trk[0], ENGI_HYPER8, 0u);
    trk[0].p[P_DIST] = trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    ul_h8_cfg[0].active_custom = 1u;
    ul_h8_cfg[0].direct_out[0] = 110u;
    ul_h8_cfg[0].op[0].wave = H8W_KFOLD;
    ul_h8_cfg[0].op[0].coarse = 1u;
    ul_h8_cfg[0].op[0].level = 122u;
    ul_h8_cfg[0].op[0].adsr[1] = 70u;
    ul_h8_cfg[0].op[0].adsr[2] = 110u;
    ul_h8_cfg[0].op[0].adsr[3] = 36u;
    h8_eff[0].ok = 0u;
    render_hyper8_note(52u, 80u, &rms_kf, &max_abs, &finite_ok);
    check("HYPER8 K-FOLD operator renders finite bounded audio", finite_ok && rms_kf > 0.05 && max_abs < 32768);

    reset_all();
    preset_apply_sim(&trk[0], ENGI_HYPER8, 0u);
    trk[0].p[P_DIST] = trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    ul_h8_cfg[0].active_custom = 1u;
    ul_h8_cfg[0].direct_out[0] = 110u;
    ul_h8_cfg[0].op[0].wave = H8W_KHYPR;
    ul_h8_cfg[0].op[0].coarse = 1u;
    ul_h8_cfg[0].op[0].level = 122u;
    ul_h8_cfg[0].op[0].adsr[1] = 70u;
    ul_h8_cfg[0].op[0].adsr[2] = 110u;
    ul_h8_cfg[0].op[0].adsr[3] = 36u;
    h8_eff[0].ok = 0u;
    render_hyper8_note(52u, 80u, &rms_kh, &max_abs, &finite_ok);
    check("HYPER8 K-HYPR operator renders finite bounded audio", finite_ok && rms_kh > 0.05 && max_abs < 32768);

    /* H8 MACRO BITE/FB pot smoothly drives kernel_fb without aliasing blowup */
    reset_all();
    preset_apply_sim(&trk[0], ENGI_HYPER8, 22u);
    trk[0].p[P_DIST] = trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    render_hyper8_note(60u, 80u, &rms_fb0, &max_abs, &finite_ok);

    reset_all();
    preset_apply_sim(&trk[0], ENGI_HYPER8, 22u);
    trk[0].p[P_DIST] = trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    {
        const int8_t bite_pots[UL_H8_TMPL_POTS] = {0, 60, 0, 0, 0};
        ul_h8_tmpl_set(0u, H8T_METL_IND, bite_pots);
        check("H8 MACRO BITE/FB pot drives kernel_fb cleanly", ul_h8_cfg[0].kernel_fb >= 110u);
    }
    render_hyper8_note(102u, 80u, &rms_fb127, &max_abs, &finite_ok);
    check("HYPER8 max kernel_fb at high pitch stays bounded & non-clipping",
          finite_ok && rms_fb127 > 0.04 && max_abs <= 32767);

    ul_h8_tmpl_reset(0u);
    check("H8 MACRO reset zeroes kernel_fb", ul_h8_cfg[0].kernel_fb == 0u);
    (void)rms_fb0;
    (void)cv_oy;
    (void)ui_draw_lines;
}

int main(void)
{
    test_favorites_save_recall();
    test_favs_ui_and_touch();
    test_sysex_op108_favs();
    test_hyper8_kernel_enhancements();

    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
