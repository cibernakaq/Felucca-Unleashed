/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host Unit Test Suite for v1.14 Native Standard MIDI File (SMF) Engine:
 *   1. 1-track Type 0 SMF parse/import (CC64 sustain -> ST_TIE, Running Status, GM -> Ocarina)
 *   2. Type 0 multi-channel split (Ch 0 Bass + Ch 9 Drums)
 *   3. 4-track Type 1 import (1:1 mapping + GM engine assignment + Drum lane grid)
 *   4. 7-track Type 1 Smart 4-Track Fold (Ch10->DRUM, Bass->T1, Lead->T2, <=4 poly clamp, Tie, Accent, Ratchet)
 *   5. Active Pattern Type 1 & Type 0 export + re-import round-trip (notes, ties, accents, ratchets, drums, BPM)
 *   6. Long Song (>512 steps) split into proj_slot[] + chain_config & Song Chain export/re-import round-trip
 *   7. FS1_KIND_MIDI (/data/midi/*.mid) save & load integration
 *   8. ED_CRV op 125 sub 0 / 1 / 2 7-bit packed SysEx chunk transfer + corruption/overflow guards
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
#define FELUCCA_VERSION "v1.14"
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

/* Native virtual fs1 store for testing FS1_KIND_MIDI */
#define FM1CORE_NATIVE_FS1 1
typedef struct {
    char path[64];
    uint8_t data[65536];
    uint32_t len;
    uint8_t used;
} mock_fs_file_t;
static mock_fs_file_t mock_fs[16];
static int32_t mock_fs_rc = 0;
static int32_t mock_fs_changed = 0;

int32_t fl_native_fs_request(int32_t op, const char *path, int32_t path_len,
                             int64_t offset, void *buf, int32_t len)
{
    char p[64];
    uint32_t cp = (path_len > 0 && path_len < 63) ? (uint32_t)path_len : 0u;
    if (path && cp) memcpy(p, path, cp);
    p[cp] = 0;
    if (op == 6) { /* MKDIR */
        mock_fs_rc = 0;
        return 1;
    }
    if (op == 2) { /* LIST */
        mock_fs_rc = 0;
        return 1;
    }
    if (op == 4) { /* WRITE */
        int slot = -1;
        for (int i = 0; i < 16; i++) {
            if (mock_fs[i].used && strcmp(mock_fs[i].path, p) == 0) { slot = i; break; }
            if (!mock_fs[i].used && slot < 0) slot = i;
        }
        if (slot < 0 || !buf || len < 0 || (uint32_t)len > sizeof(mock_fs[0].data)) {
            mock_fs_rc = -4;
            return 1;
        }
        if (offset < 0 || offset == 0) mock_fs[slot].len = 0u;
        uint32_t wr_off = offset < 0 ? 0u : (uint32_t)offset;
        if (wr_off + (uint32_t)len > sizeof(mock_fs[0].data)) {
            mock_fs_rc = -5;
            return 1;
        }
        memcpy(mock_fs[slot].data + wr_off, buf, (uint32_t)len);
        mock_fs[slot].len = wr_off + (uint32_t)len;
        strcpy(mock_fs[slot].path, p);
        mock_fs[slot].used = 1u;
        mock_fs_rc = len;
        return 1;
    }
    if (op == 3) { /* READ */
        for (int i = 0; i < 16; i++) {
            if (mock_fs[i].used && strcmp(mock_fs[i].path, p) == 0) {
                uint32_t rd_off = offset < 0 ? 0u : (uint32_t)offset;
                if (rd_off >= mock_fs[i].len) {
                    mock_fs_rc = 0;
                    return 1;
                }
                uint32_t avail = mock_fs[i].len - rd_off;
                uint32_t take = avail > (uint32_t)len ? (uint32_t)len : avail;
                memcpy(buf, mock_fs[i].data + rd_off, take);
                mock_fs_rc = (int32_t)take;
                return 1;
            }
        }
        mock_fs_rc = -2; /* ENOENT */
        return 1;
    }
    mock_fs_rc = -4;
    return 1;
}
int32_t fl_native_fs_poll(int32_t id) { (void)id; return mock_fs_rc; }
void fl_native_fs_cancel(int32_t id) { (void)id; }
int32_t fl_native_fs_changed(void) { return mock_fs_changed; }

#include "../firmware/src/gfx.c"
#include "../firmware/src/panel.c"
#include "../firmware/src/ui.c"
#include "../firmware/src/menu_items.c"
#include "../firmware/src/icons.c"

/* Stubs for ui_draw / ui_input / ui_graph symbols referenced by fs1_ul.c / editor.c / editor_crv.c */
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

static uint8_t host_wire[2048];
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
    memset(proj_slot, 0, sizeof proj_slot);
    memset(&ed_w, 0, sizeof ed_w);
    memset(&ui, 0, sizeof ui);
    memset(&favorites, 0, sizeof favorites);
    memset(&settings, 0, sizeof settings);
    settings_init();
    memset(&ul_ext, 0, sizeof ul_ext);
    memset(mock_fs, 0, sizeof mock_fs);
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (i = 0; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk_init_sound(&trk[i], i % 4u, 0u);
    }
    sk_reset_all_ext();
    so_r = so_w = 0u;
    host_wire_n = 0u;
    fs1_boot();
    for (i = 0; i < 64u && (fs1_busy() || fs1.sync_active || !fs1.ready); i++) fs1_poll_tick();
}

/* Helpers to build synthetic SMF Type 0 / Type 1 files in tests */
typedef struct {
    uint8_t  buf[32768];
    uint32_t pos;
    uint32_t trk_len_off;
    uint32_t trk_start;
    uint32_t last_tick;
} smf_builder_t;

static void sb_init(smf_builder_t *sb, uint16_t fmt, uint16_t ntrks, uint16_t ppqn)
{
    memset(sb, 0, sizeof *sb);
    sb->buf[0] = 'M'; sb->buf[1] = 'T'; sb->buf[2] = 'h'; sb->buf[3] = 'd';
    smf_wr_be32(sb->buf + 4, 6u);
    smf_wr_be16(sb->buf + 8, fmt);
    smf_wr_be16(sb->buf + 10, ntrks);
    smf_wr_be16(sb->buf + 12, ppqn);
    sb->pos = 14u;
}
static void sb_mtrk_begin(smf_builder_t *sb)
{
    sb->buf[sb->pos++] = 'M'; sb->buf[sb->pos++] = 'T';
    sb->buf[sb->pos++] = 'r'; sb->buf[sb->pos++] = 'k';
    sb->trk_len_off = sb->pos;
    sb->pos += 4u;
    sb->trk_start = sb->pos;
    sb->last_tick = 0u;
}
static void sb_delta(smf_builder_t *sb, uint32_t abs_tick)
{
    uint32_t d = abs_tick >= sb->last_tick ? (abs_tick - sb->last_tick) : 0u;
    sb->last_tick = abs_tick;
    sb->pos = smf_wr_vlq(sb->buf, sb->pos, sizeof sb->buf, d);
}
static void sb_tempo(smf_builder_t *sb, uint32_t tick, uint32_t bpm)
{
    uint32_t us = 60000000u / bpm;
    sb_delta(sb, tick);
    sb->buf[sb->pos++] = 0xFFu; sb->buf[sb->pos++] = 0x51u; sb->buf[sb->pos++] = 0x03u;
    sb->buf[sb->pos++] = (uint8_t)(us >> 16);
    sb->buf[sb->pos++] = (uint8_t)(us >> 8);
    sb->buf[sb->pos++] = (uint8_t)us;
}
static void sb_name(smf_builder_t *sb, uint32_t tick, const char *nm)
{
    uint32_t l = (uint32_t)strlen(nm);
    sb_delta(sb, tick);
    sb->buf[sb->pos++] = 0xFFu; sb->buf[sb->pos++] = 0x03u; sb->buf[sb->pos++] = (uint8_t)l;
    memcpy(sb->buf + sb->pos, nm, l);
    sb->pos += l;
}
static void sb_prog(smf_builder_t *sb, uint32_t tick, uint8_t ch, uint8_t prog)
{
    sb_delta(sb, tick);
    sb->buf[sb->pos++] = (uint8_t)(0xC0u | (ch & 15u));
    sb->buf[sb->pos++] = (uint8_t)(prog & 127u);
}
static void sb_note_on(smf_builder_t *sb, uint32_t tick, uint8_t ch, uint8_t note, uint8_t vel, int running)
{
    sb_delta(sb, tick);
    if (!running) sb->buf[sb->pos++] = (uint8_t)(0x90u | (ch & 15u));
    sb->buf[sb->pos++] = (uint8_t)(note & 127u);
    sb->buf[sb->pos++] = (uint8_t)(vel & 127u);
}
static void sb_note_off(smf_builder_t *sb, uint32_t tick, uint8_t ch, uint8_t note)
{
    sb_delta(sb, tick);
    sb->buf[sb->pos++] = (uint8_t)(0x80u | (ch & 15u));
    sb->buf[sb->pos++] = (uint8_t)(note & 127u);
    sb->buf[sb->pos++] = 0u;
}
static void sb_cc(smf_builder_t *sb, uint32_t tick, uint8_t ch, uint8_t cc, uint8_t val)
{
    sb_delta(sb, tick);
    sb->buf[sb->pos++] = (uint8_t)(0xB0u | (ch & 15u));
    sb->buf[sb->pos++] = (uint8_t)(cc & 127u);
    sb->buf[sb->pos++] = (uint8_t)(val & 127u);
}
static void sb_mtrk_end(smf_builder_t *sb)
{
    sb_delta(sb, sb->last_tick);
    sb->buf[sb->pos++] = 0xFFu; sb->buf[sb->pos++] = 0x2Fu; sb->buf[sb->pos++] = 0x00u;
    smf_wr_be32(sb->buf + sb->trk_len_off, sb->pos - sb->trk_start);
}

static void send_crv_sysex(const uint8_t *payload, uint32_t plen)
{
    uint8_t f[600];
    f[0] = ED_HDR0;
    f[1] = ED_HDR1;
    f[2] = ED_HDR2;
    f[3] = ED_CRV;
    memcpy(f + 4u, payload, plen);
    host_wire_n = 0u;
    so_r = so_w = 0u;
    ed_handle(f, 4u + plen);
    host_drain();
}

static void test_1_track_and_type0_split(void)
{
    printf("[1] Testing 1-track Type 0 SMF (CC64 sustain, running status, Ocarina) + Type 0 channel split...\n");
    reset_all();
    smf_builder_t sb;
    ul_smf_import_opts_t opts;
    ul_smf_info_t info;

    /* 1-track Type 0 with Running Status + CC64 Sustain extending note across step 0..2 */
    sb_init(&sb, 0u, 1u, 480u);
    sb_mtrk_begin(&sb);
    sb_tempo(&sb, 0u, 128u);
    sb_prog(&sb, 0u, 0u, 79u); /* GM 79 Ocarina -> PHYS 2 ALTO C OC (preset 26) */
    sb_cc(&sb, 0u, 0u, 64u, 127u); /* Sustain pedal down */
    sb_note_on(&sb, 0u, 0u, 72u, 120u, 0);   /* Step 0: C5 accented */
    sb_note_on(&sb, 120u, 0u, 72u, 0u, 1);   /* Running status note-off while CC64 down */
    sb_cc(&sb, 360u, 0u, 64u, 0u);           /* Sustain pedal up at step 3 -> 3 steps long! */
    sb_note_on(&sb, 480u, 0u, 76u, 90u, 0);  /* Step 4: E5 normal */
    sb_note_off(&sb, 600u, 0u, 76u);
    sb_mtrk_end(&sb);

    ul_smf_import_defaults(&opts);
    opts.target_trk = 0u;
    int rc = ul_smf_import(sb.buf, sb.pos, &opts, &info);
    check("1-trk Type 0 import rc==0", rc == 0);
    check("1-trk BPM == 128", info.bpm == 128u && song.g[G_BPM] == 128);
    check("1-trk GM 79 -> ENGI_PHYS2 preset 26", trk[0].eng_req == ENGI_PHYS2 && trk[0].preset == 26u);
    check("1-trk step 0 ST_NOTE C5 SF_ACCENT", trk[0].step[0].time == ST_NOTE && trk[0].step[0].note[0] == 72u && (trk[0].step[0].flags & SF_ACCENT));
    check("1-trk CC64 sustain created ST_TIE on steps 1 & 2", trk[0].step[1].time == ST_TIE && trk[0].step[2].time == ST_TIE);
    check("1-trk step 4 ST_NOTE E5", trk[0].step[4].time == ST_NOTE && trk[0].step[4].note[0] == 76u && !(trk[0].step[4].flags & SF_ACCENT));

    /* Type 0 multi-channel split: 1 MTrk with Ch 0 Bass + Ch 9 Drums */
    reset_all();
    sb_init(&sb, 0u, 1u, 480u);
    sb_mtrk_begin(&sb);
    sb_tempo(&sb, 0u, 140u);
    sb_prog(&sb, 0u, 0u, 38u); /* Synth Bass */
    sb_note_on(&sb, 0u, 0u, 36u, 100u, 0);
    sb_note_on(&sb, 0u, 9u, 36u, 120u, 0); /* Ch 10 Kick accented */
    sb_note_off(&sb, 120u, 0u, 36u);
    sb_note_off(&sb, 120u, 9u, 36u);
    sb_note_on(&sb, 480u, 9u, 38u, 96u, 0); /* Ch 10 Snare on step 4 */
    sb_note_off(&sb, 600u, 9u, 38u);
    sb_mtrk_end(&sb);

    ul_smf_import_defaults(&opts);
    rc = ul_smf_import(sb.buf, sb.pos, &opts, &info);
    check("Type 0 multi-ch split rc==0 & eff_tracks==2", rc == 0 && info.eff_tracks == 2u);
    check("Type 0 split T1 BSMONO + T2 DRUM", trk[0].eng_req == ENGI_BSMONO && trk[1].eng_req == ENGI_DRUM);
    check("Type 0 split T2 drum hit kick+snare", (trk[1].step[0].hit & 1u) && (trk[1].step[0].acc & 1u) && (trk[1].step[4].hit & 2u));
}

static void test_4_track_type1(void)
{
    printf("[2] Testing 4-track Type 1 import (1:1 mapping + GM engines + Drum grid)...\n");
    reset_all();
    smf_builder_t sb;
    ul_smf_import_opts_t opts;
    ul_smf_info_t info;

    sb_init(&sb, 1u, 5u, 480u);
    sb_mtrk_begin(&sb); sb_tempo(&sb, 0u, 115u); sb_mtrk_end(&sb);
    /* Trk 1: Bass */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Bass"); sb_prog(&sb, 0u, 0u, 33u);
    sb_note_on(&sb, 0u, 0u, 33u, 105u, 0); sb_note_off(&sb, 240u, 0u, 33u); sb_mtrk_end(&sb);
    /* Trk 2: EP */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Rhodes"); sb_prog(&sb, 0u, 1u, 4u);
    sb_note_on(&sb, 0u, 1u, 60u, 95u, 0); sb_note_on(&sb, 0u, 1u, 64u, 95u, 0);
    sb_note_off(&sb, 240u, 1u, 60u); sb_note_off(&sb, 240u, 1u, 64u); sb_mtrk_end(&sb);
    /* Trk 3: Lead */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Lead"); sb_prog(&sb, 0u, 2u, 80u);
    sb_note_on(&sb, 240u, 2u, 72u, 116u, 0); sb_note_off(&sb, 480u, 2u, 72u); sb_mtrk_end(&sb);
    /* Trk 4: Drums Ch 10 */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Drums");
    sb_note_on(&sb, 0u, 9u, 36u, 120u, 0); sb_note_on(&sb, 0u, 9u, 42u, 85u, 0);
    sb_note_on(&sb, 480u, 9u, 38u, 115u, 0); sb_note_on(&sb, 960u, 9u, 46u, 90u, 0);
    sb_note_off(&sb, 1000u, 9u, 36u); sb_note_off(&sb, 1000u, 9u, 42u);
    sb_note_off(&sb, 1000u, 9u, 38u); sb_note_off(&sb, 1000u, 9u, 46u); sb_mtrk_end(&sb);

    ul_smf_import_defaults(&opts);
    int rc = ul_smf_import(sb.buf, sb.pos, &opts, &info);
    check("4-trk Type 1 import rc==0 & eff==4", rc == 0 && info.eff_tracks == 4u && song.g[G_BPM] == 115);
    check("4-trk engines assigned cleanly", trk[0].eng_req == ENGI_BSMONO && trk[1].eng_req == ENGI_FRODHES && trk[2].eng_req == ENGI_VAPRO && trk[3].eng_req == ENGI_DRUM);
    check("4-trk T2 chord C4+E4 + ST_TIE", trk[1].step[0].n == 2u && trk[1].step[0].note[0] == 60u && trk[1].step[0].note[1] == 64u && trk[1].step[1].time == ST_TIE);
    check("4-trk T4 drum lanes hit/acc", (trk[3].step[0].hit == ((1u << 0) | (1u << 3))) && (trk[3].step[0].acc == (1u << 0)) && (trk[3].step[4].hit & (1u << 1)) && (trk[3].step[8].hit & (1u << 4)));
}

static void test_7_track_smart_fold(void)
{
    printf("[3] Testing 7-track Type 1 Smart 4-Track Fold (>4 poly clamp, Drum merge, Tie, Accent, Ratchet)...\n");
    reset_all();
    smf_builder_t sb;
    ul_smf_import_opts_t opts;
    ul_smf_info_t info;

    sb_init(&sb, 1u, 8u, 480u);
    sb_mtrk_begin(&sb); sb_tempo(&sb, 0u, 130u); sb_mtrk_end(&sb);
    /* Trk 1: Drum Kit A (Kick+Snare) */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Kit A");
    sb_note_on(&sb, 0u, 9u, 36u, 120u, 0); sb_note_off(&sb, 60u, 9u, 36u);
    sb_note_on(&sb, 480u, 9u, 38u, 118u, 0); sb_note_off(&sb, 540u, 9u, 38u);
    sb_mtrk_end(&sb);
    /* Trk 2: Drum Kit B (Hat ratchet x3 inside step 2 = tick 240..359) */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Perc B");
    sb_note_on(&sb, 240u, 9u, 42u, 90u, 0); sb_note_off(&sb, 270u, 9u, 42u);
    sb_note_on(&sb, 280u, 9u, 42u, 90u, 0); sb_note_off(&sb, 310u, 9u, 42u);
    sb_note_on(&sb, 320u, 9u, 42u, 90u, 0); sb_note_off(&sb, 350u, 9u, 42u);
    sb_mtrk_end(&sb);
    /* Trk 3: Bass (GM 38) -> T1 */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Sub Bass"); sb_prog(&sb, 0u, 0u, 38u);
    sb_note_on(&sb, 0u, 0u, 36u, 115u, 0); sb_note_off(&sb, 240u, 0u, 36u);
    sb_mtrk_end(&sb);
    /* Trk 4: Ocarina Lead (GM 79, high pitch) -> T2 */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Ocarina Lead"); sb_prog(&sb, 0u, 1u, 79u);
    sb_note_on(&sb, 0u, 1u, 84u, 114u, 0); sb_note_off(&sb, 360u, 1u, 84u);
    /* Also 3-hit ratchet on step 4 (tick 480, 520, 560) */
    sb_note_on(&sb, 480u, 1u, 88u, 100u, 0); sb_note_off(&sb, 510u, 1u, 88u);
    sb_note_on(&sb, 520u, 1u, 88u, 100u, 0); sb_note_off(&sb, 550u, 1u, 88u);
    sb_note_on(&sb, 560u, 1u, 88u, 100u, 0); sb_note_off(&sb, 590u, 1u, 88u);
    sb_mtrk_end(&sb);
    /* Trk 5: Piano Chords (3 notes at step 0: 48, 60, 64) -> T3 */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Piano"); sb_prog(&sb, 0u, 2u, 0u);
    sb_note_on(&sb, 0u, 2u, 48u, 110u, 0); sb_note_on(&sb, 0u, 2u, 60u, 90u, 0); sb_note_on(&sb, 0u, 2u, 64u, 85u, 0);
    sb_note_off(&sb, 240u, 2u, 48u); sb_note_off(&sb, 240u, 2u, 60u); sb_note_off(&sb, 240u, 2u, 64u);
    sb_mtrk_end(&sb);
    /* Trk 6: Strings (3 notes at step 0: 67, 71, 79) -> folds into T3 (>4 notes -> clamped to 4 keeping 48 + 79!) */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Strings"); sb_prog(&sb, 0u, 3u, 48u);
    sb_note_on(&sb, 0u, 3u, 67u, 105u, 0); sb_note_on(&sb, 0u, 3u, 71u, 60u, 0); sb_note_on(&sb, 0u, 3u, 79u, 112u, 0);
    sb_note_off(&sb, 240u, 3u, 67u); sb_note_off(&sb, 240u, 3u, 71u); sb_note_off(&sb, 240u, 3u, 79u);
    sb_mtrk_end(&sb);
    /* Trk 7: Pad (2 notes at step 0: 55, 74) -> folds into T3 */
    sb_mtrk_begin(&sb); sb_name(&sb, 0u, "Pad"); sb_prog(&sb, 0u, 4u, 89u);
    sb_note_on(&sb, 0u, 4u, 55u, 70u, 0); sb_note_on(&sb, 0u, 4u, 74u, 75u, 0);
    sb_note_off(&sb, 240u, 4u, 55u); sb_note_off(&sb, 240u, 4u, 74u);
    sb_mtrk_end(&sb);

    ul_smf_import_defaults(&opts);
    int rc = ul_smf_import(sb.buf, sb.pos, &opts, &info);
    check("7-trk import rc==0 & eff_tracks==7", rc == 0 && info.eff_tracks == 7u && info.bpm == 130u);
    check("7-trk Bass->T1, Lead->T2, Poly->T3, Drums->T4",
          info.trk_role[0] == UL_SMF_ROLE_BASS && info.trk_role[1] == UL_SMF_ROLE_LEAD &&
          info.trk_role[2] == UL_SMF_ROLE_CHORD && info.trk_role[3] == UL_SMF_ROLE_DRUM);
    check("7-trk T2 Ocarina engine + ST_TIE + RATCH x3",
          trk[1].eng_req == ENGI_PHYS2 && trk[1].preset == 26u &&
          trk[1].step[1].time == ST_TIE && trk[1].step[2].time == ST_TIE &&
          step_ratchet(&trk[1].step[4]) == 3u);
    check("7-trk T3 poly clamped to 4 keeping bass 48 & top 79",
          trk[2].step[0].n == 4u && trk[2].step[0].note[0] == 48u && trk[2].step[0].note[3] == 79u);
    check("7-trk T4 merged drums (kick, hat ratch x3, snare)",
          (trk[3].step[0].hit & 1u) && (trk[3].step[2].hit & (1u << 3)) &&
          step_ratchet(&trk[3].step[2]) == 3u && (trk[3].step[4].hit & 2u));
}

static void test_export_and_roundtrip(void)
{
    printf("[4] Testing Active Pattern SMF Type 1 & Type 0 export + re-import round-trip...\n");
    reset_all();
    static uint8_t exp_buf[32768];
    ul_smf_export_opts_t eopts;
    ul_smf_export_info_t einfo;
    ul_smf_import_opts_t iopts;
    ul_smf_info_t iinfo;

    song.g[G_BPM] = 136;
    trk_init_sound(&trk[0], ENGI_FRODHES, 0u);
    trk_init_sound(&trk[3], ENGI_DRUM, 0u);
    trk[0].p[P_SLEN] = 16;
    trk[3].p[P_SLEN] = 16;

    /* T1: chord at step 0 tied across step 1..2 with accent, ratchet x3 at step 4 */
    trk[0].step[0].time = ST_NOTE; trk[0].step[0].n = 2; trk[0].step[0].note[0] = 60; trk[0].step[0].note[1] = 67;
    trk[0].step[0].flags = SF_ACCENT; step_set_vel(&trk[0].step[0], 118u);
    trk[0].step[1].time = ST_TIE;
    trk[0].step[2].time = ST_TIE;
    trk[0].step[4].time = ST_NOTE; trk[0].step[4].n = 1; trk[0].step[4].note[0] = 72;
    step_set_vel(&trk[0].step[4], 96u); step_set_ratchet(&trk[0].step[4], 3u);

    /* T4: Drum grid kick+clap at step 0, snare at step 4 */
    trk[3].step[0].time = ST_NOTE; trk[3].step[0].hit = (1u << 0) | (1u << 2); trk[3].step[0].acc = (1u << 0);
    step_set_vel(&trk[3].step[0], 96u);
    trk[3].step[4].time = ST_NOTE; trk[3].step[4].hit = (1u << 1);
    step_set_vel(&trk[3].step[4], 100u);

    ul_smf_export_defaults(&eopts);
    uint32_t bytes = ul_smf_export(exp_buf, sizeof exp_buf, &eopts, &einfo);
    check("Export Type 1 succeeded (5 MTrks, BPM=136)", bytes > 32u && einfo.mtrk_count == 5u && einfo.bpm == 136u);

    /* Wipe and re-import */
    reset_all();
    ul_smf_import_defaults(&iopts);
    iopts.strat = UL_SMF_STRAT_EXACT4;
    int rc = ul_smf_import(exp_buf, bytes, &iopts, &iinfo);
    check("Round-trip Type 1 import ok & BPM=136", rc == 0 && song.g[G_BPM] == 136);
    check("Round-trip T1 step 0 chord + accent + tie",
          trk[0].step[0].n == 2u && trk[0].step[0].note[0] == 60u && trk[0].step[0].note[1] == 67u &&
          (trk[0].step[0].flags & SF_ACCENT) && trk[0].step[1].time == ST_TIE && trk[0].step[2].time == ST_TIE);
    check("Round-trip T1 step 4 ratchet x3",
          trk[0].step[4].time == ST_NOTE && trk[0].step[4].note[0] == 72u && step_ratchet(&trk[0].step[4]) == 3u);
    check("Round-trip T4 drum hits & accents",
          trk[3].eng_req == ENGI_DRUM &&
          (trk[3].step[0].hit == ((1u << 0) | (1u << 2))) && (trk[3].step[0].acc & 1u) &&
          (trk[3].step[4].hit & 2u));

    /* Export Type 0 and re-import */
    eopts.format = 0u;
    bytes = ul_smf_export(exp_buf, sizeof exp_buf, &eopts, &einfo);
    check("Export Type 0 succeeded (1 MTrk)", bytes > 32u && einfo.mtrk_count == 1u);
    reset_all();
    ul_smf_import_defaults(&iopts);
    rc = ul_smf_import(exp_buf, bytes, &iopts, &iinfo);
    check("Round-trip Type 0 import split ok", rc == 0 && iinfo.eff_tracks == 2u && song.g[G_BPM] == 136);
}

static void test_long_song_and_chain(void)
{
    printf("[5] Testing Long Song (>512 steps) split into proj_slot[]/chain_config & Song Chain export...\n");
    reset_all();
    smf_builder_t sb;
    ul_smf_import_opts_t iopts;
    ul_smf_info_t iinfo;
    static uint8_t exp_buf[32768];
    ul_smf_export_opts_t eopts;
    ul_smf_export_info_t einfo;

    sb_init(&sb, 1u, 2u, 480u);
    sb_mtrk_begin(&sb); sb_tempo(&sb, 0u, 120u); sb_mtrk_end(&sb);
    sb_mtrk_begin(&sb);
    sb_prog(&sb, 0u, 0u, 80u);
    sb_note_on(&sb, 0u, 0u, 60u, 100u, 0);
    sb_note_off(&sb, 120u, 0u, 60u);
    /* Step 540 (inside 2nd 512-step slot, step 28 of slot 1): tick = 540 * 120 = 64800 */
    sb_note_on(&sb, 540u * 120u, 0u, 72u, 115u, 0);
    sb_note_off(&sb, 540u * 120u + 120u, 0u, 72u);
    sb_mtrk_end(&sb);

    ul_smf_import_defaults(&iopts);
    iopts.target_trk = 0u;
    iopts.split_long = 1u;
    int rc = ul_smf_import(sb.buf, sb.pos, &iopts, &iinfo);
    check("Long song split rc==0 & chain_sections==2", rc == 0 && iinfo.chain_sections == 2u && chain_config.count == 2u);
    check("Long song slot 0 & slot 1 imported into proj_slot",
          proj_import(&proj_scratch, &proj_slot[1], (int)proj_store_bytes(&proj_slot[1])) &&
          proj_scratch.t[0].step[28].time == ST_NOTE && proj_scratch.t[0].step[28].note[0] == 72u);

    /* Export full Song Chain */
    ul_smf_export_defaults(&eopts);
    eopts.scope = 1u;
    eopts.format = 1u;
    uint32_t bytes = ul_smf_export(exp_buf, sizeof exp_buf, &eopts, &einfo);
    check("Song Chain export > 512 steps", bytes > 32u && einfo.total_steps > 512u);

    /* Re-import exported Song Chain and verify section 2 note survives */
    reset_all();
    rc = ul_smf_import(exp_buf, bytes, &iopts, &iinfo);
    check("Song Chain re-import preserves 2 sections & step 28 note 72",
          rc == 0 && iinfo.chain_sections == 2u &&
          proj_import(&proj_scratch, &proj_slot[1], (int)proj_store_bytes(&proj_slot[1])) &&
          proj_scratch.t[0].step[28].note[0] == 72u);
}

static void test_fs1_and_op125(void)
{
    printf("[6] Testing FS1_KIND_MIDI save/load & ED_CRV op 125 SysEx sub 0/1/2 + guards...\n");
    reset_all();

    check("FS1_KIND_N == 10 & FS1_KIND_MIDI == 9", FS1_KIND_N == 10u && FS1_KIND_MIDI == 9u);
    check("FS1_DIRS[MIDI] == /data/midi & ext == .mid",
          strcmp(FS1_DIRS[FS1_KIND_MIDI], "/data/midi") == 0 && strcmp(FS1_EXTS[FS1_KIND_MIDI], ".mid") == 0);

    song.g[G_BPM] = 142;
    trk[0].p[P_SLEN] = 16;
    trk[0].step[0].time = ST_NOTE; trk[0].step[0].n = 1; trk[0].step[0].note[0] = 64u;
    step_set_vel(&trk[0].step[0], 116u); trk[0].step[0].flags = SF_ACCENT;

    /* FS1 SAVE */
    int wr_rc = fs1_save_named(FS1_KIND_MIDI, "TESTSAVE");
    for (int i = 0; i < 16 && fs1_busy(); i++) fs1_poll_tick();
    check("FS1_KIND_MIDI save succeeded", wr_rc > 0 && mock_fs[0].used && strcmp(mock_fs[0].path, "/data/midi/TESTSAVE.mid") == 0);

    /* Wipe and FS1 LOAD */
    song.g[G_BPM] = 100;
    trk[0].step[0].time = ST_REST; trk[0].step[0].n = 0;
    int rd_rc = fs1_start_read(FS1_KIND_MIDI, "TESTSAVE.mid", fs1_on_read_done);
    for (int i = 0; i < 8; i++) fs1_poll_tick();
    check("FS1_KIND_MIDI load restored BPM & note",
          rd_rc > 0 && song.g[G_BPM] == 142 && trk[0].step[0].time == ST_NOTE && trk[0].step[0].note[0] == 64u);

    /* ED_CRV op 125 sub 1: Export to tx_buf */
    uint8_t s1[5] = {125u, 1u, 0u, 1u, 0u};
    send_crv_sysex(s1, sizeof s1);
    check("op 125 sub 1 reply header valid",
          host_wire_n >= 21u && host_wire[0] == 0xF0u && host_wire[4] == ED_CRV &&
          host_wire[5] == 125u && host_wire[6] == 1u && host_wire[7] == 1u);
    uint32_t tx_bytes = ((uint32_t)host_wire[8] << 14) | ((uint32_t)host_wire[9] << 7) | (uint32_t)host_wire[10];
    uint32_t tx_crc = 0u;
    for (uint32_t k = 0u; k < 5u; k++) tx_crc |= (uint32_t)host_wire[16u + k] << (k * 7u);
    check("op 125 sub 1 tx_bytes > 0 & CRC matches", tx_bytes == ul_smf_tx_len && tx_crc == ul_smf_tx_crc);

    /* Read chunks via op 125 sub 2 dir=0 and unpack into local buffer */
    uint8_t downloaded[4096];
    uint32_t dl_off = 0u;
    while (dl_off < tx_bytes && dl_off < sizeof downloaded) {
        uint8_t req[8] = {
            125u, 2u, 0u,
            (uint8_t)((dl_off >> 14) & 0x7Fu), (uint8_t)((dl_off >> 7) & 0x7Fu), (uint8_t)(dl_off & 0x7Fu),
            128u & 0x7Fu, (128u >> 7) & 0x7Fu
        };
        send_crv_sysex(req, sizeof req);
        if (host_wire_n < 16u || host_wire[8] != 0u) break;
        uint32_t actual = (uint32_t)host_wire[12] | ((uint32_t)host_wire[13] << 7);
        uint32_t packed_len = host_wire_n - 15u; /* strip 14-byte header + trailing F7 */
        uint32_t got = ed_unpack7(host_wire + 14u, packed_len, downloaded + dl_off, actual);
        if (got != actual || actual == 0u) break;
        dl_off += got;
    }
    check("op 125 sub 2 dir=0 downloaded exact SMF bytes & CRC",
          dl_off == tx_bytes && smf_crc32(downloaded, dl_off) == tx_crc);

    /* Reset rx_buf via sub 0 src_mode=2, upload via sub 2 dir=1, apply via sub 0 */
    uint8_t rst[3] = {125u, 0u, 2u};
    send_crv_sysex(rst, sizeof rst);
    check("op 125 sub 0 reset_rx ok", host_wire_n >= 8u && host_wire[7] == 0u);

    uint32_t up_off = 0u, seq = 0u;
    int up_ok = 1;
    while (up_off < dl_off) {
        uint32_t rlen = dl_off - up_off;
        if (rlen > 128u) rlen = 128u;
        uint8_t pkt[300];
        uint32_t pn = 0u, pos = 0u;
        pkt[pn++] = 125u; pkt[pn++] = 2u; pkt[pn++] = 1u;
        pkt[pn++] = (uint8_t)(seq & 0x7Fu); pkt[pn++] = (uint8_t)((seq >> 7) & 0x7Fu);
        pkt[pn++] = (uint8_t)(rlen & 0x7Fu); pkt[pn++] = (uint8_t)((rlen >> 7) & 0x7Fu);
        while (pos < rlen) {
            uint32_t grp = (rlen - pos) > 7u ? 7u : (rlen - pos);
            uint8_t mask = 0u;
            for (uint32_t j = 0u; j < grp; j++)
                mask |= (uint8_t)((downloaded[up_off + pos + j] >> 7) << j);
            pkt[pn++] = mask;
            for (uint32_t j = 0u; j < grp; j++)
                pkt[pn++] = (uint8_t)(downloaded[up_off + pos + j] & 0x7Fu);
            pos += grp;
        }
        send_crv_sysex(pkt, pn);
        if (host_wire_n < 10u || host_wire[8] != 0u) { up_ok = 0; break; }
        up_off += rlen;
        seq++;
    }
    check("op 125 sub 2 dir=1 uploaded exact rx_len", up_ok && ul_smf_rx_len == tx_bytes);

    /* Wipe song & steps, then apply uploaded rx_buf via op 125 sub 0 */
    song.g[G_BPM] = 90;
    trk[0].step[0].time = ST_REST; trk[0].step[0].n = 0;
    uint8_t imp[9] = {125u, 0u, 0u, 1u, 1u, 2u, 1u, 127u, 1u};
    send_crv_sysex(imp, sizeof imp);
    check("op 125 sub 0 apply rx_buf ok & restored BPM 142",
          host_wire_n >= 16u && host_wire[7] == 0u && song.g[G_BPM] == 142 && trk[0].step[0].note[0] == 64u);

    /* Corruption & Overflow Guards */
    static const uint8_t bad_hdr[16] = {'B','A','D','!', 0,0,0,6, 0,0, 0,1, 1,0xE0, 0,0};
    check("Guard: bad MThd rejected", ul_smf_import(bad_hdr, sizeof bad_hdr, 0, 0) < 0);

    static const uint8_t ovf_hdr[16] = {'M','T','h','d', 0xFF,0xFF,0xFF,0xFC, 0,0, 0,1, 1,0xE0, 0,0};
    check("Guard: hdr_len 0xFFFFFFFC integer overflow rejected", ul_smf_import(ovf_hdr, sizeof ovf_hdr, 0, 0) < 0);

    static const uint8_t bad_vlq[26] = {
        'M','T','h','d', 0,0,0,6, 0,0, 0,1, 1,0xE0,
        'M','T','r','k', 0,0,0,4, 0x80,0x80,0x80,0x80
    };
    ul_smf_info_t bad_info;
    check("Guard: >4-byte malformed VLQ handled safely", ul_smf_import(bad_vlq, sizeof bad_vlq, 0, &bad_info) == 0 && bad_info.total_steps == 0u);

    /* Out-of-order seq in op 125 sub 2 dir=1 */
    uint8_t bad_seq[9] = {125u, 2u, 1u, 99u, 0u, 1u, 0u, 0u, 42u};
    send_crv_sysex(bad_seq, sizeof bad_seq);
    check("Guard: op 125 sub 2 dir=1 bad seq rejected", host_wire_n >= 10u && host_wire[8] == 1u);

    /* Out-of-range offset in op 125 sub 2 dir=0 */
    uint8_t bad_off[8] = {125u, 2u, 0u, 127u, 127u, 127u, 64u, 0u};
    send_crv_sysex(bad_off, sizeof bad_off);
    check("Guard: op 125 sub 2 dir=0 out-of-range offset rejected", host_wire_n >= 10u && host_wire[8] == 1u);
}

int main(void)
{
    printf("=== Felucca Unleashed v1.14 Native SMF Engine & Bridge Test Suite ===\n");
    test_1_track_and_type0_split();
    test_4_track_type1();
    test_7_track_smart_fold();
    test_export_and_roundtrip();
    test_long_song_and_chain();
    test_fs1_and_op125();
    printf("\n=== SMF Suite Summary: %d passed, %d failed ===\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
