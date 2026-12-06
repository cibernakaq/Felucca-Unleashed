/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Regression & Spectral Verification for DRONE Polyphonic Per-Voice State:
 *   - 1-note, 3-note triad, 4-note chord, and 6-note cluster across all 6 TOPO modes (PAIRS..CELLRG)
 *   - HOLD ON latch, per-note toggle, and HOLD OFF release
 *   - Smooth voice addition/release (no click/thump) and extreme high/low note + param safety
 *   - All 20 DRONE presets + INIT RMS audit (0.10 <= avg_rms <= 0.28, peak < 0.90, 0 NaN, 0 clip)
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
#define FELUCCA_ID "FM-1_112"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) <= (hi) && (n) <= (hi) - (o))
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v1.12"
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

static void reset_all(void)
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
    memset(ul_vitalis_dual, 0, sizeof ul_vitalis_dual);
    memset(ul_lfo_v100, 0, sizeof ul_lfo_v100);
    memset(ul_draw_flt, 0, sizeof ul_draw_flt);
    memset(ul_ins_v100, 0, sizeof ul_ins_v100);
    memset(&ul_scene_mat, 0, sizeof ul_scene_mat);
    memset(ul_user_dsp_cfg, 0, sizeof ul_user_dsp_cfg);
    memset(ul_smat, 0, sizeof ul_smat);
    memset(ul_smat_has, 0, sizeof ul_smat_has);
    memset(drone_st, 0, sizeof drone_st);
    memset(drone_vpt, 0, sizeof drone_vpt);
    fm6_init();
    mi_cld_clear();
    mi_bds_clear();
    mi_wrp_reset(0u);
    mi_wrp_vocoder_reset(0u);
    mi_bsv_rev_init(0u);
    for (i = 0u; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (i = 0u; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk[i].p[P_LEVEL] = (i == 0u) ? 104 : 0;
    }
    song.g[G_BPM] = 120;
    song.master_q12 = MASTER_FULL;
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    ul_blk_id = 1u;
    x0x_off();
    panic_req = 0u;
    transport_req = 0u;
}

static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi)
{
    int32_t warm[2 * CTL];
    set_engine_of(t, e);
    if (pi == PRESET_INIT_SLOT) {
        clean_engine_of(t);
    } else {
        apply_preset_to(t, pi);
    }
    t->engine = t->eng_req;
    mix_block(warm, CTL);
}

static double midi_to_hz(uint8_t note)
{
    return 440.0 * pow(2.0, ((double)note - 69.0) / 12.0);
}

/* Hann-windowed Goertzel/DFT magnitude (normalized to signal scale) at target Hz */
static double dft_mag_at(const float *mono, uint32_t n, double hz)
{
    double w = 2.0 * 3.141592653589793 * hz / (double)FS;
    double re = 0.0, im = 0.0, wsum = 0.0;
    uint32_t i;
    for (i = 0; i < n; i++) {
        double win = 0.5 * (1.0 - cos(2.0 * 3.141592653589793 * (double)i / (double)(n - 1u)));
        double x = (double)mono[i] * win;
        re += x * cos(w * (double)i);
        im -= x * sin(w * (double)i);
        wsum += win;
    }
    if (wsum <= 0.0)
        return 0.0;
    return 2.0 * sqrt(re * re + im * im) / wsum;
}

/* Peak search around +/-1.5 semitones of expected note frequency (handles drift/detune) */
static double peak_near_hz(const float *mono, uint32_t n, double hz)
{
    double best = 0.0;
    int k;
    for (k = -12; k <= 12; k++) {
        double f = hz * pow(2.0, (double)k / (12.0 * 10.0));
        double m = dft_mag_at(mono, n, f);
        if (m > best)
            best = m;
    }
    return best;
}

static void setup_drone_poly(int topo, int spread, int couple, int ch, int drift, int tone, int beat, int hold)
{
    reset_all();
    trk_init_sound(&trk[0], ENGI_DRONE, PRESET_INIT_SLOT);
    trk[0].p[P_VOICE] = V_POLY;
    trk[0].p[P_LEVEL] = 104;
    trk[0].p[P_ATK] = 10;
    trk[0].p[P_DEC] = 80;
    trk[0].p[P_SUS] = 127;
    trk[0].p[P_REL] = 48;
    trk[0].p[P_DETUNE] = 0;
    trk[0].p[P_E0] = (int16_t)spread;
    trk[0].p[P_E1] = (int16_t)couple;
    trk[0].p[P_E2] = (int16_t)topo;
    trk[0].p[P_E3] = (int16_t)ch;
    trk[0].p[P_E4] = (int16_t)drift;
    trk[0].p[P_E5] = (int16_t)tone;
    trk[0].p[P_E6] = (int16_t)beat;
    trk[0].p[P_E7] = (int16_t)hold;
    /* No extra sends/FX so spectral test reads pure DRONE engine */
    trk[0].p[P_DIST] = 0;
    trk[0].p[P_CHOR] = 0;
    trk[0].p[P_DLY] = 0;
    trk[0].p[P_REV] = 0;
}

static int render_chord_check(int topo, const uint8_t *notes, uint32_t nnotes, const char *label)
{
    enum { WARM_BLK = 256, ANAL_BLK = 1024 }; /* 256*32=8192 (~186ms), 1024*32=32768 (~743ms) */
    static float mono[ANAL_BLK * CTL];
    int32_t lr[2 * CTL];
    uint32_t b, i;
    int nan_c = 0, clp_c = 0;
    double sum_sq = 0.0;
    float pk = 0.0f;
    int fail = 0;

    setup_drone_poly(topo, 0, 20, 12, 4, 100, 0, 0);
    for (i = 0; i < nnotes; i++)
        trk_note_on(&trk[0], notes[i], 110u);

    for (b = 0; b < WARM_BLK + ANAL_BLK; b++) {
        ul_blk_id++;
        mix_block(lr, CTL);
        for (i = 0; i < CTL; i++) {
            float l = (float)lr[2u * i] / 32768.0f;
            float r = (float)lr[2u * i + 1u] / 32768.0f;
            float m = 0.5f * (l + r);
            int32_t al = lr[2u * i] < 0 ? -lr[2u * i] : lr[2u * i];
            int32_t ar = lr[2u * i + 1u] < 0 ? -lr[2u * i + 1u] : lr[2u * i + 1u];
            if (!isfinite(l) || !isfinite(r)) {
                nan_c++;
                m = 0.0f;
            }
            if (fabsf(l) >= 0.90f || fabsf(r) >= 0.90f || al > 32767 || ar > 32767)
                clp_c++;
            if (fabsf(l) > pk) pk = fabsf(l);
            if (fabsf(r) > pk) pk = fabsf(r);
            sum_sq += 0.5 * ((double)l * (double)l + (double)r * (double)r);
            if (b >= WARM_BLK)
                mono[(b - WARM_BLK) * CTL + i] = m;
        }
    }

    float rms = (float)sqrt(sum_sq / (double)((WARM_BLK + ANAL_BLK) * CTL));
    double min_note_mag = 1e9, max_note_mag = 0.0;
    for (i = 0; i < nnotes; i++) {
        double f = midi_to_hz(notes[i]);
        double mag = peak_near_hz(mono, ANAL_BLK * CTL, f);
        if (mag < min_note_mag) min_note_mag = mag;
        if (mag > max_note_mag) max_note_mag = mag;
    }

    /* Check for 689 Hz (44100/64) and 1378 Hz (44100/32) block-rate aliasing spikes
     * and check for nnotes*pitch runaway (only when nnotes >= 3 and nnotes*f0 isn't near a played note/harmonic) */
    double alias_689 = dft_mag_at(mono, ANAL_BLK * CTL, (double)FS / 64.0);
    double alias_1378 = dft_mag_at(mono, ANAL_BLK * CTL, (double)FS / 32.0);
    double runaway_mag = 0.0;
    if (nnotes >= 3u) {
        /* Highest note * nnotes would be way above played fundamentals (e.g. 6*349 = 2094 Hz or 3*293.7 = 881 Hz) */
        double f_run = midi_to_hz(notes[nnotes - 1u]) * (double)nnotes;
        if (f_run < (double)FS * 0.45)
            runaway_mag = peak_near_hz(mono, ANAL_BLK * CTL, f_run);
    }

    printf("  topo=%d %-12s rms=%.4f pk=%.4f min_f0=%.4f max_f0=%.4f alias689=%.4f run=%.4f nan=%d clip=%d\n",
           topo, label, rms, pk, min_note_mag, max_note_mag, alias_689, runaway_mag, nan_c, clp_c);

    if (nan_c != 0 || clp_c != 0) {
        printf("  FAIL: NaN or clipping detected!\n");
        fail = 1;
    }
    if (rms < 0.05f || rms > 0.36f) {
        printf("  FAIL: RMS %.4f out of range [0.05, 0.36]\n", rms);
        fail = 1;
    }
    if (min_note_mag < 0.015) {
        printf("  FAIL: Played chord fundamental missing (min_note_mag=%.4f < 0.015)\n", min_note_mag);
        fail = 1;
    }
    if (alias_689 > max_note_mag * 0.35 || alias_1378 > max_note_mag * 0.35) {
        printf("  FAIL: Block-rate aliasing spike detected (689=%.4f, 1378=%.4f vs max_f0=%.4f)\n",
               alias_689, alias_1378, max_note_mag);
        fail = 1;
    }
    if (nnotes >= 3u && runaway_mag > min_note_mag * 0.6) {
        printf("  FAIL: Pitch runaway harmonic spike (run=%.4f vs min_f0=%.4f)\n", runaway_mag, min_note_mag);
        fail = 1;
    }
    return fail;
}

static int test_hold_latch(int topo)
{
    static float mono[512 * CTL];
    int32_t lr[2 * CTL];
    uint32_t b, i;
    int nan_c = 0, clp_c = 0, fail = 0;
    const uint8_t triad[3] = {53u, 57u, 60u}; /* F3, A3, C4 */

    setup_drone_poly(topo, 0, 20, 12, 4, 100, 0, 1); /* HOLD ON */
    for (i = 0; i < 3u; i++) {
        trk_note_on(&trk[0], triad[i], 110u);
        for (b = 0; b < 4u; b++) {
            ul_blk_id++;
            mix_block(lr, CTL);
        }
        trk_note_off(&trk[0], triad[i]);
    }
    /* All 3 notes should remain latched & sounding after note_off */
    for (b = 0; b < 512u; b++) {
        ul_blk_id++;
        mix_block(lr, CTL);
        for (i = 0; i < CTL; i++) {
            float l = (float)lr[2u * i] / 32768.0f;
            float r = (float)lr[2u * i + 1u] / 32768.0f;
            if (!isfinite(l) || !isfinite(r)) nan_c++;
            if (fabsf(l) >= 0.90f || fabsf(r) >= 0.90f) clp_c++;
            mono[b * CTL + i] = 0.5f * (l + r);
        }
    }
    for (i = 0; i < 3u; i++) {
        double mag = peak_near_hz(mono, 512u * CTL, midi_to_hz(triad[i]));
        if (mag < 0.015) {
            printf("  FAIL HOLD topo=%d: latched note %u missing (mag=%.4f)\n", topo, triad[i], mag);
            fail = 1;
        }
    }

    /* Toggle middle note (57) off by pressing it again while HOLD ON */
    trk_note_on(&trk[0], triad[1], 110u);
    trk_note_off(&trk[0], triad[1]);
    for (b = 0; b < 600u; b++) {
        ul_blk_id++;
        mix_block(lr, CTL);
    }
    for (b = 0; b < 512u; b++) {
        ul_blk_id++;
        mix_block(lr, CTL);
        for (i = 0; i < CTL; i++)
            mono[b * CTL + i] = 0.5f * ((float)lr[2u * i] + (float)lr[2u * i + 1u]) / 32768.0f;
    }
    {
        double m0 = peak_near_hz(mono, 512u * CTL, midi_to_hz(triad[0]));
        double m1 = peak_near_hz(mono, 512u * CTL, midi_to_hz(triad[1]));
        double m2 = peak_near_hz(mono, 512u * CTL, midi_to_hz(triad[2]));
        if (m0 < 0.015 || m2 < 0.015 || m1 > m0 * 0.25) {
            printf("  FAIL HOLD toggle topo=%d: m0=%.4f m1=%.4f m2=%.4f\n", topo, m0, m1, m2);
            fail = 1;
        }
    }

    /* Turn HOLD OFF -> drone_block must release remaining latched voices cleanly */
    trk[0].p[P_E7] = 0;
    for (b = 0; b < 1400u; b++) {
        ul_blk_id++;
        mix_block(lr, CTL);
    }
    double tail_sq = 0.0;
    for (b = 0; b < 128u; b++) {
        ul_blk_id++;
        mix_block(lr, CTL);
        for (i = 0; i < 2u * CTL; i++) {
            float s = (float)lr[i] / 32768.0f;
            if (!isfinite(s)) nan_c++;
            tail_sq += (double)s * (double)s;
        }
    }
    float tail_rms = (float)sqrt(tail_sq / (double)(128u * 2u * CTL));
    if (tail_rms > 0.01f || nan_c != 0 || clp_c != 0) {
        printf("  FAIL HOLD release topo=%d: tail_rms=%.4f nan=%d clip=%d\n", topo, tail_rms, nan_c, clp_c);
        fail = 1;
    }
    return fail;
}

static int test_smooth_and_extremes(void)
{
    const uint8_t seq_notes[6] = {53u, 57u, 60u, 64u, 67u, 71u};
    const uint8_t hi_notes[6] = {96u, 100u, 103u, 107u, 108u, 112u};
    const uint8_t lo_notes[3] = {24u, 28u, 31u};
    int32_t lr[2 * CTL];
    uint32_t b, i, step;
    int fail = 0;

    /* 1. Smooth voice addition and release across all 6 topologies */
    for (int topo = 0; topo < 6; topo++) {
        float prev_l = 0.0f, prev_r = 0.0f, max_dl = 0.0f, max_pk = 0.0f;
        int nan_c = 0, clp_c = 0;
        setup_drone_poly(topo, 64, 48, 36, 40, 96, 60, 0);
        for (step = 0; step < 6u; step++) {
            trk_note_on(&trk[0], seq_notes[step], 110u);
            for (b = 0; b < 128u; b++) {
                ul_blk_id++;
                mix_block(lr, CTL);
                for (i = 0; i < CTL; i++) {
                    float l = (float)lr[2u * i] / 32768.0f;
                    float r = (float)lr[2u * i + 1u] / 32768.0f;
                    if (!isfinite(l) || !isfinite(r)) nan_c++;
                    if (fabsf(l) >= 0.90f || fabsf(r) >= 0.90f) clp_c++;
                    if (fabsf(l) > max_pk) max_pk = fabsf(l);
                    if (fabsf(r) > max_pk) max_pk = fabsf(r);
                    if (fabsf(l - prev_l) > max_dl) max_dl = fabsf(l - prev_l);
                    if (fabsf(r - prev_r) > max_dl) max_dl = fabsf(r - prev_r);
                    prev_l = l;
                    prev_r = r;
                }
            }
        }
        for (step = 0; step < 6u; step++) {
            trk_note_off(&trk[0], seq_notes[step]);
            for (b = 0; b < 128u; b++) {
                ul_blk_id++;
                mix_block(lr, CTL);
                for (i = 0; i < CTL; i++) {
                    float l = (float)lr[2u * i] / 32768.0f;
                    float r = (float)lr[2u * i + 1u] / 32768.0f;
                    if (!isfinite(l) || !isfinite(r)) nan_c++;
                    if (fabsf(l) >= 0.90f || fabsf(r) >= 0.90f) clp_c++;
                    if (fabsf(l) > max_pk) max_pk = fabsf(l);
                    if (fabsf(r) > max_pk) max_pk = fabsf(r);
                    if (fabsf(l - prev_l) > max_dl) max_dl = fabsf(l - prev_l);
                    if (fabsf(r - prev_r) > max_dl) max_dl = fabsf(r - prev_r);
                    prev_l = l;
                    prev_r = r;
                }
            }
        }
        printf("  smooth topo=%d max_pk=%.4f max_delta=%.4f nan=%d clip=%d\n",
               topo, max_pk, max_dl, nan_c, clp_c);
        if (nan_c != 0 || clp_c != 0 || max_dl > 0.25f) {
            printf("  FAIL smooth add/release topo=%d\n", topo);
            fail = 1;
        }
    }

    /* 2. Extreme high notes + max SPREAD/COUPLE/CHAR/DRIFT/TONE/BEAT across all 6 topologies */
    for (int topo = 0; topo < 6; topo++) {
        float max_pk = 0.0f;
        int nan_c = 0, clp_c = 0;
        setup_drone_poly(topo, 127, 127, 127, 127, 127, 127, 0);
        for (i = 0; i < 6u; i++)
            trk_note_on(&trk[0], hi_notes[i], 127u);
        for (b = 0; b < 512u; b++) {
            ul_blk_id++;
            mix_block(lr, CTL);
            for (i = 0; i < 2u * CTL; i++) {
                float s = (float)lr[i] / 32768.0f;
                int32_t ab = lr[i] < 0 ? -lr[i] : lr[i];
                if (!isfinite(s)) nan_c++;
                if (fabsf(s) >= 0.90f || ab > 32767) clp_c++;
                if (fabsf(s) > max_pk) max_pk = fabsf(s);
            }
        }
        printf("  extreme_hi topo=%d max_pk=%.4f nan=%d clip=%d\n", topo, max_pk, nan_c, clp_c);
        if (nan_c != 0 || clp_c != 0) {
            printf("  FAIL extreme high notes topo=%d\n", topo);
            fail = 1;
        }
    }

    /* 3. Low notes + max BEAT (phase underflow check) */
    for (int topo = 0; topo < 6; topo++) {
        float max_pk = 0.0f;
        int nan_c = 0, clp_c = 0;
        setup_drone_poly(topo, 0, 64, 64, 32, 96, 127, 0);
        for (i = 0; i < 3u; i++)
            trk_note_on(&trk[0], lo_notes[i], 110u);
        for (b = 0; b < 256u; b++) {
            ul_blk_id++;
            mix_block(lr, CTL);
            for (i = 0; i < 2u * CTL; i++) {
                float s = (float)lr[i] / 32768.0f;
                if (!isfinite(s)) nan_c++;
                if (fabsf(s) >= 0.90f) clp_c++;
                if (fabsf(s) > max_pk) max_pk = fabsf(s);
            }
        }
        if (nan_c != 0 || clp_c != 0) {
            printf("  FAIL extreme low+BEAT topo=%d pk=%.4f nan=%d clip=%d\n", topo, max_pk, nan_c, clp_c);
            fail = 1;
        }
    }
    return fail;
}

static int test_drone_presets_rms(void)
{
    enum { NBLK = 1378 };
    const engine_t *eng = ENGINES[ENGI_DRONE];
    uint32_t np = preset_shown(ENGI_DRONE) + eng_init_extra(ENGI_DRONE);
    uint32_t idx, b, i;
    float min_r = 1e9f, max_r = 0.0f, max_pk = 0.0f;
    double sum_r = 0.0;
    int fail = 0;

    printf("\n=== DRONE 20-Preset + INIT RMS Check (N=%u, P_LEVEL=104) ===\n", (unsigned)np);
    for (idx = 0u; idx < np; idx++) {
        uint32_t pi = (idx >= preset_shown(ENGI_DRONE)) ? PRESET_INIT_SLOT : idx;
        int32_t lr[2 * CTL];
        double sum_sq = 0.0;
        float pk = 0.0f;
        int nan_c = 0, clp_c = 0;

        reset_all();
        trk_init_sound(&trk[0], ENGI_DRONE, pi);
        trk_note_on(&trk[0], 60u, 110u);
        for (b = 0u; b < NBLK; b++) {
            ul_blk_id++;
            mix_block(lr, CTL);
            for (i = 0u; i < 2u * CTL; i++) {
                float s = (float)lr[i] / 32768.0f;
                int32_t ab = lr[i] < 0 ? -lr[i] : lr[i];
                if (!isfinite(s)) { nan_c++; continue; }
                if (fabsf(s) >= 0.90f || ab > 32767) clp_c++;
                if (fabsf(s) > pk) pk = fabsf(s);
                sum_sq += (double)s * (double)s;
            }
        }
        float rms = (float)sqrt(sum_sq / (double)(NBLK * 2u * CTL));
        printf("  [%2u] %-12s rms=%.4f pk=%.4f nan=%d clip=%d\n",
               (unsigned)idx, (pi == PRESET_INIT_SLOT) ? "INIT" : eng->presets[pi].name,
               rms, pk, nan_c, clp_c);
        if (rms < min_r) min_r = rms;
        if (rms > max_r) max_r = rms;
        if (pk > max_pk) max_pk = pk;
        sum_r += (double)rms;
        if (nan_c || clp_c || rms < 0.08f || rms > 0.36f)
            fail = 1;
    }
    float avg_r = (float)(sum_r / (double)np);
    printf("DRONE PRESETS SUMMARY: min=%.4f avg=%.4f max=%.4f max_pk=%.4f\n", min_r, avg_r, max_r, max_pk);
    if (avg_r < 0.10f || avg_r > 0.28f || max_pk >= 0.90f) {
        printf("FAIL: DRONE AVG_RMS %.4f outside [0.10, 0.28] or max_pk %.4f >= 0.90\n", avg_r, max_pk);
        fail = 1;
    }
    return fail;
}

int main(void)
{
    static const uint8_t n1[1] = {53u};                        /* F3: 174.61 Hz */
    static const uint8_t n3[3] = {53u, 57u, 60u};              /* F3, A3, C4 */
    static const uint8_t n4[4] = {53u, 57u, 60u, 64u};         /* Fmaj7 */
    static const uint8_t n6[6] = {53u, 55u, 57u, 58u, 60u, 62u}; /* 6-note cluster */
    int fail = 0;

    printf("=== DRONE Polyphonic Spectral & Anti-Squeal Verification ===\n");
    for (int topo = 0; topo < 6; topo++) {
        fail |= render_chord_check(topo, n1, 1u, "1-note");
        fail |= render_chord_check(topo, n3, 3u, "3-note triad");
        fail |= render_chord_check(topo, n4, 4u, "4-note chord");
        fail |= render_chord_check(topo, n6, 6u, "6-note clust");
    }

    printf("\n=== DRONE HOLD ON Polyphonic Latch / Toggle / Release ===\n");
    for (int topo = 0; topo < 6; topo++) {
        if (test_hold_latch(topo))
            fail = 1;
        else
            printf("  HOLD topo=%d PASS\n", topo);
    }

    printf("\n=== DRONE Smooth Voice Add/Release & Extreme Safety ===\n");
    fail |= test_smooth_and_extremes();
    fail |= test_drone_presets_rms();

    if (fail) {
        printf("\nOVERALL: FAIL\n");
        return 1;
    }
    printf("\nOVERALL: PASS\n");
    return 0;
}
