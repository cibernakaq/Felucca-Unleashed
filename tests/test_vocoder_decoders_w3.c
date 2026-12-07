/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Wave 3 Vocoder & In-Memory Audio Decoder Verification:
 *   1. Synthetic PCM16 & Float32 WAV payload generation + ul_voc_load_audio_mem() decoding
 *   2. Magic-byte guards & corrupted/truncated payload safety (WAV, FLAC, OGG, MP3, garbage)
 *   3. Sample-rate conversion accuracy (48 kHz -> 44.1 kHz, 32 kHz -> 44.1 kHz, 96 kHz -> 44.1 kHz)
 *   4. VOC_FILE deck loop (wrap-around) & one-shot + auto_trig note-on rewind via mix_block()
 *   5. MI Warps w3_vocoder_f32 DSP (0 NaN, 0 clip) & 20-band mod/car follower telemetry
 *   6. VOC_EXT sidechain injection via ul_ain_push_stereo() + ED_CRV op 63 (+ optional fl_daw_core)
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

#ifdef TEST_DAW_CORE
#include "../daw/include/fl_daw_core.h"
#endif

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
    memset(ul_voc_cfg, 0, sizeof ul_voc_cfg);
    memset(ul_voc_trk_buf, 0, sizeof ul_voc_trk_buf);
    memset(ul_voc_ext_buf, 0, sizeof ul_voc_ext_buf);
    memset(ul_voc_telem, 0, sizeof ul_voc_telem);
    memset(ul_voc_mod_bands, 0, sizeof ul_voc_mod_bands);
    memset(ul_voc_car_bands, 0, sizeof ul_voc_car_bands);
    memset(ul_voc_file_prev_gate, 0, sizeof ul_voc_file_prev_gate);
    memset(ul_voc_file_prev_age, 0, sizeof ul_voc_file_prev_age);
    ul_voc_ext_active_frames = 0u;
    memset(ul_voc_bypassed, 0, sizeof ul_voc_bypassed);
    ul_voc_ext_sync_pend = 0u;
    ul_voc_ext_sync_on = 0u;
    ul_voc_ext_sync_trk = 0u;
    ul_voc_file_clear();
    memset(ul_ain_ring, 0, sizeof ul_ain_ring);
    ul_ain_w = 0u;
    ul_ain_r = 0u;
    fm6_init();
    mi_cld_clear();
    mi_bds_clear();
    for (i = 0u; i < NTRK; i++) {
        mi_wrp_reset(i);
        mi_wrp_vocoder_reset(i);
    }
    mi_bsv_rev_init(0u);
    for (i = 0u; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (i = 0u; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk[i].p[P_LEVEL] = (i == 0u) ? 104 : 0;
    }
    song.g[G_BPM] = 120;
    song.g[G_RSIZE] = 0;
    song.g[G_DMIX] = 0;
    song.master_q12 = MASTER_FULL;
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    ul_blk_id = 1u;
    x0x_off();
    panic_req = 0u;
    transport_req = 0u;
    memset(&ul_mc_f32, 0, sizeof ul_mc_f32);
    memset(&ul_mlim_f32, 0, sizeof ul_mlim_f32);
    {
        int32_t settle_lr[2 * CTL];
        uint32_t sb;
        for (sb = 0u; sb < 512u; sb++)
            mix_block(settle_lr, CTL);
    }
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

static void send_crv(const uint8_t *payload, uint32_t plen)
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
    for (i = 0u; i < plen; i++)
        sysex_byte(payload[i] & 0x7Fu);
    sysex_byte(0xF7u);
    ed_service();
    host_drain();
}

/* ---- Little-Endian & Synthetic Signal Helpers ---- */
static void put_u16_le(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put_u32_le(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static float synth_speech_sample(double t)
{
    /* Multi-formant harmonic voice-like signal spanning 140 Hz .. 3.4 kHz */
    double f0 = 140.0 + 18.0 * sin(2.0 * 3.141592653589793 * 3.5 * t);
    double mod_env = 0.65 + 0.35 * sin(2.0 * 3.141592653589793 * 5.0 * t);
    double s = 0.0;
    s += 0.35 * sin(2.0 * 3.141592653589793 * f0 * t);
    s += 0.28 * sin(2.0 * 3.141592653589793 * 520.0 * t);
    s += 0.22 * sin(2.0 * 3.141592653589793 * 1380.0 * t);
    s += 0.16 * sin(2.0 * 3.141592653589793 * 2550.0 * t);
    s += 0.10 * sin(2.0 * 3.141592653589793 * 3400.0 * t);
    return (float)(0.75 * mod_env * s);
}

static uint32_t build_wav_pcm16(uint8_t *buf, uint32_t cap, uint32_t sr, uint16_t nch,
                                uint32_t frames, int speech_like)
{
    uint32_t data_bytes = frames * (uint32_t)nch * 2u;
    uint32_t total = 44u + data_bytes;
    uint32_t i, c;
    if (total > cap)
        return 0u;
    memcpy(buf + 0, "RIFF", 4);
    put_u32_le(buf + 4, 36u + data_bytes);
    memcpy(buf + 8, "WAVE", 4);
    memcpy(buf + 12, "fmt ", 4);
    put_u32_le(buf + 16, 16u);
    put_u16_le(buf + 20, 1u); /* PCM */
    put_u16_le(buf + 22, nch);
    put_u32_le(buf + 24, sr);
    put_u32_le(buf + 28, sr * (uint32_t)nch * 2u);
    put_u16_le(buf + 32, (uint16_t)(nch * 2u));
    put_u16_le(buf + 34, 16u);
    memcpy(buf + 36, "data", 4);
    put_u32_le(buf + 40, data_bytes);

    for (i = 0u; i < frames; i++) {
        double t = (double)i / (double)sr;
        float fv = speech_like
                   ? synth_speech_sample(t)
                   : (float)(0.75 * sin(2.0 * 3.141592653589793 * 440.0 * t));
        long sv = lroundf(fv * 32767.0f);
        if (sv > 32767L) sv = 32767L;
        if (sv < -32767L) sv = -32767L;
        for (c = 0u; c < (uint32_t)nch; c++) {
            uint32_t off = 44u + (i * (uint32_t)nch + c) * 2u;
            put_u16_le(buf + off, (uint16_t)(int16_t)sv);
        }
    }
    return total;
}

static uint32_t build_wav_f32(uint8_t *buf, uint32_t cap, uint32_t sr, uint16_t nch,
                              uint32_t frames, int speech_like)
{
    uint32_t data_bytes = frames * (uint32_t)nch * 4u;
    uint32_t total = 44u + data_bytes;
    uint32_t i, c;
    if (total > cap)
        return 0u;
    memcpy(buf + 0, "RIFF", 4);
    put_u32_le(buf + 4, 36u + data_bytes);
    memcpy(buf + 8, "WAVE", 4);
    memcpy(buf + 12, "fmt ", 4);
    put_u32_le(buf + 16, 16u);
    put_u16_le(buf + 20, 3u); /* IEEE_FLOAT */
    put_u16_le(buf + 22, nch);
    put_u32_le(buf + 24, sr);
    put_u32_le(buf + 28, sr * (uint32_t)nch * 4u);
    put_u16_le(buf + 32, (uint16_t)(nch * 4u));
    put_u16_le(buf + 34, 32u);
    memcpy(buf + 36, "data", 4);
    put_u32_le(buf + 40, data_bytes);

    for (i = 0u; i < frames; i++) {
        double t = (double)i / (double)sr;
        float fv = speech_like
                   ? synth_speech_sample(t)
                   : (float)(0.75 * sin(2.0 * 3.141592653589793 * 440.0 * t));
        uint32_t u = 0u;
        memcpy(&u, &fv, 4);
        for (c = 0u; c < (uint32_t)nch; c++) {
            uint32_t off = 44u + (i * (uint32_t)nch + c) * 4u;
            put_u32_le(buf + off, u);
        }
    }
    return total;
}

static double dft_mag_s16(const int16_t *x, uint32_t n, uint32_t sr, double hz)
{
    double w = 2.0 * 3.141592653589793 * hz / (double)sr;
    double re = 0.0, im = 0.0;
    uint32_t i;
    for (i = 0u; i < n; i++) {
        double v = (double)x[i] / 32768.0;
        re += v * cos(w * (double)i);
        im -= v * sin(w * (double)i);
    }
    return 2.0 * sqrt(re * re + im * im) / (double)n;
}

static void test_wav_decoders_and_resampling(void)
{
    static uint8_t wav_buf[1024u * 1024u];
    uint32_t sz, i;
    int rc;

    printf("[1] Testing in-memory PCM16 / Float32 WAV decode & resampling...\n");
    reset_all();

    /* 1a. PCM16 Mono 44.1 kHz */
    sz = build_wav_pcm16(wav_buf, sizeof wav_buf, 44100u, 1u, 4410u, 1);
    check("PCM16 mono WAV built", sz > 44u);
    rc = ul_voc_load_audio_mem(wav_buf, sz, "/data/vocoder/voice_pcm16.wav");
    check("PCM16 mono load > 0", rc > 0);
    check("PCM16 loaded==1 & playing==1", ul_voc_file.loaded == 1u && ul_voc_file.playing == 1u);
    check("PCM16 fmt_tag == WAV", strcmp(ul_voc_file.fmt_tag, "WAV") == 0);
    check("PCM16 name strips path", strcmp(ul_voc_file.name, "voice_pcm16.wav") == 0);
    check("PCM16 44.1k length exact (~4410)", abs((int)ul_voc_file.len - 4410) <= 2);

    /* 1b. Float32 Stereo 44.1 kHz */
    sz = build_wav_f32(wav_buf, sizeof wav_buf, 44100u, 2u, 2205u, 1);
    check("Float32 stereo WAV built", sz > 44u);
    rc = ul_voc_load_audio_mem(wav_buf, sz, "C:\\samples\\f32_vox.wav");
    check("Float32 stereo load > 0", rc > 0);
    check("Float32 name strips backslash path", strcmp(ul_voc_file.name, "f32_vox.wav") == 0);
    check("Float32 44.1k length exact (~2205)", abs((int)ul_voc_file.len - 2205) <= 2);

    /* 1c. 48 kHz -> 44.1 kHz resampling accuracy (1.0s = 48000 frames -> ~44100 samples) */
    sz = build_wav_f32(wav_buf, sizeof wav_buf, 48000u, 2u, 48000u, 0);
    check("48k stereo Float32 WAV built", sz > 44u);
    rc = ul_voc_load_audio_mem(wav_buf, sz, "tone_48k.wav");
    check("48k WAV load > 0", rc > 0);
    check("48k src_sr == 48000", ul_voc_file.src_sr == 48000u);
    check("48k -> 44.1k length within +/-2 of 44100", abs((int)ul_voc_file.len - 44100) <= 2);
    {
        double mag_440 = dft_mag_s16(ul_voc_file_buf, 4096u, FS, 440.0);
        double mag_480 = dft_mag_s16(ul_voc_file_buf, 4096u, FS, 440.0 * (48000.0 / 44100.0));
        check("48k -> 44.1k preserves 440 Hz pitch", mag_440 > 0.55 && mag_480 < 0.08);
    }

    /* 1d. 32 kHz -> 44.1 kHz & 96 kHz -> 44.1 kHz */
    sz = build_wav_pcm16(wav_buf, sizeof wav_buf, 32000u, 1u, 16000u, 0);
    rc = ul_voc_load_audio_mem(wav_buf, sz, "tone_32k.wav");
    check("32k -> 44.1k length within +/-3 of 22050", rc > 0 && abs((int)ul_voc_file.len - 22050) <= 3);

    sz = build_wav_pcm16(wav_buf, sizeof wav_buf, 96000u, 1u, 24000u, 0);
    rc = ul_voc_load_audio_mem(wav_buf, sz, "tone_96k.wav");
    check("96k -> 44.1k length within +/-3 of 11025", rc > 0 && abs((int)ul_voc_file.len - 11025) <= 3);

    /* Non-zero decoded amplitude check */
    int32_t pk = 0;
    for (i = 0u; i < ul_voc_file.len; i++) {
        int32_t a = ul_voc_file_buf[i] < 0 ? -ul_voc_file_buf[i] : ul_voc_file_buf[i];
        if (a > pk) pk = a;
    }
    check("Decoded PCM buffer peak > 15000", pk > 15000);
}

static void test_magic_guards_and_corruption(void)
{
    uint8_t buf[512];
    uint8_t valid_wav[4096];
    uint32_t vsz;
    int rc;

    printf("[2] Testing magic-byte guards & corrupted input safety (WAV/FLAC/OGG/MP3)...\n");
    reset_all();

    /* Load a valid WAV first so we confirm corrupted loads cleanly clear state */
    vsz = build_wav_pcm16(valid_wav, sizeof valid_wav, 44100u, 1u, 256u, 1);
    check("Preload valid WAV", ul_voc_load_audio_mem(valid_wav, vsz, "ok.wav") > 0);

    check("NULL data rejected", ul_voc_load_audio_mem(NULL, 128u, "null.wav") == 0);
    check("Short len (<16) rejected", ul_voc_load_audio_mem(valid_wav, 12u, "short.wav") == 0);
    check("State cleared after failed load", ul_voc_file.loaded == 0u && ul_voc_file.playing == 0u);

    /* Truncated WAV header */
    memcpy(buf, valid_wav, 44u);
    rc = ul_voc_load_audio_mem(buf, 44u, "trunc.wav");
    check("Header-only WAV (0 frames) rejected", rc == 0 && ul_voc_file.loaded == 0u);

    /* Invalid WAV channel count (0 and 99) and sampleRate (0) */
    memcpy(buf, valid_wav, 128u);
    put_u16_le(buf + 22, 0u);
    check("WAV 0 channels rejected", ul_voc_load_audio_mem(buf, 128u, "badch0.wav") == 0);
    put_u16_le(buf + 22, 99u);
    check("WAV 99 channels rejected", ul_voc_load_audio_mem(buf, 128u, "badch99.wav") == 0);
    put_u16_le(buf + 22, 1u);
    put_u32_le(buf + 24, 999999u);
    check("WAV 999999 Hz rejected", ul_voc_load_audio_mem(buf, 128u, "badsr.wav") == 0);

    /* Corrupted FLAC */
    memset(buf, 0xA5, sizeof buf);
    memcpy(buf, "fLaC", 4);
    check("Corrupted fLaC payload rejected safely", ul_voc_load_audio_mem(buf, sizeof buf, "bad.flac") == 0);

    /* Corrupted OGG (Vorbis + Ogg-FLAC fallback) */
    memset(buf, 0x5A, sizeof buf);
    memcpy(buf, "OggS", 4);
    check("Corrupted OggS payload rejected safely", ul_voc_load_audio_mem(buf, sizeof buf, "bad.ogg") == 0);

    /* Corrupted MP3 (ID3 and raw sync 0xFF 0xFB) */
    memset(buf, 0x11, sizeof buf);
    memcpy(buf, "ID3\x03\x00", 5);
    check("Corrupted ID3 MP3 payload rejected safely", ul_voc_load_audio_mem(buf, sizeof buf, "bad_id3.mp3") == 0);

    memset(buf, 0x00, sizeof buf);
    buf[0] = 0xFFu;
    buf[1] = 0xFBu;
    buf[2] = 0x90u;
    check("Corrupted raw sync MP3 payload rejected safely", ul_voc_load_audio_mem(buf, sizeof buf, "bad_sync.mp3") == 0);

    /* Random garbage with no magic bytes */
    for (uint32_t i = 0u; i < sizeof buf; i++)
        buf[i] = (uint8_t)((i * 73u + 19u) & 0xFFu);
    check("Arbitrary binary garbage rejected safely", ul_voc_load_audio_mem(buf, sizeof buf, "junk.bin") == 0);
}

static void render_blocks_audit(uint32_t nblk, float *out_rms, float *out_pk, int *out_nan, int *out_clip)
{
    int32_t lr[2 * CTL];
    double sum_sq = 0.0;
    float pk = 0.0f;
    int nan_c = 0, clp_c = 0;
    uint32_t b, i;
    for (b = 0u; b < nblk; b++) {
        ul_blk_id++;
        mix_block(lr, CTL);
        for (i = 0u; i < 2u * CTL; i++) {
            float s = (float)lr[i] / 32768.0f;
            int32_t ab = lr[i] < 0 ? -lr[i] : lr[i];
            if (!isfinite(s)) {
                nan_c++;
                continue;
            }
            if (fabsf(s) >= 0.98f || ab > 32767)
                clp_c++;
            if (fabsf(s) > pk)
                pk = fabsf(s);
            sum_sq += (double)s * (double)s;
        }
    }
    *out_rms = (float)sqrt(sum_sq / (double)(nblk * 2u * CTL));
    *out_pk = pk;
    *out_nan = nan_c;
    *out_clip = clp_c;
}

static uint8_t *read_fixture_file(const char *fname, uint32_t *out_len)
{
    const char *prefixes[] = {
#ifdef VOC_FIXTURE_DIR
        VOC_FIXTURE_DIR "/",
#endif
        "tests/fixtures/",
        "fixtures/",
        "../tests/fixtures/"
    };
    char path[512];
    FILE *fp = NULL;
    uint32_t p_idx;
    long fsz;
    uint8_t *buf;

    *out_len = 0u;
    for (p_idx = 0u; p_idx < (uint32_t)(sizeof prefixes / sizeof prefixes[0]); p_idx++) {
        snprintf(path, sizeof path, "%s%s", prefixes[p_idx], fname);
        fp = fopen(path, "rb");
        if (fp) break;
    }
    if (!fp)
        return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    fsz = ftell(fp);
    if (fsz <= 0 || fsz > 16 * 1024 * 1024) {
        fclose(fp);
        return NULL;
    }
    rewind(fp);
    buf = (uint8_t *)malloc((size_t)fsz);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    if (fread(buf, 1, (size_t)fsz, fp) != (size_t)fsz) {
        free(buf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_len = (uint32_t)fsz;
    return buf;
}

static void test_real_compressed_fixtures(void)
{
    static const struct {
        const char *file;
        const char *expected_tag;
        uint32_t    expected_sr;
        uint32_t    min_samples;
    } specs[4] = {
        { "voc_test_44k.wav",  "WAV",  44100u,  256u },
        { "voc_test_48k.flac", "FLAC", 48000u,  256u },
        { "voc_test_44k.mp3",  "MP3",  44100u, 1024u },
        { "voc_test_44k.ogg",  "OGG",  44100u,  256u },
    };
    uint32_t idx;

    printf("[2b] Testing real WAV/FLAC/MP3/OGG fixtures from tests/fixtures/...\n");
    for (idx = 0u; idx < 4u; idx++) {
        uint32_t fsz = 0u, i;
        uint8_t *raw = read_fixture_file(specs[idx].file, &fsz);
        char lbl[128];
        int rc;
        double sum_sq = 0.0;
        int32_t pk = 0;
        float dec_rms = 0.0f, mix_rms = 0.0f, mix_pk = 0.0f;
        int nans = 0, clips = 0, nz_mod = 0, nz_car = 0;

        reset_all();
        snprintf(lbl, sizeof lbl, "Fixture %s found & read", specs[idx].file);
        check(lbl, raw != NULL && fsz > 16u);
        if (!raw) continue;

        rc = ul_voc_load_audio_mem(raw, fsz, specs[idx].file);
        free(raw);

        snprintf(lbl, sizeof lbl, "Fixture %s decoded >= %u samples", specs[idx].file, specs[idx].min_samples);
        check(lbl, rc >= (int)specs[idx].min_samples && ul_voc_file.len == (uint32_t)rc);
        snprintf(lbl, sizeof lbl, "Fixture %s fmt_tag == %s", specs[idx].file, specs[idx].expected_tag);
        check(lbl, strcmp(ul_voc_file.fmt_tag, specs[idx].expected_tag) == 0);
        snprintf(lbl, sizeof lbl, "Fixture %s src_sr == %u Hz", specs[idx].file, specs[idx].expected_sr);
        check(lbl, ul_voc_file.src_sr == specs[idx].expected_sr);

        for (i = 0u; i < ul_voc_file.len; i++) {
            double s = (double)ul_voc_file_buf[i] / 32768.0;
            int32_t a = ul_voc_file_buf[i] < 0 ? -ul_voc_file_buf[i] : ul_voc_file_buf[i];
            if (a > pk) pk = a;
            sum_sq += s * s;
        }
        dec_rms = ul_voc_file.len ? (float)sqrt(sum_sq / (double)ul_voc_file.len) : 0.0f;
        snprintf(lbl, sizeof lbl, "Fixture %s non-silent decoded PCM (rms > 0.02, peak > 1000)", specs[idx].file);
        check(lbl, dec_rms > 0.02f && pk > 1000);

        /* Exercise full mix_block() VOC_FILE vocoder path with the decoded compressed fixture */
        trk_init_sound(&trk[0], ENGI_SUPER, PRESET_INIT_SLOT);
        trk[0].p[P_LEVEL] = 112;
        trk[0].p[P_ATK] = 0;
        trk[0].p[P_SUS] = 127;
        trk[0].p[P_E4] = 127;
        ul_voc_cfg[0].src = VOC_FILE;
        ul_voc_cfg[0].mix = 100u;
        ul_voc_cfg[0].formant = 0;
        ul_voc_cfg[0].release = 40u;
        ul_voc_cfg[0].mod_gain = 15;
        ul_voc_file.loop = 1u;
        ul_voc_file.auto_trig = 1u;
        trk_note_on(&trk[0], 48u, 115u);
        trk_note_on(&trk[0], 55u, 115u);
        trk_note_on(&trk[0], 60u, 115u);
        render_blocks_audit(96u, &mix_rms, &mix_pk, &nans, &clips);
        for (i = 0u; i < 20u; i++) {
            if (ul_voc_mod_bands[0][i] > 0u) nz_mod++;
            if (ul_voc_car_bands[0][i] > 0u) nz_car++;
        }
        printf("  -> %-18s fmt=%-4s sr=%5u out_n=%4u dec_rms=%.4f pk=%5d mix_rms=%.4f bands=%d/%d\n",
               specs[idx].file, ul_voc_file.fmt_tag, ul_voc_file.src_sr, ul_voc_file.len,
               dec_rms, (int)pk, mix_rms, nz_mod, nz_car);
        snprintf(lbl, sizeof lbl, "Fixture %s mix_block VOC_FILE audible & clean", specs[idx].file);
        check(lbl, nans == 0 && clips == 0 && mix_rms > 0.015f && nz_mod >= 4 && nz_car >= 4);
    }
}

static void test_w3_vocoder_f32_and_file_deck(void)
{
    static uint8_t wav_buf[16384u];
    uint32_t sz, i, b;
    float rms = 0.0f, pk = 0.0f;
    int nans = 0, clips = 0;

    printf("[3] Testing w3_vocoder_f32, 20-band telemetry, VOC_FILE loop & auto_trig...\n");
    reset_all();
    check("ul_w3_hooks.vocoder_f32 bound", ul_w3_hooks.vocoder_f32 != NULL);

    /* 3a. Direct w3_vocoder_f32 DSP & 20-band follower check */
    if (ul_w3_hooks.vocoder_f32) {
        float car[CTL], mod[CTL], out_l[CTL], out_r[CTL];
        uint8_t mb[20], cb[20];
        int dir_nan = 0, dir_clip = 0;
        double dir_sq = 0.0;
        double car_ph = 0.0;
        uint32_t samp_idx = 0u;
        memset(mb, 0, sizeof mb);
        memset(cb, 0, sizeof cb);

        for (b = 0u; b < 64u; b++) {
            for (i = 0u; i < CTL; i++) {
                double t = (double)samp_idx / (double)FS;
                /* Sawtooth carrier at 130.8 Hz (C3) */
                car_ph += 130.81278 / (double)FS;
                if (car_ph >= 1.0) car_ph -= 1.0;
                car[i] = (float)(2.0 * car_ph - 1.0) * 0.65f;
                mod[i] = synth_speech_sample(t);
                samp_idx++;
            }
            ul_w3_hooks.vocoder_f32(1u, car, mod, out_l, out_r, CTL, 0.35f, 0.55f, 1.0f, 1.0f, mb, cb);
            for (i = 0u; i < CTL; i++) {
                if (!isfinite(out_l[i]) || !isfinite(out_r[i])) dir_nan++;
                if (fabsf(out_l[i]) >= 1.0f || fabsf(out_r[i]) >= 1.0f) dir_clip++;
                dir_sq += 0.5 * ((double)out_l[i] * out_l[i] + (double)out_r[i] * out_r[i]);
            }
        }
        float dir_rms = (float)sqrt(dir_sq / (double)(64u * CTL));
        int nz_m = 0, nz_c = 0, in_range = 1;
        for (i = 0u; i < 20u; i++) {
            if (mb[i] > 0u) nz_m++;
            if (cb[i] > 0u) nz_c++;
            if (mb[i] > 127u || cb[i] > 127u) in_range = 0;
        }
        check("Direct w3_vocoder_f32 0 NaN & 0 clip", dir_nan == 0 && dir_clip == 0);
        check("Direct w3_vocoder_f32 output RMS > 0.01", dir_rms > 0.01f);
        check("Direct w3_vocoder_f32 populates mod & car 20-band followers", nz_m >= 5 && nz_c >= 5 && in_range);
        mi_wrp_vocoder_reset(1u);
    }

    /* 3b. Full mix_block() VOC_FILE loop + telemetry */
    reset_all();
    sz = build_wav_pcm16(wav_buf, sizeof wav_buf, 44100u, 1u, 2000u, 1);
    check("VOC_FILE speech WAV loaded", ul_voc_load_audio_mem(wav_buf, sz, "speech_loop.wav") > 0);

    trk_init_sound(&trk[0], ENGI_SUPER, PRESET_INIT_SLOT);
    trk[0].p[P_LEVEL] = 112;
    trk[0].p[P_ATK] = 0;
    trk[0].p[P_DEC] = 64;
    trk[0].p[P_SUS] = 127;
    trk[0].p[P_REL] = 24;
    trk[0].p[P_E4] = 127; /* open filter */
    ul_voc_cfg[0].src = VOC_FILE;
    ul_voc_cfg[0].mix = 100u;
    ul_voc_cfg[0].formant = 0;
    ul_voc_cfg[0].release = 40u;
    ul_voc_cfg[0].mod_gain = 15;

    ul_voc_file.loop = 1u;
    ul_voc_file.auto_trig = 1u;
    ul_voc_file.pos = ul_voc_file.len - 40u; /* 40 samples before end -> wraps in 2 blocks */
    trk_note_on(&trk[0], 48u, 115u);
    trk_note_on(&trk[0], 55u, 115u);
    trk_note_on(&trk[0], 60u, 115u);
    /* Wait 1 block for auto_trig rewind, then advance to end - 40 to test wrap */
    render_blocks_audit(1u, &rms, &pk, &nans, &clips);
    check("auto_trig rewound pos to start on note_on", ul_voc_file.pos == CTL);
    ul_voc_file.pos = ul_voc_file.len - 40u;
    render_blocks_audit(4u, &rms, &pk, &nans, &clips);
    check("VOC_FILE loop=1 wraps cleanly past end", ul_voc_file.playing == 1u && ul_voc_file.pos < 200u);

    /* Render 128 blocks (~93 ms) and check telemetry & audio */
    render_blocks_audit(128u, &rms, &pk, &nans, &clips);
    int nz_mod = 0, nz_car = 0;
    for (i = 0u; i < 20u; i++) {
        if (ul_voc_mod_bands[0][i] > 0u) nz_mod++;
        if (ul_voc_car_bands[0][i] > 0u) nz_car++;
    }
    check("mix_block VOC_FILE 0 NaN & 0 clip", nans == 0 && clips == 0);
    check("mix_block VOC_FILE audible RMS > 0.015", rms > 0.015f);
    check("mix_block VOC_FILE telemetry > 0", ul_voc_telem[0] > 0);
    check("mix_block VOC_FILE mod & car 20-band followers active", nz_mod >= 4 && nz_car >= 4);

    /* 3c. One-shot (loop=0) stops at end -> auto-passthrough safety, then auto_trig=1 rewinds */
    ul_voc_file.loop = 0u;
    ul_voc_file.pos = ul_voc_file.len - 20u;
    render_blocks_audit(4u, &rms, &pk, &nans, &clips);
    check("VOC_FILE loop=0 stops at end", ul_voc_file.playing == 0u && ul_voc_file.pos == ul_voc_file.len);
    {
        float rms_bypass = 0.0f;
        render_blocks_audit(32u, &rms_bypass, &pk, &nans, &clips);
        check("VOC_FILE stopped -> auto-passthrough dry carrier (rms >= 0.08, bypassed==1)",
              nans == 0 && clips == 0 && ul_voc_track_is_bypassed(0u) && rms_bypass >= 0.08f);
    }

    /* Release notes so gate_cnt drops to 0, then trigger new note */
    trk_all_off(&trk[0]);
    render_blocks_audit(40u, &rms, &pk, &nans, &clips);
    ul_voc_file.auto_trig = 0u;
    trk_note_on(&trk[0], 60u, 110u);
    render_blocks_audit(2u, &rms, &pk, &nans, &clips);
    check("auto_trig=0 keeps stopped deck at end", ul_voc_file.playing == 0u && ul_voc_file.pos == ul_voc_file.len);

    trk_all_off(&trk[0]);
    render_blocks_audit(40u, &rms, &pk, &nans, &clips);
    ul_voc_file.auto_trig = 1u;
    trk_note_on(&trk[0], 60u, 110u);
    render_blocks_audit(2u, &rms, &pk, &nans, &clips);
    check("auto_trig=1 rewinds & restarts deck on new note_on", ul_voc_file.playing == 1u && ul_voc_file.pos == 2u * CTL);

    /* 3d. Parameter sensitivity: file gain (50% vs 150%), mod_gain, formant (-40 vs +40), release */
    ul_voc_file.loop = 1u;
    trk_note_on(&trk[0], 48u, 115u);
    trk_note_on(&trk[0], 55u, 115u);
    render_blocks_audit(64u, &rms, &pk, &nans, &clips); /* settle carrier & followers */
    {
        float rms_g50 = 0.0f, rms_g150 = 0.0f;
        float rms_mg_lo = 0.0f, rms_mg_hi = 0.0f;
        float rms_frm_lo = 0.0f, rms_frm_hi = 0.0f;
        float rms_rel_lo = 0.0f, rms_rel_hi = 0.0f;
        uint8_t mb_lo[20], mb_hi[20];
        int band_diff = 0;

        ul_voc_cfg[0].mod_gain = 0;
        ul_voc_cfg[0].formant = 0;
        ul_voc_cfg[0].release = 40u;
        ul_voc_file.gain = 50u;
        ul_voc_file.pos = 0u;
        render_blocks_audit(48u, &rms_g50, &pk, &nans, &clips);
        int mb_sum_g50 = 0, mb_sum_g150 = 0;
        for (i = 0u; i < 20u; i++) mb_sum_g50 += (int)ul_voc_mod_bands[0][i];

        ul_voc_file.gain = 150u;
        ul_voc_file.pos = 0u;
        render_blocks_audit(48u, &rms_g150, &pk, &nans, &clips);
        for (i = 0u; i < 20u; i++) mb_sum_g150 += (int)ul_voc_mod_bands[0][i];
        printf("  -> gain 50%% vs 150%%: rms=%.4f vs %.4f, mod_bands_sum=%d vs %d\n",
               rms_g50, rms_g150, mb_sum_g50, mb_sum_g150);
        check("VOC_FILE gain 150% > 50% RMS & mod_bands (0 NaN/clip)",
              nans == 0 && clips == 0 && rms_g150 > rms_g50 && mb_sum_g150 > mb_sum_g50 + 80);

        ul_voc_file.gain = 100u;
        ul_voc_cfg[0].mod_gain = -35;
        render_blocks_audit(48u, &rms_mg_lo, &pk, &nans, &clips);
        int mb_sum_lo = 0, mb_sum_hi = 0;
        for (i = 0u; i < 20u; i++) mb_sum_lo += (int)ul_voc_mod_bands[0][i];
        ul_voc_cfg[0].mod_gain = 35;
        render_blocks_audit(48u, &rms_mg_hi, &pk, &nans, &clips);
        for (i = 0u; i < 20u; i++) mb_sum_hi += (int)ul_voc_mod_bands[0][i];
        printf("  -> mod_gain -35 vs +35: rms=%.4f vs %.4f, mod_bands_sum=%d vs %d\n",
               rms_mg_lo, rms_mg_hi, mb_sum_lo, mb_sum_hi);
        check("mod_gain +35 > -35 RMS & mod_bands (0 NaN/clip)",
              nans == 0 && clips == 0 && rms_mg_hi > rms_mg_lo && mb_sum_hi > mb_sum_lo + 100);

        ul_voc_cfg[0].mod_gain = 15;
        ul_voc_cfg[0].formant = -40;
        render_blocks_audit(48u, &rms_frm_lo, &pk, &nans, &clips);
        memcpy(mb_lo, ul_voc_car_bands[0], 20u);
        ul_voc_cfg[0].formant = 40;
        render_blocks_audit(48u, &rms_frm_hi, &pk, &nans, &clips);
        memcpy(mb_hi, ul_voc_car_bands[0], 20u);
        for (i = 0u; i < 20u; i++) {
            if (abs((int)mb_lo[i] - (int)mb_hi[i]) >= 2)
                band_diff++;
        }
        check("formant -40 vs +40 alters vocoder band profile / level (0 NaN/clip)",
              nans == 0 && clips == 0 && (fabsf(rms_frm_hi - rms_frm_lo) > 0.002f || band_diff > 0));

        ul_voc_cfg[0].formant = 0;
        ul_voc_cfg[0].release = 10u;
        render_blocks_audit(48u, &rms_rel_lo, &pk, &nans, &clips);
        ul_voc_cfg[0].release = 90u;
        render_blocks_audit(48u, &rms_rel_hi, &pk, &nans, &clips);
        check("release 10 vs 90 clean & distinct (0 NaN/clip)",
              nans == 0 && clips == 0 && rms_rel_lo > 0.01f && rms_rel_hi > 0.01f &&
              fabsf(rms_rel_hi - rms_rel_lo) > 0.0005f);
    }

    /* Turning VOC_OFF clears band telemetry */
    ul_voc_cfg[0].src = VOC_OFF;
    render_blocks_audit(2u, &rms, &pk, &nans, &clips);
    int all_zero = 1;
    for (i = 0u; i < 20u; i++) {
        if (ul_voc_mod_bands[0][i] != 0u || ul_voc_car_bands[0][i] != 0u)
            all_zero = 0;
    }
    check("VOC_OFF zeroes 20-band followers & telem", all_zero && ul_voc_telem[0] == 0);

    /* 3e. VOC_F_MUTE_MOD: Track 1 modulates Track 0 (VOC_T2), muting Track 1 from main mix */
    reset_all();
    trk_init_sound(&trk[0], ENGI_SUPER, PRESET_INIT_SLOT);
    trk_init_sound(&trk[1], ENGI_SUPER, PRESET_INIT_SLOT);
    trk[0].p[P_LEVEL] = 0;   /* silence Track 0 in main mix first to measure Track 1 main-mix mute */
    trk[0].p[P_ATK] = 0;
    trk[0].p[P_SUS] = 127;
    trk[0].p[P_E4] = 127;
    trk[1].p[P_LEVEL] = 112;
    trk[1].p[P_ATK] = 0;
    trk[1].p[P_SUS] = 127;
    trk[1].p[P_E4] = 127;
    ul_voc_cfg[0].src = VOC_T2;
    ul_voc_cfg[0].mix = 100u;
    ul_voc_cfg[0].mod_gain = 15;
    ul_voc_cfg[0].release = 40u;
    ul_voc_cfg[0].flags = 0u;
    trk_note_on(&trk[0], 48u, 115u);
    trk_note_on(&trk[1], 60u, 115u);
    {
        float rms_unmuted = 0.0f, rms_muted = 0.0f, rms_car_with_mute = 0.0f;
        render_blocks_audit(48u, &rms_unmuted, &pk, &nans, &clips);
        ul_voc_cfg[0].flags = VOC_F_MUTE_MOD;
        render_blocks_audit(48u, &rms_muted, &pk, &nans, &clips);
        check("VOC_F_MUTE_MOD silences modulator Track 1 in main mix",
              nans == 0 && clips == 0 && rms_unmuted > 0.05f && rms_muted < 0.005f && ul_voc_mod_muted(1u) == 1);

        trk[0].p[P_LEVEL] = 112; /* bring carrier Track 0 up while modulator Track 1 stays muted */
        render_blocks_audit(64u, &rms_car_with_mute, &pk, &nans, &clips);
        check("VOC_F_MUTE_MOD still feeds Track 0 vocoder carrier",
              nans == 0 && clips == 0 && rms_car_with_mute > 0.02f && ul_voc_telem[0] > 0);
    }
}

static void test_voc_ext_and_sysex(void)
{
    uint32_t b, i;
    float rms_sil = 0.0f, rms_ext = 0.0f, pk = 0.0f;
    int nans = 0, clips = 0;
    int32_t lr[2 * CTL];

    printf("[4] Testing VOC_EXT sidechain injection + ED_CRV op 63...\n");
    reset_all();
    trk_init_sound(&trk[0], ENGI_SUPER, PRESET_INIT_SLOT);
    trk[0].p[P_LEVEL] = 112;
    trk[0].p[P_ATK] = 0;
    trk[0].p[P_SUS] = 127;
    trk[0].p[P_E4] = 127;

    /* Configure VOC_EXT via ED_CRV op 63: [63, act=1, trk=0, src=VOC_EXT(5), mix=100, frm_p50=50, rel=40, mg_p50=65, flags=0] */
    {
        uint8_t cmd[9] = { 63u, 1u, 0u, VOC_EXT, 100u, 50u, 40u, 65u, 0u };
        send_crv(cmd, 9u);
    }
    check("ED_CRV op 63 sets VOC_EXT", ul_voc_cfg[0].src == VOC_EXT && ul_voc_cfg[0].mix == 100u && ul_voc_cfg[0].mod_gain == 15);
    check("ED_CRV op 63 reply header valid", host_wire_n >= 12u && host_wire[4] == ED_CRV && host_wire[5] == 63u);

    trk_note_on(&trk[0], 48u, 115u);
    trk_note_on(&trk[0], 55u, 115u);
    trk_note_on(&trk[0], 60u, 115u);

    /* Case 0: VOC_EXT + MIX=100% WITHOUT any ul_ain_push_stereo() MUST passthrough dry audio */
    {
        float rms_nopush = 0.0f;
        render_blocks_audit(64u, &rms_nopush, &pk, &nans, &clips);
        check("VOC_EXT without ul_ain_push_stereo() passthroughs dry audio (rms >= 0.08, bypassed==1)",
              nans == 0 && clips == 0 && ul_voc_track_is_bypassed(0u) && rms_nopush >= 0.08f);
    }

    /* Case A: Silent external sidechain (push zeros via ul_ain_push_stereo) */
    {
        int16_t zeros[2 * CTL];
        memset(zeros, 0, sizeof zeros);
        double sq = 0.0;
        for (b = 0u; b < 64u; b++) {
            ul_ain_push_stereo(zeros, CTL);
            ul_blk_id++;
            mix_block(lr, CTL);
            for (i = 0u; i < 2u * CTL; i++) {
                float s = (float)lr[i] / 32768.0f;
                sq += (double)s * (double)s;
            }
        }
        rms_sil = (float)sqrt(sq / (double)(64u * 2u * CTL));
    }
    check("VOC_EXT with silent sidechain activates wet & stays near silent (< 0.005)",
          !ul_voc_track_is_bypassed(0u) && rms_sil < 0.005f);
    if (rms_sil >= 0.005f) {
        printf("    diag: rms_sil=%.6f src=%u mix=%u telem=%d sprd=%d rev=%d chor=%d dly=%d dist=%d itype=%d flt=%d lvl=%d lr0=%d\n",
               rms_sil, ul_voc_cfg[0].src, ul_voc_cfg[0].mix, ul_voc_telem[0],
               trk[0].p[P_SPRD], trk[0].p[P_REV], trk[0].p[P_CHOR], trk[0].p[P_DLY],
               trk[0].p[P_DIST], trk[0].p[P_ITYPE], trk[0].p[P_E4], trk[0].p[P_LEVEL], (int)lr[0]);
    }

    /* Case B: Active speech-like stereo sidechain pushed via ul_ain_push_stereo */
    {
        int16_t ext_st[2 * CTL];
        double sq = 0.0;
        uint32_t samp = 0u;
        for (b = 0u; b < 128u; b++) {
            for (i = 0u; i < CTL; i++) {
                float fv = synth_speech_sample((double)samp / (double)FS);
                long sv = lroundf(fv * 32767.0f);
                if (sv > 32767L) sv = 32767L;
                if (sv < -32767L) sv = -32767L;
                ext_st[2u * i] = (int16_t)sv;
                ext_st[2u * i + 1u] = (int16_t)sv;
                samp++;
            }
            ul_ain_push_stereo(ext_st, CTL);
            ul_blk_id++;
            mix_block(lr, CTL);
            for (i = 0u; i < 2u * CTL; i++) {
                float s = (float)lr[i] / 32768.0f;
                int32_t ab = lr[i] < 0 ? -lr[i] : lr[i];
                if (!isfinite(s)) nans++;
                if (fabsf(s) >= 0.98f || ab > 32767) clips++;
                if (fabsf(s) > pk) pk = fabsf(s);
                sq += (double)s * (double)s;
            }
        }
        rms_ext = (float)sqrt(sq / (double)(128u * 2u * CTL));
    }

    int nz_ext_m = 0;
    for (i = 0u; i < 20u; i++) {
        if (ul_voc_mod_bands[0][i] > 0u) nz_ext_m++;
    }
    check("VOC_EXT active sidechain 0 NaN & 0 clip", nans == 0 && clips == 0);
    check("VOC_EXT active sidechain modulates carrier (rms_ext > 0.02 & > 5x silent)",
          rms_ext > 0.02f && rms_ext > rms_sil * 5.0f);
    if (!(rms_ext > 0.02f && rms_ext > rms_sil * 5.0f)) printf("    diag: rms_ext=%.6f rms_sil=%.6f\n", rms_ext, rms_sil);
    check("VOC_EXT populates mod_bands[0] 20-band follower", nz_ext_m >= 4 && ul_voc_telem[0] > 0);

#ifdef TEST_DAW_CORE
    printf("[5] Testing live fl_daw_core VOC_EXT sidechain injection @ 48 kHz...\n");
    {
        enum { DAW_BLK = 256, DAW_NBLK = 24 };
        float ext_l[DAW_BLK], ext_r[DAW_BLK], out_l[DAW_BLK], out_r[DAW_BLK];
        uint8_t sx_voc[16] = { 0xF0u, ED_HDR0, ED_HDR1, ED_HDR2, ED_CRV,
                               63u, 1u, 0u, VOC_EXT, 100u, 50u, 40u, 65u, 0u, 0xF7u };
        fl_daw_t *daw = fl_daw_create(48000.0);
        check("fl_daw_create(48000) succeeds", daw != NULL);
        if (daw) {
            double sq_sil = 0.0, sq_act = 0.0;
            int d_nan = 0, d_clip = 0;
            uint32_t samp = 0u;

            fl_daw_activate(daw, 48000.0);
            fl_daw_set_param(daw, FL_DAW_PARAM_TRACK, 0.0);
            fl_daw_set_param(daw, FL_DAW_PARAM_ENGINE, (double)ENGI_SUPER);
            fl_daw_sysex_in(daw, sx_voc, 15u);
            fl_daw_midi_msg(daw, 0x90u, 48u, 115u);
            fl_daw_midi_msg(daw, 0x90u, 55u, 115u);
            fl_daw_midi_msg(daw, 0x90u, 60u, 115u);

            memset(ext_l, 0, sizeof ext_l);
            memset(ext_r, 0, sizeof ext_r);
            for (b = 0u; b < DAW_NBLK; b++) {
                fl_daw_push_audio_in_f32(daw, ext_l, ext_r, DAW_BLK);
                fl_daw_process(daw, out_l, out_r, DAW_BLK);
                if (b >= 4u) {
                    for (i = 0u; i < DAW_BLK; i++)
                        sq_sil += 0.5 * ((double)out_l[i] * out_l[i] + (double)out_r[i] * out_r[i]);
                }
            }

            for (b = 0u; b < DAW_NBLK; b++) {
                for (i = 0u; i < DAW_BLK; i++) {
                    float fv = synth_speech_sample((double)samp / 48000.0);
                    ext_l[i] = fv;
                    ext_r[i] = fv;
                    samp++;
                }
                fl_daw_push_audio_in_f32(daw, ext_l, ext_r, DAW_BLK);
                fl_daw_process(daw, out_l, out_r, DAW_BLK);
                for (i = 0u; i < DAW_BLK; i++) {
                    if (!isfinite(out_l[i]) || !isfinite(out_r[i])) d_nan++;
                    if (fabsf(out_l[i]) >= 0.99f || fabsf(out_r[i]) >= 0.99f) d_clip++;
                    if (b >= 4u)
                        sq_act += 0.5 * ((double)out_l[i] * out_l[i] + (double)out_r[i] * out_r[i]);
                }
            }
            float daw_rms_sil = (float)sqrt(sq_sil / (double)((DAW_NBLK - 4u) * DAW_BLK));
            float daw_rms_act = (float)sqrt(sq_act / (double)((DAW_NBLK - 4u) * DAW_BLK));
            check("DAW VOC_EXT 0 NaN & 0 clip", d_nan == 0 && d_clip == 0);
            check("DAW VOC_EXT sidechain modulates output vs silent",
                  daw_rms_act > 0.015f && daw_rms_act > daw_rms_sil * 4.0f);
            fl_daw_deactivate(daw);
            fl_daw_destroy(daw);
        }
    }
#endif
}

int main(void)
{
    mi_w3_bind_fx(&ul_w3_hooks);
    mi_w3_bind_synth(&ul_w3_hooks);
    ul_lufs_init(&ul_lufs_master, FS);

    printf("=== Wave 3 Vocoder & In-Memory Audio Decoder Test Suite ===\n");
    test_wav_decoders_and_resampling();
    test_magic_guards_and_corruption();
    test_real_compressed_fixtures();
    test_w3_vocoder_f32_and_file_deck();
    test_voc_ext_and_sysex();

    printf("\nRESULT: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
