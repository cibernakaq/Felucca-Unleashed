/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host verification for Lote 1A + 1C + 3A (v0.80):
 *   1. ROUTE_FOLW default MIDI routing (Ch 0 -> song.sel T1..T4, Ch 1..3 -> T2..T4, Ch 4..15 ignored)
 *      + Guizmoh/K-WASUB anti-stuck-note safeguards (POLY->MONO mid-note, ARP/SEQ transpose change)
 *   2. Non-INIT boot/switch via first_showcase_preset() + PRESET_INIT_SLOT after real presets
 *      + ul_preset_base_t capture (apply_preset_to, set_engine_of, up_load)
 *      + ED_CRV op 116 (RESET_FACTORY modes 0/1/2/3 + undo_swap) + hardware [ENV]+[HOME]
 *   3. Forced op 113 telemetry snapshot (!ul_ws_telem.hash) + ED_CRV op 117 (FX_PAD_TRIG)
 *   4. PAGES[] signal-flow ordering across FAM_EDIT & FAM_LFO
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
#define FELUCCA_VERSION "v0.80-TEST"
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

/* OTA / Flash stubs */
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

static int g_pass = 0, g_fail = 0;
static void check(const char *name, int ok)
{
    if (ok) {
        g_pass++;
    } else {
        g_fail++;
        printf("  FAIL: %s\n", name);
    }
}

static uint32_t gated_notes(const track_t *t)
{
    uint32_t i, n = 0u;
    for (i = 0u; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].gate)
            n++;
    return n;
}

static int gate_note(const track_t *t, uint32_t note)
{
    uint32_t i;
    for (i = 0u; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].gate && t->v[i].note == note)
            return 1;
    return 0;
}

static void midi_send(uint8_t st, uint8_t d1, uint8_t d2)
{
    midi_enqueue((st >= 0xF8u ? 0xFu : st >> 4) | ((uint32_t)st << 8) | ((uint32_t)d1 << 16) | ((uint32_t)d2 << 24), 1u);
    events_block(CTL);
}

static void reset_env(void)
{
    uint32_t i;
    memset(trk, 0, sizeof trk);
    memset(&song, 0, sizeof song);
    memset(&ui, 0, sizeof ui);
    memset(&undo, 0, sizeof undo);
    memset(ul_preset_base, 0, sizeof ul_preset_base);
    memset(ul_ext.duell, 0, sizeof ul_ext.duell);
    memset(ul_ext.ins2, 0, sizeof ul_ext.ins2);
    memset(crv_filt, 0, sizeof crv_filt);
    memset(lfo2_cfg, 0, sizeof lfo2_cfg);
    memset(ul_h8_cfg, 0, sizeof ul_h8_cfg);
    memset(ul_vapro_cfg, 0, sizeof ul_vapro_cfg);
    memset(cmp_buf, 0, sizeof cmp_buf);
    memset(&ul_ws_telem, 0, sizeof ul_ws_telem);
    memset(midi_ch, 0, sizeof midi_ch);
    memset(midi_notes, 0, sizeof midi_notes);
    memset(midi_owners, 0, sizeof midi_owners);
    memset(&fm1_in, 0, sizeof fm1_in);
    memset(host_enc, 0, sizeof host_enc);
    host_pressed = 0u;
    host_notes = 0u;
    host_ticks = 0u;
    fm1_ms = 1000u;
    perf_held = 0u;
    perf_latched = 0u;
    perf_kill = 0u;
    memset((void *)perf_k, 0, sizeof perf_k);
    crv_telem_armed = 0u;
    undo_depth = 0u;
    ul_base_skip = 0u;
    panic_req = 0u;
    kb_prev = 0u;
    kb_boot_hold = 0u;
    kb_asleep = 0u;
    mi_r = mi_w = so_r = so_w = 0u;
    usb.config = 1u;
    usb.resets = 1u;
    ul_lay.host_w = 480u;
    ul_lay.host_h = 360u;
    panel_init();

    for (i = 0u; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    fm6_init();
    undo_depth++;
    for (i = 0u; i < NTRK; i++) {
        track_defaults(&trk[i]);
        set_engine_of(&trk[i], TRK_DEF[i][0]);
        apply_preset_to(&trk[i], TRK_DEF[i][1]);
        trk[i].engine = trk[i].eng_req;
        eng_mem_claim(&trk[i]);
    }
    undo_depth--;
    song.sel = 0u;
    ui.home = 1u;
    ui.force = 1u;
    ul_lay_sync();
    events_block(CTL);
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
    for (i = 0u; i < nargs; i++)
        sysex_byte(args[i]);
    sysex_byte(0xF7u);
    ed_service();
    host_drain();
    return host_wire_n;
}

static int32_t find_page_by_title(uint8_t fam, const char *title)
{
    uint32_t i;
    for (i = 0u; i < NPAGES; i++)
        if (PAGES[i].fam == fam && str_eq(PAGES[i].title, title))
            return (int32_t)i;
    return -1;
}

static int32_t find_page_by_graph_in(uint8_t fam, uint32_t g)
{
    uint32_t i;
    for (i = 0u; i < NPAGES; i++)
        if (PAGES[i].fam == fam && PAGES[i].graph == g)
            return (int32_t)i;
    return -1;
}

static void test_route_folw_and_kwasub(void)
{
    uint32_t t;
    printf("[1] ROUTE_FOLW default routing & K-WASUB anti-stuck-note safeguards...\n");
    reset_env();

    check("GP[G_ROUTE].def is ROUTE_FOLW", GP[G_ROUTE].def == ROUTE_FOLW);
    check("song.g[G_ROUTE] defaults to ROUTE_FOLW", song.g[G_ROUTE] == ROUTE_FOLW);
    check("N_ROUTE[0] remains CH1-4, N_ROUTE[1] remains SEL, N_ROUTE[ROUTE_FOLW] is FOLW",
          str_eq(N_ROUTE[0], "CH1-4") && str_eq(N_ROUTE[1], "SEL") && str_eq(N_ROUTE[ROUTE_FOLW], "FOLW"));

    /* Ch 0 follows song.sel across T1..T4; Ch 1..3 route to T2..T4; Ch 4..15 ignored */
    for (t = 0u; t < NTRK; t++) {
        song.sel = (uint8_t)t;
        trk[t].eng_req = trk[t].engine = 0u;
        trk[t].p[P_VOICE] = V_POLY;
        events_block(CTL);
        check("midi_mask(0) targets active song.sel track", midi_mask(0u, 60) == (1u << t));
        midi_send(0x90u, 60u, 100u);
        check("Ch 0 note-on gates active song.sel track", gate_note(&trk[t], 60u));
        midi_send(0x80u, 60u, 0u);
        check("Ch 0 note-off releases active song.sel track", !gated_notes(&trk[t]));
    }
    song.sel = 0u;
    trk[3].eng_req = trk[3].engine = 0u;
    events_block(CTL);
    check("Ch 1..3 route cleanly to T2..T4",
          midi_mask(1u, 60) == (1u << 1) && midi_mask(2u, 60) == (1u << 2) && midi_mask(3u, 60) == (1u << 3));
    check("Ch 4..15 ignored under ROUTE_FOLW", midi_mask(4u, 60) == 0u && midi_mask(9u, 60) == 0u);

    midi_send(0x91u, 62u, 100u);
    midi_send(0x92u, 64u, 100u);
    midi_send(0x93u, 65u, 100u);
    check("Multi-timbral Ch 2..4 note-on gates T2..T4",
          gate_note(&trk[1], 62u) && gate_note(&trk[2], 64u) && gate_note(&trk[3], 65u));
    midi_send(0x81u, 62u, 0u);
    midi_send(0x82u, 64u, 0u);
    midi_send(0x83u, 65u, 0u);
    check("Multi-timbral Ch 2..4 note-off releases T2..T4",
          !gated_notes(&trk[1]) && !gated_notes(&trk[2]) && !gated_notes(&trk[3]));

    /* K-WASUB 1: Switching song.sel mid-note releases original owner */
    song.sel = 0u;
    midi_send(0x90u, 67u, 100u);
    song.sel = 2u;
    midi_send(0x80u, 67u, 0u);
    check("Note-off after song.sel switch releases original owner", !gated_notes(&trk[0]) && !gated_notes(&trk[2]));

    /* K-WASUB 2: P_VOICE switched POLY -> MONO mid-note with 2 held notes */
    song.sel = 0u;
    trk[0].p[P_VOICE] = V_POLY;
    events_block(CTL);
    midi_send(0x90u, 60u, 100u);
    midi_send(0x90u, 64u, 100u);
    check("POLY holds 2 notes before mode switch", gated_notes(&trk[0]) == 2u);
    trk[0].p[P_VOICE] = V_MONO;
    events_block(CTL);
    midi_send(0x80u, 60u, 0u);
    midi_send(0x80u, 64u, 0u);
    check("POLY->MONO mid-note + note-off leaves zero stuck voices", gated_notes(&trk[0]) == 0u);

    /* Subsequent MONO note plays & releases cleanly */
    midi_send(0x90u, 69u, 100u);
    check("MONO note after POLY->MONO plays cleanly", gate_note(&trk[0], 69u));
    midi_send(0x80u, 69u, 0u);
    check("MONO note releases cleanly", gated_notes(&trk[0]) == 0u);

    /* K-WASUB 3: ARP + P_TRANS / octave change mid-note releases cleanly */
    trk[0].p[P_VOICE] = V_POLY;
    trk[0].p[P_AMODE] = 1; /* UP */
    trk[0].p[P_AHOLD] = 0;
    trk[0].p[P_TRANS] = 0;
    events_block(CTL);
    fm1_in.notes = 1u << 7; /* C4 */
    events_block(CTL);
    check("ARP plays note on keypress", trk[0].nheld == 1u && trk[0].arp_note != 0u);
    trk[0].p[P_TRANS] = 7;
    song.octave = 1;
    events_block(CTL);
    fm1_in.notes = 0u;
    events_block(CTL);
    check("ARP transpose/octave change mid-note releases cleanly",
          trk[0].nheld == 0u && trk[0].arp_note == 0u && gated_notes(&trk[0]) == 0u);
}

static void test_non_init_and_browser(void)
{
    uint32_t e;
    int all_non_init = 1;
    int all_base_valid = 1;
    printf("[2] Non-INIT engine switch/boot, browser placement & baseline snapshot...\n");
    reset_env();

    for (e = 0u; e < NENGINES; e++) {
        const engine_t *en = ENGINES[e];
        uint32_t sp;
        if (!eng_ok(e) || !en || !en->npresets)
            continue;
        set_engine_of(&trk[0], e);
        sp = first_showcase_preset(e);
        {
            const char *nm = en->presets[trk[0].preset].name;
            if (trk[0].eng_req == e && (preset_is_init_entry(e, trk[0].preset) || ul_name_is_init(nm))) {
                printf("    engine %u (%s) landed on INIT preset %u (%s)\n", e, en->name, trk[0].preset, nm);
                all_non_init = 0;
            }
            if (trk[0].eng_req == e && trk[0].preset != sp)
                all_non_init = 0;
        }
        if (trk_init_flag[0] != 0u || !ul_preset_base[0].valid)
            all_base_valid = 0;
    }
    check("set_engine_of skips INIT/VA INIT/BR INIT across all engines", all_non_init);
    check("ul_preset_base captured & trk_init_flag=0 across all engines", all_base_valid);

    /* SAVE > PRESETS ALL browse mode must NOT put PRESET_INIT_SLOT at slot 0 */
    list_set(0u); /* ALL */
    br_sort_az = 0u;
    memset(br_find, 0, sizeof br_find);
    {
        uint32_t k0 = 0u, e0 = preset_at(0u, &k0);
        uint32_t pos = 0u, found_init_first = 0u;
        check("PRESETS ALL slot 0 is a real preset, not PRESET_INIT_SLOT",
              e0 < NENGINES && k0 != PRESET_INIT_SLOT);
        /* Also check first entry of each engine in preset_all_at */
        for (uint32_t r = 0u; r < NENG_SHOWN; r++) {
            uint32_t ev = eng_vis(r), k_first = 0u;
            (void)preset_all_at(pos, &k_first);
            if (preset_shown(ev) > 0u && k_first == PRESET_INIT_SLOT)
                found_init_first = 1u;
            pos += preset_shown(ev) + eng_init_extra(ev);
        }
        check("No engine places PRESET_INIT_SLOT at index 0 before real presets", !found_init_first);
        /* Verify CAT_INIT still includes PRESET_INIT_SLOT */
        list_set(2u); /* CAT_INIT */
        {
            uint32_t tot = 0u, k_init = 0u, e_init;
            preset_pos(&tot);
            e_init = preset_at(0u, &k_init);
            check("CAT_INIT still surfaces INIT entries", tot > 0u && preset_is_init_entry(e_init, k_init));
        }
        list_set(0u);
    }

    /* up_load captures ul_preset_base[0] */
    reset_env();
    song.sel = 0u;
    set_engine_of(&trk[0], 0u);
    trk[0].p[P_ATK] = 55;
    trk[0].p[P_E0] = 5;
    trk[0].p[P_DEC] = 77;
    crv_filt[0] = -18;
    up_store_cat(0u, "TESTUSR", 1u);
    trk[0].p[P_ATK] = 12;
    trk[0].p[P_E0] = 1;
    trk[0].p[P_DEC] = 20;
    up_load(0u);
    check("up_load captures ul_preset_base snapshot",
          ul_preset_base[0].valid && ul_preset_base[0].p[P_ATK] == 55 &&
          ul_preset_base[0].p[P_E0] == 5 && ul_preset_base[0].p[P_DEC] == 77 &&
          ul_preset_base[0].crv_filt == -18);
}

static void test_op116_and_env_home(void)
{
    uint32_t n;
    int32_t pg_env, pg_edit, pg_lfo;
    uint8_t args[2];
    printf("[3] ED_CRV op 116 (RESET_FACTORY), UNDO revert & hardware [ENV]+[HOME]...\n");
    reset_env();

    /* Query baseline valid [116, 3] */
    args[0] = 3u;
    n = send_crv(116u, args, 1u);
    check("op 116 query framing >=10 bytes & locked layout [116, mode=3, trk=0, rc=0, pageIdx]",
          n >= 10u && host_wire[5] == 116u && host_wire[6] == 3u && host_wire[7] == 0u &&
          host_wire[8] == 0u && host_wire[9] == 127u);

    /* Mode 0: Reset active page only (ENV page), leave EDIT 1 mutated */
    pg_env = find_page_by_title(FAM_ENV, "ENV");
    pg_edit = find_page_by_title(FAM_EDIT, "EDIT 1");
    check("Found ENV and EDIT 1 pages", pg_env >= 0 && pg_edit >= 0);
    if (pg_env >= 0 && pg_edit >= 0) {
        int16_t base_atk = ul_preset_base[0].p[P_ATK];
        int16_t base_dec = ul_preset_base[0].p[P_DEC];
        ui.home = 0u;
        ui.page = (uint8_t)pg_env;
        page_entered();
        trk[0].p[P_ATK] = 99;
        trk[0].p[P_DEC] = 88;
        trk[0].p[P_E0] = 111; /* another page/family */

        args[0] = 0u;
        n = send_crv(116u, args, 1u);
        check("op 116 mode 0 reply layout",
              n >= 10u && host_wire[5] == 116u && host_wire[6] == 0u && host_wire[7] == 0u &&
              host_wire[8] == 0u && host_wire[9] == (uint8_t)pg_env);
        check("op 116 mode 0 resets ENV params & keeps EDIT 1 param",
              trk[0].p[P_ATK] == base_atk && trk[0].p[P_DEC] == base_dec && trk[0].p[P_E0] == 111);

        /* Hardware UNDO reverts op 116 mode 0 */
        undo_swap();
        check("Hardware UNDO reverts op 116 mode 0",
              trk[0].p[P_ATK] == 99 && trk[0].p[P_DEC] == 88);
    }

    /* Mode 1: Reset active page group/family (FAM_LFO) */
    pg_lfo = find_page_by_title(FAM_LFO, "LFO");
    check("Found LFO page", pg_lfo >= 0);
    if (pg_lfo >= 0) {
        int16_t base_lrate = ul_preset_base[0].p[P_LRATE];
        int16_t base_ldpit = ul_preset_base[0].p[P_LD_PIT];
        ui.home = 0u;
        ui.page = (uint8_t)pg_lfo;
        page_entered();
        trk[0].p[P_LRATE] = 120;
        trk[0].p[P_LD_PIT] = 45;
        lfo2_cfg[0].p[L2_RATE] = 99u;
        trk[0].p[P_ATK] = 77; /* FAM_ENV untouched */

        args[0] = 1u;
        n = send_crv(116u, args, 1u);
        check("op 116 mode 1 reply rc=0", n >= 10u && host_wire[6] == 1u && host_wire[8] == 0u);
        check("op 116 mode 1 resets all FAM_LFO pages and preserves FAM_ENV",
              trk[0].p[P_LRATE] == base_lrate && trk[0].p[P_LD_PIT] == base_ldpit &&
              lfo2_cfg[0].p[L2_RATE] == ul_preset_base[0].lfo2.p[L2_RATE] && trk[0].p[P_ATK] == 77);
    }

    /* Mode 2: Reset whole track to loaded preset baseline (including engine change -> panic_req + undo) */
    {
        uint8_t base_eng = ul_preset_base[0].eng_req;
        int16_t base_e0 = ul_preset_base[0].p[P_E0];
        trk[0].eng_req = ENGI_FM6;
        trk[0].p[P_VOICE] = V_MONO;
        trk[0].p[P_E0] = 33;
        ul_ext.duell[0].trim_off = 22;
        crv_filt[0] = -40;
        song.g[G_CRATE] = 99;
        panic_req = 0u;
        sync_reload = 0u;

        args[0] = 2u;
        n = send_crv(116u, args, 1u);
        check("op 116 mode 2 reply rc=0", n >= 10u && host_wire[6] == 2u && host_wire[8] == 0u);
        check("op 116 mode 2 sets panic_req & sync_reload & restores baseline",
              (panic_req & 1u) != 0u && sync_reload == 1u &&
              trk[0].eng_req == base_eng && trk[0].p[P_E0] == base_e0 &&
              ul_ext.duell[0].trim_off == ul_preset_base[0].duell.trim_off &&
              crv_filt[0] == ul_preset_base[0].crv_filt &&
              song.g[G_CRATE] == ul_preset_base[0].g_fx[0]);

        undo_swap();
        check("Hardware UNDO reverts op 116 mode 2 (engine, p[], crv_filt, duell)",
              trk[0].eng_req == ENGI_FM6 && trk[0].p[P_E0] == 33 &&
              crv_filt[0] == -40 && ul_ext.duell[0].trim_off == 22);
    }

    /* Hardware [ENV] + [HOME] combo in ui_input.c */
    reset_env();
    if (pg_env >= 0) {
        int16_t base_atk = ul_preset_base[0].p[P_ATK];
        ui.home = 0u;
        ui.page = (uint8_t)pg_env;
        page_entered();
        trk[0].p[P_ATK] = 105;
        /* Hold ENV, press HOME */
        fm1_in.buttons = (1u << panel.btn[B_ENV]) | (1u << panel.btn[B_HOME]);
        host_pressed = 1u << panel.btn[B_HOME];
        ui_input();
        check("[ENV]+[HOME] resets active page and stays off HOME",
              trk[0].p[P_ATK] == base_atk && !ui.home && ui.page == (uint8_t)pg_env);
        /* Release both */
        fm1_in.buttons = 0u;
        ui_input();
        check("[ENV]+[HOME] release does not trigger HOME tap", !ui.home);
    }
}

static void test_op113_and_op117(void)
{
    uint32_t n;
    int32_t pg_env;
    printf("[4] Forced op 113 telemetry & ED_CRV op 117 FX trigger pads...\n");
    reset_env();

    /* Initial op 113 BEFORE ui_draw() must force ui_draw() and return non-empty labels */
    pg_env = find_page_by_title(FAM_ENV, "ENV");
    ui.home = 0u;
    ui.page = (uint8_t)pg_env;
    page_entered();
    ul_lay_sync();
    memset(&ul_ws_telem, 0, sizeof ul_ws_telem);
    check("Precondition: ul_ws_telem.hash == 0", ul_ws_telem.hash == 0u);
    {
        uint8_t mode = 0u;
        n = send_crv(113u, &mode, 1u);
    }
    check("Initial op 113 returns 67B valid telemetry with non-empty slot 0 label (ATK)",
          n == 67u && ul_ws_telem.hash != 0u &&
          host_wire[11] == 'A' && host_wire[12] == 'T' && host_wire[13] == 'K');
    {
        uint8_t disarm = 2u;
        (void)send_crv(113u, &disarm, 1u);
    }

    /* op 117: Punch-In FX pad (PF_TAPE = 6 on pad 2) */
    {
        uint8_t cfg[6] = {3u, 2u, PF_TAPE, 64u, 64u, 100u};
        n = send_crv(117u, cfg, 6u);
        check("op 117 config framing >=11B & locked layout [117, act=3, pad=2, fxId=PF_TAPE, rc=0, mask=0]",
              n >= 11u && host_wire[5] == 117u && host_wire[6] == 3u && host_wire[7] == 2u &&
              host_wire[8] == PF_TAPE && host_wire[9] == 0u && host_wire[10] == 0u && host_wire[11] == 0u);

        uint8_t on_cmd[2] = {0u, 2u};
        n = send_crv(117u, on_cmd, 2u);
        check("op 117 pad 2 ON activates PF_TAPE in perf_held & sets mask bit 2",
              n >= 11u && host_wire[6] == 0u && host_wire[7] == 2u && host_wire[9] == 0u &&
              host_wire[10] == (1u << 2) && (perf_held & PF_BIT(PF_TAPE)) != 0u);

        uint8_t tog_cmd[2] = {2u, 2u};
        n = send_crv(117u, tog_cmd, 2u);
        check("op 117 pad 2 TOGGLE turns PF_TAPE OFF & clears mask bit 2",
              n >= 11u && host_wire[6] == 2u && host_wire[9] == 0u &&
              host_wire[10] == 0u && (perf_held & PF_BIT(PF_TAPE)) == 0u);
    }

    /* op 117: Slicer pad (fxId=33 SL_STUT on pad 8 -> maskHi bit 1) */
    {
        trk[0].p[P_SLCR] = SL_OFF;
        trk[0].p[P_SLPAT] = 0;
        uint8_t sl_on[6] = {0u, 8u, 33u, 5u, 2u, 110u};
        n = send_crv(117u, sl_on, 6u);
        check("op 117 pad 8 Slicer ON sets maskHi bit 1 & SL_STUT",
              n >= 11u && host_wire[9] == 0u && host_wire[10] == 0u && host_wire[11] == (1u << 1) &&
              trk[0].p[P_SLCR] == SL_STUT && trk[0].p[P_SLPAT] == 5 &&
              trk[0].p[P_SLRATE] == 2 && trk[0].p[P_SLDEPTH] == 110);

        uint8_t sl_off[2] = {1u, 8u};
        n = send_crv(117u, sl_off, 2u);
        check("op 117 pad 8 OFF restores original Slicer state",
              n >= 11u && host_wire[9] == 0u && host_wire[11] == 0u &&
              trk[0].p[P_SLCR] == SL_OFF && trk[0].p[P_SLPAT] == 0);
    }

    /* op 117: Track Insert FX pad (fxId=41 SOFT on pad 1) */
    {
        trk[0].p[P_ITYPE] = 0;
        uint8_t ins_on[6] = {0u, 1u, 41u, 80u, 90u, 100u};
        n = send_crv(117u, ins_on, 6u);
        check("op 117 pad 1 Insert ON sets P_ITYPE=1, P_IA=80, P_IB=90, P_IMIX=100",
              n >= 11u && host_wire[9] == 0u && (host_wire[10] & (1u << 1)) != 0u &&
              trk[0].p[P_ITYPE] == 1 && trk[0].p[P_IA] == 80 &&
              trk[0].p[P_IB] == 90 && trk[0].p[P_IMIX] == 100);

        uint8_t ins_off[2] = {1u, 1u};
        n = send_crv(117u, ins_off, 2u);
        check("op 117 pad 1 OFF restores original Insert state",
              n >= 11u && host_wire[9] == 0u && host_wire[10] == 0u && trk[0].p[P_ITYPE] == 0);
    }

    /* Invalid pad / action returns rc=1 */
    {
        uint8_t bad_cmd[2] = {0u, 20u};
        n = send_crv(117u, bad_cmd, 2u);
        check("op 117 invalid pad returns rc=1", n >= 11u && host_wire[9] == 1u);
    }
}

static void test_signal_flow_pages(void)
{
    int32_t e1, e2, sub, da, db, flt, tw1, tw2, afm, dfrm, op, fart, fbnd, v1, v2, v3, v4, vp;
    int32_t l1, l2, ld, l2a, l2b, lb, shp, lstp, kmx, md, m40, ma, crd, tde, mtx, nlk;
    printf("[5] PAGES[] signal-flow ordering (FAM_EDIT & FAM_LFO)...\n");

    e1   = find_page_by_title(FAM_EDIT, "EDIT 1");
    e2   = find_page_by_title(FAM_EDIT, "EDIT 2");
    sub  = find_page_by_graph_in(FAM_EDIT, GR_SUB);
    da   = find_page_by_graph_in(FAM_EDIT, GR_DUAL_A);
    db   = find_page_by_graph_in(FAM_EDIT, GR_DUAL_B);
    flt  = find_page_by_graph_in(FAM_EDIT, GR_FILT);
    tw1  = find_page_by_graph_in(FAM_EDIT, GR_TWIN1);
    tw2  = find_page_by_graph_in(FAM_EDIT, GR_TWIN2);
    afm  = find_page_by_graph_in(FAM_EDIT, GR_AR_FM);
    dfrm = find_page_by_graph_in(FAM_EDIT, GR_DIGI_FRM);
    op   = find_page_by_graph_in(FAM_EDIT, GR_FMOP);
    fart = find_page_by_graph_in(FAM_EDIT, GR_FUMI_ART);
    fbnd = find_page_by_graph_in(FAM_EDIT, GR_FUMI_BND);
    v1   = find_page_by_title(FAM_EDIT, "VOICE");
    v2   = find_page_by_title(FAM_EDIT, "VOICE 2");
    v3   = find_page_by_title(FAM_EDIT, "VOICE 3");
    v4   = find_page_by_graph_in(FAM_EDIT, GR_VOICE4);
    vp   = find_page_by_graph_in(FAM_EDIT, GR_VOICE5);

    check("FAM_EDIT follows Osc -> Sub/Dual -> Filter/Twin/AFM/DigiFrm -> DeepEdit -> Art/Bend/Voice",
          e1 >= 0 && e1 < e2 && e2 < sub && sub < da && da < db && db < flt &&
          flt < tw1 && tw1 < tw2 && tw2 < afm && afm < dfrm && dfrm < op &&
          op < fart && fart < fbnd && fbnd < v1 && v1 < v2 && v2 < v3 && v3 < v4 && v4 < vp);

    l1   = find_page_by_title(FAM_LFO, "LFO");
    l2   = find_page_by_title(FAM_LFO, "LFO 2");
    ld   = find_page_by_title(FAM_LFO, "LFO DEST");
    l2a  = find_page_by_graph_in(FAM_LFO, GR_LFO2A);
    l2b  = find_page_by_graph_in(FAM_LFO, GR_LFO2B);
    lb   = find_page_by_title(FAM_LFO, "LFO B");
    shp  = find_page_by_graph_in(FAM_LFO, GR_SHAPER);
    lstp = find_page_by_graph_in(FAM_LFO, GR_LFO_STEP);
    kmx  = find_page_by_graph_in(FAM_LFO, GR_KOMPLEX);
    md   = find_page_by_graph_in(FAM_LFO, GR_MOD);
    m40  = find_page_by_graph_in(FAM_LFO, GR_SMAT);
    ma   = find_page_by_graph_in(FAM_LFO, GR_SMGRID);
    crd  = find_page_by_graph_in(FAM_LFO, GR_TS_CORDS);
    tde  = find_page_by_graph_in(FAM_LFO, GR_TS_ORG);
    mtx  = find_page_by_graph_in(FAM_LFO, GR_TS_MATRIX);
    nlk  = find_page_by_graph_in(FAM_LFO, GR_NLOCK);

    check("FAM_LFO follows LFO1 -> LFO2/LFO B -> Shaper -> LFO Step -> Komplex -> Matrices",
          l1 >= 0 && l1 < l2 && l2 < ld && ld < l2a && l2a < l2b && l2b < lb &&
          lb < shp && shp < lstp && lstp < kmx && kmx < md && md < m40 && m40 < ma &&
          ma < crd && crd < tde && tde < mtx && mtx < nlk);
}

int main(void)
{
    printf("=== Lote 1A + 1C + 3A (v0.80 Route, Non-INIT, Reset op116, FX Pads op117, Signal Flow) ===\n");
    test_route_folw_and_kwasub();
    test_non_init_and_browser();
    test_op116_and_env_home();
    test_op113_and_op117();
    test_signal_flow_pages();
    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
