/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Editor Command 97 (ED_MI): Mutable Instruments Clouds/Beads MI FX control/inspection.
 *   op 0: GET MIFX  [0]                              -> [0, pitch+24, dens, pos, freeze]
 *   op 1: SET MIFX  [1, pitch+24, dens, pos, freeze] -> [1, rc] */
#define ED_MI 97u

static int ed_mi_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t op;
    if (cmd != ED_MI)
        return 0;
    mifx_ensure_defaults();
    op = n ? a[0] : 127u;
    if (op == 0u) {
        ed_b(0u);
        ed_b((uint32_t)(mifx.pitch + 24));
        ed_b((uint32_t)mifx.dens);
        ed_b((uint32_t)mifx.pos);
        ed_b((uint32_t)mifx.freeze);
        return 1;
    }
    if (op == 1u) {
        uint32_t rc = (n < 5u || a[1] > 48u || a[2] > 127u || a[3] > 127u || a[4] > 1u) ? 1u : 0u;
        if (!rc) {
            mifx.pitch = (int8_t)((int32_t)a[1] - 24);
            mifx.dens = a[2];
            mifx.pos = a[3];
            mifx.freeze = a[4];
            ui.force = 1;
        }
        ed_b(1u);
        ed_b(rc);
        return 1;
    }
    ed_b(op);
    ed_b(1u);
    return 1;
}
