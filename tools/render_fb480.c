/* SPDX-License-Identifier: GPL-3.0-only */
/* Native 480x360 Widescreen manual screenshot renderer for FrankenLucca Unleashed. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DAW_CUSTOM_INPUT 1
static uint32_t r_pressed, r_released, r_notes_pressed;
static int32_t r_enc_steps[7];

static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t p = r_pressed;
    if (released) *released = r_released;
    r_pressed = r_released = 0u;
    return p;
}
static uint32_t fm1_input_note_edges(void)
{
    uint32_t p = r_notes_pressed;
    r_notes_pressed = 0u;
    return p;
}
static int32_t fm1_enc_take(uint32_t e)
{
    int32_t d = 0;
    if (e < 7u) {
        d = r_enc_steps[e];
        r_enc_steps[e] = 0;
    }
    return d;
}

#include "../daw/src/fl_daw_core.c"

static void step_ms(fl_daw_t *ctx, uint32_t ms)
{
    static uint32_t ui_tick = 0u;
    uint32_t i;
    for (i = 0u; i < ms; i++) {
        daw_step_ms(ctx);
        ui_input();
        if (++ui_tick >= 16u) {
            ui_tick = 0u;
            ui_draw();
        }
    }
}

static void press_btn(fl_daw_t *ctx, uint32_t role, uint32_t hold_ms)
{
    uint32_t bit = 1u << panel.btn[role % NB];
    fm1_in.buttons |= bit;
    r_pressed |= bit;
    step_ms(ctx, hold_ms);
    fm1_in.buttons &= ~bit;
    r_released |= bit;
    step_ms(ctx, 120u);
}

static void turn_enc(fl_daw_t *ctx, uint32_t role, int32_t steps)
{
    int32_t s = steps < 0 ? -1 : 1;
    int32_t c = steps < 0 ? -steps : steps;
    int32_t i;
    for (i = 0; i < c; i++) {
        r_enc_steps[panel.enc[role % NE] % 7u] += s * panel.dir[role % NE];
        step_ms(ctx, 45u);
    }
}

static void write_ppm(const char *dir, const char *slug)
{
    char path[512];
    FILE *f;
    uint32_t i, n = 480u * 360u;
    uint8_t *rgb;
    /* Clear any transient first-tap or notice toast so manual captures stay clean. */
    ui.msg_t = 0u;
    ui.msg[0] = '\0';
    ui.msg2[0] = '\0';
    lcd_fill(0u, 0u, 480u, 360u, T_BG);
    ui.force = 1u;
    ui_draw();
    snprintf(path, sizeof path, "%s/%s.ppm", dir, slug);
    f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "Cannot open %s\n", path); exit(1); }
    fprintf(f, "P6\n480 360\n255\n");
    rgb = (uint8_t *)malloc(n * 3u);
    if (!rgb) exit(2);
    for (i = 0u; i < n; i++) {
        uint16_t raw = daw_fb[i];
        uint16_t px = (uint16_t)((raw >> 8) | (raw << 8));
        uint8_t r5 = (uint8_t)((px >> 11) & 31u);
        uint8_t g6 = (uint8_t)((px >> 5) & 63u);
        uint8_t b5 = (uint8_t)(px & 31u);
        rgb[i * 3u + 0u] = (uint8_t)((r5 << 3) | (r5 >> 2));
        rgb[i * 3u + 1u] = (uint8_t)((g6 << 2) | (g6 >> 4));
        rgb[i * 3u + 2u] = (uint8_t)((b5 << 3) | (b5 >> 2));
    }
    fwrite(rgb, 1u, n * 3u, f);
    free(rgb);
    fclose(f);
    printf("[PPM 480] %-18s ui='%s'\n", slug,
           ui.menu ? "MENU" : (name_on() ? "NAME" : (ui.home ? "HOME" : cur_page()->title)));
}

static void go_page_title(fl_daw_t *ctx, const char *title)
{
    int i;
    for (i = 0; i < 64; i++) {
        if (!ui.home && strcmp(cur_page()->title, title) == 0)
            return;
        turn_enc(ctx, EN_SELECT, 1);
    }
    fprintf(stderr, "WARNING: page '%s' not reached (at '%s')\n", title,
            ui.home ? "HOME" : cur_page()->title);
}

static void send_midi3(uint8_t st, uint8_t d1, uint8_t d2)
{
    midi_enqueue(((uint32_t)(st >> 4) & 0x0Fu) | ((uint32_t)st << 8) | ((uint32_t)(d1 & 127u) << 16) | ((uint32_t)(d2 & 127u) << 24), 1u);
}

static void pick_engine(fl_daw_t *ctx, uint32_t eng_id)
{
    set_engine_of(&trk[song.sel % NTRK], eng_id);
    step_ms(ctx, 120u);
    send_midi3(0x90u, 60u, 110u);
    send_midi3(0x90u, 64u, 100u);
    send_midi3(0x90u, 67u, 100u);
    step_ms(ctx, 120u);
}

int main(int argc, char **argv)
{
    const char *out_dir = (argc > 1) ? argv[1] : "build/screens";
    fl_daw_t *ctx = fl_daw_create(44100.0);
    if (!ctx) return 1;
    step_ms(ctx, 2000u);
    /* Suppress first-time "HOLD [...] QUICK" onboarding toasts during automated captures. */
    layer_seen = 0xFFu;

    send_midi3(0x90u, 60u, 108u);
    send_midi3(0x90u, 64u, 100u);
    send_midi3(0x90u, 67u, 104u);
    step_ms(ctx, 120u);

    /* 1. Home */
    write_ppm(out_dir, "fw_home");

    /* 2. 4-Track Mixer & PARTS */
    press_btn(ctx, B_HOME, 45u);
    write_ppm(out_dir, "fw_mixer");
    go_page_title(ctx, "PARTS");
    write_ppm(out_dir, "fw_parts");

    /* 3. EDIT FILTER + VITALIS */
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "FILTER");
    write_ppm(out_dir, "fw_edit_filter");

    pick_engine(ctx, ENGI_VITALIS);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "VITALIS");
    write_ppm(out_dir, "fw_vitalis");

    ul_vitalis_dual[0].warp_b_mode = 3u;
    ul_vitalis_dual[0].warp_b_amt = 65u;
    ul_vitalis_dual[0].smooth_cubic = 1u;
    ul_vitalis_dual[0].chain_order = 0u;
    step_ms(ctx, 60u);
    write_ppm(out_dir, "vitalis_dual_480");

    ul_osc_view_mode[0] = UL_OSC_VIEW_3DWT;
    step_ms(ctx, 40u);
    write_ppm(out_dir, "vitalis_3d_480");
    ul_osc_view_mode[0] = UL_OSC_VIEW_WAVE;

    /* 3b. #63 USER DSP */
    pick_engine(ctx, ENGI_USERDSP);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 60u);
    write_ppm(out_dir, "userdsp_480");

    /* 4. #58 FRODHES, #59 BS-MONO, #60 GRIMM, #62 FAUNA, #64 NOISE PRO dedicated EDIT 1 views */
    pick_engine(ctx, ENGI_FRODHES);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_frodhes");

    pick_engine(ctx, ENGI_BSMONO);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_bsmono");

    pick_engine(ctx, ENGI_GRIMM);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_grimm");

    pick_engine(ctx, ENGI_FAUNA);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_fauna");

    pick_engine(ctx, ENGI_NOISEPRO);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_noisepro");

    pick_engine(ctx, ENGI_PULSAR);
    send_midi3(0x90u, 60u, 112u);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_pulsar");

    pick_engine(ctx, ENGI_SCANNED);
    send_midi3(0x90u, 64u, 108u);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_scanned");

    pick_engine(ctx, ENGI_NEURAL);
    send_midi3(0x90u, 55u, 110u);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_neural");

    pick_engine(ctx, ENGI_MOSAIC);
    send_midi3(0x90u, 60u, 112u);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_mosaic");

    pick_engine(ctx, ENGI_ATTRACTOR);
    send_midi3(0x90u, 57u, 110u);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_attractor");

    pick_engine(ctx, ENGI_SPECTRA);
    send_midi3(0x90u, 64u, 112u);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_spectra");

    {
        uint32_t total_presets = 0u, ei;
        for (ei = 0u; ei < NENGINES; ei++)
            total_presets += ENGINES[ei]->npresets;
        printf("[AUDIT] NENGINES=%u NENG_SHOWN=%u TOTAL_BUILT_IN_PRESETS=%u\n",
               (unsigned)NENGINES, (unsigned)NENG_SHOWN, (unsigned)total_presets);
    }

    pick_engine(ctx, ENGI_VAPRO);
    apply_preset_to(&trk[0], 25u); /* 25: TRI CHORD (Tri-VCO OB-OTA) */
    send_midi3(0x90u, 60u, 110u);
    send_midi3(0x90u, 64u, 100u);
    send_midi3(0x90u, 67u, 104u);
    press_btn(ctx, B_EDIT, 45u);
    go_page_title(ctx, "EDIT 1");
    step_ms(ctx, 80u);
    write_ppm(out_dir, "fw_vapro");

    go_page_title(ctx, "VA PRO+");
    ul_vapro_cfg[0].sub_pg = 2u; /* PG 3/4: VCO3 TUN/LVL + Tri-VCO + Bode/WDF */
    step_ms(ctx, 80u);
    write_ppm(out_dir, "vapro_pro_480");

    /* 5. ENV, LFO, FX > FX & HOLD = FX */
    press_btn(ctx, B_ENV, 45u);
    write_ppm(out_dir, "fw_env");

    press_btn(ctx, B_LFO, 45u);
    write_ppm(out_dir, "fw_lfo");

    press_btn(ctx, B_FX, 45u);
    go_page_title(ctx, "FX");
    trk[0].p[P_DIST] = 48;
    trk[0].p[P_CHOR] = 68;
    trk[0].p[P_DLY]  = 84;
    trk[0].p[P_REV]  = 96;
    step_ms(ctx, 60u);
    write_ppm(out_dir, "fw_fx");

    fm1_in.buttons |= (1u << panel.btn[B_FX]);
    r_pressed |= (1u << panel.btn[B_FX]);
    step_ms(ctx, 650u);
    write_ppm(out_dir, "fw_hold_fx");
    fm1_in.buttons &= ~(1u << panel.btn[B_FX]);
    r_released |= (1u << panel.btn[B_FX]);
    step_ms(ctx, 120u);

    /* 5b. Animated FX pages: DLY 3, VOCODER, MI FX, MASTER */
    go_page_title(ctx, "VOCODER");
    ul_voc_cfg[0].src = VOC_FILE;
    ul_voc_cfg[0].mix = 84;
    ul_voc_cfg[0].formant = 6;
    ul_voc_telem[0] = 22000;
    {
        uint32_t bi;
        for (bi = 0u; bi < 20u; bi++) {
            ul_voc_mod_bands[0][bi] = (uint8_t)(48u + ((bi * 17u) % 140u));
            ul_voc_car_bands[0][bi] = (uint8_t)(64u + ((bi * 23u) % 160u));
        }
    }
    step_ms(ctx, 60u);
    write_ppm(out_dir, "fx_vocod_480");

    /* 5b2. Upgraded Tessera interactive pages: CORDS, MATRIX, LANDSCPE */
    press_btn(ctx, B_LFO, 45u);
    go_page_title(ctx, "CORDS");
    step_ms(ctx, 60u);
    write_ppm(out_dir, "ts_cords_480");

    go_page_title(ctx, "MATRIX");
    step_ms(ctx, 60u);
    write_ppm(out_dir, "ts_matrix_480");

    press_btn(ctx, B_GLO, 45u);
    go_page_title(ctx, "LANDSCPE");
    step_ms(ctx, 60u);
    write_ppm(out_dir, "ts_land_480");

    press_btn(ctx, B_FX, 45u);

    go_page_title(ctx, "MI FX");
    mifx.pitch = 12;
    mifx.dens = 90;
    mifx.pos = 64;
    mifx.freeze = 0;
    step_ms(ctx, 60u);
    write_ppm(out_dir, "fx_mifx_480");

    go_page_title(ctx, "DLY 3");
    qgd_set(1, 7, 80, 96);
    ul_ext.duell_rsv[0] = 11u; /* H12R active multi-head + spring */
    song.g[G_DMIX] = 80;
    step_ms(ctx, 60u);
    write_ppm(out_dir, "fx_dly3_480");

    go_page_title(ctx, "MASTER");
    song.g[G_DRLVL] = 3;
    song.g[G_DRREV] = 48;
    ul_ext.warm_amt = 72;
    ul_ext.bass_mono = 56;
    ul_mlim.on = 1;
    step_ms(ctx, 60u);
    write_ppm(out_dir, "fx_master_480");

    /* 5c. Upgraded ARP 3 */
    press_btn(ctx, B_ARP, 45u);
    go_page_title(ctx, "ARP 3");
    trk[0].p[P_AMODE] = 2;
    step_ms(ctx, 60u);
    write_ppm(out_dir, "arp3_480");

    /* 6. SEQ > STEP & SAVE > PRESETS & WAYPNTS */
    press_btn(ctx, B_SEQ, 45u);
    go_page_title(ctx, "STEP");
    write_ppm(out_dir, "fw_seq_step");

    press_btn(ctx, B_SAVE, 45u);
    go_page_title(ctx, "PRESETS");
    write_ppm(out_dir, "fw_save_presets");

    go_page_title(ctx, "WAYPNTS");
    write_ppm(out_dir, "fw_save_waypoints");

    /* 7. MENU & NAME 480x360 modals */
    ui.home = 0u;
    ui.menu = 1u;
    ui.menu_sel = 0u;
    step_ms(ctx, 30u);
    write_ppm(out_dir, "menu_480");
    ui.menu = 0u;

    name_open(NK_USER_SAVE, 0u);
    step_ms(ctx, 30u);
    write_ppm(out_dir, "name_480");
    name_close();

    send_midi3(0xB0u, 123u, 0u);
    step_ms(ctx, 40u);
    fl_daw_destroy(ctx);
    return 0;
}
