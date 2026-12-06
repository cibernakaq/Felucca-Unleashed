/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host verification for Lote 2C (480x360 HOLD=FX & FX>FX Vertical LED Faders + Signal Chain):
 *   1. ul_is_full_480_graph(GR_FX) == 1 and ul_view_full_panel_graph() == 1 at 480x360
 *   2. LAYER_FX (HOLD = FX) 480x360 virtual framebuffer render:
 *      - non-blank ink/widget pixels in BOTH left (x < 240) and right (x >= 240) halves
 *      - non-blank pixels in BOTH upper (ry < 90) and lower (90 <= ry < 210) graph-bay bands
 *      - interactive layer_fx_touch() hit-box tests (4x4 pads, LATCH/HOLD, MUTE/SOLO, track select, ALL FX OFF)
 *   3. GR_FX (FX > FX) 480x360 virtual framebuffer render:
 *      - 4 modern vertical LED faders spanning y=14..210 on left pane + Signal Chain Flow Diagram on right pane
 *      - non-blank pixels in BOTH left/right halves AND upper/lower bands (catches 240x240 or 82px bar regressions)
 *      - interactive graph_fx_touch() drag tests across DIST/CHOR/DLY/REV
 *   4. Multi-palette lint sweep (ink=0, oob=0, ovl=0) across 480x360 and 240x240 compact sanity check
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

/* Stubs for external Mutable Instruments DSP units */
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

/* HAL & Display Stubs + Virtual 480x360 Framebuffer + Lint Instrumentation */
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
static int32_t fm1_enc_take(uint32_t e)
{
    int32_t s = host_enc[e % 7u];
    host_enc[e % 7u] = 0;
    return s;
}
static void fm1_wdt_feed(void) {}
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}

static uint16_t host_screen[480 * 360];
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = 0; j < h && y + j < 360u; j++)
        for (i = 0; i < w && x + i < 480u; i++)
            host_screen[(y + j) * 480u + x + i] = (uint16_t)((c >> 8) | (c << 8));
}
static void lcd_sync(void) {}
static void lcd_power(uint32_t s) { (void)s; }
static void lcd_wake_now(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    uint32_t i, j;
    for (j = 0; j < h && y + j < 360u; j++)
        for (i = 0; i < w && x + i < 480u; i++)
            host_screen[(y + j) * 480u + x + i] = p[j * w + i];
}
static struct { uint32_t stage; } felucca_dbg;
#define FELUCCA_FLASH 0
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "TEST"
#endif

typedef struct {
    int32_t x0, y0, x1, y1;
    char s[32];
} lint_box_t;
static lint_box_t lint_boxes[512];
static uint32_t lint_nbox = 0u, lint_ink = 0u, lint_oob = 0u, lint_ovl = 0u;
static int32_t lint_max_w = 480, lint_max_h = 360;
static int lint_active = 0;

/* Forward-declared from gfx.c for slice-aware lint checks */
static uint32_t cv_w, cv_h;
static int32_t cv_oy;

static void lint_hk_ink(uint16_t ink, uint16_t bg)
{
    if (lint_active && ink == bg) {
        lint_ink++;
        printf("  [LINT INK] ink=%04x == bg=%04x\n", ink, bg);
    }
}
static void lint_hk_text(int32_t x0, int32_t y0, int32_t x1, int32_t y1, const char *s, uint32_t flags)
{
    (void)flags;
    if (!lint_active)
        return;
    /* Ignore items completely outside the current vertical canvas slice (handled by adjacent slice) */
    if (y1 <= 0 || y0 >= (int32_t)cv_h)
        return;
    int32_t py0 = y0 - cv_oy, py1 = y1 - cv_oy;
    if (x0 < 0 || py0 < 0 || x1 > lint_max_w || py1 > lint_max_h) {
        lint_oob++;
        printf("  [LINT OOB] '%s' (%d,%d..%d,%d) outside %dx%d\n", s ? s : "", x0, py0, x1, py1, lint_max_w, lint_max_h);
    }
    for (uint32_t i = 0u; i < lint_nbox; i++) {
        const lint_box_t *b = &lint_boxes[i];
        if (x0 < b->x1 && x1 > b->x0 && y0 < b->y1 && y1 > b->y0) {
            lint_ovl++;
            printf("  [LINT OVL] '%s' (%d,%d..%d,%d) overlaps '%s' (%d,%d..%d,%d)\n",
                   s ? s : "", x0, y0, x1, y1, b->s, b->x0, b->y0, b->x1, b->y1);
        }
    }
    if (lint_nbox < 512u) {
        lint_boxes[lint_nbox].x0 = x0;
        lint_boxes[lint_nbox].y0 = y0;
        lint_boxes[lint_nbox].x1 = x1;
        lint_boxes[lint_nbox].y1 = y1;
        snprintf(lint_boxes[lint_nbox].s, 32, "%s", s ? s : "");
        lint_nbox++;
    }
}
static void lint_hk_blit(uint32_t x, uint32_t y)
{
    (void)x; (void)y;
    lint_nbox = 0u;
}
#define GFX_HOOK_INK(ink, bg) lint_hk_ink(ink, bg)
#define GFX_HOOK_TEXT(x0, y0, x1, y1, s, flags) lint_hk_text(x0, y0, x1, y1, s, flags)
#define GFX_HOOK_BLIT(x, y, r0) lint_hk_blit(x, y)
#define GFX_HOOK_BEGIN() (lint_nbox = 0u)
#define GFX_HOOK_PIXELS(n) ((void)(n))

static uint8_t emit_buf[64];
static uint32_t emit_len = 0u;
static void ed_b(uint32_t b)
{
    if (emit_len < sizeof(emit_buf))
        emit_buf[emit_len++] = (uint8_t)(b & 0xFFu);
}

static uint32_t host_slots[3u * 0x14000u / 4u];
#define SMP_USER_XIP(k) ((const uint8_t *)host_slots + (k) * SMP_USER_SIZE)
static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi);

#include "../firmware/src/gfx.c"
#include "../firmware/src/panel.c"
#include "../firmware/src/ui.c"
#include "../firmware/src/menu_items.c"
#include "../firmware/src/icons.c"
#define ul_wp_fmt_signed ul_wp_fmt_signed_wavepro
#include "../firmware/src/unleashed/lote18/ul_wave_pro.c"
#undef ul_wp_fmt_signed
#include "../firmware/src/ui_graph.c"
#include "../firmware/src/ui_draw.c"
#include "../firmware/src/ui_menu.c"
#include "../firmware/src/ui_input.c"
#include "../firmware/src/ui_layer.c"
#define up_pat_count up_pat_count_upreset
#define ul_up_pat_read ul_up_pat_read_upreset
#include "../firmware/src/upreset.c"
#undef up_pat_count
#undef ul_up_pat_read
#define ST_PAYLOAD_MAX 3840u
#include "../firmware/src/project.c"
#include "../firmware/src/unleashed/fs1_ul.c"

static int g_pass = 0, g_fail = 0;

static void check(const char *name, int cond)
{
    if (cond) {
        g_pass++;
        printf("  [PASS] %s\n", name);
    } else {
        g_fail++;
        printf("  [FAIL] %s\n", name);
    }
}

static int find_page_by_graph(uint32_t g)
{
    for (uint32_t i = 0u; i < NPAGES; i++)
        if (PAGES[i].graph == g)
            return (int)i;
    return -1;
}

static void reset_ui_480(void)
{
    memset(trk, 0, sizeof trk);
    memset(&song, 0, sizeof song);
    memset(&ui, 0, sizeof ui);
    memset(&ul_ext, 0, sizeof ul_ext);
    memset(&ul_ins3, 0, sizeof ul_ins3);
    memset(&ul_voc_cfg, 0, sizeof ul_voc_cfg);
    memset(&afb_cfg, 0, sizeof afb_cfg);
    memset(&ul_mlim, 0, sizeof ul_mlim);
    memset(&ul_mc, 0, sizeof ul_mc);
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    for (uint32_t i = 0u; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (uint32_t i = 0u; i < NTRK; i++) {
        track_defaults(&trk[i]);
        set_engine_of(&trk[i], TRK_DEF[i][0]);
        apply_preset_to(&trk[i], TRK_DEF[i][1]);
        trk[i].engine = trk[i].eng_req;
        track_defaults_steps(&trk[i]);
    }
    memcpy((void *)perf_map, PF_DEF, sizeof PF_DEF);
    perf_held = perf_latched = perf_act = perf_kill = perf_latch_on = perf_solo = 0u;
    perf_k[0] = perf_k[1] = perf_k[2] = perf_k[3] = 0;
    panel = PANEL_DEFAULT;
    settings.palette = UI_DEFAULT_INDEX;
    palette_set(UI_DEFAULT_INDEX);
    ul_lay.host_w = 480u;
    ul_lay.host_h = 360u;
    ul_lay_sync();
    memset(host_screen, 0, sizeof host_screen);
}

/* Count pixels inside [x0..x1) x [y0..y1) that differ from BOTH T_BG and T_SURF */
static uint32_t count_non_blank_px(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    uint16_t s_bg = swap16(T_BG);
    uint16_t s_sf = swap16(T_SURF);
    uint32_t cnt = 0u;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 480) x1 = 480;
    if (y1 > 360) y1 = 360;
    for (int32_t y = y0; y < y1; y++) {
        for (int32_t x = x0; x < x1; x++) {
            uint16_t px = host_screen[y * 480 + x];
            if (px != s_bg && px != s_sf)
                cnt++;
        }
    }
    return cnt;
}

static void test_layer_fx_480(void)
{
    printf("\n[1] Full-Screen 480x360 HOLD = FX (LAYER_FX)...\n");
    reset_ui_480();
    ui.layer = LAYER_FX;
    ui.ly = LAYER_FX;
    ui.lock = LAYER_FX;
    ui.force = 1;

    /* Activate some FX, mute/solo, and track sends */
    perf_held = PF_BIT(PF_R16) | PF_BIT(PF_FLG);
    perf_act = PF_BIT(PF_R16) | PF_BIT(PF_FLG);
    perf_k[0] = -42;
    perf_k[2] = 65;
    trk[0].p[P_DIST] = 90;
    trk[0].p[P_CHOR] = 48;
    trk[0].p[P_DLY] = 80;
    trk[0].p[P_REV] = 110;
    trk[1].p[P_MUTE] = 1;
    perf_solo = 0x04u; /* T3 soloed */

    lcd_fill(0, 0, 480u, 360u, T_BG);
    ui_draw();

    int32_t gy = (int32_t)ul_lay.graph_y;
    int32_t gh = (int32_t)ul_lay.graph_h;
    check("480x360 graph_y == 78 and graph_h == 240", gy == 78 && gh == 240);

    uint32_t lu = count_non_blank_px(4, gy, 236, gy + 90);
    uint32_t ll = count_non_blank_px(4, gy + 90, 236, gy + 210);
    uint32_t ru = count_non_blank_px(244, gy, 476, gy + 90);
    uint32_t rl = count_non_blank_px(244, gy + 90, 476, gy + 210);
    printf("  LAYER_FX non-blank px: L_upper=%u L_lower=%u R_upper=%u R_lower=%u\n", lu, ll, ru, rl);

    check("LAYER_FX left-upper (x<240, ry<90) has non-blank pixels", lu > 300u);
    check("LAYER_FX left-lower (x<240, 90<=ry<210) has non-blank pixels", ll > 500u);
    check("LAYER_FX right-upper (x>=240, ry<90) has non-blank pixels", ru > 300u);
    check("LAYER_FX right-lower (x>=240, 90<=ry<210) has non-blank pixels", rl > 500u);

    /* Touch tests matching layer_fx_wide() boxes */
    perf_held = perf_latched = perf_act = 0u;
    perf_latch_on = 0u;
    perf_solo = 0u;
    trk[1].p[P_MUTE] = 0;

    int32_t pad_h = lfw_pad_h(gh);
    int32_t pad0_x = LFW_PAD_X(0) + LFW_PAD_W / 2;
    int32_t pad0_y = gy + LFW_PAD_Y0 + pad_h / 2;
    check("Touch pad 0 DOWN activates PF_R8 in HOLD mode",
          layer_fx_touch(0u, pad0_x, pad0_y) == 1 && (perf_held & PF_BIT(PF_R8)) != 0u);
    check("Touch pad 0 UP releases PF_R8 in HOLD mode",
          layer_fx_touch(2u, pad0_x, pad0_y) == 1 && (perf_held & PF_BIT(PF_R8)) == 0u);

    /* Toggle LATCH via LATCH pill */
    check("Touch LATCH pill toggles perf_latch_on == 1",
          layer_fx_touch(0u, LFW_LATCH_X + 10, gy + LFW_LATCH_Y + 6) == 1 && perf_latch_on == 1u);
    int32_t pad5_x = LFW_PAD_X(1) + LFW_PAD_W / 2;
    int32_t pad5_y = gy + LFW_PAD_Y0 + (pad_h + 4) + pad_h / 2;
    check("Touch pad 5 DOWN in LATCH mode latches PF_HPF",
          layer_fx_touch(0u, pad5_x, pad5_y) == 1 && (perf_latched & PF_BIT(PF_HPF)) != 0u);
    layer_fx_touch(2u, pad5_x, pad5_y);
    check("Touch pad 5 UP in LATCH mode keeps PF_HPF latched",
          (perf_latched & PF_BIT(PF_HPF)) != 0u);

    /* Track T2 MUTE & T3 SOLO & T4 Select */
    int32_t row_h = lfw_row_h(gh);
    int32_t t2_y = gy + LFW_ROW_Y0 + 1 * (row_h + 4) + 8;
    int32_t t3_y = gy + LFW_ROW_Y0 + 2 * (row_h + 4) + 8;
    int32_t t4_y = gy + LFW_ROW_Y0 + 3 * (row_h + 4) + 12;
    check("Touch T2 MUTE pill toggles trk[1].p[P_MUTE]",
          layer_fx_touch(0u, LFW_MUTE_X + 10, t2_y) == 1 && trk[1].p[P_MUTE] == 1);
    check("Touch T3 SOLO pill toggles perf_solo bit 2",
          layer_fx_touch(0u, LFW_SOLO_X + 10, t3_y) == 1 && (perf_solo & 0x04u) != 0u);
    check("Touch T4 row selects track 3",
          layer_fx_touch(0u, LFW_ROW_X + 120, t4_y) == 1 && song.sel == 3u);

    /* ALL FX OFF panic pill */
    check("Touch ALL FX OFF panic pill clears perf_held/latched/solo/macros",
          layer_fx_touch(0u, LFW_PANIC_X + 10, gy + LFW_PANIC_Y + 6) == 1 &&
          perf_held == 0u && perf_latched == 0u && perf_solo == 0u && perf_k[0] == 0);
}

static void test_gr_fx_480(void)
{
    printf("\n[2] FX > FX (GR_FX) 480x360 Vertical LED Faders & Signal Chain...\n");
    int pg_idx = find_page_by_graph(GR_FX);
    check("PAGES[] has GR_FX page", pg_idx >= 0);
    check("ul_is_full_480_graph(GR_FX) == 1", ul_is_full_480_graph(GR_FX) == 1);

    reset_ui_480();
    ui.home = 0u;
    ui.page = (uint8_t)pg_idx;
    ul_lay_sync();
    check("ul_view_full_panel_graph() == 1 on GR_FX at 480x360", ul_view_full_panel_graph() == 1);

    /* Configure realistic FX signal chain across all stages */
    track_t *t = TSEL;
    t->p[P_DIST] = 96;
    t->p[P_CHOR] = 52;
    t->p[P_DLY] = 78;
    t->p[P_REV] = 112;
    t->p[P_ITYPE] = IT_FOLD;
    t->p[P_IMIX] = 100;
    ul_ext.ins2[0].type = IT_COMP;
    ul_ext.ins2[0].mix = 90;
    ul_ins3[0].type = IT_TAPE;
    ul_ins3[0].mix = 64;
    t->p[P_SLCR] = 1;
    t->p[P_SLDEPTH] = 110;
    ul_voc_cfg[0].mix = 45;
    afb_cfg.on = 1u;
    afb_cfg.time = 24u;
    afb_cfg.amt = 88u;
    song.g[G_DRLVL] = 2; /* PUNCH */
    song.g[G_DRREV] = 95; /* DUCK */
    ul_duck_gain = 22000;
    ul_mc.gr16 = 512;
    ul_mlim.on = 1;
    ul_mlim.s8 = 2;
    perf_act = PF_BIT(PF_ETHR);

    ui.force = 1;
    lcd_fill(0, 0, 480u, 360u, T_BG);
    ui_draw();

    int32_t gy = (int32_t)ul_lay.graph_y;
    int32_t gh = (int32_t)ul_lay.graph_h;

    uint32_t lu = count_non_blank_px(4, gy, 236, gy + 90);
    uint32_t ll = count_non_blank_px(4, gy + 90, 236, gy + 210);
    uint32_t ru = count_non_blank_px(244, gy, 476, gy + 90);
    uint32_t rl = count_non_blank_px(244, gy + 90, 476, gy + 210);
    uint32_t fader_lower = count_non_blank_px(10, gy + 110, 230, gy + 206);
    printf("  GR_FX non-blank px: L_upper=%u L_lower=%u (fader_110..206=%u) R_upper=%u R_lower=%u\n",
           lu, ll, fader_lower, ru, rl);

    check("GR_FX left-upper (x<240, ry<90) has non-blank pixels", lu > 400u);
    check("GR_FX left-lower (x<240, 90<=ry<210) has non-blank LED fader pixels", ll > 600u);
    check("GR_FX lower fader travel (ry=110..206) is richly drawn (no 82px regression)", fader_lower > 500u);
    check("GR_FX right-upper (x>=240, ry<90) has non-blank Signal Chain pixels", ru > 400u);
    check("GR_FX right-lower (x>=240, 90<=ry<210) has non-blank Signal Chain pixels", rl > 500u);

    /* Interactive fader touch-drag tests */
    int32_t c0x = CARD_X(0) + 28;
    int32_t c1x = CARD_X(1) + 28;
    int32_t c2x = CARD_X(2) + 28;
    int32_t c3x = CARD_X(3) + 28;
    check("graph_fx_touch DOWN + MOVE on DIST fader to top sets P_DIST >= 120",
          graph_fx_touch(0u, c0x, 120, 240, gh) == 1 &&
          graph_fx_touch(1u, c0x, 18, 240, gh) == 1 &&
          TSEL->p[P_DIST] >= 120);
    check("graph_fx_touch MOVE on DIST fader to bottom sets P_DIST <= 5",
          graph_fx_touch(1u, c0x, 206, 240, gh) == 1 &&
          TSEL->p[P_DIST] <= 5);
    graph_fx_touch(2u, c0x, 206, 240, gh);

    check("graph_fx_touch drag CHOR/DLY/REV to mid (~50%) updates P_CHOR/P_DLY/P_REV",
          graph_fx_touch(0u, c1x, 112, 240, gh) == 1 && graph_fx_touch(2u, c1x, 112, 240, gh) == 1 &&
          graph_fx_touch(0u, c2x, 112, 240, gh) == 1 && graph_fx_touch(2u, c2x, 112, 240, gh) == 1 &&
          graph_fx_touch(0u, c3x, 112, 240, gh) == 1 && graph_fx_touch(2u, c3x, 112, 240, gh) == 1 &&
          TSEL->p[P_CHOR] >= 55 && TSEL->p[P_CHOR] <= 72 &&
          TSEL->p[P_DLY] >= 55 && TSEL->p[P_DLY] <= 72 &&
          TSEL->p[P_REV] >= 55 && TSEL->p[P_REV] <= 72);
}

static void test_lint_sweep_palettes(void)
{
    printf("\n[3] Multi-Palette Lint Sweep (480x360 & 240x240, ink=0, oob=0, ovl=0)...\n");
    int pg_idx = find_page_by_graph(GR_FX);
    lint_ink = lint_oob = lint_ovl = 0u;
    lint_active = 1;

    /* 480x360 pass */
    reset_ui_480();
    lint_max_w = 480;
    lint_max_h = 360;
    for (uint32_t p = 0u; p < NPALETTES; p++) {
        settings.palette = p;
        palette_set(p);

        /* LAYER_FX */
        ui.layer = LAYER_FX;
        ui.ly = LAYER_FX;
        ui.lock = LAYER_FX;
        perf_held = PF_BIT(PF_R8) | PF_BIT(PF_REV);
        perf_act = PF_BIT(PF_R8) | PF_BIT(PF_REV);
        ui.force = 1;
        draw_layer();

        /* GR_FX */
        ui.layer = ui.ly = ui.lock = 0u;
        ui.home = 0u;
        ui.page = (uint8_t)pg_idx;
        ul_lay_sync();
        TSEL->p[P_DIST] = 85; TSEL->p[P_CHOR] = 40; TSEL->p[P_DLY] = 70; TSEL->p[P_REV] = 100;
        TSEL->p[P_ITYPE] = IT_FOLD; TSEL->p[P_IMIX] = 120;
        ui.force = 1;
        draw_columns();
        draw_graph();
    }

    /* 240x240 compact sanity pass */
    ul_lay.scr_w = 240u;
    ul_lay.scr_h = 240u;
    ul_lay.graph_x = 0u;
    ul_lay.graph_y = Y_GRAPH;
    ul_lay.graph_w = 240u;
    ul_lay.graph_h = H_GRAPH;
    ul_lay.foot_y = Y_FOOT;
    lint_max_w = 240;
    lint_max_h = 240;
    ui.layer = LAYER_FX;
    ui.ly = LAYER_FX;
    ui.lock = LAYER_FX;
    ui.force = 1;
    draw_layer();

    ui.layer = ui.ly = ui.lock = 0u;
    ui.home = 0u;
    ui.page = (uint8_t)pg_idx;
    ui.force = 1;
    draw_columns();
    draw_graph();

    lint_active = 0;
    printf("  Lint totals: ink=%u, oob=%u, ovl=%u\n", lint_ink, lint_oob, lint_ovl);
    check("Zero lint errors across all palettes (ink=0, oob=0, ovl=0)",
          lint_ink == 0u && lint_oob == 0u && lint_ovl == 0u);
}

int main(void)
{
    printf("=== Lote 2C 480x360 FX UI Verification ===\n");
    test_layer_fx_480();
    test_gr_fx_480();
    test_lint_sweep_palettes();
    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
