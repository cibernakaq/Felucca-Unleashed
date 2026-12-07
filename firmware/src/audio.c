/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* I2S output (ALNK0 -> external codec) and the
 * audio ISR: per half buffer, blocks of CTL samples: mix_block (fx.c: events ->
 * each synth part -> dist -> level / pan -> sends -> buses -> master) -> USB audio (uac_tap) -> the metronome's
 * click (click.c, the DAC only) -> 24-bit stereo. */
/* registers: bsp/boards/fm1/fm1_audio.h */
#define HALF_WORDS (HALF_FRAMES * 2u)
#define DAC_TICKS 544u            /* TIMER4 ticks per I2S frame (24 MHz / 44,117.6 Hz) */
#define CPU_AVG (4096u / HALF_FRAMES)   /* halves the load meter averages: ~93 ms whatever the half */
#define OUT_SHIFT 7               /* Q15 -> 24-bit, -6 dBFS ceiling (M0f ran clean at -18 dBFS) */

static int32_t abuf[2u * HALF_WORDS] __attribute__((aligned(4)));
#if !defined(__PI32V2__)
static float abuf_f32_l[2u][HALF_FRAMES];
static float abuf_f32_r[2u][HALF_FRAMES];
static uint8_t abuf_f32_valid[2u];
static float audio_blk_f32_l[CTL];
static float audio_blk_f32_r[CTL];
static uint8_t audio_blk_f32_valid;
#endif

/* diagnostics, kept across resets and UBOOT entry: read with `fm1t memr` */
#define DBG_MAGIC 0x44424731u                       /* "DBG1" */
struct felucca_dbg {
    uint32_t magic, halves, max_us, nested, in_audio, late, timer_irqs, ui_frames;
    uint32_t last_us, cpu_q8, boots;
    uint32_t stage, page, home;           /* where the main loop is (breadcrumbs) */
    uint32_t prev_stage, prev_page, prev_home, prev_rst, prev_frames;   /* as found at boot */
} felucca_dbg __attribute__((section(".noinit")));
static volatile uint32_t audio_halves, audio_max_us;
static volatile uint32_t t5_nested_ticks;              /* TIMER4 ticks TIMER5 spent nested in this ISR (main.c) */
static uint32_t audio_cpu_rem;                         /* keep the fractional IIR step: no low-load bias */

#if FELUCCA_UAC
/* bsp/chip/usb.c uac_tap takes the samples as the I2S does (24-bit); here they are still Q15: up for it and back
 * (exact), only while a computer records (out of line: the audio ISR's own loops stay as they were) */
static __attribute__((noinline)) void uac_tap_q15(int32_t *out, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < 2u * n; i++)
        out[i] *= 256;
    uac_tap(out, n);
    for (i = 0; i < 2u * n; i++)
        out[i] >>= 8;
}
#endif

static void audio_block(int32_t *out, uint32_t n)       /* mix (fx.c), then Q15 -> 24 bit */
{
    uint32_t i;
#if !defined(__PI32V2__)
    int32_t pre_clk[2u * CTL];
    audio_blk_f32_valid = 0u;
#endif
#if FELUCCA_UNLEASHED
    ul_blk_id++;
#endif
    mix_block(out, n);
#if FELUCCA_UAC
    if (uac.feed)                                       /* the USB audio input: the same master output */
        uac_tap_q15(out, n);
#endif
    if (fx_usb_fixed)                                   /* USB LEVEL FIXED: USB took the full level, the DAC */
        usb_fixed_dac(out, n);                          /* (speaker, headphones) gets MASTER's (fx.c) */
#if !defined(__PI32V2__) && FELUCCA_UNLEASHED
    if (ul_f32_out_valid && n <= CTL) {
        float dac_sc = fx_usb_fixed ? ((float)song.master_q12 * (1.0f / 4096.0f)) : 1.0f;
        for (i = 0u; i < n; i++) {
            audio_blk_f32_l[i] = ul_f32_out_l[i] * dac_sc;
            audio_blk_f32_r[i] = ul_f32_out_r[i] * dac_sc;
            pre_clk[2u * i] = out[2u * i];
            pre_clk[2u * i + 1u] = out[2u * i + 1u];
        }
        audio_blk_f32_valid = 1u;
    }
#endif
    if (!scope_mix)                                     /* the HOME scope (SCOPE OUT): the music, before the click */
        for (i = 1; i < n; i += 2u) {                   /* (MIX: fx.c mix_block took it) */
            scope_buf_r[scope_w & (SCOPE_N - 1u)] = (int16_t)out[2u * i + 1u];
            scope_buf[scope_w++ & (SCOPE_N - 1u)] = (int16_t)out[2u * i];
        }
    click_render(out, n);                               /* the metronome (click.c): the DAC only, not USB */
#if !defined(__PI32V2__) && FELUCCA_UNLEASHED
    if (audio_blk_f32_valid) {
        for (i = 0u; i < n; i++) {
            if (out[2u * i] != pre_clk[2u * i])
                audio_blk_f32_l[i] += (float)(out[2u * i] - pre_clk[2u * i]) * (1.0f / 32768.0f);
            if (out[2u * i + 1u] != pre_clk[2u * i + 1u])
                audio_blk_f32_r[i] += (float)(out[2u * i + 1u] - pre_clk[2u * i + 1u]) * (1.0f / 32768.0f);
        }
    }
#endif
    for (i = 0; i < n; i++) {
        out[2u * i] *= 1 << OUT_SHIFT;
        out[2u * i + 1u] *= 1 << OUT_SHIFT;
    }
}

#if !defined(__PI32V2__)
static void audio_block_f32(float *out_l, float *out_r, uint32_t n)
{
    int32_t tmp[2u * CTL];
    uint32_t off = 0u;
    while (off < n) {
        uint32_t chunk = n - off;
        uint32_t i;
        if (chunk > CTL)
            chunk = CTL;
        audio_block(tmp, chunk);
        if (audio_blk_f32_valid) {
            for (i = 0u; i < chunk; i++) {
                out_l[off + i] = audio_blk_f32_l[i];
                out_r[off + i] = audio_blk_f32_r[i];
            }
        } else {
            const float inv = 1.0f / (32768.0f * (float)(1u << OUT_SHIFT));
            for (i = 0u; i < chunk; i++) {
                out_l[off + i] = (float)tmp[2u * i] * inv;
                out_r[off + i] = (float)tmp[2u * i + 1u] * inv;
            }
        }
        off += chunk;
    }
}
#endif

/* Overload: two halves in a row above 85 % (the render plus TIMER5 nested in it), fade one voice over the
 * next block, and one more each half while it lasts. Keep each part's
 * lowest POLY note and MONO / LEGATO / UNISON lead, as the shared budget does. */
static volatile uint8_t shed_req;
static uint8_t shed_over;                              /* bit k: the half k halves ago was over 85 % */
#define SHED_TICKS ((HALF_FRAMES * 1000000u / FS) * 85u / 100u * FM1_TICKS_PER_US)   /* 85 % of a half */
static uint32_t shed_count;

/* end of a half: all = its ticks, TIMER5 nested in it included -> the render alone in us. The deadline sees
 * both; shed after 2 overloaded halves in a row (out of line: keeps the ISR's render loops as they were) */
static __attribute__((noinline)) uint32_t shed_check(uint32_t all)
{
    shed_over = (uint8_t)(shed_over << 1 | (all > SHED_TICKS));
    if ((shed_over & 3u) == 3u)
        shed_req = 1;
    return (all - t5_nested_ticks) / FM1_TICKS_PER_US;
}

static void shed_voice(void)
{
    uint32_t p, i;
    voice_t *best = 0;
    for (p = 0; p < NPART; p++)
        for (i = 0; i < NVOICE; i++) {
            voice_t *v = &trk[p].v[i];
            if (v->active && !v->gate && v->stage != 4u && (!best || v->env < best->env))
                best = v;
        }
    if (best) {
        voice_kill(best);
        shed_count++;
        return;
    }
    for (p = 0; p < NPART; p++) {
        const track_t *t = &trk[p];
        uint32_t mode = trk_vmode(t), low = mode == V_POLY ? lowest_held(t) : 0u;
        for (i = 0; i < NVOICE; i++) {
            voice_t *v = &trk[p].v[i];
            if (v->active && v->gate && v->stage != 4u &&
                ((mode == V_POLY && i != low) || (mode != V_POLY && i > 0u))) {
                if (!best || v->age < best->age)
                    best = v;
            }
        }
    }
    if (best) {
        voice_kill(best);
        shed_count++;
    }
}

void fm1_alnk0_irq(void)                       /* via isr_alnk0 (bsp/chip/fm1_isr.S) */
{
    uint8_t p;
    uint32_t t0;
    felucca_dbg.in_audio = 1;                   /* first: TIMER5 nests from here on (main.c) */
    p = fm1_audio_pending();
    t0 = fm1_ticks();
    t5_nested_ticks = 0;
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        uint32_t half = fm1_audio_free_half(), b, us;
        int32_t *o = &abuf[half * HALF_WORDS];
        if (shed_req) {
            shed_req = 0;
            shed_voice();
        }
#if FELUCCA_UAC
        uac_render_start();
#endif
        for (b = 0; b < HALF_FRAMES; b += CTL) {
#ifdef FM1_INPUT_LAT
            kb_out_tick = t0 + (HALF_FRAMES + b) * DAC_TICKS;   /* when this block plays (seq.c kb_lat) */
#endif
            audio_block(o + 2u * b, CTL);
#if !defined(__PI32V2__)
            if (audio_blk_f32_valid) {
                uint32_t k;
                for (k = 0u; k < CTL; k++) {
                    abuf_f32_l[half][b + k] = audio_blk_f32_l[k];
                    abuf_f32_r[half][b + k] = audio_blk_f32_r[k];
                }
                abuf_f32_valid[half] = 1u;
            } else {
                abuf_f32_valid[half] = 0u;
            }
#endif
        }
        fm1_audio_ack_half();
        audio_halves++;
        us = shed_check(fm1_ticks() - t0);
        if (us > audio_max_us)
            audio_max_us = us;
        {
            uint32_t load = song.cpu_q8 * (CPU_AVG - 1u) + (us * 256u) / (HALF_FRAMES * 1000000u / FS) + audio_cpu_rem;
            song.cpu_q8 = load / CPU_AVG;
            audio_cpu_rem = load % CPU_AVG;
        }
        if (fm1_audio_free_half() != half)
            felucca_dbg.late++;                         /* the DMA moved on while we rendered */
        felucca_dbg.halves++;
        felucca_dbg.last_us = us;
        if (us > felucca_dbg.max_us)
            felucca_dbg.max_us = us;
        felucca_dbg.cpu_q8 = song.cpu_q8;
    }
    felucca_dbg.in_audio = 0;
}
extern void isr_alnk0(void);

static void audio_init(void)                   /* codec and ALNK0 bring-up (fm1_audio.h) */
{
    uint32_t i;
    for (i = 0; i < 2u * HALF_WORDS; i++)
        abuf[i] = 0;
#if !defined(__PI32V2__)
    for (i = 0; i < HALF_FRAMES; i++) {
        abuf_f32_l[0][i] = abuf_f32_l[1][i] = 0.0f;
        abuf_f32_r[0][i] = abuf_f32_r[1][i] = 0.0f;
    }
    abuf_f32_valid[0] = abuf_f32_valid[1] = 0u;
    audio_blk_f32_valid = 0u;
#endif
    fm1_audio_init(abuf, HALF_WORDS, isr_alnk0, 3);
}
