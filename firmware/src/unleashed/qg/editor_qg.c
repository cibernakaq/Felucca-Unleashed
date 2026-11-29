/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Editor Command 96 (ED_QG): Quantum GammaWave DLY 2 & PFX control/inspection.
 *   op 0: GET DLY2  [0]                           -> [0, mode, pitch+12, spray, wide]
 *   op 1: SET DLY2  [1, mode, pitch+12, spray, wide] -> [1, rc]
 *   op 2: SET PFX   [2, lo7, mid7, hi7]           -> [2, 0]   (test/controller trigger for PF_*) */
#define ED_QG 96u

static int ed_qg_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t op;
    if (cmd != ED_QG)
        return 0;
    op = n ? a[0] : 127u;
    if (op == 0u) {
        ed_b(0u);
        ed_b((uint32_t)qgd_mode());
        ed_b((uint32_t)(qgd_pitch() + 12));
        ed_b((uint32_t)qgd_spray());
        ed_b((uint32_t)qgd_wide());
        return 1;
    }
    if (op == 1u) {
        uint32_t rc = (n < 5u || a[1] > 3u || a[2] > 24u) ? 1u : 0u;
        if (!rc) {
            qgd_set((int32_t)a[1], (int32_t)a[2] - 12, (int32_t)a[3], (int32_t)a[4]);
            ui.force = 1;
        }
        ed_b(1u);
        ed_b(rc);
        return 1;
    }
    if (op == 2u && n >= 5u) {
        uint32_t mask = (uint32_t)(a[1] & 127u) | ((uint32_t)(a[2] & 127u) << 7) |
                        ((uint32_t)(a[3] & 127u) << 14) | ((uint32_t)(a[4] & 127u) << 21);
        perf_held = mask;
        ed_b(2u);
        ed_b(0u);
        return 1;
    }
    ed_b(op);
    ed_b(1u);
    return 1;
}
