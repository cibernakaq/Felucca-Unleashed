/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 01 UI Pages (Wave 3 Carril 3A):
 *   - 40-Slot Super-Matrix 8x5 Grid (GR_SMAT), Curve/Polar/Ctrl/VCA (GR_SMGRID)
 *   - 480x360 Dual-Pane Inspector (ul_smat_ui_graph + ul_smat_ui_graph_right) + Touch (ul_smat_ui_touch)
 *   - OPQuencer CV Pitch Chance + Fixed TX Channel + MPE (GR_OPQ). */
#ifndef UNLEASHED_UL_SMAT_UI_C
#define UNLEASHED_UL_SMAT_UI_C

static uint32_t ul_smat_tap_ms[NTRK];
static uint8_t  ul_smat_tap_slot[NTRK];

static const char *const SM_CRV_NAMES[SM_CRV_N] = {"LIN", "EXP", "LOG", "SCRV", "STEP"};
static const char *const SM_POL_NAMES[SM_POL_N] = {"BI", "UNI", "ABS", "GATE"};
static const char *const SM_SRC_NAMES[SM_SRC_N] = {
    "OFF", "LFO1", "ENV1", "VEL", "KEY", "RAND",
    "MODW", "AFTT", "EXPR", "S&H", "SLEW",
    "LFO2", "S&H2", "SLEW2", "CYC", "ENV2",
    "POLY", "SLID",
    "DRFT", "TID1", "TID2", "TID3",
    "SWM1", "SWM2", "SWM3", "SWM4", "SWM5", "SWM6", "SWM7", "SWM8",
    "EOC", "ENRG", "BUSA", "BUSB",
    "MAC1", "MAC2", "MAC3", "MAC4", "MAC5",
    "GATE", "NOTE", "CV",
    "MSEG", "ML1", "ML2", "ML3", "ML4",
    "PADX", "PADY", "PADZ",
    "ENVF", "ALT",
    "VMOD", "SLFO",
    "MAC6", "MAC7", "MAC8",
    "KMPX1", "KMPX2", "FLAV",
    "PATHX", "PATHY", "CHAOS"
};
_Static_assert(sizeof(SM_SRC_NAMES) / sizeof(SM_SRC_NAMES[0]) == SM_SRC_N, "SM_SRC_NAMES matches SM_SRC_N");

static void sm_fmt_signed(char *out, int32_t v)
{
    if (v > 0) {
        char t[8];
        fmt_int(t, v);
        out[0] = '+';
        str_cpy(out + 1, t, 6);
    } else {
        fmt_int(out, v);
    }
}

static void sm_fmt_2d(char *out, uint32_t num)
{
    out[0] = (char)('0' + (num / 10u) % 10u);
    out[1] = (char)('0' + (num % 10u));
    out[2] = 0;
}

static void sm_dst_label(uint32_t d, char *out)
{
    static const char *const NM[SM_DST_INS2_MIX + 1] = {
        "OFF", "PITCH", "CUT", "SHAPE", "AMP",
        "PAN", "LEVEL", "DIST", "CHOR", "DLY", "REV",
        "L1RTE", "L1DEP", "L1VIB", "L2RTE", "L2DEP",
        "ATK", "DEC", "SUS", "REL",
        "E1", "E2", "E3", "E4", "E5", "E6", "E7", "E8",
        "CUT2", "RES2", "BLND2",
        "SUBLV", "SUBHM", "DRIFT",
        "CYCRS", "CYCFL", "MORPH",
        "IN1 A", "IN1 B", "IN1 C", "IN1 M",
        "IN2 A", "IN2 B", "IN2 C", "IN2 M"
    };
    if (d <= SM_DST_INS2_MIX) {
        str_cpy(out, NM[d], 7);
        return;
    }
    if (d == SM_DST_VEL) {
        str_cpy(out, "VEL", 7);
        return;
    }
    if ((d >= SM_DST_M1_AMT && d <= SM_DST_M24_AMT) || (d >= SM_DST_M25_AMT && d <= SM_DST_M40_AMT)) {
        uint32_t m = (d <= SM_DST_M24_AMT ? (d - SM_DST_M1_AMT) : (24u + (d - SM_DST_M25_AMT))) + 1u;
        out[0] = 'M';
        if (m >= 10u) {
            out[1] = (char)('0' + (m / 10u));
            out[2] = (char)('0' + (m % 10u));
            out[3] = ' '; out[4] = 'A'; out[5] = 0;
        } else {
            out[1] = (char)('0' + m);
            out[2] = ' '; out[3] = 'A'; out[4] = 0;
        }
        return;
    }
    if (d >= SM_DST_FM_AMT && d <= SM_DST_SCMP) {
        static const char *const ARNM[22] = {
            "FMAMT", "FOLD", "RING", "T2SHP", "T2SMT", "SPICE", "MSGRT",
            "EBMIX", "EBSHP", "EBXMD", "EBCOA", "VCMIX", "VCFRM", "VCREL",
            "IN3 A", "IN3 B", "IN3 C", "IN3 M",
            "ARPENT", "ARPOFF", "SLFORT", "SCDUCK"
        };
        str_cpy(out, ARNM[d - SM_DST_FM_AMT], 7);
        return;
    }
    if (d >= SM_DST_KMPX_MRP && d <= SM_DST_FLAV) {
        static const char *const KPNM[3] = {"KMPX M", "KMPX E", "FLAVR"};
        str_cpy(out, KPNM[d - SM_DST_KMPX_MRP], 7);
        return;
    }
    str_cpy(out, "--", 7);
}

static int ul_smat_ui_page(uint32_t g)
{
    return g >= GR_SMAT && g <= GR_OPQ;
}

static int ul_smat_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    uint32_t idx = ul_smat_ui_slot[ti] % UL_SMAT_SLOTS;
    const ul_smod_slot_t *sl = &ul_smat[ti][idx];
    const ul_opq_trk_t *oq = &ul_opq[ti];
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;

    switch (g) {
    case GR_SMAT:
        if (c == 0u) {
            *lb = "SLOT";
            fmt_int(val, (int32_t)idx + 1);
            *ratio = (int32_t)idx * 1000 / (UL_SMAT_SLOTS - 1u);
            return (sl->flags & SM_FLG_BYPASS) == 0u;
        }
        if (c == 1u) {
            *lb = "SRC";
            str_cpy(val, SM_SRC_NAMES[sl->src % SM_SRC_N], 7);
            *ratio = (int32_t)sl->src * 1000 / (SM_SRC_N - 1u);
            return sl->src != 0u && !(sl->flags & SM_FLG_BYPASS);
        }
        if (c == 2u) {
            *lb = "DEST";
            sm_dst_label(sl->dst, val);
            *ratio = (int32_t)sl->dst * 1000 / (SM_DST_N - 1u);
            return sl->dst != 0u && !(sl->flags & SM_FLG_BYPASS);
        }
        *lb = "AMT";
        fmt_int(val, sl->amt);
        *unit = "%";
        *ratio = ((int32_t)sl->amt + 100) * 5;
        return sl->src && sl->dst && !(sl->flags & SM_FLG_BYPASS) && (sl->amt != 0 || sl->scale_vca);

    case GR_SMGRID:
        if (c == 0u) {
            *lb = "CTRL";
            str_cpy(val, SM_SRC_NAMES[sl->ctrl_src % SM_SRC_N], 7);
            *ratio = (int32_t)sl->ctrl_src * 1000 / (SM_SRC_N - 1u);
            return sl->ctrl_src != 0u;
        }
        if (c == 1u) {
            *lb = "CAMT";
            sm_fmt_signed(val, sl->ctrl_amt);
            *unit = "%";
            *ratio = ((int32_t)sl->ctrl_amt + 100) * 5;
            return sl->ctrl_src != 0u && sl->ctrl_amt != 0;
        }
        if (c == 2u) {
            *lb = "CURVE";
            str_cpy(val, SM_CRV_NAMES[sl->curve % SM_CRV_N], 7);
            *ratio = (int32_t)sl->curve * 1000 / (SM_CRV_N - 1u);
            return 1;
        }
        *lb = sl->scale_vca ? "VCA+P" : "POLAR";
        str_cpy(val, SM_POL_NAMES[sl->pol % SM_POL_N], 7);
        *ratio = ((int32_t)(sl->pol % SM_POL_N) + (sl->scale_vca ? 4 : 0)) * 1000 / 7;
        return 1;

    case GR_OPQ:
        ul_mpe_ensure_defaults();
        if (c == 0u) {
            *lb = "TX CH";
            if (!oq->tx_ch) str_cpy(val, "AUTO", 7);
            else fmt_int(val, oq->tx_ch);
            *ratio = (int32_t)oq->tx_ch * 1000 / 16;
            return oq->tx_ch != 0u;
        }
        if (c == 1u) {
            *lb = "CV PRB";
            fmt_int(val, oq->cv_prob);
            *unit = "%";
            *ratio = (int32_t)oq->cv_prob * 10;
            return oq->cv_prob > 0u;
        }
        if (c == 2u) {
            *lb = "CV RNG";
            fmt_int(val, oq->cv_range);
            *unit = "st";
            *ratio = (int32_t)oq->cv_range * 1000 / 12;
            return oq->cv_range > 0u;
        }
        *lb = "MPE BR";
        fmt_int(val, ul_mpe_cfg.bend_semi);
        *unit = "st";
        *ratio = (int32_t)ul_mpe_cfg.bend_semi * 1000 / 96;
        return song.g[G_ROUTE] == ROUTE_MPE;
    }
    return 0;
}

static void ul_smat_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    uint32_t idx = ul_smat_ui_slot[ti] % UL_SMAT_SLOTS;
    ul_smod_slot_t *sl = &ul_smat[ti][idx];
    ul_opq_trk_t *oq = &ul_opq[ti];
    int32_t step = s > 0 ? 1 : -1;
    if (!s) return;
    c &= 3u;

    switch (g) {
    case GR_SMAT:
        if (c == 0u) ul_smat_ui_slot[ti] = (uint8_t)clamp((int32_t)idx + step, 0, (int32_t)UL_SMAT_SLOTS - 1);
        else if (c == 1u) {
            sl->src = (uint8_t)clamp((int32_t)sl->src + step, 0, SM_SRC_N - 1);
            ul_smat_refresh_flags(ti);
        } else if (c == 2u) {
            sl->dst = (uint8_t)clamp((int32_t)sl->dst + step, 0, SM_DST_N - 1);
            ul_smat_refresh_flags(ti);
        } else {
            sl->amt = (int8_t)clamp((int32_t)sl->amt + s * 4, -100, 100);
            ul_smat_refresh_flags(ti);
        }
        break;

    case GR_SMGRID:
        if (c == 0u) {
            sl->ctrl_src = (uint8_t)clamp((int32_t)sl->ctrl_src + step, 0, SM_SRC_N - 1);
            if (sl->ctrl_src && !sl->ctrl_amt)
                sl->ctrl_amt = 100;
            ul_smat_refresh_flags(ti);
        } else if (c == 1u) {
            sl->ctrl_amt = (int8_t)clamp((int32_t)sl->ctrl_amt + s * 5, -100, 100);
        } else if (c == 2u) {
            sl->curve = (uint8_t)clamp((int32_t)sl->curve + step, 0, SM_CRV_N - 1);
        } else {
            int32_t comb = (int32_t)(sl->pol % SM_POL_N) + (sl->scale_vca ? 4 : 0);
            comb = clamp(comb + step, 0, 7);
            sl->pol = (uint8_t)(comb & 3);
            sl->scale_vca = (uint8_t)((comb >> 2) & 1);
            ul_smat_refresh_flags(ti);
        }
        break;

    case GR_OPQ:
        ul_mpe_ensure_defaults();
        if (c == 0u)      oq->tx_ch    = (uint8_t)clamp((int32_t)oq->tx_ch + step, 0, 16);
        else if (c == 1u) oq->cv_prob  = (uint8_t)clamp((int32_t)oq->cv_prob + s * 5, 0, 100);
        else if (c == 2u) oq->cv_range = (uint8_t)clamp((int32_t)oq->cv_range + step, 0, 12);
        else {
            uint32_t k;
            ul_mpe_cfg.bend_semi = (uint8_t)clamp((int32_t)ul_mpe_cfg.bend_semi + step, 2, 96);
            for (k = 0; k < 16u; k++) ul_mpe_ch_semi[k] = ul_mpe_cfg.bend_semi;
        }
        break;
    }
    ui.force = 1;
}

static void ul_smat_draw_curve_box(int32_t x, int32_t y, int32_t w, int32_t h, const ul_smod_slot_t *sl, uint16_t line_col, uint16_t bg)
{
    uint32_t i;
    int32_t px0 = x + 8, pw = w - 16, mid_y = y + h / 2, amp_y = h / 2 - 8;
    int32_t s_px = px0, s_py = mid_y;
    cv_line(x + 6, mid_y, x + w - 6, mid_y, T_RAISE);
    cv_line(x + w / 2, y + 4, x + w / 2, y + h - 4, T_RAISE);
    for (i = 0u; i <= 40u; i++) {
        int32_t xin = -32767 + (int32_t)(i * 65534u / 40u);
        int32_t yout = sm_shape_val(xin, sl->curve, sl->pol, 1);
        int32_t sx = px0 + (int32_t)(i * (uint32_t)pw / 40u);
        int32_t sy = clamp(mid_y - (yout * amp_y) / 32767, y + 4, y + h - 4);
        if (i > 0u)
            cv_line_t(s_px, s_py, sx, sy, line_col, 2);
        s_px = sx;
        s_py = sy;
    }
    (void)bg;
}

static void ul_smat_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h();
    uint32_t idx = ul_smat_ui_slot[ti] % UL_SMAT_SLOTS;
    const ul_smod_slot_t *sl = &ul_smat[ti][idx];
    char lbl[32];
    (void)c;
    cv_oy = 0;

    if (g == GR_SMAT || g == GR_SMGRID) {
        uint32_t act_cnt = 0u;
        int32_t gx0 = 9, gy0 = (h >= 200) ? 22 : 18;
        int32_t cw = 26, pitch_x = 28;
        int32_t ch = (h >= 220) ? 24 : 16, pitch_y = (h >= 220) ? 27 : 18;
        int byp = (sl->flags & SM_FLG_BYPASS) != 0u;

        for (i = 0; i < UL_SMAT_SLOTS; i++) {
            const ul_smod_slot_t *si = &ul_smat[ti][i];
            if (si->src && si->dst && !(si->flags & SM_FLG_BYPASS) && (si->amt || si->scale_vca))
                act_cnt++;
        }

        cv_text_on(10, 4, &AF_S, g == GR_SMGRID ? "SMAT 40 SHAPE" : "SMAT 40 GRID", tc, T_SURF);
        str_cpy(lbl, "ACT:", sizeof lbl);
        fmt_int(lbl + 4, (int32_t)act_cnt);
        str_cpy(lbl + str_len(lbl), "/40", sizeof lbl - str_len(lbl));
        cv_text_r(230, 4, &AF_S, lbl, act_cnt ? T_ACCENT : T_MID, T_SURF);

        /* 8x5 Interactive 40-Slot Route Grid */
        for (i = 0; i < UL_SMAT_SLOTS; i++) {
            const ul_smod_slot_t *si = &ul_smat[ti][i];
            int on = (si->src && si->dst && (si->amt || si->scale_vca));
            int sbyp = (si->flags & SM_FLG_BYPASS) != 0u;
            int sel = (i == idx);
            int32_t col = (int32_t)(i % 8u);
            int32_t row = (int32_t)(i / 8u);
            int32_t bx = gx0 + col * pitch_x;
            int32_t by = gy0 + row * pitch_y;
            uint16_t fill = sel ? T_RAISE : T_BG;
            uint16_t numc = (on && !sbyp) ? (si->amt < 0 ? T_ACCENT : tc) : (sel ? T_TEXT : T_DIM);
            char nb[4];
            cv_rrect(bx, by, cw, ch, 2, fill, T_SURF);
            if (sel)
                cv_frame(bx, by, cw, ch, sbyp ? T_WARN : T_ACCENT);
            sm_fmt_2d(nb, i + 1u);
            cv_text_in(bx, by + 2, cw - 3, &AF_S, nb, numc, fill);

            /* Corner status indicator: Active vs Bypass */
            if (on) {
                uint16_t dc = sbyp ? T_WARN : T_OK;
                cv_rect(bx + cw - 5, by + 2, 3, 3, dc);
                if (!sbyp && ch >= 20) {
                    int32_t ov = ul_smat_out[ti][i];
                    int32_t av = ov < 0 ? -ov : ov;
                    int32_t mw = clamp((av * (cw - 4)) / 32767, 2, cw - 4);
                    cv_rect(bx + 2, by + ch - 4, mw, 2, ov < 0 ? T_ACCENT : tc);
                } else if (sbyp && ch >= 20) {
                    cv_rect(bx + 2, by + ch - 4, cw - 4, 1, T_DIM);
                }
            }
        }

        if (h >= 200) {
            int32_t ry = gy0 + 5 * pitch_y + 2;
            const char *snm = (sl->src < SM_SRC_N) ? SM_SRC_NAMES[sl->src] : "--";
            char dnm[8], ab[8];
            int32_t ov = ul_smat_out[ti][idx];
            int32_t px = 120 + (ov * 104) / 32767;
            int32_t lx = px < 120 ? px : 120;
            int32_t lw = px < 120 ? (120 - px) : (px - 120);
            if (lw < 2) lw = 2;

            sm_dst_label(sl->dst, dnm);
            cv_rrect(9, ry, 222, 22, 3, T_BG, T_SURF);
            sm_fmt_2d(lbl, idx + 1u);
            str_cpy(lbl + 2, " ", 2);
            if (sl->src && sl->dst) {
                str_cpy(lbl + 3, snm, 7);
                str_cpy(lbl + str_len(lbl), "->", 3);
                str_cpy(lbl + str_len(lbl), dnm, 7);
                str_cpy(lbl + str_len(lbl), " ", 2);
                sm_fmt_signed(ab, sl->amt);
                str_cpy(lbl + str_len(lbl), ab, 6);
                str_cpy(lbl + str_len(lbl), "%", 2);
            } else {
                str_cpy(lbl + 3, "EMPTY SLOT", 12);
            }
            cv_text_fit(14, ry + 5, &AF_S, lbl, byp ? T_DIM : T_TEXT, T_BG, 168);
            cv_text_r(225, ry + 5, &AF_S, byp ? "BYP" : (sl->ctrl_src ? "CTL" : "ACT"),
                      byp ? T_WARN : (sl->ctrl_src ? T_THEME : T_OK), T_BG);

            /* Live modulation meter bar */
            ry += 26;
            cv_rrect(9, ry, 222, 12, 2, T_BG, T_SURF);
            cv_rect(120, ry + 1, 1, 10, T_RAISE);
            cv_rrect(lx, ry + 2, lw, 8, 1, byp ? T_DIM : (ov < 0 ? T_ACCENT : tc), T_BG);

            /* Bottom strip: curve preview on GR_SMGRID, active route bars on GR_SMAT */
            ry += 16;
            if (ry + 28 <= h - 2) {
                int32_t bh = h - 4 - ry;
                cv_rrect(9, ry, 222, bh, 3, T_BG, T_SURF);
                if (g == GR_SMGRID) {
                    ul_smat_draw_curve_box(9, ry, 222, bh, sl, byp ? T_DIM : tc, T_BG);
                } else {
                    for (i = 0; i < UL_SMAT_SLOTS; i++) {
                        const ul_smod_slot_t *si = &ul_smat[ti][i];
                        int32_t x = 15 + (int32_t)i * 5;
                        int32_t mv = (si->src && si->dst && !(si->flags & SM_FLG_BYPASS))
                                   ? ((int32_t)ul_smat_out[ti][i] * (bh / 2 - 4)) / 32767 : 0;
                        int32_t my = ry + bh / 2;
                        if (mv > 0)      cv_rect(x, my - mv, 3, mv, i == idx ? T_ACCENT : tc);
                        else if (mv < 0) cv_rect(x, my, 3, -mv, i == idx ? T_ACCENT : T_THEME);
                        else             cv_rect(x, my, 3, 1, i == idx ? T_TEXT : T_RAISE);
                    }
                }
            }
        }
        return;
    }

    if (g == GR_OPQ) {
        const ul_opq_trk_t *oq = &ul_opq[ti];
        cv_text(8, 4, &AF_S, "OPQ CHANCE + TX", tc);
        /* Track TX channel pills 1..4 */
        for (i = 0; i < NTRK; i++) {
            int32_t x = 12 + (int32_t)i * 55;
            cv_frame(x, 22, 48, 22, i == ti ? T_ACCENT : T_DIM);
            lbl[0] = 'T'; lbl[1] = (char)('1' + i); lbl[2] = ':'; lbl[3] = 0;
            cv_text(x + 4, 27, &AF_S, lbl, T_TEXT);
            if (!ul_opq[i].tx_ch) str_cpy(lbl, "A", 4);
            else fmt_int(lbl, ul_opq[i].tx_ch);
            cv_text(x + 26, 27, &AF_S, lbl, T_TRK(i));
        }
        /* CV-P x CV-R pitch scatter indicator */
        cv_frame(12, 52, 216, h - 62, T_DIM);
        int32_t bars = (int32_t)oq->cv_range * 2 + 1;
        for (i = 0; i < (uint32_t)bars && i < 25u; i++) {
            int32_t bx = 120 + ((int32_t)i - (int32_t)oq->cv_range) * 8;
            int32_t dist = (int32_t)i - (int32_t)oq->cv_range;
            if (dist < 0) dist = -dist;
            int32_t bh = (int32_t)oq->cv_prob * (h - 74) / (100 * (1 + (dist > 0)));
            if (bh < 2) bh = 2;
            if (bx >= 16 && bx <= 220)
                cv_rrect(bx - 2, h - 14 - bh, 5, bh, 1, dist == 0 ? T_ACCENT : tc, T_SURF);
        }
    }
}

static void ul_smat_ui_graph_right(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h();
    uint32_t idx = ul_smat_ui_slot[ti] % UL_SMAT_SLOTS;
    const ul_smod_slot_t *sl = &ul_smat[ti][idx];
    int byp = (sl->flags & SM_FLG_BYPASS) != 0u;
    const char *snm = (sl->src < SM_SRC_N) ? SM_SRC_NAMES[sl->src] : "--";
    const char *cnm = (sl->ctrl_src < SM_SRC_N) ? SM_SRC_NAMES[sl->ctrl_src] : "OFF";
    char dnm[8], b[40], num[8];
    int32_t out_pct = ((int32_t)ul_smat_out[ti][idx] * 100) / 32767;
    (void)g;
    (void)c;

    sm_dst_label(sl->dst, dnm);

    /* Header: SLOT XX + ACTIVE/BYPASS badge */
    str_cpy(b, "SLOT ", sizeof b);
    sm_fmt_2d(num, idx + 1u);
    str_cpy(b + 5, num, sizeof b - 5);
    cv_text_on(12, 6, &AF_M, b, T_THEME, T_SURF);

    cv_rrect(168, 5, 60, 18, 3, byp ? T_RAISE : T_ACCENT, T_SURF);
    cv_text_in(168, 8, 60, &AF_S, byp ? "BYPASS" : "ACTIVE", byp ? T_WARN : T_INK, byp ? T_RAISE : T_ACCENT);
    cv_rect(10, 27, 220, 1, T_RAISE);

    /* Equation Card: SRC + CTRL * CAMT -> DEST = OUT% */
    cv_rrect(10, 32, 220, 62, 4, T_BG, T_SURF);
    str_cpy(b, snm, sizeof b);
    if (sl->ctrl_src) {
        str_cpy(b + str_len(b), " x ", sizeof b - str_len(b));
        str_cpy(b + str_len(b), cnm, sizeof b - str_len(b));
        str_cpy(b + str_len(b), "(", sizeof b - str_len(b));
        sm_fmt_signed(num, sl->ctrl_amt);
        str_cpy(b + str_len(b), num, sizeof b - str_len(b));
        str_cpy(b + str_len(b), "%)", sizeof b - str_len(b));
    } else {
        str_cpy(b + str_len(b), "  (DIRECT)", sizeof b - str_len(b));
    }
    cv_text_fit(16, 37, &AF_S, b, sl->src ? T_TEXT : T_DIM, T_BG, 208);

    str_cpy(b, "-> ", sizeof b);
    str_cpy(b + str_len(b), dnm, sizeof b - str_len(b));
    str_cpy(b + str_len(b), "   ", sizeof b - str_len(b));
    sm_fmt_signed(num, sl->amt);
    str_cpy(b + str_len(b), num, sizeof b - str_len(b));
    str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
    cv_text_fit(16, 54, &AF_M, b, (sl->src && sl->dst && !byp) ? tc : T_DIM, T_BG, 208);

    str_cpy(b, "OUT: ", sizeof b);
    sm_fmt_signed(num, out_pct);
    str_cpy(b + str_len(b), num, sizeof b - str_len(b));
    str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
    cv_text_on(16, 75, &AF_S, b, byp ? T_DIM : T_ACCENT, T_BG);
    cv_text_r(224, 75, &AF_S, sl->scale_vca ? "MODE:VCA" : "MODE:ADD", T_MID, T_BG);

    if (h >= 190) {
        /* Curve / Polarity Visual */
        cv_rrect(10, 100, 220, 86, 4, T_BG, T_SURF);
        str_cpy(b, "CRV:", sizeof b);
        str_cpy(b + str_len(b), SM_CRV_NAMES[sl->curve % SM_CRV_N], sizeof b - str_len(b));
        str_cpy(b + str_len(b), "  POL:", sizeof b - str_len(b));
        str_cpy(b + str_len(b), SM_POL_NAMES[sl->pol % SM_POL_N], sizeof b - str_len(b));
        cv_text_on(16, 104, &AF_S, b, T_MID, T_BG);
        ul_smat_draw_curve_box(10, 116, 220, 68, sl, byp ? T_DIM : tc, T_BG);

        /* Live Output Gauge */
        {
            int32_t px = 120 + (ul_smat_out[ti][idx] * 102) / 32767;
            int32_t lx = px < 120 ? px : 120;
            int32_t lw = px < 120 ? (120 - px) : (px - 120);
            if (lw < 2) lw = 2;
            cv_rrect(10, 192, 220, 12, 2, T_BG, T_SURF);
            cv_rect(120, 193, 1, 10, T_RAISE);
            cv_rrect(lx, 194, lw, 8, 1, byp ? T_DIM : (ul_smat_out[ti][idx] < 0 ? T_ACCENT : tc), T_BG);
        }

        /* Fast Assign / Touch Hints */
        cv_text_on(12, 211, &AF_S, "2xTAP / CORNER: BYPASS", T_MID, T_SURF);
        cv_text_on(12, 224, &AF_S, "[ARP]+K1..4: CTRL/CAMT/CRV", T_DIM, T_SURF);
    }
}

static int ul_smat_ui_touch(uint32_t g, uint32_t kind, int32_t rx, int32_t ry, int32_t gw, int32_t gh)
{
    uint32_t ti = song.sel % NTRK;
    (void)gw;
    if (g != GR_SMAT && g != GR_SMGRID)
        return 0;
    if (kind != 0u) /* handle on DOWN; accept MOVE/UP cleanly */
        return 1;

    /* Right inspector: tapping ACTIVE/BYPASS badge toggles current slot */
    if (rx >= 240 && rx < 480) {
        int32_t lx = rx - 240;
        if (lx >= 164 && lx <= 232 && ry >= 2 && ry <= 26) {
            ul_smat_toggle_active(ti, ul_smat_ui_slot[ti]);
            ui.force = 1;
        }
        return 1;
    }

    if (rx < 0 || rx >= 240 || ry < 0 || ry >= gh)
        return 0;

    {
        int32_t gx0 = 9, gy0 = (gh >= 200) ? 22 : 18;
        int32_t cw = 26, pitch_x = 28;
        int32_t ch = (gh >= 220) ? 24 : 16, pitch_y = (gh >= 220) ? 27 : 18;
        if (rx >= gx0 && ry >= gy0 && ry < gy0 + 5 * pitch_y) {
            int32_t col = (rx - gx0) / pitch_x;
            int32_t row = (ry - gy0) / pitch_y;
            int32_t cx  = (rx - gx0) % pitch_x;
            int32_t cy  = (ry - gy0) % pitch_y;
            if (col >= 0 && col < 8 && row >= 0 && row < 5 && cx < cw && cy < ch) {
                uint32_t slot = (uint32_t)row * 8u + (uint32_t)col;
                uint32_t prev = ul_smat_ui_slot[ti] % UL_SMAT_SLOTS;
                int dbl = (slot == prev) && ((uint32_t)(fm1_ms - ul_smat_tap_ms[ti]) <= 450u) && (ul_smat_tap_slot[ti] == slot);
                int corner = (slot == prev) && (cx >= cw - 10) && (cy <= 10);
                ul_smat_ui_slot[ti] = (uint8_t)slot;
                if (dbl || corner) {
                    ul_smat_toggle_active(ti, slot);
                    ul_smat_tap_ms[ti] = 0u;
                } else {
                    ul_smat_tap_ms[ti] = fm1_ms;
                    ul_smat_tap_slot[ti] = (uint8_t)slot;
                }
                ui.force = 1;
                return 1;
            }
        }
    }
    return 1;
}

static int ul_smat_ui_key(uint32_t g, uint32_t btn)
{
    uint32_t ti = song.sel % NTRK;
    uint32_t idx = ul_smat_ui_slot[ti] % UL_SMAT_SLOTS;
    if (g != GR_SMAT && g != GR_SMGRID)
        return 0;
    if (btn == B_OCTUP) {
        int on = ul_smat_toggle_active(ti, idx);
        ui_message(on ? "SLOT ACTIVE" : "SLOT BYPASS");
        ui.force = 1;
        return 1;
    }
    if (btn == B_OCTDN) {
        const ul_smod_slot_t *sl = &ul_smat[ti][idx];
        if (!sl->src || !sl->dst) {
            int32_t r = ul_smat_fast_assign(ti, SM_SRC_LFO, SM_DST_CUT, 40);
            ui_message(r >= 0 ? "FAST: LFO1->CUT" : "SMAT FULL");
        } else {
            memset(&ul_smat[ti][idx], 0, sizeof ul_smat[ti][idx]);
            ul_smat_refresh_flags(ti);
            ui_message("SLOT CLEARED");
        }
        ui.force = 1;
        return 1;
    }
    return 0;
}

#endif /* UNLEASHED_UL_SMAT_UI_C */
