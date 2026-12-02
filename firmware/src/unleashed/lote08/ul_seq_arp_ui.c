/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote B (v0.26): Hybrid Sequencer (SEQ MIX) & Modern Arpeggiator (ARP PRO + graph_arp) UI */
#ifndef UNLEASHED_UL_SEQ_ARP_UI_C
#define UNLEASHED_UL_SEQ_ARP_UI_C

static const char *const TS_LYR_NAMES[TS_LYR_N] = {"OVR", "FILL", "HARM", "ACMP"};
static const char *const TS_PRT_NAMES[TS_PRT_N] = {"OVR", "ADD", "APPND"};

static int ul_lote08_ui_page(uint32_t g)
{
    return g == GR_TS_MIX || g == GR_ARP_PRO;
}

static void graph_arp_visual(const track_t *t, uint16_t c)
{
    uint32_t ti = trk_index(t) % NTRK, i;
    const ul_arp_rt_t *rt = &ul_arp_rt[ti];
    const ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
    int32_t h = (int32_t)graph_h(), top = 16, bot = h - 10;
    char hdr[32];
    str_cpy(hdr, N_AMODE[clamp(t->p[P_AMODE], 0, (int32_t)NELEM(N_AMODE) - 1)], sizeof hdr);
    if (ac->euclid_k) {
        str_cpy(hdr + str_len(hdr), " E", 3);
        fmt_int(hdr + str_len(hdr), ac->euclid_k);
    } else if (t->nheld) {
        str_cpy(hdr + str_len(hdr), " N=", 4);
        fmt_int(hdr + str_len(hdr), t->nheld);
    }
    cv_text(8, 2, &AF_S, hdr, c);

    if (ac->ratch_prob || ac->oct_prob || ac->mutate) {
        char pr[24] = "R";
        fmt_int(pr + str_len(pr), ac->ratch_prob);
        str_cpy(pr + str_len(pr), " O", 3);
        fmt_int(pr + str_len(pr), ac->oct_prob);
        str_cpy(pr + str_len(pr), " M", 3);
        fmt_int(pr + str_len(pr), ac->mutate);
        cv_text_r(230, 2, &AF_S, pr, T_MID, T_SURF);
    }

    /* 16-step live ARP trail bars */
    uint32_t head = rt->hist_w ? (rt->hist_w - 1u) & 15u : 15u;
    for (i = 0; i < 16u; i++) {
        int32_t bx = 10 + (int32_t)i * 14;
        uint8_t nte = rt->hist_note[i];
        int is_head = rt->hist_cnt && i == head;
        if (!nte || i >= rt->hist_cnt) {
            cv_rect(bx, bot - 2, 10, 2, T_DIM);
            continue;
        }
        int32_t norm = clamp(((int32_t)nte - 36) * (bot - top) / 48, 4, bot - top);
        int32_t py = bot - norm;
        uint16_t col = is_head ? T_ACCENT : c;
        cv_rrect(bx, py, 10, norm, 2, col, T_SURF);
        if (rt->hist_rat[i] > 1u)
            cv_rrect(bx + 3, py - 4 > 14 ? py - 4 : 14, 4, 3, 1, T_TEXT, T_SURF);
    }
}

static int ul_lote08_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    *unit = "";
    if (g == GR_TS_MIX) {
        const ts_trk_cfg_t *tc = &ts_cfg.trk[ti];
        const ts_trk_run_t *tr = &ts_run[ti];
        if (c == 0u) {
            *lb = "LAYER";
            str_cpy(val, TS_LYR_NAMES[tc->lyr_mode % TS_LYR_N], 7);
            *ratio = (int32_t)(tc->lyr_mode % TS_LYR_N) * 1000 / (TS_LYR_N - 1u);
            return tc->lyr_mode != TS_LYR_OVR;
        }
        if (c == 1u) {
            static const char *const SRC_N[6] = {"SELF", "TRK1", "TRK2", "TRK3", "TRK4", "ANY"};
            *lb = "KEYS<-";
            str_cpy(val, SRC_N[tc->live_src % 6u], 7);
            *ratio = (int32_t)(tc->live_src % 6u) * 1000 / 5;
            return tc->lyr_mode == TS_LYR_ACCOMP || tc->live_src != 0u;
        }
        if (c == 2u) {
            *lb = "COMMIT";
            str_cpy(val, TS_PRT_NAMES[tc->prt_mode % TS_PRT_N], 7);
            *ratio = (int32_t)(tc->prt_mode % TS_PRT_N) * 1000 / (TS_PRT_N - 1u);
            return tc->prt_mode != TS_PRT_OVR;
        }
        *lb = tr->undo_valid ? "CMT/UN" : "ADD>SQ";
        if (tr->last_commit) {
            fmt_int(val, tr->last_commit);
            str_cpy(val + str_len(val), "S", 2);
        } else {
            str_cpy(val, "TURN >", 7);
        }
        *ratio = tr->undo_valid ? 1000 : 500;
        return tr->undo_valid != 0u || tc->mode != TS_ENG_OFF;
    }

    if (g == GR_ARP_PRO) {
        const ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
        const ul_arp_rt_t *rt = &ul_arp_rt[ti];
        if (c == 0u) { *lb = "RATCH"; fmt_int(val, ac->ratch_prob); *unit = "%"; *ratio = (int32_t)ac->ratch_prob * 10; return ac->ratch_prob > 0u; }
        if (c == 1u) { *lb = "OCT+";  fmt_int(val, ac->oct_prob);   *unit = "%"; *ratio = (int32_t)ac->oct_prob * 10;   return ac->oct_prob > 0u; }
        if (c == 2u) { *lb = "MUTAT"; fmt_int(val, ac->mutate);     *unit = "%"; *ratio = (int32_t)ac->mutate * 10;     return ac->mutate > 0u; }
        *lb = rt->undo_valid ? "CAP/UN" : "ARP>SQ";
        if (ac->euclid_k) {
            val[0] = 'E';
            fmt_int(val + 1, ac->euclid_k);
        } else if (rt->last_cap) {
            fmt_int(val, rt->last_cap);
            str_cpy(val + str_len(val), "S", 2);
        } else {
            str_cpy(val, "TURN >", 7);
        }
        *ratio = rt->undo_valid ? 1000 : 500;
        return rt->undo_valid != 0u || ac->euclid_k > 0u;
    }
    return 0;
}

static void ul_lote08_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    int32_t step = s > 0 ? 1 : -1;
    if (!s) return;

    if (g == GR_TS_MIX) {
        ts_trk_cfg_t *tc = &ts_cfg.trk[ti];
        if (c == 0u) tc->lyr_mode = (uint8_t)((tc->lyr_mode + TS_LYR_N + step) % TS_LYR_N);
        else if (c == 1u) tc->live_src = (uint8_t)((tc->live_src + 6u + step) % 6u);
        else if (c == 2u) tc->prt_mode = (uint8_t)((tc->prt_mode + TS_PRT_N + step) % TS_PRT_N);
        else {
            if (s > 0) {
                uint32_t w = ts_commit_to_steps(ti, 1u, tc->prt_mode);
                char b[16];
                fmt_int(b, (int32_t)w);
                str_cpy(b + str_len(b), " ADDED", 7);
                ui_say("SEQ MIX: ", b);
            } else if (ts_undo_commit(ti)) {
                ui_say("SEQ MIX: ", "UNDONE");
            }
        }
    } else if (g == GR_ARP_PRO) {
        ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
        if (c == 0u) ac->ratch_prob = (uint8_t)clamp((int32_t)ac->ratch_prob + s * 5, 0, 100);
        else if (c == 1u) ac->oct_prob = (uint8_t)clamp((int32_t)ac->oct_prob + s * 5, 0, 100);
        else if (c == 2u) ac->mutate = (uint8_t)clamp((int32_t)ac->mutate + s * 5, 0, 100);
        else {
            if (s > 0) {
                uint32_t n = ul_arp_capture_to_seq(ti);
                char b[16];
                fmt_int(b, (int32_t)n);
                str_cpy(b + str_len(b), " STEPS", 7);
                ui_say("ARP -> SEQ ", b);
            } else if (ul_arp_undo_capture(ti)) {
                ui_say("ARP -> SEQ ", "UNDONE");
            } else {
                ac->euclid_k = (uint8_t)clamp((int32_t)ac->euclid_k + s, 0, 16);
            }
        }
    }
    ui.force = 1;
}

static void ul_lote08_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    const track_t *t = &trk[ti];
    int32_t h = (int32_t)graph_h();
    cv_oy = 0;

    if (g == GR_ARP_PRO) {
        graph_arp_visual(t, T_TRK(ti));
        return;
    }

    if (g == GR_TS_MIX) {
        const ts_trk_cfg_t *tc = &ts_cfg.trk[ti];
        const ts_trk_run_t *tr = &ts_run[ti];
        char hdr[28];
        str_cpy(hdr, "SKIFF + ", 9);
        str_cpy(hdr + str_len(hdr), TS_ENG_NAMES[tc->mode % TS_ENG_COUNT], 8);
        str_cpy(hdr + str_len(hdr), " [", 3);
        str_cpy(hdr + str_len(hdr), TS_LYR_NAMES[tc->lyr_mode % TS_LYR_N], 6);
        str_cpy(hdr + str_len(hdr), "]", 2);
        cv_text(8, 2, &AF_S, hdr, T_TRK(ti));

        /* Row 1 (top): Skiff base 16 steps */
        cv_text(8, 20, &AF_S, "SKF", T_MID);
        for (i = 0; i < 16u; i++) {
            int32_t bx = 36 + (int32_t)i * 12;
            uint32_t si = (ui.bank * 16u + i) % NSTEP;
            int has = (t->step[si].time == ST_NOTE);
            int cur = song.playing && (t->seq_idx == si);
            cv_rrect(bx, has ? 18 : 24, 9, has ? 14 : 6, 2, cur ? T_TEXT : (has ? T_TRK(ti) : T_DIM), T_SURF);
        }

        /* Row 2 (mid): Live Key Guide notes */
        cv_text(8, 44, &AF_S, "KEY", T_MID);
        for (i = 0; i < 8u; i++) {
            int32_t bx = 36 + (int32_t)i * 24;
            int on = i < tr->live_cnt && tr->live_notes[i];
            cv_rrect(bx, 44, 18, 10, 2, on ? T_ACCENT : T_DIM, T_SURF);
        }

        /* Row 3 (bot): Tessera Layer / Commit status bar */
        cv_text(8, h - 18, &AF_S, tc->mode ? "GEN" : "OFF", tc->mode ? T_THEME : T_DIM);
        cv_frame(36, h - 20, 190, 12, T_DIM);
        if (tc->mode || tc->lyr_mode != TS_LYR_OVR) {
            int32_t fw = tr->gate_on ? 186 : 48;
            cv_rrect(38, h - 18, fw, 8, 2, T_THEME, T_SURF);
        }
    }
    (void)c;
}

#endif /* UNLEASHED_UL_SEQ_ARP_UI_C */
