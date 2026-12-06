/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host Full-Stack Verification for Wave 3A / v1.00 Serum 2 DSP Core:
 *   1. #63 USER DSP (core.h, engines.c, category.c, params.c, ui.c, fx.c)
 *      + 16 presets + 8 DSP topologies + INIT/edit audio audit (0 NaN, 0 clip)
 *   2. VITALIS Dual-Warp & Cubic state (`ul_vitalis_dual`, ED_CRV op 119)
 *   3. LFO Chaos (8: LORENZ, 9: ROSSLER) & PATH 2D (10: PATH2D) + Super-Matrix
 *      sources (`SM_SRC_PATHX`, `SM_SRC_PATHY`, `SM_SRC_CHAOS`) + ED_CRV op 120
 *   4. DRAW FLT 16-Band Peaking EQ (`ul_draw_flt_process` in voice.c) + ED_CRV op 121
 *   5. Insert FX: `IT_CONVL` (8 FIR IRs), `IT_MBSPLT` (LR4 + M/S across INS 1->2/3),
 *      `IT_NNTUBE` (2-layer tanh MLP), `IT_USER` (bridge) + ED_CRV op 122
 *   6. SCENE MATRIX 4x4 + #63 USER DSP ED_CRV ops 123 & 124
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

/* Also verify ul_help.c compiles cleanly with ENGI_USERDSP! */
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

static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi)
{
    int32_t warm[2 * CTL];
    set_engine_of(t, e);
    apply_preset_to(t, pi);
    t->engine = t->eng_req;
    mix_block(warm, CTL);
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
        trk[i].p[P_LEVEL] = (i == 0u) ? 100 : 0;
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

static void send_crv(const uint8_t *payload, uint32_t plen)
{
    uint32_t i;
    host_wire_n = 0u;
    memset(host_wire, 0, sizeof(host_wire));
    ota_frame_done();
    sysex_byte(0xF0u);
    sysex_byte(ED_HDR0);
    sysex_byte(ED_HDR1);
    sysex_byte(ED_HDR2);
    sysex_byte(ED_CRV);
    for (i = 0u; i < plen; i++)
        sysex_byte(payload[i] & 0x7Fu);
    sysex_byte(0xF7u);
    ed_service();
    host_drain();
}

static void audit_mix_block(uint32_t ti, uint32_t blocks, float *out_rms, float *out_peak, int *out_nan, int *out_clip)
{
    int32_t lr[2 * CTL];
    uint32_t b, i;
    double sum_sq = 0.0;
    float pk = 0.0f;
    int nan_c = 0, clp_c = 0;
    (void)ti;
    for (b = 0u; b < blocks; b++) {
        mix_block(lr, CTL);
        for (i = 0u; i < 2u * CTL; i++) {
            float s = (float)lr[i] / 32768.0f;
            int32_t ab = lr[i] < 0 ? -lr[i] : lr[i];
            if (isnan(s) || isinf(s)) nan_c++;
            if (ab > 32767) clp_c++;
            if (fabsf(s) > pk) pk = fabsf(s);
            sum_sq += (double)s * (double)s;
        }
    }
    *out_rms  = (float)sqrt(sum_sq / (double)(blocks * 2u * CTL));
    *out_peak = pk;
    *out_nan  = nan_c;
    *out_clip = clp_c;
}

int main(void)
{
    printf("=== Wave 3A / v1.00 Serum 2 DSP & Protocol Test Suite ===\n");

    /* 1. Metadata & Engine #63 USER DSP */
    reset_all();
    check("NENGINES == 64", NENGINES == 64);
    check("ENGI_USERDSP == 63", ENGI_USERDSP == 63u);
    check("N_ENGNAME[63] == USER DSP", strcmp(N_ENGNAME[ENGI_USERDSP], "USER DSP") == 0);
    check("ENG_USERDSP presets == 16", ENG_USERDSP.npresets == 16u);
    check("ENG_USERDSP preset[0] not INIT", strcmp(ENG_USERDSP.presets[0].name, "INIT") != 0);
    check("SMP/VX family includes USER DSP", ul_efam_of_eng(ENGI_USERDSP) == UL_EFAM_SMP);
    check("ENG_USERDSP mem <= ENG_MEM_PART", ENG_USERDSP.mem <= ENG_MEM_PART);

    {
        uint32_t pi, ok_p = 0u;
        for (pi = 0u; pi < ENG_USERDSP.npresets; pi++) {
            float rms = 0.0f, pk = 0.0f;
            int nans = 0, clips = 0;
            reset_all();
            trk_init_sound(&trk[0], ENGI_USERDSP, pi);
            trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
            trk_note_on(&trk[0], 60u, 110u);
            audit_mix_block(0u, 80u, &rms, &pk, &nans, &clips);
            if (rms > 0.01f && pk < 0.99f && nans == 0 && clips == 0)
                ok_p++;
        }
        printf("  USER DSP 16 presets: %u/16 clean\n", ok_p);
        check("USER DSP all 16 presets audible & clean", ok_p == 16u);
    }

    /* 2. VITALIS Dual-Warp Op 119 */
    reset_all();
    {
        uint8_t set119[] = { 119u, 1u, 1u, 12u, 75u, 1u, 1u };
        uint8_t get119[] = { 119u, 0u, 1u };
        send_crv(set119, sizeof(set119));
        check("op119 set reply rc==0", host_wire_n >= 13u && host_wire[4] == ED_CRV && host_wire[5] == 119u && host_wire[12] == 0u);
        check("ul_vitalis_dual[1] stored", ul_vitalis_dual[1].warp_b_mode == 12u && ul_vitalis_dual[1].warp_b_amt == 75u &&
                                           ul_vitalis_dual[1].smooth_cubic == 1u && ul_vitalis_dual[1].chain_order == 1u);
        send_crv(get119, sizeof(get119));
        check("op119 get roundtrip", host_wire[5] == 119u && host_wire[6] == 0u && host_wire[8] == 12u && host_wire[9] == 75u);
    }

    /* 3. LFO Chaos (LORENZ / ROSSLER) & PATH 2D + Super-Matrix + Op 120 */
    reset_all();
    check("N_LWAVE[8]==LORENZ", strcmp(N_LWAVE[8], "LORENZ") == 0);
    check("N_LWAVE[9]==ROSSLER", strcmp(N_LWAVE[9], "ROSSLER") == 0);
    check("N_LWAVE[10]==PATH2D", strcmp(N_LWAVE[10], "PATH2D") == 0);
    {
        uint8_t set_pre[] = { 120u, 2u, 0u, 0u, 1u }; /* Lissajous */
        uint8_t set_nod[] = { 120u, 1u, 0u, 0u, 3u, 88u, 14u };
        uint8_t set_rt[]  = { 120u, 3u, 0u, 0u, 96u };
        uint8_t get120[]  = { 120u, 0u, 0u, 0u };
        send_crv(set_pre, sizeof(set_pre));
        check("op120 set_preset rc==0", host_wire[5] == 120u && host_wire[10] == 0u);
        send_crv(set_nod, sizeof(set_nod));
        check("op120 set_node stored", ul_lfo_v100[0][0].x[3] == 88u && ul_lfo_v100[0][0].y[3] == 14u);
        send_crv(set_rt, sizeof(set_rt));
        check("op120 set_rate stored", ul_lfo_v100[0][0].rate == 96u);
        send_crv(get120, sizeof(get120));
        check("op120 get returns 16x XY nodes", host_wire_n >= 5u + 9u + 32u + 1u);

        /* Step Lorenz, Rossler, Path2D through voice.c */
        trk[0].p[P_LRATE] = 80;
        trk[0].p[P_LWAVE] = 8; /* LORENZ */
        int32_t lor_min = 32767, lor_max = -32767;
        for (int s = 0; s < 120; s++) {
            track_lfo_tick(&trk[0]);
            if (trk[0].lfo_val < lor_min) lor_min = trk[0].lfo_val;
            if (trk[0].lfo_val > lor_max) lor_max = trk[0].lfo_val;
        }
        check("LFO 8 LORENZ bounded & dynamic", lor_max > lor_min && lor_min >= -32767 && lor_max <= 32767);

        trk[0].p[P_LWAVE] = 9; /* ROSSLER */
        int32_t ros_min = 32767, ros_max = -32767;
        for (int s = 0; s < 120; s++) {
            track_lfo_tick(&trk[0]);
            if (trk[0].lfo_val < ros_min) ros_min = trk[0].lfo_val;
            if (trk[0].lfo_val > ros_max) ros_max = trk[0].lfo_val;
        }
        check("LFO 9 ROSSLER bounded & dynamic", ros_max > ros_min && ros_min >= -32767 && ros_max <= 32767);

        trk[0].p[P_LWAVE] = 10; /* PATH2D */
        int32_t p_min = 32767, p_max = -32767;
        for (int s = 0; s < 120; s++) {
            track_lfo_tick(&trk[0]);
            if (trk[0].lfo_val < p_min) p_min = trk[0].lfo_val;
            if (trk[0].lfo_val > p_max) p_max = trk[0].lfo_val;
        }
        check("LFO 10 PATH2D bounded & dynamic", p_max > p_min && p_min >= -32767 && p_max <= 32767);

        /* Super-Matrix sources SM_SRC_PATHX/PATHY/CHAOS */
        check("SM_SRC_PATHX live", sm_read_block_src(&trk[0], 0u, SM_SRC_PATHX) == ul_lfo_v100_get_pathx(0u));
        check("SM_SRC_PATHY live", sm_read_block_src(&trk[0], 0u, SM_SRC_PATHY) == ul_lfo_v100_get_pathy(0u));
        check("SM_SRC_CHAOS live", sm_read_block_src(&trk[0], 0u, SM_SRC_CHAOS) == ul_lfo_v100_get_chaos(0u));
    }

    /* 4. DRAW FLT 16-Band EQ + Op 121 */
    reset_all();
    {
        float rms_off = 0.0f, pk_off = 0.0f, rms_on = 0.0f, pk_on = 0.0f;
        int nans = 0, clips = 0;
        trk_init_sound(&trk[0], ENGI_USERDSP, 2u);
        trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
        trk_note_on(&trk[0], 48u, 100u);
        audit_mix_block(0u, 30u, &rms_off, &pk_off, &nans, &clips);

        /* Reset & enable DRAW FLT with strong cuts across bands 4..12 */
        reset_all();
        trk_init_sound(&trk[0], ENGI_USERDSP, 2u);
        trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
        uint8_t eq_on[] = { 121u, 3u, 0u, 1u };
        send_crv(eq_on, sizeof(eq_on));
        check("op121 toggle_on==1", ul_draw_flt[0].on == 1u);
        for (uint8_t b = 4u; b <= 12u; b++) {
            uint8_t sb[] = { 121u, 1u, 0u, b, 5u, 60u }; /* deep cut */
            send_crv(sb, sizeof(sb));
        }
        trk_note_on(&trk[0], 48u, 100u);
        audit_mix_block(0u, 30u, &rms_on, &pk_on, &nans, &clips);
        printf("  DRAW FLT cut test: rms_flat=%.4f -> rms_cut=%.4f (nan=%d clip=%d)\n", rms_off, rms_on, nans, clips);
        check("DRAW FLT attenuates energy cleanly", rms_on < rms_off * 0.92f && nans == 0 && clips == 0);
    }

    /* 5. Insert FX: CONVL, MB-SPLT, NN-TUBE, USER + Op 122 */
    reset_all();
    check("N_ITYPE[IT_CONVL]==CONVL", strcmp(N_ITYPE[IT_CONVL], "CONVL") == 0);
    check("N_ITYPE[IT_MBSPLT]==MBSPLT", strcmp(N_ITYPE[IT_MBSPLT], "MBSPLT") == 0);
    check("N_ITYPE[IT_NNTUBE]==NNTUBE", strcmp(N_ITYPE[IT_NNTUBE], "NNTUBE") == 0);
    check("N_ITYPE[IT_USER]==USER", strcmp(N_ITYPE[IT_USER], "USER") == 0);
    {
        uint8_t set122[] = { 122u, 1u, 0u, 1u, 72u, 1u, 4u, 45u, 1u, 80u, 60u };
        send_crv(set122, sizeof(set122));
        check("op122 set stored", ul_ins_v100[0].splt_mode == 1u && ul_ins_v100[0].convl_ir == 4u && ul_ins_v100[0].nn_model == 1u);

        /* Test CONVL across all 8 IRs */
        for (uint32_t ir = 0u; ir < 8u; ir++) {
            float rms = 0.0f, pk = 0.0f;
            int nans = 0, clips = 0;
            reset_all();
            trk_init_sound(&trk[0], ENGI_USERDSP, 0u);
            trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
            trk[0].p[P_ITYPE] = IT_CONVL;
            trk[0].p[P_IA] = (int16_t)(ir * 16u + 8u);
            trk[0].p[P_IB] = 48;
            trk[0].p[P_IC] = 112;
            trk[0].p[P_IMIX] = 127;
            trk_note_on(&trk[0], 60u, 110u);
            audit_mix_block(0u, 24u, &rms, &pk, &nans, &clips);
            check("IT_CONVL IR clean & audible", rms > 0.01f && pk < 0.99f && nans == 0 && clips == 0);
        }

        /* Test MB-SPLT routing across INSERT 1 -> 2/3 (both lo_byp=1 and lo_byp=0, M/S mode) */
        for (int lobyp = 0; lobyp <= 1; lobyp++) {
            float rms = 0.0f, pk = 0.0f;
            int nans = 0, clips = 0;
            reset_all();
            trk_init_sound(&trk[0], ENGI_USERDSP, 2u);
            trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
            trk[0].p[P_ITYPE] = IT_MBSPLT;
            trk[0].p[P_IA] = 64; /* Mode 1: M/S */
            trk[0].p[P_IB] = 64; /* ~750 Hz crossover */
            trk[0].p[P_IC] = lobyp ? 127 : 0;
            trk[0].p[P_IMIX] = 127;
            ul_ext.ins2[0].type = IT_NNTUBE;
            ul_ext.ins2[0].a = 0; ul_ext.ins2[0].b = 90; ul_ext.ins2[0].c = 64; ul_ext.ins2[0].mix = 127;
            ul_ins3[0].type = IT_CONVL;
            ul_ins3[0].a = 24; ul_ins3[0].b = 40; ul_ins3[0].c = 112; ul_ins3[0].mix = 96;
            trk_note_on(&trk[0], 48u, 110u);
            audit_mix_block(0u, 32u, &rms, &pk, &nans, &clips);
            check("IT_MBSPLT -> INS2/INS3 routing clean", rms > 0.01f && pk < 0.99f && nans == 0 && clips == 0);
        }

        /* Test NN-TUBE across all 3 models */
        for (uint32_t m = 0u; m < 3u; m++) {
            float rms = 0.0f, pk = 0.0f;
            int nans = 0, clips = 0;
            reset_all();
            trk_init_sound(&trk[0], ENGI_USERDSP, 4u);
            trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
            trk[0].p[P_ITYPE] = IT_NNTUBE;
            trk[0].p[P_IA] = (int16_t)(m * 50u);
            trk[0].p[P_IB] = 96;
            trk[0].p[P_IC] = 72;
            trk[0].p[P_IMIX] = 127;
            trk_note_on(&trk[0], 45u, 110u);
            audit_mix_block(0u, 24u, &rms, &pk, &nans, &clips);
            check("IT_NNTUBE MLP clean & audible", rms > 0.01f && pk < 0.99f && nans == 0 && clips == 0);
        }
    }

    /* 6. SCENE MATRIX 4x4 (op 123) & #63 USER DSP (op 124) */
    reset_all();
    {
        uint8_t assign[] = { 123u, 5u, 0u, 2u, 3u }; /* trk 0, col 2, pat 3 (MELODY) */
        uint8_t launch[] = { 123u, 1u, 2u };          /* launch scene 2 (quant=0 -> immediate) */
        uint8_t stop0[]  = { 123u, 4u, 0u };          /* stop trk 0 */
        send_crv(assign, sizeof(assign));
        check("op123 assign_pat stored", ul_scene_mat.clip_pat[0][2] == 3u);
        send_crv(launch, sizeof(launch));
        check("op123 launch_scene active", ul_scene_mat.active_scene == 2u && ul_scene_mat.playing_col[0] == 2u);
        check("op123 loaded PATTERNS[2] onto trk[0]", trk[0].step[0].note[0] == PATTERNS[2].note[0]);
        send_crv(stop0, sizeof(stop0));
        check("op123 stop_trk stopped & muted", ul_scene_mat.playing_col[0] == 0x7Fu && trk[0].p[P_MUTE] == 1);

        /* Op 124: #63 USER DSP */
        trk_init_sound(&trk[0], ENGI_USERDSP, 0u);
        uint8_t p124[] = { 124u, 1u, 0u, 4u, 55u, 0u }; /* SYNTH P_E4 = 55 */
        uint8_t i124[] = { 124u, 1u, 0u, 1u, 88u, 1u }; /* INSERT ins_p[1] = 88 */
        uint8_t b124[] = { 124u, 2u, 0u, 0u, 1u };      /* bypass = 1 */
        uint8_t h124[] = { 124u, 3u, 0u, 0x2Au, 0x15u };
        send_crv(p124, sizeof(p124));
        check("op124 synth param bridged to P_E4", trk[0].p[P_E4] == 55 && ul_user_dsp_cfg[0].synth_p[4] == 55u);
        send_crv(i124, sizeof(i124));
        check("op124 insert param stored", ul_user_dsp_cfg[0].ins_p[1] == 88u);
        send_crv(b124, sizeof(b124));
        check("op124 bypass stored", ul_user_dsp_cfg[0].bypass == 1u);
        send_crv(h124, sizeof(h124));
        check("op124 hash stored", ul_user_dsp_cfg[0].prog_hash == (0x2Au | (0x15u << 7)));

        /* Audit IT_USER with bypass off & on */
        float rms = 0.0f, pk = 0.0f;
        int nans = 0, clips = 0;
        trk[0].p[P_MUTE] = 0;
        trk[0].p[P_ITYPE] = IT_USER;
        trk[0].p[P_IA] = 80; trk[0].p[P_IB] = 64; trk[0].p[P_IC] = 112; trk[0].p[P_IMIX] = 127;
        trk_note_on(&trk[0], 60u, 100u);
        audit_mix_block(0u, 20u, &rms, &pk, &nans, &clips);
        check("IT_USER clean & audible", rms > 0.01f && pk < 0.99f && nans == 0 && clips == 0);

        /* Extra op 124 get + out-of-bounds checks across 119..124 */
        uint8_t g124[] = { 124u, 0u, 0u };
        send_crv(g124, sizeof(g124));
        check("op124 get roundtrip", host_wire_n >= 27u && host_wire[5] == 124u && host_wire[6] == 0u && host_wire[8] == 1u);

        uint8_t bad119[] = { 119u, 1u, 9u, 0u, 0u, 0u, 0u };
        send_crv(bad119, sizeof(bad119));
        check("op119 invalid trk -> rc==1", host_wire[12] == 1u);

        uint8_t bad120[] = { 120u, 1u, 0u, 0u, 20u, 50u, 50u };
        send_crv(bad120, sizeof(bad120));
        check("op120 invalid node -> rc==1", host_wire[12] == 1u);

        uint8_t all16[19];
        all16[0] = 121u; all16[1] = 2u; all16[2] = 0u;
        for (uint32_t k = 0u; k < 16u; k++) all16[3u + k] = 75u;
        send_crv(all16, sizeof(all16));
        check("op121 set_all16 19B rc==0", host_wire[5] == 121u && host_wire[9] == 0u && ul_draw_flt[0].gain_p50[15] == 75u);

        uint8_t g122[] = { 122u, 0u, 0u };
        send_crv(g122, sizeof(g122));
        check("op122 get len >= 16", host_wire_n >= 16u && host_wire[5] == 122u && host_wire[6] == 0u);

        uint8_t q123[] = { 123u, 3u, 0u, 2u }; /* quant = 2 (1BAR) */
        uint8_t lc123[] = { 123u, 2u, 1u, 3u }; /* queue clip trk 1 col 3 */
        uint8_t g123[] = { 123u, 0u, 0u };
        send_crv(q123, sizeof(q123));
        send_crv(lc123, sizeof(lc123));
        check("op123 queued clip when quant>0", ul_scene_mat.queued_col[1] == 3u);
        send_crv(g123, sizeof(g123));
        check("op123 get roundtrip", host_wire[5] == 123u && host_wire[8] == 2u && host_wire_n >= 32u);
    }

    /* 7. USER DSP INIT fallback & Extreme Corner Stress */
    {
        float rms = 0.0f, pk = 0.0f;
        int nans = 0, clips = 0;
        reset_all();
        trk_init_sound(&trk[0], ENGI_USERDSP, 16u); /* edit defaults */
        trk[0].p[P_E1] = 127; trk[0].p[P_E2] = 127; trk[0].p[P_E5] = 120; trk[0].p[P_E6] = 127;
        trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
        trk_note_on(&trk[0], 24u, 127u);
        trk_note_on(&trk[0], 108u, 127u);
        audit_mix_block(0u, 24u, &rms, &pk, &nans, &clips);
        check("USER DSP corner stress (notes 24+108, max params)", rms > 0.01f && pk <= 1.0f && nans == 0 && clips == 0);
    }

    /* 8. Wave 3B: VITALIS Dual-Warp (order 0 vs 1 vs bypass) + Smooth Cubic */
    {
        /* VITALIS Dual-Warp & Smooth Cubic DSP verification */
        static int32_t buf_byp[2 * CTL * 24], buf_o0[2 * CTL * 24], buf_o1[2 * CTL * 24], buf_cub[2 * CTL * 24];
        float rms_byp = 0.0f, pk_byp = 0.0f, rms_o0 = 0.0f, pk_o0 = 0.0f, rms_o1 = 0.0f, pk_o1 = 0.0f, rms_cub = 0.0f, pk_cub = 0.0f;
        int nans = 0, clips = 0;

        /* Bypass baseline (warp_b_amt=0, smooth_cubic=0) */
        reset_all();
        trk_init_sound(&trk[0], ENGI_VITALIS, 2u); /* VOCOD CHOR (BEND 32) */
        trk[0].p[P_E0] = 35; /* intermediate frame */
        trk[0].p[P_E3] = VTL_WARP_SYNC;
        trk[0].p[P_E4] = 72;
        trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
        trk_note_on(&trk[0], 57u, 110u);
        for (uint32_t b = 0u; b < 24u; b++) mix_block(&buf_byp[b * 2u * CTL], CTL);

        /* Order 0: Warp A -> Warp B (PWM 80%) */
        reset_all();
        trk_init_sound(&trk[0], ENGI_VITALIS, 2u);
        trk[0].p[P_E0] = 35;
        trk[0].p[P_E3] = VTL_WARP_SYNC;
        trk[0].p[P_E4] = 72;
        trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
        ul_vitalis_dual[0].warp_b_mode = VTL_WARP_PWM;
        ul_vitalis_dual[0].warp_b_amt  = 80u;
        ul_vitalis_dual[0].smooth_cubic = 0u;
        ul_vitalis_dual[0].chain_order  = 0u;
        trk_note_on(&trk[0], 57u, 110u);
        for (uint32_t b = 0u; b < 24u; b++) mix_block(&buf_o0[b * 2u * CTL], CTL);

        /* Order 1: Warp B -> Warp A */
        reset_all();
        trk_init_sound(&trk[0], ENGI_VITALIS, 2u);
        trk[0].p[P_E0] = 35;
        trk[0].p[P_E3] = VTL_WARP_SYNC;
        trk[0].p[P_E4] = 72;
        trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
        ul_vitalis_dual[0].warp_b_mode = VTL_WARP_PWM;
        ul_vitalis_dual[0].warp_b_amt  = 80u;
        ul_vitalis_dual[0].smooth_cubic = 0u;
        ul_vitalis_dual[0].chain_order  = 1u;
        trk_note_on(&trk[0], 57u, 110u);
        for (uint32_t b = 0u; b < 24u; b++) mix_block(&buf_o1[b * 2u * CTL], CTL);

        /* Smooth Cubic = 1 (warp_b_amt = 0) */
        reset_all();
        trk_init_sound(&trk[0], ENGI_VITALIS, 2u);
        trk[0].p[P_E0] = 35;
        trk[0].p[P_E3] = VTL_WARP_SYNC;
        trk[0].p[P_E4] = 72;
        trk[0].p[P_CHOR] = 0; trk[0].p[P_DLY] = 0; trk[0].p[P_REV] = 0;
        ul_vitalis_dual[0].smooth_cubic = 1u;
        trk_note_on(&trk[0], 57u, 110u);
        for (uint32_t b = 0u; b < 24u; b++) mix_block(&buf_cub[b * 2u * CTL], CTL);

        double d_byp_o0 = 0.0, d_o0_o1 = 0.0, d_byp_cub = 0.0;
        double sq_b = 0.0, sq_0 = 0.0, sq_1 = 0.0, sq_c = 0.0;
        uint32_t nsmp = 24u * 2u * CTL;
        for (uint32_t i = 0u; i < nsmp; i++) {
            double sb = buf_byp[i] / 32768.0, s0 = buf_o0[i] / 32768.0, s1 = buf_o1[i] / 32768.0, sc = buf_cub[i] / 32768.0;
            if (!isfinite(sb) || !isfinite(s0) || !isfinite(s1) || !isfinite(sc)) nans++;
            if (fabs(s0) > 1.0 || fabs(s1) > 1.0 || fabs(sc) > 1.0) clips++;
            if (fabs(sb) > pk_byp) pk_byp = (float)fabs(sb);
            if (fabs(s0) > pk_o0)  pk_o0  = (float)fabs(s0);
            if (fabs(s1) > pk_o1)  pk_o1  = (float)fabs(s1);
            if (fabs(sc) > pk_cub) pk_cub = (float)fabs(sc);
            sq_b += sb * sb; sq_0 += s0 * s0; sq_1 += s1 * s1; sq_c += sc * sc;
            d_byp_o0  += fabs(sb - s0);
            d_o0_o1   += fabs(s0 - s1);
            d_byp_cub += fabs(sb - sc);
        }
        rms_byp = (float)sqrt(sq_b / nsmp);
        rms_o0  = (float)sqrt(sq_0 / nsmp);
        rms_o1  = (float)sqrt(sq_1 / nsmp);
        rms_cub = (float)sqrt(sq_c / nsmp);
        d_byp_o0  /= nsmp;
        d_o0_o1   /= nsmp;
        d_byp_cub /= nsmp;
        printf("  VITALIS Dual-Warp: byp=%.4f o0=%.4f o1=%.4f cub=%.4f | diff(byp,o0)=%.4f diff(o0,o1)=%.4f diff(byp,cub)=%.5f\n",
               rms_byp, rms_o0, rms_o1, rms_cub, d_byp_o0, d_o0_o1, d_byp_cub);
        check("VITALIS Dual-Warp o0 vs bypass distinct & clean", rms_o0 > 0.02f && pk_o0 < 0.99f && d_byp_o0 > 0.01 && nans == 0 && clips == 0);
        check("VITALIS Dual-Warp order 0 vs order 1 distinct & clean", rms_o1 > 0.02f && pk_o1 < 0.99f && d_o0_o1 > 0.01);
        check("VITALIS Smooth Cubic distinct from linear & clean", rms_cub > 0.02f && pk_cub < 0.99f && d_byp_cub > 0.0002);
    }

    printf("\n=== Wave 3A Summary: %d passed, %d failed ===\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
