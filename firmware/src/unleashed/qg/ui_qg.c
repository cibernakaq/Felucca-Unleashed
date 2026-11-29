/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * UI handler for Quantum GammaWave FX > DLY 2 page (GR_QGDLY). */
#ifndef UNLEASHED_QG_UI_H
#define UNLEASHED_QG_UI_H

static int qgu_card(uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    static const char *const L[4] = {"MODE", "PITCH", "SPRAY", "WIDE"};
    *lb = L[c & 3u];
    *unit = "";
    switch (c & 3u) {
    case 0u: {
        int32_t m = qgd_mode();
        str_cpy(val, N_QGDMODE[m & 3], 7);
        *ratio = (m * 1000) / 3;
        return 1;
    }
    case 1u: {
        int32_t p = qgd_pitch();
        if (p > 0) {
            char t[8];
            fmt_int(t, p);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        } else {
            fmt_int(val, p);
        }
        *unit = "st";
        *ratio = ((p + 12) * 1000) / 24;
        return 1;
    }
    case 2u: {
        int32_t sp = qgd_spray();
        fmt_int(val, (sp * 100 + 63) / 127);
        *unit = "%";
        *ratio = (sp * 1000) / 127;
        return 1;
    }
    default: {
        int32_t wd = qgd_wide();
        fmt_int(val, (wd * 100 + 63) / 127);
        *unit = "%";
        *ratio = (wd * 1000) / 127;
        return 1;
    }
    }
}

static void qgu_knob(uint32_t c, int32_t s)
{
    int32_t mode = qgd_mode(), pitch = qgd_pitch(), spray = qgd_spray(), wide = qgd_wide();
    if (!s)
        return;
    switch (c & 3u) {
    case 0u:
        mode = clamp(mode + (s > 0 ? 1 : -1), 0, 3);
        break;
    case 1u:
        pitch = clamp(pitch + s, -12, 12);
        break;
    case 2u: {
        int32_t q = clamp(((spray * 15 + 63) / 127) + s, 0, 15);
        spray = (q * 127) / 15;
        break;
    }
    default: {
        int32_t q = clamp(((wide * 15 + 63) / 127) + s, 0, 15);
        wide = (q * 127) / 15;
        break;
    }
    }
    qgd_set(mode, pitch, spray, wide);
    ui.force = 1;
}

#endif /* UNLEASHED_QG_UI_H */
