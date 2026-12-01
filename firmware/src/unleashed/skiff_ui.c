/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Skiff Suite (v0.16) Interactive UI Pages, .pool 512-Step Note/Range Editor,
 * FEEL Matrix, FREE TAKE BPM Picker, LANE MIX, ENV 2, STRUM/FOLLOW, SONG SND & ALL OPS. */
#ifndef UNLEASHED_SKIFF_UI_C
#define UNLEASHED_SKIFF_UI_C

/* UI-local cursors/state (kept small outside audio ISR) */
static uint8_t  sk_ui_note_slot;     /* selected note slot 0..3 inside step in NOTES */
static uint8_t  sk_ui_lane;          /* selected drum lane 0..7 in LANE MIX */
static uint8_t  sk_ui_take_q = 1u;   /* FREE TAKE quantize/keep-feel toggle */
static uint8_t  sk_ui_song_snd_row;  /* SONG SND row selector */
static uint8_t  sk_ui_fm_op;         /* ALL OPS focused operator 0..5 */

static int skiff_ui_page(uint32_t g)
{
    return g >= GR_SK_NOTES && g <= GR_SK_OPS;
}

/* --------------------- 512-Step .pool Note / Range Span Editor (NOTES) --- */
/* Edits individual note[slot] inside t->step[cursor] without mutating other voices in polyphony. */
static void sk_notes_get_span(uint32_t ti, uint32_t step_i, uint32_t nslot,
                              uint32_t *out_start, uint32_t *out_len, uint8_t *out_pitch)
{
    const track_t *t = &trk[ti % NTRK];
    uint32_t len = t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u;
    uint32_t i = step_i % len, s = i, e;
    const step_t *st = &t->step[i];
    uint8_t note = (nslot < st->n) ? st->note[nslot] : 0u;
    if (!note && st->time == ST_TIE) {
        /* Walk backward to find owning ST_NOTE */
        uint32_t steps_back = 0u;
        uint32_t p = i;
        while (steps_back < len) {
            p = p ? p - 1u : len - 1u;
            steps_back++;
            if (t->step[p].time == ST_NOTE && t->step[p].n) {
                s = p;
                note = t->step[p].note[nslot < t->step[p].n ? nslot : 0u];
                break;
            }
            if (t->step[p].time != ST_TIE) break;
        }
    }
    if (!note) { *out_start = i; *out_len = 0u; *out_pitch = 0u; return; }
    /* Walk forward while next step either is ST_TIE or has sk_step_ties holding `note` */
    e = 1u;
    while (e < len) {
        uint32_t nx = (s + e) % len;
        const step_t *ns = &t->step[nx];
        if (ns->time == ST_TIE) { e++; continue; }
        if (ns->time == ST_NOTE) {
            uint32_t ties = sk_step_ties(ti, nx, ns), k, found = 0u;
            for (k = 0; k < ns->n && k < 4u; k++)
                if (((ties >> k) & 1u) && ns->note[k] == note) { found = 1u; break; }
            if (found) { e++; continue; }
        }
        break;
    }
    *out_start = s;
    *out_len = e;
    *out_pitch = note;
}

static void sk_notes_resize_span(uint32_t ti, uint32_t start, uint32_t old_len, uint32_t new_len, uint8_t note)
{
    track_t *t = &trk[ti % NTRK];
    uint32_t plen = t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u, k, j;
    if (!note || new_len < 1u || new_len > plen) return;
    /* Copy track steps & ext into .pool buffer (never stack!) */
    memcpy(sk_ed_work, t->step, sizeof sk_ed_work);
    memcpy(sk_ed_ext, sk_step[ti], sizeof sk_ed_ext);
    memset(&sk_ed_keep, 0, sizeof sk_ed_keep);
    for (k = 1u; k < old_len; k++) {
        uint32_t idx = (start + k) % plen;
        step_t *ws = &sk_ed_work[idx];
        if (ws->time == ST_TIE) {
            ws->time = ST_REST;
            sk_ed_ext[idx] = 0u;
        } else if (ws->time == ST_NOTE) {
            uint32_t ties = sk_ed_ext[idx] & SK_TIE_MASK;
            for (j = 0; j < ws->n && j < 4u; j++) {
                if (((ties >> j) & 1u) && ws->note[j] == note) {
                    /* Remove tied duplicate note cleanly */
                    uint32_t r;
                    uint32_t nt = 0u;
                    for (r = 0; r < ws->n; r++) {
                        if (r == j) continue;
                        if (r > j) {
                            ws->note[r - 1u] = ws->note[r];
                            if ((ties >> r) & 1u) nt |= 1u << (r - 1u);
                        } else {
                            if ((ties >> r) & 1u) nt |= 1u << r;
                        }
                    }
                    ws->n--;
                    sk_ed_ext[idx] = (uint16_t)((sk_ed_ext[idx] & ~SK_TIE_MASK) | nt);
                    if (!ws->n && !ws->hit) ws->time = ST_REST;
                    break;
                }
            }
        }
    }
    for (k = 1u; k < new_len; k++) {
        uint32_t idx = (start + k) % plen;
        step_t *ws = &sk_ed_work[idx];
        if (ws->time == ST_REST && !ws->n && !ws->hit) {
            ws->time = ST_TIE;
        } else if (ws->time == ST_NOTE && ws->n < 4u) {
            uint32_t found = 0u;
            for (j = 0; j < ws->n; j++)
                if (ws->note[j] == note) { sk_ed_ext[idx] |= (uint16_t)(1u << j); found = 1u; break; }
            if (!found) {
                ws->note[ws->n] = note;
                sk_ed_ext[idx] |= (uint16_t)(1u << ws->n);
                ws->n++;
            }
        }
        sm_set(&sk_ed_keep, idx);
    }
    memcpy(t->step, sk_ed_work, sizeof t->step);
    memcpy(sk_step[ti], sk_ed_ext, sizeof sk_step[ti]);
    t->seq_active = 1u;
}

/* ----------------------------------------------------- Card Definitions --- */
static int skiff_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    static const char *const DIR_N_STR[DIR_N] = {"FWD", "REV", "PING", "RAND"};
    static const char *const STRUM_N_STR[STRUM_N] = {"DOWN", "UP", "ALT"};
    static const char *const FOL_N_STR[FOL_N] = {"KEY", "SCAL", "FIT"};
    static const char *const THR_N_STR[THR_N] = {"SNAP", "1BT", "4BT"};
    static const char *const LN_NAME[8] = {"BD", "SD", "CP", "CH", "OH", "TM", "RS", "CB"};
    uint32_t ti = song.sel % NTRK;
    const ul_skiff_trk_t *sk = &ul_ext.sk[ti];
    track_t *t = &trk[ti];
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;
    c &= 3u;

    switch (g) {
    case GR_SK_NOTES: {
        uint32_t st_i = ui.cursor % NSTEP, s_start, s_len;
        uint8_t pitch = 0u;
        step_t *st = &t->step[st_i];
        sk_notes_get_span(ti, st_i, sk_ui_note_slot, &s_start, &s_len, &pitch);
        if (c == 0u) {
            *lb = "VOICE";
            if (!pitch) str_cpy(val, "--", 4);
            else {
                fmt_int(val, (int32_t)sk_ui_note_slot + 1);
                str_cpy(val + str_len(val), "/", 2);
                fmt_int(val + str_len(val), st->n ? (int32_t)st->n : 1);
            }
            *ratio = pitch ? (int32_t)sk_ui_note_slot * 333 : 0;
            return 1;
        }
        if (c == 1u) {
            *lb = "LEN";
            fmt_int(val, (int32_t)s_len);
            *unit = "ST";
            *ratio = clamp((int32_t)s_len * 1000 / 16, 0, 1000);
            return s_len > 0u;
        }
        if (c == 2u) {
            *lb = "PITCH";
            if (!pitch) str_cpy(val, "--", 4);
            else {
                str_cpy(val, N_NOTE[pitch % 12u], 4);
                fmt_int(val + str_len(val), (int32_t)(pitch / 12u) - 1);
            }
            *ratio = pitch ? (int32_t)pitch * 1000 / 127 : 0;
            return pitch != 0u;
        }
        *lb = "TIE";
        if (!st->n || sk_ui_note_slot >= st->n) str_cpy(val, "--", 4);
        else {
            uint32_t tied = (sk_step_ties(ti, st_i, st) >> sk_ui_note_slot) & 1u;
            str_cpy(val, tied ? "ON" : "OFF", 4);
            *ratio = tied ? 1000 : 0;
            return tied != 0u;
        }
        return 0;
    }
    case GR_SK_FEEL: {
        uint32_t st_i = ui.cursor % NSTEP;
        const step_t *st = &t->step[st_i];
        int32_t n64 = sk_step_nudge64(ti, st_i, st);
        if (c == 0u) {
            *lb = "NUDGE";
            duell_fmt_signed(val, n64);
            *ratio = (n64 - SK_NUDGE_MIN) * 1000 / 63;
            return n64 != 0;
        }
        if (c == 1u) {
            uint32_t v = step_vel(st) ? step_vel(st) : 96u;
            *lb = "VEL";
            fmt_int(val, (int32_t)v);
            *ratio = (int32_t)v * 1000 / 127;
            return v != 96u;
        }
        if (c == 2u) {
            uint32_t fl = sk_step_flam(ti, st_i);
            *lb = "FLAM";
            str_cpy(val, fl ? "ON" : "OFF", 4);
            *ratio = fl ? 1000 : 0;
            return fl != 0u;
        }
        *lb = "DIR";
        str_cpy(val, DIR_N_STR[sk->dir % DIR_N], 6);
        *ratio = (int32_t)(sk->dir % DIR_N) * 333;
        return sk->dir != 0u;
    }
    case GR_SK_TAKE: {
        if (c == 0u) {
            *lb = "BPM";
            fmt_int(val, (int32_t)sk_free_bpm);
            *ratio = clamp(((int32_t)sk_free_bpm - 40) * 1000 / 200, 0, 1000);
            return 1;
        }
        if (c == 1u) {
            *lb = "OFFSET";
            fmt_int(val, sk_free_off_samp / 44);
            *unit = "MS";
            *ratio = 500;
            return sk_free_off_samp != 0;
        }
        if (c == 2u) {
            *lb = "BARS";
            fmt_int(val, (int32_t)(sk_free_bars ? sk_free_bars : 1u));
            *ratio = clamp((int32_t)sk_free_bars * 1000 / 32, 0, 1000);
            return 1;
        }
        *lb = "TAKE";
        str_cpy(val, sk_take_cnt ? "[OCT+]" : "--", 8);
        return sk_take_cnt > 0u;
    }
    case GR_SK_LANE: {
        uint32_t ln = sk_ui_lane & 7u;
        if (c == 0u) {
            *lb = "LANE";
            str_cpy(val, LN_NAME[ln], 4);
            *ratio = (int32_t)ln * 1000 / 7;
            return 1;
        }
        if (c == 1u) {
            int32_t pan = sk->dlane_pan[ln];
            *lb = "PAN";
            if (!pan) str_cpy(val, "C", 3);
            else { val[0] = pan < 0 ? 'L' : 'R'; fmt_int(val + 1, pan < 0 ? -pan : pan); }
            *ratio = (pan + 63) * 1000 / 126;
            return pan != 0;
        }
        if (c == 2u) {
            int32_t tu = sk->dlane_tune[ln];
            *lb = "TUNE";
            duell_fmt_signed(val, tu);
            *unit = "ST";
            *ratio = (tu + 24) * 1000 / 48;
            return tu != 0;
        }
        {
            int32_t dc = sk->dlane_decay[ln];
            *lb = "DECAY";
            duell_fmt_signed(val, dc);
            *ratio = (dc + 64) * 1000 / 127;
            return dc != 0;
        }
    }
    case GR_SK_ENV2: {
        static const char *const L[4] = {"ATK2", "DEC2", "SUS2", "REL2"};
        const uint8_t *ev = &sk->eg2_atk;
        *lb = L[c];
        fmt_int(val, ev[c]);
        *ratio = (int32_t)ev[c] * 1000 / 127;
        return ev[c] != 0u;
    }
    case GR_SK_STRUM: {
        if (c == 0u) {
            *lb = "STRUM";
            if (!sk->strum) str_cpy(val, "OFF", 4);
            else { fmt_int(val, sk->strum); *unit = "MS"; }
            *ratio = (int32_t)sk->strum * 10;
            return sk->strum > 0u;
        }
        if (c == 1u) {
            *lb = "ORDER";
            str_cpy(val, STRUM_N_STR[sk->strum_dir % STRUM_N], 6);
            *ratio = (int32_t)(sk->strum_dir % STRUM_N) * 500;
            return sk->strum_dir != 0u;
        }
        if (c == 2u) {
            *lb = "RECFL";
            str_cpy(val, ul_ext.sk_rec_feel ? "ON" : "OFF", 4);
            *ratio = ul_ext.sk_rec_feel ? 1000 : 0;
            return ul_ext.sk_rec_feel != 0u;
        }
        *lb = "THROW";
        str_cpy(val, THR_N_STR[sk->thr_ret % THR_N], 6);
        *ratio = (int32_t)(sk->thr_ret % THR_N) * 500;
        return sk->thr_ret != 0u;
    }
    case GR_SK_FOL: {
        if (c == 0u) {
            *lb = "FOLLOW";
            if (!sk->fol_src) str_cpy(val, "OFF", 4);
            else { val[0] = 'T'; fmt_int(val + 1, sk->fol_src); }
            *ratio = (int32_t)sk->fol_src * 250;
            return sk->fol_src != 0u;
        }
        if (c == 1u) {
            *lb = "MODE";
            str_cpy(val, FOL_N_STR[sk->fol_map % FOL_N], 6);
            *ratio = (int32_t)(sk->fol_map % FOL_N) * 500;
            return sk->fol_map != 0u;
        }
        if (c == 2u) {
            *lb = "SHIFT";
            duell_fmt_signed(val, sk->fol_root);
            *unit = "ST";
            *ratio = (sk->fol_root + 12) * 1000 / 24;
            return sk->fol_root != 0;
        }
        *lb = "SRC";
        if (sk->fol_src && sk->fol_src <= NTRK && sk_fol[sk->fol_src - 1u].n)
            str_cpy(val, N_NOTE[sk_fol[sk->fol_src - 1u].root % 12u], 4);
        else
            str_cpy(val, "--", 4);
        return 0;
    }
    case GR_SK_SONG: {
        uint32_t r = ui.song_row < CHAIN_ROWS ? ui.song_row : 0u;
        uint32_t st = ui.song_trk % NTRK;
        const sk_song_snd_t *ss = &sk_song_snd[r][st];
        if (c == 0u) {
            *lb = "ROW";
            fmt_int(val, (int32_t)r + 1);
            *ratio = (int32_t)r * 1000 / 15;
            return 1;
        }
        if (c == 1u) {
            *lb = "TRACK";
            val[0] = 'T'; fmt_int(val + 1, (int32_t)st + 1);
            *ratio = (int32_t)st * 333;
            return 1;
        }
        if (c == 2u) {
            *lb = "ENG";
            if (!ss->on) str_cpy(val, "KEEP", 5);
            else str_cpy(val, ENGINES[ss->engine % NENGINES]->name, 7);
            *ratio = ss->on ? ((int32_t)ss->engine * 1000 / (int32_t)NENGINES) : 0;
            return ss->on != 0u;
        }
        *lb = "PRESET";
        if (!ss->on) str_cpy(val, "--", 4);
        else { fmt_int(val, (int32_t)ss->preset + 1); *ratio = (int32_t)ss->preset * 1000 / 32; }
        return ss->on != 0u;
    }
    case GR_SK_OPS: {
        uint32_t opi = sk_ui_fm_op % 6u;
        const uint8_t *op = fm6_patch[ti] + (5u - opi) * FP_OP;
        if (c == 0u) {
            *lb = "OP";
            val[0] = 'O'; val[1] = 'P'; fmt_int(val + 2, (int32_t)opi + 1);
            *ratio = (int32_t)opi * 200;
            return 1;
        }
        if (c == 1u) {
            *lb = "LEVEL";
            fmt_int(val, op[FP_OL]);
            *ratio = (int32_t)op[FP_OL] * 1000 / 99;
            return 1;
        }
        if (c == 2u) {
            *lb = "CRS";
            fmt_int(val, op[FP_FC]);
            *ratio = (int32_t)op[FP_FC] * 1000 / 31;
            return 1;
        }
        *lb = "DET";
        duell_fmt_signed(val, (int32_t)op[FP_DET] - 7);
        *ratio = (int32_t)op[FP_DET] * 1000 / 14;
        return op[FP_DET] != 7u;
    }
    default:
        break;
    }
    return 0;
}

/* ------------------------------------------------------ Knob Handlers --- */
static void skiff_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_skiff_trk_t *sk = &ul_ext.sk[ti];
    track_t *t = &trk[ti];
    c &= 3u;

    switch (g) {
    case GR_SK_NOTES: {
        uint32_t st_i = ui.cursor % NSTEP, s_start, s_len;
        uint8_t pitch = 0u;
        step_t *st = &t->step[st_i];
        sk_notes_get_span(ti, st_i, sk_ui_note_slot, &s_start, &s_len, &pitch);
        if (c == 0u) {
            uint32_t max_n = st->n ? st->n : 1u;
            sk_ui_note_slot = (uint8_t)((sk_ui_note_slot + max_n + (s > 0 ? 1u : max_n - 1u)) % max_n);
        } else if (c == 1u && pitch) {
            uint32_t plen = t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u;
            uint32_t nl = (uint32_t)clamp((int32_t)s_len + s, 1, (int32_t)plen);
            sk_notes_resize_span(ti, s_start, s_len, nl, pitch);
        } else if (c == 2u && st->n && sk_ui_note_slot < st->n) {
            st->note[sk_ui_note_slot] = (uint8_t)clamp((int32_t)st->note[sk_ui_note_slot] + s, 0, 127);
        } else if (c == 3u && st->n && sk_ui_note_slot < st->n) {
            uint32_t ties = sk_step_ties(ti, st_i, st);
            ties ^= 1u << sk_ui_note_slot;
            sk_step_set_ties(ti, st_i, ties);
        }
        break;
    }
    case GR_SK_FEEL: {
        uint32_t st_i = ui.cursor % NSTEP;
        step_t *st = &t->step[st_i];
        if (c == 0u) {
            int32_t v = clamp(sk_step_nudge64(ti, st_i, st) + s, SK_NUDGE_MIN, SK_NUDGE_MAX);
            sk_step_set_nudge64(ti, st_i, st, v);
            t->p[P_SQNT] = 0; /* reveal microtiming immediately when nudged */
        } else if (c == 1u) {
            uint32_t v = (uint32_t)clamp((int32_t)(step_vel(st) ? step_vel(st) : 96u) + s * 4, 1, 127);
            step_set_vel(st, v);
        } else if (c == 2u) {
            sk_step_set_flam(ti, st_i, (s > 0) ? 1u : (s < 0 ? 0u : (sk_step_flam(ti, st_i) ^ 1u)));
        } else {
            sk->dir = (uint8_t)((sk->dir + DIR_N + (s > 0 ? 1 : -1)) % DIR_N);
        }
        break;
    }
    case GR_SK_TAKE: {
        if (c == 0u) sk_free_bpm = (uint16_t)clamp((int32_t)sk_free_bpm + s, 40, 240);
        else if (c == 1u) sk_free_off_samp += s * 441;
        else if (c == 2u) sk_free_bars = (uint8_t)clamp((int32_t)(sk_free_bars ? sk_free_bars : 1) + s, 1, (int32_t)(NSTEP / 16u));
        else if (c == 3u && s > 0 && sk_take_cnt) {
            uint32_t n = sk_take_commit(ti, sk_free_bpm, sk_free_off_samp, sk_free_bars ? sk_free_bars : 1u, 1);
            ui_message(n ? "FREE TAKE APPLIED" : "NO NOTES FOUND");
        }
        break;
    }
    case GR_SK_LANE: {
        uint32_t ln = sk_ui_lane & 7u;
        if (c == 0u) sk_ui_lane = (uint8_t)((sk_ui_lane + 8u + (s > 0 ? 1 : -1)) & 7u);
        else if (c == 1u) sk->dlane_pan[ln] = (int8_t)clamp((int32_t)sk->dlane_pan[ln] + s * 4, -63, 63);
        else if (c == 2u) sk->dlane_tune[ln] = (int8_t)clamp((int32_t)sk->dlane_tune[ln] + s, -24, 24);
        else sk->dlane_decay[ln] = (int8_t)clamp((int32_t)sk->dlane_decay[ln] + s * 4, -64, 63);
        break;
    }
    case GR_SK_ENV2: {
        uint8_t *ev = &sk->eg2_atk;
        ev[c] = (uint8_t)clamp((int32_t)ev[c] + s * 4, 0, 127);
        break;
    }
    case GR_SK_STRUM: {
        if (c == 0u) sk->strum = (uint8_t)clamp((int32_t)sk->strum + s * 5, 0, 100);
        else if (c == 1u) sk->strum_dir = (uint8_t)((sk->strum_dir + STRUM_N + (s > 0 ? 1 : -1)) % STRUM_N);
        else if (c == 2u) ul_ext.sk_rec_feel = (s > 0) ? 1u : 0u;
        else sk->thr_ret = (uint8_t)((sk->thr_ret + THR_N + (s > 0 ? 1 : -1)) % THR_N);
        break;
    }
    case GR_SK_FOL: {
        if (c == 0u) sk->fol_src = (uint8_t)clamp((int32_t)sk->fol_src + s, 0, NTRK);
        else if (c == 1u) sk->fol_map = (uint8_t)((sk->fol_map + FOL_N + (s > 0 ? 1 : -1)) % FOL_N);
        else sk->fol_root = (int8_t)clamp((int32_t)sk->fol_root + s, -12, 12);
        break;
    }
    case GR_SK_SONG: {
        uint32_t r = ui.song_row < CHAIN_ROWS ? ui.song_row : 0u;
        uint32_t st = ui.song_trk % NTRK;
        sk_song_snd_t *ss = &sk_song_snd[r][st];
        if (c == 0u) ui.song_row = (uint8_t)clamp((int32_t)ui.song_row + s, 0, (int32_t)CHAIN_ROWS - 1);
        else if (c == 1u) ui.song_trk = (uint8_t)((ui.song_trk + NTRK + (s > 0 ? 1 : -1)) % NTRK);
        else if (c == 2u) {
            if (!ss->on && s > 0) {
                ss->on = 1u;
                ss->engine = trk[st].eng_req;
                ss->preset = trk[st].preset;
                ul_ext.sk_song_snd_on = 1u;
            } else if (ss->on) {
                int32_t ne = (int32_t)ss->engine + s;
                if (ne < 0) ss->on = 0u;
                else ss->engine = (uint8_t)(ne % NENGINES);
                if (ENGINES[ss->engine]->npresets) ss->preset %= ENGINES[ss->engine]->npresets;
            }
        } else if (ss->on && ENGINES[ss->engine]->npresets) {
            uint32_t np = ENGINES[ss->engine]->npresets;
            ss->preset = (uint8_t)((ss->preset + np + (s > 0 ? 1 : -1)) % np);
        }
        break;
    }
    case GR_SK_OPS: {
        uint32_t opi = sk_ui_fm_op % 6u;
        uint8_t *op = fm6_patch[ti] + (5u - opi) * FP_OP;
        if (c == 0u) sk_ui_fm_op = (uint8_t)((sk_ui_fm_op + 6u + (s > 0 ? 1 : -1)) % 6u);
        else if (c == 1u) { op[FP_OL] = (uint8_t)clamp((int32_t)op[FP_OL] + s * 2, 0, 99); fm6_adopt(ti); }
        else if (c == 2u) { op[FP_FC] = (uint8_t)clamp((int32_t)op[FP_FC] + s, 0, 31); fm6_adopt(ti); }
        else { op[FP_DET] = (uint8_t)clamp((int32_t)op[FP_DET] + s, 0, 14); fm6_adopt(ti); }
        break;
    }
    default:
        break;
    }
    ui.force = 1;
}

/* ----------------------------------------------------- Canvas Graphs --- */
static void skiff_ui_graph(uint32_t g, uint16_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    const track_t *t = &trk[ti];
    uint16_t tc = T_TRK(ti);
    cv_oy = 0;

    switch (g) {
    case GR_SK_NOTES: {
        /* Compact multi-note span view around current page */
        uint32_t base = (ui.cursor / 16u) * 16u, len = t->p[P_SLEN] ? (uint32_t)t->p[P_SLEN] : 1u;
        cv_text(8, 4, &AF_S, "NOTES SPAN / TIES", tc);
        for (i = 0; i < 16u && base + i < len; i++) {
            uint32_t si = base + i;
            int32_t x = 8 + (int32_t)i * 14;
            const step_t *st = &t->step[si];
            uint32_t ties = sk_step_ties(ti, si, st), k;
            cv_rect(x, 22, 12, 80, (si == ui.cursor) ? T_RAISE : T_BG);
            if (si == ui.cursor) cv_frame(x, 22, 12, 80, tc);
            for (k = 0; k < st->n && k < 4u; k++) {
                int32_t y = 84 - (int32_t)k * 16;
                uint16_t bc = (si == ui.cursor && k == sk_ui_note_slot) ? T_ACCENT : tc;
                if ((ties >> k) & 1u)
                    cv_rect(x - 3, y + 2, 14, 6, bc);
                else
                    cv_rrect(x + 1, y, 10, 10, 2, bc, T_SURF);
            }
            if (st->time == ST_TIE)
                cv_rect(x - 3, 52, 14, 6, T_MID);
        }
        break;
    }
    case GR_SK_FEEL: {
        /* 16-tile micro-timing, velocity & flam matrix over current page (0..31 -> 512 steps) */
        uint32_t base = (ui.cursor / 16u) * 16u;
        cv_text(8, 4, &AF_S, "FEEL MATRIX 1/64", tc);
        for (i = 0; i < 16u; i++) {
            uint32_t si = base + i;
            const step_t *st = &t->step[si];
            int32_t tx = 8 + (int32_t)(i & 7u) * 28, ty = 22 + (int32_t)(i >> 3) * 44;
            int32_t n64 = sk_step_nudge64(ti, si, st);
            uint32_t vel = step_vel(st) ? step_vel(st) : 96u;
            uint32_t fl = sk_step_flam(ti, si);
            cv_rrect(tx, ty, 24, 38, 3, (si == ui.cursor) ? T_RAISE : T_BG, T_SURF);
            if (si == ui.cursor) cv_frame(tx, ty, 24, 38, tc);
            /* Vertical velocity fill */
            if (st->time == ST_NOTE) {
                int32_t vh = clamp((int32_t)vel * 24 / 127, 2, 24);
                cv_rect(tx + 4, ty + 30 - vh, 16, vh, (st->flags & SF_ACCENT) ? T_ACCENT : tc);
            }
            /* Horizontal 1/64 nudge tick */
            cv_rect(tx + 2, ty + 34, 20, 1, T_DIM);
            cv_rect(tx + 11 + n64 * 9 / 32, ty + 32, 3, 4, n64 ? T_ACCENT : T_TEXT);
            if (fl) cv_rect(tx + 18, ty + 3, 4, 4, T_ACCENT);
        }
        break;
    }
    case GR_SK_TAKE: {
        char b[24];
        cv_text(8, 4, &AF_S, "FREE TAKE RECORDER", tc);
        str_cpy(b, "EV ", 4); fmt_int(b + 3, sk_take_cnt);
        cv_text(8, 26, &AF_M, b, T_TEXT);
        str_cpy(b, "BPM ", 5); fmt_int(b + 4, sk_free_bpm);
        cv_text(8, 52, &AF_L, b, tc);
        cv_text(8, 92, &AF_S, sk_take_cnt ? "TURN K4 RIGHT OR [OCT+] COMMIT" : "PLAY KEYS STOPPED TO CAPTURE", T_MID);
        break;
    }
    case GR_SK_LANE: {
        uint32_t ln = sk_ui_lane & 7u;
        cv_text(8, 4, &AF_S, "DRUM LANE MIX", tc);
        for (i = 0; i < 8u; i++) {
            int32_t bx = 10 + (int32_t)i * 28, pan = ul_ext.sk[ti].dlane_pan[i];
            int32_t dec = ul_ext.sk[ti].dlane_decay[i];
            int32_t bh = clamp(40 + dec / 2, 8, 72);
            cv_rrect(bx, 22, 22, 82, 2, (i == ln) ? T_RAISE : T_BG, T_SURF);
            cv_rect(bx + 5, 90 - bh, 12, bh, (i == ln) ? T_ACCENT : tc);
            cv_rect(bx + 10 + pan * 8 / 64, 94, 3, 4, T_TEXT);
        }
        break;
    }
    case GR_SK_ENV2: {
        const ul_skiff_trk_t *sk = &ul_ext.sk[ti];
        int32_t a = 6 + sk->eg2_atk * 46 / 127, d = 8 + sk->eg2_dec * 46 / 127;
        int32_t r = 8 + sk->eg2_rel * 54 / 127, sy = 88 - sk->eg2_sus * 64 / 127;
        int32_t x0 = 12, x1 = x0 + a, x2 = x1 + d, x3 = 226 - r;
        if (x2 > x3) x2 = x3;
        cv_text(8, 4, &AF_S, "ENV 2 -> MOD MATRIX", tc);
        cv_rect(12, 90, 216, 1, T_RAISE);
        cv_line_t(x0, 88, x1, 24, tc, 2);
        cv_line_t(x1, 24, x2, sy, tc, 2);
        cv_line_t(x2, sy, x3, sy, tc, 2);
        cv_line_t(x3, sy, 226, 88, tc, 2);
        break;
    }
    case GR_SK_STRUM:
    case GR_SK_FOL: {
        const ul_skiff_trk_t *sk = &ul_ext.sk[ti];
        cv_text(8, 4, &AF_S, g == GR_SK_STRUM ? "CHORD STRUM / THROW" : "CHORD FOLLOW", tc);
        if (g == GR_SK_STRUM) {
            for (i = 0; i < 4u; i++) {
                int32_t x = 24 + (int32_t)i * (6 + (int32_t)sk->strum / 4);
                int32_t y = 84 - (sk->strum_dir == STRUM_UP ? (int32_t)(3u - i) : (int32_t)i) * 14;
                cv_rrect(x, y, 22, 10, 2, tc, T_SURF);
            }
        } else {
            for (i = 0; i < NTRK; i++) {
                int32_t rx = 14 + (int32_t)i * 54;
                int active = (sk->fol_src == i + 1u) || (i == ti);
                cv_rrect(rx, 36, 46, 42, 4, active ? T_TRK(i) : T_RAISE, T_SURF);
                char tb[3] = {'T', (char)('1' + i), 0};
                cv_text_in(rx, 50, 46, &AF_M, tb, active ? T_INK : T_MID, active ? T_TRK(i) : T_RAISE);
            }
        }
        break;
    }
    case GR_SK_SONG: {
        uint32_t r = ui.song_row < CHAIN_ROWS ? ui.song_row : 0u;
        cv_text(8, 4, &AF_S, "SONG SECTION PRESETS", tc);
        for (i = 0; i < NTRK; i++) {
            const sk_song_snd_t *ss = &sk_song_snd[r][i];
            int32_t y = 24 + (int32_t)i * 22;
            char line[24];
            line[0] = 'T'; line[1] = (char)('1' + i); line[2] = ' '; line[3] = 0;
            str_cpy(line + 3, ss->on ? ENGINES[ss->engine % NENGINES]->name : "KEEP", 12);
            cv_rrect(8, y, 224, 18, 3, (i == ui.song_trk % NTRK) ? T_RAISE : T_BG, T_SURF);
            cv_rect(10, y + 3, 4, 12, T_TRK(i));
            cv_text(18, y + 2, &AF_S, line, ss->on ? T_TEXT : T_MID);
        }
        break;
    }
    case GR_SK_OPS: {
        const uint8_t *pt = fm6_patch[ti];
        uint32_t sel = sk_ui_fm_op % 6u;
        cv_text(8, 4, &AF_S, "FM6 ALL OPERATORS", tc);
        for (i = 0; i < 6u; i++) {
            const uint8_t *op = pt + (5u - i) * FP_OP;
            int32_t bx = 10 + (int32_t)i * 37, lvl = clamp((int32_t)op[FP_OL] * 66 / 99, 2, 66);
            cv_rrect(bx, 22, 32, 82, 3, (i == sel) ? T_RAISE : T_BG, T_SURF);
            cv_rect(bx + 7, 94 - lvl, 18, lvl, (i == sel) ? T_ACCENT : tc);
            char onm[3] = {(char)('1' + i), 0};
            cv_text_in(bx, 96, 32, &AF_S, onm, T_MID, (i == sel) ? T_RAISE : T_BG);
        }
        break;
    }
    default:
        break;
    }
}

#endif /* UNLEASHED_SKIFF_UI_C */
