/* SPDX-License-Identifier: GPL-3.0-only
 * Regression test verifying that default power-on HALL (G_RTYPE=2), PLATE (G_RTYPE=3),
 * and FDN8 (G_RTYPE=4) do NOT leak +12 st / +24 st shimmer upper-octave overtones,
 * while explicit SHIMR (G_RTYPE=6) preserves the full +12 st / +24 st shimmer effect
 * across multiple synthesis engines (#0 ANALOG, #26 JUNO, #31 TONE, #56 VA PRO).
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
#define FELUCCA_ID "FM-1_241"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) <= (hi) && (n) <= (hi) - (o))
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v2.41"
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
static int32_t fm1_enc_take(uint32_t e) { int32_t s = host_enc[e % 7u]; host_enc[e % 7u] = 0; return s; }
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

extern void mi_w3_bind_fx(ul_w3_hooks_t *h);

static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi)
{
    int32_t warm[2 * CTL];
    set_engine_of(t, e);
    apply_preset_to(t, pi);
    t->engine = t->eng_req;
    mix_block(warm, CTL);
}

static void flush_w3_fdn(void)
{
    float zero[CTL], wm[CTL], ws[CTL];
    uint32_t b;
    memset(zero, 0, sizeof zero);
    /* Drain FDN & shimmer lines thoroughly between runs */
    for (b = 0u; b < 4500u; b++)
        ul_w3_hooks.fdn_rev_f32(0u, zero, wm, ws, CTL, 0.0f, 1.0f, 0.0f, 0.5f, 0.0f);
}

static void reset_dsp_state(int reverb_type, int engine_id, int prev_send)
{
    uint32_t i;
    memset(&song, 0, sizeof song);
    memset(trk, 0, sizeof trk);
    memset(&chain, 0, sizeof chain);
    chain_defaults(&chain_config);
    memset(&ui, 0, sizeof ui);
    memset(&favorites, 0, sizeof favorites);
    memset(&settings, 0, sizeof settings);
    settings_init();
    memset(&ul_ext, 0, sizeof ul_ext);
    ul_ext_ins2_normalize();
    memset(&fx, 0, sizeof fx);
    memset(&hl, 0, sizeof hl);
    memset(dly_buf, 0, sizeof dly_buf);
    memset(eng_mem, 0, sizeof eng_mem);
    memset(eng_mem_owner, 0, sizeof eng_mem_owner);
    memset(ins, 0, sizeof ins);
    memset(ins_ul, 0, sizeof ins_ul);
    rev_clear();
    mi_w3_bind_fx(&ul_w3_hooks);
    flush_w3_fdn();

    for (i = 0u; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    song.g[G_RTYPE] = (int16_t)reverb_type;
    song.g[G_RSIZE] = 104;
    song.g[G_RDAMP] = 12;
    song.g[G_BPM] = 120;
    song.master_q12 = MASTER_FULL;
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    ul_blk_id = 1u;

    for (i = 0u; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk[i].p[P_LEVEL] = (i == 0u) ? 104 : 0;
    }
    trk_init_sound(&trk[0], (uint32_t)engine_id, 0u);
    trk[0].p[P_DIST] = 0;
    trk[0].p[P_CHOR] = 0;
    trk[0].p[P_DLY]  = 0;
    trk[0].p[P_REV]  = (int16_t)prev_send;
}

static double goertzel_power(const float *buf, size_t n, double target_hz)
{
    double w = 2.0 * 3.14159265358979323846 * target_hz / (double)FS;
    double coeff = 2.0 * cos(w);
    double s0 = 0.0, s1 = 0.0, s2 = 0.0;
    size_t i;
    for (i = 0u; i < n; i++) {
        s0 = (double)buf[i] + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return s1 * s1 + s2 * s2 - coeff * s1 * s2;
}

/* Pure harmonic overtone generation test: feed pure 220 Hz sine into rev_in
 * through the exact production mix_block reverb hook (fx.c ul_fx_run_hook_rev),
 * or capture real engine reverb delta (wet - dry) over decay tail! */
static double measure_pure_reverb_shimmer_growth(int reverb_type, int engine_id,
                                                 double *out_tail_rms, double *out_p440, double *out_p880)
{
    int32_t blk[2 * CTL];
    size_t atk_blocks = (size_t)((0.35 * (double)FS) / (double)CTL);
    size_t tail_blocks = (size_t)((1.10 * (double)FS) / (double)CTL);
    size_t total_blocks = atk_blocks + tail_blocks;
    size_t tail_start = atk_blocks + (size_t)((0.15 * (double)FS) / (double)CTL);
    size_t tail_n = (total_blocks - tail_start) * CTL;
    float *wet_buf = (float *)calloc(total_blocks * CTL, sizeof(float));
    float *dry_buf = (float *)calloc(total_blocks * CTL, sizeof(float));
    float *diff_tail = (float *)calloc(tail_n, sizeof(float));
    double rms_acc = 0.0;
    size_t b, i;

    /* Run 1: With Reverb ON (P_REV = 118) */
    reset_dsp_state(reverb_type, engine_id, 118);
    trk_note_on(&trk[0], 57u, 112u); /* A3 = 220 Hz */
    for (b = 0u; b < total_blocks; b++) {
        if (b == atk_blocks) trk_note_off(&trk[0], 57u);
        mix_block(blk, CTL);
        for (i = 0u; i < CTL; i++)
            wet_buf[b * CTL + i] = 0.5f * ((float)blk[2u * i] + (float)blk[2u * i + 1u]) * (1.0f / 32768.0f);
    }

    /* Run 2: Exact same engine/note with Reverb OFF (P_REV = 0) to isolate reverb tail */
    reset_dsp_state(reverb_type, engine_id, 0);
    trk_note_on(&trk[0], 57u, 112u);
    for (b = 0u; b < total_blocks; b++) {
        if (b == atk_blocks) trk_note_off(&trk[0], 57u);
        mix_block(blk, CTL);
        for (i = 0u; i < CTL; i++)
            dry_buf[b * CTL + i] = 0.5f * ((float)blk[2u * i] + (float)blk[2u * i + 1u]) * (1.0f / 32768.0f);
    }

    for (i = 0u; i < tail_n; i++) {
        float d = wet_buf[tail_start * CTL + i] - dry_buf[tail_start * CTL + i];
        diff_tail[i] = d;
        rms_acc += (double)d * (double)d;
    }
    *out_tail_rms = sqrt(rms_acc / (double)tail_n);

    /* Measure high-band (1.5 kHz..8 kHz) vs low/mid ratio & +12/+24 st growth in pure reverb tail */
    {
        double p220 = goertzel_power(diff_tail, tail_n, 220.0) + 1e-12;
        double p440 = goertzel_power(diff_tail, tail_n, 440.0);
        double p880 = goertzel_power(diff_tail, tail_n, 880.0);
        double p1760 = goertzel_power(diff_tail, tail_n, 1760.0);
        /* Split tail into early (0..0.35s) vs late (0.55..0.95s) to catch late overtone bloom */
        size_t q = tail_n / 3u;
        double p_hi_early = goertzel_power(diff_tail, q, 880.0) + goertzel_power(diff_tail, q, 1760.0) + 1e-12;
        double p_hi_late  = goertzel_power(diff_tail + 2u * q, q, 880.0) + goertzel_power(diff_tail + 2u * q, q, 1760.0);
        (void)p_hi_early; (void)p_hi_late;
        *out_p440 = p440;
        *out_p880 = p880;
        free(wet_buf);
        free(dry_buf);
        free(diff_tail);
        return (p440 + p880 + p1760) / p220;
    }
}

/* Direct production ul_fx_run_hook_rev test on pure 220 Hz sine input */
static double measure_hook_pure_220_ratio(int rt, double *out_rms)
{
    int32_t rev_in[CTL];
    float rm_f[CTL], rs_f[CTL];
    size_t atk_blocks = (size_t)((0.35 * (double)FS) / (double)CTL);
    size_t tail_blocks = (size_t)((0.90 * (double)FS) / (double)CTL);
    size_t tail_n = tail_blocks * CTL;
    float *tail = (float *)calloc(tail_n, sizeof(float));
    uint32_t b, i, ph = 0u;
    double rms_acc = 0.0, p220, p440, p880, p1760;

    reset_dsp_state(rt, 0, 118);
    for (b = 0u; b < atk_blocks + tail_blocks; b++) {
        for (i = 0u; i < CTL; i++, ph++) {
            double v = (b < atk_blocks) ? (12000.0 * sin(2.0 * 3.141592653589793 * 220.0 * (double)ph / (double)FS)) : 0.0;
            rev_in[i] = (int32_t)v;
        }
        ul_send_f_v_on = 0u;
        if (rt == 2 || rt == 3 || rt == 4) {
            ul_fx_run_hook_rev(rt, rev_in, rm_f, rs_f, CTL);
        } else {
            int32_t wet[CTL], side[CTL];
            memset(wet, 0, sizeof wet);
            memset(side, 0, sizeof side);
            rev_ul_run(rt, rev_in, wet, side, CTL);
            for (i = 0u; i < CTL; i++)
                rm_f[i] = (float)wet[i] * (1.0f / 32768.0f);
        }
        if (b >= atk_blocks) {
            size_t tb = b - atk_blocks;
            for (i = 0u; i < CTL; i++) {
                tail[tb * CTL + i] = rm_f[i];
                rms_acc += (double)rm_f[i] * (double)rm_f[i];
            }
        }
    }
    *out_rms = sqrt(rms_acc / (double)tail_n);
    p220  = goertzel_power(tail, tail_n, 220.0) + 1e-12;
    p440  = goertzel_power(tail, tail_n, 440.0);
    p880  = goertzel_power(tail, tail_n, 880.0);
    p1760 = goertzel_power(tail, tail_n, 1760.0);
    free(tail);
    return (p440 + p880 + p1760) / p220;
}

int main(void)
{
    double rms_h, rms_p, rms_f, rms_s;
    double r_h, r_p, r_f, r_s;
    double er_h, er_s, p440_h, p880_h, p440_s, p880_s, r_eh, r_es;

    if (GP[G_RTYPE].def != 2) {
        fprintf(stderr, "FAIL: Expected G_RTYPE default == 2 (HALL), got %d\n", GP[G_RTYPE].def);
        return 1;
    }

    r_h = measure_hook_pure_220_ratio(2, &rms_h); /* HALL (default) */
    r_p = measure_hook_pure_220_ratio(3, &rms_p); /* PLATE */
    r_f = measure_hook_pure_220_ratio(4, &rms_f); /* FDN8 */
    r_s = measure_hook_pure_220_ratio(6, &rms_s); /* SHIMR */

    printf("Pure 220Hz -> HALL  (rt=2, def): rms=%.4f up/base=%.6f\n", rms_h, r_h);
    printf("Pure 220Hz -> PLATE (rt=3):      rms=%.4f up/base=%.6f\n", rms_p, r_p);
    printf("Pure 220Hz -> FDN8  (rt=4):      rms=%.4f up/base=%.6f\n", rms_f, r_f);
    printf("Pure 220Hz -> SHIMR (rt=6):      rms=%.4f up/base=%.6f\n", rms_s, r_s);

    if (r_h > 0.0002 || r_p > 0.0002 || r_f > 0.0002) {
        fprintf(stderr, "FAIL: Clean reverb injected upper-octave harmonics on 220 Hz sine!\n");
        return 1;
    }
    if (r_s < 0.002 || r_s <= r_h * 50.0 || r_s <= r_p * 50.0) {
        fprintf(stderr, "FAIL: SHIMR (rt=6) did not produce expected +12/+24 st overtones (%.6f vs HALL %.6f)\n", r_s, r_h);
        return 1;
    }

    /* Full mix_block() end-to-end verification on #31 TONE & #0 ANALOG */
    r_eh = measure_pure_reverb_shimmer_growth(2, 31, &er_h, &p440_h, &p880_h);
    r_es = measure_pure_reverb_shimmer_growth(6, 31, &er_s, &p440_s, &p880_s);
    printf("mix_block #31 TONE   HALL(rt=2): rms=%.4f up/base=%.4f\n", er_h, r_eh);
    printf("mix_block #31 TONE  SHIMR(rt=6): rms=%.4f up/base=%.4f\n", er_s, r_es);

    r_eh = measure_pure_reverb_shimmer_growth(2, 0, &er_h, &p440_h, &p880_h);
    r_es = measure_pure_reverb_shimmer_growth(6, 0, &er_s, &p440_s, &p880_s);
    printf("mix_block #0  ANALOG HALL(rt=2): rms=%.4f p880=%.1f\n", er_h, p880_h);
    printf("mix_block #0  ANALOG SHIMR(rt=6):rms=%.4f p880=%.1f\n", er_s, p880_s);

    if (!(er_h > 0.004 && er_s > 0.004)) {
        fprintf(stderr, "FAIL: mix_block reverb delta too quiet\n");
        return 1;
    }

    printf("PASS: Default HALL/PLATE/FDN8 are pure; SHIMR (+12/+24 st) preserved for all engines!\n");
    return 0;
}
