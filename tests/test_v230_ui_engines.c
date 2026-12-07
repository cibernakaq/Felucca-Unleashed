/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * v2.30 Full-Stack Integration Verification (`tests/test_v230_ui_engines.c`):
 *   1. Engines #68 MOSAIC, #69 ATTRACTOR, #70 SPECTRA full wiring (`NENGINES=71`, `NENG_SHOWN=70`)
 *      and all 24 presets per engine finite / audible / zero clipping (`mix_block`).
 *   2. `#67 NEURAL` (`NRL_NEUR_WT`, `NRL_DDSP_PERC`, 28 presets) + `ED_CRV op 127` (`0x7F`)
 *      Hexagon NPU 32-node wavetable stream + `NN-AMP` expanded models `0..4` (`op 122`).
 *   3. Serum 2 `480x360` Multi-Mode Osc View (`[W | 3D | SP | XY]` touch + `op 82`),
 *      Dual-Filter Routing Diagram (`SER / PAR / SPLIT`), and Mixer Bus overview (`GR_FILT`).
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
#define FELUCCA_ID "FM-1_230"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) <= (hi) && (n) <= (hi) - (o))
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v2.30"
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

static uint32_t count_non_bg(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    uint16_t bg_be = (uint16_t)((T_BG >> 8) | (T_BG << 8));
    uint32_t cnt = 0u;
    int32_t x, y;
    for (y = y0; y < y1 && y < 360; y++) {
        for (x = x0; x < x1 && x < 480; x++) {
            if (host_screen[y * 480 + x] != bg_be) cnt++;
        }
    }
    return cnt;
}

static void reset_host(void)
{
    uint32_t i;
    memset(&song, 0, sizeof song);
    memset(trk, 0, sizeof trk);
    memset(&ui, 0, sizeof ui);
    memset(&ul_ext, 0, sizeof ul_ext);
    ul_ext_ins2_normalize();
    memset(&fx, 0, sizeof fx);
    memset(&hl, 0, sizeof hl);
    memset(dly_buf, 0, sizeof dly_buf);
    memset(ins, 0, sizeof ins);
    memset(ins_ul, 0, sizeof ins_ul);
    memset(eng_mem, 0, sizeof eng_mem);
    memset(eng_mem_owner, 0, sizeof eng_mem_owner);
    memset(host_screen, 0, sizeof host_screen);
    for (i = 0u; i < UL_AIN_LEN; i++) {
        int16_t s = (int16_t)(8000.0 * sin(2.0 * 3.141592653589793 * 220.0 * (double)i / (double)FS));
        ul_ain_ring[i] = s;
        grn_live_buf[0][i] = s;
    }
    ul_ain_w = UL_AIN_LEN;
    ul_ain_r = UL_AIN_LEN - CTL;
    grn_live_w[0] = UL_AIN_LEN;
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
    ul_lay.host_w = 480u;
    ul_lay.host_h = 360u;
    ul_lay_sync();
}

static uint32_t hash_region(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    uint32_t h = 2166136261u;
    int32_t x, y;
    for (y = y0; y < y1 && y < 360; y++) {
        for (x = x0; x < x1 && x < 480; x++) {
            h = (h ^ host_screen[y * 480 + x]) * 16777619u;
        }
    }
    return h;
}

static void go_page_title(const char *title)
{
    uint32_t i;
    ui.home = 0u;
    for (i = 0u; i < NPAGES; i++) {
        if (strcmp(PAGES[i].title, title) == 0) {
            ui.page = (uint8_t)i;
            ui.force = 1u;
            return;
        }
    }
}

int main(void)
{
    printf("=== v2.30 Full-Stack Engines (#68-#70), Hexagon WT & Serum 2 UI Test ===\n");

    reset_host();
    check("NENGINES == 71", NENGINES == 71u);
    check("NENG_SHOWN == 70", NENG_SHOWN == 70u);
    check("UNLEASHED_NENG == 56", UNLEASHED_NENG == 56u);
    check("ENGINES[68..70] valid", ENGINES[ENGI_MOSAIC] == &ENG_MOSAIC &&
                                   ENGINES[ENGI_ATTRACTOR] == &ENG_ATTRACTOR &&
                                   ENGINES[ENGI_SPECTRA] == &ENG_SPECTRA);
    check("ENGINES[68..70].mem <= ENG_MEM_PART",
          ENG_MOSAIC.mem <= ENG_MEM_PART &&
          ENG_ATTRACTOR.mem <= ENG_MEM_PART &&
          ENG_SPECTRA.mem <= ENG_MEM_PART);
    check("NRL_MODEL_N == 10 && NEURAL presets == 28", NRL_MODEL_N == 10u && ENG_NEURAL.npresets == 28u);
    check("UL_NN_MODEL_N == 5 (NN-FUZZ / NN-CRISP)", UL_NN_MODEL_N == 5u);

    /* Render audio on all presets of #67 NEURAL, #68 MOSAIC, #69 ATTRACTOR, #70 SPECTRA */
    static const uint32_t ENG_IDS[4] = { ENGI_NEURAL, ENGI_MOSAIC, ENGI_ATTRACTOR, ENGI_SPECTRA };
    for (uint32_t k = 0u; k < 4u; k++) {
        uint32_t eid = ENG_IDS[k];
        uint32_t np = ENGINES[eid]->npresets;
        uint32_t ok_p = 0u;
        for (uint32_t pi = 0u; pi < np; pi++) {
            reset_host();
            track_t *t = &trk[0];
            trk_init_sound(t, eid, pi);
            int32_t buf[2 * CTL];
            double e2 = 0.0;
            uint32_t blk_i, s, clip = 0u, nan = 0u, nsamp = 0u;
            trk_note_on(t, 60u, 110u);
            for (blk_i = 0u; blk_i < 256u; blk_i++) {
                if (blk_i == 192u) trk_note_off(t, 60u);
                for (s = 0u; s < CTL; s++) {
                    uint32_t idx = ul_ain_w & (UL_AIN_LEN - 1u);
                    ul_ain_ring[idx] = (int16_t)(8000.0 * sin(2.0 * 3.141592653589793 * 220.0 * (double)(blk_i * CTL + s) / (double)FS));
                    ul_ain_w++;
                }
                ul_blk_id++;
                mix_block(buf, CTL);
                for (s = 0u; s < CTL; s++) {
                    float fl = (float)buf[2u * s] / 32768.0f;
                    float fr = (float)buf[2u * s + 1u] / 32768.0f;
                    if (isnan(fl) || isnan(fr) || isinf(fl) || isinf(fr)) nan++;
                    if (buf[2u * s] > 32767 || buf[2u * s] < -32768 ||
                        buf[2u * s + 1u] > 32767 || buf[2u * s + 1u] < -32768 ||
                        fabsf(fl) >= 0.98f || fabsf(fr) >= 0.98f) clip++;
                    e2 += (double)fl * fl + (double)fr * fr;
                    nsamp += 2u;
                }
            }
            double rms = nsamp ? sqrt(e2 / (double)nsamp) : 0.0;
            if (nan == 0u && clip == 0u && rms > 0.015) ok_p++;
        }
        check(ENGINES[eid]->name, ok_p == np);
    }

    /* op 127 (Hexagon WT stream) + op 122 (NN-FUZZ / NN-CRISP models 3 & 4) */
    {
        uint8_t msg[36];
        msg[0] = 127u; msg[1] = 0u; msg[2] = 90u;
        for (uint32_t i = 0u; i < 32u; i++) {
            float v = sinf(2.0f * 3.1415926f * (float)i / 32.0f);
            msg[3u + i] = (uint8_t)clamp((int32_t)(v * 63.0f + 64.5f), 0, 127);
        }
        check("ED_CRV op 127 accepted", ed_crv_handle(ED_CRV, msg, 35u) == 1);
        float out32[32];
        uint32_t act = 0u;
        ul_v220_get_wt32(0u, out32, &act);
        check("ul_v220_get_wt32 active after op 127", act == 1u && fabsf(out32[8] - 1.0f) < 0.05f);

        uint8_t m122[11] = { 122u, 1u, 0u, 1u, 42u, 0u, 2u, 30u, 4u, 72u, 55u };
        check("ED_CRV op 122 accepts NN-CRISP (model=4)",
              ed_crv_handle(ED_CRV, m122, 11u) == 1 && ul_ins_v100[0].nn_model == 4u);
    }

    /* VITALIS Multi-Mode Osc View [W | 3D | SP | XY] & op 82 & GR_FILT Dual-Filter + Mixer */
    reset_host();
    trk[0].eng_req = ENGI_VITALIS;
    trk[0].engine = ENGI_VITALIS;
    eng_mem_claim(&trk[0]);
    apply_preset_to(&trk[0], 0u);
    go_page_title("VITALIS");
    ui.frame = 2u;
    draw_graph();
    uint32_t h_w = hash_region(0, (int32_t)graph_y(), 240, (int32_t)(graph_y() + graph_h()));

    /* Tap 3D pill at x=165, y=graph_y+8 */
    check("Touch [3D] pill switches ul_osc_view_mode[0] to 1",
          ul_touch_event(UL_TOUCH_DOWN, 165, (int32_t)graph_y() + 8, 1) == 1 &&
          ul_osc_view_mode[0] == UL_OSC_VIEW_3DWT);
    ui.frame = 4u;
    draw_graph();
    uint32_t h_3d = hash_region(0, (int32_t)graph_y(), 240, (int32_t)(graph_y() + graph_h()));
    check("3D-WT renders distinct visual from WAVE", h_3d != h_w && count_non_bg(10, (int32_t)graph_y() + 20, 230, (int32_t)(graph_y() + graph_h() - 20)) > 200u);

    /* Switch to SPEC via op 82 */
    {
        uint8_t m82[3] = { 82u, 0u, UL_OSC_VIEW_SPEC };
        check("ED_CRV op 82 sets SPEC view mode", ed_crv_handle(ED_CRV, m82, 3u) == 1 && ul_osc_view_mode[0] == UL_OSC_VIEW_SPEC);
    }
    ui.frame = 6u;
    draw_graph();
    uint32_t h_sp = hash_region(0, (int32_t)graph_y(), 240, (int32_t)(graph_y() + graph_h()));
    check("SPEC renders distinct visual from 3D-WT", h_sp != h_3d);

    /* GR_FILT right pane: Dual Filter Diagram + Mixer Bus Card */
    go_page_title("FILTER");
    ul_ext.duell[0].f2_type = 1u;
    ul_ext.duell[0].f2_route = UL_F2_ROUTE_PAR;
    ui.frame = 8u;
    draw_graph();
    check("GR_FILT right pane draws Dual-Filter & Mixer Bus cards",
          count_non_bg(245, (int32_t)graph_y() + 10, 470, (int32_t)(graph_y() + graph_h() - 10)) > 600u);

    printf("RESULT: %u passed, %u failed\n", (unsigned)t_ok, (unsigned)t_fail);
    return t_fail ? 1 : 0;
}
