/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Lote 3 Carril 3A+3B: Automated DSP Stress Test, Chirp/Click Detector &
 * Dropouts Harness against Felucca's real audio engine (audio_block, 44.1 kHz,
 * 64-sample blocks = 2 x CTL).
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
#define FELUCCA_VERSION "STRESS"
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

/* Real audio.c ISR block path (with minimal DMA/timer stubs) */
#define FM1_AUDIO_HALF 0x80u
#define FM1_TICKS_PER_US 1u
static volatile uint32_t t5_nested_ticks;
static uint32_t fm1_ticks(void) { return 0; }
static uint8_t fm1_audio_pending(void) { return FM1_AUDIO_HALF; }
static void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static uint32_t fm1_audio_free_half(void) { return 0; }
static void fm1_audio_ack_half(void) {}
static void fm1_audio_init(int32_t *b, uint32_t n, void (*isr)(void), uint32_t p)
{
    (void)b; (void)n; (void)isr; (void)p;
}
void isr_alnk0(void) {}
#define FELUCCA_UAC 0
#include "../firmware/src/audio.c"

/* HAL & UI stubs for ui.c (set_engine_of, apply_preset_to) */
#define FM1_NCOL 11u
static const int8_t FM1_KEYMAP[6][FM1_NCOL];
static uint8_t fm1_led[FM1_NCOL], fm1_led_dim[FM1_NCOL], fm1_led_breath[FM1_NCOL], fm1_led_mid[FM1_NCOL];
static void fm1_led_dim_level(uint32_t lo) { (void)lo; }
static int fm1_led_anim_on(void) { return 0; }
static void fm1_led_idle_start(uint32_t glow) { (void)glow; }
static int fm1_led_idle_on(void) { return 0; }
static void fm1_led_anim_stop(void) {}
static uint32_t fm1_input_edges(int x) { (void)x; return 0u; }
static uint32_t fm1_input_note_edges(void) { return 0u; }
static int32_t fm1_enc_take(uint32_t e) { (void)e; return 0; }
static void fm1_wdt_feed(void) {}
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
static void fm1_enter_update(const uint8_t *parm) { (void)parm; }
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    (void)x; (void)y; (void)w; (void)h; (void)c;
}
static void lcd_sync(void) {}
static void lcd_power(uint32_t s) { (void)s; }
static void lcd_wake_now(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    (void)x; (void)y; (void)w; (void)h; (void)p;
}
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
#include "../firmware/bsp/chip/ota.c"
#include "../firmware/src/ota_hw.c"
#include "../firmware/src/editor.c"

static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi)
{
    set_engine_of(t, e);
    apply_preset_to(t, pi);
    t->engine = t->eng_req;
}

/* ----------------------------------------------------- Stress Metrics --- */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define BLOCK_SAMPLES 64u
#define ATTACK_BLANK_SAMPLES ((uint32_t)(FS * 2u / 1000u)) /* 2 ms = 88 samples */
#define WIN5MS_SAMPLES ((uint32_t)(FS * 5u / 1000u))       /* 5 ms = 220 samples */

typedef struct {
    const char *name;
    uint32_t total_samples;
    uint32_t total_blocks64;
    double   max_dx;             /* outside first 2 ms of new note attack */
    double   raw_max_dx;         /* across ALL samples (diagnostic) */
    uint32_t jumps_020;          /* |dx| > 0.20 outside 2 ms attack */
    uint32_t jumps_035;          /* |dx| > 0.35 outside 2 ms attack */
    uint32_t raw_jumps_020;      /* |dx| > 0.20 all samples */
    uint32_t raw_jumps_035;      /* |dx| > 0.35 all samples */
    uint32_t nan_inf_count;
    uint32_t hard_clips;         /* |s| >= 0.999 */
    uint32_t dropouts;           /* RMS drop > 18 dB across adjacent 5 ms while notes hold */
    double   peak;
    double   rms_sum_sq;
    double   cpu_avg_us;
    double   cpu_max_us;
    double   cpu_budget_pct;     /* avg_us / (64 / 44100 * 1e6) * 100 */
    /* internal state */
    double   prev_l, prev_r;
    int      has_prev;
    uint32_t attack_blank;
    uint32_t win_n;
    double   win_sq;
    double   prev_win_rms;
    int      prev_win_valid;
    uint32_t hold_samples;
    /* first few glitch diagnostics */
    uint32_t diag_n;
    uint32_t diag_smp[6];
    double   diag_dx[6];
    int      trace_glitches;
} stress_stats_t;

static LARGE_INTEGER g_qpf;

static void stats_init(stress_stats_t *st, const char *name)
{
    memset(st, 0, sizeof *st);
    st->name = name;
}

static void stats_note_attack(stress_stats_t *st)
{
    st->attack_blank = ATTACK_BLANK_SAMPLES;
}

static void stats_reset_hold_win(stress_stats_t *st)
{
    st->win_n = 0u;
    st->win_sq = 0.0;
    st->prev_win_valid = 0;
    st->hold_samples = 0u;
}

static void stats_feed_block64(stress_stats_t *st, const int32_t *out64, double elapsed_us, int notes_held)
{
    uint32_t i;
    const double scale = 1.0 / (32768.0 * (double)(1 << OUT_SHIFT));
    st->total_blocks64++;
    st->cpu_avg_us += elapsed_us;
    if (elapsed_us > st->cpu_max_us)
        st->cpu_max_us = elapsed_us;

    for (i = 0; i < BLOCK_SAMPLES; i++) {
        int32_t il = out64[2u * i];
        int32_t ir = out64[2u * i + 1u];
        double l = (double)il * scale;
        double r = (double)ir * scale;
        double al, ar;

        if (!isfinite(l) || !isfinite(r) || il == INT32_MIN || ir == INT32_MIN) {
            st->nan_inf_count++;
            l = 0.0;
            r = 0.0;
        }
        al = fabs(l);
        ar = fabs(r);
        if (al > st->peak) st->peak = al;
        if (ar > st->peak) st->peak = ar;
        if (al >= 0.999 || ar >= 0.999)
            st->hard_clips++;
        st->rms_sum_sq += 0.5 * (l * l + r * r);

        if (st->has_prev) {
            double dl = fabs(l - st->prev_l);
            double dr = fabs(r - st->prev_r);
            double dx = dl > dr ? dl : dr;
            if (dx > st->raw_max_dx)
                st->raw_max_dx = dx;
            if (dx > 0.20) st->raw_jumps_020++;
            if (dx > 0.35) st->raw_jumps_035++;

            if (st->attack_blank > 0u) {
                st->attack_blank--;
            } else {
                if (dx > st->max_dx)
                    st->max_dx = dx;
                if (dx > 0.20 || (st->trace_glitches == 2 && (st->total_samples < 36u || (st->total_samples >= 11020u && st->total_samples <= 11032u)))) {
                    if (dx > 0.20) st->jumps_020++;
                    if (st->trace_glitches && st->diag_n < 60u) {
                        printf("    [TRACE %s] smp=%u L=%.4f->%.4f R=%.4f->%.4f dx=%.4f eng=%u req=%u xf=%u/%u\n",
                               st->name, st->total_samples, st->prev_l, l, st->prev_r, r, dx,
                               trk[0].engine, trk[0].eng_req, trk[0].xf_on, trk[0].xf);
                    }
                    if (dx > 0.20 && st->diag_n < 6u) {
                        st->diag_smp[st->diag_n] = st->total_samples;
                        st->diag_dx[st->diag_n] = dx;
                        st->diag_n++;
                    }
                }
                if (dx > 0.35)
                    st->jumps_035++;
            }
        }
        st->prev_l = l;
        st->prev_r = r;
        st->has_prev = 1;

        if (notes_held) {
            st->hold_samples++;
            if (st->hold_samples > FS / 50u) { /* skip initial 20 ms attack ramp */
                st->win_sq += 0.5 * (l * l + r * r);
                st->win_n++;
                if (st->win_n >= WIN5MS_SAMPLES) {
                    double cur_rms = sqrt(st->win_sq / (double)WIN5MS_SAMPLES);
                    if (st->prev_win_valid && st->prev_win_rms > 0.002) {
                        if (cur_rms < st->prev_win_rms * 0.12589254) /* -18 dB */
                            st->dropouts++;
                    }
                    st->prev_win_rms = cur_rms;
                    st->prev_win_valid = 1;
                    st->win_n = 0u;
                    st->win_sq = 0.0;
                }
            }
        } else {
            stats_reset_hold_win(st);
        }

        st->total_samples++;
    }
}

static void stats_finish_and_print(stress_stats_t *st)
{
    double avg_us = st->total_blocks64 ? st->cpu_avg_us / (double)st->total_blocks64 : 0.0;
    double blk_budget_us = (double)BLOCK_SAMPLES * 1000000.0 / (double)FS;
    double rms = st->total_samples ? sqrt(st->rms_sum_sq / (double)st->total_samples) : 0.0;
    st->cpu_avg_us = avg_us;
    st->cpu_budget_pct = (avg_us / blk_budget_us) * 100.0;
    printf("  %-44s | max_dx=%.4f (raw=%.4f) | j>0.20=%4u (raw=%4u) | j>0.35=%3u (raw=%3u) | clip=%5u | nan=%u | drop=%2u | pk=%.4f rms=%.4f | cpu=%.1fus (max=%.1fus, %.2f%%)\n",
           st->name,
           st->max_dx, st->raw_max_dx,
           st->jumps_020, st->raw_jumps_020,
           st->jumps_035, st->raw_jumps_035,
           st->hard_clips, st->nan_inf_count, st->dropouts,
           st->peak, rms,
           st->cpu_avg_us, st->cpu_max_us, st->cpu_budget_pct);
    if (st->diag_n > 0u) {
        uint32_t k;
        printf("    first glitches (outside 2ms attack):");
        for (k = 0; k < st->diag_n; k++)
            printf(" [smp=%u (t=%.3fs) dx=%.4f]", st->diag_smp[k], (double)st->diag_smp[k] / (double)FS, st->diag_dx[k]);
        printf("\n");
    }
}

/* -------------------------------------------------- Engine Reset & Run --- */
static void reset_engine_state(void)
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

    /* Reset DSP / FX / Pools */
    memset(eng_mem, 0, sizeof eng_mem);
    memset(eng_mem_owner, 0, sizeof eng_mem_owner);
    memset(dly_buf, 0, sizeof dly_buf);
    memset(cho_buf, 0, sizeof cho_buf);
    memset(rev_comb, 0, sizeof rev_comb);
    memset(&rev_u, 0, sizeof rev_u);
    memset(&hl, 0, sizeof hl);
    memset(&fx, 0, sizeof fx);
    memset(ins, 0, sizeof ins);
    memset(ins_ul, 0, sizeof ins_ul);
    memset(ins_ul_side, 0, sizeof ins_ul_side);
    memset(ins_ul_sd, 0, sizeof ins_ul_sd);
    memset(ins_ul_line, 0, sizeof ins_ul_line);
    memset(ul_ins6_st, 0, sizeof ul_ins6_st);
    memset(&duell_bbd, 0, sizeof duell_bbd);
    memset(&duell_rlc, 0, sizeof duell_rlc);
    memset(&duell_aw, 0, sizeof duell_aw);
    duell_bm_lp = 0;
    memset(&duell_fl, 0, sizeof duell_fl);
    memset(&qgd, 0, sizeof qgd);
    memset(&afb, 0, sizeof afb);
    memset(&rv, 0, sizeof rv);
    rv.size = -1;
    rv.damp = -1;
    rev_ul_clear();
    lim_env = LIM_T;
    dc_l = dc_r = dce_l = dce_r = 0;
    lc_l1 = lc_l2 = lc_r1 = lc_r2 = 0;
    memset(lce, 0, sizeof lce);
    memset(&pf, 0, sizeof pf);
    memset(&clk, 0, sizeof clk);
    click_mode = CLICK_OFF;
    click_req = 0;
    fx_all_off = 0;
    fx_lowcut = 0;
    fx_usb_fixed = 0;
    ul_duck_gain = 32768;

    memset(&ul_ext, 0, sizeof ul_ext);
    memset(ul_ins3, 0, sizeof ul_ins3);
    ul_ext_ins2_normalize();
    memset(ul_tape_cfg, 0, sizeof ul_tape_cfg);
    memset(ul_tape_rt, 0, sizeof ul_tape_rt);
    memset(ul_arp_cfg, 0, sizeof ul_arp_cfg);
    memset(ul_arp_rt, 0, sizeof ul_arp_rt);
    memset(ul_lv_cfg, 0, sizeof ul_lv_cfg);
    memset(ul_lv_rt, 0, sizeof ul_lv_rt);
    memset(ul_ar_cfg, 0, sizeof ul_ar_cfg);
    memset(ul_dual_cfg, 0, sizeof ul_dual_cfg);
    memset(ul_mseg_cfg, 0, sizeof ul_mseg_cfg);
    memset(&ul_mlim, 0, sizeof ul_mlim);
    memset(ul_envfol_q15, 0, sizeof ul_envfol_q15);
    memset(sk_dpan_on, 0, sizeof sk_dpan_on);
    memset(sk_dpan_side, 0, sizeof sk_dpan_side);
    memset(midi_ch, 0, sizeof midi_ch);
    memset(midi_notes, 0, sizeof midi_notes);
    memset(midi_owners, 0, sizeof midi_owners);
    memset(midi_bend_q8, 0, sizeof midi_bend_q8);
    memset(midi_bend_target, 0, sizeof midi_bend_target);
    memset(&midi_clock, 0, sizeof midi_clock);
    memset(xf_snap, 0, sizeof xf_snap);
    memset(steal_on, 0, sizeof steal_on);
    memset(steal_sd_on, 0, sizeof steal_sd_on);
    memset(steal_retrim, 0, sizeof steal_retrim);
    mi_r = mi_w = 0;
    midi_in_overflow = 0;
    midi_beat_samples = 0;
    memset(&fm1_in, 0, sizeof fm1_in);
    kb_prev = 0;
    fm1_ms = 0;
    transport_req = 0;
    panic_req = 0;
    voice_kills = 0;
    shed_req = 0;
    shed_over = 0;
    shed_count = 0;

    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    song.master_q12 = MASTER_FULL;
    song.sel = 0;
    fm6_init();
    for (i = 0; i < NTRK; i++) {
        track_defaults(&trk[i]);
        track_defaults_steps(&trk[i]);
        set_engine_of(&trk[i], 0u);
        apply_preset_to(&trk[i], 0u);
        trk[i].engine = trk[i].eng_req;
        eng_mem_claim(&trk[i]);
    }
    panic_req = 0;
    events_block(CTL);
}

static void render_block64(stress_stats_t *st, int notes_held)
{
    int32_t out64[2 * BLOCK_SAMPLES];
    LARGE_INTEGER t0, t1;
    double us;
    QueryPerformanceCounter(&t0);
    audio_block(out64, CTL);
    audio_block(out64 + 2u * CTL, CTL);
    QueryPerformanceCounter(&t1);
    us = (double)(t1.QuadPart - t0.QuadPart) * 1000000.0 / (double)g_qpf.QuadPart;
    fm1_ms = (uint32_t)((uint64_t)(st->total_samples + BLOCK_SAMPLES) * 1000u / FS);
    stats_feed_block64(st, out64, us, notes_held);
}

static void send_midi(uint8_t st, uint8_t d1, uint8_t d2)
{
    uint32_t pkt = ((uint32_t)(st >> 4)) | ((uint32_t)st << 8) | ((uint32_t)(d1 & 127u) << 16) | ((uint32_t)(d2 & 127u) << 24);
    midi_enqueue(pkt, 1u);
}

static void set_fx_dry(track_t *t)
{
    t->p[P_DIST] = 0;
    t->p[P_CHOR] = 0;
    t->p[P_DLY]  = 0;
    t->p[P_REV]  = 0;
}

static void run_blocks64(stress_stats_t *st, uint32_t nblocks, int notes_held)
{
    uint32_t b;
    for (b = 0; b < nblocks; b++)
        render_block64(st, notes_held);
}

/* -------------------------------------------------------- Scenarios --- */
static void run_fm6_pad_suite(int dry)
{
    const char *fx_tag = dry ? "DRY FX(0,0,0,0)" : "DEF FX(0,60,30,70)";
    char title[96];

    /* a.1: Single sustained note (C3=48) */
    {
        stress_stats_t st;
        reset_engine_state();
        set_engine_of(&trk[0], ENGI_FM6);
        apply_preset_to(&trk[0], 4u); /* PAD */
        if (dry) set_fx_dry(&trk[0]);
        panic_req = 0;
        trk[0].engine = trk[0].eng_req;
        eng_mem_claim(&trk[0]);

        snprintf(title, sizeof title, "FM6 PAD 1-note sustain [%s]", fx_tag);
        stats_init(&st, title);
        run_blocks64(&st, 4u, 0);
        stats_note_attack(&st);
        send_midi(0x90u, 48u, 110u);
        run_blocks64(&st, (uint32_t)(1.5 * FS / BLOCK_SAMPLES), 1);
        send_midi(0x80u, 48u, 0u);
        run_blocks64(&st, (uint32_t)(0.8 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&st);
    }

    /* a.2: 4-note chord (C3-E3-G3-B3) */
    {
        stress_stats_t st;
        static const uint8_t ch[4] = {48u, 52u, 55u, 59u};
        uint32_t k;
        reset_engine_state();
        set_engine_of(&trk[0], ENGI_FM6);
        apply_preset_to(&trk[0], 4u);
        if (dry) set_fx_dry(&trk[0]);
        panic_req = 0;
        trk[0].engine = trk[0].eng_req;
        eng_mem_claim(&trk[0]);

        snprintf(title, sizeof title, "FM6 PAD 4-note chord C3-E3-G3-B3 [%s]", fx_tag);
        stats_init(&st, title);
        run_blocks64(&st, 4u, 0);
        stats_note_attack(&st);
        for (k = 0; k < 4u; k++) send_midi(0x90u, ch[k], 110u);
        run_blocks64(&st, (uint32_t)(1.5 * FS / BLOCK_SAMPLES), 1);
        for (k = 0; k < 4u; k++) send_midi(0x80u, ch[k], 0u);
        run_blocks64(&st, (uint32_t)(0.8 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&st);
    }

    /* a.3: Rapid 16th-note sequence at 160 BPM forcing >16 overlapping long-release voices + FM6_POLY=16 steal */
    {
        stress_stats_t st;
        /* 160 BPM -> 16th note = 60/(160*4) = 0.09375 s = 4134 samples ~ 65 blocks of 64 */
        const uint32_t step_blocks = 65u;
        const uint32_t nsteps = 48u;
        uint8_t active_ring[64];
        uint32_t ring_w = 0u, ring_r = 0u, s;
        reset_engine_state();
        song.g[G_BPM] = 160;
        set_engine_of(&trk[0], ENGI_FM6);
        apply_preset_to(&trk[0], 4u);
        if (dry) set_fx_dry(&trk[0]);
        panic_req = 0;
        trk[0].engine = trk[0].eng_req;
        eng_mem_claim(&trk[0]);

        snprintf(title, sizeof title, "FM6 PAD 160BPM >16 steal+sat [%s]", fx_tag);
        stats_init(&st, title);
        for (s = 0; s < nsteps; s++) {
            uint8_t n0 = (uint8_t)(48u + ((s * 5u) % 24u));
            uint8_t n1 = (uint8_t)(n0 + 4u);
            uint8_t n2 = (uint8_t)(n0 + 7u);
            /* Release notes triggered 4 steps ago so 12 notes held + long-release tails > 16! */
            if (s >= 4u) {
                for (uint32_t r = 0; r < 3u; r++)
                    send_midi(0x80u, active_ring[(ring_r++) & 63u], 0u);
            }
            stats_note_attack(&st);
            send_midi(0x90u, n0, 115u);
            send_midi(0x90u, n1, 110u);
            send_midi(0x90u, n2, 105u);
            active_ring[(ring_w++) & 63u] = n0;
            active_ring[(ring_w++) & 63u] = n1;
            active_ring[(ring_w++) & 63u] = n2;
            run_blocks64(&st, step_blocks, 1);
        }
        while (ring_r != ring_w)
            send_midi(0x80u, active_ring[(ring_r++) & 63u], 0u);
        run_blocks64(&st, (uint32_t)(1.0 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&st);
    }

    /* a.4: FM6 PAD 160BPM with 32-voice cross-track steal + BBD chorus + COMP + POLY2 */
    {
        stress_stats_t st;
        const uint32_t step_blocks = 65u;
        const uint32_t nsteps = 48u;
        uint32_t s;
        reset_engine_state();
        song.g[G_BPM] = 160;
        ul_ext.bbd_on = dry ? 0u : 1u;
        song.g[G_DRLVL] = dry ? 0 : 1; /* GLUE comp+lim */
        set_engine_of(&trk[0], ENGI_FM6);
        apply_preset_to(&trk[0], 4u);
        if (dry) set_fx_dry(&trk[0]);
        set_engine_of(&trk[1], ENGI_VAPRO);
        apply_preset_to(&trk[1], 11u);
        trk[0].engine = trk[0].eng_req;
        trk[1].engine = trk[1].eng_req;
        eng_mem_claim(&trk[0]);
        eng_mem_claim(&trk[1]);
        panic_req = 0;

        snprintf(title, sizeof title, "FM6 PAD 32v steal+BBD+COMP [%s]", fx_tag);
        stats_init(&st, title);
        for (uint32_t k = 0; k < 18u; k++)
            send_midi(0x91u, (uint8_t)(36u + k * 2u), 90u);
        run_blocks64(&st, 8u, 1);

        for (s = 0; s < nsteps; s++) {
            uint8_t n0 = (uint8_t)(48u + (s % 24u));
            uint8_t n1 = (uint8_t)(48u + ((s + 7u) % 24u));
            stats_note_attack(&st);
            send_midi(0x90u, n0, 120u);
            send_midi(0x90u, n1, 115u);
            run_blocks64(&st, step_blocks, 1);
            if (s >= 8u && (s % 4u) == 0u)
                send_midi(0x80u, (uint8_t)(48u + ((s - 8u) % 24u)), 0u);
        }
        send_midi(0xB0u, 123u, 0u);
        send_midi(0xB1u, 123u, 0u);
        run_blocks64(&st, (uint32_t)(1.0 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&st);
    }
    /* a.5: Loud held 16-voice saturation + forced in-place steal on FM6 PAD */
    {
        stress_stats_t st;
        uint32_t s;
        reset_engine_state();
        song.g[G_BPM] = 160;
        set_engine_of(&trk[0], ENGI_FM6);
        apply_preset_to(&trk[0], 4u);
        if (dry) set_fx_dry(&trk[0]);
        trk[0].engine = trk[0].eng_req;
        eng_mem_claim(&trk[0]);
        panic_req = 0;

        snprintf(title, sizeof title, "FM6 PAD 16-held loud steal [%s]", fx_tag);
        stats_init(&st, title);
        /* Hold 16 distinct notes for 0.8s so all 16 voices reach full pad sustain */
        for (s = 0; s < 16u; s++)
            send_midi(0x90u, (uint8_t)(48u + s), 120u);
        run_blocks64(&st, (uint32_t)(0.8 * FS / BLOCK_SAMPLES), 1);
        /* Now steal all 16 held voices one by one every 32 ms! */
        for (s = 0; s < 16u; s++) {
            stats_note_attack(&st);
            send_midi(0x90u, (uint8_t)(64u + s), 120u);
            run_blocks64(&st, 22u, 1);
        }
        send_midi(0xB0u, 123u, 0u);
        run_blocks64(&st, (uint32_t)(0.5 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&st);
    }

    /* a.6: FM6 PAD -> FM6 BRASS -> FM6 PAD live preset switch mid-note */
    if (!dry) {
        stress_stats_t st;
        static const uint8_t ch[4] = {48u, 52u, 55u, 59u};
        uint32_t k;
        reset_engine_state();
        set_engine_of(&trk[0], ENGI_FM6);
        apply_preset_to(&trk[0], 4u);
        trk[0].engine = trk[0].eng_req;
        eng_mem_claim(&trk[0]);
        panic_req = 0;

        stats_init(&st, "FM6 PAD->BRASS->PAD live preset switch");
        stats_note_attack(&st);
        for (k = 0; k < 4u; k++) send_midi(0x90u, ch[k], 115u);
        run_blocks64(&st, (uint32_t)(0.7 * FS / BLOCK_SAMPLES), 1);
        apply_preset_to(&trk[0], 3u); /* BRASS mid-note! */
        run_blocks64(&st, (uint32_t)(0.2 * FS / BLOCK_SAMPLES), 0);
        stats_note_attack(&st);
        for (k = 0; k < 4u; k++) send_midi(0x90u, ch[k], 115u);
        run_blocks64(&st, (uint32_t)(0.4 * FS / BLOCK_SAMPLES), 1);
        apply_preset_to(&trk[0], 4u); /* PAD mid-note! */
        run_blocks64(&st, (uint32_t)(0.3 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&st);
    }
}

static void setup_4part_layer(void)
{
    uint32_t i;
    static const uint32_t engs[4] = {ENGI_FM6, ENGI_VAPRO, ENGI_SURGE, ENGI_HYPER8};
    static const uint32_t presets[4] = {4u, 11u, 0u, 0u}; /* FM6 PAD, VA PRO OBX PAD, SURGE, HYPER8 */
    reset_engine_state();
    song.g[G_BPM] = 160;
    song.g[G_SYNC] = PT_LAYER;
    song.g[G_ENGGO] = (int16_t)parts_pack_make(0u, 0x0Fu, 0x01u, 0x02u); /* all 4 tracks layered */
    song.g[G_RTYPE] = 4;  /* FDN8 */
    song.g[G_RSIZE] = 85;
    song.g[G_RDAMP] = 45;
    song.g[G_DMIX]  = 50;
    song.g[G_DFDBK] = 55;
    song.g[G_CDEPTH] = 70;
    song.g[G_CRATE]  = 40;

    for (i = 0; i < 4u; i++) {
        set_engine_of(&trk[i], engs[i]);
        apply_preset_to(&trk[i], presets[i]);
        trk[i].engine = trk[i].eng_req;
        eng_mem_claim(&trk[i]);
        trk[i].p[P_LEVEL] = 96;
        trk[i].p[P_CHOR] = 45;
        trk[i].p[P_DLY]  = 35;
        trk[i].p[P_REV]  = 55;
        /* INSERT 1..3: OTT / TAPE+ / ROTRY */
        trk[i].p[P_ITYPE] = IT_OTT;
        trk[i].p[P_IA] = 64; trk[i].p[P_IB] = 80; trk[i].p[P_IC] = 72; trk[i].p[P_IMIX] = 90;
        ul_ext.ins2[i].type = IT_TAPE2;
        ul_ext.ins2[i].a = 50; ul_ext.ins2[i].b = 64; ul_ext.ins2[i].c = 40; ul_ext.ins2[i].mix = 96;
        ul_ins3[i].type = IT_ROTRY;
        ul_ins3[i].a = 45; ul_ins3[i].b = 70; ul_ins3[i].c = 64; ul_ins3[i].mix = 80;
    }
    panic_req = 0;
    events_block(CTL);
}

static void run_4part_layer_suite(void)
{
    /* b.1: Simultaneous 4-part layer with 6-note overlapping chords + OTT/TAPE+/ROTRY + FDN8/DLY/CHORUS */
    {
        stress_stats_t st;
        static const uint8_t ch1[6] = {48u, 52u, 55u, 59u, 62u, 66u};
        static const uint8_t ch2[6] = {53u, 57u, 60u, 64u, 67u, 71u};
        uint32_t k;
        setup_4part_layer();
        stats_init(&st, "4-Part LAYER 6-note chords + INS1-3 + FDN8");
        run_blocks64(&st, 4u, 0);
        stats_note_attack(&st);
        for (k = 0; k < 6u; k++) send_midi(0x90u, ch1[k], 105u);
        run_blocks64(&st, (uint32_t)(0.8 * FS / BLOCK_SAMPLES), 1);
        /* Overlap second 6-note chord across 4 tracks (=48 voice requests > NVOICE=32 -> cross-track voice steal!) */
        stats_note_attack(&st);
        for (k = 0; k < 6u; k++) send_midi(0x90u, ch2[k], 105u);
        run_blocks64(&st, (uint32_t)(0.8 * FS / BLOCK_SAMPLES), 1);
        for (k = 0; k < 6u; k++) send_midi(0x80u, ch1[k], 0u);
        run_blocks64(&st, (uint32_t)(0.6 * FS / BLOCK_SAMPLES), 1);
        for (k = 0; k < 6u; k++) send_midi(0x80u, ch2[k], 0u);
        run_blocks64(&st, (uint32_t)(1.0 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&st);
    }

    /* b.2: 4-Part LAYER rapid 16th-note sequence at 160 BPM */
    {
        stress_stats_t st;
        const uint32_t step_blocks = 65u;
        const uint32_t nsteps = 32u;
        uint8_t held[32];
        uint32_t hw = 0u, hr = 0u, s;
        setup_4part_layer();
        stats_init(&st, "4-Part LAYER 160BPM rapid seq + INS1-3+FDN8");
        for (s = 0; s < nsteps; s++) {
            uint8_t n0 = (uint8_t)(48u + ((s * 7u) % 24u));
            uint8_t n1 = (uint8_t)(n0 + 4u);
            if (s >= 2u) {
                send_midi(0x80u, held[(hr++) & 31u], 0u);
                send_midi(0x80u, held[(hr++) & 31u], 0u);
            }
            stats_note_attack(&st);
            send_midi(0x90u, n0, 108u);
            send_midi(0x90u, n1, 102u);
            held[(hw++) & 31u] = n0;
            held[(hw++) & 31u] = n1;
            run_blocks64(&st, step_blocks, 1);
        }
        while (hr != hw)
            send_midi(0x80u, held[(hr++) & 31u], 0u);
        run_blocks64(&st, (uint32_t)(0.8 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&st);
    }
}

static void run_engine_sweep_suite(void)
{
    static const uint32_t SWEEP_ENG[] = {
        0u,         /* ANALOG */
        5u,         /* VOICE */
        ENGI_FM6,   /* FM6 */
        ENGI_WAVE,  /* WAVE */
        ENGI_P600,  /* P600 */
        ENGI_DWAVE, /* DWAVE */
        ENGI_PHYS2, /* PHYS2 */
        ENGI_VOXPRO,/* VOXPRO */
        ENGI_PRISM, /* PRISM */
        ENGI_SURGE,  /* SURGE */
        ENGI_HYPER8, /* HYPER8 */
        ENGI_VAPRO,  /* VAPRO */
        ENGI_SEEDS,  /* SEEDS */
        ENGI_FRODHES,/* FRODHES */
        ENGI_BSMONO, /* BS-MONO */
        ENGI_GRIMM,  /* GRIMM */
        ENGI_VITALIS /* VITALIS */
    };
    const uint32_t neng = (uint32_t)(sizeof(SWEEP_ENG) / sizeof(SWEEP_ENG[0]));
    stress_stats_t st;
    uint32_t ei;

    /* b.3: Rapid sweep across engines playing separated notes + dense chords + live set_engine() mid-note */
    reset_engine_state();
    stats_init(&st, "Engine Sweep 13-eng + dense chords + live switch");
    for (ei = 0; ei < neng; ei++) {
        uint32_t eng = SWEEP_ENG[ei];
        uint32_t pi = (eng == ENGI_FM6) ? 4u : 0u;
        static const uint8_t ch[4] = {48u, 52u, 55u, 60u};
        uint32_t k;
        stress_stats_t est;
        char ename[64];
        snprintf(ename, sizeof ename, "  sweep[%u:%s]", eng, ENGINES[eng]->name);
        stats_init(&est, ename);
        est.prev_l = st.prev_l; est.prev_r = st.prev_r; est.has_prev = st.has_prev;

        /* Live set_engine() while previous chord/note may still be sounding! */
        set_engine_of(&trk[0], eng);
        if (pi) apply_preset_to(&trk[0], pi);
        /* Let engine_block fade complete naturally over real audio blocks */
        for (uint32_t b = 0; b < 8u; b++) {
            int32_t out64[2 * BLOCK_SAMPLES];
            LARGE_INTEGER t0, t1;
            QueryPerformanceCounter(&t0);
            audio_block(out64, CTL); audio_block(out64 + 2u * CTL, CTL);
            QueryPerformanceCounter(&t1);
            double us = (double)(t1.QuadPart - t0.QuadPart) * 1000000.0 / (double)g_qpf.QuadPart;
            fm1_ms = (uint32_t)((uint64_t)(st.total_samples + BLOCK_SAMPLES) * 1000u / FS);
            stats_feed_block64(&st, out64, us, 0);
            stats_feed_block64(&est, out64, us, 0);
        }

        /* Separated single note */
        stats_note_attack(&st); stats_note_attack(&est);
        send_midi(0x90u, 60u, 110u);
        for (uint32_t b = 0; b < (uint32_t)(0.18 * FS / BLOCK_SAMPLES); b++) {
            int32_t out64[2 * BLOCK_SAMPLES];
            LARGE_INTEGER t0, t1;
            QueryPerformanceCounter(&t0);
            audio_block(out64, CTL); audio_block(out64 + 2u * CTL, CTL);
            QueryPerformanceCounter(&t1);
            double us = (double)(t1.QuadPart - t0.QuadPart) * 1000000.0 / (double)g_qpf.QuadPart;
            fm1_ms = (uint32_t)((uint64_t)(st.total_samples + BLOCK_SAMPLES) * 1000u / FS);
            stats_feed_block64(&st, out64, us, 1);
            stats_feed_block64(&est, out64, us, 1);
        }
        send_midi(0x80u, 60u, 0u);
        for (uint32_t b = 0; b < (uint32_t)(0.08 * FS / BLOCK_SAMPLES); b++) {
            int32_t out64[2 * BLOCK_SAMPLES];
            LARGE_INTEGER t0, t1;
            QueryPerformanceCounter(&t0);
            audio_block(out64, CTL); audio_block(out64 + 2u * CTL, CTL);
            QueryPerformanceCounter(&t1);
            double us = (double)(t1.QuadPart - t0.QuadPart) * 1000000.0 / (double)g_qpf.QuadPart;
            fm1_ms = (uint32_t)((uint64_t)(st.total_samples + BLOCK_SAMPLES) * 1000u / FS);
            stats_feed_block64(&st, out64, us, 0);
            stats_feed_block64(&est, out64, us, 0);
        }

        /* Dense 4-note chord, then live switch mid-note! */
        stats_note_attack(&st); stats_note_attack(&est);
        for (k = 0; k < 4u; k++) send_midi(0x90u, ch[k], 112u);
        for (uint32_t b = 0; b < (uint32_t)(0.22 * FS / BLOCK_SAMPLES); b++) {
            int32_t out64[2 * BLOCK_SAMPLES];
            LARGE_INTEGER t0, t1;
            QueryPerformanceCounter(&t0);
            audio_block(out64, CTL); audio_block(out64 + 2u * CTL, CTL);
            QueryPerformanceCounter(&t1);
            double us = (double)(t1.QuadPart - t0.QuadPart) * 1000000.0 / (double)g_qpf.QuadPart;
            fm1_ms = (uint32_t)((uint64_t)(st.total_samples + BLOCK_SAMPLES) * 1000u / FS);
            stats_feed_block64(&st, out64, us, 1);
            stats_feed_block64(&est, out64, us, 1);
        }
        if (!(ei & 1u)) {
            for (k = 0; k < 4u; k++) send_midi(0x80u, ch[k], 0u);
            for (uint32_t b = 0; b < (uint32_t)(0.10 * FS / BLOCK_SAMPLES); b++) {
                int32_t out64[2 * BLOCK_SAMPLES];
                LARGE_INTEGER t0, t1;
                QueryPerformanceCounter(&t0);
                audio_block(out64, CTL); audio_block(out64 + 2u * CTL, CTL);
                QueryPerformanceCounter(&t1);
                double us = (double)(t1.QuadPart - t0.QuadPart) * 1000000.0 / (double)g_qpf.QuadPart;
                fm1_ms = (uint32_t)((uint64_t)(st.total_samples + BLOCK_SAMPLES) * 1000u / FS);
                stats_feed_block64(&st, out64, us, 0);
                stats_feed_block64(&est, out64, us, 0);
            }
        }
        stats_finish_and_print(&est);
        st.prev_l = est.prev_l; st.prev_r = est.prev_r; st.has_prev = est.has_prev;
    }
    /* Release any remaining notes and let tail ring out */
    send_midi(0xB0u, 123u, 0u);
    run_blocks64(&st, (uint32_t)(0.5 * FS / BLOCK_SAMPLES), 0);
    stats_finish_and_print(&st);

    /* b.4: VA PRO OBX PAD 16-held loud in-place voice steal */
    {
        stress_stats_t vst;
        uint32_t s;
        reset_engine_state();
        set_engine_of(&trk[0], ENGI_VAPRO);
        apply_preset_to(&trk[0], 11u); /* OBX PAD */
        trk[0].engine = trk[0].eng_req;
        eng_mem_claim(&trk[0]);
        panic_req = 0;
        stats_init(&vst, "VAPRO OBX PAD 16-held loud in-place steal");
        for (s = 0; s < 16u; s++)
            send_midi(0x90u, (uint8_t)(48u + s), 115u);
        run_blocks64(&vst, (uint32_t)(0.7 * FS / BLOCK_SAMPLES), 1);
        for (s = 0; s < 16u; s++) {
            /* Do NOT blank attack so we measure raw steal discontinuities too */
            send_midi(0x90u, (uint8_t)(64u + s), 115u);
            run_blocks64(&vst, 22u, 1);
        }
        send_midi(0xB0u, 123u, 0u);
        run_blocks64(&vst, (uint32_t)(0.5 * FS / BLOCK_SAMPLES), 0);
        stats_finish_and_print(&vst);
    }
}

int main(void)
{
    QueryPerformanceFrequency(&g_qpf);
    printf("=== Felucca Unleashed Lote 3 DSP Stress & Chirp Detector (44.1 kHz, 64-sample blocks) ===\n");
    run_fm6_pad_suite(0);
    run_fm6_pad_suite(1);
    run_4part_layer_suite();
    run_engine_sweep_suite();
    printf("=== Stress Harness Complete ===\n");
    return 0;
}
