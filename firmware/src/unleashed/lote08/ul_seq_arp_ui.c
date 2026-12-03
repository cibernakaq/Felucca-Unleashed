/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote B (v0.26): Hybrid Sequencer (SEQ MIX) & Modern Arpeggiator (ARP PRO + graph_arp) UI */
#ifndef UNLEASHED_UL_SEQ_ARP_UI_C
#define UNLEASHED_UL_SEQ_ARP_UI_C

static const char *const TS_LYR_NAMES[TS_LYR_N] = {"OVR", "FILL", "HARM", "ACMP"};
static const char *const TS_PRT_NAMES[TS_PRT_N] = {"OVR", "ADD", "APPND"};

static int ul_lote08_ui_page(uint32_t g)
{
    return g == GR_TS_MIX || g == GR_ARP_PRO || g == GR_ARP_SEQ || g == GR_ARP_TAP;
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

    if (g == GR_ARP_SEQ) {
        const ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
        uint32_t ucnt = up_pat_count();
        uint32_t total_src = 1u + NPATTERNS + ucnt;
        if (c == 0u) {
            *lb = "SRC";
            if (ac->pat_src == 0u) str_cpy(val, "TRK", 7);
            else if (ac->pat_src <= NPATTERNS) {
                val[0] = 'P';
                if (ac->pat_src < 10u) { val[1] = '0'; val[2] = (char)('0' + ac->pat_src); val[3] = 0; }
                else { fmt_int(val + 1, ac->pat_src); }
            } else {
                uint32_t u = ac->pat_src - NPATTERNS;
                val[0] = 'U';
                if (u < 10u) { val[1] = '0'; val[2] = (char)('0' + u); val[3] = 0; }
                else { fmt_int(val + 1, (int32_t)u); }
            }
            *ratio = total_src > 1u ? (int32_t)(ac->pat_src % total_src) * 1000 / (int32_t)(total_src - 1u) : 0;
            return ac->pat_src > 0u;
        }
        if (c == 1u) {
            static const char *const R_NM[12] = {
                "LOW", "1ST", "C4", "LOW+S", "1ST+S", "C4+S",
                "LOW/C", "1ST/C", "C4/C", "LW+SC", "1S+SC", "C4+SC"
            };
            uint32_t ridx = (ac->root_mode % 3u) + ((ac->seq_flags & ARPSF_SCALE) ? 3u : 0u) +
                            ((ac->seq_flags & ARPSF_CONT) ? 6u : 0u);
            *lb = "ROOT";
            str_cpy(val, R_NM[ridx % 12u], 7);
            *ratio = (int32_t)ridx * 1000 / 11;
            return ridx != 0u;
        }
        if (c == 2u) {
            *lb = "OFST";
            fmt_int(val, ac->step_off);
            *ratio = ((int32_t)ac->step_off + 16) * 1000 / 32;
            return ac->step_off != 0;
        }
        *lb = "ENTR";
        fmt_int(val, ac->entropy);
        *unit = "%";
        *ratio = (int32_t)ac->entropy * 10;
        return ac->entropy > 0u;
    }

    if (g == GR_ARP_TAP) {
        const ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
        const ul_arp_rt_t *rt = &ul_arp_rt[ti];
        if (c == 0u) {
            *lb = "DRIFT";
            fmt_int(val, ac->step_drift);
            *unit = "%";
            *ratio = (int32_t)ac->step_drift * 10;
            return ac->step_drift > 0u;
        }
        if (c == 1u) {
            *lb = "TAP";
            if (rt->tap_bpm) {
                fmt_int(val, rt->tap_bpm);
                *unit = "B";
                *ratio = clamp(((int32_t)rt->tap_bpm - 40) * 1000 / 200, 0, 1000);
                return 1;
            }
            str_cpy(val, "HIT >", 7);
            *ratio = 0;
            return 0;
        }
        if (c == 2u) {
            *lb = "SWING";
            fmt_int(val, trk[ti].p[P_ASWING]);
            *unit = "%";
            *ratio = clamp((int32_t)trk[ti].p[P_ASWING] * 10, 0, 1000);
            return trk[ti].p[P_ASWING] != 0;
        }
        *lb = "RESET";
        str_cpy(val, "ZERO", 7);
        *ratio = 0;
        return 0;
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
    } else if (g == GR_ARP_SEQ) {
        ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
        uint32_t total_src = 1u + NPATTERNS + up_pat_count();
        if (c == 0u) {
            int32_t cur = (int32_t)ac->pat_src + s;
            if (cur < 0) cur = (int32_t)total_src - 1;
            if (cur >= (int32_t)total_src) cur = 0;
            ac->pat_src = (uint8_t)cur;
        } else if (c == 1u) {
            int32_t ridx = (int32_t)((ac->root_mode % 3u) + ((ac->seq_flags & ARPSF_SCALE) ? 3u : 0u) +
                                     ((ac->seq_flags & ARPSF_CONT) ? 6u : 0u));
            ridx = (ridx + 12 + (s > 0 ? 1 : -1)) % 12;
            ac->root_mode = (uint8_t)(ridx % 3);
            ac->seq_flags = (uint8_t)((ac->seq_flags & ~(ARPSF_SCALE | ARPSF_CONT)) |
                                      ((ridx >= 3 && (ridx % 6) >= 3) ? ARPSF_SCALE : 0u) |
                                      (ridx >= 6 ? ARPSF_CONT : 0u));
        } else if (c == 2u) {
            ac->step_off = (int8_t)clamp((int32_t)ac->step_off + s, -16, 16);
        } else {
            ac->entropy = (uint8_t)clamp((int32_t)ac->entropy + s * 5, 0, 100);
        }
    } else if (g == GR_ARP_TAP) {
        ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
        ul_arp_rt_t *rt = &ul_arp_rt[ti];
        if (c == 0u) {
            ac->step_drift = (uint8_t)clamp((int32_t)ac->step_drift + s * 5, 0, 100);
        } else if (c == 1u) {
            ul_arp_rhythm_tap(&trk[ti]);
        } else if (c == 2u) {
            trk[ti].p[P_ASWING] = (int16_t)clamp((int32_t)trk[ti].p[P_ASWING] + s * 2, 0, 100);
        } else {
            ac->step_drift = 0u;
            ac->entropy = 0u;
            ac->step_off = 0;
            rt->drift_q8 = 0;
            rt->tap_bpm = 0u;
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

    if (g == GR_ARP_SEQ) {
        const ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
        const ul_arp_rt_t *rt = &ul_arp_rt[ti];
        int32_t bot = h - 14;
        char hdr[32], sname[14];
        ul_seqarp_step_t tmp;
        sname[0] = 0;
        ul_arp_pat_read_step(t, ac, 0u, &tmp, sname);
        str_cpy(hdr, "SEQARP ", 8);
        str_cpy(hdr + str_len(hdr), sname[0] ? sname : "TRK", 12);
        cv_text(8, 2, &AF_S, hdr, T_TRK(ti));

        char trs[20];
        trs[0] = 0;
        if (t->p[P_AMODE] == AM_SEQARP && rt->seq_root_note) {
            if (rt->seq_last_trans >= 0) { str_cpy(trs, "+", 2); fmt_int(trs + 1, rt->seq_last_trans); }
            else fmt_int(trs, rt->seq_last_trans);
            str_cpy(trs + str_len(trs), "st", 3);
        } else {
            str_cpy(trs, ac->seq_flags & ARPSF_CONT ? "CONT" : "SYNC", 6);
        }
        cv_text_r(232, 2, &AF_S, trs, T_ACCENT, T_SURF);

        uint32_t plen = ul_arp_pat_len(t, ac);
        if (!plen) plen = 16u;
        uint32_t show_n = plen > 16u ? 16u : plen;
        uint32_t cur_s = rt->seq_step ? (rt->seq_step - 1u) % show_n : 0u;
        for (i = 0; i < show_n; i++) {
            int32_t bx = 10 + (int32_t)i * 14;
            int32_t off = (int32_t)ac->step_off % (int32_t)plen;
            if (off < 0) off += (int32_t)plen;
            uint32_t si = (i + (uint32_t)off) % plen;
            ul_seqarp_step_t ps;
            ul_arp_pat_read_step(t, ac, si, &ps, 0);
            int is_cur = (t->p[P_AMODE] == AM_SEQARP && t->nheld && i == cur_s);
            if (ps.time == ST_TIE) {
                cv_rrect(bx, bot - 16, 10, 6, 1, is_cur ? T_TEXT : T_MID, T_SURF);
            } else if (ps.time != ST_NOTE || ps.n == 0u) {
                cv_rect(bx, bot - 2, 10, 2, is_cur ? T_TEXT : T_DIM);
            } else {
                int32_t nt = clamp((int32_t)ps.notes[0] + (t->p[P_AMODE] == AM_SEQARP ? rt->seq_last_trans : 0), 24, 108);
                int32_t py = clamp(bot - 6 - ((nt - 36) * (bot - 22) / 48), 16, bot - 6);
                uint16_t col = is_cur ? T_ACCENT : (ps.n > 1u ? T_THEME : T_TRK(ti));
                cv_rrect(bx, py, 10, 7, 2, col, T_SURF);
            }
        }
        return;
    }

    if (g == GR_ARP_TAP) {
        const ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
        const ul_arp_rt_t *rt = &ul_arp_rt[ti];
        int32_t mid = h / 2;
        char hdr[32];
        str_cpy(hdr, "TAP ", 5);
        if (rt->tap_bpm) {
            fmt_int(hdr + 4, rt->tap_bpm);
            str_cpy(hdr + str_len(hdr), "B ", 3);
        } else {
            str_cpy(hdr + 4, "--B ", 5);
        }
        str_cpy(hdr + str_len(hdr), N_DIV[clamp(t->p[P_ARATE], 0, (int32_t)NELEM(N_DIV) - 1)], 8);
        cv_text(8, 2, &AF_S, hdr, T_THEME);
        cv_line(12, mid, 228, mid, T_DIM);
        for (i = 0; i < 16u; i++) {
            int32_t gx = 16 + (int32_t)i * 13;
            uint32_t hsh = (i * 73u + 19u) & 15u;
            int32_t jit = (((int32_t)hsh - 8) * (int32_t)ac->step_drift) / 140;
            int32_t px = clamp(gx + jit, 10, 228);
            cv_line(gx, mid - 12, gx, mid + 12, T_RAISE);
            cv_rrect(px - 2, mid - 8, 5, 16, 1, ac->step_drift ? T_ACCENT : T_MID, T_SURF);
        }
        if (h >= 140) {
            char sub[28];
            str_cpy(sub, "DRIFT ", 7);
            fmt_int(sub + 6, (int32_t)ac->step_drift);
            str_cpy(sub + str_len(sub), "%", 2);
            cv_rect(8, h - 28, 224, 1, T_RAISE);
            cv_text(8, h - 20, &AF_S, sub, ac->step_drift ? T_ACCENT : T_MID);
            cv_text_r(232, h - 20, &AF_S, rt->tap_bpm ? "TAP LOCK" : "FREE CLOCK", T_DIM, T_SURF);
        }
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
