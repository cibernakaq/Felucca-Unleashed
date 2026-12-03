/* SPDX-License-Identifier: GPL-3.0-only
 * Lote UI-1 / UI-2: Dual UI Density Mode (STD 1x4 / DETAIL 2x4) & Widescreen Runtime Geometry (`fb1`).
 */
#ifndef UL_VIEW_C
#define UL_VIEW_C

static int ul_view_on(void)
{
    return (ui_ul_prefs & UL_PREF_DETAIL) != 0u;
}

static int ul_view_wide(void)
{
    return ul_lay.host_w > 240u;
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

static int ul_has_companion(void)
{
    if (ui.menu || ui.confirm || ui.layer || ui.uboot)
        return 0;
    if (ui.home)
        return !home_tracks();
    if (ui.page >= NPAGES || ul_graph_exempt(PAGES[ui.page].graph))
        return 0;
    return ul_companion_page(ui.page) != ui.page;
}

static int ul_view_dense_active(void)
{
    if (ul_view_wide())
        return ul_has_companion();
    if (!ul_view_on())
        return 0;
    return ul_has_companion();
}

static void ul_lay_sync(void)
{
    uint16_t old_w = ul_lay.scr_w, old_h = ul_lay.scr_h;
    uint16_t old_cx = ul_lay.card_x, old_cy = ul_lay.card_y, old_ch = ul_lay.card_h;
    uint16_t old_c2x = ul_lay.card2_x, old_c2y = ul_lay.card2_y, old_c2h = ul_lay.card2_h;
    uint16_t old_gx = ul_lay.graph_x, old_gh = ul_lay.graph_h;
    uint8_t old_rows = ul_lay.rows_shown, old_comp = ul_lay.comp_page, old_vm = ul_lay.view_mode;

    if (ul_lay.host_w < 240u) ul_lay.host_w = 240u;
    if (ul_lay.host_h < 240u) ul_lay.host_h = 240u;

    ul_lay.head_h = H_HEAD;
    ul_lay.foot_h = H_FOOT;
    ul_lay.cols_per_row = 4u;

    if (ul_view_wide()) {
        int comp = ul_has_companion();
        ul_lay.scr_w = ul_lay.host_w;
        ul_lay.scr_h = ul_lay.host_h;
        ul_lay.foot_y = (uint16_t)(ul_lay.scr_h - H_FOOT);
        ul_lay.view_mode = UL_VIEW_WIDE;
        ul_lay.card_x = 0u;
        ul_lay.card_y = Y_LABEL;
        ul_lay.card_h = CARD_H;
        if (comp) {
            ul_lay.card2_x = 240u;
            ul_lay.card2_y = Y_LABEL;
            ul_lay.card2_h = CARD_H;
            ul_lay.rows_shown = 2u;
            ul_lay.comp_page = ui.home ? 0xFFu : (uint8_t)ul_companion_page(ui.page);
        } else {
            ul_lay.card2_x = 0u;
            ul_lay.card2_y = 0u;
            ul_lay.card2_h = 0u;
            ul_lay.rows_shown = 1u;
            ul_lay.comp_page = 0xFFu;
        }
        ul_lay.graph_x = 0u;
        ul_lay.graph_w = 240u;
        ul_lay.graph_y = Y_LABEL + CARD_H + 6u;
        ul_lay.graph_h = (uint16_t)(ul_lay.foot_y > ul_lay.graph_y + 4u ? ul_lay.foot_y - ul_lay.graph_y - 4u : H_GRAPH);
    } else {
        int dense = ul_view_on() && ul_has_companion();
        ul_lay.scr_w = 240u;
        ul_lay.scr_h = 240u;
        ul_lay.foot_y = Y_FOOT;
        ul_lay.view_mode = ul_view_on() ? UL_VIEW_DETAIL : UL_VIEW_STD;
        ul_lay.card_x = 0u;
        ul_lay.card2_x = 0u;
        ul_lay.graph_x = 0u;
        ul_lay.graph_w = 240u;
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

    if (old_w != ul_lay.scr_w || old_h != ul_lay.scr_h || old_vm != ul_lay.view_mode ||
        old_rows != ul_lay.rows_shown || old_cx != ul_lay.card_x || old_cy != ul_lay.card_y ||
        old_ch != ul_lay.card_h || old_c2x != ul_lay.card2_x || old_c2y != ul_lay.card2_y ||
        old_c2h != ul_lay.card2_h || old_gx != ul_lay.graph_x || old_gh != ul_lay.graph_h ||
        old_comp != ul_lay.comp_page) {
        memset(ui.col, 0, sizeof ui.col);
        ui.force = 1;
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
    if (ul_fb1_host || ul_view_wide()) {
        if (ul_view_wide()) {
            (void)ul_fb_resize(240, 240);
            ul_view_set(0u);
            ui_say("VIEW ", "240x240");
        } else {
            int32_t tw = ul_wide_w >= 480u ? (int32_t)ul_wide_w : 480;
            int32_t th = (ul_wide_h >= 240u && ul_wide_h <= 320u) ? (int32_t)ul_wide_h : 272;
            ul_view_set(1u);
            (void)ul_fb_resize(tw, th);
            ui_say("WIDE ", th == 240 ? "480x240" : "480x272");
        }
        return;
    }
    ul_view_set(!ul_view_on());
    ui_say("VIEW ", ul_view_on() ? "DETAIL" : "STD");
}

static int32_t ul_fb_resize(int32_t w, int32_t h)
{
    if (w < 240 || w > 480 || h < 240 || h > 320)
        return 0;
    if (w > 240) {
        ul_wide_w = (uint16_t)w;
        ul_wide_h = (uint16_t)h;
    }
#ifdef RFM1_FB1_H
    web_fb_w = (uint32_t)w;
    web_fb_h = (uint32_t)h;
#endif
    ul_lay.host_w = (uint16_t)w;
    ul_lay.host_h = (uint16_t)h;
    memset(ui.col, 0, sizeof ui.col);
    ui.hot_t = 0;
    ui.head_sig = ~0u;
    ui.foot_sig = ~0u;
    ui.graph_sig = ~0u;
    ui.menu_sig = ~0u;
    ui.layer_sig = ~0u;
    ui.force = 1;
    ul_lay_sync();
    lcd_fill(0, 0, (uint32_t)w, (uint32_t)h, T_BG);
    return 1;
}

#endif
