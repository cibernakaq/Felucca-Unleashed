/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host verification for Lote 1 Carril 1A (Firmware Telemetry ED_CRV op 113 & Compare A/B ED_CRV op 114):
 *   - ui_draw.c active 8-slot telemetry (ul_ws_telem_t) across HOME, EDIT, ENV, FX & no-Row2 pages
 *   - ED_CRV op 113: exact 61-byte payload / 67-byte 7-bit SysEx framing, mode 0 (arm+query),
 *     mode 1 (query), mode 2 (disarm), ed_crv_telem_poll() auto-push & ring-space guard
 *   - ED_CRV op 114: per-track Compare A/B snapshot in .pool (p[], eng_req, preset, duell, h8, vapro),
 *     query/save/toggle/discard, panic_req on engine change, multi-track isolation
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
    memset(ul_h8_cfg, 0, sizeof ul_h8_cfg);
    memset(ul_vapro_cfg, 0, sizeof ul_vapro_cfg);
    memset(cmp_buf, 0, sizeof cmp_buf);
    memset(&ul_ws_telem, 0, sizeof ul_ws_telem);
    crv_telem_armed = 0u;
    crv_telem_resets = 0u;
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
    usb.resets = 1u;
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

static uint32_t send_crv(uint8_t op, const uint8_t *args, uint32_t nargs)
{
    uint32_t i;
    host_wire_n = 0u;
    ota_frame_done();
    sysex_byte(0xF0u);
    sysex_byte(ED_HDR0);
    sysex_byte(ED_HDR1);
    sysex_byte(ED_HDR2);
    sysex_byte(ED_CRV);
    sysex_byte(op);
    for (i = 0; i < nargs; i++)
        sysex_byte(args[i]);
    sysex_byte(0xF7u);
    ed_service();
    host_drain();
    return host_wire_n;
}

static int wire_op113_ok(uint32_t n)
{
    uint32_t i, k, j;
    if (n != 67u)
        return 0;
    if (host_wire[0] != 0xF0u || host_wire[66] != 0xF7u)
        return 0;
    if (host_wire[1] != ED_HDR0 || host_wire[2] != ED_HDR1 || host_wire[3] != ED_HDR2 ||
        host_wire[4] != ED_CRV || host_wire[5] != 113u)
        return 0;
    for (i = 1u; i < 66u; i++)
        if (host_wire[i] > 127u)
            return 0;
    for (k = 0; k < 8u; k++) {
        uint32_t base = 10u + k * 7u;
        if (host_wire[base] > 127u)
            return 0;
        for (j = 1u; j < 7u; j++) {
            uint8_t ch = host_wire[base + j];
            if (ch < 0x20u || ch > 0x7Eu)
                return 0;
        }
    }
    return 1;
}

static int wire_op114_ok(uint32_t n)
{
    uint32_t i;
    if (n != 11u)
        return 0;
    if (host_wire[0] != 0xF0u || host_wire[10] != 0xF7u)
        return 0;
    if (host_wire[1] != ED_HDR0 || host_wire[2] != ED_HDR1 || host_wire[3] != ED_HDR2 ||
        host_wire[4] != ED_CRV || host_wire[5] != 114u)
        return 0;
    for (i = 1u; i < 10u; i++)
        if (host_wire[i] > 127u)
            return 0;
    return 1;
}

static int slot_lbl_eq(uint32_t k, const char *expected)
{
    char got[7];
    char want[7];
    uint32_t j, base = 10u + k * 7u;
    int ended = 0;
    for (j = 0; j < 6u; j++)
        got[j] = (char)host_wire[base + 1u + j];
    got[6] = 0;
    for (j = 0; j < 6u; j++) {
        if (!ended && expected && expected[j])
            want[j] = expected[j];
        else {
            ended = 1;
            want[j] = ' ';
        }
    }
    want[6] = 0;
    return memcmp(got, want, 6u) == 0;
}

static uint8_t slot_val7(uint32_t k)
{
    return host_wire[10u + k * 7u];
}

static int32_t find_page_by_graph(uint32_t g)
{
    uint32_t i;
    for (i = 0; i < NPAGES; i++)
        if (PAGES[i].graph == g)
            return (int32_t)i;
    return -1;
}

static void test_telem_pages_8slots(void)
{
    uint32_t c, n;
    int32_t pg_env, pg_fx, pg_edit, pg_browse;
    printf("[1] Active 8-Slot Telemetry across HOME, EDIT, ENV, FX...\n");
    reset_all();

    /* 1A. HOME: Row 1 = engine knobs, Row 2 = T1..T4 LEVEL */
    ui.home = 1u;
    ui.force = 1u;
    trk[0].p[P_LEVEL] = 20;
    trk[1].p[P_LEVEL] = 50;
    trk[2].p[P_LEVEL] = 80;
    trk[3].p[P_LEVEL] = 110;
    ui_draw();
    {
        uint8_t mode = 1u;
        n = send_crv(113u, &mode, 1u);
    }
    check("HOME op113 framing 67B 7-bit", wire_op113_ok(n));
    check("HOME header trk=0", host_wire[6] == 0u);
    check("HOME header eng=trk[0].eng_req", host_wire[7] == trk[0].eng_req);
    check("HOME header ahold=0", host_wire[8] == 0u);
    check("HOME header cmpState=0", host_wire[9] == 0u);
    for (c = 0; c < 4u; c++) {
        uint32_t id = ENGINES[trk[0].eng_req % NENGINES]->knob[c];
        const param_desc_t *d = track_desc(&trk[0], id);
        int32_t r = RATIO(d, enum_rank(d, trk[0].p[id]));
        uint8_t exp_v7 = r <= 0 ? 0u : (uint8_t)clamp((r * 127 + 500) / 1000, 0, 127);
        check("HOME col0..3 label matches knob", slot_lbl_eq(c, d->label));
        check("HOME col0..3 val7 matches ratio", slot_val7(c) == exp_v7);
        check("HOME col4..7 label is LEVEL", slot_lbl_eq(4u + c, "LEVEL"));
    }
    check("HOME col4 val7=20", slot_val7(4u) == 20u);
    check("HOME col5 val7=50", slot_val7(5u) == 50u);
    check("HOME col6 val7=80", slot_val7(6u) == 80u);
    check("HOME col7 val7=110", slot_val7(7u) == 110u);

    /* 1B. ENV: ENV (ATK DEC SUS REL) + companion ENV DEST (FLT PIT SHP SYNC) */
    pg_env = (int32_t)page_first(FAM_ENV);
    check("ENV page found", pg_env >= 0);
    if (pg_env >= 0) {
        ui.home = 0u;
        ui.page = (uint8_t)pg_env;
        page_entered();
        ul_lay_sync();
        trk[0].p[P_ATK] = 15;
        trk[0].p[P_DEC] = 42;
        trk[0].p[P_SUS] = 95;
        trk[0].p[P_REL] = 73;
        trk[0].p[P_ED_FLT] = 20;
        trk[0].p[P_ED_PIT] = -32;
        trk[0].p[P_ED_SHP] = 32;
        trk[0].p[P_ESYNC] = 1;
        ui.force = 1u;
        ui_draw();
        {
            uint8_t mode = 1u;
            n = send_crv(113u, &mode, 1u);
        }
        check("ENV op113 framing 67B", wire_op113_ok(n));
        check("ENV slot0 ATK", slot_lbl_eq(0u, "ATK") && slot_val7(0u) == 15u);
        check("ENV slot1 DEC", slot_lbl_eq(1u, "DEC") && slot_val7(1u) == 42u);
        check("ENV slot2 SUS", slot_lbl_eq(2u, "SUS") && slot_val7(2u) == 95u);
        check("ENV slot3 REL", slot_lbl_eq(3u, "REL") && slot_val7(3u) == 73u);
        if (ul_lay.comp_page < NPAGES) {
            const page_t *cp = &PAGES[ul_lay.comp_page];
            for (c = 0; c < 4u; c++) {
                int16_t *vp = 0;
                const param_desc_t *d = page_desc(cp, c, &vp);
                if (d && d->label && d->label[0] != '-') {
                    int32_t r = (d->fmt == F_ENUM && d->max < 2) ? -1 : RATIO(d, enum_rank(d, *vp));
                    uint8_t ev7 = r <= 0 ? 0u : (uint8_t)clamp((r * 127 + 500) / 1000, 0, 127);
                    check("ENV Row2 label matches companion", slot_lbl_eq(4u + c, d->label));
                    check("ENV Row2 val7 matches companion", slot_val7(4u + c) == ev7);
                }
            }
        }
    }

    /* 1C. FX: FX (DIST CHOR DLY REV) + companion INSERT (TYPE A B C) */
    pg_fx = (int32_t)page_first(FAM_FX);
    check("FX page found", pg_fx >= 0);
    if (pg_fx >= 0) {
        ui.home = 0u;
        ui.page = (uint8_t)pg_fx;
        page_entered();
        ul_lay_sync();
        trk[0].p[P_DIST] = 33;
        trk[0].p[P_CHOR] = 44;
        trk[0].p[P_DLY] = 55;
        trk[0].p[P_REV] = 66;
        trk[0].p[P_ITYPE] = 1;
        trk[0].p[P_IA] = 25;
        trk[0].p[P_IB] = 75;
        trk[0].p[P_IC] = 100;
        ui.force = 1u;
        ui_draw();
        {
            uint8_t mode = 1u;
            n = send_crv(113u, &mode, 1u);
        }
        check("FX op113 framing 67B", wire_op113_ok(n));
        check("FX slot0 DST", slot_lbl_eq(0u, "DST") && slot_val7(0u) == 33u);
        check("FX slot1 CHO", slot_lbl_eq(1u, "CHO") && slot_val7(1u) == 44u);
        check("FX slot2 DLY", slot_lbl_eq(2u, "DLY") && slot_val7(2u) == 55u);
        check("FX slot3 REV", slot_lbl_eq(3u, "REV") && slot_val7(3u) == 66u);
        if (ul_lay.comp_page < NPAGES) {
            const page_t *cp = &PAGES[ul_lay.comp_page];
            for (c = 0; c < 4u; c++) {
                int16_t *vp = 0;
                const param_desc_t *d = page_desc(cp, c, &vp);
                if (d && d->label && d->label[0] != '-') {
                    int32_t r = (d->fmt == F_ENUM && d->max < 2) ? -1 : RATIO(d, enum_rank(d, *vp));
                    uint8_t ev7 = r <= 0 ? 0u : (uint8_t)clamp((r * 127 + 500) / 1000, 0, 127);
                    check("FX Row2 label matches INSERT", slot_lbl_eq(4u + c, d->label));
                    check("FX Row2 val7 matches INSERT", slot_val7(4u + c) == ev7);
                }
            }
        }
    }

    /* 1D. EDIT: EDIT 1 + companion EDIT 2 */
    pg_edit = (int32_t)page_first(FAM_EDIT);
    check("EDIT page found", pg_edit >= 0);
    if (pg_edit >= 0) {
        const page_t *p1;
        ui.home = 0u;
        ui.page = (uint8_t)pg_edit;
        page_entered();
        ul_lay_sync();
        p1 = &PAGES[pg_edit];
        trk[0].p[P_E0] = 61;
        trk[0].p[P_E1] = 72;
        trk[0].p[P_E2] = 83;
        trk[0].p[P_E3] = 94;
        ui.force = 1u;
        ui_draw();
        {
            uint8_t mode = 1u;
            n = send_crv(113u, &mode, 1u);
        }
        check("EDIT op113 framing 67B", wire_op113_ok(n));
        for (c = 0; c < 4u; c++) {
            int16_t *vp = 0;
            const param_desc_t *d = page_desc(p1, c, &vp);
            if (d && d->label && d->label[0] != '-') {
                int32_t r = (d->fmt == F_ENUM && d->max < 2) ? -1 : RATIO(d, enum_rank(d, *vp));
                uint8_t ev7 = r <= 0 ? 0u : (uint8_t)clamp((r * 127 + 500) / 1000, 0, 127);
                check("EDIT Row1 label matches", slot_lbl_eq(c, d->label));
                check("EDIT Row1 val7 matches", slot_val7(c) == ev7);
            }
        }
        if (ul_lay.comp_page < NPAGES) {
            const page_t *p2 = &PAGES[ul_lay.comp_page];
            for (c = 0; c < 4u; c++) {
                int16_t *vp = 0;
                const param_desc_t *d = page_desc(p2, c, &vp);
                if (d && d->label && d->label[0] != '-') {
                    int32_t r = (d->fmt == F_ENUM && d->max < 2) ? -1 : RATIO(d, enum_rank(d, *vp));
                    uint8_t ev7 = r <= 0 ? 0u : (uint8_t)clamp((r * 127 + 500) / 1000, 0, 127);
                    check("EDIT Row2 label matches", slot_lbl_eq(4u + c, d->label));
                    check("EDIT Row2 val7 matches", slot_val7(4u + c) == ev7);
                }
            }
        }
    }

    /* 1E. Page without Row 2 clears slots 4..7 */
    pg_browse = find_page_by_graph(GR_BROWSE);
    check("BROWSE page found", pg_browse >= 0);
    if (pg_browse >= 0) {
        ui.home = 0u;
        ui.page = (uint8_t)pg_browse;
        page_entered();
        ul_lay_sync();
        ui.force = 1u;
        ui_draw();
        {
            uint8_t mode = 1u;
            n = send_crv(113u, &mode, 1u);
        }
        check("BROWSE op113 framing 67B", wire_op113_ok(n));
        for (c = 4u; c < 8u; c++)
            check("BROWSE clears Row2 slot", slot_lbl_eq(c, "") && slot_val7(c) == 0u);
    }
}

static void test_telem_autopush_and_ring_guard(void)
{
    uint32_t n;
    int32_t pg_env;
    printf("[2] ED_CRV op 113 arm/query/disarm auto-push & SysEx ring guard...\n");
    reset_all();

    pg_env = (int32_t)page_first(FAM_ENV);
    ui.home = 0u;
    ui.page = (uint8_t)pg_env;
    page_entered();
    ul_lay_sync();
    trk[0].p[P_ATK] = 10;
    ui_draw();

    /* Default [113] (no arg -> mode 0: query + arm) */
    n = send_crv(113u, NULL, 0u);
    check("op113 default request framing 67B", wire_op113_ok(n));
    check("op113 arms auto-push", crv_telem_armed == 1u);
    check("op113 initial ATK=10", slot_val7(0u) == 10u);

    /* Polling with no changes sends nothing */
    host_wire_n = 0u;
    ed_crv_telem_poll();
    host_drain();
    check("op113 idle poll emits 0 bytes", host_wire_n == 0u);

    /* Change param + ui_draw -> auto-push emits 67B frame */
    trk[0].p[P_ATK] = 99;
    ui_draw();
    host_wire_n = 0u;
    ed_crv_telem_poll();
    host_drain();
    check("op113 dirty auto-push emits 67B", wire_op113_ok(host_wire_n));
    check("op113 auto-push updated ATK=99", slot_val7(0u) == 99u);

    /* Toggle P_AHOLD -> hash changes -> auto-push emits updated arpLatch=1 */
    trk[0].p[P_AHOLD] = 1;
    ui_draw();
    host_wire_n = 0u;
    ed_crv_telem_poll();
    host_drain();
    check("op113 ahold change auto-push 67B", wire_op113_ok(host_wire_n));
    check("op113 auto-push ahold=1", host_wire[8] == 1u);

    /* SysEx ring space guard: fill ring so <24 slots free -> poll must defer without blocking */
    while (so_w - so_r < SXQ - 16u)
        sx_out_q[so_w++ % SXQ] = 0u;
    trk[0].p[P_DEC] = 111;
    ui_draw();
    {
        uint32_t saved_w = so_w;
        ed_crv_telem_poll();
        check("op113 ring guard defers when ring nearly full", so_w == saved_w && ul_ws_telem.dirty == 1u);
    }
    /* Drain ring -> poll pushes immediately */
    host_drain();
    host_wire_n = 0u;
    ed_crv_telem_poll();
    host_drain();
    check("op113 deferred push succeeds once ring drained", wire_op113_ok(host_wire_n) && slot_val7(1u) == 111u);

    /* Disarm with [113, 2] */
    {
        uint8_t mode = 2u;
        n = send_crv(113u, &mode, 1u);
    }
    check("op113 mode=2 framing 67B", wire_op113_ok(n));
    check("op113 mode=2 disarms", crv_telem_armed == 0u);
    trk[0].p[P_SUS] = 12;
    ui_draw();
    host_wire_n = 0u;
    ed_crv_telem_poll();
    host_drain();
    check("op113 disarmed does not push", host_wire_n == 0u);
}

static void test_compare_ab_op114(void)
{
    uint32_t n;
    uint8_t mode;
    uint8_t eng_a = ENGI_VAPRO % NENGINES;
    uint8_t eng_b = ENGI_FM6 % NENGINES;
    printf("[3] ED_CRV op 114 Compare A/B snapshot, toggle, panic_req & discard...\n");
    reset_all();

    /* Query empty state [114] */
    n = send_crv(114u, NULL, 0u);
    check("op114 query framing 11B", wire_op114_ok(n));
    check("op114 initial trk=0 has_a=0 showing_a=0 rc=0",
          host_wire[6] == 0u && host_wire[7] == 0u && host_wire[8] == 0u && host_wire[9] == 0u);

    /* Toggle before saving A returns rc=1 */
    mode = 2u;
    n = send_crv(114u, &mode, 1u);
    check("op114 toggle without A framing 11B", wire_op114_ok(n));
    check("op114 toggle without A rc=1", host_wire[7] == 0u && host_wire[8] == 0u && host_wire[9] == 1u);

    /* Configure Snapshot A on Track 0 */
    song.sel = 0u;
    set_engine(eng_a);
    trk[0].engine = trk[0].eng_req;
    trk[0].p[P_E0] = 77;
    trk[0].p[P_ATK] = 25;
    trk[0].p[P_VOICE] = V_POLY;
    ul_ext.duell[0].trim_off = -12;
    ul_ext.ins2[0].type = 2u;
    ul_h8_cfg[0].kernel_fb = 55u;
    ul_vapro_cfg[0].wdf_bias = 88u;
    crv_filt[0] = -20;

    /* Save A [114, 1] */
    mode = 1u;
    n = send_crv(114u, &mode, 1u);
    check("op114 saveA framing 11B", wire_op114_ok(n));
    check("op114 saveA reply trk=0 has_a=1 showing_a=0 rc=0",
          host_wire[6] == 0u && host_wire[7] == 1u && host_wire[8] == 0u && host_wire[9] == 0u);

    /* Check op 113 cmpState reflects has_a=1, showing_a=0 -> 1 */
    mode = 1u;
    n = send_crv(113u, &mode, 1u);
    check("op113 cmpState=1 after saveA", wire_op113_ok(n) && host_wire[9] == 1u);

    /* Modify Track 0 -> State B (different engine + params + extended cfg) */
    set_engine(eng_b);
    trk[0].engine = trk[0].eng_req;
    trk[0].p[P_E0] = 11;
    trk[0].p[P_ATK] = 100;
    trk[0].p[P_VOICE] = V_MONO;
    ul_ext.duell[0].trim_off = 15;
    ul_ext.ins2[0].type = 4u;
    ul_h8_cfg[0].kernel_fb = 10u;
    ul_vapro_cfg[0].wdf_bias = 30u;
    crv_filt[0] = 35;

    /* Toggle B -> A [114, 2] */
    panic_req = 0u;
    mode = 2u;
    n = send_crv(114u, &mode, 1u);
    check("op114 toggle B->A framing 11B", wire_op114_ok(n));
    check("op114 toggle B->A reply has_a=1 showing_a=1 rc=0",
          host_wire[6] == 0u && host_wire[7] == 1u && host_wire[8] == 1u && host_wire[9] == 0u);
    check("op114 engine change sets panic_req bit0", (panic_req & 1u) != 0u);
    check("op114 A restored eng_req", trk[0].eng_req == eng_a);
    check("op114 A restored P_E0=77 P_ATK=25 P_VOICE=POLY",
          trk[0].p[P_E0] == 77 && trk[0].p[P_ATK] == 25 && trk[0].p[P_VOICE] == V_POLY);
    check("op114 A restored duell/ins2/h8/vapro/crv_filt",
          ul_ext.duell[0].trim_off == -12 && ul_ext.ins2[0].type == 2u &&
          ul_h8_cfg[0].kernel_fb == 55u && ul_vapro_cfg[0].wdf_bias == 88u && crv_filt[0] == -20);

    /* Check op 113 cmpState reflects has_a=1, showing_a=1 -> 3 */
    mode = 1u;
    n = send_crv(113u, &mode, 1u);
    check("op113 cmpState=3 while showing A", wire_op113_ok(n) && host_wire[9] == 3u);

    /* Toggle A -> B [114, 2] */
    panic_req = 0u;
    mode = 2u;
    n = send_crv(114u, &mode, 1u);
    check("op114 toggle A->B reply has_a=1 showing_a=0 rc=0",
          wire_op114_ok(n) && host_wire[7] == 1u && host_wire[8] == 0u && host_wire[9] == 0u);
    check("op114 toggle A->B sets panic_req bit0", (panic_req & 1u) != 0u);
    check("op114 B restored eng_req", trk[0].eng_req == eng_b);
    check("op114 B restored P_E0=11 P_ATK=100 P_VOICE=MONO",
          trk[0].p[P_E0] == 11 && trk[0].p[P_ATK] == 100 && trk[0].p[P_VOICE] == V_MONO);
    check("op114 B restored duell/ins2/h8/vapro/crv_filt",
          ul_ext.duell[0].trim_off == 15 && ul_ext.ins2[0].type == 4u &&
          ul_h8_cfg[0].kernel_fb == 10u && ul_vapro_cfg[0].wdf_bias == 30u && crv_filt[0] == 35);

    /* Multi-track isolation: Track 1 independent of Track 0 */
    song.sel = 1u;
    mode = 0u;
    n = send_crv(114u, &mode, 1u);
    check("op114 trk=1 starts clean", wire_op114_ok(n) && host_wire[6] == 1u && host_wire[7] == 0u && host_wire[8] == 0u);
    mode = 1u;
    n = send_crv(114u, &mode, 1u);
    check("op114 trk=1 saveA", wire_op114_ok(n) && host_wire[6] == 1u && host_wire[7] == 1u && host_wire[8] == 0u);
    song.sel = 0u;

    /* Toggle to A on Track 0, then Discard [114, 3] -> keeps B and clears snapshot */
    mode = 2u;
    send_crv(114u, &mode, 1u);
    mode = 3u;
    n = send_crv(114u, &mode, 1u);
    check("op114 discard framing 11B", wire_op114_ok(n));
    check("op114 discard reply has_a=0 showing_a=0 rc=0",
          host_wire[6] == 0u && host_wire[7] == 0u && host_wire[8] == 0u && host_wire[9] == 0u);
    check("op114 discard while showing_a restores B", trk[0].eng_req == eng_b && trk[0].p[P_E0] == 11);

    /* Track 1 still has its own snapshot */
    song.sel = 1u;
    mode = 0u;
    n = send_crv(114u, &mode, 1u);
    check("op114 trk=1 snapshot unaffected by trk=0 discard",
          wire_op114_ok(n) && host_wire[6] == 1u && host_wire[7] == 1u && host_wire[8] == 0u);

    /* Invalid mode returns rc=1 */
    mode = 9u;
    n = send_crv(114u, &mode, 1u);
    check("op114 invalid mode returns rc=1", wire_op114_ok(n) && host_wire[9] == 1u);
}

int main(void)
{
    printf("=== Lote 1 Carril 1A: Telemetry (op 113) & Compare A/B (op 114) Verification ===\n");
    test_telem_pages_8slots();
    test_telem_autopush_and_ring_guard();
    test_compare_ab_op114();
    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
