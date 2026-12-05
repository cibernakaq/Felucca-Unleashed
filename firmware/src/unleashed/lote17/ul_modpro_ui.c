/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 17 (Carril 3A) ModPro UI Pages (480x360):
 *   - GR_KOMPLEX ("KOMPLEX"): 2 Komplex Morph LFOs (LFO 3/4) + Flavour Macro visualizer
 *   - GR_NLOCK   ("NOTE LOCK"): 2-Octave Interactive Piano Keyboard + Per-Note Offset Inspector */
#ifndef UNLEASHED_UL_MODPRO_UI_C
#define UNLEASHED_UL_MODPRO_UI_C

#ifndef UL_MODPRO_PAGES_IN_PARAMS
enum ul_modpro_graph_id {
    GR_KOMPLEX = GR_TS_PERF + 1,
    GR_NLOCK
};
#endif

static const char *const KMPX_SHP_NAMES[KMPX_SHP_N] = {
    "SIN", "TRI", "SAW", "SQR", "EXP", "STP", "CHA", "FLD"
};

static const uint8_t NLOCK_W_OFF[7] = {0, 2, 4, 5, 7, 9, 11};
static const int8_t  NLOCK_B_WPOS[5] = {0, 1, 3, 4, 5}; /* black keys after C, D, F, G, A */
static const uint8_t NLOCK_B_OFF[5]  = {1, 3, 6, 8, 10};

static void mp_fmt_signed(char *out, int32_t v)
{
    if (v > 0) {
        char t[8];
        fmt_int(t, v);
        out[0] = '+';
        str_cpy(out + 1, t, 6);
    } else {
        fmt_int(out, v);
    }
}

static int ul_modpro_ui_page(uint32_t g)
{
    return g == GR_KOMPLEX || g == GR_NLOCK;
}

static int ul_modpro_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    ul_modpro_ensure_defaults();
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;
    c &= 3u;

    if (g == GR_KOMPLEX) {
        uint32_t li = ul_kmpx_ui_sel[ti] % UL_KMPX_N;
        const ul_kmpx_cfg_t *km = &ul_kmpx_cfg[ti][li];
        if (ul_kmpx_ui_mode[ti] == 0u) {
            if (c == 0u) {
                *lb = li ? "L4 MRP" : "L3 MRP";
                fmt_int(val, km->morph);
                *unit = "%";
                *ratio = (int32_t)km->morph * 10;
                return 1;
            }
            if (c == 1u) {
                *lb = "ENTRPY";
                fmt_int(val, km->entropy);
                *unit = "%";
                *ratio = (int32_t)km->entropy * 10;
                return km->entropy > 0u;
            }
            if (c == 2u) {
                if (km->sync) {
                    *lb = "SYNC";
                    str_cpy(val, N_LSYNC[km->sync % NELEM(N_LSYNC)], 7);
                    *ratio = (int32_t)km->sync * 100;
                } else {
                    *lb = "RATE";
                    fmt_int(val, km->rate);
                    *ratio = (int32_t)km->rate * 1000 / 127;
                }
                return 1;
            }
            *lb = "FLAVUR";
            fmt_int(val, ul_flav_cfg[ti]);
            *unit = "%";
            *ratio = (int32_t)ul_flav_cfg[ti] * 10;
            return ul_flav_cfg[ti] > 0u;
        } else {
            if (c == 0u) {
                *lb = "KMPX";
                str_cpy(val, li ? "LFO 4" : "LFO 3", 7);
                *ratio = li ? 1000 : 0;
                return 1;
            }
            if (c == 1u) {
                *lb = "SHP A";
                str_cpy(val, KMPX_SHP_NAMES[km->shape_a % KMPX_SHP_N], 7);
                *ratio = (int32_t)(km->shape_a % KMPX_SHP_N) * 1000 / (KMPX_SHP_N - 1u);
                return 1;
            }
            if (c == 2u) {
                *lb = "SHP B";
                str_cpy(val, KMPX_SHP_NAMES[km->shape_b % KMPX_SHP_N], 7);
                *ratio = (int32_t)(km->shape_b % KMPX_SHP_N) * 1000 / (KMPX_SHP_N - 1u);
                return 1;
            }
            *lb = "SYNC";
            str_cpy(val, N_LSYNC[km->sync % NELEM(N_LSYNC)], 7);
            *ratio = (int32_t)(km->sync % NELEM(N_LSYNC)) * 1000 / (NELEM(N_LSYNC) - 1u);
            return km->sync > 0u;
        }
    }

    if (g == GR_NLOCK) {
        uint8_t nt = ul_nlock_ui_note[ti] & 127u;
        int8_t lut = ul_nlock_lut[ti][nt];
        const ul_nlock_rule_t *r = (lut > 0) ? &ul_nlock[ti][(uint32_t)(lut - 1)] : 0;
        int on = (r && r->active);

        if (c == 0u) {
            *lb = "NOTE";
            note_name(val, nt);
            *ratio = (int32_t)nt * 1000 / 127;
            return on;
        }
        if (ul_nlock_ui_page[ti] == 0u) {
            if (c == 1u) {
                int32_t v = r ? r->cut_off : 0;
                *lb = "CUT";
                mp_fmt_signed(val, v);
                *ratio = (v + 64) * 1000 / 127;
                return on && v != 0;
            }
            if (c == 2u) {
                int32_t v = r ? r->env_off : 0;
                *lb = "ENV";
                mp_fmt_signed(val, v);
                *ratio = (v + 64) * 1000 / 127;
                return on && v != 0;
            }
            {
                int32_t v = r ? r->tune_st : 0;
                *lb = "TUNE";
                mp_fmt_signed(val, v);
                *unit = "st";
                *ratio = (v + 24) * 1000 / 48;
                return on && v != 0;
            }
        } else {
            if (c == 1u) {
                int32_t v = r ? r->res_off : 0;
                *lb = "RES";
                mp_fmt_signed(val, v);
                *ratio = (v + 64) * 1000 / 127;
                return on && v != 0;
            }
            if (c == 2u) {
                int32_t v = r ? r->pan_off : 0;
                *lb = "PAN";
                mp_fmt_signed(val, v);
                *ratio = (v + 64) * 1000 / 127;
                return on && v != 0;
            }
            *lb = "LOCK";
            str_cpy(val, on ? "ON" : "OFF", 7);
            *ratio = on ? 1000 : 0;
            return on;
        }
    }
    return 0;
}

static void ul_modpro_nlock_edit_field(uint32_t ti, uint8_t nt, uint32_t field, int32_t delta)
{
    int8_t lut = ul_nlock_lut[ti][nt];
    const ul_nlock_rule_t *cur = (lut > 0) ? &ul_nlock[ti][(uint32_t)(lut - 1)] : 0;
    int8_t cut = cur ? cur->cut_off : 0;
    int8_t res = cur ? cur->res_off : 0;
    int8_t env = cur ? cur->env_off : 0;
    int8_t pan = cur ? cur->pan_off : 0;
    int8_t tun = cur ? cur->tune_st : 0;

    if (field == 0u)      cut = (int8_t)clamp((int32_t)cut + delta, -64, 63);
    else if (field == 1u) res = (int8_t)clamp((int32_t)res + delta, -64, 63);
    else if (field == 2u) env = (int8_t)clamp((int32_t)env + delta, -64, 63);
    else if (field == 3u) pan = (int8_t)clamp((int32_t)pan + delta, -64, 63);
    else if (field == 4u) tun = (int8_t)clamp((int32_t)tun + delta, -24, 24);

    if (ul_nlock_set(ti, nt, cut, res, env, pan, tun) < 0)
        ui_message("NOTE LOCK FULL (24)");
}

static void ul_modpro_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    int32_t step = s > 0 ? 1 : -1;
    if (!s) return;
    ul_modpro_ensure_defaults();
    c &= 3u;

    if (g == GR_KOMPLEX) {
        uint32_t li = ul_kmpx_ui_sel[ti] % UL_KMPX_N;
        ul_kmpx_cfg_t *km = &ul_kmpx_cfg[ti][li];
        if (ul_kmpx_ui_mode[ti] == 0u) {
            if (c == 0u)      km->morph   = (uint8_t)clamp((int32_t)km->morph + s * 4, 0, 100);
            else if (c == 1u) km->entropy = (uint8_t)clamp((int32_t)km->entropy + s * 4, 0, 100);
            else if (c == 2u) {
                if (km->sync) km->sync = (uint8_t)clamp((int32_t)km->sync + step, 0, (int32_t)NELEM(N_LSYNC) - 1);
                else          km->rate = (uint8_t)clamp((int32_t)km->rate + s * 3, 0, 127);
            } else {
                ul_flav_cfg[ti] = (uint8_t)clamp((int32_t)ul_flav_cfg[ti] + s * 4, 0, 100);
            }
        } else {
            if (c == 0u)      ul_kmpx_ui_sel[ti] = (uint8_t)(s > 0 ? 1u : 0u);
            else if (c == 1u) km->shape_a = (uint8_t)((km->shape_a + KMPX_SHP_N + step) % KMPX_SHP_N);
            else if (c == 2u) km->shape_b = (uint8_t)((km->shape_b + KMPX_SHP_N + step) % KMPX_SHP_N);
            else              km->sync    = (uint8_t)clamp((int32_t)km->sync + step, 0, (int32_t)NELEM(N_LSYNC) - 1);
        }
        ui.force = 1;
        return;
    }

    if (g == GR_NLOCK) {
        uint8_t nt = ul_nlock_ui_note[ti] & 127u;
        if (c == 0u) {
            nt = (uint8_t)clamp((int32_t)nt + step, 0, 127);
            ul_nlock_ui_note[ti] = nt;
            if (nt < ul_nlock_ui_oct[ti])
                ul_nlock_ui_oct[ti] = (uint8_t)((nt / 12u) * 12u);
            else if (nt >= ul_nlock_ui_oct[ti] + 24u)
                ul_nlock_ui_oct[ti] = (uint8_t)clamp(((int32_t)(nt / 12u) - 1) * 12, 0, 96);
        } else if (ul_nlock_ui_page[ti] == 0u) {
            if (c == 1u)      ul_modpro_nlock_edit_field(ti, nt, 0u, s * 2);
            else if (c == 2u) ul_modpro_nlock_edit_field(ti, nt, 2u, s * 2);
            else              ul_modpro_nlock_edit_field(ti, nt, 4u, step);
        } else {
            if (c == 1u)      ul_modpro_nlock_edit_field(ti, nt, 1u, s * 2);
            else if (c == 2u) ul_modpro_nlock_edit_field(ti, nt, 3u, s * 2);
            else {
                if (s > 0) ul_modpro_nlock_edit_field(ti, nt, 0u, 0);
                else       ul_nlock_clear_note(ti, nt);
            }
        }
        ui.force = 1;
    }
}

static void ul_kmpx_draw_wave(int32_t x, int32_t y, int32_t w, int32_t h, const ul_kmpx_cfg_t *km,
                              int32_t mrp_off, int32_t ent_off, uint32_t seed, uint16_t col, int draw_ghosts)
{
    uint32_t i;
    int32_t px0 = x + 6, pw = w - 12, cy = y + h / 2, amp = h / 2 - 6;
    int32_t pxa = px0, pya = cy, pxb = px0, pyb = cy, pxm = px0, pym = cy;
    uint32_t steps = 44u;
    cv_line(px0, cy, px0 + pw, cy, T_RAISE);
    for (i = 0u; i <= steps; i++) {
        uint32_t ph = ((uint32_t)km->phase << 25) + (uint32_t)(((uint64_t)i << 32) / steps);
        int32_t sx = px0 + (int32_t)(i * (uint32_t)pw / steps);
        if (draw_ghosts) {
            int32_t ya = clamp(cy - (ul_kmpx_eval_shape(km->shape_a, ph, seed) * amp) / 32767, y + 3, y + h - 3);
            int32_t yb = clamp(cy - (ul_kmpx_eval_shape(km->shape_b, ph, seed ^ 0xA5A5u) * amp) / 32767, y + 3, y + h - 3);
            if (i > 0u) {
                cv_line(pxa, pya, sx, ya, T_DIM);
                cv_line(pxb, pyb, sx, yb, T_MID);
            }
            pxa = sx; pya = ya;
            pxb = sx; pyb = yb;
        }
        {
            int32_t vm = ul_kmpx_eval_preview(km, ph, mrp_off, ent_off, seed);
            int32_t ym = clamp(cy - (vm * amp) / 32767, y + 3, y + h - 3);
            if (i > 0u)
                cv_line_t(pxm, pym, sx, ym, col, 2);
            pxm = sx; pym = ym;
        }
    }
}

static void ul_modpro_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h();
    char b[36], num[8];
    (void)c;
    ul_modpro_ensure_defaults();
    cv_oy = 0;

    if (g == GR_KOMPLEX) {
        uint32_t li = ul_kmpx_ui_sel[ti] % UL_KMPX_N;
        const ul_kmpx_cfg_t *km = &ul_kmpx_cfg[ti][li];
        int32_t curve_h = (h >= 210) ? 124 : clamp(h - 70, 56, 124);

        /* Top selector pills: LFO 3 | LFO 4 | Mode */
        for (i = 0u; i < UL_KMPX_N; i++) {
            int act = (i == li);
            int32_t px = 10 + (int32_t)i * 66;
            cv_rrect(px, 6, 62, 18, 3, act ? T_ACCENT : T_BG, T_SURF);
            cv_text_in(px, 9, 62, &AF_S, i == 0u ? "LFO 3" : "LFO 4", act ? T_INK : T_MID, act ? T_ACCENT : T_BG);
        }
        cv_rrect(144, 6, 86, 18, 3, T_RAISE, T_SURF);
        cv_text_in(144, 9, 86, &AF_S, ul_kmpx_ui_mode[ti] ? "MODE:SHP" : "MODE:MAIN", T_TEXT, T_RAISE);

        /* Morph Curve Visualizer Box */
        cv_rrect(10, 30, 220, curve_h, 4, T_BG, T_SURF);
        str_cpy(b, "A:", sizeof b);
        str_cpy(b + 2, KMPX_SHP_NAMES[km->shape_a % KMPX_SHP_N], sizeof b - 2);
        cv_text_on(16, 34, &AF_S, b, T_MID, T_BG);

        str_cpy(b, "M:", sizeof b);
        fmt_int(num, km->morph);
        str_cpy(b + 2, num, sizeof b - 2);
        str_cpy(b + str_len(b), "% E:", sizeof b - str_len(b));
        fmt_int(num, km->entropy);
        str_cpy(b + str_len(b), num, sizeof b - str_len(b));
        str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
        cv_text_in(64, 34, 112, &AF_S, b, T_TEXT, T_BG);

        str_cpy(b, "B:", sizeof b);
        str_cpy(b + 2, KMPX_SHP_NAMES[km->shape_b % KMPX_SHP_N], sizeof b - 2);
        cv_text_r(224, 34, &AF_S, b, T_THEME, T_BG);

        ul_kmpx_draw_wave(10, 48, 220, curve_h - 20, km, ul_kmpx_mrp_off[ti], ul_kmpx_ent_off[ti],
                          ul_kmpx_rt[ti][li].rng, tc, 1);

        if (h >= 210) {
            int32_t py = 30 + curve_h + 6;
            /* Clickable Shape A / Shape B / Sync buttons */
            cv_rrect(10, py, 70, 22, 3, T_BG, T_SURF);
            str_cpy(b, "A:", sizeof b);
            str_cpy(b + 2, KMPX_SHP_NAMES[km->shape_a % KMPX_SHP_N], sizeof b - 2);
            cv_text_in(10, py + 5, 70, &AF_S, b, T_TEXT, T_BG);

            cv_rrect(85, py, 70, 22, 3, T_BG, T_SURF);
            str_cpy(b, "B:", sizeof b);
            str_cpy(b + 2, KMPX_SHP_NAMES[km->shape_b % KMPX_SHP_N], sizeof b - 2);
            cv_text_in(85, py + 5, 70, &AF_S, b, T_THEME, T_BG);

            cv_rrect(160, py, 70, 22, 3, T_BG, T_SURF);
            str_cpy(b, "S:", sizeof b);
            str_cpy(b + 2, N_LSYNC[km->sync % NELEM(N_LSYNC)], sizeof b - 2);
            cv_text_in(160, py + 5, 70, &AF_S, b, km->sync ? T_ACCENT : T_MID, T_BG);

            /* Dual live LFO3 / LFO4 output meters */
            py += 27;
            cv_rrect(10, py, 220, 18, 3, T_BG, T_SURF);
            for (i = 0u; i < UL_KMPX_N; i++) {
                int32_t mx = 16 + (int32_t)i * 108;
                int32_t ov = ul_kmpx_out[ti][i];
                int32_t cx = mx + 52;
                int32_t px = cx + (ov * 42) / 32767;
                int32_t lx = px < cx ? px : cx;
                int32_t lw = px < cx ? (cx - px) : (px - cx);
                if (lw < 2) lw = 2;
                cv_text_on(mx, py + 3, &AF_S, i == 0u ? "3" : "4", i == li ? T_ACCENT : T_MID, T_BG);
                cv_rect(cx, py + 3, 1, 12, T_RAISE);
                cv_rrect(lx, py + 5, lw, 8, 1, i == 0u ? tc : T_THEME, T_BG);
            }

            /* Flavour Macro Warmth Bar */
            py += 23;
            if (py + 18 <= h - 2) {
                int32_t fw = (int32_t)ul_flav_eff(ti) * 140 / 100;
                cv_rrect(10, py, 220, 20, 3, T_BG, T_SURF);
                cv_text_on(16, py + 4, &AF_S, "FLAV", ul_flav_cfg[ti] ? T_ACCENT : T_MID, T_BG);
                cv_rrect(56, py + 6, 140, 8, 2, T_RAISE, T_BG);
                if (fw > 0)
                    cv_rrect(56, py + 6, clamp(fw, 3, 140), 8, 2, T_ACCENT, T_RAISE);
                fmt_int(b, ul_flav_cfg[ti]);
                str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
                cv_text_r(224, py + 4, &AF_S, b, ul_flav_cfg[ti] ? T_TEXT : T_DIM, T_BG);
            }
        }
        return;
    }

    if (g == GR_NLOCK) {
        uint8_t sel_nt = ul_nlock_ui_note[ti] & 127u;
        uint8_t base   = (uint8_t)clamp((int32_t)ul_nlock_ui_oct[ti], 0, 96);
        int32_t kh     = (h >= 210) ? 104 : clamp(h - 46, 56, 104);
        int32_t bh     = (kh * 58) / 100;
        char n_lo[8], n_hi[8];

        cv_text_on(10, 5, &AF_S, "NOTE LOCK", tc, T_SURF);
        cv_rrect(94, 4, 28, 17, 3, T_RAISE, T_SURF);
        cv_text_in(94, 6, 28, &AF_S, "<", T_TEXT, T_RAISE);
        cv_rrect(126, 4, 28, 17, 3, T_RAISE, T_SURF);
        cv_text_in(126, 6, 28, &AF_S, ">", T_TEXT, T_RAISE);
        fmt_int(b, ul_nlock_has[ti]);
        str_cpy(b + str_len(b), "/24", sizeof b - str_len(b));
        cv_text_r(230, 5, &AF_S, b, ul_nlock_has[ti] ? T_ACCENT : T_MID, T_SURF);

        /* 2-Octave Keyboard Map (14 white keys + 10 black keys) */
        for (i = 0u; i < 14u; i++) {
            uint8_t nt = (uint8_t)(base + (i / 7u) * 12u + NLOCK_W_OFF[i % 7u]);
            int locked = (nt < 128u && ul_nlock_lut[ti][nt] > 0);
            int sel    = (nt == sel_nt);
            int32_t kx = 8 + (int32_t)i * 16;
            uint16_t fill = sel ? T_ACCENT : (locked ? T_THEME : T_RAISE);
            cv_rrect(kx, 26, 14, kh, 2, fill, T_SURF);
            if (locked)
                cv_rect(kx + 5, 26 + kh - 8, 4, 4, sel ? T_INK : T_ACCENT);
        }
        for (i = 0u; i < 10u; i++) {
            uint32_t oct = i / 5u, idx5 = i % 5u;
            uint8_t nt = (uint8_t)(base + oct * 12u + NLOCK_B_OFF[idx5]);
            int locked = (nt < 128u && ul_nlock_lut[ti][nt] > 0);
            int sel    = (nt == sel_nt);
            int32_t wpos = (int32_t)oct * 7 + NLOCK_B_WPOS[idx5];
            int32_t bx = 8 + wpos * 16 + 10;
            uint16_t fill = sel ? T_ACCENT : (locked ? tc : T_BG);
            cv_rrect(bx, 26, 10, bh, 2, fill, T_SURF);
            if (!sel && !locked)
                cv_frame(bx, 26, 10, bh, T_DIM);
            if (locked)
                cv_rect(bx + 3, 26 + bh - 7, 4, 4, sel ? T_INK : T_ACCENT);
        }

        if (h >= 210) {
            int8_t lut = ul_nlock_lut[ti][sel_nt];
            int on = (lut > 0);
            int32_t sy = 26 + kh + 6;
            note_name(n_lo, base);
            note_name(n_hi, (uint32_t)clamp((int32_t)base + 23, 0, 127));
            note_name(num, sel_nt);

            cv_rrect(10, sy, 220, 24, 3, T_BG, T_SURF);
            str_cpy(b, num, sizeof b);
            str_cpy(b + str_len(b), "  [", sizeof b - str_len(b));
            str_cpy(b + str_len(b), n_lo, sizeof b - str_len(b));
            str_cpy(b + str_len(b), "-", sizeof b - str_len(b));
            str_cpy(b + str_len(b), n_hi, sizeof b - str_len(b));
            str_cpy(b + str_len(b), "]", sizeof b - str_len(b));
            cv_text_on(16, sy + 6, &AF_S, b, T_TEXT, T_BG);
            cv_text_r(224, sy + 6, &AF_S, on ? "LOCKED" : "FREE", on ? T_ACCENT : T_DIM, T_BG);

            sy += 29;
            cv_rrect(10, sy, 142, 22, 3, T_RAISE, T_SURF);
            cv_text_in(10, sy + 5, 142, &AF_S, ul_nlock_ui_page[ti] ? "K2-4: RES/PAN/LCK" : "K2-4: CUT/ENV/TUN", T_TEXT, T_RAISE);
            cv_rrect(158, sy, 72, 22, 3, T_BG, T_SURF);
            cv_text_in(158, sy + 5, 72, &AF_S, "CLR KEY", on ? T_WARN : T_DIM, T_BG);

            sy += 27;
            if (sy + 20 <= h - 2) {
                static const char *const FL[5] = {"CUT", "RES", "ENV", "PAN", "TUN"};
                const ul_nlock_rule_t *r = on ? &ul_nlock[ti][(uint32_t)(lut - 1)] : 0;
                int32_t vals[5] = {
                    r ? r->cut_off : 0, r ? r->res_off : 0, r ? r->env_off : 0,
                    r ? r->pan_off : 0, r ? r->tune_st : 0
                };
                int32_t mxv[5] = {64, 64, 64, 64, 24};
                cv_rrect(10, sy, 220, h - 4 - sy, 3, T_BG, T_SURF);
                for (i = 0u; i < 5u; i++) {
                    int32_t bx = 16 + (int32_t)i * 42;
                    int32_t fillw = (vals[i] * 16) / mxv[i];
                    cv_text_in(bx, sy + 2, 38, &AF_S, FL[i], vals[i] ? T_TEXT : T_DIM, T_BG);
                    cv_rect(bx + 19, sy + 16, 1, 8, T_RAISE);
                    if (fillw > 0)      cv_rect(bx + 19, sy + 18, fillw, 4, tc);
                    else if (fillw < 0) cv_rect(bx + 19 + fillw, sy + 18, -fillw, 4, T_ACCENT);
                }
            }
        }
    }
}

static void ul_modpro_ui_graph_right(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h();
    char b[40], num[8];
    (void)c;
    ul_modpro_ensure_defaults();

    if (g == GR_KOMPLEX) {
        cv_text_on(12, 6, &AF_S, "KOMPLEX + FLAVOUR", T_THEME, T_SURF);
        b[0] = 'T'; b[1] = (char)('1' + ti); b[2] = 0;
        cv_text_r(226, 6, &AF_S, b, tc, T_SURF);
        cv_rect(10, 23, 220, 1, T_RAISE);

        for (i = 0u; i < UL_KMPX_N; i++) {
            const ul_kmpx_cfg_t *km = &ul_kmpx_cfg[ti][i];
            int32_t cy = 29 + (int32_t)i * 67;
            int sel = (i == (ul_kmpx_ui_sel[ti] % UL_KMPX_N));
            cv_rrect(10, cy, 220, 62, 4, T_BG, T_SURF);
            if (sel)
                cv_frame(10, cy, 220, 62, T_ACCENT);
            str_cpy(b, i == 0u ? "LFO3 " : "LFO4 ", sizeof b);
            str_cpy(b + 5, KMPX_SHP_NAMES[km->shape_a % KMPX_SHP_N], sizeof b - 5);
            str_cpy(b + str_len(b), ">", sizeof b - str_len(b));
            str_cpy(b + str_len(b), KMPX_SHP_NAMES[km->shape_b % KMPX_SHP_N], sizeof b - str_len(b));
            cv_text_on(16, cy + 4, &AF_S, b, sel ? T_ACCENT : T_TEXT, T_BG);

            str_cpy(b, "M", sizeof b);
            fmt_int(num, km->morph);
            str_cpy(b + 1, num, sizeof b - 1);
            str_cpy(b + str_len(b), " E", sizeof b - str_len(b));
            fmt_int(num, km->entropy);
            str_cpy(b + str_len(b), num, sizeof b - str_len(b));
            cv_text_r(224, cy + 4, &AF_S, b, T_MID, T_BG);

            ul_kmpx_draw_wave(12, cy + 18, 216, 40, km, ul_kmpx_mrp_off[ti], ul_kmpx_ent_off[ti],
                              ul_kmpx_rt[ti][i].rng, i == 0u ? tc : T_THEME, 0);
        }

        if (h >= 210) {
            int32_t eff = ul_flav_eff(ti);
            int32_t fy = 165, fh = h - 6 - fy;
            int32_t px0 = 18, pw = 204, cy = fy + 40, px = px0, py = cy;
            cv_rrect(10, fy, 220, fh, 4, T_BG, T_SURF);
            str_cpy(b, "FLAVOUR WARMTH: ", sizeof b);
            fmt_int(num, eff);
            str_cpy(b + str_len(b), num, sizeof b - str_len(b));
            str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
            cv_text_on(16, fy + 5, &AF_S, b, eff ? T_ACCENT : T_MID, T_BG);
            cv_line(px0, cy, px0 + pw, cy, T_RAISE);
            for (i = 0u; i <= 32u; i++) {
                int32_t x = -32767 + (int32_t)(i * 65534u / 32u);
                int32_t drv = 4096 + eff * 24;
                int32_t xd = ((x * drv) >> 12) + eff * 14;
                int32_t ax = xd < 0 ? -xd : xd;
                int32_t yv = (int32_t)(((int64_t)xd * 32768) / (32768 + (ax >> 1)));
                int32_t sat = x + (((yv - x) * eff) / 100);
                int32_t sx = px0 + (int32_t)(i * (uint32_t)pw / 32u);
                int32_t sy = clamp(cy - (sat * 18) / 32767, fy + 20, fy + fh - 6);
                if (i > 0u)
                    cv_line_t(px, py, sx, sy, eff ? T_ACCENT : T_DIM, 2);
                px = sx; py = sy;
            }
        }
        return;
    }

    if (g == GR_NLOCK) {
        uint8_t nt = ul_nlock_ui_note[ti] & 127u;
        int8_t lut = ul_nlock_lut[ti][nt];
        const ul_nlock_rule_t *r = (lut > 0) ? &ul_nlock[ti][(uint32_t)(lut - 1)] : 0;
        int on = (r && r->active);
        static const char *const LBL[5] = {"CUTOFF", "RESO", "ENV", "PAN", "TUNE"};
        int32_t vals[5] = {
            r ? r->cut_off : 0, r ? r->res_off : 0, r ? r->env_off : 0,
            r ? r->pan_off : 0, r ? r->tune_st : 0
        };
        int32_t maxv[5] = {64, 64, 64, 64, 24};

        note_name(num, nt);
        str_cpy(b, "NOTE: ", sizeof b);
        str_cpy(b + 6, num, sizeof b - 6);
        str_cpy(b + str_len(b), " (#", sizeof b - str_len(b));
        fmt_int(num, nt);
        str_cpy(b + str_len(b), num, sizeof b - str_len(b));
        str_cpy(b + str_len(b), ")", sizeof b - str_len(b));
        cv_text_on(12, 6, &AF_M, b, T_THEME, T_SURF);

        cv_rrect(168, 5, 62, 18, 3, on ? T_ACCENT : T_RAISE, T_SURF);
        cv_text_in(168, 8, 62, &AF_S, on ? "LOCKED" : "DEFAULT", on ? T_INK : T_DIM, on ? T_ACCENT : T_RAISE);
        cv_rect(10, 27, 220, 1, T_RAISE);

        for (i = 0u; i < 5u; i++) {
            int32_t ry = 32 + (int32_t)i * 34;
            int32_t v  = vals[i];
            int32_t bw = (v * 52) / maxv[i];
            if (ry + 28 > h - 22) break;
            cv_rrect(10, ry, 220, 28, 3, T_BG, T_SURF);
            cv_text_on(16, ry + 8, &AF_S, LBL[i], v ? T_TEXT : T_MID, T_BG);
            cv_rrect(72, ry + 10, 108, 8, 2, T_RAISE, T_BG);
            cv_rect(126, ry + 8, 1, 12, T_DIM);
            if (bw > 0)      cv_rrect(126, ry + 11, bw, 6, 1, tc, T_RAISE);
            else if (bw < 0) cv_rrect(126 + bw, ry + 11, -bw, 6, 1, T_ACCENT, T_RAISE);
            mp_fmt_signed(num, v);
            cv_text_r(224, ry + 8, &AF_S, num, v ? T_ACCENT : T_DIM, T_BG);
        }
        cv_text_on(12, h - 18, &AF_S, "TAP KEY TO SELECT / EDIT", T_DIM, T_SURF);
    }
}

static int ul_modpro_touch(uint32_t g, uint32_t kind, int32_t rx, int32_t ry, int32_t gw, int32_t gh)
{
    uint32_t ti = song.sel % NTRK, i;
    (void)gw;
    ul_modpro_ensure_defaults();
    if (!ul_modpro_ui_page(g))
        return 0;

    if (g == GR_KOMPLEX) {
        uint32_t li = ul_kmpx_ui_sel[ti] % UL_KMPX_N;
        ul_kmpx_cfg_t *km = &ul_kmpx_cfg[ti][li];
        int32_t curve_h = (gh >= 210) ? 124 : clamp(gh - 70, 56, 124);

        if (rx >= 240 && rx < 480) {
            if (kind == 0u && ry >= 29 && ry < 158) {
                ul_kmpx_ui_sel[ti] = (ry < 94) ? 0u : 1u;
                ui.force = 1;
            }
            return 1;
        }
        if (rx < 0 || rx >= 240 || ry < 0 || ry >= gh)
            return 0;

        if (kind == 0u && ry >= 4 && ry <= 26) {
            if (rx >= 10 && rx < 74)        ul_kmpx_ui_sel[ti] = 0u;
            else if (rx >= 74 && rx < 140)  ul_kmpx_ui_sel[ti] = 1u;
            else if (rx >= 142 && rx < 232) ul_kmpx_ui_mode[ti] ^= 1u;
            ui.force = 1;
            return 1;
        }
        if (ry >= 30 && ry < 30 + curve_h) {
            km->morph   = (uint8_t)clamp(((rx - 16) * 100) / 208, 0, 100);
            km->entropy = (uint8_t)clamp(((30 + curve_h - ry) * 100) / curve_h, 0, 100);
            ui.force = 1;
            return 1;
        }
        if (gh >= 210) {
            int32_t py = 30 + curve_h + 6;
            if (kind == 0u && ry >= py && ry <= py + 24) {
                if (rx < 82)       km->shape_a = (uint8_t)((km->shape_a + 1u) % KMPX_SHP_N);
                else if (rx < 158) km->shape_b = (uint8_t)((km->shape_b + 1u) % KMPX_SHP_N);
                else               km->sync    = (uint8_t)((km->sync + 1u) % NELEM(N_LSYNC));
                ui.force = 1;
                return 1;
            }
            if (ry >= py + 50 && ry <= py + 72) {
                ul_flav_cfg[ti] = (uint8_t)clamp(((rx - 56) * 100) / 140, 0, 100);
                ui.force = 1;
                return 1;
            }
        }
        return 1;
    }

    if (g == GR_NLOCK) {
        uint8_t base = (uint8_t)clamp((int32_t)ul_nlock_ui_oct[ti], 0, 96);
        int32_t kh   = (gh >= 210) ? 104 : clamp(gh - 46, 56, 104);
        int32_t bh   = (kh * 58) / 100;

        /* Right inspector: drag parameter bars directly */
        if (rx >= 240 && rx < 480) {
            int32_t lx = rx - 240;
            if (ry >= 32 && ry < 200 && lx >= 70 && lx <= 184) {
                uint32_t fld = (uint32_t)((ry - 32) / 34);
                if (fld < 5u) {
                    int32_t maxv = (fld == 4u) ? 24 : 64;
                    int32_t val  = ((lx - 126) * maxv) / 52;
                    uint8_t nt   = ul_nlock_ui_note[ti] & 127u;
                    int8_t lut   = ul_nlock_lut[ti][nt];
                    const ul_nlock_rule_t *cur = (lut > 0) ? &ul_nlock[ti][(uint32_t)(lut - 1)] : 0;
                    int8_t cut = cur ? cur->cut_off : 0;
                    int8_t res = cur ? cur->res_off : 0;
                    int8_t env = cur ? cur->env_off : 0;
                    int8_t pan = cur ? cur->pan_off : 0;
                    int8_t tun = cur ? cur->tune_st : 0;
                    if (fld == 0u) cut = (int8_t)clamp(val, -64, 63);
                    if (fld == 1u) res = (int8_t)clamp(val, -64, 63);
                    if (fld == 2u) env = (int8_t)clamp(val, -64, 63);
                    if (fld == 3u) pan = (int8_t)clamp(val, -64, 63);
                    if (fld == 4u) tun = (int8_t)clamp(val, -24, 24);
                    ul_nlock_set(ti, nt, cut, res, env, pan, tun);
                    ui.force = 1;
                }
            }
            return 1;
        }

        if (rx < 0 || rx >= 240 || ry < 0 || ry >= gh)
            return 0;

        if (kind != 0u)
            return 1;

        /* Header octave shift buttons */
        if (ry >= 2 && ry <= 23) {
            if (rx >= 94 && rx <= 122) {
                ul_nlock_ui_oct[ti] = (uint8_t)clamp((int32_t)base - 12, 0, 96);
                ui.force = 1;
                return 1;
            }
            if (rx >= 126 && rx <= 154) {
                ul_nlock_ui_oct[ti] = (uint8_t)clamp((int32_t)base + 12, 0, 96);
                ui.force = 1;
                return 1;
            }
        }

        /* 2-Octave Keyboard Map hit-test (black keys first, then white keys) */
        if (ry >= 26 && ry <= 26 + kh && rx >= 8 && rx < 232) {
            if (ry <= 26 + bh) {
                for (i = 0u; i < 10u; i++) {
                    uint32_t oct = i / 5u, idx5 = i % 5u;
                    int32_t wpos = (int32_t)oct * 7 + NLOCK_B_WPOS[idx5];
                    int32_t bx = 8 + wpos * 16 + 10;
                    if (rx >= bx && rx < bx + 10) {
                        uint8_t nt = (uint8_t)(base + oct * 12u + NLOCK_B_OFF[idx5]);
                        if (nt < 128u)
                            ul_nlock_ui_note[ti] = nt;
                        ui.force = 1;
                        return 1;
                    }
                }
            }
            {
                uint32_t wk = (uint32_t)clamp((rx - 8) / 16, 0, 13);
                uint8_t nt = (uint8_t)(base + (wk / 7u) * 12u + NLOCK_W_OFF[wk % 7u]);
                if (nt < 128u)
                    ul_nlock_ui_note[ti] = nt;
                ui.force = 1;
                return 1;
            }
        }

        /* Bottom action pills */
        if (gh >= 210) {
            int32_t by = 26 + kh + 35;
            if (ry >= by && ry <= by + 24) {
                if (rx >= 10 && rx <= 152)
                    ul_nlock_ui_page[ti] ^= 1u;
                else if (rx >= 158 && rx <= 230)
                    ul_nlock_clear_note(ti, ul_nlock_ui_note[ti]);
                ui.force = 1;
                return 1;
            }
        }
        return 1;
    }
    return 0;
}

static int ul_modpro_ui_key(uint32_t g, uint32_t btn)
{
    uint32_t ti = song.sel % NTRK;
    ul_modpro_ensure_defaults();
    if (!ul_modpro_ui_page(g))
        return 0;
    if (g == GR_KOMPLEX) {
        if (btn == B_OCTUP) {
            ul_kmpx_ui_mode[ti] ^= 1u;
            ui.force = 1;
            return 1;
        }
        if (btn == B_OCTDN) {
            ul_kmpx_ui_sel[ti] = (uint8_t)((ul_kmpx_ui_sel[ti] + 1u) % UL_KMPX_N);
            ui.force = 1;
            return 1;
        }
    }
    if (g == GR_NLOCK) {
        if (btn == B_OCTUP) {
            ul_nlock_ui_page[ti] ^= 1u;
            ui.force = 1;
            return 1;
        }
        if (btn == B_OCTDN) {
            ul_nlock_clear_note(ti, ul_nlock_ui_note[ti]);
            ui_message("NOTE LOCK CLR");
            ui.force = 1;
            return 1;
        }
    }
    return 0;
}

#endif /* UNLEASHED_UL_MODPRO_UI_C */
