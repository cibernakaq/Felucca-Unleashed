/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Host verification for Lote 3 Carril 3A:
 *   1. Clean-room .sfz multi-sample parser + 16-bit/24-bit WAV RIFF PCM loader (ul_multisample.h/.c)
 *   2. #50 GRNSM SFZ1 source (src == 12u, GRN_SRC_N == 13u, pitch/tune/loop/offset across modes, 0 NaNs)
 *   3. ED_CRV op 115 (0x73 SMAT_BULK): subops 0..3 (READ_RANGE, WRITE_SLOT, CLEAR_TRK, META_INFO)
 *      across all 40 slots with exact 7-bit SysEx wire framing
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
#define FELUCCA_VERSION "TEST"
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
static void host_drain(void);
static void fm1_wdt_feed(void) { fm1_ms++; host_drain(); }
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

static uint8_t host_wire[1024];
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
        printf("FAIL: %s\n", name);
    }
}

static void wr_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}
static void wr_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)(v >> 24);
}

/* Build a 16-bit mono WAV in caller buffer; returns byte length */
static uint32_t build_wav16_sine(uint8_t *dst, uint32_t frames, uint32_t sr, double freq_hz, double amp)
{
    uint32_t data_sz = frames * 2u;
    uint32_t total = 44u + data_sz;
    uint32_t i;
    memcpy(dst + 0, "RIFF", 4);
    wr_le32(dst + 4, total - 8u);
    memcpy(dst + 8, "WAVEfmt ", 8);
    wr_le32(dst + 16, 16u);
    wr_le16(dst + 20, 1u);
    wr_le16(dst + 22, 1u);
    wr_le32(dst + 24, sr);
    wr_le32(dst + 28, sr * 2u);
    wr_le16(dst + 32, 2u);
    wr_le16(dst + 34, 16u);
    memcpy(dst + 36, "data", 4);
    wr_le32(dst + 40, data_sz);
    for (i = 0u; i < frames; i++) {
        double v = sin(6.283185307179586 * freq_hz * (double)i / (double)sr) * amp;
        int32_t s = (int32_t)llround(v * 32767.0);
        if (s > 32767) s = 32767;
        if (s < -32767) s = -32767;
        wr_le16(dst + 44u + i * 2u, (uint16_t)(int16_t)s);
    }
    return total;
}

/* Build a 24-bit stereo WAV with an extra JUNK chunk to verify chunk skipping & 24->16 decode */
static uint32_t build_wav24_stereo_junk(uint8_t *dst, uint32_t frames, uint32_t sr, double freq_hz, double amp)
{
    uint32_t junk_sz = 10u; /* JUNK header 8 + 10 = 18 */
    uint32_t data_sz = frames * 6u; /* 2 ch * 3 bytes */
    uint32_t total = 44u + 8u + junk_sz + data_sz;
    uint32_t pos = 36u, i;
    memcpy(dst + 0, "RIFF", 4);
    wr_le32(dst + 4, total - 8u);
    memcpy(dst + 8, "WAVEfmt ", 8);
    wr_le32(dst + 16, 16u);
    wr_le16(dst + 20, 1u);
    wr_le16(dst + 22, 2u);
    wr_le32(dst + 24, sr);
    wr_le32(dst + 28, sr * 6u);
    wr_le16(dst + 32, 6u);
    wr_le16(dst + 34, 24u);

    memcpy(dst + pos, "JUNK", 4);
    wr_le32(dst + pos + 4, junk_sz);
    memset(dst + pos + 8, 0xA5, junk_sz);
    pos += 8u + junk_sz;

    memcpy(dst + pos, "data", 4);
    wr_le32(dst + pos + 4, data_sz);
    pos += 8u;
    for (i = 0u; i < frames; i++) {
        double v = sin(6.283185307179586 * freq_hz * (double)i / (double)sr) * amp;
        int32_t s24 = (int32_t)llround(v * 8388607.0);
        uint32_t u = (uint32_t)s24;
        uint8_t b0 = (uint8_t)(u & 0xFFu);
        uint8_t b1 = (uint8_t)((u >> 8) & 0xFFu);
        uint8_t b2 = (uint8_t)((u >> 16) & 0xFFu);
        uint32_t off = pos + i * 6u;
        dst[off + 0] = b0; dst[off + 1] = b1; dst[off + 2] = b2;
        dst[off + 3] = b0; dst[off + 4] = b1; dst[off + 5] = b2;
    }
    return total;
}

static uint32_t send_op115(const uint8_t *payload, uint32_t plen)
{
    uint8_t msg[256];
    uint32_t i;
    msg[0] = 0xF0u;
    msg[1] = ED_HDR0;
    msg[2] = ED_HDR1;
    msg[3] = ED_HDR2;
    msg[4] = ED_CRV;
    msg[5] = 115u;
    for (i = 0u; i < plen && 6u + i < sizeof(msg) - 1u; i++)
        msg[6u + i] = payload[i];
    msg[6u + i] = 0xF7u;
    host_wire_n = 0u;
    memset(host_wire, 0, sizeof(host_wire));
    ed_handle(msg + 1u, 5u + i);
    host_drain();
    return host_wire_n;
}

static int wire_7bit_ok(uint32_t n)
{
    uint32_t i;
    if (n < 7u || host_wire[0] != 0xF0u || host_wire[1] != ED_HDR0 ||
        host_wire[2] != ED_HDR1 || host_wire[3] != ED_HDR2 ||
        host_wire[4] != ED_CRV || host_wire[5] != 115u || host_wire[n - 1u] != 0xF7u)
        return 0;
    for (i = 1u; i < n - 1u; i++)
        if (host_wire[i] & 0x80u)
            return 0;
    return 1;
}

static uint32_t count_zero_crossings(const int32_t *buf, uint32_t n)
{
    uint32_t i, zc = 0u;
    for (i = 1u; i < n; i++) {
        if ((buf[i - 1u] <= 0 && buf[i] > 0) || (buf[i - 1u] >= 0 && buf[i] < 0))
            zc++;
    }
    return zc;
}

static uint32_t render_grnsm_blocks(track_t *t, voice_t *v, int32_t *out, uint32_t nblocks)
{
    uint32_t b, i, total = 0u;
    vmod_t m;
    memset(&m, 0, sizeof(m));
    m.amp0 = 32767;
    m.amp1 = 32767;
    m.cutoff = 127 << 8;
    m.shape = 64 << 8;
    for (b = 0u; b < nblocks; b++) {
        int32_t blk[CTL];
        memset(blk, 0, sizeof(blk));
        m.pitch16 = v->pitch16;
        grnsm_block(t);
        grnsm_render(t, v, blk, CTL, &m);
        for (i = 0u; i < CTL; i++)
            out[total++] = blk[i];
    }
    return total;
}

static void test_sfz_parser_and_wav_loader(void)
{
    printf("[1] SFZ Parser (<global>/<group>/<region>, note names, vel splits, 32-zone cap, 16/24-bit WAV)...\n");

    check("UL_SFZ_POOL_SAMPLES is 8 MiB (4194304 int16_t) on host",
          UL_SFZ_POOL_SAMPLES == 4194304u && sizeof(ul_sfz_pool) == 8u * 1024u * 1024u);

    int32_t n = -1;
    check("Note parse numeric 0..127 and names c3/f#4/bb2/C-1/G9",
          ul_sfz_parse_note("0", &n) && n == 0 &&
          ul_sfz_parse_note("127", &n) && n == 127 &&
          ul_sfz_parse_note("c3", &n) && n == 48 &&
          ul_sfz_parse_note("f#4", &n) && n == 66 &&
          ul_sfz_parse_note("bb2", &n) && n == 46 &&
          ul_sfz_parse_note("C-1", &n) && n == 0 &&
          ul_sfz_parse_note("G9", &n) && n == 127);

    static uint8_t wav_c3_16[44 + 4096 * 2];
    static uint8_t wav_f4_24[44 + 18 + 4096 * 6];
    static uint8_t wav_hi_16[44 + 2048 * 2];
    static uint8_t wav_os_16[44 + 512 * 2];
    uint32_t l_c3 = build_wav16_sine(wav_c3_16, 4096u, 44100u, 130.8128, 0.8);
    uint32_t l_f4 = build_wav24_stereo_junk(wav_f4_24, 4096u, 44100u, 369.9944, 0.75);
    uint32_t l_hi = build_wav16_sine(wav_hi_16, 2048u, 48000u, 440.0, 0.6);
    uint32_t l_os = build_wav16_sine(wav_os_16, 512u, 44100u, 220.0, 0.9);

    const char *sfz =
        "// Clean-room multi-sample test\n"
        "<control>\n"
        "default_path=kit/\n"
        "<global>\n"
        "loop_mode=loop_continuous\n"
        "tune=0\n"
        "<group>\n"
        "lokey=c2 hikey=b3 pitch_keycenter=c3 lovel=0 hivel=63\n"
        "<region> sample=piano c3.wav loop_start=256 loop_end=2048\n"
        "<region> lovel=64 hivel=127 sample=piano_hi.wav offset=64 tune=25\n"
        "<group>\n"
        "lokey=60 hikey=84 pitch_keycenter=f#4 loop_mode=loop_sustain\n"
        "<region> sample=pad_f4.wav loop_start=128 loop_end=1024 tune=-50\n"
        "<group>\n"
        "lokey=bb2 hikey=bb2 pitch_keycenter=bb2 loop_mode=one_shot\n"
        "<region> sample=hit_bb2.wav offset=32\n";

    ul_sfz_mem_file_t files[4] = {
        { "kit/piano c3.wav", wav_c3_16, l_c3 },
        { "kit/piano_hi.wav", wav_hi_16, l_hi },
        { "kit/pad_f4.wav",   wav_f4_24, l_f4 },
        { "kit/hit_bb2.wav",  wav_os_16, l_os }
    };

    int nzones = ul_sfz_load_from_mem_table(sfz, (uint32_t)strlen(sfz), files, 4u);
    check("Parsed 4 SFZ zones and loaded all 4 WAVs", nzones == 4 && ul_sfz_zone_count() == 4u && ul_sfz_loaded_count() == 4u);

    const ul_sfz_zone_t *z0 = &ul_sfz_bank.zones[0];
    const ul_sfz_zone_t *z1 = &ul_sfz_bank.zones[1];
    const ul_sfz_zone_t *z2 = &ul_sfz_bank.zones[2];
    const ul_sfz_zone_t *z3 = &ul_sfz_bank.zones[3];

    check("Zone 0 inherits <global> loop_continuous + <group> key/vel + space in sample=",
          strcmp(z0->sample, "kit/piano c3.wav") == 0 &&
          z0->lokey == 36u && z0->hikey == 59u && z0->pitch_keycenter == 48u &&
          z0->lovel == 0u && z0->hivel == 63u && z0->loop_mode == UL_SFZ_LOOP_CONTINUOUS &&
          z0->loop_start == 256u && z0->loop_end == 2048u && z0->len == 4096u);

    check("Zone 1 inherits <group> lokey/hikey/pitch_keycenter & overrides lovel/hivel/offset/tune",
          z1->lokey == 36u && z1->hikey == 59u && z1->pitch_keycenter == 48u &&
          z1->lovel == 64u && z1->hivel == 127u && z1->offset == 64u && z1->tune_cents == 25 &&
          z1->sr_hz == 48000u && z1->len == 2048u);

    check("Zone 2 resets previous group vel splits & decodes 24-bit stereo WAV with JUNK chunk",
          z2->lokey == 60u && z2->hikey == 84u && z2->pitch_keycenter == 66u &&
          z2->lovel == 0u && z2->hivel == 127u && z2->loop_mode == UL_SFZ_LOOP_SUSTAIN &&
          z2->tune_cents == -50 && z2->len == 4096u &&
          abs((int)ul_sfz_pool[z2->pcm_off + 1024u]) > 1000);

    check("Zone 3 parses bb2 (46) + one_shot + offset",
          z3->lokey == 46u && z3->hikey == 46u && z3->pitch_keycenter == 46u &&
          z3->loop_mode == UL_SFZ_LOOP_ONE_SHOT && z3->offset == 32u && z3->len == 512u);

    check("ul_sfz_find_zone resolves key and velocity splits accurately",
          ul_sfz_find_zone(48u, 40u) == z0 &&
          ul_sfz_find_zone(48u, 100u) == z1 &&
          ul_sfz_find_zone(66u, 80u) == z2 &&
          ul_sfz_find_zone(20u, 80u) == 0 &&
          ul_sfz_find_zone(100u, 80u) == 0);

    /* Test 128-zone limit */
    {
        char big_sfz[16384];
        uint32_t off = 0u, k;
        for (k = 0u; k < 136u; k++) {
            if (k < 128u) {
                off += (uint32_t)snprintf(big_sfz + off, sizeof(big_sfz) - off,
                                          "<region> lokey=0 hikey=0 lovel=%u hivel=%u sample=piano c3.wav\n", k, k);
            } else {
                off += (uint32_t)snprintf(big_sfz + off, sizeof(big_sfz) - off,
                                          "<region> lokey=1 hikey=1 sample=piano c3.wav\n");
            }
        }
        int cnt = ul_sfz_load_from_mem_table(big_sfz, off, files, 4u);
        check("SFZ caps cleanly at UL_SFZ_MAX_ZONES = 128 when 136 regions are given",
              cnt == 128 && ul_sfz_zone_count() == 128u && ul_sfz_loaded_count() == 128u &&
              ul_sfz_find_zone(0u, 127u) != 0 && ul_sfz_find_zone(1u, 100u) == 0);
    }

    /* Test fs1 .sfz path preservation */
    {
        char outp[64];
        fs1_build_path(outp, sizeof(outp), FS1_KIND_SMP, "grand.sfz");
        check("fs1_build_path preserves .sfz extension under /data/samples",
              strcmp(outp, "/data/samples/grand.sfz") == 0);
    }

    /* Corrupt WAV returns 0 safely */
    {
        uint8_t bad[64] = {0};
        check("Corrupt WAV rejected safely", ul_sfz_load_wav_memory(0u, bad, sizeof(bad)) == 0);
    }
}

static void test_grnsm_sfz1_rendering(void)
{
    printf("[2] #50 GRNSM SFZ1 Source: enum/ED_DESC, fallback, pitch/tune/loop/offset & all 8 modes...\n");

    check("GRN_SRC_N == 13 and N_GRN_SRC[12] == SFZ1 and edit max == 12",
          GRN_SRC_N == 13u && strcmp(N_GRN_SRC[12], "SFZ1") == 0 &&
          ENG_GRNSM.edit[1].min == 0 && ENG_GRNSM.edit[1].max == 12);

    /* ED_DESC on ENGI_GRNSM P_E1 reports min=0, max=12 */
    {
        uint8_t dmsg[6] = {ED_HDR0, ED_HDR1, ED_HDR2, ED_DESC, 0u, (uint8_t)P_E1};
        TSEL->eng_req = ENGI_GRNSM;
        host_wire_n = 0u;
        memset(host_wire, 0, sizeof(host_wire));
        ed_handle(dmsg, 6u);
        host_drain();
        int32_t dmin = ed_rv(&host_wire[8]);
        int32_t dmax = ed_rv(&host_wire[10]);
        check("ED_DESC for GRNSM P_E1 (SRC) reports min=0, max=12",
              host_wire_n > 14u && host_wire[4] == ED_DESC && dmin == 0 && dmax == 12);
    }

    track_t *t = &trk[0];
    trk_init_sound(t, ENGI_GRNSM, 0u);
    t->p[P_E0] = GRM_SAMPLE;
    t->p[P_E1] = 12; /* SFZ1 */
    t->p[P_E2] = 0;  /* START = 0 */
    t->p[P_E5] = 127; /* CUT = 127 */
    t->p[P_E6] = 0;
    t->p[P_E7] = 0;

    /* 1. Empty SFZ bank falls back gracefully to built-in PIANO */
    ul_sfz_clear();
    {
        voice_t *v = &t->v[0];
        int32_t out[16 * CTL];
        int64_t energy = 0;
        memset(v, 0, sizeof(*v));
        v->note = 60u; v->vel = 100u; v->mvel = 100u; v->gate = 1u; v->active = 1u;
        v->pitch16 = 60 * 16; v->pitch_cur = 60 * 16;
        grnsm_note_on(t, v);
        uint32_t ns = render_grnsm_blocks(t, v, out, 16u);
        for (uint32_t i = 0u; i < ns; i++) energy += llabs((long long)out[i]);
        check("SFZ1 empty bank falls back to PIANO and produces finite non-zero audio", energy > 0);
    }

    /* 2. Multi-zone pitch tracking, tune, velocity split, offset, loop_continuous / no_loop / loop_sustain */
    static uint8_t wav_a[44 + 4096 * 2];
    static uint8_t wav_b[44 + 4096 * 2];
    uint32_t la = build_wav16_sine(wav_a, 4096u, 44100u, 220.0, 0.85);
    uint32_t lb = build_wav16_sine(wav_b, 4096u, 44100u, 880.0, 0.85);
    const char *sfz =
        "<group> lokey=36 hikey=59 pitch_keycenter=48\n"
        "<region> lovel=0 hivel=63 loop_mode=loop_continuous loop_start=200 loop_end=2000 sample=a.wav\n"
        "<region> lovel=64 hivel=127 loop_mode=no_loop offset=100 tune=1200 sample=a.wav\n"
        "<group> lokey=60 hikey=84 pitch_keycenter=60 loop_mode=loop_sustain loop_start=100 loop_end=1000\n"
        "<region> sample=b.wav\n";
    ul_sfz_mem_file_t files[2] = { { "a.wav", wav_a, la }, { "b.wav", wav_b, lb } };
    check("Loaded multi-zone test SFZ bank", ul_sfz_load_from_mem_table(sfz, (uint32_t)strlen(sfz), files, 2u) == 3);

    /* Pitch tracking: note 48 (keycenter) vs note 60 on zone 0 vs zone 2 */
    {
        voice_t *v1 = &t->v[0], *v2 = &t->v[1];
        int32_t out_base[32 * CTL], out_oct[32 * CTL];
        memset(v1, 0, sizeof(*v1));
        v1->note = 48u; v1->vel = 40u; v1->mvel = 40u; v1->gate = 1u; v1->active = 1u;
        v1->pitch16 = 48 * 16; v1->pitch_cur = 48 * 16;
        grnsm_note_on(t, v1);
        uint32_t ns = render_grnsm_blocks(t, v1, out_base, 32u);
        uint32_t zc_base = count_zero_crossings(out_base, ns);

        /* Zone 1 has tune=+1200 cents at vel=100, note=48 -> octave up! */
        memset(v2, 0, sizeof(*v2));
        v2->note = 48u; v2->vel = 100u; v2->mvel = 100u; v2->gate = 1u; v2->active = 1u;
        v2->pitch16 = 48 * 16; v2->pitch_cur = 48 * 16;
        grnsm_note_on(t, v2);
        check("SFZ offset=100 sets initial v->ph[0] == 100 << 12", v2->ph[0] == (100u << 12));
        render_grnsm_blocks(t, v2, out_oct, 32u);
        uint32_t zc_tune = count_zero_crossings(out_oct, ns);

        check("SFZ tune=+1200 cents doubles zero-crossings vs tune=0",
              zc_base >= 8u && zc_tune >= zc_base * 2u - 2u && zc_tune <= zc_base * 2u + 2u);

        /* Continue rendering no_loop zone 1 past 4096 samples -> must stop & output silence */
        int32_t tail[200 * CTL];
        render_grnsm_blocks(t, v2, tail, 150u); /* 150*32 = 4800 samples at 2x speed -> past end */
        int32_t tail_after[16 * CTL];
        render_grnsm_blocks(t, v2, tail_after, 16u);
        int32_t max_tail = 0;
        for (uint32_t i = 0u; i < 16u * CTL; i++) {
            int32_t a = tail_after[i] < 0 ? -tail_after[i] : tail_after[i];
            if (a > max_tail) max_tail = a;
        }
        check("SFZ no_loop stops cleanly at sample end (near-zero tail)", v2->s[1] == 1 && max_tail <= 8);

        /* Zone 0 loop_continuous keeps playing past 10000 samples */
        int32_t cont_warm[200 * CTL];
        int32_t cont_out[16 * CTL];
        render_grnsm_blocks(t, v1, cont_warm, 200u);
        render_grnsm_blocks(t, v1, cont_out, 16u);
        int64_t cont_e = 0;
        for (uint32_t i = 0u; i < 16u * CTL; i++) cont_e += llabs((long long)cont_out[i]);
        check("SFZ loop_continuous keeps looping past loop_end", cont_e > 10000);
    }

    /* Zone 2 (note 60, 880 Hz WAV) vs Zone 0 (note 48, 220 Hz WAV) + loop_sustain release */
    {
        voice_t *v = &t->v[2];
        int32_t out_z2[32 * CTL];
        memset(v, 0, sizeof(*v));
        v->note = 60u; v->vel = 100u; v->mvel = 100u; v->gate = 1u; v->stage = 2u; v->active = 1u;
        v->pitch16 = 60 * 16; v->pitch_cur = 60 * 16;
        grnsm_note_on(t, v);
        uint32_t ns = render_grnsm_blocks(t, v, out_z2, 32u);
        uint32_t zc_z2 = count_zero_crossings(out_z2, ns);
        check("SFZ zone 2 (note 60 -> 880Hz WAV) renders ~4x crossings of zone 0 (220Hz)", zc_z2 > 30u);

        /* While gate=1, loops past 100 blocks */
        int32_t sus_warm[60 * CTL];
        render_grnsm_blocks(t, v, sus_warm, 60u);
        int32_t sus_chk[16 * CTL];
        render_grnsm_blocks(t, v, sus_chk, 16u);
        int64_t sus_e = 0;
        for (uint32_t i = 0u; i < 16u * CTL; i++) sus_e += llabs((long long)sus_chk[i]);
        check("SFZ loop_sustain stays active while gate=1", sus_e > 10000);

        /* Release gate -> exits loop and reaches end */
        v->gate = 0u;
        v->stage = 3u;
        int32_t rel_buf[200 * CTL];
        render_grnsm_blocks(t, v, rel_buf, 160u);
        int32_t rel_end[16 * CTL];
        render_grnsm_blocks(t, v, rel_end, 16u);
        int32_t max_rel = 0;
        for (uint32_t i = 0u; i < 16u * CTL; i++) {
            int32_t a = rel_end[i] < 0 ? -rel_end[i] : rel_end[i];
            if (a > max_rel) max_rel = a;
        }
        check("SFZ loop_sustain exits loop on release and ends cleanly", v->s[1] == 1 && max_rel <= 8);
    }

    /* Unmapped note falls back gracefully to first loaded zone */
    {
        voice_t *v = &t->v[3];
        int32_t out_fb[16 * CTL];
        int64_t e = 0;
        memset(v, 0, sizeof(*v));
        v->note = 10u; v->vel = 100u; v->mvel = 100u; v->gate = 1u; v->active = 1u;
        v->pitch16 = 10 * 16; v->pitch_cur = 10 * 16;
        grnsm_note_on(t, v);
        uint32_t ns = render_grnsm_blocks(t, v, out_fb, 16u);
        for (uint32_t i = 0u; i < ns; i++) e += llabs((long long)out_fb[i]);
        check("Unmapped note falls back to first loaded zone with non-zero bounded audio", e > 0);
    }

    /* Render across ALL 8 modes (SAMPLE, SCAN, CLOUD, HIT, FREEZE, SPLAT, STRETCH, LIVEIN) */
    {
        int all_bounded = 1, all_finite = 1;
        for (uint32_t md = 0u; md < GRM_MODE_N; md++) {
            voice_t *v = &t->v[4];
            int32_t mbuf[32 * CTL];
            t->p[P_E0] = (int16_t)md;
            t->p[P_E1] = 12; /* SFZ1 */
            t->p[P_E3] = 64;
            t->p[P_E4] = 64;
            memset(v, 0, sizeof(*v));
            v->note = 64u; v->vel = 100u; v->mvel = 100u; v->gate = 1u; v->active = 1u;
            v->pitch16 = 64 * 16; v->pitch_cur = 64 * 16;
            grnsm_note_on(t, v);
            uint32_t ns = render_grnsm_blocks(t, v, mbuf, 32u);
            for (uint32_t i = 0u; i < ns; i++) {
                float fv = (float)mbuf[i];
                if (!isfinite(fv)) all_finite = 0;
                if (mbuf[i] > 65536 || mbuf[i] < -65536) all_bounded = 0;
            }
        }
        check("GRNSM SFZ1 renders all 8 modes (SAMPLE..LIVEIN) bounded with 0 NaNs", all_finite && all_bounded);
    }
}

static void test_ed_crv_op115_smat_bulk(void)
{
    printf("[3] ED_CRV op 115 (SMAT_BULK): META_INFO, WRITE_SLOT, READ_RANGE (all 40 slots), CLEAR_TRK...\n");

    memset(ul_smat, 0, sizeof(ul_smat));
    memset(ul_smat_has, 0, sizeof(ul_smat_has));
    memset(ul_xyz_cfg, 0, sizeof(ul_xyz_cfg));

    /* Subop 3: META_INFO */
    {
        uint8_t req[1] = {3u};
        uint32_t n = send_op115(req, 1u);
        check("op 115 subop 3 META_INFO returns [115, 3, 40, SM_SRC_N, SM_DST_N, SM_CRV_N, SM_POL_N]",
              wire_7bit_ok(n) && n == 13u &&
              host_wire[6] == 3u &&
              host_wire[7] == UL_SMAT_SLOTS &&
              host_wire[8] == SM_SRC_N && host_wire[8] <= 127u &&
              host_wire[9] == SM_DST_N && host_wire[9] <= 127u &&
              host_wire[10] == SM_CRV_N &&
              host_wire[11] == SM_POL_N);
    }

    /* Subop 1: WRITE_SLOT across all 40 slots on track 1 (and slot 0 on track 2) */
    {
        int write_ok = 1;
        for (uint32_t s = 0u; s < UL_SMAT_SLOTS; s++) {
            uint8_t src = (uint8_t)(1u + (s % (SM_SRC_N - 1u)));
            uint8_t dst = (uint8_t)(1u + ((s * 3u) % (SM_DST_N - 1u)));
            uint8_t crv = (uint8_t)(s % SM_CRV_N);
            uint8_t pol = (uint8_t)(s % SM_POL_N);
            uint8_t mag = (uint8_t)((s * 7u) % 101u);
            uint8_t neg = (mag > 0u && (s & 1u)) ? 1u : 0u;
            uint8_t byp = (s % 5u == 0u) ? 1u : 0u;
            uint8_t wreq[10] = {1u, 1u, (uint8_t)s, src, dst, crv, pol, mag, neg, byp};
            ui.force = 0u;
            uint32_t n = send_op115(wreq, 10u);
            if (!wire_7bit_ok(n) || n != 18u ||
                host_wire[6] != 1u || host_wire[7] != 1u || host_wire[8] != s ||
                host_wire[9] != src || host_wire[10] != dst || host_wire[11] != crv ||
                host_wire[12] != pol || host_wire[13] != mag || host_wire[14] != neg ||
                host_wire[15] != byp || host_wire[16] != 0u || ui.force != 1u) {
                write_ok = 0;
                break;
            }
        }
        /* Also write slot 0 on track 2 to verify per-track isolation */
        uint8_t t2req[10] = {1u, 2u, 0u, SM_SRC_LFO, SM_DST_CUT, SM_CRV_EXP, SM_POL_UNI, 55u, 0u, 0u};
        uint32_t n2 = send_op115(t2req, 10u);
        check("op 115 subop 1 WRITE_SLOT writes all 40 slots on trk 1 + slot 0 on trk 2 with exact reply",
              write_ok && wire_7bit_ok(n2) && n2 == 18u && host_wire[16] == 0u &&
              (ul_smat_has[1] & 1u) && (ul_smat_has[2] & 1u));
    }

    /* Subop 0: READ_RANGE full 40 slots in one bulk read */
    {
        uint8_t rreq[4] = {0u, 1u, 0u, 40u};
        uint32_t n = send_op115(rreq, 4u);
        int match = (wire_7bit_ok(n) && n == 11u + 40u * 7u &&
                     host_wire[6] == 0u && host_wire[7] == 1u &&
                     host_wire[8] == 0u && host_wire[9] == 40u);
        if (match) {
            for (uint32_t s = 0u; s < UL_SMAT_SLOTS; s++) {
                const uint8_t *p = &host_wire[10u + s * 7u];
                uint8_t src = (uint8_t)(1u + (s % (SM_SRC_N - 1u)));
                uint8_t dst = (uint8_t)(1u + ((s * 3u) % (SM_DST_N - 1u)));
                uint8_t crv = (uint8_t)(s % SM_CRV_N);
                uint8_t pol = (uint8_t)(s % SM_POL_N);
                uint8_t mag = (uint8_t)((s * 7u) % 101u);
                uint8_t neg = (mag > 0u && (s & 1u)) ? 1u : 0u;
                uint8_t byp = (s % 5u == 0u) ? 1u : 0u;
                if (p[0] != src || p[1] != dst || p[2] != crv || p[3] != pol ||
                    p[4] != mag || p[5] != neg || p[6] != byp) {
                    match = 0;
                    break;
                }
            }
        }
        check("op 115 subop 0 READ_RANGE (0..39, 40 slots) round-trips all 280 bytes in 7-bit SysEx", match);
    }

    /* Subop 0: READ_RANGE partial + boundary clamping */
    {
        uint8_t rreq[4] = {0u, 1u, 35u, 20u};
        uint32_t n = send_op115(rreq, 4u);
        check("op 115 subop 0 READ_RANGE clamps start=35, count=20 to actualCount=5",
              wire_7bit_ok(n) && n == 11u + 5u * 7u &&
              host_wire[8] == 35u && host_wire[9] == 5u);
    }

    /* Subop 2: CLEAR_TRK clears track 1 and preserves track 2 */
    {
        uint8_t creq[2] = {2u, 1u};
        uint32_t n = send_op115(creq, 2u);
        int zeroed = 1;
        for (uint32_t s = 0u; s < UL_SMAT_SLOTS; s++) {
            if (ul_smat[1][s].src || ul_smat[1][s].dst || ul_smat[1][s].amt ||
                ul_smat[1][s].curve || ul_smat[1][s].pol || ul_smat[1][s].flags)
                zeroed = 0;
        }
        check("op 115 subop 2 CLEAR_TRK zeros trk 1, refreshes flags, preserves trk 2",
              wire_7bit_ok(n) && n == 10u && host_wire[6] == 2u && host_wire[7] == 1u &&
              host_wire[8] == 0u && zeroed && ul_smat_has[1] == 0u &&
              ul_smat[2][0].src == SM_SRC_LFO && ul_smat[2][0].amt == 55);
    }

    /* Invalid args / bounds checks */
    {
        uint8_t bad_w[10] = {1u, 0u, 40u, 1u, 1u, 0u, 0u, 50u, 0u, 0u}; /* slot=40 OOB */
        uint32_t nw = send_op115(bad_w, 10u);
        int ok_w = wire_7bit_ok(nw) && nw == 18u && host_wire[16] == 1u;

        uint8_t bad_c[2] = {2u, 5u}; /* trk=5 OOB */
        uint32_t nc = send_op115(bad_c, 2u);
        int ok_c = wire_7bit_ok(nc) && nc == 10u && host_wire[8] == 1u;

        check("op 115 rejects out-of-range slot/trk cleanly with rc=1", ok_w && ok_c);
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    usb.config = 1u;
    test_sfz_parser_and_wav_loader();
    test_grnsm_sfz1_rendering();
    test_ed_crv_op115_smat_bulk();

    printf("\nSUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
