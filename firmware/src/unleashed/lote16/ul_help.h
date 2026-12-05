/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Lote 16 / Wave 1-4: Contextual 480x360 Help Overlay (Engine Guide, FX Chain, Page & Keys).
 */
#ifndef UL_HELP_H
#define UL_HELP_H

#include <stdint.h>

enum {
    UL_HELP_TAB_ENG  = 0,
    UL_HELP_TAB_FX   = 1,
    UL_HELP_TAB_PAGE = 2,
    UL_HELP_TAB_N    = 3
};

static uint8_t ul_help_active;
static uint8_t ul_help_tab;
static uint8_t ul_help_scroll;

static int  ul_help_on(void);
static void ul_help_open(uint32_t tab);
static void ul_help_close(void);
static void ul_help_toggle(void);
static void ul_help_draw(void);

#endif /* UL_HELP_H */
