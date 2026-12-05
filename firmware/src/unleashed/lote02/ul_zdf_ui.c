/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 02 UI Pages: Audio-Rate Filter FM + ADAA Folder + Ring Mod (GR_AR_FM)
 * and Tides2 PolySlopeGenerator Audio-Rate / Envelope (GR_TIDES). */
#ifndef UNLEASHED_UL_ZDF_UI_C
#define UNLEASHED_UL_ZDF_UI_C

static const char *const AR_FMS_NAMES[AR_FMS_N] = {"OFF", "OSC", "SUB", "TIDES", "NOISE"};
static const char *const T2M_NAMES[T2M_N] = {"CLAS", "AD", "AR", "LOOP", "AUDI"};
static const char *const AR_SHP_NAMES[AR_SHP_N] = {"FOLD", "ASYM", "SIN", "WEST", "CHEB", "SOFT"};
static const char *const AR_SHP_CARD[AR_SHP_N] = {"FOLD", "ASYM", "SIN", "WEST", "CHEB", "SOFT"};

static int ul_zdf_ui_page(uint32_t g)
{
    if (g == GR_DIGI_FRM) return 1;
    return g == GR_AR_FM || g == GR_TIDES;
}

static int ul_digi_frm_card(uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    const ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    *lb = ""; *unit = ""; *ratio = -1; val[0] = 0;
    if (c == 0u) {
        *lb = "SHAPE";
        str_cpy(val, AR_SHP_NAMES[ar->fold_type % AR_SHP_N], 7);
        *ratio = (int32_t)(ar->fold_type % AR_SHP_N) * 1000 / (AR_SHP_N - 1u);
        return ar->fold_amt > 0u || ar->bit_crush > 0u;
    }
    if (c == 1u) {
        *lb = "FOLD";
        fmt_int(val, ar->fold_amt);
        *unit = "%";
        *ratio = (int32_t)ar->fold_amt * 10;
        return ar->fold_amt > 0u;
    }
    if (c == 2u) {
        *lb = "CRUSH";
        fmt_int(val, ar->bit_crush);
        *ratio = (int32_t)ar->bit_crush * 1000 / 127;
        return ar->bit_crush > 0u;
    }
    *lb = "RING";
    fmt_int(val, ar->ring_amt);
    *unit = "%";
    *ratio = (int32_t)ar->ring_amt * 10;
    return ar->fm_src && ar->ring_amt > 0u;
}

static void ul_digi_frm_knob(uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    int32_t step = s > 0 ? 1 : -1;
    if (!s) return;
    c &= 3u;
    if (c == 0u)      ar->fold_type = (uint8_t)((ar->fold_type + (step > 0 ? 1u : AR_SHP_N - 1u)) % AR_SHP_N);
    else if (c == 1u) ar->fold_amt  = (uint8_t)clamp((int32_t)ar->fold_amt + s * 4, 0, 100);
    else if (c == 2u) ar->bit_crush = (uint8_t)clamp((int32_t)ar->bit_crush + s * 4, 0, 127);
    else              ar->ring_amt  = (uint8_t)clamp((int32_t)ar->ring_amt + s * 4, 0, 100);
    ui.force = 1;
}

static int ul_zdf_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    const ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;

    if (g == GR_DIGI_FRM)
        return ul_digi_frm_card(c, lb, val, unit, ratio);

    if (g == GR_AR_FM) {
        if (c == 0u) {
            *lb = "FM SRC";
            str_cpy(val, AR_FMS_NAMES[ar->fm_src % AR_FMS_N], 7);
            *ratio = (int32_t)ar->fm_src * 1000 / (AR_FMS_N - 1u);
            return ar->fm_src != 0u;
        }
        if (c == 1u) {
            *lb = "FM AMT";
            fmt_int(val, ar->fm_amt);
            *unit = "%";
            *ratio = ((int32_t)ar->fm_amt + 100) * 5;
            return ar->fm_src && ar->fm_amt != 0;
        }
        if (c == 2u) {
            *lb = AR_SHP_CARD[ar->fold_type % AR_SHP_N];
            fmt_int(val, ar->fold_amt);
            *unit = "%";
            *ratio = (int32_t)ar->fold_amt * 10;
            return ar->fold_amt > 0u;
        }
        if (((fm1_in.buttons >> panel.btn[B_GLO]) & 1u) || (ar->bit_crush > 0u && ar->ring_amt == 0u)) {
            *lb = "CRUSH";
            fmt_int(val, ar->bit_crush);
            *ratio = (int32_t)ar->bit_crush * 1000 / 127;
            return ar->bit_crush > 0u;
        }
        *lb = "RING";
        fmt_int(val, ar->ring_amt);
        *unit = "%";
        *ratio = (int32_t)ar->ring_amt * 10;
        return ar->fm_src && ar->ring_amt > 0u;
    }

    if (g == GR_TIDES) {
        if (c == 0u) {
            *lb = "MODE";
            str_cpy(val, T2M_NAMES[ar->t2_mode % T2M_N], 7);
            *ratio = (int32_t)ar->t2_mode * 1000 / (T2M_N - 1u);
            return ar->t2_mode != 0u;
        }
        if (c == 1u) {
            *lb = "SHAPE";
            fmt_int(val, ar->t2_shape);
            *unit = "%";
            *ratio = (int32_t)ar->t2_shape * 10;
            return ar->t2_mode != 0u;
        }
        if (c == 2u) {
            *lb = "SMTH";
            fmt_int(val, ar->t2_smooth);
            *unit = "%";
            *ratio = (int32_t)ar->t2_smooth * 10;
            return ar->t2_mode != 0u;
        }
        *lb = "KTRK";
        fmt_int(val, ar->t2_ktrk);
        *unit = "%";
        *ratio = (int32_t)ar->t2_ktrk * 10;
        return ar->t2_mode != 0u && ar->t2_ktrk > 0u;
    }
    return 0;
}

static void ul_zdf_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    int32_t step = s > 0 ? 1 : -1;
    if (!s) return;
    c &= 3u;

    if (g == GR_DIGI_FRM) {
        ul_digi_frm_knob(c, s);
        return;
    }

    if (g == GR_AR_FM) {
        if (c == 0u)      ar->fm_src   = (uint8_t)clamp((int32_t)ar->fm_src + step, 0, AR_FMS_N - 1);
        else if (c == 1u) ar->fm_amt   = (int8_t)clamp((int32_t)ar->fm_amt + s * 4, -100, 100);
        else if (c == 2u) {
            if ((fm1_in.buttons >> panel.btn[B_GLO]) & 1u) {
                ar->fold_type = (uint8_t)((ar->fold_type + (step > 0 ? 1u : AR_SHP_N - 1u)) % AR_SHP_N);
                ui_message(AR_SHP_NAMES[ar->fold_type]);
            } else {
                ar->fold_amt = (uint8_t)clamp((int32_t)ar->fold_amt + s * 4, 0, 100);
            }
        } else {
            if ((fm1_in.buttons >> panel.btn[B_GLO]) & 1u) {
                ar->bit_crush = (uint8_t)clamp((int32_t)ar->bit_crush + s * 4, 0, 127);
                ui_message(ar->bit_crush ? "CRUSH ON" : "CRUSH OFF");
            } else {
                ar->ring_amt = (uint8_t)clamp((int32_t)ar->ring_amt + s * 4, 0, 100);
            }
        }
    } else if (g == GR_TIDES) {
        if (c == 0u) {
            uint8_t prev = ar->t2_mode;
            ar->t2_mode = (uint8_t)clamp((int32_t)ar->t2_mode + step, 0, T2M_N - 1);
            if (!prev && ar->t2_mode && !ar->t2_slope && !ar->t2_shape && !ar->t2_smooth) {
                ar->t2_shape = 50u; ar->t2_slope = 50u; ar->t2_smooth = 50u; ar->t2_ktrk = 100u;
            }
        } else if (c == 1u) ar->t2_shape  = (uint8_t)clamp((int32_t)ar->t2_shape + s * 4, 0, 100);
        else if (c == 2u)   ar->t2_smooth = (uint8_t)clamp((int32_t)ar->t2_smooth + s * 4, 0, 100);
        else                ar->t2_ktrk   = (uint8_t)clamp((int32_t)ar->t2_ktrk + s * 4, 0, 100);
    }
    ui.force = 1;
}

static void ul_digi_frm_graph(uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h();
    int32_t tall = (h >= 150);
    int32_t top = 22, bot = tall ? (h - 24) : (h - 8), mid = (top + bot) / 2;
    const ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    int32_t px = 16, py = mid;
    float drv = 1.0f + (float)ar->fold_amt * 0.055f;
    float mix = ul_clampf((float)ar->fold_amt * 0.02f, 0.0f, 1.0f);
    (void)c;
    cv_oy = 0;

    cv_text(8, 4, &AF_S, "DIGI FORMER", tc);
    cv_text_r(230, 4, &AF_S, AR_SHP_NAMES[ar->fold_type % AR_SHP_N], T_ACCENT, cv_bg);
    cv_line(16, mid, 224, mid, T_DIM);
    cv_line(120, top, 120, bot, T_GRID);
    for (i = 0; i <= 52u; i++) {
        float dry = -1.0f + 2.0f * ((float)i / 52.0f);
        float f, ad;
        ul_ws_eval(ar->fold_type, dry * drv, &f, &ad);
        float y = ul_bitcrush_quant(dry + mix * (f - dry), ar->bit_crush);
        y = ul_clampf(y, -1.0f, 1.0f);
        int32_t x = 16 + (int32_t)(i * 208u / 52u);
        int32_t yy = clamp(mid - (int32_t)(y * (float)((bot - top) / 2 - 2)), top, bot);
        if (i > 0u) cv_line(px, py, x, yy, (ar->fold_amt || ar->bit_crush) ? T_ACCENT : tc);
        px = x; py = yy;
    }
    if (tall) {
        char info[24];
        str_cpy(info, "CRUSH:", sizeof info);
        fmt_int(info + 6, ar->bit_crush);
        cv_text(10, h - 16, &AF_S, info, ar->bit_crush ? T_ACCENT : T_DIM);
    }
}

static void ul_zdf_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h(), mid = h / 2;
    const ul_ar_trk_t *ar = &ul_ar_cfg[ti];
    const ul_duell_trk_t *d = &ul_ext.duell[ti];
    (void)c;
    cv_oy = 0;

    if (g == GR_DIGI_FRM) {
        ul_digi_frm_graph(c);
        return;
    }

    if (g == GR_AR_FM) {
        int32_t tall = (h >= 150);
        int32_t top = 20, bot = tall ? (h - 22) : (h - 8), gmid = (top + bot) / 2;
        cv_text(8, 4, &AF_S, "AUDIO FM + FORMER", tc);
        cv_text_r(230, 4, &AF_S, d->f2_type ? N_F2_TYPE[clamp(d->f2_type, 0, F2_N - 1)] : AR_SHP_NAMES[ar->fold_type % AR_SHP_N], T_ACCENT, cv_bg);
        cv_line(16, gmid, 224, gmid, T_DIM);
        int32_t px = 16, py = gmid;
        float drv = 1.0f + (float)ar->fold_amt * 0.055f;
        float mix = ul_clampf((float)ar->fold_amt * 0.02f, 0.0f, 1.0f);
        for (i = 0; i <= 52u; i++) {
            float dry = -1.0f + 2.0f * ((float)i / 52.0f);
            float f, ad;
            ul_ws_eval(ar->fold_type, dry * drv, &f, &ad);
            float y = ul_bitcrush_quant(dry + mix * (f - dry), ar->bit_crush);
            y = ul_clampf(y, -1.0f, 1.0f);
            int32_t x = 16 + (int32_t)(i * 208u / 52u);
            int32_t yy = clamp(gmid - (int32_t)(y * (float)((bot - top) / 2 - 2)), top, bot);
            if (i > 0u) cv_line(px, py, x, yy, (ar->fold_amt || ar->bit_crush) ? T_ACCENT : tc);
            px = x; py = yy;
        }
        if (tall) {
            char st[24];
            str_cpy(st, AR_SHP_NAMES[ar->fold_type % AR_SHP_N], sizeof st);
            str_cpy(st + str_len(st), " CR:", sizeof st - str_len(st));
            fmt_int(st + str_len(st), ar->bit_crush);
            cv_text(10, h - 16, &AF_S, st, ar->bit_crush ? T_ACCENT : T_MID);
            cv_text_r(230, h - 16, &AF_S, "[GLO+K4] CRUSH", T_DIM, cv_bg);
        }
        return;
    }

    if (g == GR_TIDES) {
        cv_text(8, 4, &AF_S, "TIDES 2 SLOPE", tc);
        cv_text(168, 4, &AF_S, T2M_NAMES[ar->t2_mode % T2M_N], T_ACCENT);
        cv_line(16, mid, 224, mid, T_DIM);
        float pw = ul_clampf((float)(ar->t2_slope ? ar->t2_slope : 50u) * 0.01f, 0.02f, 0.98f);
        float fold01 = ar->t2_smooth > 50u ? ((float)(ar->t2_smooth - 50u) * 0.02f) : 0.0f;
        int32_t px = 16, py = mid;
        for (i = 0; i <= 52u; i++) {
            float ph = (float)i / 52.0f;
            float u = t2_shape_ramp(t2_skewed_ramp(ph, pw), ar->t2_shape);
            float b = u * 2.0f - 1.0f;
            if (fold01 > 0.0f) b = t2_fold_wave(b, fold01);
            int32_t x = 16 + (int32_t)(i * 208u / 52u);
            int32_t yy = clamp(mid - (int32_t)(ul_clampf(b, -1.0f, 1.0f) * (float)(h / 2 - 16)), 18, h - 8);
            if (i > 0u) cv_line(px, py, x, yy, tc);
            px = x; py = yy;
        }
    }
}

#endif /* UNLEASHED_UL_ZDF_UI_C */
