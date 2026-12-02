/* SPDX-License-Identifier: GPL-3.0-only
 * Lote UI-1: Dual UI Density Mode (STD 1x4 / DETAIL 2x4) & Runtime Layout Geometry.
 * Isolates screen and panel layout coordinates into a single runtime struct (`ul_lay`)
 * so 240x240 dense views and future widescreen / SBC display targets share one path.
 */
#ifndef UL_VIEW_H
#define UL_VIEW_H

#include <stdint.h>

enum {
    UL_VIEW_STD    = 0,
    UL_VIEW_DETAIL = 1,
    UL_VIEW_WIDE   = 2   /* reserved for future >240px rectangular hosts / Raspberry Pi 5 */
};

typedef struct {
    uint16_t scr_w, scr_h;
    uint16_t head_h, foot_y, foot_h;
    uint16_t card_y, card_h;
    uint16_t card2_y, card2_h;
    uint16_t graph_y, graph_h;
    uint8_t  view_mode;
    uint8_t  cols_per_row;
    uint8_t  rows_shown;
    uint8_t  comp_page;
} ul_layout_t;

static ul_layout_t ul_lay;

static int      ul_view_on(void);
static int      ul_view_dense_active(void);
static uint32_t ul_companion_page(uint32_t pg_idx);
static void     ul_lay_sync(void);
static void     ul_view_set(uint32_t on);
static void     ul_view_toggle(void);

#endif
