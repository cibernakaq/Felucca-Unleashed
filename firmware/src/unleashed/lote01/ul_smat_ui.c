/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 01 UI Pages: 24-Slot Super-Matrix (GR_SMAT), Curve/Polar/VCA Shaping
 * (GR_SMGRID), and OPQuencer CV Pitch Chance + Fixed TX Channel + MPE (GR_OPQ). */
#ifndef UNLEASHED_UL_SMAT_UI_C
#define UNLEASHED_UL_SMAT_UI_C

static uint8_t ul_smat_ui_slot[NTRK];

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
    "MAC6", "MAC7", "MAC8"
};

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
    if (d >= SM_DST_M1_AMT && d <= SM_DST_M24_AMT) {
        uint32_t m = (d - SM_DST_M1_AMT) + 1u;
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
            return 1;
        }
        if (c == 1u) {
            *lb = "SRC";
            str_cpy(val, SM_SRC_NAMES[sl->src % SM_SRC_N], 7);
            *ratio = (int32_t)sl->src * 1000 / (SM_SRC_N - 1u);
            return sl->src != 0u;
        }
        if (c == 2u) {
            *lb = "DEST";
            sm_dst_label(sl->dst, val);
            *ratio = (int32_t)sl->dst * 1000 / (SM_DST_N - 1u);
            return sl->dst != 0u;
        }
        *lb = "AMT";
        fmt_int(val, sl->amt);
        *unit = "%";
        *ratio = ((int32_t)sl->amt + 100) * 5;
        return sl->src && sl->dst && (sl->amt != 0 || sl->scale_vca);

    case GR_SMGRID:
        if (c == 0u) {
            *lb = "SLOT";
            fmt_int(val, (int32_t)idx + 1);
            *ratio = (int32_t)idx * 1000 / (UL_SMAT_SLOTS - 1u);
            return 1;
        }
        if (c == 1u) {
            *lb = "CURVE";
            str_cpy(val, SM_CRV_NAMES[sl->curve % SM_CRV_N], 7);
            *ratio = (int32_t)sl->curve * 1000 / (SM_CRV_N - 1u);
            return 1;
        }
        if (c == 2u) {
            *lb = "POLAR";
            str_cpy(val, SM_POL_NAMES[sl->pol % SM_POL_N], 7);
            *ratio = (int32_t)sl->pol * 1000 / (SM_POL_N - 1u);
            return 1;
        }
        *lb = "MODE";
        str_cpy(val, sl->scale_vca ? "VCA" : "ADD", 7);
        *ratio = sl->scale_vca ? 1000 : 0;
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
        if (c == 0u) ul_smat_ui_slot[ti] = (uint8_t)clamp((int32_t)idx + step, 0, UL_SMAT_SLOTS - 1);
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
        if (c == 0u) ul_smat_ui_slot[ti] = (uint8_t)clamp((int32_t)idx + step, 0, UL_SMAT_SLOTS - 1);
        else if (c == 1u) { sl->curve = (uint8_t)clamp((int32_t)sl->curve + step, 0, SM_CRV_N - 1); }
        else if (c == 2u) { sl->pol   = (uint8_t)clamp((int32_t)sl->pol   + step, 0, SM_POL_N - 1); }
        else { sl->scale_vca = (uint8_t)(s > 0 ? 1u : 0u); ul_smat_refresh_flags(ti); }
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

static void ul_smat_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h(), mid = h / 2;
    uint32_t idx = ul_smat_ui_slot[ti] % UL_SMAT_SLOTS;
    const ul_smod_slot_t *sl = &ul_smat[ti][idx];
    char lbl[24];
    (void)c;
    cv_oy = 0;

    if (g == GR_SMAT) {
        cv_text(8, 4, &AF_S, "SUPER MATRIX 24", tc);
        /* 24 slot indicator blocks across 2 rows of 12 */
        for (i = 0; i < UL_SMAT_SLOTS; i++) {
            const ul_smod_slot_t *si = &ul_smat[ti][i];
            int on = si->src && si->dst && (si->amt || si->scale_vca);
            int32_t bx = 12 + (int32_t)(i % 12u) * 18;
            int32_t by = 22 + (int32_t)(i / 12u) * 18;
            cv_rrect(bx, by, 14, 12, 2, i == idx ? T_ACCENT : (on ? tc : T_DIM), i == idx ? T_SURF : T_BG);
        }
        /* Live modulation meter bar for selected slot */
        cv_frame(12, h - 22, 216, 12, T_DIM);
        int32_t ov = ul_smat_out[ti][idx];
        int32_t px = 120 + (ov * 102) / 32767;
        int32_t lx = px < 120 ? px : 120, lw = px < 120 ? (120 - px) : (px - 120);
        if (lw < 2) lw = 2;
        cv_rrect(lx, h - 20, lw, 8, 1, T_ACCENT, tc);
        sm_dst_label(sl->dst, lbl);
        cv_text(12, h - 36, &AF_S, lbl, T_TEXT);
        if (h >= 150) {
            const char *snm = (sl->src < SM_SRC_N) ? SM_SRC_NAMES[sl->src] : "--";
            char rt_str[32];
            int32_t px0 = 16, py0 = 148, pw = 208, ph = 54, s_px = px0, s_py = py0;
            cv_frame(12, 66, 216, h - 108, T_DIM);
            str_cpy(rt_str, snm, 8);
            str_cpy(rt_str + str_len(rt_str), " -> ", 5);
            str_cpy(rt_str + str_len(rt_str), lbl, 8);
            cv_text(18, 72, &AF_S, rt_str, T_THEME);
            for (i = 0u; i <= 32u; i++) {
                int32_t xin = -32767 + (int32_t)(i * 65534u / 32u);
                int32_t yout = sm_shape_val(xin, sl->curve, sl->pol, 1);
                int32_t sx = px0 + (int32_t)(i * (uint32_t)pw / 32u);
                int32_t sy = clamp(122 - (yout * ph / 2) / 32767, 94, 150);
                if (i > 0u) cv_line(s_px, s_py, sx, sy, tc);
                s_px = sx; s_py = sy;
            }
        }
        return;
    }

    if (g == GR_SMGRID) {
        int32_t prev_x = 16, prev_y = mid;
        cv_text(8, 4, &AF_S, "SHAPING + MPE", tc);
        cv_line(16, mid, 224, mid, T_DIM);
        cv_line(120, 20, 120, h - 10, T_DIM);
        for (i = 0; i <= 52u; i++) {
            int32_t xin = -32767 + (int32_t)(i * 65534u / 52u);
            int32_t yout = sm_shape_val(xin, sl->curve, sl->pol, 1);
            int32_t x = 16 + (int32_t)(i * 208u / 52u);
            int32_t y = clamp(mid - (yout * (h / 2 - 18)) / 32767, 18, h - 8);
            if (i > 0u) cv_line(prev_x, prev_y, x, y, tc);
            prev_x = x; prev_y = y;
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

#endif /* UNLEASHED_UL_SMAT_UI_C */
