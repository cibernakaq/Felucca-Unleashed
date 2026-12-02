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

static void ul_dual_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK;
    const ul_dual_trk_t *cfg = &ul_dual_cfg[ti];
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h();
    (void)c;
    cv_oy = 0;

    if (g == GR_DUAL_A) {
        cv_text(8, 4, &AF_S, "TRUE DUAL ENGINE A+B", tc);
        cv_rrect(16, 26, 72, 26, 4, T_TEXT, T_SURF);
        cv_text(32, 34, &AF_S, "ENG A", T_TEXT);
        cv_rrect(152, 26, 72, 26, 4, cfg->eng ? T_ACCENT : T_DIM, T_SURF);
        cv_text(168, 34, &AF_S, DUAL_ENG_NAMES[cfg->eng % DU_ENG_N], cfg->eng ? tc : T_DIM);
        cv_line(88, 39, 152, 39, cfg->eng ? tc : T_DIM);
        cv_frame(96, 31, 48, 16, T_BG);
        cv_text(102, 34, &AF_S, DUAL_TOPO_NAMES[cfg->topo % DTOPO_N], T_ACCENT);
        /* Live mix balance gauge */
        cv_frame(16, h - 24, 208, 12, T_DIM);
        int32_t mw = (int32_t)cfg->mix * 204 / 100;
        if (mw > 0 && cfg->eng) cv_rrect(18, h - 22, mw, 8, 1, T_ACCENT, tc);
        return;
    }

    if (g == GR_DUAL_B) {
        cv_text(8, 4, &AF_S, "DUAL PITCH & XMOD", tc);
        int32_t lvl = (int32_t)ul_dual_telem[ti] * (h - 38) / 32767;
        cv_frame(16, 26, 208, h - 38, T_DIM);
        if (lvl > 2) cv_rrect(20, h - 14 - lvl, 42, lvl, 2, T_ACCENT, tc);
        int32_t xm = (int32_t)cfg->xmod * (h - 38) / 100;
        if (xm > 2) cv_rrect(80, h - 14 - xm, 42, xm, 2, tc, T_SURF);
        int32_t co = ((int32_t)cfg->coarse + 24) * (h - 38) / 48;
        if (co > 2) cv_rrect(140, h - 14 - co, 42, co, 2, T_THEME, T_SURF);
    }
}

#endif /* UNLEASHED_UL_DUAL_UI_C */
