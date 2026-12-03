/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lotes L4 & L5 UI Pages:
 *   - GR_VOICE5 (VOICE PRO): PANMAP (16), VMOD, VM.AMT, SNAP DCA
 *   - GR_LFO_STEP (LFO STEP): 64-Step LFO + Semi Lock + Step Adv + Phase Stagger + Env Loop/Quant */
#ifndef UNLEASHED_UL_L45_UI_C
#define UNLEASHED_UL_L45_UI_C

static const char *const N_PMAP[PMAP_N] = {
    "OFF", "ALT", "ALT50", "ROT4", "ROT8", "SIDES",
    "MIROR", "REV", "SPRD", "CNTR+", "PING3", "TRIO",
    "SWARM", "WIDE2", "STEP2", "OCTLR"
};
static const char *const N_VMOD[VMOD_N] = {"OFF", "ANLG", "SPRD", "HARM", "CUST"};
static const char *const N_SLFO_MD[3] = {"OFF", "STEP", "SEMI"};

static int ul_l45_ui_page(uint32_t g)
{
    return g == GR_VOICE5 || g == GR_LFO_STEP;
}

static int ul_l45_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    const ul_lv_cfg_t *lv = &ul_lv_cfg[ti];
    *lb = ""; *unit = ""; *ratio = -1; val[0] = 0;

    if (g == GR_VOICE5) {
        if (c == 0u) {
            *lb = "PANMAP";
            str_cpy(val, N_PMAP[lv->pan_map % PMAP_N], 7);
            *ratio = (int32_t)(lv->pan_map % PMAP_N) * 1000 / (PMAP_N - 1u);
            return lv->pan_map != 0u;
        }
        if (c == 1u) {
            *lb = "VMOD";
            str_cpy(val, N_VMOD[lv->vmod_mode % VMOD_N], 7);
            *ratio = (int32_t)(lv->vmod_mode % VMOD_N) * 1000 / (VMOD_N - 1u);
            return lv->vmod_mode != 0u;
        }
        if (c == 2u) {
            *lb = "VM.AMT";
            fmt_int(val, lv->vmod_amt);
            *unit = "%";
            *ratio = (int32_t)lv->vmod_amt * 10;
            return lv->vmod_mode != 0u && lv->vmod_amt > 0u;
        }
        *lb = "SNAP";
        str_cpy(val, lv->snap_mode ? "ON" : "OFF", 7);
        *ratio = lv->snap_mode ? 1000 : 0;
        return lv->snap_mode != 0u;
    }

    if (g == GR_LFO_STEP) {
        if (c == 0u) {
            *lb = "SLFO";
            str_cpy(val, N_SLFO_MD[lv->step_lfo_mode % 3u], 7);
            *ratio = (int32_t)(lv->step_lfo_mode % 3u) * 500;
            return lv->step_lfo_mode != 0u;
        }
        if (c == 1u) {
            uint32_t ln = lv->step_lfo_len ? lv->step_lfo_len : 16u;
            *lb = lv->step_lfo_adv ? "LEN/NT" : "LENGTH";
            fmt_int(val, (int32_t)ln);
            *ratio = (int32_t)ln * 1000 / UL_LFO_STEP_N;
            return lv->step_lfo_mode != 0u;
        }
        if (c == 2u) {
            *lb = "STAGGR";
            fmt_int(val, lv->lfo_stagger);
            *unit = "%";
            *ratio = (int32_t)lv->lfo_stagger * 10;
            return lv->lfo_stagger > 0u;
        }
        *lb = lv->env_loop ? "ELOOP+" : "ENVQNT";
        if (lv->env_quant) { fmt_int(val, lv->env_quant); }
        else str_cpy(val, lv->env_loop ? "LOOP" : "SMTH", 7);
        *ratio = (int32_t)lv->env_quant * 1000 / 64;
        return lv->env_quant > 0u || lv->env_loop > 0u;
    }
    return 0;
}

static void ul_l45_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_lv_cfg_t *lv = &ul_lv_cfg[ti];
    int32_t dir = s > 0 ? 1 : -1;
    if (!s) return;

    if (g == GR_VOICE5) {
        if (c == 0u) lv->pan_map = (uint8_t)((lv->pan_map + PMAP_N + dir) % PMAP_N);
        else if (c == 1u) lv->vmod_mode = (uint8_t)((lv->vmod_mode + VMOD_N + dir) % VMOD_N);
        else if (c == 2u) lv->vmod_amt = (uint8_t)clamp((int32_t)lv->vmod_amt + s * 5, 0, 100);
        else lv->snap_mode = (uint8_t)(s > 0 ? 1u : 0u);
    } else if (g == GR_LFO_STEP) {
        if (c == 0u) {
            lv->step_lfo_mode = (uint8_t)((lv->step_lfo_mode + 3u + dir) % 3u);
            ul_l5_ensure_pattern(ti);
        } else if (c == 1u) {
            int32_t cur = lv->step_lfo_len ? (int32_t)lv->step_lfo_len : 16;
            lv->step_lfo_len = (uint8_t)clamp(cur + s * 2, 2, (int32_t)UL_LFO_STEP_N);
        } else if (c == 2u) {
            lv->lfo_stagger = (uint8_t)clamp((int32_t)lv->lfo_stagger + s * 5, 0, 100);
        } else {
            if (s < 0 && lv->env_quant == 0u) lv->env_loop ^= 1u;
            else lv->env_quant = (uint8_t)clamp((int32_t)lv->env_quant + s * 2, 0, 64);
        }
    }
    ui.force = 1;
}

static void ul_l45_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    const ul_lv_cfg_t *lv = &ul_lv_cfg[ti];
    const ul_lv_rt_t *rt = &ul_lv_rt[ti];
    int32_t h = (int32_t)graph_h(), mid = h / 2;
    cv_oy = 0;

    if (g == GR_VOICE5) {
        int32_t wide = (h >= 150), top_mid = wide ? 56 : mid;
        cv_text(8, 2, &AF_S, rt->sost_on ? "VOICE PRO [SOST]" : "VOICE PRO (L4)", T_TRK(ti));
        cv_text_r(232, 2, &AF_S, lv->snap_mode ? "SNAP DCA" : "VCA ENV", lv->snap_mode ? T_ACCENT : T_DIM, T_SURF);
        /* Draw 16-voice panner dots around center axis */
        cv_line(8, top_mid, 232, top_mid, T_DIM);
        for (i = 0u; i < NVOICE; i++) {
            int32_t x = 14 + (int32_t)i * 13;
            int32_t py = top_mid - ((int32_t)rt->v_pan[i] * (top_mid - 16)) / 64;
            int live = trk[ti].v[i].active != 0u;
            cv_line(x + 3, top_mid, x + 3, py, live ? T_THEME : T_DIM);
            cv_rrect(x, py - 3, 7, 6, 2, live ? T_ACCENT : T_RAISE, T_SURF);
        }
        if (wide) {
            int32_t ymid = 146;
            cv_line(8, 102, 232, 102, T_RAISE);
            cv_text(8, 106, &AF_S, "VOICEMOD 1..16 OFFSETS", T_MID);
            cv_line(8, ymid, 232, ymid, T_DIM);
            for (i = 0u; i < NVOICE; i++) {
                int32_t x = 14 + (int32_t)i * 13;
                int32_t vv = ((int32_t)lv->vmod_val[i] * (int32_t)lv->vmod_amt) / 100;
                int32_t bh = clamp(vv * 26 / 64, -26, 26);
                if (bh >= 0) cv_rrect(x, ymid - bh, 8, bh + 2, 1, T_THEME, T_SURF);
                else         cv_rrect(x, ymid, 8, (-bh) + 2, 1, T_ACCENT, T_SURF);
            }
        }
        cv_text(8, h - 12, &AF_S, "16 PAN MAPS / VOICEMOD / SOSTENUTO", T_DIM);
    } else if (g == GR_LFO_STEP) {
        uint32_t ln = lv->step_lfo_len ? lv->step_lfo_len : 16u;
        uint32_t show = ln > 32u ? 32u : ln;
        int32_t wide = (h >= 150), top_mid = wide ? 56 : mid;
        cv_text(8, 2, &AF_S, lv->step_lfo_mode == 2u ? "STEP LFO [SEMI LOCK]" : "STEP LFO (64p)", T_TRK(ti));
        cv_line(8, top_mid, 232, top_mid, T_DIM);
        for (i = 0u; i < show; i++) {
            int32_t bw = 216 / (int32_t)show - 1;
            if (bw < 3) bw = 3;
            int32_t bx = 10 + (int32_t)i * (216 / (int32_t)show);
            int32_t val = lv->step_lfo_val[i];
            int32_t yv = clamp((val * (top_mid - 16)) / 64, -(top_mid - 16), top_mid - 16);
            int cur = (i == (rt->step_pos % show));
            if (yv >= 0) cv_rrect(bx, top_mid - yv, bw, yv + 2, 1, cur ? T_ACCENT : T_THEME, T_SURF);
            else         cv_rrect(bx, top_mid, bw, (-yv) + 2, 1, cur ? T_ACCENT : T_THEME, T_SURF);
        }
        if (wide) {
            cv_line(8, 102, 232, 102, T_RAISE);
            cv_text(8, 106, &AF_S, "STAGGER V1-8 + ENVQ", T_MID);
            for (i = 0u; i < 8u; i++) {
                int32_t x = 14 + (int32_t)i * 27;
                int32_t ph = ((int32_t)i * (int32_t)lv->lfo_stagger * 52) / 800;
                cv_frame(x, 122, 20, 56, T_DIM);
                cv_rrect(x + 2, 174 - clamp(ph, 4, 52), 16, 4, 1, T_ACCENT, T_SURF);
            }
        }
        cv_text(8, h - 12, &AF_S, lv->env_loop ? "ENV LOOP ON / STAGGER" : "TURN K3 STAGGR / K4 ENVQ", T_DIM);
    }
    (void)c;
}

#endif /* UNLEASHED_UL_L45_UI_C */
