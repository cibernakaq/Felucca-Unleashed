/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host verification for Lote 2 Carril 2A (ED_CRV op 112: 8-Knob Row2, Quick Engine Switch & Flagship Controls):
 *   - Sub-op 0: Row-2 companion knob turns via shared ul_edit_row2_knob(k, s)
 *               (ui.home, comp_page, GR_TAPE_MOT, GR_ARP_PRO/GR_ARP_TAP) + parity with physical [ARP]+K1..4
 *   - Sub-op 1: Step active track's engine along ENGINE_ORDER (prev/next, wrapping, skipping !eng_ok, no stuck notes)
 *   - Sub-op 2: Direct engine set by eng_id (valid/invalid, panic_req, engine_block fade/switch)
 *   - Sub-op 3: Active track switch song.sel (0..3) + PART message + invalid guard
 *   - Sub-op 4: P_AHOLD (Arp Latch / Hold) toggle ON/OFF + ARP LATCH message
 *   - Sub-op 5: Smart Mutate (mode=0) bounded + Undo (mode=1) exact parameter restore
 *   - Sub-op 6: Direct Tap Tempo hit (glo_tap parity: 3/4 taps, >2s reset, EXT clock rejection)
 *   - All replies 7-bit clean and framed F0 7D 46 4C 63 70 ... F7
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
#define FELUCCA_VERSION "TEST"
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
#define ul_wp_fmt_signed ul_wp_fmt_signed_wavepro
#include "../firmware/src/unleashed/lote18/ul_wave_pro.c"
#undef ul_wp_fmt_signed
#include "../firmware/src/ui_graph.c"
#include "../firmware/src/ui_draw.c"
#include "../firmware/src/ui_menu.c"
#include "../firmware/src/ui_input.c"
#include "../firmware/src/ui_layer.c"
/* OTA / Flash stubs for real storage.c & editor.c */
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
    for (i = 0; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk_init_sound(&trk[i], i % 4u, 0u);
    }
    song.sel = 0u;
    ui.home = 1u;
    panel_init();
    ul_lay_sync();
}

static uint32_t send_op112(const uint8_t *args, uint32_t nargs)
{
    uint32_t i;
    host_wire_n = 0u;
    ota_frame_done();
    sysex_byte(0xF0u);
    sysex_byte(ED_HDR0);
    sysex_byte(ED_HDR1);
    sysex_byte(ED_HDR2);
    sysex_byte(ED_CRV);
    sysex_byte(112u);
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
        host_wire[4] != ED_CRV || host_wire[5] != 112u)
        return 0;
    for (i = 1u; i + 1u < n; i++)
        if (host_wire[i] > 127u)
            return 0;
    return 1;
}

static int32_t find_page_by_graph(uint32_t g)
{
    uint32_t i;
    for (i = 0; i < NPAGES; i++)
        if (PAGES[i].graph == g)
            return (int32_t)i;
    return -1;
}

static void test_subop0_row2_knob_and_arp_parity(void)
{
    int32_t pg_tape, pg_arp, pg_env;
    uint32_t n;
    printf("[1] Sub-op 0: 8-Knob Row 2 + Physical [ARP]+K1..4 parity...\n");
    reset_all();

    /* 1A. HOME screen: Row 2 edits P_LEVEL for tracks 0..3 when home_levels()==0 */
    ui_home_view = 0u; /* HV_ENGINE: Row1 = E1..4, Row2 = P_LEVEL of trk[0..3] */
    ui.home = 1u;
    ul_lay_sync();
    int16_t lv0 = trk[2].p[P_LEVEL];
    {
        uint8_t args[3] = {0u, 2u, 64u + 3u}; /* K3 +3 detents */
        n = send_op112(args, 3u);
    }
    check("Sub-op 0 HOME Row2 reply valid 7-bit", wire_7bit_ok(n) && host_wire[6] == 0u && host_wire[9] == 0u);
    check("Sub-op 0 HOME Row2 K3 edits trk[2] P_LEVEL upward", trk[2].p[P_LEVEL] > lv0);

    /* Parity check: physical [ARP]+K3 on identical state gives identical delta */
    int16_t after_syx = trk[2].p[P_LEVEL];
    trk[2].p[P_LEVEL] = lv0;
    ui.enc_t[EN_K1 + 2u] = 0u;
    fm1_ms += 500u;
    fm1_in.buttons = 1u << panel.btn[B_ARP];
    host_enc[panel.enc[EN_K1 + 2u]] = 3 * panel.dir[EN_K1 + 2u];
    ui_input();
    fm1_in.buttons = 0u;
    check("Physical [ARP]+K3 matches ED_CRV op 112 sub-op 0 identically on HOME",
          trk[2].p[P_LEVEL] == after_syx);

    /* 1B. Companion page (ul_lay.comp_page): e.g. ENV -> companion ENV DEST */
    pg_env = find_page_by_graph(GR_ADSR);
    check("Found GR_ADSR page", pg_env >= 0);
    if (pg_env >= 0) {
        ui.home = 0u;
        ui.page = (uint8_t)pg_env;
        ul_lay_sync();
        uint32_t cp = ul_lay.comp_page;
        check("GR_ENV has valid comp_page", cp < NPAGES && ul_lay.card2_h > 0u);
        if (cp < NPAGES) {
            uint32_t pid = PAGES[cp].id[0];
            int16_t before = TSEL->p[pid];
            uint8_t args[3] = {0u, 0u, 64u + 2u};
            n = send_op112(args, 3u);
            check("Sub-op 0 comp_page reply rc=0", wire_7bit_ok(n) && host_wire[9] == 0u);
            check("Sub-op 0 comp_page K1 edits companion param", TSEL->p[pid] != before);
        }
    }

    /* 1C. GR_TAPE_MOT Row 2 */
    pg_tape = find_page_by_graph(GR_TAPE_MOT);
    check("Found GR_TAPE_MOT page", pg_tape >= 0);
    if (pg_tape >= 0) {
        ui.home = 0u;
        ui.page = (uint8_t)pg_tape;
        ul_lay_sync();
        ul_tape_ensure_defaults();
        uint8_t st0 = ul_tape_rt[0].step;
        uint8_t a0[3] = {0u, 0u, 64u + 1u};
        n = send_op112(a0, 3u);
        check("Sub-op 0 GR_TAPE_MOT K1 steps tape cursor", wire_7bit_ok(n) && host_wire[9] == 0u && ul_tape_rt[0].step != st0);
        uint8_t a1[3] = {0u, 1u, 64u + 5u};
        n = send_op112(a1, 3u);
        check("Sub-op 0 GR_TAPE_MOT K2 writes step & arms PLAY",
              wire_7bit_ok(n) && host_wire[9] == 0u && ul_tape_cfg[0].mode == UL_TAPE_PLAY &&
              ul_tape_cfg[0].written[ul_tape_cfg[0].sel_lane] != 0u);
    }

    /* 1D. GR_ARP_PRO / GR_ARP_TAP Row 2 (sub_pg=1: K1 edits roam) */
    pg_arp = find_page_by_graph(GR_ARP_PRO);
    check("Found GR_ARP_PRO page", pg_arp >= 0);
    if (pg_arp >= 0) {
        ui.home = 0u;
        ui.page = (uint8_t)pg_arp;
        ul_lay_sync();
        uint8_t roam0 = ul_arp_cfg[0].roam;
        uint8_t args[3] = {0u, 0u, 64u + 2u};
        n = send_op112(args, 3u);
        check("Sub-op 0 GR_ARP_PRO Row 2 edits arp_sub_pg=1 without mutating sub_pg permanently",
              wire_7bit_ok(n) && host_wire[9] == 0u && ul_arp_rt[0].arp_sub_pg == 0u &&
              ul_arp_cfg[0].roam != roam0);
    }

    /* 1E. Invalid k rejected cleanly */
    {
        uint8_t bad[3] = {0u, 4u, 65u};
        n = send_op112(bad, 3u);
        check("Sub-op 0 invalid k=4 returns rc=1", wire_7bit_ok(n) && host_wire[9] == 1u);
    }
}

static void test_subop1_and_2_engine_switching(void)
{
    uint32_t n, r, e_first, e_second, e_last;
    printf("[2] Sub-ops 1 & 2: ENGINE_ORDER stepping, direct set & zero stuck notes...\n");
    reset_all();

    e_first = eng_vis(0u);
    e_second = eng_vis(1u);
    e_last = eng_vis(NENG_SHOWN - 1u);

    /* Start on first engine in ENGINE_ORDER */
    {
        uint8_t args[2] = {2u, (uint8_t)e_first};
        n = send_op112(args, 2u);
        check("Sub-op 2 sets first engine cleanly", wire_7bit_ok(n) && host_wire[9] == 0u && trk[0].eng_req == e_first);
        check("Sub-op 2 shows ENG: message", strncmp(ui.msg, "ENG: ", 5) == 0);
    }

    /* Step next -> e_second */
    {
        uint8_t args[2] = {1u, 1u};
        n = send_op112(args, 2u);
        check("Sub-op 1 dir=1 steps to ENGINE_ORDER[1]",
              wire_7bit_ok(n) && host_wire[9] == 0u && host_wire[8] == e_second && trk[0].eng_req == e_second);
        check("Sub-op 1 shows ENG: message", strncmp(ui.msg, "ENG: ", 5) == 0);
    }

    /* Step prev -> back to e_first, step prev again -> wraps to e_last */
    {
        uint8_t args[2] = {1u, 0u};
        n = send_op112(args, 2u);
        check("Sub-op 1 dir=0 steps back to ENGINE_ORDER[0]", wire_7bit_ok(n) && trk[0].eng_req == e_first);
        n = send_op112(args, 2u);
        check("Sub-op 1 dir=0 wraps safely to ENGINE_ORDER[NENG_SHOWN-1]",
              wire_7bit_ok(n) && host_wire[9] == 0u && trk[0].eng_req == e_last);
    }

    /* Wrap forward from e_last -> e_first */
    {
        uint8_t args[2] = {1u, 1u};
        n = send_op112(args, 2u);
        check("Sub-op 1 dir=1 wraps safely from last to first", wire_7bit_ok(n) && trk[0].eng_req == e_first);
    }

    /* Walk entire ENGINE_ORDER verifying all steps are eng_ok */
    {
        int all_ok = 1;
        for (r = 0; r < NENG_SHOWN; r++) {
            uint8_t args[2] = {1u, 1u};
            send_op112(args, 2u);
            if (!eng_ok(trk[0].eng_req))
                all_ok = 0;
        }
        check("Sub-op 1 full ENGINE_ORDER cycle visits only eng_ok engines and returns to start",
              all_ok && trk[0].eng_req == e_first);
    }

    /* Safe note cleanup: active sounding voice on track 0 is released on switch */
    trk[0].engine = trk[0].eng_req;
    trk_note_on(&trk[0], 60u, 100u);
    check("Precondition: voice active before engine switch", trk[0].v[0].active != 0u);
    panic_req = 0u;
    {
        uint8_t args[2] = {2u, (uint8_t)ENGI_FM6};
        n = send_op112(args, 2u);
        check("Sub-op 2 switches to ENGI_FM6 and sets panic_req bit 0",
              wire_7bit_ok(n) && host_wire[9] == 0u && trk[0].eng_req == ENGI_FM6 && (panic_req & 1u) != 0u);
    }
    /* Simulate audio ISR processing panic_req + engine_block fade */
    for (r = 0; r < 16u; r++) {
        int32_t out[2u * CTL];
        mix_block(out, CTL);
    }
    {
        uint32_t any_active = 0u;
        for (r = 0; r < NVOICE; r++)
            any_active |= trk[0].v[r].active;
        check("After audio blocks, engine switched and zero stuck voices remain",
              trk[0].engine == ENGI_FM6 && any_active == 0u);
    }

    /* Invalid eng_id rejected cleanly */
    {
        uint8_t bad1[2] = {2u, (uint8_t)NENGINES};
        n = send_op112(bad1, 2u);
        check("Sub-op 2 eng_id >= NENGINES returns rc=1 and keeps ENGI_FM6",
              wire_7bit_ok(n) && host_wire[9] == 1u && trk[0].eng_req == ENGI_FM6);
#if !FELUCCA_FM4
        uint8_t bad2[2] = {2u, (uint8_t)ENGI_DIGITAL};
        n = send_op112(bad2, 2u);
        check("Sub-op 2 disabled ENGI_DIGITAL returns rc=1",
              wire_7bit_ok(n) && host_wire[9] == 1u && trk[0].eng_req == ENGI_FM6);
#endif
    }
}

static void test_subop3_4_5_6_flagship_controls(void)
{
    uint32_t n;
    printf("[3] Sub-ops 3..6: Track Switch, Arp Latch, Smart Mutate/Undo & Tap Tempo...\n");
    reset_all();

    /* Sub-op 3: Switch active track 0..3 */
    {
        uint8_t a3[2] = {3u, 2u};
        n = send_op112(a3, 2u);
        check("Sub-op 3 switches song.sel to 2",
              wire_7bit_ok(n) && host_wire[9] == 0u && host_wire[7] == 2u && song.sel == 2u);
        check("Sub-op 3 displays PART 3", strncmp(ui.msg, "PART ", 5) == 0 && ui.msg[5] == '3');

        uint8_t bad[2] = {3u, 4u};
        n = send_op112(bad, 2u);
        check("Sub-op 3 invalid trk=4 returns rc=1 and keeps song.sel=2",
              wire_7bit_ok(n) && host_wire[9] == 1u && song.sel == 2u);
    }

    /* Sub-op 4: Toggle P_AHOLD (Arp Latch / Hold) */
    {
        uint8_t a4[1] = {4u};
        check("Precondition: P_AHOLD == 0", trk[2].p[P_AHOLD] == 0);
        n = send_op112(a4, 1u);
        check("Sub-op 4 toggles P_AHOLD ON",
              wire_7bit_ok(n) && host_wire[9] == 0u && host_wire[10] == 1u && trk[2].p[P_AHOLD] == 1);
        check("Sub-op 4 shows ARP LATCH ON", strcmp(ui.msg, "ARP LATCH ON") == 0);

        n = send_op112(a4, 1u);
        check("Sub-op 4 toggles P_AHOLD OFF",
              wire_7bit_ok(n) && host_wire[9] == 0u && host_wire[10] == 0u && trk[2].p[P_AHOLD] == 0);
        check("Sub-op 4 shows ARP LATCH OFF", strcmp(ui.msg, "ARP LATCH OFF") == 0);
    }

    /* Sub-op 5: Smart Mutate (mode=0) & Undo (mode=1) */
    {
        int16_t orig_p[P_COUNT];
        uint32_t k, diff = 0u;
        memcpy(orig_p, trk[2].p, sizeof orig_p);
        ui.mph_amt = 60u;

        uint8_t undo_empty[2] = {5u, 1u};
        n = send_op112(undo_empty, 2u);
        check("Sub-op 5 undo before mutate returns rc=1", wire_7bit_ok(n) && host_wire[9] == 1u);

        uint8_t mut[2] = {5u, 0u};
        n = send_op112(mut, 2u);
        for (k = 0; k < P_COUNT; k++)
            if (trk[2].p[k] != orig_p[k])
                diff++;
        check("Sub-op 5 Smart Mutate modifies params & makes undo available",
              wire_7bit_ok(n) && host_wire[9] == 0u && host_wire[13] == 1u && diff > 0u && ul_mut_undo_avail(2u));

        uint8_t undo_ok[2] = {5u, 1u};
        n = send_op112(undo_ok, 2u);
        diff = 0u;
        for (k = 0; k < P_COUNT; k++)
            if (trk[2].p[k] != orig_p[k])
                diff++;
        check("Sub-op 5 Undo restores exact track parameters",
              wire_7bit_ok(n) && host_wire[9] == 0u && host_wire[13] == 0u && diff == 0u);
    }

    /* Sub-op 6: Direct Tap Tempo (glo_tap parity) */
    {
        uint8_t tap[1] = {6u};
        song.g[G_CLOCK] = 0;
        song.g[G_BPM] = 120;

        /* 3 taps at 400ms intervals -> 60000 / 400 = 150 BPM */
        fm1_ms = 5000u;
        n = send_op112(tap, 1u);
        check("Tap 1 keeps BPM=120", wire_7bit_ok(n) && host_wire[9] == 0u && song.g[G_BPM] == 120);

        fm1_ms = 5400u;
        n = send_op112(tap, 1u);
        check("Tap 2 keeps BPM=120", wire_7bit_ok(n) && host_wire[9] == 0u && song.g[G_BPM] == 120);

        fm1_ms = 5800u;
        n = send_op112(tap, 1u);
        {
            uint32_t rep_bpm = (uint32_t)host_wire[11] | ((uint32_t)host_wire[12] << 7);
            check("Tap 3 updates G_BPM to 150 and reports in reply",
                  wire_7bit_ok(n) && host_wire[9] == 0u && song.g[G_BPM] == 150 && rep_bpm == 150u && ui.bpm_t == 40u);
        }

        /* Gap > 2000ms resets tap buffer cleanly */
        fm1_ms = 9000u;
        send_op112(tap, 1u);
        fm1_ms = 9600u;
        send_op112(tap, 1u);
        fm1_ms = 10200u; /* 600ms -> 100 BPM */
        n = send_op112(tap, 1u);
        check("Tap after >2s reset computes new 100 BPM on 3rd tap",
              wire_7bit_ok(n) && song.g[G_BPM] == 100);

        /* EXT clock rejects tap tempo cleanly */
        song.g[G_CLOCK] = 1;
        fm1_ms = 10700u;
        n = send_op112(tap, 1u);
        check("Tap under EXT clock returns rc=1 and shows TAP: CLK IS EXT",
              wire_7bit_ok(n) && host_wire[9] == 1u && strcmp(ui.msg, "TAP: CLK IS EXT") == 0 && song.g[G_BPM] == 100);
    }

    /* Unknown subop returns rc=1 safely */
    {
        uint8_t unk[1] = {99u};
        n = send_op112(unk, 1u);
        check("Unknown subop returns rc=1 safely", wire_7bit_ok(n) && host_wire[9] == 1u);
    }
}

int main(void)
{
    test_subop0_row2_knob_and_arp_parity();
    test_subop1_and_2_engine_switching();
    test_subop3_4_5_6_flagship_controls();

    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
