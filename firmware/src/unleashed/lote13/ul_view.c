/* SPDX-License-Identifier: GPL-3.0-only
 * Lote UI-1: Dual UI Density Mode (STD 1x4 / DETAIL 2x4) & Runtime Layout Geometry.
 */
#ifndef UL_VIEW_C
#define UL_VIEW_C

static int ul_view_on(void)
{
    return (ui_ul_prefs & UL_PREF_DETAIL) != 0u;
}

static int ul_graph_exempt(uint32_t g)
{
    return g == GR_BROWSE || g == GR_SLOTS || g == GR_USER || g == GR_PATS ||
           g == GR_SONG || g == GR_ROLL || g == GR_SLICES || g == GR_EVENTS ||
           g == GR_BFIND || g == GR_PARTS || g == GR_PARTS2 || g == GR_FILES ||
           g == GR_MORPH;
}

static uint32_t ul_companion_page(uint32_t pg_idx)
{
    uint32_t fam, off, cand;
    if (pg_idx >= NPAGES)
        return pg_idx;
    if (ul_graph_exempt(PAGES[pg_idx].graph))
        return pg_idx;
    fam = PAGES[pg_idx].fam;
    for (off = 1u; off < NPAGES; off++) {
        cand = (pg_idx + off) % NPAGES;
        if (PAGES[cand].fam == fam && page_visible(cand) &&
            !ul_graph_exempt(PAGES[cand].graph))
            return cand;
    }
    return pg_idx;
}

static int ul_view_dense_active(void)
{
    if (!ul_view_on())
        return 0;
    if (ui.menu || ui.confirm || ui.layer || ui.uboot)
        return 0;
    if (ui.home)
        return !home_tracks();
    if (ui.page >= NPAGES || ul_graph_exempt(PAGES[ui.page].graph))
        return 0;
    return ul_companion_page(ui.page) != ui.page;
}

static void ul_lay_sync(void)
{
    int dense = ul_view_dense_active();
    ul_lay.scr_w = 240u;
    ul_lay.scr_h = 240u;
    ul_lay.head_h = H_HEAD;
    ul_lay.foot_y = Y_FOOT;
    ul_lay.foot_h = H_FOOT;
    ul_lay.cols_per_row = 4u;
    ul_lay.view_mode = ul_view_on() ? UL_VIEW_DETAIL : UL_VIEW_STD;

    if (dense) {
        ul_lay.card_y = 27u;
        ul_lay.card_h = 40u;
        ul_lay.card2_y = 69u;
        ul_lay.card2_h = 37u;
        ul_lay.graph_y = 109u;
        ul_lay.graph_h = 90u;
        ul_lay.rows_shown = 2u;
        ul_lay.comp_page = ui.home ? 0xFFu : (uint8_t)ul_companion_page(ui.page);
    } else {
        uint32_t lk = large_kind();
        ul_lay.card_y = Y_LABEL;
        ul_lay.card_h = (uint16_t)(lk == LK_TALL ? LG_CARD_H : CARD_H);
        ul_lay.card2_y = 0u;
        ul_lay.card2_h = 0u;
        ul_lay.graph_y = (uint16_t)(lk == LK_TALL ? LG_Y_GRAPH : Y_GRAPH);
        ul_lay.graph_h = (uint16_t)(lk == LK_TALL ? LG_H_GRAPH : H_GRAPH);
        ul_lay.rows_shown = 1u;
        ul_lay.comp_page = 0xFFu;
    }
}

static void ul_view_set(uint32_t on)
{
    if (on)
        ui_ul_prefs |= UL_PREF_DETAIL;
    else
        ui_ul_prefs &= (uint8_t)~UL_PREF_DETAIL;
    memset(ui.col, 0, sizeof ui.col);
    ui.hot_t = 0;
    ui.force = 1;
    ul_lay_sync();
}

static void ul_view_toggle(void)
{
    ul_view_set(!ul_view_on());
    ui_say("VIEW ", ul_view_on() ? "DETAIL" : "STD");
}

#endif
