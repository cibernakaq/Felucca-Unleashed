/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 cartesive (FuMi-1), Felucca Unleashed Contributors
 * Virtual 4-knob page cards, knob handlers, and canvas visualizers for FuMi-1 v0.15 features:
 *   SCL  : TUNING (GR_FUMI_TUN: TEMPER / DEPTH / A4 / FINE), MICRO (GR_FUMI_MIC: DEG / CENT / COPY / ACTV)
 *   EDIT : FUMI ART (GR_FUMI_ART: YOIN / HIKIRO / ATOOSH / OSHIDE), FUMI BND (GR_FUMI_BND: TGT / TIME / UP / DN)
 *   ARP  : ARP 3 (GR_FUMI_ARP: OROSHI / PAIR / TA LVL / JIT) */
#ifndef UNLEASHED_FUMI_UI_C
#define UNLEASHED_FUMI_UI_C

static uint8_t fumi_ui_deg;
static uint8_t fumi_ui_copy;

static int fumi_ui_page(uint32_t g)
{
    return g >= GR_FUMI_TUN && g <= GR_FUMI_ARP;
}

static int fumi_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    const ul_fumi_trk_t *ft = &ul_ext.fumi[ti];
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;
    c &= 3u;

    switch (g) {
    case GR_FUMI_TUN: {
        static const char *const L[4] = {"TEMPER", "DEPTH", "A4 REF", "FINE"};
        *lb = L[c];
        if (c == 0u) {
            uint32_t tm = ul_ext.fumi_temper % FUMI_TN_N;
            str_cpy(val, FUMI_TN_NAMES[tm], 7);
            *ratio = (int32_t)tm * 1000 / (FUMI_TN_N - 1);
            return tm != FUMI_TN_EQUAL;
        } else if (c == 1u) {
            int32_t dp = fumi_depth_pct();
            fmt_int(val, dp);
            *unit = "%";
            *ratio = dp * 1000 / 150;
            return ul_ext.fumi_temper != FUMI_TN_EQUAL && dp != 100;
        } else if (c == 2u) {
            int32_t hz = fumi_a4_hz();
            fmt_int(val, hz);
            *unit = "Hz";
            *ratio = (hz - 430) * 1000 / 15;
            return hz != 440;
        } else {
            int32_t fn = song.g[G_TUNE];
            duell_fmt_signed(val, fn);
            *unit = "ct";
            *ratio = ((fn + 50) * 1000) / 100;
            return fn != 0;
        }
    }
    case GR_FUMI_MIC: {
        static const char *const DEG_N[12] = {"0 MI", "1 FA", "2 F#", "3 SO", "4 G#", "5 LA",
                                              "6 Bb", "7 TI", "8 DO", "9 C#", "10RE", "11Eb"};
        static const char *const COPY_N[3] = {"NONE", "SUIKO", "KOTO"};
        static const char *const L[4] = {"DEG", "CENT", "COPY", "ACTV"};
        uint32_t deg = fumi_ui_deg % 12u;
        *lb = L[c];
        if (c == 0u) {
            str_cpy(val, DEG_N[deg], 7);
            *ratio = (int32_t)deg * 1000 / 11;
            return 1;
        } else if (c == 1u) {
            int32_t uc = ul_ext.fumi_user_cents[deg];
            duell_fmt_signed(val, uc);
            *unit = "ct";
            *ratio = ((uc + 50) * 1000) / 100;
            return ul_ext.fumi_temper == FUMI_TN_USER && uc != 0;
        } else if (c == 2u) {
            str_cpy(val, COPY_N[fumi_ui_copy % 3u], 7);
            *ratio = (int32_t)(fumi_ui_copy % 3u) * 500;
            return fumi_ui_copy != 0u;
        } else {
            int32_t c10 = fumi_temper_c10(deg);
            int32_t ct = c10 >= 0 ? (c10 + 5) / 10 : -((-c10 + 5) / 10);
            duell_fmt_signed(val, ct);
            *unit = "ct";
            *ratio = clamp(((ct + 50) * 1000) / 100, 0, 1000);
            return c10 != 0;
        }
    }
    case GR_FUMI_ART: {
        static const char *const L[4] = {"YOIN", "HIKIRO", "ATOOSH", "OSHIDE"};
        *lb = L[c];
        if (c == 0u) {
            if (ft->yoin == 0u) str_cpy(val, "OFF", 7);
            else fmt_int(val, ft->yoin);
            *ratio = (int32_t)ft->yoin * 1000 / 100;
            return ft->yoin > 0u;
        } else if (c == 1u) {
            if (ft->hikiiro == 0u) str_cpy(val, "OFF", 7);
            else fmt_int(val, ft->hikiiro);
            *ratio = (int32_t)ft->hikiiro * 1000 / 100;
            return ft->hikiiro > 0u;
        } else if (c == 2u) {
            if (ft->atooshi == 0u) str_cpy(val, "OFF", 7);
            else fmt_int(val, ft->atooshi);
            *ratio = (int32_t)ft->atooshi * 1000 / 100;
            return ft->atooshi > 0u;
        } else {
            fmt_int(val, ft->oshide);
            *ratio = (int32_t)ft->oshide * 1000 / 127;
            return ft->oshide > 0u;
        }
    }
    case GR_FUMI_BND: {
        static const char *const L[4] = {"TGT", "TIME", "UP", "DN"};
        *lb = L[c];
        if (c == 0u) {
            uint32_t bt = ft->bend_tgt % FUMI_BT_N;
            str_cpy(val, FUMI_BT_NAMES[bt], 7);
            *ratio = (int32_t)bt * 500;
            return 1;
        } else if (c == 1u) {
            int32_t ms = fumi_bend_time_ms(ft);
            fmt_int(val, ms);
            *unit = "ms";
            *ratio = clamp((ms - 20) * 1000 / 254, 0, 1000);
            return ms != 90;
        } else if (c == 2u) {
            int on = fumi_bend[ti].hold_dir == 1u;
            str_cpy(val, on ? "HOLD" : "OFF", 7);
            *ratio = on ? 1000 : 0;
            return on;
        } else {
            int on = fumi_bend[ti].hold_dir == 2u;
            str_cpy(val, on ? "HOLD" : "OFF", 7);
            *ratio = on ? 1000 : 0;
            return on;
        }
    }
    case GR_FUMI_ARP: {
        static const char *const L[4] = {"OROSHI", "PAIR", "TA LVL", "JITTER"};
        *lb = L[c];
        if (c == 0u) {
            uint32_t om = ft->oro_len % FUMI_ORO_N;
            str_cpy(val, FUMI_ORO_NAMES[om], 7);
            *ratio = (int32_t)om * 1000 / (FUMI_ORO_N - 1);
            return om != FUMI_ORO_NONE;
        } else if (c == 1u) {
            int32_t pg = fumi_pair_gap(ft);
            fmt_int(val, pg);
            *unit = "%";
            *ratio = (pg - 30) * 1000 / 20;
            return pg != 42;
        } else if (c == 2u) {
            int32_t tl = fumi_ta_lvl(ft);
            fmt_int(val, tl);
            *ratio = (tl - 30) * 1000 / 70;
            return tl != 64;
        } else {
            int32_t jt = fumi_jitter_pct(ft);
            fmt_int(val, jt);
            *unit = "%";
            *ratio = jt * 1000 / 20;
            return jt > 0;
        }
    }
    default:
        return 0;
    }
}

static void fumi_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_fumi_trk_t *ft = &ul_ext.fumi[ti];
    if (!s)
        return;
    c &= 3u;
    switch (g) {
    case GR_FUMI_TUN:
        if (c == 0u) ul_ext.fumi_temper = (uint8_t)clamp((int32_t)ul_ext.fumi_temper + (s > 0 ? 1 : -1), 0, FUMI_TN_N - 1);
        else if (c == 1u) fumi_depth_set(fumi_depth_pct() + s * 2);
        else if (c == 2u) fumi_a4_set(fumi_a4_hz() + (s > 0 ? 1 : -1));
        else song.g[G_TUNE] = (int16_t)clamp((int32_t)song.g[G_TUNE] + s, -50, 50);
        break;
    case GR_FUMI_MIC:
        if (c == 0u) {
            fumi_ui_deg = (uint8_t)((fumi_ui_deg + 12u + (s > 0 ? 1 : 11)) % 12u);
        } else if (c == 1u) {
            uint32_t d = fumi_ui_deg % 12u;
            ul_ext.fumi_user_cents[d] = (int8_t)clamp((int32_t)ul_ext.fumi_user_cents[d] + s, -50, 50);
        } else if (c == 2u) {
            uint32_t cp = (uint32_t)clamp((int32_t)fumi_ui_copy + (s > 0 ? 1 : -1), 0, 2);
            fumi_ui_copy = (uint8_t)cp;
            if (cp == 1u || cp == 2u) {
                uint32_t k, src = cp == 1u ? FUMI_TN_SUIKO : FUMI_TN_KOTO;
                for (k = 0; k < 12u; k++) {
                    int32_t c10 = FUMI_TN_C10[src][k];
                    ul_ext.fumi_user_cents[k] = (int8_t)(c10 >= 0 ? (c10 + 5) / 10 : -((-c10 + 5) / 10));
                }
                ul_ext.fumi_temper = FUMI_TN_USER;
            }
        }
        break;
    case GR_FUMI_ART:
        if (c == 0u) ft->yoin = (uint8_t)clamp((int32_t)ft->yoin + s * 2, 0, 100);
        else if (c == 1u) ft->hikiiro = (uint8_t)clamp((int32_t)ft->hikiiro + s * 2, 0, 100);
        else if (c == 2u) ft->atooshi = (uint8_t)clamp((int32_t)ft->atooshi + s * 2, 0, 100);
        else ft->oshide = (uint8_t)clamp((int32_t)ft->oshide + s * 2, 0, 127);
        break;
    case GR_FUMI_BND:
        if (c == 0u) ft->bend_tgt = (uint8_t)clamp((int32_t)ft->bend_tgt + (s > 0 ? 1 : -1), 0, FUMI_BT_N - 1);
        else if (c == 1u) {
            int32_t ms = clamp(fumi_bend_time_ms(ft) + s * 5, 20, 274);
            ft->bend_time = (ms == 90) ? 0u : (uint8_t)((ms - 20) / 2);
        } else if (c == 2u) {
            fumi_bend_trigger(ti, 1, s > 0 ? 1 : 0, 0);
        } else {
            fumi_bend_trigger(ti, 0, s > 0 ? 1 : 0, 0);
        }
        break;
    case GR_FUMI_ARP:
        if (c == 0u) ft->oro_len = (uint8_t)clamp((int32_t)ft->oro_len + (s > 0 ? 1 : -1), 0, FUMI_ORO_N - 1);
        else if (c == 1u) {
            int32_t pg = clamp(fumi_pair_gap(ft) + s, 30, 50);
            ft->pair_gap = (uint8_t)pg;
        } else if (c == 2u) {
            int32_t tl = clamp(fumi_ta_lvl(ft) + s * 2, 30, 100);
            ft->ta_lvl = (uint8_t)tl;
        } else {
            int32_t jt = clamp(fumi_jitter_pct(ft) + s, 0, 20);
            ft->jitter = (uint8_t)(jt + 1);
        }
        break;
    default:
        break;
    }
    ui.force = 1;
}

static void graph_fumi(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK;
    const ul_fumi_trk_t *ft = &ul_ext.fumi[ti];
    int32_t h = (int32_t)graph_h(), mid = h / 2, x;
    cv_oy = 0;
    (void)c;

    if (g == GR_FUMI_TUN || g == GR_FUMI_MIC) {
        uint32_t k;
        cv_line(12, mid, 228, mid, T_DIM);
        for (k = 0; k < 12u; k++) {
            int32_t bx = 20 + (int32_t)k * 17;
            int32_t c10 = fumi_temper_c10(k);
            int32_t bar = clamp((c10 * (h / 2 - 6)) / 500, -(h / 2 - 5), h / 2 - 5);
            int sel = (g == GR_FUMI_MIC && k == (fumi_ui_deg % 12u));
            uint32_t col = sel ? T_ACCENT : c10 ? T_THEME : T_DIM;
            int32_t top = bar >= 0 ? mid - bar : mid;
            int32_t bh = bar >= 0 ? (bar ? bar : 2) : -bar;
            cv_rrect(bx, top, 11, bh < 2 ? 2 : bh, 1, col, col);
        }
        return;
    }
    if (g == GR_FUMI_BND) {
        int32_t prev_y = h - 8;
        cv_line(18, h - 8, 222, h - 8, T_DIM);
        for (x = 18; x <= 220; x += 2) {
            float u = (float)(x - 18) / 202.0f;
            float s = u * u * (3.0f - 2.0f * u);   /* Hermite S-curve preview */
            int32_t py = h - 8 - (int32_t)(s * (float)(h - 16));
            if (x > 18)
                cv_line(x - 2, prev_y, x, py, fumi_bend[ti].active ? T_ACCENT : T_THEME);
            prev_y = py;
        }
        return;
    }
    if (g == GR_FUMI_ART) {
        int32_t prev_y = mid;
        cv_line(18, mid, 222, mid, T_DIM);
        for (x = 18; x <= 220; x += 2) {
            float ms = (float)(x - 18) * (320.0f / 202.0f);
            float dc = (float)ft->oshide * (100.0f / 127.0f);
            if (ft->hikiiro > 0u && ms < 150.0f)
                dc -= (0.4f * (float)ft->hikiiro) * (1.0f - ms / 150.0f);
            if (ft->atooshi > 0u && ms > 200.0f)
                dc += (float)ft->atooshi * (ms >= 260.0f ? 1.0f : (ms - 200.0f) / 60.0f);
            int32_t py = clamp(mid - (int32_t)(dc * (float)(h / 2 - 6) / 140.0f), 6, h - 6);
            if (x > 18)
                cv_line(x - 2, prev_y, x, py, T_THEME);
            prev_y = py;
        }
        return;
    }
    if (g == GR_FUMI_ARP) {
        /* Draw KA-ta pair accents & Oroshi accelerando spacing */
        int32_t px = 22, k, ta_h = 4 + (fumi_ta_lvl(ft) * (h - 14)) / 100;
        int32_t step = 32;
        for (k = 0; k < 10 && px < 224; k++) {
            int ka = (k & 1) == 0;
            int32_t bh = ka ? (h - 10) : ta_h;
            cv_rrect(px, h - 5 - bh, 8, bh, 1, ka ? T_ACCENT : T_THEME, ka ? T_ACCENT : T_THEME);
            px += ka ? (step * fumi_pair_gap(ft)) / 50 : (step * (100 - fumi_pair_gap(ft))) / 50;
            if (ft->oro_len != FUMI_ORO_NONE && step > 10)
                step = (step * 82) / 100;
        }
    }
}

#endif /* UNLEASHED_FUMI_UI_C */
