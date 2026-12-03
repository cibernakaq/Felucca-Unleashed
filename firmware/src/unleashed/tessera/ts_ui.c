/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Theo Dainis (Tessera), Felucca Unleashed Contributors
 * Tessera Suite UI Pages, Live Generator Visualizers, 112-col MOD SCOPE,
 * Organic TIDE/SWARM Meters, PIECE Arc Curve, GENERATE Picker & Night LANDSCAPE. */
#ifndef UNLEASHED_TS_UI_C
#define UNLEASHED_TS_UI_C

static uint8_t ts_ui_cord_sel;     /* selected cord 0..15 in CORDS */
static uint8_t ts_ui_usr_deg;      /* selected degree 0..11 in MICRO 61 USER */
static uint8_t ts_ui_print_bars = 4u;

static const char *const TS_ENG_NAMES[TS_ENG_COUNT] = {
    "OFF", "TURING", "EUCLID", "MARKOV", "MORPH", "ATLAS", "BOUNCE",
    "AWAKE", "POLY", "QUAD", "CONSTL", "SERIES", "CHORD", "ANSWER"
};
static const char *const TS_DIR_NAMES[TS_DIR_N] = {"FWD", "BACK", "PEND", "FOLD", "RAND", "DRUNK"};
static const char *const TS_FORM_NAMES[TS_FORM_N] = {"OFF", "AB", "ABAC", "ABCB", "AABA", "ABCA", "AABC"};
static const char *const TS_SHAPE_NAMES[TS_PL_N] = {"ARCH", "RISE", "FALL", "PLAT", "VLLY", "WAVE", "BLDS", "STEP", "FLAT", "USER"};
static const char *const TS_END_NAMES[TS_END_N] = {"STOP", "LOOP", "NEW", "FREE"};
static const char *const TS_SRC_NAMES[TS_CS_N] = {
    "OFF", "LFO", "ENV", "VEL", "KEY", "RAND", "S&H", "SLEW", "GATE", "NOTE", "CV",
    "DRFT", "TID1", "TID2", "TID3", "SWM1", "SWM2", "SWM3", "SWM4",
    "SWM5", "SWM6", "SWM7", "SWM8", "EOC", "ENRG", "BUSA", "BUSB",
    "MAC1", "MAC2", "MAC3", "MAC4"
};

static int ts_ui_page(uint32_t g)
{
    return g >= GR_TS_GEN && g <= GR_TS_SCL;
}

static void ts_dst_label(uint32_t dst, char *out)
{
    if (dst == TS_CD_OFF)         { str_cpy(out, "OFF", 7); return; }
    if (dst == TS_CD_PITCH)       { str_cpy(out, "PITCH", 7); return; }
    if (dst == TS_CD_CUT)         { str_cpy(out, "CUTOF", 7); return; }
    if (dst == TS_CD_SHP)         { str_cpy(out, "SHAPE", 7); return; }
    if (dst == TS_CD_AMP)         { str_cpy(out, "GAIN", 7); return; }
    if (dst == TS_CD_PAN)         { str_cpy(out, "PAN", 7); return; }
    if (dst == TS_CD_LEVEL)       { str_cpy(out, "LEVEL", 7); return; }
    if (dst == TS_CD_LFO_RTE)     { str_cpy(out, "LRATE", 7); return; }
    if (dst == TS_CD_LFO_DEP)     { str_cpy(out, "LDEP", 7); return; }
    if (dst == TS_CD_DLY)         { str_cpy(out, "DLY", 7); return; }
    if (dst == TS_CD_REV)         { str_cpy(out, "REV", 7); return; }
    if (dst == TS_CD_ENV_FLT)     { str_cpy(out, "EFLT", 7); return; }
    if (dst == TS_CD_TUR_PROB)    { str_cpy(out, "TPROB", 7); return; }
    if (dst == TS_CD_TUR_LEN)     { str_cpy(out, "TLEN", 7); return; }
    if (dst == TS_CD_EUC_PULSES)  { str_cpy(out, "EPULS", 7); return; }
    if (dst == TS_CD_EUC_ROT)     { str_cpy(out, "EROT", 7); return; }
    if (dst == TS_CD_MKV_LEAP)    { str_cpy(out, "MLEAP", 7); return; }
    if (dst == TS_CD_MKV_DENS)    { str_cpy(out, "MDENS", 7); return; }
    if (dst == TS_CD_MRP_POS)     { str_cpy(out, "MRPOS", 7); return; }
    if (dst == TS_CD_GRD_X)       { str_cpy(out, "ATX", 7); return; }
    if (dst == TS_CD_GRD_Y)       { str_cpy(out, "ATY", 7); return; }
    if (dst == TS_CD_GRD_DENS)    { str_cpy(out, "ATDNS", 7); return; }
    if (dst == TS_CD_GRD_TOMS)    { str_cpy(out, "ATTOM", 7); return; }
    if (dst == TS_CD_BNC_SPD)     { str_cpy(out, "BSPD", 7); return; }
    if (dst == TS_CD_BNC_ANG)     { str_cpy(out, "BANG", 7); return; }
    if (dst == TS_CD_CS_Y)        { str_cpy(out, "CSY", 7); return; }
    if (dst == TS_CD_CS_SIZE)     { str_cpy(out, "CSSZ", 7); return; }
    if (dst == TS_CD_CS_DENS)     { str_cpy(out, "CSDND", 7); return; }
    if (dst == TS_CD_AN_VARY)     { str_cpy(out, "ANVRY", 7); return; }
    if (dst == TS_CD_SHIFT)       { str_cpy(out, "SHIFT", 7); return; }
    if (dst == TS_CD_PLAY)        { str_cpy(out, "PLAY", 7); return; }
    if (dst == TS_CD_CLOCK)       { str_cpy(out, "CLOCK", 7); return; }
    if (dst == TS_CD_BUSA)        { str_cpy(out, "BUSA", 7); return; }
    if (dst == TS_CD_BUSB)        { str_cpy(out, "BUSB", 7); return; }
    if (dst >= TS_CD_M1_AMT && dst <= TS_CD_M16_AMT) {
        out[0] = 'M';
        fmt_int(out + 1, (int32_t)(dst - TS_CD_M1_AMT + 1u));
        return;
    }
    if (dst == TS_CD_FILL)        { str_cpy(out, "FILL", 7); return; }
    if (dst == TS_CD_TEMPO)       { str_cpy(out, "TEMPO", 7); return; }
    if (dst == TS_CD_VELO)        { str_cpy(out, "VELO", 7); return; }
    if (dst == TS_CD_MOD_DEPTH)   { str_cpy(out, "MDEP", 7); return; }
    if (dst == TS_CD_SEQ_DIR)     { str_cpy(out, "DIR", 7); return; }
    if (dst == TS_CD_SUB_HUM)     { str_cpy(out, "HUMAN", 7); return; }
    str_cpy(out, "DST", 7);
}

static int ts_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    const ts_trk_cfg_t *tc = &ts_cfg.trk[ti];
    ts_ensure_defaults();
    *unit = "";
    *ratio = 0;

    switch (g) {
    case GR_TS_GEN:
        if (c == 0u) {
            *lb = "MODE";
            str_cpy(val, TS_ENG_NAMES[tc->mode % TS_ENG_COUNT], 7);
            *ratio = (int32_t)tc->mode * 1000 / (TS_ENG_COUNT - 1u);
            return tc->mode != 0u;
        }
        if (c == 1u) {
            *lb = "SEED";
            fmt_int(val, tc->seed);
            *ratio = (int32_t)(tc->seed % 1000u);
            return tc->mode != 0u;
        }
        if (c == 2u) {
            int32_t v = 0, mx = 100;
            switch (tc->mode) {
            case TS_ENG_TURING:  *lb = "LEN";   v = tc->tur_len; mx = 16; break;
            case TS_ENG_EUCLID:  *lb = "STEPS"; v = tc->euc_steps; mx = 32; break;
            case TS_ENG_MARKOV:  *lb = "LEAP";  v = tc->mkv_leap; mx = 7; break;
            case TS_ENG_MORPH:   *lb = "POS";   v = tc->mrp_pos; mx = 100; *unit = "%"; break;
            case TS_ENG_ATLAS:   *lb = "MAP X"; v = tc->grd_x; mx = 255; break;
            case TS_ENG_BOUNCE:  *lb = "SPEED"; v = tc->bnc_speed; mx = 32; break;
            case TS_ENG_AWAKE:   *lb = "LEN A"; v = tc->awk_lena; mx = 8; break;
            case TS_ENG_POLY:    *lb = "SPAN";  v = tc->poly_span; mx = 4; break;
            case TS_ENG_QUAD:    *lb = "DIR";   v = tc->qd_dir; mx = 3; break;
            case TS_ENG_CONSTEL: *lb = "SIZE";  v = tc->cs_size; mx = 8; break;
            case TS_ENG_SERIES:  *lb = "START"; v = tc->sr_start; mx = 64; break;
            case TS_ENG_CHORD:   *lb = "PROG";  v = tc->ch_prog; mx = 12; break;
            case TS_ENG_ANSWER:  *lb = "STYLE"; v = tc->an_mode; mx = 7; break;
            default:             *lb = "PARAM"; v = 0; mx = 100; break;
            }
            fmt_int(val, v);
            *ratio = v * 1000 / (mx ? mx : 1);
            return tc->mode != 0u;
        }
        {
            int32_t v = 0, mx = 100;
            switch (tc->mode) {
            case TS_ENG_TURING:  *lb = "PROB";  v = tc->tur_prob; mx = 100; *unit = "%"; break;
            case TS_ENG_EUCLID:  *lb = "PULSE"; v = tc->euc_pulses; mx = 32; break;
            case TS_ENG_MARKOV:  *lb = "DENS";  v = tc->mkv_dens; mx = 100; *unit = "%"; break;
            case TS_ENG_MORPH:   *lb = "SPAN";  v = tc->mrp_span; mx = 4; break;
            case TS_ENG_ATLAS:   *lb = "DENS";  v = tc->grd_dens; mx = 100; *unit = "%"; break;
            case TS_ENG_BOUNCE:  *lb = tc->bnc_balls == 5u ? "FALL" : "BALLS"; v = tc->bnc_balls; mx = 5; break;
            case TS_ENG_AWAKE:   *lb = "PROB";  v = tc->awk_prob; mx = 100; *unit = "%"; break;
            case TS_ENG_POLY:    *lb = "DIV 1"; v = tc->poly_div[0]; mx = 16; break;
            case TS_ENG_QUAD:    *lb = "PROB";  v = tc->qd_prob; mx = 100; *unit = "%"; break;
            case TS_ENG_CONSTEL: *lb = "DENS";  v = tc->cs_dens; mx = 100; *unit = "%"; break;
            case TS_ENG_SERIES:  *lb = "INTV";  v = tc->sr_intv; mx = 7; break;
            case TS_ENG_CHORD:   *lb = "BRETH"; v = tc->ch_breath; mx = 8; break;
            case TS_ENG_ANSWER:  *lb = "VARY";  v = tc->an_vary; mx = 100; *unit = "%"; break;
            default:             *lb = "DENS";  v = 0; mx = 100; break;
            }
            fmt_int(val, v);
            *ratio = v * 1000 / (mx ? mx : 1);
            return tc->mode != 0u;
        }
    case GR_TS_GEN2:
        if (c == 0u) {
            if (tc->mode == TS_ENG_ATLAS) { *lb = "MAP Y"; fmt_int(val, tc->grd_y); *ratio = (int32_t)tc->grd_y * 1000 / 255; return 1; }
            if (tc->mode == TS_ENG_ANSWER) { *lb = "ECHO"; fmt_int(val, tc->an_echo); *unit = "%"; *ratio = (int32_t)tc->an_echo * 10; return tc->an_echo > 0; }
            if (tc->mode == TS_ENG_CHORD) { *lb = "STRUM"; fmt_int(val, tc->ch_strum); *unit = "ms"; *ratio = (int32_t)tc->ch_strum * 10; return tc->ch_strum > 0; }
            *lb = "ROT/Y"; fmt_int(val, tc->euc_rot); *ratio = (int32_t)tc->euc_rot * 1000 / 32; return tc->euc_rot > 0;
        }
        if (c == 1u) {
            *lb = "DIR";
            str_cpy(val, TS_DIR_NAMES[tc->seq_dir % TS_DIR_N], 7);
            *ratio = (int32_t)tc->seq_dir * 1000 / (TS_DIR_N - 1u);
            return tc->seq_dir != 0u;
        }
        if (c == 2u) {
            *lb = "N LEN";
            if (tc->nl_mode == TS_NL_STEP) str_cpy(val, "STEP", 7);
            else if (tc->nl_mode == TS_NL_HIT) str_cpy(val, "HIT", 7);
            else fmt_int(val, tc->nl_len ? tc->nl_len : 1);
            *ratio = (int32_t)tc->nl_len * 1000 / 16;
            return tc->nl_mode != 0u;
        }
        *lb = "FREEZE";
        fmt_int(val, ts_ui_print_bars);
        *unit = "b";
        *ratio = (int32_t)ts_ui_print_bars * 1000 / 32;
        return tc->mode != 0u;

    case GR_TS_SEVO:
        if (c == 0u) {
            uint8_t amt = tc->mode ? tc->ev_amount : tc->se_amount;
            *lb = tc->mode ? "EV AMT" : "SE AMT";
            fmt_int(val, amt); *unit = "%"; *ratio = (int32_t)amt * 10;
            return amt > 0u;
        }
        if (c == 1u) {
            uint8_t lck = tc->mode ? tc->ev_lock : tc->se_lock;
            *lb = "LOCK";
            fmt_int(val, lck); *unit = "%"; *ratio = (int32_t)lck * 10;
            return lck > 0u;
        }
        if (c == 2u) {
            static const char *const HOW[TS_SEVO_N] = {"DRIFT", "ORNMT", "RETRO", "INVRT", "ROTAT", "AUGMT"};
            *lb = "SE HOW";
            str_cpy(val, HOW[tc->se_how % TS_SEVO_N], 7);
            *ratio = (int32_t)tc->se_how * 1000 / (TS_SEVO_N - 1u);
            return tc->se_how > 0u;
        }
        *lb = "ACCLIM";
        fmt_int(val, tc->acc_lim);
        *ratio = (int32_t)tc->acc_lim * 1000 / 14;
        return tc->acc_lim != 7u;

    case GR_TS_TWK1:
        if (c == 0u) { *lb = "SHIFT"; fmt_int(val, tc->tw_shift); *unit = "st"; *ratio = (tc->tw_shift + 24) * 1000 / 48; return tc->tw_shift != 0; }
        if (c == 1u) { *lb = "DROP";  fmt_int(val, tc->tw_drop); *unit = "%"; *ratio = (int32_t)tc->tw_drop * 10; return tc->tw_drop > 0; }
        if (c == 2u) { *lb = "HUMAN"; fmt_int(val, tc->tw_human); *unit = "%"; *ratio = (int32_t)tc->tw_human * 10; return tc->tw_human > 0; }
        {
            static const char *const FOL[TS_FOL_N] = {"OFF", "SAME", "CHORD", "CNTRA", "BASS", "CANON", "HARM"};
            *lb = "FOLLOW";
            str_cpy(val, FOL[tc->tw_fol % TS_FOL_N], 7);
            *ratio = (int32_t)tc->tw_fol * 1000 / (TS_FOL_N - 1u);
            return tc->tw_fol > 0;
        }

    case GR_TS_TWK2:
        if (c == 0u) {
            static const char *const LOG[TS_LOG_N] = {"OFF", "AND", "OR", "XOR", "NOT"};
            *lb = "LOGIC";
            str_cpy(val, LOG[tc->tw_logic % TS_LOG_N], 7);
            *ratio = (int32_t)tc->tw_logic * 1000 / (TS_LOG_N - 1u);
            return tc->tw_logic > 0;
        }
        if (c == 1u) {
            *lb = "L SRC";
            if (!tc->tw_logic_src) str_cpy(val, "OFF", 7);
            else { val[0] = 'T'; fmt_int(val + 1, tc->tw_logic_src); }
            *ratio = (int32_t)tc->tw_logic_src * 1000 / NTRK;
            return tc->tw_logic_src > 0;
        }
        if (c == 2u) {
            static const char *const BR[TS_BR_N] = {"OFF", "COIN", "TOGGL", "LATCH"};
            *lb = "BRANCH";
            str_cpy(val, BR[tc->tw_branch % TS_BR_N], 7);
            *ratio = (int32_t)tc->tw_branch * 1000 / (TS_BR_N - 1u);
            return tc->tw_branch > 0;
        }
        *lb = "GRAVTY";
        fmt_int(val, tc->sd_gravity); *unit = "%"; *ratio = (int32_t)tc->sd_gravity * 10;
        return tc->sd_gravity > 0;

    case GR_TS_CORDS: {
        uint32_t ci = ts_ui_cord_sel % TS_CORD_LIVE;
        const ts_cord_t *cd = &ts_cfg.cords[ci];
        ts_rt.sc_cord = (uint8_t)ci;
        if (c == 0u) {
            *lb = "CORD";
            val[0] = 'M';
            fmt_int(val + 1, (int32_t)(ci + 1u));
            *ratio = (int32_t)ci * 1000 / (TS_CORD_LIVE - 1u);
            return cd->on != 0u;
        }
        if (c == 1u) {
            *lb = "SRC";
            str_cpy(val, TS_SRC_NAMES[cd->src % TS_CS_N], 7);
            *ratio = (int32_t)cd->src * 1000 / (TS_CS_N - 1u);
            return cd->src != 0u;
        }
        if (c == 2u) {
            *lb = "DST";
            ts_dst_label(cd->dst, val);
            *ratio = (int32_t)cd->dst * 1000 / (TS_CD_N - 1u);
            return cd->dst != 0u;
        }
        *lb = "AMT";
        fmt_int(val, cd->amt); *unit = "%";
        *ratio = (cd->amt + 100) * 1000 / 200;
        return cd->on && cd->amt != 0;
    }

    case GR_TS_ORG:
        if (c == 0u) { uint8_t s = tc->org_speed ? tc->org_speed : 50u; *lb = "TIDE SP"; fmt_int(val, s); *ratio = (int32_t)s * 10; return s != 50u; }
        if (c == 1u) { uint8_t r = tc->org_rate  ? tc->org_rate  : 50u; *lb = "SWRM RT"; fmt_int(val, r); *ratio = (int32_t)r * 10; return r != 50u; }
        if (c == 2u) {
            static const char *const BM[TS_BUS_N] = {"SUM", "MAX", "MIN", "DIFF"};
            *lb = "BUS A"; str_cpy(val, BM[ts_cfg.bus[0].mode % TS_BUS_N], 7);
            *ratio = (int32_t)ts_cfg.bus[0].mode * 1000 / 3; return ts_cfg.bus[0].mode != 0u;
        }
        *lb = "A LAG";
        fmt_int(val, ts_cfg.bus[0].lag);
        *ratio = (int32_t)ts_cfg.bus[0].lag * 1000 / 12;
        return ts_cfg.bus[0].lag > 0u;

    case GR_TS_PIECE:
        if (c == 0u) {
            *lb = "LENGTH";
            if (ts_cfg.lf.pl_len_idx == 0u) str_cpy(val, "FREE", 7);
            else { fmt_int(val, TS_PL_MINS[ts_cfg.lf.pl_len_idx % 22u]); *unit = "m"; }
            *ratio = (int32_t)ts_cfg.lf.pl_len_idx * 1000 / 21;
            return ts_cfg.lf.pl_len_idx > 0u;
        }
        if (c == 1u) {
            *lb = "SHAPE";
            str_cpy(val, TS_SHAPE_NAMES[ts_cfg.lf.pl_shape % TS_PL_N], 7);
            *ratio = (int32_t)ts_cfg.lf.pl_shape * 1000 / (TS_PL_N - 1u);
            return ts_cfg.lf.pl_shape > 0u;
        }
        if (c == 2u) {
            *lb = "PEAK";
            fmt_int(val, ts_cfg.lf.pl_peak); *unit = "%";
            *ratio = (int32_t)ts_cfg.lf.pl_peak * 10;
            return ts_cfg.lf.pl_peak != 60u;
        }
        *lb = "END";
        str_cpy(val, TS_END_NAMES[ts_cfg.lf.pl_end % TS_END_N], 7);
        *ratio = (int32_t)ts_cfg.lf.pl_end * 1000 / (TS_END_N - 1u);
        return ts_cfg.lf.pl_end > 0u;

    case GR_TS_LONG:
        if (c == 0u) {
            *lb = "CHAIN";
            str_cpy(val, TS_FORM_NAMES[ts_cfg.lf.ch_form % TS_FORM_N], 7);
            *ratio = (int32_t)ts_cfg.lf.ch_form * 1000 / (TS_FORM_N - 1u);
            return ts_cfg.lf.ch_form > 0u;
        }
        if (c == 1u) { *lb = "ENTRIE"; fmt_int(val, ts_cfg.lf.ent_amt); *unit = "%"; *ratio = (int32_t)ts_cfg.lf.ent_amt * 10; return ts_cfg.lf.ent_amt > 0u; }
        if (c == 2u) { *lb = "EN ARC"; fmt_int(val, ts_cfg.lf.en_arc);  *unit = "%"; *ratio = (int32_t)ts_cfg.lf.en_arc * 10;  return ts_cfg.lf.en_arc > 0u; }
        *lb = "RESTS"; fmt_int(val, ts_cfg.lf.en_rests); *unit = "%"; *ratio = (int32_t)ts_cfg.lf.en_rests * 10;
        return ts_cfg.lf.en_rests > 0u;

    case GR_TS_MAKE:
        if (c == 0u) { *lb = "STYLE"; str_cpy(val, TS_GEN_STYLE_NAMES[ts_cfg.lf.gen_style % 15u], 7); *ratio = (int32_t)(ts_cfg.lf.gen_style % 15u) * 1000 / 14; return 1; }
        if (c == 1u) { *lb = "SEED";  fmt_int(val, ts_cfg.lf.gen_seed ? ts_cfg.lf.gen_seed : 1337); *ratio = (int32_t)(ts_cfg.lf.gen_seed % 1000u); return 1; }
        if (c == 2u) { uint8_t v = ts_cfg.lf.gen_var ? ts_cfg.lf.gen_var : 100u; *lb = "VAR"; fmt_int(val, v); *unit = "%"; *ratio = (int32_t)v * 10; return 1; }
        *lb = ts_gen_bak.valid ? "GO/SWP" : "CREATE";
        str_cpy(val, "TURN >", 7);
        *ratio = ts_gen_bak.valid ? 1000 : 500;
        return ts_gen_bak.valid != 0u;

    case GR_TS_LAND:
        ts_rt.land_open = 1u;
        *lb = c == 0u ? "SKY" : c == 1u ? "MOON" : c == 2u ? "RAIN" : "WATER";
        str_cpy(val, "LIVE", 7);
        *ratio = 500;
        return 1;

    case GR_TS_SCL:
        if (c == 0u) {
            uint32_t total = TS_MICRO_COUNT + 2u + ul_scala_count();
            *lb = "MICRO";
            if (tc->micro_scl == 0u) str_cpy(val, "12-TET", 7);
            else if (tc->micro_scl <= TS_MICRO_COUNT) str_cpy(val, TS_MICRO_NAMES[tc->micro_scl - 1u], 7);
            else if (tc->micro_scl == TS_MICRO_COUNT + 1u) str_cpy(val, "USER", 7);
            else str_cpy(val, ul_scala_name(tc->micro_scl - (TS_MICRO_COUNT + 2u)), 7);
            *ratio = total > 1u ? (int32_t)tc->micro_scl * 1000 / (int32_t)(total - 1u) : 0;
            return tc->micro_scl != 0u;
        }
        if (c == 1u) {
            *lb = "DX7USR";
            if (!ts_dx7_sel[ti]) str_cpy(val, "OFF", 7);
            else { val[0] = 'U'; fmt_int(val + 1, ts_dx7_sel[ti]); }
            *ratio = (int32_t)ts_dx7_sel[ti] * 1000 / 32;
            return ts_dx7_sel[ti] != 0u;
        }
        if (c == 2u) {
            *lb = "KEY";
            fmt_int(val, ts_ui_usr_deg + 1u);
            *ratio = (int32_t)ts_ui_usr_deg * 1000 / 11;
            return tc->micro_scl == TS_MICRO_COUNT + 1u;
        }
        if (tc->micro_scl == TS_MICRO_COUNT + 1u) {
            *lb = "CENTS";
            fmt_int(val, ts_cfg.user_scale_c10[ts_ui_usr_deg % 12u] / 10);
            *unit = "c";
            *ratio = (ts_cfg.user_scale_c10[ts_ui_usr_deg % 12u] / 10 + 100) * 1000 / 200;
            return ts_cfg.user_scale_c10[ts_ui_usr_deg % 12u] != 0;
        }
        {
            uint32_t kcnt = ul_kbm_count();
            uint32_t ksel = ul_kbm_sel[ti % NTRK];
            *lb = "KBM";
            str_cpy(val, ksel ? ul_kbm_name(ksel - 1u) : "LINEAR", 7);
            *ratio = kcnt ? (int32_t)ksel * 1000 / (int32_t)kcnt : 0;
            return ksel != 0u;
        }

    default:
        return 0;
    }
}

static void ts_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ts_trk_cfg_t *tc = &ts_cfg.trk[ti];
    int32_t step = s > 0 ? 1 : -1;
    ts_ensure_defaults();
    if (!s) return;

    switch (g) {
    case GR_TS_GEN:
        if (c == 0u) {
            tc->mode = (uint8_t)((tc->mode + TS_ENG_COUNT + step) % TS_ENG_COUNT);
            ts_reset_track_seed(ti);
        } else if (c == 1u) {
            int32_t ns = (int32_t)tc->seed + s;
            tc->seed = (uint16_t)clamp(ns, 1, 9999);
            ts_reset_track_seed(ti);
        } else if (c == 2u) {
            switch (tc->mode) {
            case TS_ENG_TURING:  tc->tur_len   = (uint8_t)clamp((int32_t)tc->tur_len + step, 1, 16); break;
            case TS_ENG_EUCLID:  tc->euc_steps = (uint8_t)clamp((int32_t)tc->euc_steps + step, 1, 32); break;
            case TS_ENG_MARKOV:  tc->mkv_leap  = (uint8_t)clamp((int32_t)tc->mkv_leap + step, 1, 7); break;
            case TS_ENG_MORPH:   tc->mrp_pos   = (uint8_t)clamp((int32_t)tc->mrp_pos + s * 2, 0, 100); break;
            case TS_ENG_ATLAS:   tc->grd_x     = (uint8_t)clamp((int32_t)tc->grd_x + s * 4, 0, 255); break;
            case TS_ENG_BOUNCE:  tc->bnc_speed = (uint8_t)clamp((int32_t)tc->bnc_speed + step, 1, 32); break;
            case TS_ENG_AWAKE:   tc->awk_lena  = (uint8_t)clamp((int32_t)tc->awk_lena + step, 1, 8); break;
            case TS_ENG_POLY:    tc->poly_span = (uint8_t)clamp((int32_t)tc->poly_span + step, 1, 4); break;
            case TS_ENG_QUAD:    tc->qd_dir    = (uint8_t)((tc->qd_dir + 4u + step) % 4u); break;
            case TS_ENG_CONSTEL: tc->cs_size   = (uint8_t)clamp((int32_t)tc->cs_size + step, 1, 8); break;
            case TS_ENG_SERIES:  tc->sr_start  = (uint8_t)clamp((int32_t)tc->sr_start + step, 0, 64); break;
            case TS_ENG_CHORD:   tc->ch_prog   = (uint8_t)((tc->ch_prog + 12u + step) % 12u); break;
            case TS_ENG_ANSWER:  tc->an_mode   = (uint8_t)((tc->an_mode + 8u + step) % 8u); break;
            default: break;
            }
        } else {
            switch (tc->mode) {
            case TS_ENG_TURING:  tc->tur_prob   = (uint8_t)clamp((int32_t)tc->tur_prob + s * 2, 0, 100); break;
            case TS_ENG_EUCLID:  tc->euc_pulses = (uint8_t)clamp((int32_t)tc->euc_pulses + step, 0, tc->euc_steps ? tc->euc_steps : 16); break;
            case TS_ENG_MARKOV:  tc->mkv_dens   = (uint8_t)clamp((int32_t)tc->mkv_dens + s * 2, 0, 100); break;
            case TS_ENG_MORPH:   tc->mrp_span   = (uint8_t)clamp((int32_t)tc->mrp_span + step, 1, 4); break;
            case TS_ENG_ATLAS:   tc->grd_dens   = (uint8_t)clamp((int32_t)tc->grd_dens + s * 2, 0, 100); break;
            case TS_ENG_BOUNCE:  tc->bnc_balls  = (uint8_t)clamp((int32_t)tc->bnc_balls + step, 1, 5); break;
            case TS_ENG_AWAKE:   tc->awk_prob   = (uint8_t)clamp((int32_t)tc->awk_prob + s * 2, 0, 100); break;
            case TS_ENG_POLY:    tc->poly_div[0]= (uint8_t)clamp((int32_t)tc->poly_div[0] + step, 1, 16); break;
            case TS_ENG_QUAD:    tc->qd_prob    = (uint8_t)clamp((int32_t)tc->qd_prob + s * 2, 0, 100); break;
            case TS_ENG_CONSTEL: tc->cs_dens    = (uint8_t)clamp((int32_t)tc->cs_dens + s * 2, 0, 100); break;
            case TS_ENG_SERIES:  tc->sr_intv    = (uint8_t)clamp((int32_t)tc->sr_intv + step, 1, 7); break;
            case TS_ENG_CHORD:   tc->ch_breath  = (uint8_t)clamp((int32_t)tc->ch_breath + step, 0, 8); break;
            case TS_ENG_ANSWER:  tc->an_vary    = (uint8_t)clamp((int32_t)tc->an_vary + s * 2, 0, 100); break;
            default: break;
            }
        }
        break;

    case GR_TS_GEN2:
        if (c == 0u) {
            if (tc->mode == TS_ENG_ATLAS) tc->grd_y = (uint8_t)clamp((int32_t)tc->grd_y + s * 4, 0, 255);
            else if (tc->mode == TS_ENG_ANSWER) tc->an_echo = (uint8_t)clamp((int32_t)tc->an_echo + s * 2, 0, 100);
            else if (tc->mode == TS_ENG_CHORD) tc->ch_strum = (uint8_t)clamp((int32_t)tc->ch_strum + s * 2, 0, 100);
            else tc->euc_rot = (uint8_t)clamp((int32_t)tc->euc_rot + step, 0, 31);
        } else if (c == 1u) {
            tc->seq_dir = (uint8_t)((tc->seq_dir + TS_DIR_N + step) % TS_DIR_N);
        } else if (c == 2u) {
            if (tc->nl_mode == TS_NL_STEP && step > 0) tc->nl_mode = TS_NL_FIXED;
            else if (tc->nl_mode == TS_NL_FIXED && tc->nl_len >= 16u && step > 0) tc->nl_mode = TS_NL_HIT;
            else if (tc->nl_mode == TS_NL_HIT && step < 0) tc->nl_mode = TS_NL_FIXED;
            else tc->nl_len = (uint8_t)clamp((int32_t)tc->nl_len + step, 0, 16);
        } else {
            if (s > 0 && tc->mode) ts_print_to_steps(ti, ts_ui_print_bars);
            else ts_ui_print_bars = (uint8_t)clamp((int32_t)ts_ui_print_bars + step, 1, 32);
        }
        break;

    case GR_TS_SEVO:
        if (c == 0u) {
            if (tc->mode) tc->ev_amount = (uint8_t)clamp((int32_t)tc->ev_amount + s * 2, 0, 100);
            else          tc->se_amount = (uint8_t)clamp((int32_t)tc->se_amount + s * 2, 0, 100);
        } else if (c == 1u) {
            if (tc->mode) tc->ev_lock = (uint8_t)clamp((int32_t)tc->ev_lock + s * 2, 0, 100);
            else          tc->se_lock = (uint8_t)clamp((int32_t)tc->se_lock + s * 2, 0, 100);
        } else if (c == 2u) {
            tc->se_how = (uint8_t)((tc->se_how + TS_SEVO_N + step) % TS_SEVO_N);
        } else {
            tc->acc_lim = (uint8_t)clamp((int32_t)tc->acc_lim + step, 1, 14);
        }
        break;

    case GR_TS_TWK1:
        if (c == 0u) tc->tw_shift = (int8_t)clamp((int32_t)tc->tw_shift + step, -24, 24);
        else if (c == 1u) tc->tw_drop = (uint8_t)clamp((int32_t)tc->tw_drop + s * 2, 0, 100);
        else if (c == 2u) tc->tw_human = (uint8_t)clamp((int32_t)tc->tw_human + s * 2, 0, 100);
        else { tc->tw_fol = (uint8_t)((tc->tw_fol + TS_FOL_N + step) % TS_FOL_N); if (!tc->tw_fol_src) tc->tw_fol_src = 1u; }
        break;

    case GR_TS_TWK2:
        if (c == 0u) { tc->tw_logic = (uint8_t)((tc->tw_logic + TS_LOG_N + step) % TS_LOG_N); if (!tc->tw_logic_src) tc->tw_logic_src = 1u; }
        else if (c == 1u) tc->tw_logic_src = (uint8_t)((tc->tw_logic_src + NTRK + 1u + step) % (NTRK + 1u));
        else if (c == 2u) { tc->tw_branch = (uint8_t)((tc->tw_branch + TS_BR_N + step) % TS_BR_N); if (!tc->tw_branch_dst) tc->tw_branch_dst = (uint8_t)(((ti + 1u) % NTRK) + 1u); }
        else tc->sd_gravity = (uint8_t)clamp((int32_t)tc->sd_gravity + s * 2, 0, 100);
        break;

    case GR_TS_CORDS: {
        ts_cord_t *cd = &ts_cfg.cords[ts_ui_cord_sel % TS_CORD_LIVE];
        if (c == 0u) {
            ts_ui_cord_sel = (uint8_t)((ts_ui_cord_sel + TS_CORD_LIVE + step) % TS_CORD_LIVE);
        } else if (c == 1u) {
            cd->src = (uint8_t)((cd->src + TS_CS_N + step) % TS_CS_N);
            cd->src_trk = (uint8_t)ti;
            cd->on = (cd->src != 0u);
        } else if (c == 2u) {
            cd->dst = (uint8_t)((cd->dst + TS_CD_N + step) % TS_CD_N);
            cd->dst_trk = (uint8_t)ti;
            if (cd->dst) cd->on = 1u;
        } else {
            cd->amt = (int8_t)clamp((int32_t)cd->amt + s * 2, -100, 100);
            if (cd->amt) cd->on = 1u;
        }
        break;
    }

    case GR_TS_ORG:
        if (c == 0u) { uint8_t v = tc->org_speed ? tc->org_speed : 50u; tc->org_speed = (uint8_t)clamp((int32_t)v + s * 2, 1, 100); }
        else if (c == 1u) { uint8_t v = tc->org_rate ? tc->org_rate : 50u; tc->org_rate = (uint8_t)clamp((int32_t)v + s * 2, 1, 100); }
        else if (c == 2u) ts_cfg.bus[0].mode = (uint8_t)((ts_cfg.bus[0].mode + TS_BUS_N + step) % TS_BUS_N);
        else ts_cfg.bus[0].lag = (uint8_t)clamp((int32_t)ts_cfg.bus[0].lag + step, 0, 12);
        break;

    case GR_TS_PIECE:
        if (c == 0u) ts_cfg.lf.pl_len_idx = (uint8_t)clamp((int32_t)ts_cfg.lf.pl_len_idx + step, 0, 21);
        else if (c == 1u) ts_cfg.lf.pl_shape = (uint8_t)((ts_cfg.lf.pl_shape + TS_PL_N + step) % TS_PL_N);
        else if (c == 2u) ts_cfg.lf.pl_peak = (uint8_t)clamp((int32_t)ts_cfg.lf.pl_peak + s * 2, 10, 90);
        else ts_cfg.lf.pl_end = (uint8_t)((ts_cfg.lf.pl_end + TS_END_N + step) % TS_END_N);
        break;

    case GR_TS_LONG:
        if (c == 0u) ts_cfg.lf.ch_form = (uint8_t)((ts_cfg.lf.ch_form + TS_FORM_N + step) % TS_FORM_N);
        else if (c == 1u) ts_cfg.lf.ent_amt = (uint8_t)clamp((int32_t)ts_cfg.lf.ent_amt + s * 2, 0, 100);
        else if (c == 2u) ts_cfg.lf.en_arc = (uint8_t)clamp((int32_t)ts_cfg.lf.en_arc + s * 2, 0, 100);
        else ts_cfg.lf.en_rests = (uint8_t)clamp((int32_t)ts_cfg.lf.en_rests + s * 2, 0, 100);
        break;

    case GR_TS_MAKE:
        if (c == 0u) ts_cfg.lf.gen_style = (uint8_t)((ts_cfg.lf.gen_style + 15u + step) % 15u);
        else if (c == 1u) { int32_t v = (ts_cfg.lf.gen_seed ? (int32_t)ts_cfg.lf.gen_seed : 1337) + s; ts_cfg.lf.gen_seed = (uint16_t)clamp(v, 1, 9999); }
        else if (c == 2u) { int32_t v = (ts_cfg.lf.gen_var ? (int32_t)ts_cfg.lf.gen_var : 100) + s * 2; ts_cfg.lf.gen_var = (uint8_t)clamp(v, 5, 100); }
        else { if (s > 0) ts_generate_piece(); else ts_generate_swap(); }
        break;

    case GR_TS_SCL:
        if (c == 0u) {
            uint32_t total = TS_MICRO_COUNT + 2u + ul_scala_count();
            tc->micro_scl = (uint8_t)((tc->micro_scl + total + step) % total);
        }
        else if (c == 1u) {
            uint8_t nx = (uint8_t)clamp((int32_t)ts_dx7_sel[ti] + step, 0, 32);
            ts_dx7_sel[ti] = nx;
            if (nx && (ts_dx7_used & (1u << (nx - 1u)))) fm6_load_dx7_user(ti, nx - 1u);
        } else if (c == 2u) ts_ui_usr_deg = (uint8_t)((ts_ui_usr_deg + 12u + step) % 12u);
        else if (tc->micro_scl == TS_MICRO_COUNT + 1u) {
            ts_cfg.user_scale_c10[ts_ui_usr_deg % 12u] = (int16_t)clamp((int32_t)ts_cfg.user_scale_c10[ts_ui_usr_deg % 12u] + s * 50, -1000, 1000);
        } else {
            uint32_t total_k = 1u + ul_kbm_count();
            ul_kbm_sel[ti % NTRK] = (uint8_t)((ul_kbm_sel[ti % NTRK] + total_k + step) % total_k);
        }
        break;

    default:
        break;
    }
    ui.force = 1;
}

static void ts_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h(), mid = h / 2;
    const ts_trk_cfg_t *cfg = &ts_cfg.trk[ti];
    const ts_trk_run_t *run = &ts_run[ti];
    cv_oy = 0;

    switch (g) {
    case GR_TS_GEN:
    case GR_TS_GEN2:
        cv_text(8, 4, &AF_S, TS_ENG_NAMES[cfg->mode % TS_ENG_COUNT], tc);
        if (cfg->mode == TS_ENG_ATLAS) {
            int32_t px = 40 + ((int32_t)cfg->grd_x * 160) / 255;
            int32_t py = 20 + ((int32_t)cfg->grd_y * (h - 28)) / 255;
            cv_frame(38, 18, 164, h - 24, T_DIM);
            cv_line(px, 19, px, h - 8, T_MID);
            cv_line(39, py, 201, py, T_MID);
            cv_rrect(px - 4, py - 4, 8, 8, 2, T_ACCENT, tc);
        } else if (cfg->mode == TS_ENG_BOUNCE) {
            uint32_t nb = cfg->bnc_balls == 5u ? 6u : (cfg->bnc_balls ? cfg->bnc_balls : 1u);
            cv_frame(16, 18, 208, h - 24, T_DIM);
            for (i = 0; i < nb && i < 6u; i++) {
                int32_t bx = 24 + (int32_t)(cfg->bnc_balls == 5u ? run->lx[i] : run->bx[i % 4u]) * 190 / 255;
                int32_t by = 22 + (int32_t)(cfg->bnc_balls == 5u ? run->ly[i] : run->by[i % 4u]) * (h - 32) / 255;
                cv_rrect(bx - 3, by - 3, 6, 6, 2, T_ACCENT, tc);
            }
        } else if (cfg->mode == TS_ENG_QUAD) {
            for (i = 0; i < 4u; i++) {
                int32_t qx = 40 + (int32_t)i * 42;
                int32_t qy = 24 + (int32_t)(ts_quad.grid[ti][i] % 4u) * 16;
                cv_frame(qx, 20, 34, h - 28, T_DIM);
                cv_rrect(qx + 4, qy, 26, 12, 2, i == (ts_quad.pos[ti] & 3u) ? T_ACCENT : tc, T_SURF);
            }
        } else {
            /* 16-step live ring/bar visualizer for TURING/EUCLID/MARKOV/MORPH/CONSTEL/SERIES/CHORD/ANSWER */
            for (i = 0; i < 16u; i++) {
                int32_t bx = 10 + (int32_t)i * 14;
                int active = (i == (run->step_idx & 15u));
                uint32_t bh = ((cfg->seed + i * 19u + run->reg) & 15u) * 3u + 8u;
                cv_rrect(bx, h - 10 - (int32_t)bh, 10, (int32_t)bh, 2, active ? T_ACCENT : (cfg->mode ? tc : T_DIM), T_SURF);
            }
        }
        break;

    case GR_TS_CORDS: {
        /* 112-col MOD SCOPE: dashed source vs solid modulated output + GATE threshold line */
        const ts_cord_t *cd = &ts_cfg.cords[ts_ui_cord_sel % TS_CORD_LIVE];
        cv_text(8, 4, &AF_S, "MOD SCOPE", tc);
        cv_line(8, mid, 232, mid, T_DIM);
        if (cd->kind == TS_CK_GATE || cd->dst == TS_CD_CLOCK) {
            int32_t gy = mid - ((int32_t)cd->off * (h / 2 - 12)) / 100;
            cv_line(8, gy, 232, gy, T_ACCENT);
        }
        int32_t prev_x = 8, prev_dy = mid;
        for (i = 0; i < 112u; i++) {
            uint32_t idx = (ts_rt.sc_w + i) % 112u;
            int32_t px = 8 + (int32_t)i * 2;
            int32_t sy = mid - ((int32_t)ts_rt.sc_src[idx] * (h / 2 - 12)) / 127;
            int32_t dy = mid - ((int32_t)ts_rt.sc_dst[idx] * (h / 2 - 12)) / 127;
            if (i & 1u) cv_rect(px, sy, 2, 2, T_MID);
            if (i > 0u) cv_line(prev_x, prev_dy, px, dy, cd->on ? tc : T_DIM);
            prev_x = px; prev_dy = dy;
        }
        break;
    }

    case GR_TS_ORG:
        cv_text(8, 4, &AF_S, "TIDE 1-3 & SWARM 1-8", tc);
        for (i = 0; i < 12u; i++) {
            int32_t qv = i < 3u ? ts_organic_out(ti, i) : (i == 3u ? (int32_t)ts_rt.drift_a[ti] : ts_organic_out(ti, i - 1u));
            int32_t bx = 12 + (int32_t)i * 18;
            int32_t py = mid - (qv * (h / 2 - 12)) / 32767;
            cv_line(bx, mid, bx, py, i < 3u ? T_ACCENT : tc);
            cv_rrect(bx - 3, py - 2, 7, 4, 1, T_TEXT, T_SURF);
        }
        break;

    case GR_TS_PIECE: {
        cv_text(8, 4, &AF_S, TS_SHAPE_NAMES[ts_cfg.lf.pl_shape % TS_PL_N], tc);
        int32_t px0 = 12, py0 = h - 10;
        for (i = 0; i <= 48u; i++) {
            int32_t yv = ts_pl_shape_eval((uint32_t)i * 65536u / 48u);
            int32_t x1 = 12 + (int32_t)i * 216 / 48;
            int32_t y1 = (h - 10) - ((yv * (h - 24)) / 32767);
            if (i > 0u) cv_line(px0, py0, x1, y1, tc);
            px0 = x1; py0 = y1;
        }
        uint32_t xq = ts_pl_x_q16();
        if (ts_pl_total_blocks()) {
            int32_t hx = 12 + (int32_t)((xq * 216u) >> 16);
            cv_line(hx, 14, hx, h - 8, T_ACCENT);
        }
        break;
    }

    case GR_TS_LONG:
        cv_text(8, 4, &AF_S, "ENTRIES & ROLES", tc);
        for (i = 0; i < NTRK; i++) {
            static const char *const RN[TS_ROLE_N] = {"AUTO", "BASS", "RHY", "HARM", "MEL", "ANCH"};
            uint32_t role = ts_guess_role(i);
            int32_t x = 14 + (int32_t)i * 55;
            int32_t bh = (ts_rt.ent_fade_q12[i] * (h - 32)) >> 12;
            cv_frame(x, 22, 42, h - 28, ts_rt.ent_mute[i] ? T_DIM : T_TRK(i));
            cv_rect(x + 4, h - 8 - bh, 34, bh, ts_rt.ent_mute[i] ? T_DIM : T_TRK(i));
            cv_text(x + 6, 26, &AF_S, RN[role % TS_ROLE_N], T_TEXT);
        }
        break;

    case GR_TS_LAND: {
        ts_rt.land_open = 1u;
        /* Stylized moon + mountain skyline + water + live falling note drops */
        cv_rrect(188, 12, 18, 18, 8, T_TEXT, T_BG);
        cv_line(8, h - 30, 64, 34, T_DIM);
        cv_line(64, 34, 128, h - 30, T_DIM);
        cv_line(96, h - 30, 168, 40, T_MID);
        cv_line(168, 40, 232, h - 30, T_MID);
        cv_line(8, h - 30, 232, h - 30, tc);
        for (i = 0; i < 16u; i++) {
            uint8_t n = ts_rt.land_n[i], v = ts_rt.land_v[i];
            if (!n || !v) continue;
            int32_t lx = 12 + ((int32_t)(n % 48) * 212) / 48;
            int32_t ly = 14 + ((int32_t)((i * 7u) % 16u) * (h - 46)) / 16;
            cv_line(lx, ly, lx, ly + 8, T_TRK(ts_rt.land_t[i]));
            cv_frame(lx - 4, h - 26, 9, 4, T_TRK(ts_rt.land_t[i]));
        }
        break;
    }

    case GR_TS_SCL:
        cv_text(8, 4, &AF_S, cfg->micro_scl == 0u ? "12-TET STANDARD" : cfg->micro_scl <= TS_MICRO_COUNT ? TS_MICRO_NAMES[cfg->micro_scl - 1u] : cfg->micro_scl == TS_MICRO_COUNT + 1u ? "USER 12-TONE" : ul_scala_name(cfg->micro_scl - (TS_MICRO_COUNT + 2u)), tc);
        for (i = 0; i < 12u; i++) {
            int32_t bx = 14 + (int32_t)i * 18;
            int32_t c10 = ts_micro_pitch_c10(ti, &trk[ti], (uint8_t)(60u + i), 0);
            int32_t py = mid - clamp(c10 / 20, -(h / 2 - 14), h / 2 - 14);
            cv_line(bx, mid, bx, py, i == ts_ui_usr_deg ? T_ACCENT : tc);
            cv_rrect(bx - 3, py - 2, 7, 4, 1, T_TEXT, T_SURF);
        }
        break;

    default:
        cv_text(8, 4, &AF_S, "TESSERA SUITE", tc);
        for (i = 0; i < 4u; i++) {
            const char *lb, *u; char val[8]; int32_t r = 0;
            if (!ts_ui_card(g, i, &lb, val, &u, &r)) continue;
            int32_t bh = clamp(r, 0, 1000) * (h - 24) / 1000;
            cv_rrect(26 + (int32_t)i * 50, h - 8 - bh, 24, bh + 2, 2, i == c ? T_ACCENT : tc, T_SURF);
        }
        break;
    }
    (void)c;
}

#endif /* UNLEASHED_TS_UI_C */
