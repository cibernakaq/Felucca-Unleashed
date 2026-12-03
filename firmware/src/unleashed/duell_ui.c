/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 OSCILL/R (DUELL 1.5.1), Felucca Unleashed Contributors
 * Virtual 4-knob page cards, knob handlers, and canvas graphs for DUELL v0.14 features:
 *   EDIT : SUB OSC (GR_SUB), TWIN FLT (GR_TWIN1), TWIN 2/2 (GR_TWIN2), VOICE 4 (GR_VOICE4)
 *   ENV  : CYCLE (GR_CYC1), CYCLE 2 (GR_CYC2)
 *   FX   : DLY 3 (GR_DLY3), MASTER 2 (GR_MAS2) + CHORUS/REVERB/MASTER inline slots
 *   HOME : MACROS (GR_MAC1), MACROS 2 (GR_MAC2) */
#ifndef UNLEASHED_DUELL_UI_C
#define UNLEASHED_DUELL_UI_C

static void duell_fmt_signed(char *val, int32_t v)
{
    if (v > 0) {
        char t[8];
        fmt_int(t, v);
        val[0] = '+';
        str_cpy(val + 1, t, 6);
    } else {
        fmt_int(val, v);
    }
}

#include "fumi_ui.c"
#include "skiff_ui.c"
#include "tessera/ts_ui.c"
#include "lote01/ul_smat_ui.c"
#include "lote02/ul_zdf_ui.c"
#include "lote03/ul_modseq_ui.c"
#include "lote04/ul_dual_ui.c"
#include "lote05/ul_perf5_ui.c"
#include "lote08/ul_seq_arp_ui.c"
#include "lote12/ul_l45_ui.c"

static int duell_ui_page(uint32_t g)
{
    return (g >= GR_SUB && g <= GR_MAC2) || g == GR_MAC3 || fumi_ui_page(g) || skiff_ui_page(g) || ts_ui_page(g) || ul_smat_ui_page(g) || ul_zdf_ui_page(g) || ul_modseq_ui_page(g) || ul_dual_ui_page(g) || ul_perf5_ui_page(g) || ul_lote08_ui_page(g) || ul_l45_ui_page(g);
}

static int duell_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    if (fumi_ui_page(g))
        return fumi_ui_card(g, c, lb, val, unit, ratio);
    if (skiff_ui_page(g))
        return skiff_ui_card(g, c, lb, val, unit, ratio);
    if (ts_ui_page(g))
        return ts_ui_card(g, c, lb, val, unit, ratio);
    if (ul_smat_ui_page(g))
        return ul_smat_ui_card(g, c, lb, val, unit, ratio);
    if (ul_zdf_ui_page(g))
        return ul_zdf_ui_card(g, c, lb, val, unit, ratio);
    if (ul_modseq_ui_page(g))
        return ul_modseq_ui_card(g, c, lb, val, unit, ratio);
    if (ul_dual_ui_page(g))
        return ul_dual_ui_card(g, c, lb, val, unit, ratio);
    if (ul_perf5_ui_page(g))
        return ul_perf5_ui_card(g, c, lb, val, unit, ratio);
    if (ul_lote08_ui_page(g))
        return ul_lote08_ui_card(g, c, lb, val, unit, ratio);
    if (ul_l45_ui_page(g))
        return ul_l45_ui_card(g, c, lb, val, unit, ratio);
    uint32_t ti = song.sel % NTRK;
    const ul_duell_trk_t *d = &ul_ext.duell[ti];
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;
    c &= 3u;

    switch (g) {
    case GR_SUB: {
        static const char *const L[4] = {"LVL", "WAVE", "OCT", "HARM"};
        *lb = L[c];
        if (c == 0u) {
            fmt_int(val, d->sub_lvl);
            *ratio = (int32_t)d->sub_lvl * 1000 / 127;
            return d->sub_lvl > 0;
        } else if (c == 1u) {
            str_cpy(val, N_SUB_WAVE[d->sub_wave & 3u], 7);
            *ratio = (int32_t)(d->sub_wave & 3u) * 333;
            return d->sub_lvl > 0;
        } else if (c == 2u) {
            uint32_t o = clamp(d->sub_oct, 0, 2);
            str_cpy(val, N_SUB_OCT[o], 7);
            *ratio = (int32_t)o * 500;
            return d->sub_lvl > 0;
        } else {
            fmt_int(val, d->sub_harm);
            *ratio = (int32_t)d->sub_harm * 1000 / 127;
            return d->sub_lvl > 0 && d->sub_harm > 0;
        }
    }
    case GR_TWIN1: {
        static const char *const L[4] = {"TYPE", "CUT", "RES", "DRV"};
        int active = d->f2_type > 0 && d->f2_type < F2_N;
        *lb = L[c];
        if (c == 0u) {
            str_cpy(val, N_F2_TYPE[clamp(d->f2_type, 0, F2_N - 1)], 7);
            *ratio = (int32_t)clamp(d->f2_type, 0, F2_N - 1) * 1000 / (F2_N - 1);
            return active;
        } else if (c == 1u) {
            int32_t cut = duell_f2_cut_get(d);
            fmt_int(val, cut);
            *ratio = cut * 1000 / 127;
            return active;
        } else if (c == 2u) {
            fmt_int(val, d->f2_res);
            *ratio = (int32_t)d->f2_res * 1000 / 127;
            return active && d->f2_res > 0;
        } else {
            fmt_int(val, d->f2_drv);
            *ratio = (int32_t)d->f2_drv * 1000 / 127;
            return active && d->f2_drv > 0;
        }
    }
    case GR_TWIN2: {
        static const char *const L[4] = {"ROUTE", "BLEND", "LINK", "ENV"};
        int active = d->f2_type > 0 && d->f2_type < F2_N;
        *lb = L[c];
        if (c == 0u) {
            str_cpy(val, N_F2_ROUTE[d->f2_route & 1u], 7);
            *ratio = (d->f2_route & 1u) ? 1000 : 0;
            return active;
        } else if (c == 1u) {
            int32_t b = clamp(63 + (int32_t)d->f2_blend, -64, 63);
            duell_fmt_signed(val, b);
            *ratio = ((b + 64) * 1000) / 127;
            return active;
        } else if (c == 2u) {
            str_cpy(val, d->f2_link ? "ON" : "OFF", 7);
            *ratio = d->f2_link ? 1000 : 0;
            return active && d->f2_link != 0;
        } else {
            duell_fmt_signed(val, d->f2_env);
            *ratio = ((int32_t)d->f2_env + 64) * 1000 / 127;
            return active && d->f2_env != 0;
        }
    }
    case GR_VOICE4: {
        static const char *const L[4] = {"DRIFT", "TRIM", "F2 KTR", "DETUN"};
        *lb = L[c];
        if (c == 0u) {
            fmt_int(val, d->drift);
            *ratio = (int32_t)d->drift * 1000 / 127;
            return d->drift > 0;
        } else if (c == 1u) {
            int32_t tr = duell_trim_get(d) - 64;
            duell_fmt_signed(val, tr);
            *ratio = duell_trim_get(d) * 1000 / 127;
            return tr != 0;
        } else if (c == 2u) {
            fmt_int(val, d->f2_ktrk);
            *ratio = (int32_t)d->f2_ktrk * 1000 / 127;
            return d->f2_type && d->f2_ktrk > 0;
        } else {
            fmt_int(val, TSEL->p[P_DETUNE]);
            *ratio = (int32_t)clamp(TSEL->p[P_DETUNE], 0, 127) * 1000 / 127;
            return TSEL->p[P_DETUNE] > 0;
        }
    }
    case GR_CYC1: {
        static const char *const L[4] = {"MODE", "RISE", "FALL", "CURVE"};
        *lb = L[c];
        if (c == 0u) {
            str_cpy(val, N_CYC_MODE[d->cyc_mode & 1u], 7);
            *ratio = (d->cyc_mode & 1u) ? 1000 : 0;
            return 1;
        } else if (c == 1u) {
            int32_t r = duell_cyc_rise_get(d);
            fmt_int(val, r);
            *ratio = r * 1000 / 127;
            return 1;
        } else if (c == 2u) {
            int32_t f = duell_cyc_fall_get(d);
            fmt_int(val, f);
            *ratio = f * 1000 / 127;
            return 1;
        } else {
            duell_fmt_signed(val, d->cyc_curve);
            *ratio = ((int32_t)d->cyc_curve + 64) * 1000 / 127;
            return d->cyc_curve != 0;
        }
    }
    case GR_CYC2:
        if (c == 0u) {
            *lb = "SYNC";
            str_cpy(val, d->cyc_sync ? "ON" : "OFF", 7);
            *ratio = d->cyc_sync ? 1000 : 0;
            return d->cyc_sync != 0;
        }
        return 0;
    case GR_DLY3:
        if (c == 0u) {
            static const char *const N_EV[3] = {"OFF", "RAND", "OCT+"};
            *lb = "EV";
            str_cpy(val, N_EV[clamp(ul_ext.dly_ev, 0, 2)], 7);
            *ratio = clamp(ul_ext.dly_ev, 0, 2) * 500;
            return ul_ext.dly_ev != 0;
        }
        return 0;
    case GR_MAS2: {
        static const char *const L[4] = {"DK SRC", "DK CH", "DK NOT", ""};
        static const char *const N_DSRC[4] = {"INT", "MIDI", "ALL", "PUMP"};
        *lb = L[c];
        if (c == 0u) {
            str_cpy(val, N_DSRC[ul_ext.duck_src & 3u], 7);
            *ratio = (int32_t)(ul_ext.duck_src & 3u) * 333;
            return ul_ext.duck_src != 0;
        } else if (c == 1u) {
            if (!ul_ext.duck_ch) str_cpy(val, "OMNI", 7);
            else fmt_int(val, ul_ext.duck_ch);
            *ratio = (int32_t)ul_ext.duck_ch * 1000 / 16;
            return ul_ext.duck_src == 1u || ul_ext.duck_src == 2u;
        } else if (c == 2u) {
            if (!ul_ext.duck_note) str_cpy(val, "ANY", 7);
            else note_name(val, (uint32_t)(ul_ext.duck_note - 1u));
            *ratio = (int32_t)ul_ext.duck_note * 1000 / 128;
            return ul_ext.duck_src == 1u || ul_ext.duck_src == 2u;
        }
        return 0;
    }
    case GR_MAC1: {
        static const char *const L[4] = {"TIMBR", "ENV", "FILTR", "CHAR"};
        int32_t mv = ul_mac_v[ti][c];
        *lb = L[c];
        duell_fmt_signed(val, mv);
        *unit = "%";
        *ratio = ((mv + 100) * 1000) / 200;
        return mv != 0;
    }
    case GR_MAC2: {
        static const char *const L[4] = {"MOTN", "XFADE", "DUEL", "MPH"};
        *lb = L[c];
        if (c == 0u) {
            int32_t mv = ul_mac_v[ti][4];
            duell_fmt_signed(val, mv);
            *unit = "%";
            *ratio = ((mv + 100) * 1000) / 200;
            return mv != 0;
        } else if (c == 1u) {
            fmt_int(val, ul_ext.lyr_xfade);
            *unit = "%";
            *ratio = (int32_t)ul_ext.lyr_xfade * 1000 / 100;
            return ul_ext.lyr_xfade > 0;
        } else if (c == 2u) {
            str_cpy(val, ul_ext.parts_duel ? "ON" : "OFF", 7);
            *ratio = ul_ext.parts_duel ? 1000 : 0;
            return ul_ext.parts_duel != 0;
        } else {
            str_cpy(val, ul_ext.mph_wild ? "WILD" : "SMART", 7);
            *ratio = ul_ext.mph_wild ? 1000 : 0;
            return 1;
        }
    }
    case GR_MAC3: {
        static const char *const L[4] = {"SPACE", "DRIVE", "PITCH", "RESET"};
        *lb = L[c];
        if (c < 3u) {
            int32_t mv = ul_mac_v[ti][5u + c];
            duell_fmt_signed(val, mv);
            *unit = "%";
            *ratio = ((mv + 100) * 1000) / 200;
            return mv != 0;
        } else {
            str_cpy(val, "ZERO", 7);
            *ratio = 0;
            return 0;
        }
    }
    default:
        return 0;
    }
}

static void duell_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    if (fumi_ui_page(g)) {
        fumi_ui_knob(g, c, s);
        return;
    }
    if (skiff_ui_page(g)) {
        skiff_ui_knob(g, c, s);
        return;
    }
    if (ts_ui_page(g)) {
        ts_ui_knob(g, c, s);
        return;
    }
    if (ul_smat_ui_page(g)) {
        ul_smat_ui_knob(g, c, s);
        return;
    }
    if (ul_zdf_ui_page(g)) {
        ul_zdf_ui_knob(g, c, s);
        return;
    }
    if (ul_modseq_ui_page(g)) {
        ul_modseq_ui_knob(g, c, s);
        return;
    }
    if (ul_dual_ui_page(g)) {
        ul_dual_ui_knob(g, c, s);
        return;
    }
    if (ul_perf5_ui_page(g)) {
        ul_perf5_ui_knob(g, c, s);
        return;
    }
    if (ul_lote08_ui_page(g)) {
        ul_lote08_ui_knob(g, c, s);
        return;
    }
    if (ul_l45_ui_page(g)) {
        ul_l45_ui_knob(g, c, s);
        return;
    }
    uint32_t ti = song.sel % NTRK;
    ul_duell_trk_t *d = &ul_ext.duell[ti];
    if (!s)
        return;
    c &= 3u;
    switch (g) {
    case GR_SUB:
        if (c == 0u) d->sub_lvl = (uint8_t)clamp((int32_t)d->sub_lvl + s * 2, 0, 127);
        else if (c == 1u) d->sub_wave = (uint8_t)clamp((int32_t)d->sub_wave + (s > 0 ? 1 : -1), 0, 3);
        else if (c == 2u) d->sub_oct = (uint8_t)clamp((int32_t)d->sub_oct + (s > 0 ? 1 : -1), 0, 2);
        else d->sub_harm = (uint8_t)clamp((int32_t)d->sub_harm + s * 2, 0, 127);
        break;
    case GR_TWIN1:
        if (c == 0u) d->f2_type = (uint8_t)clamp((int32_t)d->f2_type + (s > 0 ? 1 : -1), 0, F2_N - 1);
        else if (c == 1u) duell_f2_cut_set(d, duell_f2_cut_get(d) + s * 2);
        else if (c == 2u) d->f2_res = (uint8_t)clamp((int32_t)d->f2_res + s * 2, 0, 127);
        else d->f2_drv = (uint8_t)clamp((int32_t)d->f2_drv + s * 2, 0, 127);
        break;
    case GR_TWIN2:
        if (c == 0u) d->f2_route = (uint8_t)(s > 0 ? 1u : 0u);
        else if (c == 1u) d->f2_blend = (int8_t)(clamp(63 + (int32_t)d->f2_blend + s * 2, -64, 63) - 63);
        else if (c == 2u) d->f2_link = (uint8_t)(s > 0 ? 1u : 0u);
        else d->f2_env = (int8_t)clamp((int32_t)d->f2_env + s * 2, -64, 63);
        break;
    case GR_VOICE4:
        if (c == 0u) d->drift = (uint8_t)clamp((int32_t)d->drift + s * 2, 0, 127);
        else if (c == 1u) duell_trim_set(d, duell_trim_get(d) + s * 2);
        else if (c == 2u) d->f2_ktrk = (uint8_t)clamp((int32_t)d->f2_ktrk + s * 2, 0, 127);
        else TSEL->p[P_DETUNE] = (int16_t)clamp((int32_t)TSEL->p[P_DETUNE] + s * 2, 0, 127);
        break;
    case GR_CYC1:
        if (c == 0u) d->cyc_mode = (uint8_t)(s > 0 ? 1u : 0u);
        else if (c == 1u) duell_cyc_rise_set(d, duell_cyc_rise_get(d) + s * 2);
        else if (c == 2u) duell_cyc_fall_set(d, duell_cyc_fall_get(d) + s * 2);
        else d->cyc_curve = (int8_t)clamp((int32_t)d->cyc_curve + s * 2, -64, 63);
        break;
    case GR_CYC2:
        if (c == 0u) d->cyc_sync = (uint8_t)(s > 0 ? 1u : 0u);
        break;
    case GR_DLY3:
        if (c == 0u) ul_ext.dly_ev = (uint8_t)clamp((int32_t)ul_ext.dly_ev + (s > 0 ? 1 : -1), 0, 2);
        break;
    case GR_MAS2:
        if (c == 0u) ul_ext.duck_src = (uint8_t)clamp((int32_t)ul_ext.duck_src + (s > 0 ? 1 : -1), 0, 3);
        else if (c == 1u) ul_ext.duck_ch = (uint8_t)clamp((int32_t)ul_ext.duck_ch + (s > 0 ? 1 : -1), 0, 16);
        else if (c == 2u) ul_ext.duck_note = (uint8_t)clamp((int32_t)ul_ext.duck_note + s, 0, 128);
        break;
    case GR_MAC1:
        ul_mac_v[ti][c] = (int8_t)clamp((int32_t)ul_mac_v[ti][c] + s * 3, -100, 100);
        break;
    case GR_MAC2:
        if (c == 0u) ul_mac_v[ti][4] = (int8_t)clamp((int32_t)ul_mac_v[ti][4] + s * 3, -100, 100);
        else if (c == 1u) ul_ext.lyr_xfade = (uint8_t)clamp((int32_t)ul_ext.lyr_xfade + s * 2, 0, 100);
        else if (c == 2u) ul_ext.parts_duel = (uint8_t)(s > 0 ? 1u : 0u);
        else ul_ext.mph_wild = (uint8_t)(s > 0 ? 1u : 0u);
        break;
    case GR_MAC3:
        if (c < 3u) ul_mac_v[ti][5u + c] = (int8_t)clamp((int32_t)ul_mac_v[ti][5u + c] + s * 3, -100, 100);
        else if (s != 0) ul_duell_reset_macros(ti);
        break;
    default:
        break;
    }
    ui.force = 1;
}

/* Inline extra columns on CHORUS (K3/K4), REVERB (K4), MASTER (K3/K4) */
static int duell_inline_slot(const page_t *pg, uint32_t c)
{
    uint32_t id0 = pg->id[0];
    if (id0 == G_CRATE && (c == 2u || c == 3u)) return 1;
    if (id0 == G_RTYPE && c == 3u) return 1;
    if (id0 == G_DRLVL && (c == 2u || c == 3u)) return 1;
    return 0;
}

static int duell_inline_card(const page_t *pg, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t id0 = pg->id[0];
    *unit = "";
    if (id0 == G_CRATE && c == 2u) {
        *lb = "MODE";
        str_cpy(val, ul_ext.bbd_on ? "BBD" : "STD", 7);
        *ratio = ul_ext.bbd_on ? 1000 : 0;
        return ul_ext.bbd_on != 0;
    }
    if (id0 == G_CRATE && c == 3u) {
        *lb = "HISS";
        str_cpy(val, ul_ext.bbd_hiss ? "ON" : "OFF", 7);
        *ratio = ul_ext.bbd_hiss ? 1000 : 0;
        return ul_ext.bbd_on && ul_ext.bbd_hiss;
    }
    if (id0 == G_RTYPE && c == 3u) {
        *lb = "LOCUT";
        fmt_int(val, ul_ext.rev_locut);
        *ratio = (int32_t)ul_ext.rev_locut * 1000 / 127;
        return ul_ext.rev_locut > 0;
    }
    if (id0 == G_DRLVL && c == 2u) {
        *lb = "WARM";
        fmt_int(val, ul_ext.warm_amt);
        *unit = "%";
        *ratio = (int32_t)ul_ext.warm_amt * 1000 / 100;
        return ul_ext.warm_amt > 0;
    }
    if (id0 == G_DRLVL && c == 3u) {
        *lb = "BMONO";
        fmt_int(val, ul_ext.bass_mono);
        *unit = "%";
        *ratio = (int32_t)ul_ext.bass_mono * 1000 / 100;
        return ul_ext.bass_mono > 0;
    }
    return 0;
}

static void duell_inline_knob(const page_t *pg, uint32_t c, int32_t s)
{
    uint32_t id0 = pg->id[0];
    if (!s) return;
    if (id0 == G_CRATE && c == 2u) ul_ext.bbd_on = (uint8_t)(s > 0 ? 1u : 0u);
    else if (id0 == G_CRATE && c == 3u) ul_ext.bbd_hiss = (uint8_t)(s > 0 ? 1u : 0u);
    else if (id0 == G_RTYPE && c == 3u) ul_ext.rev_locut = (uint8_t)clamp((int32_t)ul_ext.rev_locut + s * 2, 0, 127);
    else if (id0 == G_DRLVL && c == 2u) ul_ext.warm_amt = (uint8_t)clamp((int32_t)ul_ext.warm_amt + s * 2, 0, 100);
    else if (id0 == G_DRLVL && c == 3u) ul_ext.bass_mono = (uint8_t)clamp((int32_t)ul_ext.bass_mono + s * 2, 0, 100);
    ui.force = 1;
}

static void graph_duell(uint32_t g, uint32_t c)
{
    if (fumi_ui_page(g)) {
        graph_fumi(g, c);
        return;
    }
    if (skiff_ui_page(g)) {
        skiff_ui_graph(g, (uint16_t)c);
        return;
    }
    if (ts_ui_page(g)) {
        ts_ui_graph(g, c);
        return;
    }
    if (ul_smat_ui_page(g)) {
        ul_smat_ui_graph(g, c);
        return;
    }
    if (ul_zdf_ui_page(g)) {
        ul_zdf_ui_graph(g, c);
        return;
    }
    if (ul_modseq_ui_page(g)) {
        ul_modseq_ui_graph(g, c);
        return;
    }
    if (ul_dual_ui_page(g)) {
        ul_dual_ui_graph(g, c);
        return;
    }
    if (ul_perf5_ui_page(g)) {
        ul_perf5_ui_graph(g, c);
        return;
    }
    if (ul_lote08_ui_page(g)) {
        ul_lote08_ui_graph(g, c);
        return;
    }
    if (ul_l45_ui_page(g)) {
        ul_l45_ui_graph(g, c);
        return;
    }
    uint32_t ti = song.sel % NTRK;
    const ul_duell_trk_t *d = &ul_ext.duell[ti];
    int32_t h = (int32_t)graph_h(), mid = h / 2, x;
    cv_oy = 0;
    if (g == GR_MAC1 || g == GR_MAC2 || g == GR_MAC3) {
        static const char *const MN[8] = {"TIMB", "ENV", "FILT", "CHAR", "MOTN", "SPAC", "DRIV", "PTCH"};
        uint32_t i;
        int32_t wide = (h >= 150);
        if (wide) {
            cv_text(6, 4, &AF_S, "8 HARDWARE MACROS (CC56-63)", T_THEME);
            cv_line(6, mid, 234, mid, T_RAISE);
            for (i = 0; i < 8u; i++) {
                int32_t bx = 18 + (int32_t)i * 28;
                int32_t mv = ul_mac_v[ti][i];
                int32_t py = mid - (mv * (h / 2 - 22)) / 100;
                uint16_t col = mv ? T_THEME : T_DIM;
                cv_line(bx, mid, bx, py, col);
                cv_rrect(bx - 7, py - 3, 14, 6, 2, col, T_SURF);
                cv_text_in(bx - 13, h - 18, 26, &AF_S, MN[i], mv ? T_TEXT : T_DIM, T_SURF);
            }
        } else {
            for (i = 0; i < 8u; i++) {
                int32_t bx = 18 + (int32_t)i * 28;
                int32_t mv = ul_mac_v[ti][i];
                int32_t py = mid - (mv * (h / 2 - 8)) / 100;
                cv_line(bx, mid, bx, py, mv ? T_THEME : T_DIM);
                cv_rrect(bx - 5, py - 3, 10, 6, 2, mv ? T_THEME : T_SURF, T_SURF);
            }
        }
        (void)c;
        return;
    }
    if (g == GR_CYC1 || g == GR_CYC2) {
        int32_t r = duell_cyc_rise_get(d), f = duell_cyc_fall_get(d), cv = d->cyc_curve;
        int32_t split = 20 + (r * 190) / (r + f + 1);
        int32_t prev_y = h - 8;
        for (x = 21; x <= 216; x += 2) {
            int32_t p = x <= split ? ((x - 20) * 32768) / (split - 20 > 0 ? split - 20 : 1)
                                   : ((216 - x) * 32768) / (216 - split > 0 ? 216 - split : 1);
            int32_t yv = clamp(cy_curve(p, cv * 256), 0, 32768);
            int32_t yy = (h - 8) - ((yv * (h - 16)) >> 15);
            cv_line(x - 2, prev_y, x, yy, T_THEME);
            prev_y = yy;
        }
        return;
    }
    if (g == GR_TWIN1 || g == GR_TWIN2) {
        int32_t cut = duell_f2_cut_get(d), res = d->f2_res;
        int32_t cx = 24 + (cut * 190) / 127;
        int32_t pk = (res * (h - 20)) / 254;
        cv_line(18, mid, cx, mid - pk, d->f2_type ? T_THEME : T_DIM);
        cv_line(cx, mid - pk, 222, h - 8, d->f2_type ? T_THEME : T_DIM);
        return;
    }
    /* Generic clean bar visualizer for SUB / VOICE4 / DLY3 / MAS2 */
    for (x = 0; x < 4; x++) {
        const char *lb, *u;
        char val[8];
        int32_t r = 0, bx = 30 + x * 52, bh;
        if (!duell_ui_card(g, (uint32_t)x, &lb, val, &u, &r))
            continue;
        if (r < 0) r = 0;
        bh = (r * (h - 14)) / 1000;
        cv_rrect(bx, (h - 7) - bh, 22, bh + 1, 2, (uint32_t)x == c ? T_THEME : T_DIM, T_SURF);
    }
}

#endif /* UNLEASHED_DUELL_UI_C */
