/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Batch 1A / v2.60 Core C Hooks Verification for Novation Launchkey 49 MK4:
 *   1. ED_CRV op 117 action == 4 (Poly-AT / finger pressure on HOLD = FX pads):
 *      PF_LPF, PF_HPF, PF_FLG/PF_PHS/PF_OUP/PF_ODN, PF_RTHR/PF_ETHR/PF_REV/PF_R8/PF_R16/PF_R32/PF_TAPE/PF_FRZ,
 *      insert FX pad (fx_id >= 40) smooth modulation + pad_bak restore + perf_k[2] clear on release.
 *   2. Idle/default audio bit-identicality after op 117 press + pressure + release + ramp drain.
 *   3. ED_CRV op 85 sub 0..4:
 *      - sub 0: Master Volume (song.master_q12 + ul_master_pot_sync + master7 reply)
 *      - sub 1: Global Sends/Mix (G_RSIZE, G_DMIX, SURGE2 scene_mix vs voc_cfg.mix, G_BPM, voc_mix)
 *      - sub 2: PARTS 2 Mute Toggle with MIN 1 PART ON enforcement + voice silencing
 *      - sub 3: Page Step (PAGE -/+) via page_turn()
 *      - sub 4: Skiff 16-step toggle (melodic & drum), click toggle, song/loop toggle,
 *               capture quick rec, and 7-bit-safe 16-byte query reply.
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
#define FELUCCA_ID "FM-1_260"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) <= (hi) && (n) <= (hi) - (o))
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v2.60"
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

enum { FM1_ADC_BATT = 3, FM1_ADC_MASTER = 4 };
static int32_t host_master_adc = 512;
static int32_t fm1_adc_read(uint32_t ch) { return ch == FM1_ADC_MASTER ? host_master_adc : 620; }
#include "../firmware/src/master.c"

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

static void reset_host(void)
{
    uint32_t i;
    memset(&song, 0, sizeof song);
    memset(trk, 0, sizeof trk);
    memset(&ui, 0, sizeof ui);
    memset(&favorites, 0, sizeof favorites);
    memset(&settings, 0, sizeof settings);
    memset(&up_bank, 0, sizeof up_bank);
    memset(&fs1, 0, sizeof fs1);
    memset(&chain, 0, sizeof chain);
    chain_defaults(&chain_config);
    memset(&cap, 0, sizeof cap);
    cap_ensure_defaults();
    memset(&ul_ext, 0, sizeof ul_ext);
    ul_ext_ins2_normalize();
    memset(&fx, 0, sizeof fx);
    memset(&hl, 0, sizeof hl);
    rev_clear();
    dc_l = dc_r = dce_l = dce_r = 0;
    memset(&ul_mc, 0, sizeof ul_mc);
    ul_lim_env = UL_LIM_T;
    ul_lim_hold = 0u;
    memset(&pf, 0, sizeof pf);
    pf.src = PF_N;
    pf.next = PF_N;
    pf.lc = PF_TOP;
    pf.mg[0] = pf.mg[1] = pf.mg[2] = pf.mg[3] = 32768;
    perf_held = 0u;
    perf_latched = 0u;
    perf_kill = 0u;
    perf_solo = 0u;
    perf_k[0] = perf_k[1] = perf_k[2] = perf_k[3] = 0;
    ul_master_pot_sync = -1;
    master_sync_adc = -1;
    master_knob = 512 * 16;
    host_master_adc = 512;
    click_mode = CLICK_OFF;
    memset(dly_buf, 0, sizeof dly_buf);
    memset(ins, 0, sizeof ins);
    memset(ins_ul, 0, sizeof ins_ul);
    memset(eng_mem, 0, sizeof eng_mem);
    memset(eng_mem_owner, 0, sizeof eng_mem_owner);
    memset(ul_voc_cfg, 0, sizeof ul_voc_cfg);
    for (i = 0u; i < NTRK; i++)
        ul_sx2_reset(i);
    for (i = 0u; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (i = 0u; i < NTRK; i++) {
        track_defaults(&trk[i]);
        trk[i].p[P_LEVEL] = (i == 0u) ? 104 : 0;
        trk[i].engine = trk[i].eng_req;
        eng_mem_claim(&trk[i]);
    }
    song.g[G_BPM] = 120;
    song.master_q12 = MASTER_FULL;
    ul_mc.g13 = 8192;
    ul_duck_gain = 32768;
    ul_blk_id = 1u;
    ui.home = 1u;
    panel_init();
    settings_init();
    palette_set(UI_DEFAULT_INDEX);
}

static uint32_t send_crv(const uint8_t *args, uint32_t na, const uint8_t **out_pay, uint32_t *out_plen)
{
    uint8_t f[64];
    uint32_t i, ok7 = 1u;
    f[0] = ED_HDR0;
    f[1] = ED_HDR1;
    f[2] = ED_HDR2;
    f[3] = ED_CRV;
    for (i = 0u; i < na && i + 4u < sizeof f; i++)
        f[4u + i] = args[i];
    ed_n = 0u;
    ed_handle(f, 4u + na);
    for (i = 1u; i + 1u < ed_n; i++) {
        if (ed_out[i] > 127u)
            ok7 = 0u;
    }
    if (ed_n < 7u || ed_out[0] != 0xF0u || ed_out[1] != ED_HDR0 || ed_out[2] != ED_HDR1 ||
        ed_out[3] != ED_HDR2 || ed_out[4] != ED_CRV || ed_out[ed_n - 1u] != 0xF7u || !ok7) {
        *out_pay = 0;
        *out_plen = 0u;
        return 0u;
    }
    *out_pay = &ed_out[5];
    *out_plen = ed_n - 6u;
    return 1u;
}

static void render_blocks(int32_t *out, uint32_t n_blocks)
{
    uint32_t b;
    for (b = 0u; b < n_blocks; b++)
        mix_block(out + b * 2u * CTL, CTL);
}

int main(void)
{
    const uint8_t *rep = 0;
    uint32_t rlen = 0u;

    printf("=== Batch 1A: Novation Launchkey 49 MK4 Core C Hooks Test ===\n");

    /* 1. ED_CRV op 117: Poly-AT pressure on HOLD = FX pads + clean restore */
    reset_host();
    {
        /* Pad 4 = PF_LPF */
        uint8_t p_lpf_on[]  = {117u, 0u, 4u};
        uint8_t p_lpf_at0[] = {117u, 4u, 4u, 0u};
        uint8_t p_lpf_at1[] = {117u, 4u, 4u, 64u};
        uint8_t p_lpf_at2[] = {117u, 4u, 4u, 127u};
        uint8_t p_lpf_off[] = {117u, 1u, 4u};

        check("op117 press PF_LPF valid 7-bit reply", send_crv(p_lpf_on, sizeof p_lpf_on, &rep, &rlen) && rlen == 7u && rep[4] == 0u);
        check("op117 PF_LPF pressure=0 -> perf_k[0]==-15",
              send_crv(p_lpf_at0, sizeof p_lpf_at0, &rep, &rlen) && rep[4] == 0u && perf_k[0] == -15);
        check("op117 PF_LPF pressure=64 -> perf_k[0]==-57",
              send_crv(p_lpf_at1, sizeof p_lpf_at1, &rep, &rlen) && perf_k[0] == -(15 + (64 * 85) / 127));
        check("op117 PF_LPF pressure=127 -> perf_k[0]==-100",
              send_crv(p_lpf_at2, sizeof p_lpf_at2, &rep, &rlen) && perf_k[0] == -100);
        check("op117 release PF_LPF restores perf_k[0]==0 & mask==0",
              send_crv(p_lpf_off, sizeof p_lpf_off, &rep, &rlen) && perf_k[0] == 0 && (rep[5] | (rep[6] << 7)) == 0u && perf_held == 0u);

        /* Pad 5 = PF_HPF */
        uint8_t p_hpf_on[]  = {117u, 0u, 5u};
        uint8_t p_hpf_at0[] = {117u, 4u, 5u, 0u};
        uint8_t p_hpf_at2[] = {117u, 4u, 5u, 127u};
        uint8_t p_hpf_off[] = {117u, 1u, 5u};
        send_crv(p_hpf_on, sizeof p_hpf_on, &rep, &rlen);
        send_crv(p_hpf_at0, sizeof p_hpf_at0, &rep, &rlen);
        check("op117 PF_HPF pressure=0 -> perf_k[0]==+15", perf_k[0] == 15);
        send_crv(p_hpf_at2, sizeof p_hpf_at2, &rep, &rlen);
        check("op117 PF_HPF pressure=127 -> perf_k[0]==+100", perf_k[0] == 100);
        send_crv(p_hpf_off, sizeof p_hpf_off, &rep, &rlen);
        check("op117 release PF_HPF clears perf_k[0]", perf_k[0] == 0);

        /* Pad 10 = PF_FLG, Pad 8 = PF_OUP -> perf_k[3] */
        uint8_t p_flg_on[]  = {117u, 0u, 10u};
        uint8_t p_flg_at0[] = {117u, 4u, 10u, 0u};
        uint8_t p_flg_at2[] = {117u, 4u, 10u, 127u};
        uint8_t p_flg_off[] = {117u, 1u, 10u};
        send_crv(p_flg_on, sizeof p_flg_on, &rep, &rlen);
        send_crv(p_flg_at0, sizeof p_flg_at0, &rep, &rlen);
        check("op117 PF_FLG pressure=0 -> perf_k[3]==20", perf_k[3] == 20);
        send_crv(p_flg_at2, sizeof p_flg_at2, &rep, &rlen);
        check("op117 PF_FLG pressure=127 -> perf_k[3]==100", perf_k[3] == 100);
        send_crv(p_flg_off, sizeof p_flg_off, &rep, &rlen);
        check("op117 release PF_FLG clears perf_k[3]", perf_k[3] == 0);

        /* Pad 12 = PF_RTHR -> perf_k[2] 35..100 + clean restore */
        uint8_t p_rthr_on[]  = {117u, 0u, 12u};
        uint8_t p_rthr_at0[] = {117u, 4u, 12u, 0u};
        uint8_t p_rthr_at2[] = {117u, 4u, 12u, 127u};
        uint8_t p_rthr_off[] = {117u, 1u, 12u};
        send_crv(p_rthr_on, sizeof p_rthr_on, &rep, &rlen);
        send_crv(p_rthr_at0, sizeof p_rthr_at0, &rep, &rlen);
        check("op117 PF_RTHR pressure=0 -> perf_k[2]==35", perf_k[2] == 35);
        send_crv(p_rthr_at2, sizeof p_rthr_at2, &rep, &rlen);
        check("op117 PF_RTHR pressure=127 -> perf_k[2]==100", perf_k[2] == 100);
        send_crv(p_rthr_off, sizeof p_rthr_off, &rep, &rlen);
        check("op117 release PF_RTHR clears perf_k[2] raised by pressure", perf_k[2] == 0);

        /* Verify perf_k[2] NOT cleared if it wasn't raised by pressure */
        perf_k[2] = 42;
        send_crv(p_rthr_on, sizeof p_rthr_on, &rep, &rlen);
        send_crv(p_rthr_off, sizeof p_rthr_off, &rep, &rlen);
        check("op117 release preserves perf_k[2] when not raised by pressure", perf_k[2] == 42);
        perf_k[2] = 0;

        /* Insert FX pad override (fx_id >= 40) + pad_bak restore */
        trk[0].p[P_ITYPE] = 3;
        trk[0].p[P_IA] = 11;
        trk[0].p[P_IB] = 22;
        trk[0].p[P_IC] = 33;
        trk[0].p[P_IMIX] = 44;
        uint8_t p_ins_on[]  = {117u, 0u, 14u, 42u, 50u, 70u, 80u};
        uint8_t p_ins_at0[] = {117u, 4u, 14u, 0u};
        uint8_t p_ins_at2[] = {117u, 4u, 14u, 127u};
        uint8_t p_ins_off[] = {117u, 1u, 14u};
        send_crv(p_ins_on, sizeof p_ins_on, &rep, &rlen);
        check("op117 insert pad sets P_ITYPE==2", trk[0].p[P_ITYPE] == 2);
        send_crv(p_ins_at0, sizeof p_ins_at0, &rep, &rlen);
        check("op117 insert pad pressure=0 -> P_IA==32, P_IMIX==32", trk[0].p[P_IA] == 32 && trk[0].p[P_IMIX] == 32);
        send_crv(p_ins_at2, sizeof p_ins_at2, &rep, &rlen);
        check("op117 insert pad pressure=127 -> P_IA==127, P_IMIX==127", trk[0].p[P_IA] == 127 && trk[0].p[P_IMIX] == 127);
        send_crv(p_ins_off, sizeof p_ins_off, &rep, &rlen);
        check("op117 insert pad release restores pad_bak[0].ins[]",
              trk[0].p[P_ITYPE] == 3 && trk[0].p[P_IA] == 11 && trk[0].p[P_IB] == 22 &&
              trk[0].p[P_IC] == 33 && trk[0].p[P_IMIX] == 44);
    }

    /* 2. Bit-identical idle/default audio verification */
    {
        int32_t ref_buf[8 * 2 * CTL], post_buf[8 * 2 * CTL];
        uint8_t p_on[]  = {117u, 0u, 4u};
        uint8_t p_at[]  = {117u, 4u, 4u, 96u};
        uint8_t p_off[] = {117u, 1u, 4u};
        int32_t dummy[96 * 2 * CTL];

        reset_host();
        set_engine_of(&trk[0], 0u);
        trk[0].engine = trk[0].eng_req;
        eng_mem_claim(&trk[0]);
        render_blocks(dummy, 96u);
        trk_note_on(&trk[0], 60u, 100u);
        render_blocks(ref_buf, 8u);

        reset_host();
        set_engine_of(&trk[0], 0u);
        trk[0].engine = trk[0].eng_req;
        eng_mem_claim(&trk[0]);
        send_crv(p_on, sizeof p_on, &rep, &rlen);
        render_blocks(dummy, 4u);
        send_crv(p_at, sizeof p_at, &rep, &rlen);
        render_blocks(dummy, 4u);
        send_crv(p_off, sizeof p_off, &rep, &rlen);
        render_blocks(dummy, 88u); /* allow perf filter/ramp to reach true idle */
        check("op117 release settles pf.busy==0", !pf.busy && !perf_begin(CTL));
        trk_note_on(&trk[0], 60u, 100u);
        render_blocks(post_buf, 8u);
        check("op117 press+pressure+release leaves idle audio bit-identical",
              memcmp(ref_buf, post_buf, sizeof ref_buf) == 0);
    }

    /* 3. ED_CRV op 85 sub 0..4 */
    reset_host();
    {
        /* sub 0: Master Volume */
        uint8_t m0[]   = {85u, 0u, 0u};
        uint8_t m64[]  = {85u, 0u, 64u};
        uint8_t m127[] = {85u, 0u, 127u};
        check("op85 sub 0 val=0 -> master_q12==0, master7==0",
              send_crv(m0, sizeof m0, &rep, &rlen) && rlen == 16u && rep[0] == 85u && rep[1] == 0u && rep[2] == 0u &&
              song.master_q12 == 0u && rep[3] == 0u);
        check("op85 sub 0 val=64 -> master_q12==master_of_pot(64*1023/127) & master7==64",
              send_crv(m64, sizeof m64, &rep, &rlen) &&
              song.master_q12 == master_of_pot((64u * 1023u) / 127u) && rep[3] == 64u);
        master_poll();
        check("master_poll preserves op85 master volume while pot stationary",
              song.master_q12 == master_of_pot((64u * 1023u) / 127u));
        check("op85 sub 0 val=127 -> master_q12==master_of_pot(1023) & master7==127",
              send_crv(m127, sizeof m127, &rep, &rlen) &&
              song.master_q12 == master_of_pot(1023u) && rep[3] == 127u);

        /* sub 1: Global Sends / Mix */
        uint8_t s_rev[]  = {85u, 1u, 0u, 99u};
        uint8_t s_dmix[] = {85u, 1u, 1u, 77u};
        uint8_t s_bpm[]  = {85u, 1u, 3u, 127u};
        uint8_t s_bpm0[] = {85u, 1u, 3u, 0u};
        uint8_t s_voc[]  = {85u, 1u, 4u, 127u};
        check("op85 sub 1 which=0 sets G_RSIZE",
              send_crv(s_rev, sizeof s_rev, &rep, &rlen) && rep[2] == 0u && song.g[G_RSIZE] == 99);
        check("op85 sub 1 which=1 sets G_DMIX",
              send_crv(s_dmix, sizeof s_dmix, &rep, &rlen) && rep[2] == 0u && song.g[G_DMIX] == 77);
        trk[0].eng_req = 0u; /* non-SURGE -> which=2 sets ul_voc_cfg[0].mix */
        {
            uint8_t s_m2v[] = {85u, 1u, 2u, 64u};
            check("op85 sub 1 which=2 non-SURGE sets vocoder mix",
                  send_crv(s_m2v, sizeof s_m2v, &rep, &rlen) && ul_voc_cfg[0].mix == (64u * 100u) / 127u);
        }
        trk[0].eng_req = ENGI_SURGE;
        {
            uint8_t s_m2s[] = {85u, 1u, 2u, 120u};
            check("op85 sub 1 which=2 SURGE v2 sets scene_mix",
                  send_crv(s_m2s, sizeof s_m2s, &rep, &rlen) && ul_sx2_cfg[0].scene_mix == 120u);
        }
        check("op85 sub 1 which=3 val=127 -> BPM==240",
              send_crv(s_bpm, sizeof s_bpm, &rep, &rlen) && song.g[G_BPM] == 240 &&
              (uint32_t)(rep[4] | (rep[5] << 7)) == 240u);
        check("op85 sub 1 which=3 val=0 -> BPM==40",
              send_crv(s_bpm0, sizeof s_bpm0, &rep, &rlen) && song.g[G_BPM] == 40 &&
              (uint32_t)(rep[4] | (rep[5] << 7)) == 40u);
        check("op85 sub 1 which=4 sets vocoder mix",
              send_crv(s_voc, sizeof s_voc, &rep, &rlen) && ul_voc_cfg[0].mix == 100u);

        /* sub 2: PARTS 2 mute toggle + MIN 1 PART ON enforcement */
        uint8_t p1_off[] = {85u, 2u, 1u, 1u};
        uint8_t p2_off[] = {85u, 2u, 2u, 1u};
        uint8_t p3_off[] = {85u, 2u, 3u, 1u};
        uint8_t p0_off[] = {85u, 2u, 0u, 1u};
        uint8_t p1_tog[] = {85u, 2u, 1u, 2u};
        check("op85 sub 2 mute T2", send_crv(p1_off, sizeof p1_off, &rep, &rlen) && rep[2] == 0u && rep[10] == 0x02u);
        check("op85 sub 2 mute T3", send_crv(p2_off, sizeof p2_off, &rep, &rlen) && rep[2] == 0u && rep[10] == 0x06u);
        check("op85 sub 2 mute T4", send_crv(p3_off, sizeof p3_off, &rep, &rlen) && rep[2] == 0u && rep[10] == 0x0Eu);
        check("op85 sub 2 rejects muting last active T1 (MIN 1 PART ON)",
              send_crv(p0_off, sizeof p0_off, &rep, &rlen) && rep[2] == 1u && rep[10] == 0x0Eu && !part_off(0u));
        check("op85 sub 2 toggles T2 back on",
              send_crv(p1_tog, sizeof p1_tog, &rep, &rlen) && rep[2] == 0u && rep[10] == 0x0Cu);

        /* sub 3: Page Step (PAGE -/+) */
        uint8_t pg_next[] = {85u, 3u, 65u};
        uint8_t pg_prev[] = {85u, 3u, 63u};
        uint8_t pg_bad[]  = {85u, 3u, 64u};
        ui.home = 1u;
        check("op85 sub 3 +1 steps off HOME into FAM_TRK page",
              send_crv(pg_next, sizeof pg_next, &rep, &rlen) && rep[2] == 0u && ui.home == 0u && cur_page()->fam == FAM_TRK);
        check("op85 sub 3 -1 steps back to HOME",
              send_crv(pg_prev, sizeof pg_prev, &rep, &rlen) && rep[2] == 0u && ui.home == 1u);
        check("op85 sub 3 invalid dir returns rc=1",
              send_crv(pg_bad, sizeof pg_bad, &rep, &rlen) && rep[2] == 1u);

        /* sub 4: Skiff 16-Step / Transport Helper & Live Query */
        {
            uint8_t q[]     = {85u, 4u, 0u};
            uint8_t st0[]   = {85u, 4u, 1u, 0u};
            uint8_t st4[]   = {85u, 4u, 1u, 4u};
            uint8_t st8[]   = {85u, 4u, 1u, 8u};
            uint8_t st15[]  = {85u, 4u, 1u, 15u};
            uint8_t clk_t[] = {85u, 4u, 2u};
            uint8_t sng_t[] = {85u, 4u, 3u};
            uint8_t cap_t[] = {85u, 4u, 4u};
            uint32_t m16;

            song.sel = 0u;
            ui.bank = 0u;
            trk[0].eng_req = 0u;
            trk[0].p[P_SLEN] = 16;
            send_crv(st0, sizeof st0, &rep, &rlen);
            send_crv(st4, sizeof st4, &rep, &rlen);
            send_crv(st8, sizeof st8, &rep, &rlen);
            send_crv(st15, sizeof st15, &rep, &rlen);
            send_crv(q, sizeof q, &rep, &rlen);
            m16 = (uint32_t)rep[12] | ((uint32_t)rep[13] << 7) | ((uint32_t)rep[14] << 14);
            check("op85 sub 4 melodic step toggles pack into 16-bit step_mask",
                  m16 == ((1u << 0) | (1u << 4) | (1u << 8) | (1u << 15)) && rep[15] == 127u);
            send_crv(st4, sizeof st4, &rep, &rlen);
            m16 = (uint32_t)rep[12] | ((uint32_t)rep[13] << 7) | ((uint32_t)rep[14] << 14);
            check("op85 sub 4 toggling step 4 again clears it",
                  m16 == ((1u << 0) | (1u << 8) | (1u << 15)));

            /* Drum track step toggle */
            trk[0].eng_req = ENGI_DRUM;
            trk[0].engine = ENGI_DRUM;
            ui.lane = 0u;
            {
                uint8_t dst2[] = {85u, 4u, 1u, 2u};
                send_crv(dst2, sizeof dst2, &rep, &rlen);
                m16 = (uint32_t)rep[12] | ((uint32_t)rep[13] << 7) | ((uint32_t)rep[14] << 14);
                check("op85 sub 4 drum step toggle sets hit on lane 0", (trk[0].step[2].hit & 1u) != 0u && (m16 & (1u << 2)) != 0u);
            }

            /* Click toggle */
            send_crv(clk_t, sizeof clk_t, &rep, &rlen);
            check("op85 sub 4 act=2 toggles click ON", rep[8] == 1u && click_mode == CLICK_ON);
            send_crv(clk_t, sizeof clk_t, &rep, &rlen);
            check("op85 sub 4 act=2 toggles click OFF", rep[8] == 0u && click_mode == CLICK_OFF);

            /* Song/Loop toggle */
            send_crv(sng_t, sizeof sng_t, &rep, &rlen);
            check("op85 sub 4 act=3 toggles song_loop -> 1", rep[9] == 1u);
            send_crv(sng_t, sizeof sng_t, &rep, &rlen);
            check("op85 sub 4 act=3 toggles song_loop -> 0", rep[9] == 0u);

            /* Capture quick rec */
            check("op85 sub 4 act=4 returns rc=2 when capture ring empty",
                  send_crv(cap_t, sizeof cap_t, &rep, &rlen) && rep[2] == 2u);
            song.playing = 1u;
            trk[0].seq_idx = 5u;
            cap_record_event(0u, 60u, 100u);
            cap.clock_u += 256u;
            cap_record_event(0u, 60u, 0u);
            check("op85 sub 4 act=4 captures recorded events & reports play_step16==5",
                  send_crv(cap_t, sizeof cap_t, &rep, &rlen) && rep[2] == 0u &&
                  cap.state[0] == 1u && rep[6] == 1u && rep[15] == 5u);
        }
    }

    printf("RESULT: %u passed, %u failed\n", (unsigned)t_ok, (unsigned)t_fail);
    return t_fail ? 1 : 0;
}
