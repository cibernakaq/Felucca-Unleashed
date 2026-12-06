/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host unit & DSP verification for Lote 2 Carril 2A (#55 HYPER8 8x DAHDSR Loopable Envelopes + Env Quantize):
 *   1. Legacy ADSR bit-for-bit parity (delay=0, hold=0, env_loop=0, env_quant=0)
 *   2. Pre-attack delay gating silence before delay elapses (0..127 -> 0..2s) + clean note-off during delay
 *   3. Peak-level hold plateau during hold (0..127 -> 0..2s) before decay
 *   4. Cyclic re-looping in STAGE (1: D->A) and FULL (2: A..D incl. Delay+Hold) while gate held + clean release
 *   5. Staircase quantization steps when env_quant > 0 (1..15 discrete steps)
 *   6. Memory bounds (ENG_MEM_PART, .pool sizes) & GR_H8_TMPL Banks 2..3 (BNK 3/4, BNK 4/4) UI/touch controls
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
static void ui_message(const char *s) { str_cpy(ui_last_msg, s ? s : "", sizeof(ui_last_msg)); }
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
{ (void)x; (void)y; (void)f; (void)fg; (void)bg; ui_record_text(s); }
static void cv_text_in(int32_t x, int32_t y, int32_t w, const int *f, const char *s, uint16_t fg, uint16_t bg)
{ (void)x; (void)y; (void)w; (void)f; (void)fg; (void)bg; ui_record_text(s); }
static void cv_text_r(int32_t x, int32_t y, const int *f, const char *s, uint16_t fg, uint16_t bg)
{ (void)x; (void)y; (void)f; (void)fg; (void)bg; ui_record_text(s); }
static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{ (void)x; (void)y; (void)w; (void)h; (void)c; ui_draw_rects++; }
static void cv_rrect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t fg, uint16_t bg)
{ (void)x; (void)y; (void)w; (void)h; (void)r; (void)fg; (void)bg; ui_draw_rects++; }
static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t fg)
{ (void)x; (void)y; (void)w; (void)h; (void)fg; ui_draw_frames++; }
static void cv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{ (void)x0; (void)y0; (void)x1; (void)y1; (void)c; ui_draw_lines++; }
static void ed_b(uint32_t b) { (void)b; }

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

static void reset_hyper8(uint32_t ti, uint32_t preset_idx)
{
    uint32_t i;
    track_t *t = &trk[ti];
    memset(trk, 0, sizeof(trk));
    memset(eng_mem, 0, sizeof(eng_mem));
    memset(eng_mem_owner, 0, sizeof(eng_mem_owner));
    memset(ul_h8_cfg, 0, sizeof(ul_h8_cfg));
    memset(h8_eff, 0, sizeof(h8_eff));
    memset(h8_preset_seen, 0, sizeof(h8_preset_seen));
    memset(ul_h8_tmpl_cfg, 0, sizeof(ul_h8_tmpl_cfg));
    memset(ul_h8_tmpl_ui_bank, 0, sizeof(ul_h8_tmpl_ui_bank));
    memset(h8_ui_sel_op, 0, sizeof(h8_ui_sel_op));
    song.sel = (uint8_t)ti;

    for (i = 0u; i < G_COUNT; i++) song.g[i] = GP[i].def;
    t->eng_req = ENGI_HYPER8;
    t->engine = ENGI_HYPER8;
    t->preset = (uint8_t)preset_idx;
    t->p[P_LEVEL] = 100;
    t->p[P_VOICE] = V_POLY;
    {
        const preset_t *p = &ENG_HYPER8.presets[preset_idx % ENG_HYPER8.npresets];
        for (i = 0u; i < 8u; i++) t->p[P_E0 + i] = p->e[i];
        t->p[P_ATK] = p->env[0];
        t->p[P_DEC] = p->env[1];
        t->p[P_SUS] = p->env[2];
        t->p[P_REL] = p->env[3];
    }
    eng_mem_claim(t);
    h8_block(t);
}

static void setup_single_carrier(uint32_t ti, uint8_t atk, uint8_t dec, uint8_t sus, uint8_t rel)
{
    uint32_t k;
    ul_h8_cfg[ti].active_custom = 1u;
    for (k = 0u; k < H8_NOP; k++) {
        memset(&ul_h8_cfg[ti].op[k], 0, sizeof(h8_op_t));
        ul_h8_cfg[ti].direct_out[k] = 0u;
    }
    ul_h8_cfg[ti].direct_out[0] = 100u;
    ul_h8_cfg[ti].op[0].wave = H8W_SINE;
    ul_h8_cfg[ti].op[0].mode = H8M_PM;
    ul_h8_cfg[ti].op[0].coarse = 1u;
    ul_h8_cfg[ti].op[0].level = 120u;
    ul_h8_cfg[ti].op[0].adsr[0] = atk;
    ul_h8_cfg[ti].op[0].adsr[1] = dec;
    ul_h8_cfg[ti].op[0].adsr[2] = sus;
    ul_h8_cfg[ti].op[0].adsr[3] = rel;
    h8_eff[ti].ok = 0u;
    h8_block(&trk[ti]);
}

static void init_voice_vmod(track_t *t, voice_t *v, vmod_t *m, uint8_t note)
{
    memset(v, 0, sizeof(*v));
    v->note = note;
    v->vel = 127u;
    v->gate = 1u;
    v->active = 1u;
    v->stage = 1u;
    v->pitch16 = (int32_t)note * 16;
    v->pitch_cur = v->pitch16;
    memset(m, 0, sizeof(*m));
    m->inc = pitch_inc((uint32_t)v->pitch16);
    m->amp0 = 32767;
    m->amp1 = 32767;
    m->shape = 64 << 8;
    ENG_HYPER8.note_on(t, v);
}

static int32_t render_block_peak_abs(track_t *t, voice_t *v, const vmod_t *m)
{
    int32_t buf[CTL];
    int32_t mx = 0;
    uint32_t i;
    memset(buf, 0, sizeof(buf));
    ENG_HYPER8.render(t, v, buf, CTL, m);
    for (i = 0u; i < CTL; i++) {
        int32_t av = buf[i] < 0 ? -buf[i] : buf[i];
        if (av > mx) mx = av;
    }
    return mx;
}

/* 1. Legacy ADSR bit-for-bit parity */
static void test_legacy_adsr_parity(void)
{
    static const uint8_t CASES[3][4] = {
        {0u, 70u, 110u, 36u},
        {24u, 52u, 64u, 44u},
        {48u, 96u, 0u, 76u}
    };
    uint32_t ci, b;
    int all_exact = 1;
    printf("[1] Legacy ADSR bit-for-bit parity...\n");

    for (ci = 0u; ci < 3u; ci++) {
        int32_t e_ref = 0, e_new = 0;
        uint8_t st_ref = 1u, st_new = 1u;
        uint16_t tmr = 0u;
        h8_op_t op;
        memset(&op, 0, sizeof(op));
        for (b = 0u; b < 4u; b++) op.adsr[b] = CASES[ci][b];

        for (b = 0u; b < 450u; b++) {
            int gate = (b < 300u) ? 1 : 0;
            int32_t out_ref = st_hy_env(&e_ref, &st_ref, op.adsr, gate);
            int32_t out_new = h8_env_tick(&e_new, &st_new, &tmr, op.adsr, &op, gate);
            if (out_ref != out_new || e_ref != e_new || st_ref != st_new) {
                all_exact = 0;
                break;
            }
        }
    }
    check("h8_env_tick matches st_hy_env bit-for-bit when delay=0,hold=0,loop=0,quant=0", all_exact);

    /* Preset 0 zero-init check & audio parity */
    reset_hyper8(0u, 0u);
    {
        uint32_t k;
        int zero_ext = 1;
        for (k = 0u; k < H8_NOP; k++) {
            const h8_op_t *op = &ul_h8_cfg[0].op[k];
            if (op->delay || op->hold || op->env_loop || op->env_quant) zero_ext = 0;
        }
        check("Existing presets zero-initialize delay/hold/env_loop/env_quant to 0", zero_ext);
    }

    {
        voice_t *v = &trk[0].v[0];
        vmod_t m;
        int32_t e_ref = 0;
        uint8_t st_ref = 1u;
        int audio_ok = 1;
        setup_single_carrier(0u, 16u, 50u, 80u, 32u);
        init_voice_vmod(&trk[0], v, &m, 60u);
        for (b = 0u; b < 300u; b++) {
            int gate = (b < 140u) ? 1 : 0;
            v->gate = (uint8_t)gate;
            int32_t pk = render_block_peak_abs(&trk[0], v, &m);
            int32_t er = st_hy_env(&e_ref, &st_ref, ul_h8_cfg[0].op[0].adsr, gate);
            h8_voice_t *hv = h8_voice(&trk[0], v);
            if (hv->env[0] != e_ref || hv->st[0] != st_ref || (er > 2000 && pk == 0))
                audio_ok = 0;
        }
        check("Full ENG_HYPER8.render legacy ADSR state & audio parity exact", audio_ok && ENG_HYPER8.done(&trk[0], v) == 1);
    }
}

/* 2. Pre-attack delay gating silence before delay elapses */
static void test_preattack_delay(void)
{
    uint16_t d_zero = h8_dahdsr_blocks(0u);
    uint16_t d_mid  = h8_dahdsr_blocks(64u);
    uint16_t d_max  = h8_dahdsr_blocks(127u);
    uint32_t expected_2s = (2u * (uint32_t)FS) / (uint32_t)CTL;
    printf("[2] Pre-attack delay gating silence & note-off recovery...\n");

    check("Delay curve spans 0..2s (0->0, monotonic, 127->~2s)",
          d_zero == 0u && d_mid > 0u && d_mid < d_max && d_max == expected_2s);

    reset_hyper8(0u, 0u);
    setup_single_carrier(0u, 8u, 48u, 100u, 24u);
    ul_h8_cfg[0].op[0].delay = 25u; /* > 0 pre-attack delay */
    {
        uint16_t dblks = h8_dahdsr_blocks(25u);
        voice_t *v = &trk[0].v[0];
        vmod_t m;
        uint32_t b;
        int silent_before = 1, alive_during = 1, active_after = 0;
        init_voice_vmod(&trk[0], v, &m, 60u);
        h8_voice_t *hv = h8_voice(&trk[0], v);

        check("Note-on with delay>0 enters delay stage st=4", hv->st[0] == 4u);
        for (b = 0u; b < (uint32_t)dblks + 30u; b++) {
            int32_t pk = render_block_peak_abs(&trk[0], v, &m);
            if (b < dblks) {
                if (pk != 0 || hv->env[0] != 0) silent_before = 0;
                if (ENG_HYPER8.done(&trk[0], v) != 0) alive_during = 0;
            } else if (b >= dblks + 4u) {
                if (pk > 100 && hv->env[0] > 0) active_after = 1;
            }
        }
        check("Delay gates exact silence for all delay blocks while keeping voice alive",
              silent_before && alive_during && active_after);
    }

    /* Note-off during delay releases cleanly without stuck voice */
    reset_hyper8(0u, 0u);
    setup_single_carrier(0u, 8u, 48u, 100u, 24u);
    ul_h8_cfg[0].op[0].delay = 64u;
    {
        voice_t *v = &trk[0].v[0];
        vmod_t m;
        init_voice_vmod(&trk[0], v, &m, 60u);
        render_block_peak_abs(&trk[0], v, &m);
        v->gate = 0u;
        render_block_peak_abs(&trk[0], v, &m);
        check("Note-off during delay cleanly ends envelope & frees voice",
              ENG_HYPER8.done(&trk[0], v) == 1);
    }
}

/* 3. Peak-level hold plateau during hold */
static void test_peak_hold_plateau(void)
{
    printf("[3] Peak-level hold plateau before decay...\n");
    reset_hyper8(0u, 0u);
    setup_single_carrier(0u, 0u, 40u, 0u, 20u); /* fast attack, decay to 0 */
    ul_h8_cfg[0].op[0].hold = 24u;
    {
        uint16_t hblks = h8_dahdsr_blocks(24u);
        h8_op_t *op = &ul_h8_cfg[0].op[0];
        int32_t e = 0;
        uint8_t st = 1u;
        uint16_t tmr = 0u;
        uint32_t b, peak_cnt = 0u;
        int entered_hold = 0, dropped_after = 0;

        for (b = 0u; b < (uint32_t)hblks + 40u; b++) {
            int32_t q = h8_env_tick(&e, &st, &tmr, op->adsr, op, 1);
            if (st == 5u) entered_hold = 1;
            if (q == 32768) peak_cnt++;
            if (entered_hold && st == 2u && q < 32768) dropped_after = 1;
        }
        /* Attack reaches peak (1 block at peak) + hblks hold blocks (except last transitions st->2 after returning peak) */
        check("Hold stage entered & sustains exact peak (32768) for hold duration before decay",
              entered_hold && peak_cnt == (uint32_t)hblks + 1u && dropped_after);
    }

    /* Audio engine render plateau check */
    {
        uint16_t hblks = h8_dahdsr_blocks(24u);
        voice_t *v = &trk[0].v[0];
        vmod_t m;
        uint32_t b;
        int plateau_ok = 1, decayed_after = 0;
        int32_t hold_peak_ref = 0;
        init_voice_vmod(&trk[0], v, &m, 60u);
        h8_voice_t *hv = h8_voice(&trk[0], v);
        for (b = 0u; b < (uint32_t)hblks + 60u; b++) {
            int32_t pk = render_block_peak_abs(&trk[0], v, &m);
            if (hv->st[0] == 5u) {
                if (hv->env[0] != (1 << 24)) plateau_ok = 0;
                if (pk > hold_peak_ref) hold_peak_ref = pk;
            }
            if (b > (uint32_t)hblks + 30u && hv->env[0] < (1 << 23) && pk < hold_peak_ref)
                decayed_after = 1;
        }
        check("Full ENG_HYPER8.render holds peak plateau then decays after hold elapses",
              plateau_ok && hold_peak_ref > 1000 && decayed_after);
    }
}

/* 4. Cyclic re-looping in STAGE and FULL while gate stays high */
static void test_loop_modes(void)
{
    printf("[4] Cyclic re-looping in STAGE (D->A) and FULL (A..D) modes...\n");

    /* STAGE (env_loop = 1): Delay runs once, then D->A loops between sus and peak */
    {
        h8_op_t op;
        int32_t e = 0;
        uint8_t st = 4u;
        uint16_t tmr = 0u;
        uint32_t b, peaks = 0u, valleys = 0u, delay_reentries = 0u;
        int prev_dir = 0, prev_q = 0;
        uint16_t dblks = h8_dahdsr_blocks(16u);
        memset(&op, 0, sizeof(op));
        op.adsr[0] = 16u;
        op.adsr[1] = 24u;
        op.adsr[2] = 32u; /* sustain ~25% */
        op.adsr[3] = 16u;
        op.delay = 16u;
        op.env_loop = 1u;

        for (b = 0u; b < 1200u; b++) {
            int32_t q = h8_env_tick(&e, &st, &tmr, op.adsr, &op, 1);
            if (b >= dblks && st == 4u) delay_reentries++;
            if (q > prev_q) {
                if (prev_dir < 0) valleys++;
                prev_dir = 1;
            } else if (q < prev_q) {
                if (prev_dir > 0) peaks++;
                prev_dir = -1;
            }
            prev_q = q;
        }
        check("STAGE (env_loop=1) cyclically re-loops D->A without repeating initial delay",
              peaks >= 3u && valleys >= 3u && delay_reentries == 0u);
    }

    /* FULL (env_loop = 2): loops full Delay -> Attack -> Hold -> Decay -> 0 while gate held */
    {
        h8_op_t op;
        int32_t e = 0;
        uint8_t st = 4u;
        uint16_t tmr = 0u;
        uint32_t b, peaks = 0u, zero_cycles = 0u, delay_entries = 0u;
        uint8_t prev_st = 4u;
        int prev_q = 0, prev_dir = 0;
        memset(&op, 0, sizeof(op));
        op.adsr[0] = 12u;
        op.adsr[1] = 20u;
        op.adsr[2] = 110u; /* high sustain ignored in FULL loop */
        op.adsr[3] = 16u;
        op.delay = 14u;
        op.hold = 10u;
        op.env_loop = 2u;

        for (b = 0u; b < 1600u; b++) {
            int32_t q = h8_env_tick(&e, &st, &tmr, op.adsr, &op, 1);
            if (st == 4u && prev_st != 4u) delay_entries++;
            if (q == 0 && prev_q > 0) zero_cycles++;
            if (q < prev_q && prev_dir >= 0 && prev_q == 32768) peaks++;
            if (q > prev_q) prev_dir = 1;
            else if (q < prev_q) prev_dir = -1;
            prev_q = q;
            prev_st = st;
        }
        check("FULL (env_loop=2) cyclically re-loops Delay+Attack+Hold+Decay->0 ignoring sustain",
              peaks >= 3u && zero_cycles >= 2u && delay_entries >= 2u);

        /* Gate drop breaks out of FULL loop and releases to 0 */
        for (b = 0u; b < 400u; b++)
            h8_env_tick(&e, &st, &tmr, op.adsr, &op, 0);
        check("Note-off exits FULL loop and finishes cleanly (st=0, e=0)", st == 0u && e == 0);
    }

    /* Audio engine render check with FULL loop */
    reset_hyper8(0u, 0u);
    setup_single_carrier(0u, 10u, 18u, 110u, 18u);
    ul_h8_cfg[0].op[0].delay = 12u;
    ul_h8_cfg[0].op[0].hold = 8u;
    ul_h8_cfg[0].op[0].env_loop = 2u;
    {
        voice_t *v = &trk[0].v[0];
        vmod_t m;
        uint32_t b, retriggered_silent = 0u, retriggered_loud = 0u;
        int saw_loud = 0, saw_gap = 0;
        init_voice_vmod(&trk[0], v, &m, 60u);
        for (b = 0u; b < 900u; b++) {
            int32_t pk = render_block_peak_abs(&trk[0], v, &m);
            if (pk > 2000) {
                saw_loud = 1;
                if (saw_gap) { retriggered_loud++; saw_gap = 0; }
            } else if (pk == 0 && saw_loud) {
                saw_gap = 1;
                retriggered_silent++;
            }
        }
        v->gate = 0u;
        for (b = 0u; b < 300u; b++) render_block_peak_abs(&trk[0], v, &m);
        check("ENG_HYPER8.render FULL loop produces cyclic loud/silent gaps & releases cleanly",
              retriggered_silent >= 2u && retriggered_loud >= 2u && ENG_HYPER8.done(&trk[0], v) == 1);
    }
}

/* 5. Staircase quantization steps when env_quant > 0 */
static void test_env_quantize(void)
{
    static const uint8_t QSTEPS[4] = {1u, 4u, 8u, 15u};
    uint32_t qi;
    printf("[5] Staircase Env Quantize (1..15 discrete steps)...\n");

    for (qi = 0u; qi < 4u; qi++) {
        uint8_t nq = QSTEPS[qi];
        h8_op_t op;
        int32_t e = 0;
        uint8_t st = 1u;
        uint16_t tmr = 0u;
        int32_t uniq[32];
        uint32_t nuniq = 0u, b, plateaus = 0u;
        int32_t prev_q = -1;
        int grid_ok = 1;

        memset(&op, 0, sizeof(op));
        op.adsr[0] = 44u; /* smooth attack so we visit all bins */
        op.adsr[1] = 44u;
        op.adsr[2] = 0u;
        op.adsr[3] = 36u;
        op.env_quant = nq;

        for (b = 0u; b < 500u; b++) {
            int32_t q = h8_env_tick(&e, &st, &tmr, op.adsr, &op, 1);
            int32_t bin = (q * (int32_t)nq + 16384) >> 15;
            int32_t expected = (bin << 15) / (int32_t)nq;
            uint32_t u;
            int seen = 0;
            if (q != expected) grid_ok = 0;
            if (q == prev_q && st == 1u && q > 0 && q < 32768) plateaus++;
            prev_q = q;
            if (q > 0) {
                for (u = 0u; u < nuniq; u++) if (uniq[u] == q) { seen = 1; break; }
                if (!seen && nuniq < 32u) uniq[nuniq++] = q;
            }
        }
        check("env_quant snaps every block output onto exact N-step staircase grid",
              grid_ok && nuniq == (uint32_t)nq && (nq == 1u || plateaus > 0u));
    }

    /* Full render check with env_quant = 4 */
    reset_hyper8(0u, 0u);
    setup_single_carrier(0u, 36u, 40u, 0u, 24u);
    ul_h8_cfg[0].op[0].env_quant = 4u;
    {
        voice_t *v = &trk[0].v[0];
        vmod_t m;
        uint32_t b;
        int finite_ok = 1;
        int32_t max_pk = 0;
        init_voice_vmod(&trk[0], v, &m, 60u);
        for (b = 0u; b < 160u; b++) {
            int32_t pk = render_block_peak_abs(&trk[0], v, &m);
            if (pk > max_pk) max_pk = pk;
            if (pk > 65536) finite_ok = 0;
        }
        check("ENG_HYPER8.render with env_quant=4 stays bounded and non-silent",
              finite_ok && max_pk > 1000);
    }
}

/* 6. Memory footprint & GR_H8_TMPL Banks 2..3 UI controls */
static void test_memory_and_ui(void)
{
    const char *lb = 0, *unit = 0;
    char val[8];
    int32_t ratio = -1;
    printf("[6] Memory footprint & H8 DAHDSR UI banks (BNK 3/4, BNK 4/4)...\n");

    printf("  sizeof(h8_op_t)=%u B, sizeof(ul_h8_trk_t)=%u B, ul_h8_cfg=%u B, h8_part_t=%u B / ENG_MEM_PART=%u B\n",
           (unsigned)sizeof(h8_op_t), (unsigned)sizeof(ul_h8_trk_t),
           (unsigned)sizeof(ul_h8_cfg), (unsigned)sizeof(h8_part_t), (unsigned)ENG_MEM_PART);

    check("sizeof(h8_part_t) fits comfortably within ENG_MEM_PART", sizeof(h8_part_t) <= ENG_MEM_PART);

    reset_hyper8(0u, 0u);
    /* Cycle bank from 0 -> 2 via top-right pill touch */
    ul_h8_tmpl_touch(GR_H8_TMPL, 0u, 190, 10, 240, 200);
    ul_h8_tmpl_touch(GR_H8_TMPL, 0u, 190, 10, 240, 200);
    check("Bank pill touch advances GR_H8_TMPL into DAHDSR Bank 3/4 (bank=2)",
          ul_h8_tmpl_ui_bank[0] == 2u);

    /* Edit OP 3 (index 2), DELAY=48, HOLD=32, LOOP=FULL (2) in Bank 3/4 */
    ul_h8_tmpl_ui_knob(GR_H8_TMPL, 0u, 2);  /* OP 1 -> OP 3 */
    ul_h8_tmpl_ui_knob(GR_H8_TMPL, 1u, 12); /* DELAY +48 */
    ul_h8_tmpl_ui_knob(GR_H8_TMPL, 2u, 8);  /* HOLD +32 */
    ul_h8_tmpl_ui_knob(GR_H8_TMPL, 3u, 2);  /* LOOP: OFF -> STAGE -> FULL */
    check("Bank 3/4 knobs edit OP3 delay=48, hold=32, env_loop=2",
          h8_ui_sel_op[0] == 2u && ul_h8_cfg[0].op[2].delay == 48u &&
          ul_h8_cfg[0].op[2].hold == 32u && ul_h8_cfg[0].op[2].env_loop == 2u);

    /* Card readback on Bank 3/4 */
    check("Bank 3/4 cards report OP 3 / DELAY / HOLD / FULL",
          ul_h8_tmpl_ui_card(GR_H8_TMPL, 0u, &lb, val, &unit, &ratio) && strcmp(lb, "OP") == 0 && strcmp(val, "OP 3") == 0 &&
          ul_h8_tmpl_ui_card(GR_H8_TMPL, 1u, &lb, val, &unit, &ratio) && strcmp(lb, "DELAY") == 0 && strcmp(val, "48") == 0 &&
          ul_h8_tmpl_ui_card(GR_H8_TMPL, 2u, &lb, val, &unit, &ratio) && strcmp(lb, "HOLD") == 0 && strcmp(val, "32") == 0 &&
          ul_h8_tmpl_ui_card(GR_H8_TMPL, 3u, &lb, val, &unit, &ratio) && strcmp(lb, "LOOP") == 0 && strcmp(val, "FULL") == 0);

    /* Switch to Bank 4/4 (bank=3) and edit QUANT=6 */
    ul_h8_tmpl_touch(GR_H8_TMPL, 0u, 190, 10, 240, 200);
    check("Bank pill touch advances into DAHDSR Bank 4/4 (bank=3)", ul_h8_tmpl_ui_bank[0] == 3u);
    ul_h8_tmpl_ui_knob(GR_H8_TMPL, 1u, 6);
    check("Bank 4/4 K2 sets OP3 env_quant=6", ul_h8_cfg[0].op[2].env_quant == 6u);
    check("Bank 4/4 K2 card reports QUANT=6",
          ul_h8_tmpl_ui_card(GR_H8_TMPL, 1u, &lb, val, &unit, &ratio) && strcmp(lb, "QUANT") == 0 && strcmp(val, "6") == 0);

    /* Touch OP pill 5 (index 4) and render left + right graphs */
    ul_h8_tmpl_touch(GR_H8_TMPL, 0u, 10 + 4 * 28 + 8, 28, 240, 200);
    check("Touching OP 5 pill selects OP 5 (index 4)", h8_ui_sel_op[0] == 4u);

    ui_all_len = 0u;
    ui_all_texts[0] = 0;
    ul_h8_tmpl_ui_graph(GR_H8_TMPL, 1u);
    ul_h8_tmpl_ui_graph_right(GR_H8_TMPL, 1u);
    check("DAHDSR left & right graphs render expected headers & bank labels",
          ui_draw_rects > 0u && ui_draw_lines > 0u && ui_draw_frames > 0u && ui_draw_texts > 0u &&
          strstr(ui_all_texts, "H8 OP DAHDSR") != NULL &&
          strstr(ui_all_texts, "BNK 4/4") != NULL &&
          strstr(ui_all_texts, "ALL 8 OPS DAHDSR") != NULL);
    (void)cv_oy;
}

int main(void)
{
    test_legacy_adsr_parity();
    test_preattack_delay();
    test_peak_hold_plateau();
    test_loop_modes();
    test_env_quantize();
    test_memory_and_ui();

    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
