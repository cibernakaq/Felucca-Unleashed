/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * UI handler for Mutable Instruments FX > MI FX page (GR_MIFX):
 *   KNOB 1: PITCH (-24..+24 st)
 *   KNOB 2: DENS  (0..100%)
 *   KNOB 3: POS   (0..100%)
 *   KNOB 4: FREZ  (OFF / ON) */
#ifndef UNLEASHED_MI_UI_H
#define UNLEASHED_MI_UI_H

static int mifxu_card(uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    static const char *const L[4] = {"PITCH", "DENS", "POS", "FREZ"};
    mifx_ensure_defaults();
    *lb = L[c & 3u];
    *unit = "";
    switch (c & 3u) {
    case 0u: {
        int32_t p = mifx.pitch;
        if (p > 0) {
            char t[8];
            fmt_int(t, p);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        } else {
            fmt_int(val, p);
        }
        *unit = "st";
        *ratio = ((p + 24) * 1000) / 48;
        return 1;
    }
    case 1u: {
        int32_t d = mifx.dens;
        fmt_int(val, (d * 100 + 63) / 127);
        *unit = "%";
        *ratio = (d * 1000) / 127;
        return 1;
    }
    case 2u: {
        int32_t pos = mifx.pos;
        fmt_int(val, (pos * 100 + 63) / 127);
        *unit = "%";
        *ratio = (pos * 1000) / 127;
        return 1;
    }
    default: {
        str_cpy(val, mifx.freeze ? "ON" : "OFF", 7);
        *ratio = mifx.freeze ? 1000 : 0;
        return 1;
    }
    }
}

static void mifxu_knob(uint32_t c, int32_t s)
{
    mifx_ensure_defaults();
    if (!s)
        return;
    switch (c & 3u) {
    case 0u:
        mifx.pitch = (int8_t)clamp((int32_t)mifx.pitch + s, -24, 24);
        break;
    case 1u:
        mifx.dens = (uint8_t)clamp((int32_t)mifx.dens + s * 2, 0, 127);
        break;
    case 2u:
        mifx.pos = (uint8_t)clamp((int32_t)mifx.pos + s * 2, 0, 127);
        break;
    default:
        mifx.freeze = (uint8_t)(s > 0 ? 1u : 0u);
        break;
    }
    ui.force = 1;
}

#endif /* UNLEASHED_MI_UI_H */
