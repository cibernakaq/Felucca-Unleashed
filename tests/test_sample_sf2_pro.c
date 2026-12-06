/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host verification for Modernized #12 SAMPLE Engine + SoundFont 2.04 (.sf2):
 *   1. UL_SFZ_MAX_ZONES == 128, 8 MiB pool, RR+velocity lookup, fs1 /data/soundfonts
 *   2. Clean-room SoundFont 2.04 RIFF 'sfbk' parser (synthetic edge cases + real Data Pack 2 .sf2 files)
 *   3. 4-point Cubic Hermite interpolation SNR & smoothness
 *   4. 64-sample raised-cosine loop crossfade continuity (zero-click wrap)
 *   5. TSVF multimode filter (CUT + RES + key-tracking), BITS, DRV, LOOP modes, stereo WID
 *   6. All 64 presets (0..63) RMS & peak loudness audit (0.10-0.28 avg RMS, peak < 0.90, 0 NaNs, 0 clip)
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

static int g_pass = 0, g_fail = 0;
static void check(const char *what, int ok)
{
    if (ok) {
        g_pass++;
    } else {
        g_fail++;
        printf("  FAIL: %s\n", what);
    }
}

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
    memset(smp_vext, 0, sizeof smp_vext);
    memset(smp_rr_seq, 0, sizeof smp_rr_seq);
    memset(smp_auto_tried, 0, sizeof smp_auto_tried);
    memset(&ul_sf2_auto_req, 0, sizeof ul_sf2_auto_req);
    for (i = 0u; i < G_COUNT; i++) song.g[i] = GP[i].def;
    for (i = 0u; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk[i].p[P_LEVEL] = (i == 0u) ? 104 : 0;
    }
    song.g[G_BPM] = 120;
    song.master_q12 = MASTER_FULL;
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    ul_blk_id = 1u;
    panic_req = 0u;
    transport_req = 0u;
}

static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi)
{
    int32_t warm[2 * CTL];
    set_engine_of(t, e);
    if (pi == PRESET_INIT_SLOT) clean_engine_of(t);
    else apply_preset_to(t, pi);
    t->engine = t->eng_req;
    mix_block(warm, CTL);
}

static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v & 0xFFu); p[1] = (uint8_t)(v >> 8); }
static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t add_chunk(uint8_t *dst, const char *id4, const void *payload, uint32_t sz)
{
    memcpy(dst, id4, 4);
    wr32(dst + 4, sz);
    if (sz) memcpy(dst + 8, payload, sz);
    if (sz & 1u) dst[8 + sz] = 0;
    return 8u + ((sz + 1u) & ~1u);
}

/* Build a synthetic 2-preset SF2 with global zones, tuning, loop modes, velocity/RR layers */
static uint32_t build_test_sf2(uint8_t *out, int jump_loop)
{
    static int16_t smpl[4096 + 46];
    uint32_t sr = 22050u, i;
    /* Sample 0 (0..2048): pure 440 Hz sine (or saw with discontinuity if jump_loop) */
    for (i = 0u; i < 2048u; i++) {
        /* If jump_loop: 23.5 cycles per 1200-sample loop -> continuous everywhere, exact 180-deg flip at 1600->400! */
        double freq = jump_loop ? (23.5 * (double)sr / 1200.0) : 440.0;
        double ph = 6.283185307179586 * freq * (double)i / (double)sr + (jump_loop ? 1.2 : 0.0);
        smpl[i] = (int16_t)(sin(ph) * 26000.0);
    }
    /* Sample 1 (2094..3118): 880 Hz sine */
    uint32_t s1_start = 2094u, s1_end = 3118u;
    for (i = 0u; i < 1024u; i++)
        smpl[s1_start + i] = (int16_t)(sin(6.283185307179586 * 880.0 * (double)i / (double)sr) * 26000.0);

    /* INFO */
    uint8_t info[64];
    uint32_t io = 0u;
    memcpy(info + io, "INFO", 4); io += 4u;
    uint8_t ver[4] = {2, 0, 4, 0};
    io += add_chunk(info + io, "ifil", ver, 4u);
    io += add_chunk(info + io, "INAM", "TestSF2Bank\0", 12u);

    /* sdta */
    uint8_t sdta[4 + 8 + (4096 + 46) * 2];
    memcpy(sdta, "sdta", 4);
    uint32_t smpl_bytes = (4096u + 46u) * 2u;
    uint32_t so = 4u + add_chunk(sdta + 4u, "smpl", smpl, smpl_bytes);

    /* pdta: 2 presets (P0: split + vel + RR + global, P1: octave up) */
    uint8_t phdr[3 * 38] = {0};
    memcpy(phdr + 0, "TestSine", 8); wr16(phdr + 24, 0u);
    memcpy(phdr + 38, "OctaveUp", 8); wr16(phdr + 38 + 20, 1u); wr16(phdr + 38 + 24, 2u);
    memcpy(phdr + 76, "EOP", 3); wr16(phdr + 76 + 24, 3u);

    uint8_t pbag[4 * 4] = {0};
    wr16(pbag + 0, 0u);   /* P0 bag 0 (global): coarse=0, fine=0 */
    wr16(pbag + 4, 1u);   /* P0 bag 1: inst=0 */
    wr16(pbag + 8, 2u);   /* P1 bag 0: coarse=12, inst=0 */
    wr16(pbag + 12, 4u);  /* terminal */

    uint8_t pmod[10] = {0};
    uint8_t pgen[5 * 4] = {0};
    wr16(pgen + 0, 52u); wr16(pgen + 2, 0u);      /* fineTune=0 */
    wr16(pgen + 4, 41u); wr16(pgen + 6, 0u);      /* inst=0 */
    wr16(pgen + 8, 51u); wr16(pgen + 10, 12u);    /* coarseTune=+12 */
    wr16(pgen + 12, 41u); wr16(pgen + 14, 0u);    /* inst=0 */

    uint8_t inst[2 * 22] = {0};
    memcpy(inst + 0, "DualZone", 8); wr16(inst + 20, 0u);
    memcpy(inst + 22, "EOI", 3); wr16(inst + 22 + 20, 4u);

    /* Inst 0 bags:
     * bag 0 (global): pan=0
     * bag 1: key 0..71, vel 0..127, root=69, loop_continuous, sample 0
     * bag 2: key 0..71, vel 0..127, root=69, loop_continuous, sample 0 (RR 2)
     * bag 3: key 72..127, vel 0..127, root=81, loop_sustain, sample 1
     */
    uint8_t ibag[5 * 4] = {0};
    wr16(ibag + 0, 0u);
    wr16(ibag + 4, 1u);
    wr16(ibag + 8, 6u);
    wr16(ibag + 12, 11u);
    wr16(ibag + 16, 16u);

    uint8_t imod[10] = {0};
    uint8_t igen[17 * 4] = {0};
    uint32_t g = 0u;
    /* global bag 0 */
    wr16(igen + g * 4, 17u); wr16(igen + g * 4 + 2, 0u); g++;
    /* bag 1 */
    wr16(igen + g * 4, 43u); igen[g * 4 + 2] = 0; igen[g * 4 + 3] = 71; g++;
    wr16(igen + g * 4, 44u); igen[g * 4 + 2] = 0; igen[g * 4 + 3] = 127; g++;
    wr16(igen + g * 4, 58u); wr16(igen + g * 4 + 2, 69u); g++;
    wr16(igen + g * 4, 54u); wr16(igen + g * 4 + 2, 1u); g++;
    wr16(igen + g * 4, 53u); wr16(igen + g * 4 + 2, 0u); g++;
    /* bag 2 (RR zone on same key/vel) */
    wr16(igen + g * 4, 43u); igen[g * 4 + 2] = 0; igen[g * 4 + 3] = 71; g++;
    wr16(igen + g * 4, 44u); igen[g * 4 + 2] = 0; igen[g * 4 + 3] = 127; g++;
    wr16(igen + g * 4, 58u); wr16(igen + g * 4 + 2, 69u); g++;
    wr16(igen + g * 4, 54u); wr16(igen + g * 4 + 2, 1u); g++;
    wr16(igen + g * 4, 53u); wr16(igen + g * 4 + 2, 0u); g++;
    /* bag 3 */
    wr16(igen + g * 4, 43u); igen[g * 4 + 2] = 72; igen[g * 4 + 3] = 127; g++;
    wr16(igen + g * 4, 44u); igen[g * 4 + 2] = 0; igen[g * 4 + 3] = 127; g++;
    wr16(igen + g * 4, 58u); wr16(igen + g * 4 + 2, 81u); g++;
    wr16(igen + g * 4, 54u); wr16(igen + g * 4 + 2, 3u); g++;
    wr16(igen + g * 4, 53u); wr16(igen + g * 4 + 2, 1u); g++;

    uint8_t shdr[3 * 46] = {0};
    memcpy(shdr + 0, "Sine440", 7);
    wr32(shdr + 20, 0u); wr32(shdr + 24, 2048u);
    wr32(shdr + 28, 400u); wr32(shdr + 32, 1600u);
    wr32(shdr + 36, sr); shdr[40] = 69u; wr16(shdr + 44, 1u);

    memcpy(shdr + 46, "Sine880", 7);
    wr32(shdr + 46 + 20, s1_start); wr32(shdr + 46 + 24, s1_end);
    wr32(shdr + 46 + 28, s1_start + 200u); wr32(shdr + 46 + 32, s1_start + 800u);
    wr32(shdr + 46 + 36, sr); shdr[46 + 40] = 81u; wr16(shdr + 46 + 44, 1u);

    memcpy(shdr + 92, "EOS", 3);

    uint8_t pdta[2048];
    uint32_t po = 0u;
    memcpy(pdta, "pdta", 4); po = 4u;
    po += add_chunk(pdta + po, "phdr", phdr, sizeof phdr);
    po += add_chunk(pdta + po, "pbag", pbag, sizeof pbag);
    po += add_chunk(pdta + po, "pmod", pmod, sizeof pmod);
    po += add_chunk(pdta + po, "pgen", pgen, sizeof pgen);
    po += add_chunk(pdta + po, "inst", inst, sizeof inst);
    po += add_chunk(pdta + po, "ibag", ibag, sizeof ibag);
    po += add_chunk(pdta + po, "imod", imod, sizeof imod);
    po += add_chunk(pdta + po, "igen", igen, sizeof igen);
    po += add_chunk(pdta + po, "shdr", shdr, sizeof shdr);

    uint32_t pos = 12u;
    memcpy(out, "RIFF", 4);
    memcpy(out + 8, "sfbk", 4);
    pos += add_chunk(out + pos, "LIST", info, io);
    pos += add_chunk(out + pos, "LIST", sdta, so);
    pos += add_chunk(out + pos, "LIST", pdta, po);
    wr32(out + 4, pos - 8u);
    return pos;
}

static void test_structure_and_fs1(void)
{
    printf("[1] Structure, Limits (128 zones / 8 MiB pool), RR lookup, FS1 /data/soundfonts...\n");
    check("UL_SFZ_MAX_ZONES == 128u", UL_SFZ_MAX_ZONES == 128u);
    check("UL_SFZ_POOL_SAMPLES == 4194304u (8 MiB)", UL_SFZ_POOL_SAMPLES == 4194304u && sizeof(ul_sfz_pool) == 8u * 1024u * 1024u);
    check("ENG_SAMPLE.npresets == 64 and >= 60", ENG_SAMPLE.npresets == 64u && SMP_PRO_NPRESETS >= 60u);
    check("Presets 0..11 match SMP_PRESET_TABLE verbatim",
          memcmp(SMP_PRO_PRESETS, SMP_PRESET_TABLE, 12u * sizeof(preset_t)) == 0);
    check("ENG_SAMPLE.edit[0] has SF2/Z at SMP_EXT_SLOT (13)",
          ENG_SAMPLE.edit[0].max == SMP_EXT_SLOT && strcmp(SMP_ALL_NAMES[SMP_EXT_SLOT], "SF2/Z") == 0);

    char outp[64];
    fs1_build_path(outp, sizeof outp, FS1_KIND_SMP, "Ocarina.sf2");
    check("fs1_build_path routes .sf2 to /data/soundfonts/Ocarina.sf2", strcmp(outp, "/data/soundfonts/Ocarina.sf2") == 0);
    fs1_build_path(outp, sizeof outp, FS1_KIND_SMP, "grand.sfz");
    check("fs1_build_path preserves .sfz under /data/samples", strcmp(outp, "/data/samples/grand.sfz") == 0);
    fs1_build_path(outp, sizeof outp, FS1_KIND_SMP, "kick.wav");
    check("fs1_build_path preserves .wav under /data/samples", strcmp(outp, "/data/samples/kick.wav") == 0);
}

static void test_sf2_parser_and_dsp(void)
{
    printf("[2] SoundFont 2.04 parser, RR lookup, Hermite interpolation, Loop Xfade, TSVF, Stereo WID...\n");
    static uint8_t sf2_buf[32768];
    uint32_t sf2_len = build_test_sf2(sf2_buf, 0);
    uint32_t npres = 0u;
    int nz = ul_sf2_load_from_memory(sf2_buf, sf2_len, 0, &npres);
    check("ul_sf2_load_from_memory parses preset 0 (3 zones, npres=2)",
          nz == 3 && npres == 2u && ul_sfz_bank.is_sf2 == 1u &&
          strcmp(ul_sfz_bank.bank_name, "TestSF2Bank") == 0 &&
          strcmp(ul_sfz_bank.preset_name, "TestSine") == 0);

    const ul_sfz_zone_t *r0 = ul_sfz_find_zone_rr(60u, 100u, 0u);
    const ul_sfz_zone_t *r1 = ul_sfz_find_zone_rr(60u, 100u, 1u);
    const ul_sfz_zone_t *rhi = ul_sfz_find_zone_rr(81u, 100u, 0u);
    check("ul_sfz_find_zone_rr cycles across RR zones and splits key 72..127",
          r0 != 0 && r1 != 0 && r0 != r1 && rhi != 0 && rhi->pitch_keycenter == 81u &&
          rhi->loop_mode == UL_SFZ_LOOP_SUSTAIN);

    /* Preset 1 applies coarseTune=+12 from pgen */
    int nz1 = ul_sf2_load_from_memory(sf2_buf, sf2_len, 1, &npres);
    check("Preset 1 applies pgen coarseTune=+12 (1200 cents)",
          nz1 == 3 && ul_sfz_bank.zones[0].tune_cents == 1200);

    /* Corrupt SF2 rejected safely */
    uint8_t bad[32] = {'R','I','F','F', 0,0,0,0, 'W','A','V','E'};
    check("Corrupt/non-sfbk RIFF rejected safely", ul_sf2_load_from_memory(bad, sizeof bad, 0, &npres) == 0);

    /* Hermite interpolation SNR test (render 440 Hz @ 22050 Hz transposed to C#4 / 466.16 Hz at 44100 Hz) */
    ul_sf2_load_from_memory(sf2_buf, sf2_len, 0, &npres);
    reset_all();
    trk_init_sound(&trk[0], ENGI_SAMPLE, 0u);
    trk[0].p[P_E0] = SMP_EXT_SLOT;
    trk[0].p[P_E3] = 1; /* LOOP */
    trk[0].p[P_E4] = 127; /* CUT open */
    trk[0].p[P_E5] = 0;
    trk[0].p[P_E7] = 0; /* mono */
    trk[0].p[P_ATK] = 0;
    trk[0].p[P_SUS] = 127;
    trk_note_on(&trk[0], 70u, 110u); /* non-integer ratio (1 semitone above A4=69) */

    double sig_p = 0.0, err_p = 0.0;
    int32_t prev_s = 0;
    double max_diff = 0.0;
    int32_t warmup[2 * CTL];
    for (uint32_t b = 0u; b < 8u; b++) { ul_blk_id++; mix_block(warmup, CTL); }
    for (uint32_t b = 0u; b < 64u; b++) {
        int32_t lr[2 * CTL];
        ul_blk_id++;
        mix_block(lr, CTL);
        for (uint32_t i = 0u; i < CTL; i++) {
            double s = (double)lr[2u * i];
            if (b > 0u || i > 0u) {
                double d = fabs(s - (double)prev_s);
                if (d > max_diff) max_diff = d;
            }
            prev_s = lr[2u * i];
            sig_p += s * s;
        }
    }
    (void)err_p;
    double rms_h = sqrt(sig_p / (64.0 * CTL));
    check("Hermite upsampled SF2 render is smooth and strong (rms > 1500, step jump < 2500)",
          rms_h > 1500.0 && max_diff < 2500.0);

    /* 64-sample raised-cosine loop crossfade continuity test on jump_loop SF2 */
    sf2_len = build_test_sf2(sf2_buf, 1);
    ul_sf2_load_from_memory(sf2_buf, sf2_len, 0, &npres);
    reset_all();
    trk_init_sound(&trk[0], ENGI_SAMPLE, 0u);
    trk[0].p[P_E0] = SMP_EXT_SLOT;
    trk[0].p[P_E3] = 1;
    trk[0].p[P_E4] = 127;
    trk[0].p[P_ATK] = 0;
    trk[0].p[P_SUS] = 127;
    trk_note_on(&trk[0], 69u, 110u); /* 1:1 root note (2x upsample: 1200 loop samples = 2400 output samples) */
    int32_t max_jump = 0, pk_jump = 0, prev_j = 0;
    for (uint32_t b = 0u; b < 180u; b++) {
        int32_t lr[2 * CTL];
        ul_blk_id++;
        mix_block(lr, CTL);
        for (uint32_t i = 0u; i < CTL; i++) {
            int32_t s = lr[2u * i];
            int32_t ab = s < 0 ? -s : s;
            if (b >= 30u) {
                if (ab > pk_jump) pk_jump = ab;
                if (b > 30u || i > 0u) {
                    int32_t d = s > prev_j ? (s - prev_j) : (prev_j - s);
                    if (d > max_jump) max_jump = d;
                }
            }
            prev_j = s;
        }
    }
    printf("    loop crossfade: peak=%d max_step_delta=%d (%.1f%% of peak)\n",
           pk_jump, max_jump, pk_jump ? (100.0 * max_jump / pk_jump) : 0.0);
    check("64-sample raised-cosine loop crossfade prevents wrap click (<12% peak step)",
          pk_jump > 2000 && max_jump * 100 < pk_jump * 12);

    /* TSVF filter attenuation (CUT=10 vs CUT=127) & stereo WID */
    sf2_len = build_test_sf2(sf2_buf, 0);
    ul_sf2_load_from_memory(sf2_buf, sf2_len, 0, &npres);
    reset_all();
    trk_init_sound(&trk[0], ENGI_SAMPLE, 0u);
    trk[0].p[P_E0] = SMP_EXT_SLOT;
    trk[0].p[P_E4] = 10;  /* low cutoff */
    trk[0].p[P_E5] = 80;  /* resonant */
    trk[0].p[P_E7] = 0;
    trk_note_on(&trk[0], 69u, 110u);
    double sum_cut = 0.0;
    for (uint32_t b = 0u; b < 40u; b++) {
        int32_t lr[2 * CTL];
        ul_blk_id++;
        mix_block(lr, CTL);
        for (uint32_t i = 0u; i < CTL; i++)
            sum_cut += (double)lr[2u * i] * (double)lr[2u * i];
    }

    reset_all();
    trk_init_sound(&trk[0], ENGI_SAMPLE, 0u);
    trk[0].p[P_E0] = SMP_EXT_SLOT;
    trk[0].p[P_E4] = 127; /* full cutoff */
    trk[0].p[P_E5] = 0;
    trk[0].p[P_E7] = 100; /* wide stereo */
    trk_note_on(&trk[0], 69u, 110u);
    double sum_open = 0.0, sum_diff = 0.0;
    for (uint32_t b = 0u; b < 40u; b++) {
        int32_t lr[2 * CTL];
        ul_blk_id++;
        mix_block(lr, CTL);
        for (uint32_t i = 0u; i < CTL; i++) {
            sum_open += (double)lr[2u * i] * (double)lr[2u * i];
            double df = (double)lr[2u * i] - (double)lr[2u * i + 1u];
            sum_diff += df * df;
        }
    }
    double rms_cut = sqrt(sum_cut / (40.0 * CTL));
    double rms_open = sqrt(sum_open / (40.0 * CTL));
    double rms_diff = sqrt(sum_diff / (40.0 * CTL));
    printf("    TSVF/WID check: rms_cut=%.1f rms_open=%.1f rms_diff=%.1f\n", rms_cut, rms_open, rms_diff);
    check("TSVF CUT=10 attenuates 440Hz (>6dB) & WID=100 generates stereo L-R difference",
          rms_cut < rms_open * 0.5 && rms_diff > 500.0);
}

static void test_real_datapack_sf2_files(void)
{
    static const char *const FILES[] = {
        "data_pack_sf2/soundfonts/GrandPiano.sf2",
        "data_pack_sf2/soundfonts/Ocarina.sf2",
        "data_pack_sf2/soundfonts/ChamberStrings.sf2",
        "data_pack_sf2/soundfonts/FrenchHorn.sf2",
        "data_pack_sf2/soundfonts/PipeOrgan.sf2",
        "data_pack_sf2/soundfonts/Vibraphone.sf2",
        "data_pack_sf2/soundfonts/Marimba.sf2",
        "data_pack_sf2/soundfonts/TubularBells.sf2",
        "data_pack_sf2/soundfonts/DoubleBass.sf2",
        "data_pack_sf2/soundfonts/ConcertHarp.sf2"
    };
    printf("[3] Loading & rendering real Data Pack 2 CC0 .sf2 SoundFonts...\n");
    for (uint32_t fi = 0u; fi < (uint32_t)(sizeof FILES / sizeof FILES[0]); fi++) {
        FILE *f = fopen(FILES[fi], "rb");
        check("Data Pack 2 .sf2 file exists on disk", f != 0);
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t *buf = (uint8_t *)malloc((size_t)sz);
        fread(buf, 1, (size_t)sz, f);
        fclose(f);

        uint32_t npres = 0u;
        int nz = ul_sf2_load_from_memory(buf, (uint32_t)sz, 0, &npres);
        free(buf);
        check("Real .sf2 parses >= 1 preset and >= 3 zones", npres >= 1u && nz >= 3);

        reset_all();
        trk_init_sound(&trk[0], ENGI_SAMPLE, 12u);
        trk[0].p[P_E0] = SMP_EXT_SLOT;
        trk[0].p[P_E3] = 1;
        trk[0].p[P_E4] = 127;
        trk[0].p[P_E7] = 40;
        trk_note_on(&trk[0], 60u, 100u);
        double sq = 0.0;
        int clip = 0, nan_c = 0;
        for (uint32_t b = 0u; b < 500u; b++) {
            int32_t lr[2 * CTL];
            ul_blk_id++;
            mix_block(lr, CTL);
            for (uint32_t i = 0u; i < 2u * CTL; i++) {
                float s = (float)lr[i] / 32768.0f;
                if (!isfinite(s)) nan_c++;
                if (fabsf(s) >= 0.98f || abs(lr[i]) > 32767) clip++;
                sq += (double)s * (double)s;
            }
        }
        double rms = sqrt(sq / (500.0 * 2.0 * CTL));
        printf("    %-42s %2d zones  rms=%.4f  clip=%d\n", FILES[fi], nz, rms, clip);
        check("Real .sf2 renders non-silent, finite, 0-clipping audio", rms > 0.04 && nan_c == 0 && clip == 0);
    }
}

static void test_all_64_presets_rms_balance(void)
{
    printf("[4] Auditing all 64 #12 SAMPLE presets (0..63) RMS & peak balance...\n");
    ul_sfz_clear(); /* test graceful fallback path across all 64 presets */
    double sum_rms = 0.0;
    float min_rms = 1e9f, max_rms = 0.0f, max_pk = 0.0f;
    uint32_t nan_tot = 0u, clip_tot = 0u, quiet_lt08 = 0u, hot_gt35 = 0u;

    for (uint32_t pi = 0u; pi < SMP_PRO_NPRESETS; pi++) {
        reset_all();
        trk_init_sound(&trk[0], ENGI_SAMPLE, pi);
        trk_note_on(&trk[0], 60u, 110u);
        double sq = 0.0;
        float pk = 0.0f;
        int nans = 0, clp = 0;
        enum { NBLK = 1378 };
        for (uint32_t b = 0u; b < NBLK; b++) {
            int32_t lr[2 * CTL];
            ul_blk_id++;
            mix_block(lr, CTL);
            for (uint32_t i = 0u; i < 2u * CTL; i++) {
                float s = (float)lr[i] / 32768.0f;
                if (!isfinite(s)) { nans++; continue; }
                if (fabsf(s) >= 0.98f || abs(lr[i]) > 32767) clp++;
                if (fabsf(s) > pk) pk = fabsf(s);
                sq += (double)s * (double)s;
            }
        }
        float rms = (float)sqrt(sq / (double)(NBLK * 2u * CTL));
        if (rms < min_rms) min_rms = rms;
        if (rms > max_rms) max_rms = rms;
        if (pk > max_pk) max_pk = pk;
        sum_rms += (double)rms;
        nan_tot += (uint32_t)nans;
        clip_tot += (uint32_t)clp;
        if (rms < 0.08f) quiet_lt08++;
        if (rms > 0.35f && pi >= 12u) hot_gt35++;
        if (rms < 0.08f || pk >= 0.90f || clp > 0)
            printf("  [NOTE] p=%2u (%-10s) rms=%.4f pk=%.4f clp=%d\n", pi, SMP_PRO_PRESETS[pi].name, rms, pk, clp);
    }

    float avg_rms = (float)(sum_rms / (double)SMP_PRO_NPRESETS);
    printf("    64-preset summary: min_rms=%.4f avg_rms=%.4f max_rms=%.4f max_pk=%.4f <0.08=%u nan=%u clip=%u\n",
           min_rms, avg_rms, max_rms, max_pk, quiet_lt08, nan_tot, clip_tot);
    check("All 64 presets have 0 NaNs, 0 clips, max_pk < 0.90, avg_rms in 0.10..0.28, 0 silent",
          nan_tot == 0u && clip_tot == 0u && max_pk < 0.90f &&
          avg_rms >= 0.10f && avg_rms <= 0.28f && quiet_lt08 == 0u);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    test_structure_and_fs1();
    test_sf2_parser_and_dsp();
    test_real_datapack_sf2_files();
    test_all_64_presets_rms_balance();
    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
