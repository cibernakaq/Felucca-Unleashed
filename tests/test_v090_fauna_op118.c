/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host Full-Stack Verification for v0.90 Wave 2 Track 1:
 *   1. #62 FAUNA wiring (core.h, engines.c, category.c, params.c, icons.c, fx.c, ul_help.c)
 *      + 16 presets + INIT audio audit via mix_block
 *   2. JUNO Dual-BBD stereo side wiring in fx.c (juno_sd / juno_side -> wide L/R)
 *   3. 480x360 Visual Vitalis Editor (ul_vitalis_ui.c): spectrum, Wave Lines drag,
 *      32/64 Harmonic Editor drag, USR1..4, F-/F+, 32B/64B, AUD->WT
 *   4. Unified Op 118 (0x76) in editor_crv.c: subops 0..6 (state telemetry with live
 *      mod_delta & JOIN direction, MANUAL snapshot, QUICK RECALL 1-4, Set Config 0..10,
 *      Wave Lines 16-sample 14-bit chunk, Harmonic Bars 16-bar chunk, Audio -> WT)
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
#define FELUCCA_ID "FM-1_918"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) <= (hi) && (n) <= (hi) - (o))
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v1.10"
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

/* HAL & Display Stubs + Virtual 480x360 Framebuffer */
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
static void fm1_wdt_feed(void) { fm1_ms++; }
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
static void fm1_enter_update(const uint8_t *parm) { (void)parm; }

static uint16_t host_screen[480 * 360];
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    uint16_t be = (uint16_t)((c >> 8) | (c << 8));
    for (j = 0; j < h && y + j < 360u; j++)
        for (i = 0; i < w && x + i < 480u; i++)
            host_screen[(y + j) * 480u + x + i] = be;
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

static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi)
{
    set_engine_of(t, e);
    apply_preset_to(t, pi);
    t->engine = t->eng_req;
}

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
    memset(&lys, 0, sizeof lys);
    memset(&favorites, 0, sizeof favorites);
    memset(&settings, 0, sizeof settings);
    settings_init();
    memset(&ul_ext, 0, sizeof ul_ext);
    memset(ul_tape_cfg, 0, sizeof ul_tape_cfg);
    memset(ul_tape_rt, 0, sizeof ul_tape_rt);
    memset(ul_arp_cfg, 0, sizeof ul_arp_cfg);
    memset(ul_arp_rt, 0, sizeof ul_arp_rt);
    memset(&ul_mut_snap, 0, sizeof ul_mut_snap);
    memset(&fx, 0, sizeof fx);
    memset(&hl, 0, sizeof hl);
    memset(dly_buf, 0, sizeof dly_buf);
    memset(eng_mem, 0, sizeof eng_mem);
    memset(juno_sd, 0, sizeof juno_sd);
    memset(frodhes_sd, 0, sizeof frodhes_sd);
    memset(grimm_sd, 0, sizeof grimm_sd);
    memset(wheel_b3_sd, 0, sizeof wheel_b3_sd);
    memset(vtl_usr_slots, 0, sizeof vtl_usr_slots);
    memset(vtl_usr_ver, 0, sizeof vtl_usr_ver);
    memset(vtl_trk_cfg, 0, sizeof vtl_trk_cfg);
    memset(ul_vtl_ui, 0, sizeof ul_vtl_ui);
    memset(qr_slots, 0, sizeof qr_slots);
    memset(ul_juno_cfg, 0, sizeof ul_juno_cfg);
    memset(param_to, 0, sizeof param_to);
    ul_voice_alloc_active = 0u;
    ul_takeover_join = 0u;
    ui_ul_prefs = 0u;
    ul_mut_sect = UL_MUT_ALL;
    ul_mut_count = 0u;
    ul_lay.host_w = 480u;
    ul_lay.host_h = 360u;
    ul_lay_sync();
    memset(&fm1_in, 0, sizeof fm1_in);
    host_pressed = 0u;
    host_notes = 0u;
    memset(host_enc, 0, sizeof host_enc);
    host_ticks = 0u;
    fm1_ms = 1000u;
    transport_req = 0u;
    panic_req = 0u;
    sx_ready = sx_collect = sx_busy = 0u;
    so_r = so_w = mi_r = mi_w = 0u;
    usb.config = 1u;
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    song.master_q12 = MASTER_FULL;
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    for (i = 0; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk_init_sound(&trk[i], i % 4u, 0u);
    }
    song.sel = 0u;
    ui.home = 1u;
    panel_init();
    palette_apply();
    ul_lay_sync();
}

static uint32_t send_op118(const uint8_t *args, uint32_t nargs)
{
    uint32_t i;
    host_wire_n = 0u;
    ota_frame_done();
    sysex_byte(0xF0u);
    sysex_byte(ED_HDR0);
    sysex_byte(ED_HDR1);
    sysex_byte(ED_HDR2);
    sysex_byte(ED_CRV);
    sysex_byte(118u);
    for (i = 0; i < nargs; i++)
        sysex_byte(args[i]);
    sysex_byte(0xF7u);
    ed_service();
    host_drain();
    return host_wire_n;
}

static int wire_7bit_ok(uint32_t n)
{
    uint32_t i;
    if (n < 7u || host_wire[0] != 0xF0u || host_wire[n - 1u] != 0xF7u)
        return 0;
    if (host_wire[1] != ED_HDR0 || host_wire[2] != ED_HDR1 || host_wire[3] != ED_HDR2 ||
        host_wire[4] != ED_CRV || host_wire[5] != 118u)
        return 0;
    for (i = 1u; i + 1u < n; i++)
        if (host_wire[i] & 0x80u)
            return 0;
    return 1;
}

static void render_mix_blocks(int32_t *lr_out, uint32_t nblocks)
{
    uint32_t b;
    for (b = 0u; b < nblocks; b++)
        mix_block(lr_out + b * 2u * CTL, CTL);
}

static uint32_t count_non_bg(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    uint16_t bg_be = (uint16_t)((T_BG >> 8) | (T_BG << 8));
    uint32_t cnt = 0u;
    int32_t x, y;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 480) x1 = 480;
    if (y1 > 360) y1 = 360;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++)
            if (host_screen[y * 480 + x] != bg_be)
                cnt++;
    return cnt;
}

/* 1. #62 FAUNA firmware wiring & 16 presets + INIT audio audit */
static void test_fauna_wiring_and_audio(void)
{
    printf("[1] #62 FAUNA wiring & 16-preset + INIT audio audit...\n");
    reset_all();
    check("FELUCCA_VERSION non-empty (v1.10+)", strncmp(FELUCCA_VERSION, "v1.", 3) == 0);
    check("UNLEASHED_NENG == 50", UNLEASHED_NENG == 50u);
    check("NENGINES == 65", NENGINES == 65u);
    check("NENG_SHOWN == 64", NENG_SHOWN == 64u);
    check("ENGI_FAUNA == 62", ENGI_FAUNA == 62u);
    check("ENGINES[62] == &ENG_FAUNA", ENGINES[ENGI_FAUNA] == &ENG_FAUNA);
    check("ENG_FAUNA.name == FAUNA", strcmp(ENG_FAUNA.name, "FAUNA") == 0);
    check("N_ENGNAME[62] == FAUNA", strcmp(N_ENGNAME[ENGI_FAUNA], "FAUNA") == 0);
    check("ENG_FAUNA.npresets == 32", ENG_FAUNA.npresets == 32u);
    check("ENG_FAUNA.poly == 16", ENG_FAUNA.poly == 16u);
    check("sizeof(fauna_mem_t) <= ENG_MEM_PART", sizeof(fauna_mem_t) <= ENG_MEM_PART);
    check("PRESET_CAT[62] len == 32", strlen(PRESET_CAT[ENGI_FAUNA]) == 32u);

    /* ENGINE_ORDER & MI/PHY family check */
    int found_fauna = 0;
    uint32_t fauna_rank = 0u, i;
    for (i = 0u; i < NENG_SHOWN; i++) {
        if (ENGINE_ORDER[i] == ENGI_FAUNA) {
            found_fauna = 1;
            fauna_rank = i;
            break;
        }
    }
    check("ENGI_FAUNA present in ENGINE_ORDER", found_fauna);
    check("ENGI_FAUNA placed inside MI/PHY family (UL_ENG_FAM[3])",
          fauna_rank >= UL_ENG_FAM[UL_EFAM_MI].start &&
          fauna_rank < UL_ENG_FAM[UL_EFAM_MI].start + UL_ENG_FAM[UL_EFAM_MI].count);

    /* Audio audit across all 32 presets + INIT (index 32) */
    uint32_t silent = 0u, clipped = 0u, pi;
    int32_t blk[2 * CTL * 24];
    for (pi = 0u; pi <= 32u; pi++) {
        double sq = 0.0;
        int32_t pk = 0;
        reset_all();
        for (i = 1u; i < NTRK; i++) trk[i].p[P_LEVEL] = 0;
        trk_init_sound(&trk[0], ENGI_FAUNA, pi);
        trk[0].p[P_LEVEL] = 100;
        {
            int32_t warm[2 * CTL];
            mix_block(warm, CTL);
        }
        trk_note_on(&trk[0], 60u, 110u);
        render_mix_blocks(blk, 24u);
        for (i = 0u; i < 2u * CTL * 24u; i++) {
            int32_t s = blk[i];
            int32_t ab = s < 0 ? -s : s;
            if (ab > pk) pk = ab;
            if (ab > 32767) clipped++;
            double f = (double)s / 32768.0;
            sq += f * f;
        }
        double rms = sqrt(sq / (double)(2u * CTL * 24u));
        if (rms < 0.002)
            silent++;
    }
    check("FAUNA 32 presets + INIT all audible (0 silent) and 0 clip",
          silent == 0u && clipped == 0u);
}

/* 2. JUNO Dual-BBD Stereo Side wiring */
static void test_juno_stereo_side(void)
{
    printf("[2] JUNO Dual-BBD stereo side wiring in fx.c...\n");
    int32_t blk[2 * CTL * 16];
    uint32_t i;

    /* Chorus OFF -> zero stereo diff */
    reset_all();
    for (i = 1u; i < NTRK; i++) trk[i].p[P_LEVEL] = 0;
    trk_init_sound(&trk[0], ENGI_JUNO, 0u);
    trk[0].p[P_LEVEL] = 100;
    trk[0].p[P_PAN] = 0;
    trk[0].p[P_SPRD] = 0;
    trk[0].p[P_CHOR] = 0;
    trk[0].p[P_DLY] = 0;
    trk[0].p[P_REV] = 0;
    ul_juno_set_chorus(0u, 0u, 127u);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk_note_on(&trk[0], 60u, 110u);
    render_mix_blocks(blk, 16u);
    double diff_off = 0.0;
    for (i = 0u; i < CTL * 16u; i++)
        diff_off += fabs((double)(blk[2u * i] - blk[2u * i + 1u]));
    check("JUNO Chorus OFF has juno_sd[0] == 0 and mono L==R",
          juno_sd[0] == 0u && diff_off < 1.0);

    /* Chorus I+II ON -> active wide stereo side */
    reset_all();
    for (i = 1u; i < NTRK; i++) trk[i].p[P_LEVEL] = 0;
    trk_init_sound(&trk[0], ENGI_JUNO, 0u);
    trk[0].p[P_LEVEL] = 100;
    trk[0].p[P_PAN] = 0;
    trk[0].p[P_SPRD] = 0;
    trk[0].p[P_CHOR] = 0;
    trk[0].p[P_DLY] = 0;
    trk[0].p[P_REV] = 0;
    ul_juno_set_chorus(0u, 3u, 127u);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk_note_on(&trk[0], 60u, 110u);
    render_mix_blocks(blk, 16u);
    double diff_on = 0.0;
    for (i = 0u; i < CTL * 16u; i++)
        diff_on += fabs((double)(blk[2u * i] - blk[2u * i + 1u]));
    check("JUNO Chorus I+II has juno_sd[0] == 1 and wide stereo (L != R)",
          juno_sd[0] == 1u && diff_on > 10000.0);
}

/* 3. 480x360 Visual Vitalis Editor rendering & direct touch painting */
static void test_vitalis_480_ui(void)
{
    printf("[3] 480x360 Visual Vitalis Editor (ul_vitalis_ui.c)...\n");
    int vit_pg = -1;
    uint32_t i;
    reset_all();
    for (i = 0u; i < NPAGES; i++) {
        if (PAGES[i].graph == GR_VITALIS) {
            vit_pg = (int)i;
            break;
        }
    }
    check("GR_VITALIS page found", vit_pg >= 0);
    if (vit_pg < 0)
        return;

    trk_init_sound(&trk[0], ENGI_VITALIS, 0u);
    { int32_t warm[2 * CTL]; mix_block(warm, CTL); }
    trk_note_on(&trk[0], 60u, 110u);
    {
        int32_t blk[2 * CTL * 8];
        render_mix_blocks(blk, 8u);
    }

    ui.home = 0u;
    ui.layer = 0u;
    ui.page = (uint8_t)vit_pg;
    ul_lay.host_w = 480u;
    ul_lay.host_h = 360u;
    ul_lay_sync();
    lcd_fill(0, 0, 480u, 360u, T_BG);
    ui.force = 1;
    ui_draw();

    int32_t gy = (int32_t)ul_lay.graph_y;
    int32_t gh = (int32_t)ul_lay.graph_h;
    uint32_t spec_px = count_non_bg(10, gy + 21, 234, gy + 112);
    uint32_t wave_px = count_non_bg(10, gy + 127, 232, gy + gh - 18);
    uint32_t harm_px = count_non_bg(246, gy + 21, 470, gy + gh - 56);
    check("Vitalis 480x360 draws spectrum, Wave Lines, and Harmonic Editor",
          spec_px > 200u && wave_px > 300u && harm_px > 400u);

    /* Touch bank pill USR1 */
    check("Touch USR1 pill switches bank to 1",
          ul_touch_event(UL_TOUCH_DOWN, 246 + 45 + 15, gy + gh - 40, 1) == 1 &&
          ul_touch_event(UL_TOUCH_UP, 246 + 45 + 15, gy + gh - 40, 0) == 1 &&
          vtl_trk_cfg[0].usr_bank == 1u);

    /* Touch drag across Wave Lines canvas (paints waveform in USR1 frame 0) */
    int32_t wave_mid = gy + 127 + (gh - 127 - 18) / 2;
    check("Touch drag Wave Lines paints user waveform",
          ul_touch_event(UL_TOUCH_DOWN, 50, wave_mid - 20, 1) == 1 &&
          ul_touch_event(UL_TOUCH_MOVE, 120, wave_mid + 25, 1) == 1 &&
          ul_touch_event(UL_TOUCH_UP, 120, wave_mid + 25, 0) == 1 &&
          vtl_usr_slots[0].valid == 1u);

    /* Check painted samples reflect positive then negative swing */
    check("Wave Lines painted samples match drag polarity",
          vtl_usr_slots[0].wave[0][44] > 0.1f && vtl_usr_slots[0].wave[0][126] < -0.1f);

    /* Toggle 64B and step frame F+ */
    check("Touch 64B toggle enables 64-bar view",
          ul_touch_event(UL_TOUCH_DOWN, 360, gy + gh - 15, 1) == 1 &&
          ul_touch_event(UL_TOUCH_UP, 360, gy + gh - 15, 0) == 1 &&
          ul_vtl_ui[0].harm_64 == 1u);
    check("Touch F+ advances edit_frame to 1",
          ul_touch_event(UL_TOUCH_DOWN, 325, gy + gh - 15, 1) == 1 &&
          ul_touch_event(UL_TOUCH_UP, 325, gy + gh - 15, 0) == 1 &&
          ul_vtl_ui[0].edit_frame == 1u);

    /* Paint Harmonic bar in frame 1 */
    {
        int hd = ul_touch_event(UL_TOUCH_DOWN, 268, gy + 45, 1);
        int hu = ul_touch_event(UL_TOUCH_UP, 268, gy + 45, 0);
        float mag2 = hypotf(vtl_usr_slots[0].harm_re[1][2], vtl_usr_slots[0].harm_im[1][2]);
        check("Touch Harmonic Editor bar paints user harmonic magnitude",
              hd == 1 && hu == 1 && mag2 > 0.2f);
    }

    /* AUD->WT button */
    vtl_usr_slots[0].valid = 0u;
    check("Touch AUD->WT button imports PCM into USR1",
          ul_touch_event(UL_TOUCH_DOWN, 420, gy + gh - 15, 1) == 1 &&
          ul_touch_event(UL_TOUCH_UP, 420, gy + gh - 15, 0) == 1 &&
          vtl_usr_slots[0].valid == 1u);
}

/* 4. Unified Op 118 (0x76) subops 0..6 */
static void test_op118_v090_sysex(void)
{
    printf("[4] Unified Op 118 (0x76) subops 0..6...\n");
    uint32_t n, i;
    reset_all();
    trk_init_sound(&trk[0], ENGI_JUNO, 0u);
    ui.home = 0u;
    ui.page = 0u; /* SOUND page */

    /* Subop 3: Set Config keys 0..10 + guard */
    static const uint8_t cfg_vals[11] = {1u, 1u, 75u, 2u, 1u, 1u, 2u, 88u, 2u, 1u, 99u};
    for (i = 0u; i < 11u; i++) {
        uint8_t cmd[3] = {3u, (uint8_t)i, cfg_vals[i]};
        n = send_op118(cmd, 3u);
        check("Op 118 subop 3 valid key reply len==11 & rc==0",
              wire_7bit_ok(n) && n == 11u && host_wire[6] == 3u &&
              host_wire[7] == i && host_wire[8] == cfg_vals[i] && host_wire[9] == 0u);
    }
    {
        uint8_t bad[3] = {3u, 11u, 0u};
        n = send_op118(bad, 3u);
        check("Op 118 subop 3 invalid key 11 returns rc==1",
              wire_7bit_ok(n) && n == 11u && host_wire[9] == 1u);
    }

    /* Setup live mod_delta & JOIN direction for subop 0 (HOME puts P_LEVEL on K4..K7 and E_knob on K0..K3) */
    ui.home = 1u;
    {
        uint32_t k0_ti = 0u, k0_pid = P_LEVEL;
        uint32_t k1_ti = 0u, k1_pid = P_E0;
        ed_crv_v090_knob_target(0u, &k0_ti, &k0_pid);
        ed_crv_v090_knob_target(1u, &k1_ti, &k1_pid);
        trk[0].m_env = 16384;
        trk[0].lfo_val = 16384;
        trk[0].lfo_fade = 32767;
        trk[0].p[P_ED_FLT] = 48;
        trk[0].p[P_LD_FLT] = 48;
        trk[0].p[P_LD_AMP] = 48;
        param_to[k0_ti][k0_pid].have_deck = 1u;
        param_to[k0_ti][k0_pid].caught = 0u;
        param_to[k0_ti][k0_pid].deck_val = (int16_t)(trk[k0_ti].p[k0_pid] - 1);
        param_to[k1_ti][k1_pid].have_deck = 1u;
        param_to[k1_ti][k1_pid].caught = 0u;
        param_to[k1_ti][k1_pid].deck_val = (int16_t)(trk[k1_ti].p[k1_pid] + 1);
    }

    /* Subop 0: Get V090 State (28 payload bytes after [118, 0] -> total frame 36 bytes) */
    {
        uint8_t q[1] = {0u};
        n = send_op118(q, 1u);
        check("Op 118 subop 0 total len==36 (28 payload bytes) & 7-bit",
              wire_7bit_ok(n) && n == 36u && host_wire[6] == 0u);
        if (n == 36u) {
            check("subop 0 reflects config values (voice_alloc, takeover, sprd, tone, juno, vtl)",
                  host_wire[7] == 0u &&          /* ti */
                  host_wire[8] == ENGI_JUNO &&   /* eng_id */
                  host_wire[9] == 1u &&          /* voice_alloc */
                  host_wire[10] == 1u &&         /* takeover=JOIN */
                  host_wire[11] == 75u &&        /* voice_spread */
                  host_wire[12] == 2u &&         /* lcd_tone */
                  host_wire[13] == 1u &&         /* juno_vca */
                  host_wire[14] == 1u &&         /* juno_vcf_inv */
                  host_wire[15] == 2u &&         /* juno_chorus */
                  host_wire[16] == 88u &&        /* juno_lfo_dly */
                  host_wire[33] == 2u &&         /* vitalis_usr_bank */
                  host_wire[34] == 1u);          /* vitalis_osc_mod */
            /* mod_delta_k0..k7 at [17..24], join_dir_k0..k7 at [25..32] */
            int any_mod = 0;
            for (i = 0u; i < 8u; i++)
                if (host_wire[17u + i] != 64u) any_mod = 1;
            check("subop 0 reports live non-64 mod_delta", any_mod);
            check("subop 0 reports JOIN up (1) on K0 and down (2) on K1",
                  host_wire[25] == 1u && host_wire[26] == 2u);
        }
    }

    /* Subop 1: Trigger MANUAL snapshot */
    {
        uint8_t cmd[1] = {1u};
        param_to[0][P_LEVEL].have_deck = 1u;
        param_to[0][P_LEVEL].deck_val = 42;
        param_to[0][P_LEVEL].caught = 0u;
        trk[0].p[P_LEVEL] = 99;
        n = send_op118(cmd, 1u);
        check("Op 118 subop 1 MANUAL snapshot reply len==10 & rc==0 & caught",
              wire_7bit_ok(n) && n == 10u && host_wire[6] == 1u &&
              host_wire[7] == 0u && host_wire[8] == 0u &&
              trk[0].p[P_LEVEL] == 42 && param_to[0][P_LEVEL].caught == 1u);
    }

    /* Subop 2: Quick Recall (query / save / mutate / load / invalid) */
    {
        uint8_t q[3] = {2u, 2u, 0u};
        n = send_op118(q, 3u);
        check("Op 118 subop 2 query empty slot 0 -> mask==0",
              wire_7bit_ok(n) && n == 12u && host_wire[9] == 0u && host_wire[10] == 0u);

        trk[0].p[P_LEVEL] = 77;
        uint8_t sv[3] = {2u, 0u, 0u};
        n = send_op118(sv, 3u);
        check("Op 118 subop 2 save slot 0 -> rc==0 & mask==0x01",
              wire_7bit_ok(n) && n == 12u && host_wire[9] == 0u && host_wire[10] == 1u);

        trk_init_sound(&trk[0], ENGI_FAUNA, 2u);
        trk[0].p[P_LEVEL] = 15;
        uint8_t ld[3] = {2u, 1u, 0u};
        n = send_op118(ld, 3u);
        check("Op 118 subop 2 load slot 0 -> rc==0 & restores JUNO + level 77",
              wire_7bit_ok(n) && n == 12u && host_wire[9] == 0u &&
              trk[0].eng_req == ENGI_JUNO && trk[0].p[P_LEVEL] == 77);

        uint8_t ld_bad[3] = {2u, 1u, 3u};
        n = send_op118(ld_bad, 3u);
        check("Op 118 subop 2 load empty slot 3 -> rc==1",
              wire_7bit_ok(n) && n == 12u && host_wire[9] == 1u);
    }

    /* Subop 4: Vitalis Wave Lines 16-sample 14-bit chunk upload (slot=1, frame=2, chunks 0..15) */
    {
        uint32_t c;
        int wave_ok = 1;
        for (c = 0u; c < 16u; c++) {
            uint8_t msg[36];
            msg[0] = 4u;
            msg[1] = 1u; /* slot 1 */
            msg[2] = 2u; /* frame 2 */
            msg[3] = (uint8_t)c;
            for (i = 0u; i < 16u; i++) {
                uint32_t idx = c * 16u + i;
                int32_t s14 = (int32_t)((int32_t)idx - 128) * 60; /* signed ramp */
                uint32_t u14 = (uint32_t)(s14 + 8192);
                msg[4u + 2u * i] = (uint8_t)(u14 & 0x7Fu);
                msg[5u + 2u * i] = (uint8_t)((u14 >> 7) & 0x7Fu);
            }
            n = send_op118(msg, 36u);
            if (!wire_7bit_ok(n) || n != 12u || host_wire[6] != 4u ||
                host_wire[7] != 1u || host_wire[8] != 2u || host_wire[9] != c || host_wire[10] != 0u)
                wave_ok = 0;
        }
        check("Op 118 subop 4 uploaded 16 chunks (256 samples) with rc==0", wave_ok);
        check("subop 4 populated vtl_usr_slots[1].wave[2] ramp accurately",
              vtl_usr_slots[1].valid == 1u &&
              vtl_usr_slots[1].wave[2][0] < -0.8f &&
              vtl_usr_slots[1].wave[2][255] > 0.8f);
    }

    /* Subop 5: Vitalis Harmonic Bars 16-bar chunk upload (slot=1, frame=3, chunks 0..3) */
    {
        uint32_t c;
        int harm_ok = 1;
        for (c = 0u; c < 4u; c++) {
            uint8_t msg[20];
            msg[0] = 5u;
            msg[1] = 1u;
            msg[2] = 3u;
            msg[3] = (uint8_t)c;
            for (i = 0u; i < 16u; i++)
                msg[4u + i] = (c == 0u && i < 4u) ? 100u : 0u;
            n = send_op118(msg, 20u);
            if (!wire_7bit_ok(n) || n != 12u || host_wire[6] != 5u ||
                host_wire[7] != 1u || host_wire[8] != 3u || host_wire[9] != c || host_wire[10] != 0u)
                harm_ok = 0;
        }
        check("Op 118 subop 5 uploaded 4 harmonic chunks (64 bars) with rc==0", harm_ok);
        check("subop 5 populated vtl_usr_slots[1].harm_re[3] & resynthesized wave[3]",
              vtl_usr_slots[1].harm_re[3][1] > 0.5f &&
              fabsf(vtl_usr_slots[1].wave[3][16]) > 0.05f);
    }

    /* Subop 6: Vitalis Audio -> WT (act=0 builtin/usr_smp modes 0..2, act=1 PCM chunk stream) */
    {
        uint32_t m;
        for (m = 0u; m < 3u; m++) {
            uint8_t cmd[4] = {6u, 3u, (uint8_t)m, 0u};
            vtl_usr_slots[3].valid = 0u;
            n = send_op118(cmd, 4u);
            check("Op 118 subop 6 act=0 Audio->WT populates slot 3",
                  wire_7bit_ok(n) && n == 11u && host_wire[6] == 6u &&
                  host_wire[7] == 3u && host_wire[8] == m && host_wire[9] == 0u &&
                  vtl_usr_slots[3].valid == 1u);
        }

        uint8_t stm[5u + 32u];
        stm[0] = 6u;
        stm[1] = 2u; /* slot 2 */
        stm[2] = 0u; /* BLEND */
        stm[3] = 1u; /* push_pcm_chunk */
        stm[4] = 0u; /* flags=0 reset */
        for (i = 0u; i < 16u; i++) {
            int32_t s14 = (i < 8u) ? 4096 : -4096;
            uint32_t u14 = (uint32_t)(s14 + 8192);
            stm[5u + 2u * i] = (uint8_t)(u14 & 0x7Fu);
            stm[6u + 2u * i] = (uint8_t)((u14 >> 7) & 0x7Fu);
        }
        vtl_usr_slots[2].valid = 0u;
        n = send_op118(stm, sizeof stm);
        check("Op 118 subop 6 act=1 streamed PCM populates slot 2",
              wire_7bit_ok(n) && n == 11u && host_wire[6] == 6u &&
              host_wire[7] == 2u && host_wire[9] == 0u &&
              vtl_usr_slots[2].valid == 1u);
    }
}

int main(void)
{
    printf("=== Felucca Unleashed v0.90 Wave 2 Track 1 Verification ===\n");
    test_fauna_wiring_and_audio();
    test_juno_stereo_side();
    test_vitalis_480_ui();
    test_op118_v090_sysex();
    printf("SUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
