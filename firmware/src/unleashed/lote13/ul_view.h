/* SPDX-License-Identifier: GPL-3.0-only
 * Lote UI-1 / UI-2: Dual UI Density Mode (STD 1x4 / DETAIL 2x4) & Widescreen Runtime Geometry (`fb1`).
 * Isolates screen and panel layout coordinates into `ul_lay` so 240x240 classic/dense views
 * and dynamic rectangular hosts (e.g. 480x272 WIDE) share a single unified rendering path.
 */
#ifndef UL_VIEW_H
#define UL_VIEW_H

#include <stdint.h>

enum {
    UL_VIEW_STD    = 0,
    UL_VIEW_DETAIL = 1,
    UL_VIEW_WIDE   = 2
};

typedef struct {
    uint16_t host_w, host_h;
    uint16_t scr_w, scr_h;
    uint16_t head_h, foot_y, foot_h;
    uint16_t card_x, card_y, card_h;
    uint16_t card2_x, card2_y, card2_h;
    uint16_t graph_x, graph_y, graph_w, graph_h;
    uint8_t  view_mode;
    uint8_t  cols_per_row;
    uint8_t  rows_shown;
    uint8_t  comp_page;
} ul_layout_t;

static ul_layout_t ul_lay;
static uint8_t ul_fb1_host;
static uint16_t ul_wide_w, ul_wide_h;

static int      ul_view_on(void);
static int      ul_view_wide(void);
static int      ul_view_dense_active(void);
static uint32_t ul_companion_page(uint32_t pg_idx);
static void     ul_lay_sync(void);
static void     ul_view_set(uint32_t on);
static void     ul_view_toggle(void);
static int32_t  ul_fb_resize(int32_t w, int32_t h);

#endif
