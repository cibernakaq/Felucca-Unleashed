/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host Full-Stack & DSP Verification for v1.11 #56 VA PRO Tri-VCO + Noise + X-Mod:
 *   1. All 36 presets (0..23 compat + 24..35 Tri-VCO): RMS, peak < 1.0, zero NaN, low DC, clean tail
 *   2. 0..23 backward compatibility (VAPRO_EXT_PRESETS defaults, vco3_level=0, vco2_shape=128, xmod=64)
 *   3. VCO2 independent shape (0..127 vs 128 LINK)
 *   4. VCO3 tuning (vco3_semi -24..+24), mode (FREE / SUB-1 LOCK / SUB-2 LOCK), & detune
 *   5. VCO3 + Sub + Noise simultaneous (max(nz_lvl, noise_level))
 *   6. X-Mod FM (<64) and Ring Mod (>64)
 *   7. GR_VAPRO_PRO sub_pg 0..3 cards, K1..K4 & K5..K8 knobs, apply_preset_to, clean_engine_of,
 *      480x360 ul_vapro_ui_graph() + right panel with 0 lint errors
 *   8. ED_CRV op 106 sub 1..5 SysEx (legacy sub 1..3 + Tri-VCO sub 4 set & sub 5 full query)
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
#define FELUCCA_VERSION "v1.11-TEST"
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
static void fm1_enter_update(const uint8_t *parm) { (void)parm; }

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

static void reset_host(void)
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
    memset(ul_vapro_cfg, 0, sizeof ul_vapro_cfg);
    memset(vp_rt, 0, sizeof vp_rt);
    memset(vp_v, 0, sizeof vp_v);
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
        trk[i].p[P_LEVEL] = 100;
        trk[i].p[P_SLEN] = 16;
    }
    song.sel = 0u;
    ui.home = 1u;
    panel_init();
    ul_lay_sync();
}

static void host_start_voice(track_t *t, uint32_t vi, uint8_t note, uint8_t vel, uint32_t age)
{
    voice_t *v = &t->v[vi];
    memset(v, 0, sizeof *v);
    v->note = note;
    v->vel = vel;
    v->gate = 1u;
    v->active = 1u;
    v->stage = 1u;
    v->env = 0;
    v->env_out = 0;
    v->pitch16 = (int32_t)note * 16;
    v->pitch_cur = v->pitch16;
    v->age = age;
    ENG_VAPRO.note_on(t, v);
}

static void host_step_env(track_t *t, voice_t *v, vmod_t *m)
{
    int32_t sus = (int32_t)t->p[P_SUS] << 17;
    if (!v->active) {
        m->amp0 = m->amp1 = 0;
        m->envq15 = 0;
        return;
    }
    switch (v->stage) {
    case 1:
        v->env += (int32_t)ENV_LIN[t->p[P_ATK] & 127];
        if (v->env >= (1 << 24)) {
            v->env = 1 << 24;
            v->stage = 2;
        }
        break;
    case 2:
        v->env += mulq16(sus - v->env, ENV_EXP[t->p[P_DEC] & 127]);
        break;
    case 3:
        v->env -= mulq16(v->env, ENV_EXP[t->p[P_REL] & 127]);
        if (v->env < (1 << 12)) {
            v->env = 0;
            v->stage = 0;
            v->active = 0;
        }
        break;
    default:
        v->env = 0;
        break;
    }
    int32_t envq15 = v->env >> 9;
    m->envq15 = envq15;
    m->amp0 = v->env_out;
    m->amp1 = mulq15(envq15, (int32_t)v->vel * 258);
    v->env_out = m->amp1;
    m->pitch16 = clamp(v->pitch_cur, 0, 2047);
    m->inc = pitch_inc((uint32_t)m->pitch16);
    m->fine = v->fine;
    m->cutoff = (envq15 * t->p[P_ED_FLT]) >> 7;
    m->shape = (64 << 8);
}

static void render_voice(track_t *t, uint32_t vi, float *dst, uint32_t nblocks)
{
    uint32_t b, i;
    int32_t blk[CTL];
    for (b = 0; b < nblocks; b++) {
        vmod_t m;
        memset(&m, 0, sizeof m);
        host_step_env(t, &t->v[vi], &m);
        memset(blk, 0, sizeof blk);
        if (t->v[vi].active || m.amp0 > 0)
            ENG_VAPRO.render(t, &t->v[vi], blk, CTL, &m);
        for (i = 0; i < CTL; i++)
            dst[b * CTL + i] = (float)blk[i] * (1.0f / 32768.0f);
    }
}

static float rms_diff(const float *a, const float *b, uint32_t n)
{
    double s = 0.0;
    for (uint32_t i = 0u; i < n; i++) {
        double d = (double)a[i] - (double)b[i];
        s += d * d;
    }
    return (float)sqrt(s / n);
}

/* Estimate fundamental zero-crossing count over steady half of buffer */
static int count_pos_zc(const float *buf, uint32_t start, uint32_t end)
{
    int zc = 0;
    for (uint32_t i = start + 1u; i < end; i++) {
        if (buf[i - 1u] <= 0.0f && buf[i] > 0.0f)
            zc++;
    }
    return zc;
}

static uint32_t send_crv(uint8_t op, const uint8_t *payload, uint32_t plen)
{
    uint32_t i;
    host_wire_n = 0u;
    memset(host_wire, 0, sizeof host_wire);
    ota_frame_done();
    sysex_byte(0xF0u);
    sysex_byte(ED_HDR0);
    sysex_byte(ED_HDR1);
    sysex_byte(ED_HDR2);
    sysex_byte(ED_CRV);
    sysex_byte(op & 0x7Fu);
    for (i = 0u; i < plen; i++)
        sysex_byte(payload[i] & 0x7Fu);
    sysex_byte(0xF7u);
    ed_service();
    host_drain();
    return host_wire_n;
}

/* 1. All 36 Presets Audio Sanity + 0..23 Compat + PRESET_CAT Parity */
static void test_all_36_presets_and_compat(void)
{
    printf("[1] All 36 VA PRO presets (RMS, peak < 1.0, zero NaN, 0..23 compat)...\n");
    check("ENG_VAPRO npresets == 36", ENG_VAPRO.npresets == 36u);
    check("strlen(PRESET_CAT[ENGI_VAPRO]) == 36", strlen(PRESET_CAT[ENGI_VAPRO]) == 36u);

    for (uint32_t pi = 0u; pi < 24u; pi++) {
        check("0..23 ext preset keeps vco3_level=0, vco2=LINK, xmod=OFF, noise=0",
              VAPRO_EXT_PRESETS[pi].vco3_level == 0u &&
              VAPRO_EXT_PRESETS[pi].vco2_shape == 128u &&
              VAPRO_EXT_PRESETS[pi].noise_level == 0u &&
              VAPRO_EXT_PRESETS[pi].xmod == 64u &&
              VAPRO_EXT_PRESETS[pi].vco3_mode == 0u);
    }

    int32_t blk[CTL];
    for (uint32_t pi = 0u; pi < 36u; pi++) {
        reset_host();
        set_engine_of(&trk[0], ENGI_VAPRO);
        apply_preset_to(&trk[0], pi);
        trk[0].engine = trk[0].eng_req;

        const preset_t *pr = &VAPRO_PRESETS[pi];
        uint32_t hold_s = (pr->env[0] > 30) ? 52920u : 26460u;
        uint32_t rel_s  = (pr->env[3] > 70) ? 66150u : 35280u;
        uint32_t hold_b = hold_s / CTL;
        uint32_t tot_b  = (hold_s + rel_s) / CTL;
        uint32_t nsmp   = tot_b * CTL;

        host_start_voice(&trk[0], 0, pr->mono ? 45u : 60u, 100u, pi + 1u);

        int nan_cnt = 0;
        double sum = 0.0, sq_hold = 0.0;
        float pk = 0.0f, tail_pk = 0.0f;
        for (uint32_t b = 0u; b < tot_b; b++) {
            if (b == hold_b) {
                trk[0].v[0].gate = 0u;
                trk[0].v[0].stage = 3u;
            }
            vmod_t vm;
            memset(&vm, 0, sizeof vm);
            host_step_env(&trk[0], &trk[0].v[0], &vm);
            memset(blk, 0, sizeof blk);
            if (trk[0].v[0].active || vm.amp0 > 0)
                ENG_VAPRO.render(&trk[0], &trk[0].v[0], blk, CTL, &vm);
            for (uint32_t i = 0u; i < CTL; i++) {
                float x = (float)blk[i] * (1.0f / 32768.0f);
                if (!isfinite(x)) nan_cnt++;
                float ax = fabsf(x);
                if (ax > pk) pk = ax;
                sum += x;
                if (b < hold_b) sq_hold += (double)x * (double)x;
                if (b >= tot_b - 32u && ax > tail_pk) tail_pk = ax;
            }
        }
        float rms = (float)sqrt(sq_hold / (hold_b * CTL));
        float dc  = (float)(sum / nsmp);
        int ok = (nan_cnt == 0) && (rms >= 0.050f && rms <= 0.250f) &&
                 (pk < 0.90f) && (fabsf(dc) < 0.008f) && (tail_pk < 0.005f);
        printf("  #%02u %-9s [%-8s] v3=%3u nz=%2u xm=%3u m=%u: rms=%.4f pk=%.4f dc=%.5f %s\n",
               pi, pr->name, N_VAPRO_FULL[(uint8_t)pr->e[7] % VP_FLT_N],
               ul_vapro_cfg[0].vco3_level, ul_vapro_cfg[0].noise_level, ul_vapro_cfg[0].xmod,
               ul_vapro_cfg[0].vco3_mode, rms, pk, dc, ok ? "PASS" : "FAIL");
        check("preset audio sanity (RMS/peak/zero NaN)", ok);
    }

    /* clean_engine_of resets Tri-VCO extended config back to defaults */
    reset_host();
    set_engine_of(&trk[0], ENGI_VAPRO);
    apply_preset_to(&trk[0], 28u); /* RING WDF */
    check("apply_preset_to(28) loads Tri-VCO xmod=116", ul_vapro_cfg[0].xmod == 116u && ul_vapro_cfg[0].vco3_level == 70u);
    clean_engine_of(&trk[0]);
    check("clean_engine_of clears Tri-VCO defaults",
          ul_vapro_cfg[0].inited == 1u && ul_vapro_cfg[0].vco3_level == 0u &&
          ul_vapro_cfg[0].vco2_shape == 128u && ul_vapro_cfg[0].xmod == 64u &&
          ul_vapro_cfg[0].noise_level == 0u && ul_vapro_cfg[0].vco3_mode == 0u);
}

/* 2. Tri-VCO DSP Features: VCO2 Shape, VCO3 Tuning/Mode/Detune, Simultaneous Noise, X-Mod FM & Ring */
static void test_trivco_dsp_features(void)
{
    printf("[2] Tri-VCO DSP: VCO2 shape, VCO3 semi/mode/detune, Noise, FM & Ring X-Mod...\n");
    enum { NBLK = 250, NSMP = NBLK * CTL };
    static float buf_a[NSMP], buf_b[NSMP], buf_c[NSMP];

    /* 2a. VCO2 independent shape vs LINK */
    reset_host();
    set_engine_of(&trk[0], ENGI_VAPRO);
    apply_preset_to(&trk[0], 0u);
    trk[0].p[P_E0] = 0;   /* VCO1 = TRI */
    trk[0].p[P_E4] = 127; /* open filter */
    trk[0].p[P_E5] = 0;
    trk[0].p[P_E6] = 0;
    ul_vapro_cfg[0].drift = 0u;
    ul_vapro_cfg[0].vco2_shape = 128u; /* LINK -> VCO2 = TRI */
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_a, NBLK);

    ul_vapro_cfg[0].vco2_shape = 0u;   /* explicit TRI == LINK when P_E0=0 */
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_b, NBLK);
    check("VCO2 shape=0 matches LINK when P_E0=0", rms_diff(buf_a, buf_b, NSMP) < 1e-5f);

    ul_vapro_cfg[0].vco2_shape = 115u; /* independent narrow PULSE while VCO1 stays TRI */
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_c, NBLK);
    check("VCO2 independent shape alters waveform", rms_diff(buf_a, buf_c, NSMP) > 0.05f);

    /* 2b. VCO3 tuning, SUB-1 LOCK, SUB-2 LOCK, and detune */
    ul_vapro_cfg[0].vco2_shape = 128u;
    ul_vapro_cfg[0].vco3_level = 127u;
    ul_vapro_cfg[0].vco3_shape = 0u;   /* TRI for clean fundamental */
    ul_vapro_cfg[0].vco3_mode  = 0u;   /* FREE */
    ul_vapro_cfg[0].vco3_semi  = -12;
    ul_vapro_cfg[0].vco3_detune = 64u;
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_a, NBLK);

    ul_vapro_cfg[0].vco3_semi = 12; /* +12 vs -12 */
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_b, NBLK);
    check("VCO3 FREE semi -12 vs +12 distinct", rms_diff(buf_a, buf_b, NSMP) > 0.04f);

    /* SUB-1 LOCK ignores vco3_semi=+19 and locks to -12 */
    ul_vapro_cfg[0].vco3_mode = 1u;
    ul_vapro_cfg[0].vco3_semi = 19;
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_b, NBLK);
    /* SUB-2 LOCK ignores vco3_semi=+19 and locks to -24 */
    ul_vapro_cfg[0].vco3_mode = 2u;
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_c, NBLK);
    check("VCO3 SUB-1 LOCK vs SUB-2 LOCK distinct", rms_diff(buf_b, buf_c, NSMP) > 0.04f);

    /* Isolate VCO3 by setting xmod=64, check pitch ratio SUB-1 vs SUB-2 with VCO1/2 minimal? Check detune beating */
    ul_vapro_cfg[0].vco3_mode = 0u;
    ul_vapro_cfg[0].vco3_semi = 0;
    ul_vapro_cfg[0].vco3_detune = 64u;
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_a, NBLK);
    ul_vapro_cfg[0].vco3_detune = 120u;
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_b, NBLK);
    check("VCO3 detune alters output", rms_diff(buf_a, buf_b, NSMP) > 0.02f);

    /* 2c. VCO3 + legacy Sub + simultaneous independent Noise */
    trk[0].p[P_E3] = 48; /* legacy Sub ON simultaneously */
    ul_vapro_cfg[0].vco3_level = 90u;
    ul_vapro_cfg[0].noise_level = 0u;
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_a, NBLK);

    ul_vapro_cfg[0].noise_level = 110u; /* independent Noise ON simultaneously with Sub + VCO3 */
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_b, NBLK);
    check("VCO3 + Sub + Noise simultaneous active", rms_diff(buf_a, buf_b, NSMP) > 0.03f);

    /* 2d. X-Mod FM (<64) and Ring Mod (>64) even with vco3_level == 0 */
    trk[0].p[P_E3] = 0;
    ul_vapro_cfg[0].noise_level = 0u;
    ul_vapro_cfg[0].vco3_level = 0u;
    ul_vapro_cfg[0].vco3_semi  = 7;
    ul_vapro_cfg[0].vco3_shape = 0u;
    ul_vapro_cfg[0].xmod = 64u; /* OFF */
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_a, NBLK);

    ul_vapro_cfg[0].xmod = 16u; /* VCO3->VCO1 linear FM */
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_b, NBLK);
    check("X-Mod FM (<64) alters VCO1 timbre", rms_diff(buf_a, buf_b, NSMP) > 0.05f);

    ul_vapro_cfg[0].xmod = 127u; /* VCO1*VCO3 Ring Mod */
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice(&trk[0], 0, buf_c, NBLK);
    check("X-Mod Ring (>64) alters VCO1 output", rms_diff(buf_a, buf_c, NSMP) > 0.05f);
    check("X-Mod FM vs Ring distinct", rms_diff(buf_b, buf_c, NSMP) > 0.05f);
    (void)count_pos_zc;
}

/* 3. GR_VAPRO_PRO PG 1..4 Cards, K1..K4 & K5..K8 Knobs, and 480x360 Graph Lint */
static void test_ui_4pages_and_lint(void)
{
    printf("[3] GR_VAPRO_PRO PG 1..4 cards, K1..K8 knobs, and 480x360 UI lint...\n");
    reset_host();
    set_engine_of(&trk[0], ENGI_VAPRO);
    song.sel = 0u;

    int vp_pg = -1;
    for (uint32_t i = 0u; i < NPAGES; i++) {
        if (PAGES[i].graph == GR_VAPRO_PRO) { vp_pg = (int)i; break; }
    }
    check("PAGES[] contains GR_VAPRO_PRO", vp_pg >= 0);

    const char *lb = 0, *u = 0;
    char val[8];
    int32_t ratio = -1;

    /* Check cards on all 4 sub-pages */
    ul_vapro_cfg[0].sub_pg = 0u;
    ul_vapro_ui_card(1u, &lb, val, &u, &ratio);
    check("PG 1 card 1 == WDFDRV", strcmp(lb, "WDFDRV") == 0);

    ul_vapro_cfg[0].sub_pg = 1u;
    ul_vapro_ui_card(1u, &lb, val, &u, &ratio);
    check("PG 2 card 1 == BASS", strcmp(lb, "BASS") == 0);
    ul_vapro_ui_card(2u, &lb, val, &u, &ratio);
    check("PG 2 card 2 == SLOPE", strcmp(lb, "SLOPE") == 0);

    ul_vapro_cfg[0].sub_pg = 2u;
    ul_vapro_ui_card(0u, &lb, val, &u, &ratio);
    check("PG 3 card 0 == V3 ST", strcmp(lb, "V3 ST") == 0);
    ul_vapro_ui_card(1u, &lb, val, &u, &ratio);
    check("PG 3 card 1 == V3 SHP", strcmp(lb, "V3 SHP") == 0);
    ul_vapro_ui_card(2u, &lb, val, &u, &ratio);
    check("PG 3 card 2 == V3 LVL", strcmp(lb, "V3 LVL") == 0);
    ul_vapro_ui_card(3u, &lb, val, &u, &ratio);
    check("PG 3 card 3 == V3 DTN", strcmp(lb, "V3 DTN") == 0);

    ul_vapro_cfg[0].sub_pg = 3u;
    ul_vapro_ui_card(0u, &lb, val, &u, &ratio);
    check("PG 4 card 0 == V2 SHP (LINK)", strcmp(lb, "V2 SHP") == 0 && strcmp(val, "LINK") == 0);
    ul_vapro_ui_card(1u, &lb, val, &u, &ratio);
    check("PG 4 card 1 == NOISE", strcmp(lb, "NOISE") == 0);
    ul_vapro_ui_card(2u, &lb, val, &u, &ratio);
    check("PG 4 card 2 == X-MOD (OFF)", strcmp(lb, "X-MOD") == 0 && strcmp(val, "OFF") == 0);
    ul_vapro_ui_card(3u, &lb, val, &u, &ratio);
    check("PG 4 card 3 == V3 MOD (FREE)", strcmp(lb, "V3 MOD") == 0 && strcmp(val, "FREE") == 0);

    /* K1..K4 knobs on PG 3 & PG 4 */
    ul_vapro_cfg[0].sub_pg = 2u;
    ul_vapro_ui_knob(0u, 3); /* vco3_semi: -12 -> -9 */
    ul_vapro_ui_knob(2u, 5); /* vco3_level: 0 -> 20 */
    check("PG 3 K1/K3 edit vco3_semi & vco3_level", ul_vapro_cfg[0].vco3_semi == -9 && ul_vapro_cfg[0].vco3_level == 20u);

    ul_vapro_cfg[0].sub_pg = 3u;
    ul_vapro_ui_knob(0u, -2); /* vco2_shape: 128 -> 120 */
    ul_vapro_ui_knob(1u, 4);  /* noise_level: 0 -> 16 */
    ul_vapro_ui_knob(2u, -3); /* xmod: 64 -> 52 (FM12) */
    ul_vapro_ui_knob(3u, 1);  /* vco3_mode: 0 -> 1 (SUB-1) */
    check("PG 4 K1..K4 edit vco2_shape/noise/xmod/vco3_mode",
          ul_vapro_cfg[0].vco2_shape == 120u && ul_vapro_cfg[0].noise_level == 16u &&
          ul_vapro_cfg[0].xmod == 52u && ul_vapro_cfg[0].vco3_mode == 1u);

    /* K5..K8 (ul_edit_row2_knob) across sub_pg 0..3 */
    if (vp_pg >= 0) {
        ui.home = 0u;
        ui.layer = 0u;
        ui.page = (uint8_t)vp_pg;
        ul_lay_sync();

        ul_vapro_cfg[0].sub_pg = 0u;
        check("K5 cycles sub_pg 0 -> 1", ul_edit_row2_knob(0u, 1) == 1 && ul_vapro_cfg[0].sub_pg == 1u);
        check("K5 cycles sub_pg 1 -> 2", ul_edit_row2_knob(0u, 1) == 1 && ul_vapro_cfg[0].sub_pg == 2u);
        uint8_t old_nz = ul_vapro_cfg[0].noise_level;
        check("K7 on sub_pg 2 edits noise_level", ul_edit_row2_knob(2u, 2) == 1 && ul_vapro_cfg[0].noise_level == old_nz + 8u);
        check("K5 cycles sub_pg 2 -> 3", ul_edit_row2_knob(0u, 1) == 1 && ul_vapro_cfg[0].sub_pg == 3u);
        int8_t old_st = ul_vapro_cfg[0].vco3_semi;
        check("K6 on sub_pg 3 edits vco3_semi", ul_edit_row2_knob(1u, 2) == 1 && ul_vapro_cfg[0].vco3_semi == old_st + 2);
        check("K5 wraps sub_pg 3 -> 0", ul_edit_row2_knob(0u, 1) == 1 && ul_vapro_cfg[0].sub_pg == 0u);

        /* Render 480x360 UI across all 4 sub-pages with lint instrumentation */
        for (uint32_t sp = 0u; sp < 4u; sp++) {
            ul_vapro_cfg[0].sub_pg = (uint8_t)sp;
            lint_ink = lint_oob = lint_ovl = 0u;
            lint_max_w = 480; lint_max_h = 360;
            lint_active = 1;
            lcd_fill(0, 0, 480u, 360u, T_BG);
            ui.force = 1;
            ui_draw();
            lint_active = 0;
            printf("  480x360 sub_pg=%u lint=(ink:%u oob:%u ovl:%u)\n", sp, lint_ink, lint_oob, lint_ovl);
            check("GR_VAPRO_PRO 480x360 0 lint errors", lint_ink == 0u && lint_oob == 0u && lint_ovl == 0u);
        }
    }
}

/* 4. ED_CRV op 106 sub 1..5 SysEx Protocol */
static void test_op106_sysex_1_to_5(void)
{
    printf("[4] ED_CRV op 106 sub 1..5 SysEx protocol...\n");
    reset_host();
    set_engine_of(&trk[0], ENGI_VAPRO);
    set_engine_of(&trk[1], ENGI_VAPRO);

    /* sub 1 SET (legacy) on track 1 */
    uint8_t s1[10] = {1u, 1u, 4u, 80u, 32u, 44u, 70u, 100u, 2u, 0u};
    uint32_t n = send_crv(106u, s1, 9u);
    check("op 106 sub 1 legacy SET reply framing", n == 18u && host_wire[5] == 106u && host_wire[6] == 1u && host_wire[7] == 4u);
    check("op 106 sub 1 set sub_pg=2 & wdf_drive=80", ul_vapro_cfg[1].sub_pg == 2u && ul_vapro_cfg[1].wdf_drive == 80u);

    /* sub 3 MASK */
    uint8_t s3[1] = {3u};
    n = send_crv(106u, s3, 1u);
    check("op 106 sub 3 MASK framing", n == 13u && host_wire[5] == 106u && host_wire[6] == 3u && (host_wire[7] & 0x0Fu) == 0x0Fu);

    /* sub 4 SET Tri-VCO on track 1 (independent vco2_shape=96, link=0, vco3_semi=-7 => 17, vco3_mode=2) */
    uint8_t s4[11] = {4u, 1u, 96u, 0u, 40u, 17u, 72u, 105u, 48u, 112u, 2u};
    n = send_crv(106u, s4, 11u);
    check("op 106 sub 4 reply is 19-byte sub 5 format (25B wire)", n == 25u && host_wire[5] == 106u && host_wire[6] == 5u && host_wire[7] == 1u);
    check("op 106 sub 4 stored Tri-VCO fields",
          ul_vapro_cfg[1].vco2_shape == 96u && ul_vapro_cfg[1].vco3_shape == 40u &&
          ul_vapro_cfg[1].vco3_semi == -7 && ul_vapro_cfg[1].vco3_detune == 72u &&
          ul_vapro_cfg[1].vco3_level == 105u && ul_vapro_cfg[1].noise_level == 48u &&
          ul_vapro_cfg[1].xmod == 112u && ul_vapro_cfg[1].vco3_mode == 2u);

    /* sub 5 QUERY on track 1 */
    uint8_t s5[2] = {5u, 1u};
    n = send_crv(106u, s5, 2u);
    check("op 106 sub 5 QUERY returns full 19B payload",
          n == 25u && host_wire[5] == 106u && host_wire[6] == 5u && host_wire[7] == 1u &&
          host_wire[8] == 4u && host_wire[9] == 80u && host_wire[10] == 32u &&
          host_wire[11] == 44u && host_wire[12] == 70u && host_wire[13] == 100u &&
          host_wire[14] == 2u && host_wire[15] == 96u && host_wire[16] == 0u &&
          host_wire[17] == 40u && host_wire[18] == 17u && host_wire[19] == 72u &&
          host_wire[20] == 105u && host_wire[21] == 48u && host_wire[22] == 112u &&
          host_wire[23] == 2u);

    /* sub 4 with vco2_link=1 stores 128 and reports link=1 in sub 5 */
    uint8_t s4_lnk[11] = {4u, 1u, 33u, 1u, 64u, 36u, 64u, 80u, 10u, 24u, 0u};
    n = send_crv(106u, s4_lnk, 11u);
    check("op 106 sub 4 vco2_link=1 -> cfg=128 & reply link=1",
          n == 25u && ul_vapro_cfg[1].vco2_shape == 128u &&
          host_wire[15] == 0u && host_wire[16] == 1u && host_wire[18] == 36u &&
          ul_vapro_cfg[1].vco3_semi == 12);

    /* sub 2 RESET restores defaults including Tri-VCO */
    uint8_t s2[2] = {2u, 1u};
    n = send_crv(106u, s2, 2u);
    check("op 106 sub 2 RESET clears Tri-VCO & sub_pg",
          n == 18u && ul_vapro_cfg[1].sub_pg == 0u && ul_vapro_cfg[1].vco2_shape == 128u &&
          ul_vapro_cfg[1].vco3_level == 0u && ul_vapro_cfg[1].xmod == 64u &&
          ul_vapro_cfg[1].noise_level == 0u && ul_vapro_cfg[1].vco3_mode == 0u);
}

int main(void)
{
    printf("=== VA PRO v1.11 Tri-VCO Full-Stack & DSP Test Suite ===\n");
    test_all_36_presets_and_compat();
    test_trivco_dsp_features();
    test_ui_4pages_and_lint();
    test_op106_sysex_1_to_5();
    printf("\nSUMMARY: %u passed, %u failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
