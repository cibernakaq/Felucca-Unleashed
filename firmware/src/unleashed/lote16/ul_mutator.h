/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Lote 16: Section-Wise Mutator + Smart FX/Env Explorer + 1-Step Undo Snapshot.
 */
#ifndef UL_MUTATOR_H
#define UL_MUTATOR_H

#include <stdint.h>

enum {
    UL_MUT_ALL = 0,
    UL_MUT_OSC = 1,
    UL_MUT_FLT = 2,
    UL_MUT_ENV = 3,
    UL_MUT_MOD = 4,
    UL_MUT_FX  = 5,
    UL_MUT_SECT_N = 6
};

static const char *const UL_MUT_NAMES[UL_MUT_SECT_N] = {
    "ALL", "OSC", "FLT", "ENV", "MOD", "FX"
};

static uint8_t ul_mut_sect;      /* active Mutator section (0..5) */
static uint8_t ul_mut_last_sect; /* last mutated section for UI badge */
static uint32_t ul_mut_count;    /* total mutations applied this session */

static int  ul_mut_undo_avail(uint32_t ti);
static void ul_mut_snapshot(uint32_t ti);
static int  ul_mut_undo(void);
static void ul_mut_step_sect(int32_t dir);
static void ul_mut_apply(track_t *t, int16_t *dst, const int16_t *ref, uint32_t sect, uint32_t amt_127, int wild);

#endif /* UL_MUTATOR_H */
