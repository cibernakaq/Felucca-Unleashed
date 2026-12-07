/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Skiff (v2.7.2) CRYPT / NEON / QUARK theme widgets (self-contained C primitives on cv_*). */
#ifndef UNLEASHED_SKIFF_THEME_WIDGETS_C
#define UNLEASHED_SKIFF_THEME_WIDGETS_C

#define CR_GOLD  T_THEME
#define CR_FLAME T_ACCENT
#define CR_EMBER ux_mix(T_REC, T_THEME, 45)
#define CR_BLOOD ux_mix(T_SURF, T_REC, 78)

#define NE_VIOLET ux_mix(T_THEME, T_ACCENT, 42)
#define NE_YELLOW (ux.neon ? T_TRK(2) : ux_mix(T_THEME, T_TEXT, 45))
#define NE_ORANGE (ux.neon ? T_TRK(3) : ux_mix(T_REC, T_THEME, 45))
#define NE_RED    T_REC

static uint16_t ne_ramp(const uint16_t *st, uint32_t n, int32_t t)
{
    int32_t s = (int32_t)n - 1, k;
    t = t < 0 ? 0 : t > 1000 ? 1000 : t;
    k = s > 0 ? t * s / 1000 : 0;
    if (k >= s) k = s > 0 ? s - 1 : 0;
    return s > 0 ? ux_mix(st[k], st[k + 1], (t * s - k * 1000) / 10) : st[0];
}

static void ne_hgrad(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *st, uint32_t n)
{
    int32_t i;
    for (i = 0; i < w; i++)
        cv_rect(x + i, y, 1, h, ne_ramp(st, n, w > 1 ? i * 1000 / (w - 1) : 0));
}

static void ne_rule(int32_t y, int back)
{
    uint16_t st[3] = {T_THEME, NE_VIOLET, T_ACCENT};
    if (back) { st[0] = T_ACCENT; st[2] = T_THEME; }
    ne_hgrad(0, y, 240, 1, st, 3);
}

static void ne_dash(int32_t x, int32_t y, int32_t w, int32_t ratio, int hot)
{
    const uint16_t st[3] = {T_ACCENT, NE_VIOLET, T_THEME};
    int32_t n = (w - 2) / 4, lit, k, r;
    if (n <= 0) return;
    lit = (n * (ratio > 1000 ? 1000 : ratio < 0 ? 0 : ratio) + 500) / 1000;
    for (k = 0; k < n; k++) {
        uint16_t c = k < lit ? (hot ? T_INK : ne_ramp(st, 3, n > 1 ? k * 1000 / (n - 1) : 0))
                             : hot ? ux_mix(T_INK, NE_ORANGE, 55) : ux_mix(T_SURF, T_TEXT, 10);
        for (r = 0; r < 5; r++)
            cv_rect(x + k * 4 + (4 - r) / 2, y + r, 3, 1, c);
    }
}

static void cr_frame2(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    if (w < 6 || h < 6) { cv_frame(x, y, w, h, c); return; }
    cv_frame(x, y, w, h, c);
    cv_frame(x + 2, y + 2, w - 4, h - 4, c);
}

static void qk_corners(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, int32_t l)
{
    if (w < l * 2 || h < l * 2) return;
    cv_rect(x, y, l, 1, c);          cv_rect(x, y, 1, l, c);
    cv_rect(x + w - l, y, l, 1, c);  cv_rect(x + w - 1, y, 1, l, c);
    cv_rect(x, y + h - 1, l, 1, c);  cv_rect(x, y + h - l, 1, l, c);
    cv_rect(x + w - l, y + h - 1, l, 1, c); cv_rect(x + w - 1, y + h - l, 1, l, c);
}

static void qk_rule(int32_t y)
{
    int32_t x;
    for (x = 1; x < 240; x += 3)
        cv_rect(x, y, 1, 1, T_DIM);
}

static void qk_dots(int32_t x, int32_t y, int32_t w, int32_t ratio, int hot)
{
    int32_t n = (w - 1) / 4, lit, k;
    if (n <= 0) return;
    lit = (n * (ratio > 1000 ? 1000 : ratio < 0 ? 0 : ratio) + 500) / 1000;
    for (k = 0; k < n; k++)
        cv_rect(x + k * 4, y, 2, 2,
                k < lit ? (hot ? T_INK : T_THEME) : hot ? ux_mix(T_INK, T_THEME, 60) : ux_mix(T_SURF, T_TEXT, 12));
}

/* Optional overlay decoration on a panel card / divider (zero cost on standard palettes) */
static void sk_theme_decorate_card(int32_t x, int32_t y, int32_t w, int32_t h, int hot)
{
    if (ux.crypt) {
        if (hot) cr_frame2(x, y, w, h, CR_GOLD);
    } else if (ux.neon) {
        if (hot) {
            cv_frame(x - 1, y - 1, w + 2, h + 2, ux_mix(T_ACCENT, T_BG, 60));
            cv_frame(x, y, w, h, T_ACCENT);
        }
    } else if (ux.quark) {
        qk_corners(x, y, w, h, hot ? T_ACCENT : T_DIM, 4);
    } else if (ux.prism || ux.aurora || ux.solar) {
        if (hot) {
            cv_frame(x - 1, y - 1, w + 2, h + 2, T_THEME);
            cv_frame(x, y, w, h, T_ACCENT);
        } else {
            qk_corners(x, y, w, h, ux_mix(T_SURF, T_THEME, 35), 3);
        }
    }
}

static int sk_theme_rule(int32_t y, int back)
{
    if (ux.neon) { ne_rule(y, back); return 1; }
    if (ux.quark) { qk_rule(y); return 1; }
    if (ux.crypt) { cv_rect(0, y, 240, 1, CR_EMBER); return 1; }
    if (ux.prism || ux.aurora || ux.solar) {
        uint16_t st[4] = {T_TRK(0), T_THEME, T_ACCENT, T_TRK(3)};
        if (back) { uint16_t t = st[0]; st[0] = st[3]; st[3] = t; }
        ne_hgrad(0, y, 240, 1, st, 4);
        return 1;
    }
    return 0;
}

static int sk_theme_gauge(int32_t x, int32_t y, int32_t w, int32_t ratio, int hot)
{
    if (ux.neon) { ne_dash(x, y, w, ratio, hot); return 1; }
    if (ux.quark) { qk_dots(x, y + 1, w, ratio, hot); return 1; }
    if (ux.prism || ux.aurora || ux.solar) {
        const uint16_t st[4] = {T_THEME, T_TRK(1), T_ACCENT, T_TRK(0)};
        int32_t n = (w - 2) / 4, lit, k;
        if (n <= 0) return 0;
        lit = (n * (ratio > 1000 ? 1000 : ratio < 0 ? 0 : ratio) + 500) / 1000;
        for (k = 0; k < n; k++) {
            uint16_t c = k < lit ? (hot ? T_INK : ne_ramp(st, 4, n > 1 ? k * 1000 / (n - 1) : 0))
                                 : (hot ? ux_mix(T_INK, T_BG, 50) : ux_mix(T_SURF, T_TEXT, 14));
            cv_rect(x + k * 4, y + 1, 3, 4, c);
        }
        return 1;
    }
    return 0;
}

#endif
