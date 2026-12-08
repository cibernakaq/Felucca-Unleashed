/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Batch 2B / v2.50 SURGE XT v2 & ULP2 Parity Verification:
 *   1. ul_wt_cache_put() with real .wt files from data_pack/wavetables/ (<= 256 KiB)
 *      + LRU eviction over 70+ tables keeping hot entries cached.
 *   2. Real converted ULP2 records from SX_BASSES, SX_LEADS, SX_PADS, SX_FX, SX_SEQUENCE.
 *   3. #53 SURGE v2 explicit parity checks:
 *      - Single, Dual, and KeySplit (split_key) scenes
 *      - All 12 SG2_* oscillator algorithms (CLAS..AUDIOIN fed via ul_ain_push_stereo)
 *      - SMAT 40 routes loaded from ULP2 "SMAT" chunk modulating cutoff/shape/pitch
 *      - Continuous INS1..INS3 FX (IT_DELAY, IT_CHORUS, IT_JUNO, IT_PHAS8, IT_ROTRY, IT_TAPE2, IT_OTT, IT_EQ3)
 *        + Twin Filter + Waveshaper ADAA2
 *      - ED_CRV op 83 (Begin/Chunk/Commit 7-for-8 packed ULP2 apply & WT_LOAD_BIND, sub 5 hit/miss)
 *      - ED_CRV op 84 live Scene A/B inspection & editing
 *   4. Multi-block note-on / chord / release renders asserting RMS 0.03..0.45, peak < 0.92,
 *      0 NaNs, 0 Inf, 0 clipping.
 *   5. Non-SURGE ULP2 targets: #0 ANALOG, #49 DWAVE (with bound .wt), #56 VA PRO, #68 MOSAIC.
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
#define FELUCCA_ID "FM-1_250"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) <= (hi) && (n) <= (hi) - (o))
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v2.50"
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
static uint32_t fm1_ticks(void) { return host_ticks; }
static uint32_t fm1_input_edges(int x) { uint32_t p = host_pressed; (void)x; host_pressed = 0; return p; }
static uint32_t fm1_input_note_edges(void) { uint32_t n = host_notes; host_notes = 0; return n; }
static int32_t fm1_enc_take(uint32_t e) { (void)e; return 0; }
static void fm1_wdt_feed(void) {}
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}

static uint16_t host_screen[480 * 360];
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{ (void)x; (void)y; (void)w; (void)h; (void)c; }
static void lcd_sync(void) {}
static void lcd_power(uint32_t s) { (void)s; }
static void lcd_wake_now(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{ (void)x; (void)y; (void)w; (void)h; (void)p; }
static struct { uint32_t stage; } felucca_dbg;
static uint32_t audio_us(void) { return 0u; }
static void audio_silence(void) {}
static uint32_t flash_ok = 0u;
static void fl_inval(uint32_t a, uint32_t b) { (void)a; (void)b; }
static int fl_erase4k(uint32_t a, uint32_t *t) { (void)a; if (t) *t = 0u; return -1; }
static int fl_write(uint32_t a, const void *b, uint32_t n) { (void)a; (void)b; (void)n; return -1; }
static int st_read(uint32_t a, void *p, uint32_t n) { (void)a; (void)p; (void)n; return -1; }
static int st_prog(uint32_t a, const void *p, uint32_t n) { (void)a; (void)p; (void)n; return -1; }
static int st_erase(uint32_t a) { (void)a; return -1; }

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
#include "../firmware/src/storage.c"
#define up_pat_count up_pat_count_upreset
#define ul_up_pat_read ul_up_pat_read_upreset
#include "../firmware/src/upreset.c"
#undef up_pat_count
#undef ul_up_pat_read
#define ST_PAYLOAD_MAX 3840u
#include "../firmware/src/project.c"
#include "../firmware/src/unleashed/fs1_ul.c"

static void ota_stage_open(uint32_t sz, uint32_t crc) { (void)sz; (void)crc; }
static void ota_stage_write(uint32_t o, const uint8_t *d, uint32_t n) { (void)o; (void)d; (void)n; }
static int ota_stage_close(void) { return 0; }
static int ota_stage_check(uint32_t sz, uint32_t crc) { (void)sz; (void)crc; return 0; }
static void ota_reboot_now(void) {}
static void fm1_enter_update(const uint8_t *parm) { (void)parm; }

#include "../firmware/bsp/chip/ota.c"
#include "../firmware/src/ota_hw.c"
#include "../firmware/src/editor.c"

static void trk_init_sound(track_t *t, uint32_t e, uint32_t pi)
{
    int32_t warm[2 * CTL];
    set_engine_of(t, e);
    apply_preset_to(t, pi);
    t->engine = t->eng_req;
    mix_block(warm, CTL);
}

static uint32_t t_ok = 0u, t_fail = 0u;
static void check(const char *name, int cond)
{
    if (cond) {
        t_ok++;
    } else {
        t_fail++;
        printf("FAIL: %s\n", name);
    }
}

static void reset_host(int clear_wt_cache)
{
    uint32_t i;
    memset(&song, 0, sizeof song);
    memset(trk, 0, sizeof trk);
    memset(&ui, 0, sizeof ui);
    memset(&favorites, 0, sizeof favorites);
    memset(&settings, 0, sizeof settings);
    memset(&up_bank, 0, sizeof up_bank);
    memset(&fs1, 0, sizeof fs1);
    memset(lib_blob_pool, 0, sizeof lib_blob_pool);
    memset(trk_init_flag, 0, sizeof trk_init_flag);
    memset(trk_ext_lib, 0, sizeof trk_ext_lib);
    if (clear_wt_cache) {
        memset(ul_wt_cache, 0, sizeof ul_wt_cache);
        ul_wt_lru_clock = 0u;
    }
    memset(&ul_ext, 0, sizeof ul_ext);
    ul_ext_ins2_normalize();
    memset(&fx, 0, sizeof fx);
    memset(&hl, 0, sizeof hl);
    memset(dly_buf, 0, sizeof dly_buf);
    memset(ins, 0, sizeof ins);
    memset(ins_ul, 0, sizeof ins_ul);
    memset(ul_ins3, 0, sizeof ul_ins3);
    memset(ul_smat, 0, sizeof ul_smat);
    memset(ul_smat_has, 0, sizeof ul_smat_has);
    memset(ul_vitalis_dual, 0, sizeof ul_vitalis_dual);
    memset(ul_lfo_v100, 0, sizeof ul_lfo_v100);
    memset(ul_draw_flt, 0, sizeof ul_draw_flt);
    memset(ul_ins_v100, 0, sizeof ul_ins_v100);
    memset(&ul_scene_mat, 0, sizeof ul_scene_mat);
    memset(eng_mem, 0, sizeof eng_mem);
    memset(eng_mem_owner, 0, sizeof eng_mem_owner);
    memset(ul_ain_ring, 0, sizeof ul_ain_ring);
    ul_ain_w = 0u;
    ul_ain_r = 0u;
    ul_voc_ext_active_frames = 0u;
    memset(ul_voc_ext_buf, 0, sizeof ul_voc_ext_buf);
    memset(dwv_cache_slot_p1, 0, sizeof dwv_cache_slot_p1);
    for (i = 0u; i < NTRK; i++)
        ul_sx2_reset(i);
    mi_cld_clear();
    mi_bds_clear();
    mi_wrp_reset(0u);
    mi_wrp_vocoder_reset(0u);
    mi_bsv_rev_init(0u);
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
    settings_init();
    palette_set(UI_DEFAULT_INDEX);
}

static uint8_t *read_file_bytes(const char *path, uint32_t *out_len)
{
    FILE *fp = fopen(path, "rb");
    long sz;
    uint8_t *buf;
    if (!fp) {
        if (out_len) *out_len = 0u;
        return 0;
    }
    fseek(fp, 0, SEEK_END);
    sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0 || sz > 262144L) {
        fclose(fp);
        if (out_len) *out_len = 0u;
        return 0;
    }
    buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) {
        fclose(fp);
        if (out_len) *out_len = 0u;
        return 0;
    }
    if (fread(buf, 1u, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        if (out_len) *out_len = 0u;
        return 0;
    }
    fclose(fp);
    if (out_len) *out_len = (uint32_t)sz;
    return buf;
}

typedef struct {
    float rms;
    float peak;
    uint32_t nans;
    uint32_t infs;
    uint32_t clips;
} render_stats_t;

static render_stats_t render_note_chord_release(track_t *t, uint8_t single_note, int push_ain)
{
    enum { NBLK_NOTE = 600, NBLK_CHORD = 600, NBLK_REL = 400 };
    render_stats_t st;
    int32_t buf[2 * CTL];
    int16_t ain_st[2 * CTL];
    double e2 = 0.0;
    uint32_t nsamp = 0u, b, s, total_blk = NBLK_NOTE + NBLK_CHORD + NBLK_REL;
    memset(&st, 0, sizeof st);

    t->engine = t->eng_req;
    mix_block(buf, CTL); /* flush pending engine switch */

    trk_note_on(t, single_note, 110u);
    for (b = 0u; b < total_blk; b++) {
        if (b == NBLK_NOTE) {
            trk_note_off(t, single_note);
            trk_note_on(t, 60u, 102u);
            trk_note_on(t, 64u, 100u);
            trk_note_on(t, 67u, 100u);
        } else if (b == NBLK_NOTE + NBLK_CHORD) {
            trk_note_off(t, 60u);
            trk_note_off(t, 64u);
            trk_note_off(t, 67u);
        }
        if (push_ain) {
            for (s = 0u; s < CTL; s++) {
                double ph = 2.0 * 3.141592653589793 * 220.0 * (double)(b * CTL + s) / (double)FS;
                int16_t sv = (int16_t)(12000.0 * sin(ph));
                ain_st[2u * s] = sv;
                ain_st[2u * s + 1u] = sv;
            }
            ul_ain_push_stereo(ain_st, CTL);
        }
        ul_blk_id++;
        mix_block(buf, CTL);
        for (s = 0u; s < CTL; s++) {
            int32_t il = buf[2u * s];
            int32_t ir = buf[2u * s + 1u];
            float fl = (float)il * (1.0f / 32768.0f);
            float fr = (float)ir * (1.0f / 32768.0f);
            float al, ar;
            if (isnan(fl) || isnan(fr)) st.nans++;
            if (isinf(fl) || isinf(fr)) st.infs++;
            if (il > 32767 || il < -32768 || ir > 32767 || ir < -32768) st.clips++;
            al = fabsf(fl);
            ar = fabsf(fr);
            if (al > st.peak) st.peak = al;
            if (ar > st.peak) st.peak = ar;
            e2 += (double)fl * fl + (double)fr * fr;
            nsamp += 2u;
        }
    }
    st.rms = nsamp ? (float)sqrt(e2 / (double)nsamp) : 0.0f;
    return st;
}

static render_stats_t render_single_note_only(track_t *t, uint8_t note)
{
    enum { NBLK_ON = 700, NBLK_OFF = 250 };
    render_stats_t st;
    int32_t buf[2 * CTL];
    double e2 = 0.0;
    uint32_t nsamp = 0u, b, s;
    memset(&st, 0, sizeof st);
    t->engine = t->eng_req;
    mix_block(buf, CTL);
    trk_note_on(t, note, 112u);
    for (b = 0u; b < NBLK_ON + NBLK_OFF; b++) {
        if (b == NBLK_ON) trk_note_off(t, note);
        ul_blk_id++;
        mix_block(buf, CTL);
        for (s = 0u; s < CTL; s++) {
            int32_t il = buf[2u * s], ir = buf[2u * s + 1u];
            float fl = (float)il * (1.0f / 32768.0f);
            float fr = (float)ir * (1.0f / 32768.0f);
            if (isnan(fl) || isnan(fr)) st.nans++;
            if (isinf(fl) || isinf(fr)) st.infs++;
            if (il > 32767 || il < -32768 || ir > 32767 || ir < -32768) st.clips++;
            if (fabsf(fl) > st.peak) st.peak = fabsf(fl);
            if (fabsf(fr) > st.peak) st.peak = fabsf(fr);
            e2 += (double)fl * fl + (double)fr * fr;
            nsamp += 2u;
        }
    }
    st.rms = nsamp ? (float)sqrt(e2 / (double)nsamp) : 0.0f;
    return st;
}

static void assert_stats(const char *label, render_stats_t st)
{
    int ok = (st.nans == 0u && st.infs == 0u && st.clips == 0u &&
              st.peak < 0.92f && st.rms >= 0.03f && st.rms <= 0.45f);
    if (!ok) {
        printf("  [STAT FAIL] %s: rms=%.4f pk=%.4f nan=%u inf=%u clip=%u\n",
               label, st.rms, st.peak, (unsigned)st.nans, (unsigned)st.infs, (unsigned)st.clips);
    }
    check(label, ok);
}

static uint32_t pack7_sysex(const uint8_t *src, uint32_t len, uint8_t *dst, uint32_t cap)
{
    uint32_t off = 0u, out = 0u;
    while (off < len) {
        uint32_t grp = len - off;
        uint8_t mask = 0u;
        uint32_t j;
        if (grp > 7u) grp = 7u;
        if (out + 1u + grp > cap) return 0u;
        for (j = 0u; j < grp; j++) {
            uint8_t b = src[off + j];
            if (b & 0x80u) mask |= (uint8_t)(1u << j);
            dst[out + 1u + j] = (uint8_t)(b & 0x7Fu);
        }
        dst[out] = mask;
        out += 1u + grp;
        off += grp;
    }
    return out;
}

static int call_ed_crv(const uint8_t *args, uint32_t n)
{
    ed_begin(ED_CRV);
    return ed_crv_handle(ED_CRV, args, n);
}

static const char *const WT_PATHS[74] = {
    "data_pack/wavetables/B3Waves.wt",
    "data_pack/wavetables/Banjo_1.wt",
    "data_pack/wavetables/Banjo_2.wt",
    "data_pack/wavetables/Bata.wt",
    "data_pack/wavetables/Beat.wt",
    "data_pack/wavetables/Bells.wt",
    "data_pack/wavetables/BELLTR.wt",
    "data_pack/wavetables/BELTREE2.wt",
    "data_pack/wavetables/Blip_1.wt",
    "data_pack/wavetables/Blip_2.wt",
    "data_pack/wavetables/Blip_3.wt",
    "data_pack/wavetables/Bloop.wt",
    "data_pack/wavetables/CARDBORD.wt",
    "data_pack/wavetables/CELLIH1.wt",
    "data_pack/wavetables/CELLIPG.wt",
    "data_pack/wavetables/Cello.wt",
    "data_pack/wavetables/CELO.wt",
    "data_pack/wavetables/Chaosweep.wt",
    "data_pack/wavetables/Choir_Formant.wt",
    "data_pack/wavetables/Chorus_2.wt",
    "data_pack/wavetables/Circle.wt",
    "data_pack/wavetables/Cluster.wt",
    "data_pack/wavetables/Computer_1.wt",
    "data_pack/wavetables/Computer_2.wt",
    "data_pack/wavetables/Computer_3.wt",
    "data_pack/wavetables/Cosine.wt",
    "data_pack/wavetables/Cosine_Inverse_Pow.wt",
    "data_pack/wavetables/Cosine_Octaves.wt",
    "data_pack/wavetables/Diff_MKs.wt",
    "data_pack/wavetables/DIGDU.wt",
    "data_pack/wavetables/Digi_Organ_1.wt",
    "data_pack/wavetables/Digi_Organ_2.wt",
    "data_pack/wavetables/DRAIN.wt",
    "data_pack/wavetables/Drumbeat_1.wt",
    "data_pack/wavetables/Drumbeat_2.wt",
    "data_pack/wavetables/DXBASS.wt",
    "data_pack/wavetables/ELECTRIC.wt",
    "data_pack/wavetables/emb_0535ecc1.wt",
    "data_pack/wavetables/emb_0f279446.wt",
    "data_pack/wavetables/emb_3245ba3f.wt",
    "data_pack/wavetables/emb_32769fe2.wt",
    "data_pack/wavetables/emb_546699ae.wt",
    "data_pack/wavetables/emb_54a805de.wt",
    "data_pack/wavetables/emb_55ff7674.wt",
    "data_pack/wavetables/emb_6102a0ae.wt",
    "data_pack/wavetables/emb_688bba47.wt",
    "data_pack/wavetables/emb_69d51e0b.wt",
    "data_pack/wavetables/emb_6cb6b121.wt",
    "data_pack/wavetables/emb_6d0e0f0c.wt",
    "data_pack/wavetables/emb_6f32332f.wt",
    "data_pack/wavetables/emb_711a467e.wt",
    "data_pack/wavetables/emb_7fefe83f.wt",
    "data_pack/wavetables/emb_82116ca7.wt",
    "data_pack/wavetables/emb_821a4f58.wt",
    "data_pack/wavetables/emb_840af45c.wt",
    "data_pack/wavetables/emb_84e5c538.wt",
    "data_pack/wavetables/emb_994f5792.wt",
    "data_pack/wavetables/emb_a833efe1.wt",
    "data_pack/wavetables/emb_abd132eb.wt",
    "data_pack/wavetables/emb_b77932d2.wt",
    "data_pack/wavetables/emb_bd93efa4.wt",
    "data_pack/wavetables/emb_c3ae0c35.wt",
    "data_pack/wavetables/emb_cb4cb1c3.wt",
    "data_pack/wavetables/emb_cd602efa.wt",
    "data_pack/wavetables/emb_cda1c121.wt",
    "data_pack/wavetables/emb_d3722708.wt",
    "data_pack/wavetables/emb_dc9bc9c9.wt",
    "data_pack/wavetables/emb_ef099183.wt",
    "data_pack/wavetables/Emphasis.wt",
    "data_pack/wavetables/Flangy.wt",
    "data_pack/wavetables/FMBell_WM.wt",
    "data_pack/wavetables/FMGlock.wt",
    "data_pack/wavetables/FMP.wt",
    "data_pack/wavetables/FMT_Pulse.wt"
};

static const char *wt_base_name(const char *path)
{
    const char *p = strrchr(path, '/');
    return p ? p + 1 : path;
}

static void precache_common_wts(void)
{
    static const char *const EXTRA_WT[5] = {
        "data_pack/wavetables/Saw_Sync.wt",
        "data_pack/wavetables/Sawtooth_Window.wt",
        "data_pack/wavetables/Pizz_2.wt",
        "data_pack/wavetables/Banjo_1.wt",
        "data_pack/wavetables/BELLTR.wt"
    };
    uint32_t i;
    for (i = 0u; i < 5u; i++) {
        uint32_t len = 0u;
        uint8_t *b = read_file_bytes(EXTRA_WT[i], &len);
        if (b) {
            const char *bn = wt_base_name(EXTRA_WT[i]);
            (void)ul_wt_cache_put(b, len, bn, ul_wt_name_hash(bn));
            free(b);
        }
    }
}

int main(void)
{
    uint32_t i;

    printf("=== Batch 2B / 5A: SURGE XT v2 & ULP2 Parity Suite ===\n");
    reset_host(1);

    /* 1. Wavetable LRU Cache + Eviction over 74 real .wt files */
    {
        uint32_t ok_wt = 0u, valid_cnt = 0u;
        int hot_kept = 1, cold_evicted = 0;
        for (i = 0u; i < 74u; i++) {
            uint32_t wlen = 0u;
            uint8_t *wb = read_file_bytes(WT_PATHS[i], &wlen);
            const char *bn = wt_base_name(WT_PATHS[i]);
            if (wb) {
                int slot = ul_wt_cache_put(wb, wlen, bn, ul_wt_name_hash(bn));
                if (slot >= 0 && ul_wt_cache[slot].valid && ul_wt_cache[slot].nf >= 1u)
                    ok_wt++;
                free(wb);
            }
            /* Touch first 4 hot entries right before cache reaches capacity (63) and mid-eviction (69) */
            if (i == 62u || i == 69u) {
                uint32_t h;
                for (h = 0u; h < 4u; h++) {
                    const char *hn = wt_base_name(WT_PATHS[h]);
                    (void)ul_wt_cache_find(ul_wt_name_hash(hn), hn);
                }
            }
        }
        for (i = 0u; i < UL_WT_CACHE_SLOTS; i++) {
            if (ul_wt_cache[i].valid) valid_cnt++;
        }
        for (i = 0u; i < 4u; i++) {
            const char *hn = wt_base_name(WT_PATHS[i]);
            if (ul_wt_cache_find(ul_wt_name_hash(hn), hn) < 0)
                hot_kept = 0;
        }
        for (i = 4u; i < 16u; i++) {
            const char *cn = wt_base_name(WT_PATHS[i]);
            if (ul_wt_cache_find(ul_wt_name_hash(cn), cn) < 0)
                cold_evicted = 1;
        }
        check("ul_wt_cache_put decoded all 74 real .wt files", ok_wt == 74u);
        check("LRU eviction keeps 64 valid slots, retains hot 0..3, evicts cold entries",
              valid_cnt == UL_WT_CACHE_SLOTS && hot_kept && cold_evicted);
    }

    /* 2. Load & render real converted ULP2 records from 5 .u2p banks */
    {
        static const char *const BANKS[5] = {
            "data_pack/presets/SX_BASSES.u2p",
            "data_pack/presets/SX_LEADS.u2p",
            "data_pack/presets/SX_PADS.u2p",
            "data_pack/presets/SX_FX.u2p",
            "data_pack/presets/SX_SEQUENCE.u2p"
        };
        uint32_t bi;
        precache_common_wts();
        for (bi = 0u; bi < 5u; bi++) {
            uint32_t blen = 0u;
            uint8_t *bb = read_file_bytes(BANKS[bi], &blen);
            uint32_t pos = 8u, cnt = 0u, tested = 0u;
            check(BANKS[bi], bb && blen > 100u && memcmp(bb, "ULB2", 4u) == 0);
            if (!bb) continue;
            cnt = (uint32_t)bb[4] | ((uint32_t)bb[5] << 8);
            for (i = 0u; i < cnt && pos + 96u <= blen && tested < 3u; i++) {
                ul_ulp2_hdr_t hdr;
                uint32_t rec_len;
                memcpy(&hdr, bb + pos, sizeof hdr);
                rec_len = 96u + hdr.payload_sz;
                if (pos + rec_len > blen) break;
                if (i == 0u || i == 2u || i == 4u) {
                    char lbl[96];
                    render_stats_t st;
                    reset_host(0);
                    precache_common_wts();
                    check("ul_ulp2_apply real .u2p record", ul_ulp2_apply(&trk[0], bb + pos, rec_len) == 1);
                    snprintf(lbl, sizeof lbl, "Real ULP2 render %s[%u]", wt_base_name(BANKS[bi]), (unsigned)i);
                    st = render_note_chord_release(&trk[0], 48u, 1);
                    assert_stats(lbl, st);
                    tested++;
                }
                pos += rec_len;
            }
            free(bb);
        }
    }

    /* 3. Explicit #53 SURGE v2 Scene Modes: Single, Dual, KeySplit */
    {
        render_stats_t st;
        /* Single */
        reset_host(0);
        set_engine_of(&trk[0], ENGI_SURGE);
        ul_sx2_reset(0u);
        ul_sx2_active[0] = 1u;
        ul_sx2_cfg[0].scene_mode = SG2_SC_SINGLE;
        ul_sx2_cfg[0].scene[0].osc[0].type = SG2_CLAS;
        ul_sx2_cfg[0].scene[0].osc[0].active = 1u;
        ul_sx2_cfg[0].scene[0].osc[0].level = 112u;
        st = render_note_chord_release(&trk[0], 60u, 0);
        assert_stats("SURGE v2 Single scene", st);

        /* Dual */
        reset_host(0);
        set_engine_of(&trk[0], ENGI_SURGE);
        ul_sx2_reset(0u);
        ul_sx2_active[0] = 1u;
        ul_sx2_cfg[0].scene_mode = SG2_SC_DUAL;
        ul_sx2_cfg[0].scene_mix = 64u;
        ul_sx2_cfg[0].scene[0].osc[0].type = SG2_CLAS;
        ul_sx2_cfg[0].scene[0].osc[0].active = 1u;
        ul_sx2_cfg[0].scene[0].osc[0].level = 100u;
        ul_sx2_cfg[0].scene[1].osc[0].type = SG2_FM3;
        ul_sx2_cfg[0].scene[1].osc[0].active = 1u;
        ul_sx2_cfg[0].scene[1].osc[0].level = 100u;
        st = render_note_chord_release(&trk[0], 60u, 0);
        assert_stats("SURGE v2 Dual scene", st);

        /* KeySplit */
        reset_host(0);
        set_engine_of(&trk[0], ENGI_SURGE);
        ul_sx2_reset(0u);
        ul_sx2_active[0] = 1u;
        ul_sx2_cfg[0].scene_mode = SG2_SC_KEYSPLIT;
        ul_sx2_cfg[0].split_key = 60u;
        ul_sx2_cfg[0].scene[0].osc[0].type = SG2_CLAS;
        ul_sx2_cfg[0].scene[0].osc[0].active = 1u;
        ul_sx2_cfg[0].scene[0].osc[0].level = 110u;
        ul_sx2_cfg[0].scene[1].osc[0].type = SG2_SINE;
        ul_sx2_cfg[0].scene[1].osc[0].active = 1u;
        ul_sx2_cfg[0].scene[1].osc[0].level = 110u;
        st = render_single_note_only(&trk[0], 48u);
        assert_stats("SURGE v2 KeySplit below split_key (note 48 -> Scene A)", st);
        st = render_single_note_only(&trk[0], 72u);
        assert_stats("SURGE v2 KeySplit above split_key (note 72 -> Scene B)", st);
    }

    /* 4. All 12 SG2_* oscillator algorithms (including WTBL with real .wt & AUDIOIN via ul_ain_push_stereo) */
    {
        static const char *const ALG_NAMES[SG2_OSC_N] = {
            "SG2_CLAS", "SG2_MODRN", "SG2_WTBL", "SG2_WINDW", "SG2_SINE", "SG2_FM2",
            "SG2_FM3", "SG2_STRING", "SG2_TWIST", "SG2_ALIAS", "SG2_SHNOISE", "SG2_AUDIOIN"
        };
        uint32_t alg;
        for (alg = 0u; alg < SG2_OSC_N; alg++) {
            char lbl[64];
            render_stats_t st;
            reset_host(0);
            precache_common_wts();
            set_engine_of(&trk[0], ENGI_SURGE);
            ul_sx2_reset(0u);
            ul_sx2_active[0] = 1u;
            ul_sx2_cfg[0].scene_mode = SG2_SC_SINGLE;
            ul_sx2_cfg[0].scene[0].osc[0].type = (uint8_t)alg;
            ul_sx2_cfg[0].scene[0].osc[0].active = 1u;
            ul_sx2_cfg[0].scene[0].osc[0].level = 115u;
            ul_sx2_cfg[0].scene[0].osc[0].shape = 24;
            ul_sx2_cfg[0].scene[0].osc[0].p1 = 16;
            ul_sx2_cfg[0].scene[0].osc[0].p2 = 12;
            ul_sx2_cfg[0].scene[0].flt1_cut = 114u;
            if (alg == SG2_WTBL) {
                int wslot = ul_wt_cache_find(ul_wt_name_hash("Banjo_1.wt"), "Banjo_1.wt");
                check("WTBL Banjo_1.wt found in ul_wt_cache", wslot >= 0);
                ul_sx2_bind_wt(0u, 0u, 0u, wslot);
            }
            snprintf(lbl, sizeof lbl, "SURGE v2 Osc %s", ALG_NAMES[alg]);
            st = render_note_chord_release(&trk[0], 60u, (alg == SG2_AUDIOIN) ? 1 : 0);
            assert_stats(lbl, st);
        }
    }

    /* 5. SMAT 40 routes loaded from ULP2 "SMAT" chunk + Continuous INS1..INS3 + Twin Filter + ADAA2 WS */
    {
        uint8_t u2p[4096];
        uint32_t u2p_len;
        render_stats_t st;
        reset_host(0);
        set_engine_of(&trk[0], ENGI_SURGE);
        ul_sx2_reset(0u);
        ul_sx2_active[0] = 1u;
        ul_sx2_cfg[0].scene[0].osc[0].type = SG2_CLAS;
        ul_sx2_cfg[0].scene[0].osc[0].active = 1u;
        ul_sx2_cfg[0].scene[0].osc[0].level = 110u;
        ul_sx2_cfg[0].scene[0].flt1_type = SG2_FLT_LADDER;
        ul_sx2_cfg[0].scene[0].flt1_cut = 82u;
        ul_sx2_cfg[0].scene[0].flt1_res = 42u;
        ul_sx2_cfg[0].scene[0].flt_cfg = SG2_FCFG_SER1;
        ul_sx2_cfg[0].scene[0].ws_type = SG2_WS_FOLD;
        ul_sx2_cfg[0].scene[0].ws_drive = 48u;
        ul_sx2_cfg[0].scene[0].flt2_type = SG2_FLT_OBXD;
        ul_sx2_cfg[0].scene[0].flt2_cut = 96u;

        /* Twin Filter */
        ul_ext.duell[0].f2_type = 5u;
        duell_f2_cut_set(&ul_ext.duell[0], 78u);
        ul_ext.duell[0].f2_res = 28u;
        ul_ext.duell[0].f2_drv = 18u;

        /* Continuous INS1..INS3 */
        trk[0].p[P_ITYPE] = IT_OTT;
        trk[0].p[P_IA] = 64; trk[0].p[P_IB] = 64; trk[0].p[P_IC] = 64; trk[0].p[P_IMIX] = 64;
        ul_ext.ins2[0].type = IT_JUNO;
        ul_ext.ins2[0].a = 48; ul_ext.ins2[0].b = 64; ul_ext.ins2[0].c = 50; ul_ext.ins2[0].mix = 72;
        ul_ins3[0].type = IT_TAPE2;
        ul_ins3[0].a = 40; ul_ins3[0].b = 52; ul_ins3[0].c = 44; ul_ins3[0].mix = 56;

        /* SMAT routes modulating cutoff, shape, pitch */
        ul_smat[0][0] = (ul_smod_slot_t){ SM_SRC_LFO, SM_DST_CUT, 48, SM_CRV_LIN, SM_POL_BI, 0, 0, 0, 0 };
        ul_smat[0][1] = (ul_smod_slot_t){ SM_SRC_ENV, SM_DST_SHP, 42, SM_CRV_LIN, SM_POL_UNI, 0, 0, 0, 0 };
        ul_smat[0][2] = (ul_smod_slot_t){ SM_SRC_LFO2, SM_DST_PITCH, 18, SM_CRV_SCURVE, SM_POL_BI, 0, 0, 0, 0 };
        ul_smat_refresh_flags(0u);

        u2p_len = ul_ulp2_pack(&trk[0], "SMAT FX Parity Patch", "TestSuite", "Poly", CAT2_POLY, u2p, sizeof u2p);
        check("ul_ulp2_pack packed SMAT + SX2P cleanly", u2p_len > sizeof(ul_ulp2_hdr_t) + sizeof(ul_ulp1_rec_t));

        reset_host(0);
        check("ul_ulp2_apply restores SMAT + SX2P + INS1..3 + Twin Filter",
              ul_ulp2_apply(&trk[0], u2p, u2p_len) == 1 &&
              ul_smat[0][0].src == SM_SRC_LFO && ul_smat[0][0].dst == SM_DST_CUT &&
              ul_smat[0][1].src == SM_SRC_ENV && ul_smat[0][1].dst == SM_DST_SHP &&
              ul_smat[0][2].src == SM_SRC_LFO2 && ul_smat[0][2].dst == SM_DST_PITCH &&
              ul_sx2_active[0] == 1u &&
              trk[0].p[P_ITYPE] == IT_OTT &&
              ul_ext.ins2[0].type == IT_JUNO &&
              ul_ins3[0].type == IT_TAPE2);

        st = render_note_chord_release(&trk[0], 60u, 0);
        assert_stats("SURGE v2 SMAT + TwinFilter + ADAA2 + OTT/JUNO/TAPE2", st);

        /* Sweep remaining required INS FX types cleanly */
        static const uint8_t FX_CHECK[5] = { IT_DELAY, IT_CHORUS, IT_PHAS8, IT_ROTRY, IT_EQ3 };
        for (i = 0u; i < 5u; i++) {
            char lbl[64];
            trk[0].p[P_ITYPE] = FX_CHECK[i];
            trk[0].p[P_IMIX] = 72;
            snprintf(lbl, sizeof lbl, "SURGE v2 Continuous INS1 type=%u", (unsigned)FX_CHECK[i]);
            st = render_note_chord_release(&trk[0], 57u, 0);
            assert_stats(lbl, st);
        }
    }

    /* 6. ED_CRV op 83 (Begin/Chunk/Commit 7-for-8 packed ULP2 apply & WT_LOAD_BIND, sub 5 hit/miss) & op 84 */
    {
        uint32_t blen = 0u;
        uint8_t *bb = read_file_bytes("data_pack/presets/SX_BASSES.u2p", &blen);
        ul_ulp2_hdr_t hdr;
        uint32_t rec_len;
        uint8_t *wt_b;
        uint32_t wt_len = 0u;

        reset_host(1);
        check("Read SX_BASSES.u2p for op 83 stream", bb && blen > 104u);
        if (bb) {
            memcpy(&hdr, bb + 8u, sizeof hdr);
            rec_len = 96u + hdr.payload_sz;

            /* 6a. op 83 Begin/Chunk/Commit kind=0 (ULP2_APPLY) */
            {
                uint8_t beg[7] = {
                    83u, 2u, 0u, 0u,
                    (uint8_t)(rec_len & 0x7Fu),
                    (uint8_t)((rec_len >> 7) & 0x7Fu),
                    (uint8_t)((rec_len >> 14) & 0x7Fu)
                };
                uint32_t off = 0u, chunk_idx = 0u;
                int chunks_ok = 1;
                check("op 83 sub 2 ULP2_APPLY begin ok", call_ed_crv(beg, 7u) == 1 && ed_out[7] == 1u);
                while (off < rec_len) {
                    uint32_t slice = rec_len - off;
                    uint8_t msg[4 + 256];
                    uint32_t p7;
                    if (slice > 140u) slice = 140u;
                    msg[0] = 83u; msg[1] = 3u;
                    msg[2] = (uint8_t)(chunk_idx & 0x7Fu);
                    msg[3] = (uint8_t)((chunk_idx >> 7) & 0x7Fu);
                    p7 = pack7_sysex(bb + 8u + off, slice, msg + 4u, 256u);
                    if (!call_ed_crv(msg, 4u + p7) || ed_out[7] != 1u)
                        chunks_ok = 0;
                    off += slice;
                    chunk_idx++;
                }
                check("op 83 sub 3 ULP2 chunks unpacked cleanly", chunks_ok == 1);
                {
                    uint8_t com[3] = { 83u, 4u, 0u };
                    check("op 83 sub 4 ULP2_APPLY commit ok & activates SURGE v2",
                          call_ed_crv(com, 3u) == 1 && ed_out[7] == 1u &&
                          trk[0].eng_req == ENGI_SURGE && ul_sx2_active[0] == 1u);
                }
            }
            free(bb);
        }

        /* 6b. op 83 kind=2 (WT_LOAD_BIND) with real .wt + sub 5 hash bind hit & miss */
        wt_b = read_file_bytes("data_pack/wavetables/Bata.wt", &wt_len);
        check("Read Bata.wt for op 83 WT_LOAD_BIND", wt_b && wt_len > 16u);
        if (wt_b) {
            uint8_t beg[7] = {
                83u, 2u, 2u, 0u, /* track 0, scene 0, osc 0 */
                (uint8_t)(wt_len & 0x7Fu),
                (uint8_t)((wt_len >> 7) & 0x7Fu),
                (uint8_t)((wt_len >> 14) & 0x7Fu)
            };
            uint32_t off = 0u, chunk_idx = 0u;
            int chunks_ok = 1;
            check("op 83 sub 2 WT_LOAD_BIND begin ok", call_ed_crv(beg, 7u) == 1 && ed_out[7] == 1u);
            while (off < wt_len) {
                uint32_t slice = wt_len - off;
                uint8_t msg[4 + 256];
                uint32_t p7;
                if (slice > 140u) slice = 140u;
                msg[0] = 83u; msg[1] = 3u;
                msg[2] = (uint8_t)(chunk_idx & 0x7Fu);
                msg[3] = (uint8_t)((chunk_idx >> 7) & 0x7Fu);
                p7 = pack7_sysex(wt_b + off, slice, msg + 4u, 256u);
                if (!call_ed_crv(msg, 4u + p7) || ed_out[7] != 1u)
                    chunks_ok = 0;
                off += slice;
                chunk_idx++;
            }
            check("op 83 sub 3 WT chunks unpacked cleanly", chunks_ok == 1);
            {
                uint8_t com[11] = { 83u, 4u, 0u, 'B', 'a', 't', 'a', '.', 'w', 't', 0u };
                check("op 83 sub 4 WT_LOAD_BIND commit ok & bound slot >= 0",
                      call_ed_crv(com, 10u) == 1 && ed_out[7] == 1u &&
                      ul_sx2_wt_bind[0][0][0].cache_slot >= 0);
            }
            {
                uint32_t h = ul_wt_name_hash("Bata.wt");
                uint8_t bind_hit[10] = {
                    83u, 5u, 0u, 1u, 0u, /* trk 0, scene 1, osc 0 */
                    (uint8_t)(h & 0x7Fu),
                    (uint8_t)((h >> 7) & 0x7Fu),
                    (uint8_t)((h >> 14) & 0x7Fu),
                    (uint8_t)((h >> 21) & 0x7Fu),
                    (uint8_t)((h >> 28) & 0x0Fu)
                };
                uint32_t miss_h = 0xDEADBEEFu;
                uint8_t bind_miss[10] = {
                    83u, 5u, 0u, 1u, 1u,
                    (uint8_t)(miss_h & 0x7Fu),
                    (uint8_t)((miss_h >> 7) & 0x7Fu),
                    (uint8_t)((miss_h >> 14) & 0x7Fu),
                    (uint8_t)((miss_h >> 21) & 0x7Fu),
                    (uint8_t)((miss_h >> 28) & 0x0Fu)
                };
                check("op 83 sub 5 hash bind hit succeeds on Scene B Osc 0",
                      call_ed_crv(bind_hit, 10u) == 1 && ed_out[7] == 1u &&
                      ul_sx2_wt_bind[0][1][0].cache_slot >= 0);
                check("op 83 sub 5 hash bind miss returns ok=0 cleanly",
                      call_ed_crv(bind_miss, 10u) == 1 && ed_out[7] == 0u);
            }
            free(wt_b);
        }

        /* 6c. op 84 live Scene A/B inspection & editing */
        {
            uint8_t q84[3] = { 84u, 0u, 0u };
            uint8_t s_mode[5] = { 84u, 1u, 0u, 0u, SG2_SC_DUAL };
            uint8_t s_mix[5]  = { 84u, 1u, 0u, 2u, 72u };
            uint8_t s_f1t[5]  = { 84u, 1u, 0u, 17u, SG2_FLT_K35 };
            uint8_t s_bosc[5] = { 84u, 1u, 0u, 92u, SG2_TWIST };
            uint8_t s_bact[5] = { 84u, 1u, 0u, 93u, 1u };
            uint8_t s_blvl[5] = { 84u, 1u, 0u, 94u, 118u };
            render_stats_t st;

            check("op 84 sub 0 inspects active SURGE v2 state",
                  call_ed_crv(q84, 3u) == 1 && ed_out[8] == 1u);
            check("op 84 sub 1 live edits Scene A/B params",
                  call_ed_crv(s_mode, 5u) == 1 && ed_out[7] == 0u &&
                  call_ed_crv(s_mix, 5u) == 1 && ed_out[7] == 0u &&
                  call_ed_crv(s_f1t, 5u) == 1 && ed_out[7] == 0u &&
                  call_ed_crv(s_bosc, 5u) == 1 && ed_out[7] == 0u &&
                  call_ed_crv(s_bact, 5u) == 1 && ed_out[7] == 0u &&
                  call_ed_crv(s_blvl, 5u) == 1 && ed_out[7] == 0u &&
                  ul_sx2_cfg[0].scene_mode == SG2_SC_DUAL &&
                  ul_sx2_cfg[0].scene_mix == 72u &&
                  ul_sx2_cfg[0].scene[0].flt1_type == SG2_FLT_K35 &&
                  ul_sx2_cfg[0].scene[1].osc[0].type == SG2_TWIST &&
                  ul_sx2_cfg[0].scene[1].osc[0].level == 118u);

            check("op 84 sub 0 reflects live edits",
                  call_ed_crv(q84, 3u) == 1 &&
                  ed_out[9] == SG2_SC_DUAL &&
                  ed_out[11] == 72u &&
                  ed_out[15] == SG2_FLT_K35 &&
                  ed_out[18] == SG2_TWIST);

            st = render_note_chord_release(&trk[0], 60u, 0);
            assert_stats("SURGE v2 post op-84 live Scene A/B edit render", st);
        }
    }

    /* 7. Non-SURGE ULP2 targets: #0 ANALOG, #49 DWAVE (with bound .wt), #56 VA PRO, #68 MOSAIC */
    {
        static const uint32_t NON_SG[4] = { 0u, ENGI_DWAVE, ENGI_VAPRO, ENGI_MOSAIC };
        uint32_t k;
        for (k = 0u; k < 4u; k++) {
            uint32_t eid = NON_SG[k];
            uint8_t u2p[1024];
            uint32_t u2p_len;
            render_stats_t st;
            char lbl[64];

            reset_host(0);
            precache_common_wts();
            set_engine_of(&trk[0], eid);
            apply_preset_to(&trk[0], 0u);
            u2p_len = ul_ulp2_pack(&trk[0], ENGINES[eid]->name, "TestSuite", "Synth", CAT2_OTHER, u2p, sizeof u2p);
            check("ul_ulp2_pack non-SURGE engine", u2p_len >= 96u);

            if (eid == ENGI_DWAVE) {
                /* Append WTBL TLV pointing to Banjo_1.wt */
                ul_ulp2_hdr_t hdr;
                ul_ulp2_wtbl_ent_t went;
                uint32_t clen = 1u + (uint32_t)sizeof went;
                memcpy(&hdr, u2p, sizeof hdr);
                memset(&went, 0, sizeof went);
                went.scene = 0u;
                went.osc = 0u;
                went.wt_hash = ul_wt_name_hash("Banjo_1.wt");
                memcpy(went.wt_name, "Banjo_1.wt", 10u);
                memcpy(u2p + u2p_len, "WTBL", 4u);
                ul_ulp2_wr32(u2p + u2p_len + 4u, clen);
                u2p[u2p_len + 8u] = 1u;
                memcpy(u2p + u2p_len + 9u, &went, sizeof went);
                u2p_len += 8u + clen;
                hdr.payload_sz += 8u + clen;
                hdr.flags |= ULP2_FLG_HAS_WT;
                memcpy(u2p, &hdr, sizeof hdr);
            }

            reset_host(0);
            precache_common_wts();
            check("ul_ulp2_apply non-SURGE target succeeds",
                  ul_ulp2_apply(&trk[0], u2p, u2p_len) == 1 && trk[0].eng_req == eid);
            if (eid == ENGI_DWAVE) {
                check("DWAVE ULP2 WTBL binds cached Banjo_1.wt (dwv_cache_slot_p1[0] > 0)",
                      dwv_cache_slot_p1[0] > 0u);
            }
            snprintf(lbl, sizeof lbl, "Non-SURGE ULP2 render #%u (%s)", (unsigned)eid, ENGINES[eid]->name);
            st = render_note_chord_release(&trk[0], 60u, 0);
            assert_stats(lbl, st);
        }
    }

    printf("RESULT: %u passed, %u failed\n", (unsigned)t_ok, (unsigned)t_fail);
    return t_fail ? 1 : 0;
}
