/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * UI handler for Generative Sequencer pages (SEQ > GEN & SEQ > GEN 2):
 *   GR_GEN  (page2 = 0): GEN | (MAP X / DEJA / DENS / PROG) | (MAP Y / BIAS / ACC / DENS) | (FILL / SEED)
 *   GR_GEN2 (page2 = 1): (CHAOS / STEPS / SLIDE / OCT) | (-- / -- / OCT / SCOPE) | -- | GO */
#ifndef UNLEASHED_UI_GEN_H
#define UNLEASHED_UI_GEN_H

static int sgenu_card(int page2, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    sgen_ensure_defaults();
    *unit = "";
    *ratio = -1;
    val[0] = 0;

    if (!page2) {
        switch (c & 3u) {
        case 0u:
            *lb = "GEN";
            str_cpy(val, N_SGEN[sgen.mode % SGEN_N], 7);
            *ratio = (int32_t)((sgen.mode % SGEN_N) * 1000u / (SGEN_N - 1u));
            return 1;
        case 1u:
            if (sgen.mode == SGEN_GRIDS) {
                *lb = "MAP X";
                fmt_int(val, ((int32_t)sgen.g_x * 100 + 63) / 127);
                *unit = "%";
                *ratio = ((int32_t)sgen.g_x * 1000) / 127;
            } else if (sgen.mode == SGEN_MARBL) {
                *lb = "DEJA";
                fmt_int(val, ((int32_t)sgen.m_deja * 100 + 63) / 127);
                *unit = "%";
                *ratio = ((int32_t)sgen.m_deja * 1000) / 127;
            } else if (sgen.mode == SGEN_TB3PO) {
                *lb = "DENS";
                fmt_int(val, sgen.t_dens);
                *unit = "%";
                *ratio = ((int32_t)sgen.t_dens * 1000) / 100;
            } else {
                *lb = "PROG";
                str_cpy(val, N_HPROG[sgen.h_prog % 6u], 7);
                *ratio = (int32_t)((sgen.h_prog % 6u) * 1000u / 5u);
            }
            return 1;
        case 2u:
            if (sgen.mode == SGEN_GRIDS) {
                *lb = "MAP Y";
                fmt_int(val, ((int32_t)sgen.g_y * 100 + 63) / 127);
                *unit = "%";
                *ratio = ((int32_t)sgen.g_y * 1000) / 127;
            } else if (sgen.mode == SGEN_MARBL) {
                *lb = "BIAS";
                fmt_int(val, ((int32_t)sgen.m_bias * 100 + 63) / 127);
                *unit = "%";
                *ratio = ((int32_t)sgen.m_bias * 1000) / 127;
            } else if (sgen.mode == SGEN_TB3PO) {
                *lb = "ACC";
                fmt_int(val, sgen.t_acc);
                *unit = "%";
                *ratio = ((int32_t)sgen.t_acc * 1000) / 100;
            } else {
                *lb = "DENS";
                fmt_int(val, ((int32_t)sgen.h_dens * 100 + 63) / 127);
                *unit = "%";
                *ratio = ((int32_t)sgen.h_dens * 1000) / 127;
            }
            return 1;
        default:
            if (sgen.mode == SGEN_GRIDS) {
                *lb = "FILL";
                fmt_int(val, ((int32_t)sgen.g_fill * 100 + 63) / 127);
                *unit = "%";
                *ratio = ((int32_t)sgen.g_fill * 1000) / 127;
            } else if (sgen.mode == SGEN_MARBL) {
                *lb = "SEED";
                fmt_int(val, sgen.m_seed);
                *ratio = ((int32_t)sgen.m_seed * 1000) / 127;
            } else if (sgen.mode == SGEN_TB3PO) {
                *lb = "SEED";
                fmt_int(val, sgen.t_seed);
                *ratio = ((int32_t)sgen.t_seed * 1000) / 127;
            } else {
                *lb = "SEED";
                fmt_int(val, sgen.h_seed);
                *ratio = ((int32_t)sgen.h_seed * 1000) / 127;
            }
            return 1;
        }
    }

    /* SEQ > GEN 2 */
    switch (c & 3u) {
    case 0u:
        if (sgen.mode == SGEN_GRIDS) {
            *lb = "CHAOS";
            fmt_int(val, ((int32_t)sgen.g_chaos * 100 + 63) / 127);
            *unit = "%";
            *ratio = ((int32_t)sgen.g_chaos * 1000) / 127;
        } else if (sgen.mode == SGEN_MARBL) {
            *lb = "STEPS";
            fmt_int(val, ((int32_t)sgen.m_steps * 100 + 63) / 127);
            *unit = "%";
            *ratio = ((int32_t)sgen.m_steps * 1000) / 127;
        } else if (sgen.mode == SGEN_TB3PO) {
            *lb = "SLIDE";
            fmt_int(val, sgen.t_slide);
            *unit = "%";
            *ratio = ((int32_t)sgen.t_slide * 1000) / 100;
        } else {
            *lb = "OCT";
            fmt_int(val, sgen.h_oct);
            *ratio = ((int32_t)(sgen.h_oct - 1) * 1000) / 4;
        }
        return 1;
    case 1u:
        if (sgen.mode == SGEN_TB3PO) {
            *lb = "OCT";
            fmt_int(val, sgen.t_oct);
            *ratio = ((int32_t)(sgen.t_oct - 1) * 1000) / 2;
            return 1;
        }
        if (sgen.mode == SGEN_HARM) {
            *lb = "SCOPE";
            str_cpy(val, sgen.h_all ? "ALL" : "TRK", 7);
            *ratio = sgen.h_all ? 1000 : 0;
            return 1;
        }
        *lb = "--";
        str_cpy(val, "--", 7);
        return 0;
    case 2u:
        *lb = "--";
        str_cpy(val, "--", 7);
        return 0;
    default:
        *lb = "APPLY";
        str_cpy(val, "GO", 7);
        *ratio = 1000;
        return 1;
    }
}

static void sgenu_knob(int page2, uint32_t c, int32_t s)
{
    sgen_ensure_defaults();
    if (!s)
        return;

    if (!page2) {
        switch (c & 3u) {
        case 0u:
            sgen.mode = (uint8_t)clamp((int32_t)sgen.mode + (s > 0 ? 1 : -1), 0, SGEN_N - 1);
            break;
        case 1u:
            if (sgen.mode == SGEN_GRIDS)
                sgen.g_x = (uint8_t)clamp((int32_t)sgen.g_x + s * 2, 0, 127);
            else if (sgen.mode == SGEN_MARBL)
                sgen.m_deja = (uint8_t)clamp((int32_t)sgen.m_deja + s * 2, 0, 127);
            else if (sgen.mode == SGEN_TB3PO)
                sgen.t_dens = (uint8_t)clamp((int32_t)sgen.t_dens + s * 2, 5, 100);
            else
                sgen.h_prog = (uint8_t)clamp((int32_t)sgen.h_prog + (s > 0 ? 1 : -1), 0, 5);
            break;
        case 2u:
            if (sgen.mode == SGEN_GRIDS)
                sgen.g_y = (uint8_t)clamp((int32_t)sgen.g_y + s * 2, 0, 127);
            else if (sgen.mode == SGEN_MARBL)
                sgen.m_bias = (uint8_t)clamp((int32_t)sgen.m_bias + s * 2, 0, 127);
            else if (sgen.mode == SGEN_TB3PO)
                sgen.t_acc = (uint8_t)clamp((int32_t)sgen.t_acc + s * 2, 0, 100);
            else
                sgen.h_dens = (uint8_t)clamp((int32_t)sgen.h_dens + s * 2, 16, 127);
            break;
        default:
            if (sgen.mode == SGEN_GRIDS)
                sgen.g_fill = (uint8_t)clamp((int32_t)sgen.g_fill + s * 2, 0, 127);
            else if (sgen.mode == SGEN_MARBL)
                sgen.m_seed = (uint8_t)clamp((int32_t)sgen.m_seed + s, 1, 127);
            else if (sgen.mode == SGEN_TB3PO)
                sgen.t_seed = (uint8_t)clamp((int32_t)sgen.t_seed + s, 1, 127);
            else
                sgen.h_seed = (uint8_t)clamp((int32_t)sgen.h_seed + s, 1, 127);
            break;
        }
    } else {
        switch (c & 3u) {
        case 0u:
            if (sgen.mode == SGEN_GRIDS)
                sgen.g_chaos = (uint8_t)clamp((int32_t)sgen.g_chaos + s * 2, 0, 127);
            else if (sgen.mode == SGEN_MARBL)
                sgen.m_steps = (uint8_t)clamp((int32_t)sgen.m_steps + s * 2, 0, 127);
            else if (sgen.mode == SGEN_TB3PO)
                sgen.t_slide = (uint8_t)clamp((int32_t)sgen.t_slide + s * 2, 0, 100);
            else
                sgen.h_oct = (uint8_t)clamp((int32_t)sgen.h_oct + (s > 0 ? 1 : -1), 1, 5);
            break;
        case 1u:
            if (sgen.mode == SGEN_TB3PO)
                sgen.t_oct = (uint8_t)clamp((int32_t)sgen.t_oct + (s > 0 ? 1 : -1), 1, 3);
            else if (sgen.mode == SGEN_HARM)
                sgen.h_all = (uint8_t)(s > 0 ? 1u : 0u);
            else
                return;
            break;
        case 2u:
            return;
        default:
            /* APPLY / GO: bump seed/variation and regenerate */
            if (sgen.mode == SGEN_GRIDS)
                sgen.g_chaos = (uint8_t)((sgen.g_chaos + 7u) & 127u);
            else if (sgen.mode == SGEN_MARBL)
                sgen.m_seed = (uint8_t)(((sgen.m_seed % 126u) + 1u));
            else if (sgen.mode == SGEN_TB3PO)
                sgen.t_seed = (uint8_t)(((sgen.t_seed % 126u) + 1u));
            else
                sgen.h_seed = (uint8_t)(((sgen.h_seed % 126u) + 1u));
            break;
        }
    }

    sgen_apply(TSEL);
    ui.force = 1;
}

#endif /* UNLEASHED_UI_GEN_H */
