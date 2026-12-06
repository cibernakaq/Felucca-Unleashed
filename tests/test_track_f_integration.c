/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host Full-Stack Integration Verification for Track F:
 *   1. #58 FRODHES, #59 BS-MONO, #60 GRIMM, #61 VITALIS full firmware wiring
 *      (core.h, engines.c, category.c, params.c, ui.c UL_ENG_FAM, ul_help.c, fx.c)
 *   2. Lote 5C: ul_guru_b3_ext.h (#7 WHEEL OrganVave B3 32 presets & Leslie stereo side,
 *      #48 P600 PM D2 + 12dB/24dB ladder, fx.c frodhes_side/grimm_side + RE-201 delay tap)
 *   3. Lote 6B: GR_VITALIS live harmonic spectrum + waveform canvas (480x360 & 240x240, 0 lint)
 *      and ul_touch_event() routing to layer_touch() (LAYER_FX) & graph_fx_touch() (GR_FX)
 *   4. 61-engine non-INIT boot/switch audit across #0 and #2..#61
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
#define FELUCCA_ID "FM-1_900"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) <= (hi) && (n) <= (hi) - (o))
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v0.70-TEST"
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
#ifndef FM1_TICKS
#define FM1_TICKS() fm1_ticks()
#endif

typedef struct {
    int32_t x0, y0, x1, y1;
    char s[32];
} lint_box_t;
static lint_box_t lint_boxes[512];
static uint32_t lint_nbox = 0u, lint_ink = 0u, lint_oob = 0u, lint_ovl = 0u;
static int32_t lint_max_w = 480, lint_max_h = 360;
static int lint_active = 0;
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

static uint32_t g_pass = 0u, g_fail = 0u;
static void check(const char *name, int cond)
{
    if (cond) {
        g_pass++;
    } else {
        g_fail++;
        printf("  [FAIL] %s\n", name);
    }
}

static void reset_full_host(void)
{
    memset(trk, 0, sizeof trk);
    memset(&song, 0, sizeof song);
    memset(&ui, 0, sizeof ui);
    memset(&undo, 0, sizeof undo);
    memset(&ul_ext, 0, sizeof ul_ext);
    memset(&ul_ins3, 0, sizeof ul_ins3);
    memset(&ul_voc_cfg, 0, sizeof ul_voc_cfg);
    memset(&afb_cfg, 0, sizeof afb_cfg);
    memset(&ul_mlim, 0, sizeof ul_mlim);
    memset(&ul_mc, 0, sizeof ul_mc);
    memset(eng_mem, 0, sizeof eng_mem);
    memset(frodhes_sd, 0, sizeof frodhes_sd);
    memset(grimm_sd, 0, sizeof grimm_sd);
    memset(wheel_b3_sd, 0, sizeof wheel_b3_sd);
    memset(dly_buf, 0, sizeof dly_buf);
    memset(&fx, 0, sizeof fx);
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    for (uint32_t i = 0u; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    song.master_q12 = MASTER_FULL;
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
    memset(&ul_touch_st, 0, sizeof ul_touch_st);
    fm1_ms = 1000u;
    host_ticks = 1000u;
}

static void render_mix_blocks(int32_t *lr_out, uint32_t nblk)
{
    for (uint32_t b = 0u; b < nblk; b++) {
        mix_block(&lr_out[b * 2u * CTL], CTL);
    }
}

static void measure_stereo(const int32_t *lr, uint32_t nsmp, float *rms_l, float *rms_r, float *diff_rms, float *peak)
{
    double sql = 0.0, sqr = 0.0, sqd = 0.0;
    float pk = 0.0f;
    for (uint32_t i = 0u; i < nsmp; i++) {
        float l = (float)lr[2u * i] * (1.0f / 32768.0f);
        float r = (float)lr[2u * i + 1u] * (1.0f / 32768.0f);
        float al = fabsf(l), ar = fabsf(r);
        if (al > pk) pk = al;
        if (ar > pk) pk = ar;
        sql += (double)l * (double)l;
        sqr += (double)r * (double)r;
        sqd += (double)(l - r) * (double)(l - r);
    }
    *rms_l = (float)sqrt(sql / (double)nsmp);
    *rms_r = (float)sqrt(sqr / (double)nsmp);
    *diff_rms = (float)sqrt(sqd / (double)nsmp);
    *peak = pk;
}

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

/* 1. #58..#61 Full Firmware Wiring + Stereo Post/Side Mix */
static void test_engines_58_61_wiring(void)
{
    printf("[1] Engines #58..#61 full wiring & stereo mix_part_run...\n");
    reset_full_host();

    check("UNLEASHED_NENG == 47", UNLEASHED_NENG == 47u);
    check("NENGINES == 62", NENGINES == 62u);
    check("NENG_SHOWN == 61", NENG_SHOWN == 61u);
    check("ENGI_FRODHES==58, ENGI_BSMONO==59, ENGI_GRIMM==60, ENGI_VITALIS==61",
          ENGI_FRODHES == 58u && ENGI_BSMONO == 59u && ENGI_GRIMM == 60u && ENGI_VITALIS == 61u);
    check("ENGINES[58..61] pointers match ENG_FRODHES..ENG_VITALIS",
          ENGINES[58] == &ENG_FRODHES && ENGINES[59] == &ENG_BSMONO &&
          ENGINES[60] == &ENG_GRIMM && ENGINES[61] == &ENG_VITALIS);
    check("N_ENGNAME[58..61] strings match",
          strcmp(N_ENGNAME[58], "FRODHES") == 0 && strcmp(N_ENGNAME[59], "BS-MONO") == 0 &&
          strcmp(N_ENGNAME[60], "GRIMM") == 0 && strcmp(N_ENGNAME[61], "VITALIS") == 0);
    check("PRESET_CAT[58..61] lengths == 24",
          strlen(PRESET_CAT[58]) == 24u && strlen(PRESET_CAT[59]) == 24u &&
          strlen(PRESET_CAT[60]) == 24u && strlen(PRESET_CAT[61]) == 24u);
    check("ENG_VCOST[58..61] non-zero",
          ENG_VCOST[58] > 0u && ENG_VCOST[59] > 0u && ENG_VCOST[60] > 0u && ENG_VCOST[61] > 0u);
    check("UL_HELP_ENG[58..61] & ul_help_page_desc(GR_VITALIS) non-empty",
          UL_HELP_ENG[58].method[0] != 0 && UL_HELP_ENG[59].method[0] != 0 &&
          UL_HELP_ENG[60].method[0] != 0 && UL_HELP_ENG[61].method[0] != 0 &&
          strstr(ul_help_page_desc(GR_VITALIS, FAM_EDIT, "VITALIS"), "VITALIS") != NULL);

    /* UL_ENG_FAM covers every shown engine and contains #58..#61 in expected families */
    uint32_t fam_sum = 0u;
    uint8_t seen[NENGINES];
    memset(seen, 0, sizeof seen);
    int fam_ok = 1;
    int found58 = 0, found59 = 0, found60 = 0, found61 = 0;
    for (uint32_t f = 0u; f < UL_EFAM_N; f++) {
        if (UL_ENG_FAM[f].start != fam_sum)
            fam_ok = 0;
        for (uint32_t j = 0u; j < UL_ENG_FAM[f].count; j++) {
            uint32_t ev = eng_vis(UL_ENG_FAM[f].start + j);
            if (ev >= NENGINES || !eng_ok(ev) || seen[ev])
                fam_ok = 0;
            seen[ev] = 1u;
            if (ev == ENGI_BSMONO && f == 0u) found59 = 1;
            if (ev == ENGI_VITALIS && f == 2u) found61 = 1;
            if (ev == ENGI_FRODHES && f == 3u) found58 = 1;
            if (ev == ENGI_GRIMM && f == 4u) found60 = 1;
        }
        fam_sum += UL_ENG_FAM[f].count;
    }
    check("UL_ENG_FAM sums to NENG_SHOWN & covers every eng_ok once", fam_ok && fam_sum == NENG_SHOWN);
    check("UL_ENG_FAM places BS-MONO(fam0), VITALIS(fam2), FRODHES(fam3), GRIMM(fam4)",
          found58 && found59 && found60 && found61);

    /* Live mix_block() stereo routing for FRODHES & GRIMM side channels + audible BS-MONO & VITALIS */
    enum { NBLK = 180, NSMP = NBLK * CTL };
    static int32_t lr[2 * NSMP];
    static const uint32_t ids[4] = { ENGI_FRODHES, ENGI_BSMONO, ENGI_GRIMM, ENGI_VITALIS };
    static const uint8_t notes[4] = { 60u, 36u, 48u, 60u };
    for (uint32_t k = 0u; k < 4u; k++) {
        reset_full_host();
        for (uint32_t ti = 1u; ti < NTRK; ti++)
            trk[ti].p[P_LEVEL] = 0;
        set_engine_of(&trk[0], ids[k]);
        { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
        if (ids[k] == ENGI_FRODHES) {
            trk[0].p[P_E0] = 0; /* MK1 TINE */
            trk[0].p[P_E4] = 64;
            trk[0].p[P_E5] = 96; /* strong stereo motor tremolo */
        }
        trk_note_on(&trk[0], notes[k], 112u);
        render_mix_blocks(lr, NBLK);
        float rl = 0.0f, rr = 0.0f, dr = 0.0f, pk = 0.0f;
        measure_stereo(lr, NSMP, &rl, &rr, &dr, &pk);
        printf("  #%u %-7s mix_block: rmsL=%.4f rmsR=%.4f stereoDiff=%.4f peak=%.4f\n",
               ids[k], ENGINES[ids[k]]->name, rl, rr, dr, pk);
        check("Engine mix_block audible & bounded", rl > 0.02f && pk < 0.99f);
        if (ids[k] == ENGI_FRODHES)
            check("FRODHES frodhes_side produces stereo L-R diff in fx.c", frodhes_sd[0] == 1u && dr > 0.005f);
        if (ids[k] == ENGI_GRIMM)
            check("GRIMM grimm_side produces stereo L-R diff in fx.c", grimm_sd[0] == 1u && dr > 0.005f);
    }
}

/* 2. Lote 5C: #7 WHEEL B3, #48 P600 PM D2/Slope, fx.c RE-201 */
static void test_lote5c_live_integration(void)
{
    printf("[2] Lote 5C (#7 WHEEL B3, #48 P600 PM D2/Slope, RE-201)...\n");
    enum { NBLK = 160, NSMP = NBLK * CTL };
    static int32_t lr_a[2 * NSMP], lr_b[2 * NSMP];

    /* #7 WHEEL B3 */
    reset_full_host();
    check("ENGINES[7] == &ENG_WHEEL_UL with 32 presets", ENGINES[7] == &ENG_WHEEL_UL && ENG_WHEEL_UL.npresets == 32u);
    check("PRESET_CAT[7] length == 32", strlen(PRESET_CAT[7]) == 32u);
    for (uint32_t ti = 1u; ti < NTRK; ti++) trk[ti].p[P_LEVEL] = 0;
    set_engine_of(&trk[0], 7u);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk[0].p[P_E0] = 3;   /* B3 registration 3 */
    trk[0].p[P_E5] = 110; /* Leslie FAST */
    trk_note_on(&trk[0], 60u, 110u);
    render_mix_blocks(lr_a, NBLK);
    float rl = 0.0f, rr = 0.0f, dr = 0.0f, pk = 0.0f;
    measure_stereo(lr_a, NSMP, &rl, &rr, &dr, &pk);
    int32_t lvl = wheel_ul_level(trk[0].p, 0u);
    printf("  #7 WHEEL B3: rmsL=%.4f rmsR=%.4f stereoDiff=%.4f lvl=%d\n",
           rl, rr, dr, (int)lvl);
    check("WHEEL B3 audible, stereo Leslie side active & level reported",
          rl > 0.02f && wheel_b3_sd[0] == 1u && dr > 0.002f && lvl > 0);

    /* #48 P600: PM D2 + 12dB/24dB Ladder Slope + duell_ui */
    reset_full_host();
    for (uint32_t ti = 1u; ti < NTRK; ti++) trk[ti].p[P_LEVEL] = 0;
    set_engine_of(&trk[0], ENGI_P600);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk[0].p[P_E3] = 48; /* Cutoff */
    trk[0].p[P_E4] = 84; /* Resonance */
    ul_ext.p6[0].rsv = UL_PMD2_OFF;
    trk_note_on(&trk[0], 48u, 110u);
    render_mix_blocks(lr_a, NBLK);

    reset_full_host();
    for (uint32_t ti = 1u; ti < NTRK; ti++) trk[ti].p[P_LEVEL] = 0;
    set_engine_of(&trk[0], ENGI_P600);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk[0].p[P_E3] = 48;
    trk[0].p[P_E4] = 84;
    ul_ext.p6[0].rsv = UL_PMD2_ALL;
    trk[0].p[P_E2] = 96; /* Filter mod envelope depth */
    trk_note_on(&trk[0], 48u, 110u);
    render_mix_blocks(lr_b, NBLK);
    double sq = 0.0;
    for (uint32_t i = 0u; i < 2u * NSMP; i++) {
        double d = (double)(lr_a[i] - lr_b[i]) * (1.0 / 32768.0);
        sq += d * d;
    }
    check("P600 PM D2 (ul_ext.p6[0].rsv) alters rendered output", sqrt(sq / (double)(2u * NSMP)) > 0.01f);

    /* P600 12dB vs 24dB slope */
    reset_full_host();
    for (uint32_t ti = 1u; ti < NTRK; ti++) trk[ti].p[P_LEVEL] = 0;
    set_engine_of(&trk[0], ENGI_P600);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk[0].p[P_E3] = 44; trk[0].p[P_E4] = 72; trk[0].p[P_FTYPE] = UL_GURU_SLOPE_24DB;
    trk_note_on(&trk[0], 48u, 110u);
    render_mix_blocks(lr_a, NBLK);

    reset_full_host();
    for (uint32_t ti = 1u; ti < NTRK; ti++) trk[ti].p[P_LEVEL] = 0;
    set_engine_of(&trk[0], ENGI_P600);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk[0].p[P_E3] = 44; trk[0].p[P_E4] = 72; trk[0].p[P_FTYPE] = UL_GURU_SLOPE_12DB;
    trk_note_on(&trk[0], 48u, 110u);
    render_mix_blocks(lr_b, NBLK);
    sq = 0.0;
    for (uint32_t i = 0u; i < 2u * NSMP; i++) {
        double d = (double)(lr_a[i] - lr_b[i]) * (1.0 / 32768.0);
        sq += d * d;
    }
    check("P600 12dB vs 24dB ladder slope distinct in live render", sqrt(sq / (double)(2u * NSMP)) > 0.01f);

    /* duell_ui K4 PM D2 + GR_DLY3 K2 RE-201 */
    ul_ext.p6[0].rsv = 0u;
    int32_t pm_pg = -1, dly3_pg = -1, ex2_pg = -1;
    for (uint32_t p = 0u; p < NPAGES; p++) {
        if (PAGES[p].graph == GR_NONE && strcmp(PAGES[p].title, "POLY MOD") == 0) pm_pg = (int32_t)p;
        if (PAGES[p].graph == GR_DLY3) dly3_pg = (int32_t)p;
        if (PAGES[p].graph == GR_NONE && strcmp(PAGES[p].title, "EXTRAS 2") == 0) ex2_pg = (int32_t)p;
    }
    check("Found POLY MOD, EXTRAS 2 and GR_DLY3 pages", pm_pg >= 0 && dly3_pg >= 0 && ex2_pg >= 0);
    if (pm_pg >= 0) {
        duell_inline_knob(&PAGES[pm_pg], 3u, 1);
        check("duell_inline_knob POLY MOD K4 adjusts ul_ext.p6[0].rsv (PM D2)",
              ul_ext.p6[0].rsv == 1u);
    }
    if (dly3_pg >= 0) {
        ul_ext.duell_rsv[0] = 0u;
        duell_ui_knob(GR_DLY3, 1u, 1);
        check("duell_ui_knob GR_DLY3 K2 adjusts ul_ext.duell_rsv[0] (RE201)",
              ul_ext.duell_rsv[0] == 1u);
    }
    if (ex2_pg >= 0) {
        int16_t *vp = NULL;
        const param_desc_t *pd = page_desc(&PAGES[ex2_pg], 3u, &vp);
        check("P600 EXTRAS 2 K4 maps to P_FTYPE (SLOPE 24dB/12dB)",
              pd != NULL && strcmp(pd->label, "SLOPE") == 0 && pd->max == 1);
    }

    /* fx.c RE-201 multi-head echo alters delay_run wet output */
    reset_full_host();
    for (uint32_t ti = 1u; ti < NTRK; ti++) trk[ti].p[P_LEVEL] = 0;
    trk[0].p[P_DLY] = 110;
    song.g[G_DTIME] = 28;
    song.g[G_DFDBK] = 75;
    ul_ext.duell_rsv[0] = 0u;
    trk_note_on(&trk[0], 60u, 110u);
    render_mix_blocks(lr_a, NBLK);

    reset_full_host();
    for (uint32_t ti = 1u; ti < NTRK; ti++) trk[ti].p[P_LEVEL] = 0;
    trk[0].p[P_DLY] = 110;
    song.g[G_DTIME] = 28;
    song.g[G_DFDBK] = 75;
    ul_ext.duell_rsv[0] = 5u; /* RE-201 Head 1+2 */
    trk_note_on(&trk[0], 60u, 110u);
    render_mix_blocks(lr_b, NBLK);
    sq = 0.0;
    for (uint32_t i = 0u; i < 2u * NSMP; i++) {
        double d = (double)(lr_a[i] - lr_b[i]) * (1.0 / 32768.0);
        sq += d * d;
    }
    check("fx.c RE-201 mode 5 produces distinct multi-head echo vs OFF", sqrt(sq / (double)(2u * NSMP)) > 0.005f);
}

/* 3. Lote 6B: GR_VITALIS rendering & ul_touch_event routing */
static void test_lote6b_vitalis_and_touch(void)
{
    printf("[3] Lote 6B (GR_VITALIS spectrum/wave + ul_touch_event routing)...\n");
    reset_full_host();

    /* GR_VITALIS exists and renders live spectrum + waveform with 0 lint errors */
    int vit_pg = -1;
    for (uint32_t i = 0u; i < NPAGES; i++) {
        if (PAGES[i].graph == GR_VITALIS) { vit_pg = (int)i; break; }
    }
    check("PAGES[] contains GR_VITALIS", vit_pg >= 0);

    set_engine_of(&trk[0], ENGI_VITALIS);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk[0].p[P_E1] = 2; /* FORMNT spectral morph */
    trk[0].p[P_E2] = 90;
    trk[0].p[P_E3] = 3; /* BEND warp */
    trk[0].p[P_E4] = 80;
    trk_note_on(&trk[0], 60u, 110u);
    int32_t dummy[2 * CTL * 8];
    render_mix_blocks(dummy, 8u);

    uint8_t bins[32], wave[64];
    memset(bins, 0, sizeof bins);
    memset(wave, 0, sizeof wave);
    ul_vitalis_vis_spec(0u, bins, wave);
    uint32_t nz_bins = 0u;
    for (uint32_t b = 0u; b < 32u; b++)
        if (bins[b] > 0u) nz_bins++;
    check("ul_vitalis_vis_spec(0) populates live bins & wave", nz_bins > 0u);

    if (vit_pg >= 0) {
        ui.home = 0u;
        ui.layer = 0u;
        ui.page = (uint8_t)vit_pg;
        ul_lay_sync();
        lint_ink = lint_oob = lint_ovl = 0u;
        lint_max_w = 480; lint_max_h = 360;
        lint_active = 1;
        lcd_fill(0, 0, 480u, 360u, T_BG);
        ui.force = 1;
        ui_draw();
        lint_active = 0;

        int32_t gy = (int32_t)ul_lay.graph_y;
        uint32_t spec_px = count_non_blank_px(8, gy + 18, 234, gy + 122);
        uint32_t wave_px = count_non_blank_px(8, gy + 122, 234, gy + (int32_t)ul_lay.graph_h - 4);
        printf("  GR_VITALIS px: spec=%u wave=%u lint=(%u,%u,%u)\n",
               spec_px, wave_px, lint_ink, lint_oob, lint_ovl);
        check("GR_VITALIS draws spectrum + warped wave canvas with 0 lint errors",
              spec_px > 100u && wave_px > 100u && lint_ink == 0u && lint_oob == 0u && lint_ovl == 0u);
    }

    /* ul_touch_event() -> layer_touch() on LAYER_FX */
    reset_full_host();
    ui.layer = LAYER_FX;
    ui.ly = LAYER_FX;
    ui.lock = LAYER_FX;
    int32_t gy = (int32_t)ul_lay.graph_y;
    int32_t gh = (int32_t)ul_lay.graph_h;
    int32_t pad0_x = LFW_PAD_X(0) + LFW_PAD_W / 2;
    int32_t pad0_y = gy + LFW_PAD_Y0 + lfw_pad_h(gh) / 2;
    check("ul_touch_event DOWN on LAYER_FX pad 0 activates PF_R8 via layer_touch",
          ul_touch_event(UL_TOUCH_DOWN, pad0_x, pad0_y, 1) == 1 && (perf_held & PF_BIT(PF_R8)) != 0u);
    check("ul_touch_event UP on LAYER_FX pad 0 releases PF_R8 via layer_touch",
          ul_touch_event(UL_TOUCH_UP, pad0_x, pad0_y, 0) == 1 && (perf_held & PF_BIT(PF_R8)) == 0u);

    /* ul_touch_event() -> graph_fx_touch() on GR_FX */
    reset_full_host();
    int fx_pg = -1;
    for (uint32_t i = 0u; i < NPAGES; i++) {
        if (PAGES[i].graph == GR_FX) { fx_pg = (int)i; break; }
    }
    check("PAGES[] contains GR_FX", fx_pg >= 0);
    if (fx_pg >= 0) {
        ui.home = 0u;
        ui.layer = 0u;
        ui.page = (uint8_t)fx_pg;
        ul_lay_sync();
        int32_t c0x = (int32_t)ul_lay.graph_x + 30;
        check("ul_touch_event DOWN+MOVE on GR_FX DIST fader updates P_DIST via graph_fx_touch",
              ul_touch_event(UL_TOUCH_DOWN, c0x, (int32_t)ul_lay.graph_y + 120, 1) == 1 &&
              ul_touch_event(UL_TOUCH_MOVE, c0x, (int32_t)ul_lay.graph_y + 18, 1) == 1 &&
              trk[0].p[P_DIST] >= 120);
        check("ul_touch_event MOVE to bottom + UP sets P_DIST <= 5",
              ul_touch_event(UL_TOUCH_MOVE, c0x, (int32_t)ul_lay.graph_y + 206, 1) == 1 &&
              ul_touch_event(UL_TOUCH_UP, c0x, (int32_t)ul_lay.graph_y + 206, 0) == 1 &&
              trk[0].p[P_DIST] <= 5);
    }
}

/* 4. 61-Engine Non-INIT Boot & Switch Audit */
static void test_61_engine_non_init_audit(void)
{
    printf("[4] 61-engine non-INIT boot/switch audit (#0, #2..#61)...\n");
    uint32_t audited = 0u;
    for (uint32_t e = 0u; e < NENGINES; e++) {
        if (e == ENGI_DIGITAL)
            continue;
        reset_full_host();
        uint32_t p0 = first_showcase_preset(e);
        set_engine_of(&trk[0], e);
        const char *nm = (trk[0].preset < ENGINES[e]->npresets) ? ENGINES[e]->presets[trk[0].preset].name : NULL;
        int ok = eng_ok(e) && p0 < preset_shown(e) &&
                 !preset_is_init_entry(e, trk[0].preset) &&
                 nm != NULL && !ul_name_is_init(nm);
        if (!ok) {
            printf("  NON-INIT FAIL eng=%u (%s): p0=%u trk_preset=%u name='%s'\n",
                   e, ENGINES[e]->name, p0, trk[0].preset, nm ? nm : "(null)");
        }
        check("Engine boots/switches to non-INIT showcase preset", ok);
        audited++;
    }
    check("Audited exactly 61 engines (#0 + #2..#61)", audited == 61u);
}

int main(void)
{
    printf("=== Track F Full-Stack Integration Suite ===\n");
    test_engines_58_61_wiring();
    test_lote5c_live_integration();
    test_lote6b_vitalis_and_touch();
    test_61_engine_non_init_audit();
    printf("\nSUMMARY: %u passed, %u failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
