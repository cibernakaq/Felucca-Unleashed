/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 04 UI Pages:
 *   - GR_DUAL_A (EDIT > DUAL ENG): ENG B, TOPO, MIX, SHAPE
 *   - GR_DUAL_B (EDIT > DUAL MOD): COARSE, FINE, XMOD, ENV->B */
#ifndef UNLEASHED_UL_DUAL_UI_C
#define UNLEASHED_UL_DUAL_UI_C

static const char *const DUAL_ENG_NAMES[DU_ENG_N] = {
    "OFF", "VA", "WTBL", "FM2", "PLCK", "PRSM", "SAWS", "NOIS"
};
static const char *const DUAL_TOPO_NAMES[DTOPO_N] = {
    "LYR", "FLTFM", "XFM", "WRPS", "VLKY"
};

static int ul_dual_ui_page(uint32_t g)
{
    return g == GR_DUAL_A || g == GR_DUAL_B;
}

static int ul_dual_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    const ul_dual_trk_t *cfg = &ul_dual_cfg[ti];
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;

    if (g == GR_DUAL_A) {
        if (c == 0u) {
            *lb = "ENG B";
            str_cpy(val, DUAL_ENG_NAMES[cfg->eng % DU_ENG_N], 7);
            *ratio = (int32_t)cfg->eng * 1000 / (DU_ENG_N - 1u);
            return cfg->eng != DU_OFF;
        }
        if (c == 1u) {
            *lb = "TOPO";
            str_cpy(val, DUAL_TOPO_NAMES[cfg->topo % DTOPO_N], 7);
            *ratio = (int32_t)cfg->topo * 1000 / (DTOPO_N - 1u);
            return cfg->eng != DU_OFF;
        }
        if (c == 2u) {
            *lb = "MIX";
            fmt_int(val, cfg->mix);
            *ratio = (int32_t)cfg->mix * 10;
            return cfg->eng != DU_OFF && cfg->mix != 0u;
        }
        *lb = "SHP";
        fmt_int(val, cfg->shape);
        *ratio = (int32_t)cfg->shape * 10;
        return cfg->eng != DU_OFF;
    }

    if (g == GR_DUAL_B) {
        if (c == 0u) {
            *lb = "COAR";
            duell_fmt_signed(val, cfg->coarse);
            *ratio = ((int32_t)cfg->coarse + 24) * 1000 / 48;
            return cfg->coarse != 0;
        }
        if (c == 1u) {
            *lb = "FINE";
            duell_fmt_signed(val, cfg->fine);
            *ratio = ((int32_t)cfg->fine + 50) * 10;
            return cfg->fine != 0;
        }
        if (c == 2u) {
            *lb = "XMOD";
            fmt_int(val, cfg->xmod);
            *ratio = (int32_t)cfg->xmod * 10;
            return cfg->xmod != 0u;
        }
        *lb = "ENV B";
        duell_fmt_signed(val, cfg->env_amt);
        *ratio = ((int32_t)cfg->env_amt + 100) * 5;
        return cfg->env_amt != 0;
    }
    return 0;
}

static void ul_dual_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_dual_trk_t *cfg = &ul_dual_cfg[ti];
    if (!s) return;

    if (g == GR_DUAL_A) {
        if (c == 0u) {
            uint8_t prev = cfg->eng;
            cfg->eng = (uint8_t)clamp((int32_t)cfg->eng + (s > 0 ? 1 : -1), 0, DU_ENG_N - 1u);
            if (prev == DU_OFF && cfg->eng != DU_OFF && cfg->mix == 0u)
                cfg->mix = 50u;
        } else if (c == 1u) {
            cfg->topo = (uint8_t)clamp((int32_t)cfg->topo + (s > 0 ? 1 : -1), 0, DTOPO_N - 1u);
        } else if (c == 2u) {
            cfg->mix = (uint8_t)clamp((int32_t)cfg->mix + s * 2, 0, 100);
        } else {
            cfg->shape = (uint8_t)clamp((int32_t)cfg->shape + s * 2, 0, 100);
        }
    } else if (g == GR_DUAL_B) {
        if (c == 0u)      cfg->coarse  = (int8_t)clamp((int32_t)cfg->coarse + (s > 0 ? 1 : -1), -24, 24);
        else if (c == 1u) cfg->fine    = (int8_t)clamp((int32_t)cfg->fine + s * 2, -50, 50);
        else if (c == 2u) cfg->xmod    = (uint8_t)clamp((int32_t)cfg->xmod + s * 2, 0, 100);
        else              cfg->env_amt = (int8_t)clamp((int32_t)cfg->env_amt + s * 3, -100, 100);
    }
    ui.force = 1;
}

static void dual_draw_wave(int32_t x, int32_t y, int32_t w, int32_t hh, uint32_t eng_mode, uint32_t shp, uint16_t col, uint16_t bg)
{
    int32_t cy = y + hh / 2, amp = (hh - 8) / 2, i, px = x, py = cy;
    cv_rrect(x, y, w, hh, 3, bg, T_SURF);
    cv_line(x + 2, cy, x + w - 3, cy, T_LINE);
    if (amp < 3) amp = 3;
    for (i = 0; i < w - 4; i++) {
        uint32_t ph = (uint32_t)((i * 256) / (w > 5 ? w - 5 : 1));
        int32_t s = 0;
        if (eng_mode == 0u) {
            s = (i & 4) ? 0 : 0;
        } else if (eng_mode == DU_VA) {
            int32_t pw = 128 + ((int32_t)shp - 50) * 90 / 50;
            int32_t sq = (int32_t)(ph & 255u) < pw ? 120 : -120;
            int32_t sw = (int32_t)(ph & 255u) - 128;
            s = (sq * (int32_t)shp + sw * (100 - (int32_t)shp)) / 100;
        } else if (eng_mode == DU_WTBL) {
            uint32_t a1 = (ph * 2u) & 1023u, a2 = (ph * (3u + (shp >> 4))) & 1023u;
            s = (sine_i(a1 << 22) * 80 + sine_i(a2 << 22) * 48) >> 15;
        } else if (eng_mode == DU_FM2) {
            int32_t mod = (sine_i(((ph * 3u) & 255u) << 24) * (int32_t)(20 + shp * 2)) >> 15;
            s = sine_i((uint32_t)(((int32_t)(ph * 2u) + mod) << 24)) >> 8;
        } else if (eng_mode == DU_PLUCK) {
            int32_t env = 128 - (i * 105) / (w > 4 ? w - 4 : 1);
            s = (sine_i((ph * (3u + (shp >> 5))) << 24) * env) >> 15;
        } else if (eng_mode == DU_PRISM) {
            int32_t a = sine_i((ph * 2u) << 24) >> 9;
            int32_t b = sine_i((ph * 5u + shp) << 24) >> 10;
            s = a + b;
        } else if (eng_mode == DU_SAWS) {
            int32_t s1 = (int32_t)((ph * 2u) & 255u) - 128;
            int32_t s2 = (int32_t)(((ph * 2u) + (shp >> 1)) & 255u) - 128;
            s = (s1 + s2) * 58 / 128;
        } else {
            uint32_t r = (uint32_t)(i * 1103515245u + 12345u + shp * 31u);
            s = ((int32_t)((r >> 16) & 255u) - 128) * 90 / 128;
        }
        int32_t ny = cy - clamp(s * amp / 128, -amp, amp);
        int32_t nx = x + 2 + i;
        if (i > 0) cv_line_t(px, py, nx, ny, col, 2);
        px = nx; py = ny;
    }
}

static void ul_dual_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK;
    const ul_dual_trk_t *cfg = &ul_dual_cfg[ti];
    uint16_t tc = T_TRK(ti), bc = cfg->eng ? T_ACCENT : T_DIM;
    int32_t h = (int32_t)graph_h();
    (void)c;
    cv_oy = 0;

    if (g == GR_DUAL_A) {
        const char *enm = ENGINES[TSEL->eng_req % NENGINES]->name;
        int32_t box_h = h - 50;
        if (box_h < 34) box_h = 34;

        /* Top bar: engine badges + status label */
        cv_rrect(8, 3, 78, 15, 3, T_SURF, T_BG);
        cv_frame(8, 3, 78, 15, T_THEME);
        cv_text_in(8, 3 + CAP_IN(S, 15), 78, &AF_S, enm, T_THEME, T_SURF);

        cv_text_in(88, 3 + CAP_IN(S, 15), 64, &AF_S, cfg->eng ? "DUAL" : "SOLO A",
                   cfg->eng ? T_ACCENT : T_DIM, T_BG);

        cv_rrect(154, 3, 78, 15, 3, cfg->eng ? T_THEME : T_RAISE, T_BG);
        cv_text_in(154, 3 + CAP_IN(S, 15), 78, &AF_S, DUAL_ENG_NAMES[cfg->eng % DU_ENG_N],
                   cfg->eng ? T_INK : T_DIM, cfg->eng ? T_THEME : T_RAISE);

        /* Dual live waveform scopes */
        dual_draw_wave(8, 21, 78, box_h, DU_SAWS, 36u, T_THEME, T_BG);
        cv_frame(8, 21, 78, box_h, T_THEME);
        dual_draw_wave(154, 21, 78, box_h, cfg->eng, cfg->shape, bc, T_BG);
        cv_frame(154, 21, 78, box_h, bc);

        /* Center topology router between ENG A and ENG B */
        int32_t my = 21 + box_h / 2;
        cv_line_t(87, my, 97, my, T_THEME, 2);
        cv_line_t(143, my, 153, my, bc, 2);
        cv_rrect(97, my - 16, 46, 32, 4, T_SURF, T_BG);
        cv_frame(97, my - 16, 46, 32, bc);
        cv_text_in(97, my - 13, 46, &AF_S, DUAL_TOPO_NAMES[cfg->topo % DTOPO_N], bc, T_SURF);
        {
            const char *sym = cfg->topo == DTOPO_LAYER ? "A + B" : cfg->topo == DTOPO_FLTFM ? "B->FLT"
                            : cfg->topo == DTOPO_XFM ? "B<>PM" : cfg->topo == DTOPO_WARPS ? "WARP X" : "VEL/KY";
            cv_text_in(97, my + 2, 46, &AF_S, sym, T_MID, T_SURF);
        }

        /* Bottom crossfade balance gauge */
        int32_t gy = h - 22;
        cv_text(8, gy, &AF_S, "A", T_THEME);
        cv_text_r(232, gy, &AF_S, "B", bc, T_BG);
        cv_rrect(22, gy + 1, 196, 10, 3, T_SURF, T_BG);
        cv_frame(22, gy + 1, 196, 10, T_LINE);
        if (cfg->eng) {
            int32_t split_x = 24 + (int32_t)cfg->mix * 190 / 100;
            if (split_x > 26) cv_rrect(24, gy + 3, split_x - 24, 6, 2, ux_mix(T_BG, T_THEME, 65), T_SURF);
            if (214 - split_x > 2) cv_rrect(split_x, gy + 3, 214 - split_x, 6, 2, ux_mix(T_BG, bc, 75), T_SURF);
            cv_rect(split_x - 1, gy, 3, 12, T_TEXT);
        }
        return;
    }

    if (g == GR_DUAL_B) {
        int32_t bh = h - 38;
        if (bh < 32) bh = 32;
        cv_text(8, 3, &AF_S, "ENG B VOICE TELEMETRY & MOD", tc);
        /* 3 framed columns: Level | Pitch Offset | XMOD + ENV */
        cv_rrect(8, 20, 68, bh, 3, T_BG, T_SURF);
        cv_frame(8, 20, 68, bh, T_LINE);
        int32_t lvl = clamp((int32_t)ul_dual_telem[ti] * (bh - 16) / 32767, 0, bh - 16);
        if (lvl > 1) cv_rrect(14, 20 + bh - 4 - lvl, 56, lvl, 2, bc, T_BG);
        cv_text_in(8, 22, 68, &AF_S, "OUT B", T_MID, T_BG);

        cv_rrect(84, 20, 72, bh, 3, T_BG, T_SURF);
        cv_frame(84, 20, 72, bh, T_LINE);
        cv_text_in(84, 22, 72, &AF_S, "PITCH", T_MID, T_BG);
        {
            int32_t mid_x = 120, bar_y = 20 + bh / 2;
            int32_t px = ((int32_t)cfg->coarse * 26) / 24 + ((int32_t)cfg->fine * 6) / 50;
            px = clamp(px, -30, 30);
            cv_line(90, bar_y, 150, bar_y, T_LINE);
            cv_rect(mid_x, bar_y - 6, 1, 12, T_DIM);
            if (px >= 0) cv_rrect(mid_x, bar_y - 3, px < 2 ? 2 : px, 6, 1, T_THEME, T_BG);
            else         cv_rrect(mid_x + px, bar_y - 3, (-px) < 2 ? 2 : -px, 6, 1, T_THEME, T_BG);
        }

        cv_rrect(164, 20, 68, bh, 3, T_BG, T_SURF);
        cv_frame(164, 20, 68, bh, T_LINE);
        cv_text_in(164, 22, 68, &AF_S, "XMOD/EV", T_MID, T_BG);
        int32_t xm = clamp((int32_t)cfg->xmod * (bh - 16) / 100, 0, bh - 16);
        int32_t ev = clamp((abs((int32_t)cfg->env_amt)) * (bh - 16) / 100, 0, bh - 16);
        if (xm > 1) cv_rrect(170, 20 + bh - 4 - xm, 24, xm, 2, tc, T_BG);
        if (ev > 1) cv_rrect(200, 20 + bh - 4 - ev, 24, ev, 2, T_THEME, T_BG);
    }
}

#endif /* UNLEASHED_UL_DUAL_UI_C */
