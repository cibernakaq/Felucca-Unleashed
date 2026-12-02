/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 03 UI Pages:
 *   - GR_SHAPER (LFO > SHAPER): 16-node Custom LFO Shaper for LFO 1 & LFO 2
 *   - GR_MSEG   (ENV > MSEG):   8-point Loopable / Ping-Pong MSEG
 *   - GR_MLANES (SEQ > MOD LNS): 4 x 512-step Continuous Mod Lanes
 *   - GR_SPICE  (SEQ > SPICE):  Instant Spice / Dice / Lock / Lane-Len */
#ifndef UNLEASHED_UL_MODSEQ_UI_C
#define UNLEASHED_UL_MODSEQ_UI_C

static uint8_t ul_ui_shp_tgt[NTRK];   /* 0=LFO1, 1=LFO2 */
static uint8_t ul_ui_shp_node[NTRK];  /* 0..15 */
static uint8_t ul_ui_mseg_pt[NTRK];   /* 0..7 */
static uint8_t ul_ui_ml_lane[NTRK];   /* 0..3 */
static uint16_t ul_ui_ml_step[NTRK];  /* 0..511 */

static const char *const SHP_MODE_NAMES[SHP_MODE_N] = {"RAMP", "STEP", "SMTH"};
static const char *const MSEG_MODE_NAMES[MSEG_MODE_N] = {"OFF", "ONE", "LOOP", "PING"};

static int ul_modseq_ui_page(uint32_t g)
{
    return g >= GR_SHAPER && g <= GR_SPICE;
}

static int ul_modseq_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;

    switch (g) {
    case GR_SHAPER: {
        uint32_t tgt = ul_ui_shp_tgt[ti] & 1u;
        uint32_t nd = ul_ui_shp_node[ti] % UL_SHP_NODES;
        const ul_shaper_t *sp = &ul_lfo_shp[ti][tgt];
        if (c == 0u) {
            *lb = "TGT";
            str_cpy(val, tgt ? "LFO2" : "LFO1", 7);
            *ratio = tgt ? 1000 : 0;
            return 1;
        }
        if (c == 1u) {
            *lb = "NODE";
            fmt_int(val, (int32_t)nd + 1);
            *ratio = (int32_t)nd * 1000 / (UL_SHP_NODES - 1u);
            return 1;
        }
        if (c == 2u) {
            *lb = "VAL";
            fmt_int(val, sp->val[nd]);
            *ratio = ((int32_t)sp->val[nd] + 100) * 5;
            return 1;
        }
        *lb = "MODE";
        str_cpy(val, SHP_MODE_NAMES[sp->mode % SHP_MODE_N], 7);
        *ratio = (int32_t)sp->mode * 1000 / (SHP_MODE_N - 1u);
        return 1;
    }

    case GR_MSEG: {
        uint32_t pt = ul_ui_mseg_pt[ti] % UL_MSEG_PTS;
        const ul_mseg_t *cfg = &ul_mseg_cfg[ti];
        if (c == 0u) {
            *lb = "MODE";
            str_cpy(val, MSEG_MODE_NAMES[cfg->mode % MSEG_MODE_N], 7);
            *ratio = (int32_t)cfg->mode * 1000 / (MSEG_MODE_N - 1u);
            return cfg->mode != 0u;
        }
        if (c == 1u) {
            *lb = "PT";
            fmt_int(val, (int32_t)pt + 1);
            *ratio = (int32_t)pt * 1000 / (UL_MSEG_PTS - 1u);
            return cfg->mode != 0u;
        }
        if (c == 2u) {
            *lb = "LVL";
            fmt_int(val, cfg->lvl[pt]);
            *ratio = ((int32_t)cfg->lvl[pt] + 100) * 5;
            return cfg->mode != 0u;
        }
        *lb = "CRV";
        fmt_int(val, cfg->crv[pt]);
        *ratio = ((int32_t)cfg->crv[pt] + 100) * 5;
        return cfg->mode != 0u && cfg->crv[pt] != 0;
    }

    case GR_MLANES: {
        uint32_t ln = ul_ui_ml_lane[ti] % UL_MLANES;
        uint32_t st = ul_ui_ml_step[ti] % NSTEP;
        const ul_mlane_cfg_t *mc = &ul_mlane_cfg[ti];
        if (c == 0u) {
            *lb = "LANE";
            fmt_int(val, (int32_t)ln + 1);
            *ratio = (int32_t)ln * 1000 / (UL_MLANES - 1u);
            return 1;
        }
        if (c == 1u) {
            *lb = "STEP";
            fmt_int(val, (int32_t)st + 1);
            *ratio = (int32_t)st * 1000 / (NSTEP - 1u);
            return 1;
        }
        if (c == 2u) {
            *lb = "VAL";
            fmt_int(val, ul_mlane_val[ti][ln][st]);
            *ratio = ((int32_t)ul_mlane_val[ti][ln][st] + 100) * 5;
            return ul_mlane_val[ti][ln][st] != 0;
        }
        *lb = "SMTH";
        fmt_int(val, mc->smooth[ln]);
        *unit = "%";
        *ratio = (int32_t)mc->smooth[ln] * 10;
        return mc->smooth[ln] > 0u;
    }

    case GR_SPICE: {
        const ul_spice_t *sp = &ul_spice_cfg[ti];
        uint32_t ln = ul_ui_ml_lane[ti] % UL_MLANES;
        const ul_mlane_cfg_t *mc = &ul_mlane_cfg[ti];
        if (c == 0u) {
            *lb = "SPICE";
            fmt_int(val, sp->spice);
            *unit = "%";
            *ratio = (int32_t)sp->spice * 10;
            return sp->spice > 0u;
        }
        if (c == 1u) {
            *lb = "DICE";
            fmt_int(val, (int32_t)(sp->dice_seed % 1000u));
            *ratio = (int32_t)(sp->dice_seed % 1000u);
            return sp->spice > 0u;
        }
        if (c == 2u) {
            *lb = "LOCK";
            str_cpy(val, sp->locked ? "LOCK" : "LIVE", 7);
            *ratio = sp->locked ? 1000 : 0;
            return sp->locked != 0u;
        }
        *lb = "L-LEN";
        if (!mc->len[ln]) str_cpy(val, "SEQ", 7);
        else fmt_int(val, mc->len[ln]);
        *ratio = (int32_t)mc->len[ln] * 1000 / NSTEP;
        return mc->len[ln] > 0u;
    }
    }
    return 0;
}

static void ul_modseq_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    int32_t step = s > 0 ? 1 : -1;
    if (!s) return;
    c &= 3u;

    switch (g) {
    case GR_SHAPER: {
        uint32_t tgt = ul_ui_shp_tgt[ti] & 1u;
        uint32_t nd = ul_ui_shp_node[ti] % UL_SHP_NODES;
        ul_shaper_t *sp = &ul_lfo_shp[ti][tgt];
        if (c == 0u)      ul_ui_shp_tgt[ti] = (uint8_t)(s > 0 ? 1u : 0u);
        else if (c == 1u) ul_ui_shp_node[ti] = (uint8_t)clamp((int32_t)nd + step, 0, UL_SHP_NODES - 1);
        else if (c == 2u) sp->val[nd] = (int8_t)clamp((int32_t)sp->val[nd] + s * 4, -100, 100);
        else              sp->mode = (uint8_t)clamp((int32_t)sp->mode + step, 0, SHP_MODE_N - 1);
        break;
    }
    case GR_MSEG: {
        uint32_t pt = ul_ui_mseg_pt[ti] % UL_MSEG_PTS;
        ul_mseg_t *cfg = &ul_mseg_cfg[ti];
        if (c == 0u) {
            uint8_t prev = cfg->mode;
            cfg->mode = (uint8_t)clamp((int32_t)cfg->mode + step, 0, MSEG_MODE_N - 1);
            if (!prev && cfg->mode && !cfg->rate) {
                uint32_t k;
                cfg->rate = 64u; cfg->pts = 8u; cfg->loop_s = 1u; cfg->loop_e = 6u;
                for (k = 0; k < UL_MSEG_PTS; k++) cfg->dur[k] = 32u;
                cfg->lvl[0] = 0; cfg->lvl[1] = 100; cfg->lvl[2] = 60; cfg->lvl[3] = 80;
                cfg->lvl[4] = 40; cfg->lvl[5] = 70; cfg->lvl[6] = 20; cfg->lvl[7] = 0;
            }
        } else if (c == 1u) ul_ui_mseg_pt[ti] = (uint8_t)clamp((int32_t)pt + step, 0, UL_MSEG_PTS - 1);
        else if (c == 2u)   cfg->lvl[pt] = (int8_t)clamp((int32_t)cfg->lvl[pt] + s * 4, -100, 100);
        else                cfg->crv[pt] = (int8_t)clamp((int32_t)cfg->crv[pt] + s * 4, -100, 100);
        break;
    }
    case GR_MLANES: {
        uint32_t ln = ul_ui_ml_lane[ti] % UL_MLANES;
        uint32_t st = ul_ui_ml_step[ti] % NSTEP;
        ul_mlane_cfg_t *mc = &ul_mlane_cfg[ti];
        if (c == 0u)      ul_ui_ml_lane[ti] = (uint8_t)clamp((int32_t)ln + step, 0, UL_MLANES - 1);
        else if (c == 1u) ul_ui_ml_step[ti] = (uint16_t)clamp((int32_t)st + step, 0, NSTEP - 1);
        else if (c == 2u) ul_mlane_val[ti][ln][st] = (int8_t)clamp((int32_t)ul_mlane_val[ti][ln][st] + s * 4, -100, 100);
        else              mc->smooth[ln] = (uint8_t)clamp((int32_t)mc->smooth[ln] + s * 4, 0, 100);
        break;
    }
    case GR_SPICE: {
        ul_spice_t *sp = &ul_spice_cfg[ti];
        uint32_t ln = ul_ui_ml_lane[ti] % UL_MLANES;
        ul_mlane_cfg_t *mc = &ul_mlane_cfg[ti];
        if (c == 0u)      sp->spice = (uint8_t)clamp((int32_t)sp->spice + s * 4, 0, 100);
        else if (c == 1u) sp->dice_seed = (uint16_t)(ul_hash32(sp->dice_seed + 1u, ti, (uint32_t)(s > 0 ? 1 : 2)) & 16383u);
        else if (c == 2u) sp->locked = (uint8_t)(s > 0 ? 1u : 0u);
        else              mc->len[ln] = (uint16_t)clamp((int32_t)mc->len[ln] + step, 0, NSTEP);
        break;
    }
    }
    ui.force = 1;
}

static void ul_modseq_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h(), mid = h / 2;
    (void)c;
    cv_oy = 0;

    if (g == GR_SHAPER) {
        uint32_t tgt = ul_ui_shp_tgt[ti] & 1u;
        uint32_t nd = ul_ui_shp_node[ti] % UL_SHP_NODES;
        cv_text(8, 4, &AF_S, tgt ? "SHAPER LFO2" : "SHAPER LFO1", tc);
        cv_line(16, mid, 224, mid, T_DIM);
        int32_t px = 16, py = mid;
        for (i = 0; i <= 52u; i++) {
            uint32_t ph = (uint32_t)(((uint64_t)i * 0xFFFFFFFFu) / 52u);
            int32_t yv = ul_shaper_eval(ti, tgt, ph);
            int32_t x = 16 + (int32_t)(i * 208u / 52u);
            int32_t y = clamp(mid - (yv * (h / 2 - 16)) / 32767, 18, h - 8);
            if (i > 0u) cv_line(px, py, x, y, tc);
            px = x; py = y;
        }
        int32_t nx = 16 + (int32_t)(nd * 208u / UL_SHP_NODES);
        cv_frame(nx - 2, 18, 5, h - 26, T_ACCENT);
        return;
    }

    if (g == GR_MSEG) {
        const ul_mseg_t *cfg = &ul_mseg_cfg[ti];
        uint32_t pt = ul_ui_mseg_pt[ti] % UL_MSEG_PTS;
        cv_text(8, 4, &AF_S, "MSEG 8-PT", tc);
        cv_line(16, mid, 224, mid, T_DIM);
        int32_t px = 16, py = mid;
        for (i = 0; i < UL_MSEG_PTS; i++) {
            int32_t x = 16 + (int32_t)(i * 208u / (UL_MSEG_PTS - 1u));
            int32_t y = clamp(mid - ((int32_t)cfg->lvl[i] * (h / 2 - 16)) / 100, 18, h - 8);
            if (i > 0u) cv_line(px, py, x, y, tc);
            cv_rrect(x - 3, y - 3, 6, 6, 1, i == pt ? T_ACCENT : tc, T_SURF);
            px = x; py = y;
        }
        return;
    }

    if (g == GR_MLANES) {
        uint32_t ln = ul_ui_ml_lane[ti] % UL_MLANES;
        uint32_t cur = ul_ui_ml_step[ti] % NSTEP;
        uint32_t base_s = (cur / 16u) * 16u;
        cv_text(8, 4, &AF_S, "MOD LANES 512", tc);
        cv_line(12, mid, 228, mid, T_DIM);
        for (i = 0; i < 16u; i++) {
            uint32_t s_i = (base_s + i) % NSTEP;
            int32_t v = ul_mlane_val[ti][ln][s_i];
            int32_t bx = 14 + (int32_t)i * 13;
            int32_t py = mid - (v * (h / 2 - 16)) / 100;
            int32_t top = py < mid ? py : mid, bh = py < mid ? (mid - py) : (py - mid);
            if (bh < 2) bh = 2;
            cv_rrect(bx, top, 10, bh, 1, s_i == cur ? T_ACCENT : tc, s_i == ul_mlane_rt[ti].pos[ln] ? T_THEME : T_SURF);
        }
        return;
    }

    if (g == GR_SPICE) {
        const ul_spice_t *sp = &ul_spice_cfg[ti];
        cv_text(8, 4, &AF_S, "SPICE & DICE", tc);
        cv_frame(16, 24, 208, 16, T_DIM);
        int32_t sw = (int32_t)sp->spice * 204 / 100;
        if (sw > 2) cv_rrect(18, 26, sw, 12, 2, sp->locked ? T_ACCENT : tc, T_SURF);
        for (i = 0; i < 16u; i++) {
            uint32_t hv = ul_hash32(sp->dice_seed, i, ti);
            int32_t bh = sp->spice ? (int32_t)(((hv & 31u) * sp->spice) / 100u + 4u) : 3;
            int32_t bx = 16 + (int32_t)i * 13;
            cv_rrect(bx, h - 10 - bh, 9, bh, 1, tc, T_SURF);
        }
    }
}

#endif /* UNLEASHED_UL_MODSEQ_UI_C */
