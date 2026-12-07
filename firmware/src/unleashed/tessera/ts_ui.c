/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Theo Dainis (Tessera), Felucca Unleashed Contributors
 *
 * Tessera Suite UI Pages, Animated Visualizers (480x360 Felucca Theme),
 * Direct XY Touch Support & Integration Hooks for Felucca Unleashed.
 *
 * Covers existing pages (GR_TS_GEN..GR_TS_SCL) + 8 ported pages:
 *   GR_TS_FORM, GR_TS_LEN, GR_TS_TIMING, GR_TS_ENERGY,
 *   GR_TS_MATRIX, GR_TS_KEY, GR_TS_CHAIN, GR_TS_PERF
 */
#ifndef UNLEASHED_TS_UI_C
#define UNLEASHED_TS_UI_C

#ifndef TS_PAGES_IN_PARAMS
enum ts_extra_graph_id {
    GR_TS_FORM = GR_CLOCK + 1,
    GR_TS_LEN,
    GR_TS_TIMING,
    GR_TS_ENERGY,
    GR_TS_MATRIX,
    GR_TS_KEY,
    GR_TS_CHAIN,
    GR_TS_PERF
};
#endif

static uint8_t ts_ui_cord_sel;     /* selected cord 0..15 in CORDS */
static uint8_t ts_ui_usr_deg;      /* selected degree 0..11 in MICRO 61 USER */
static uint8_t ts_ui_print_bars = 4u;
static uint8_t ts_ui_sublayer;     /* 0/1 sub-layer toggle for FORM/TIMING/ATLAS */
static uint8_t ts_ui_chain_pos;    /* selected CHAIN repeat position 0..3 */
static uint8_t ts_ui_mx_from;      /* MATRIX selected FROM track 0..3 */
static uint8_t ts_ui_mx_to = 1u;   /* MATRIX selected TO track 0..3 */
static uint8_t ts_ui_mx_k;         /* MATRIX cell mod ordinal */
static uint8_t ts_ui_piece_pt;     /* PIECE active USER node 0..3 while dragging */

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
    return (g >= GR_TS_GEN && g <= GR_TS_SCL) || (g >= GR_TS_FORM && g <= GR_TS_PERF);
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

/* ----------------------------- MATRIX HELPERS -------------------------------- */
static uint32_t ts_mx_cell(uint32_t from, uint32_t to, uint32_t k, uint32_t *out_idx)
{
    uint32_t j, n = 0u;
    if (out_idx) *out_idx = TS_CORD_LIVE;
    for (j = 0u; j < TS_CORD_LIVE; j++) {
        const ts_cord_t *cd = &ts_cfg.cords[j];
        if (!cd->on || !cd->src || !cd->dst) continue;
        if (cd->src >= TS_CS_BUSA) continue; /* project/macro/bus sources */
        if ((cd->src_trk % NTRK) != from || (cd->dst_trk % NTRK) != to) continue;
        if (cd->dst >= TS_CD_M1_AMT) continue; /* global/meta destinations */
        if (n == k && out_idx) *out_idx = j;
        n++;
    }
    return n;
}

static uint32_t ts_mx_level(uint32_t from, uint32_t to)
{
    uint32_t j, n = 0u;
    int32_t acc = 0;
    for (j = 0u; j < TS_CORD_LIVE; j++) {
        const ts_cord_t *cd = &ts_cfg.cords[j];
        int32_t v;
        if (!cd->on || !cd->src || !cd->dst) continue;
        if (cd->src >= TS_CS_BUSA || cd->dst >= TS_CD_M1_AMT) continue;
        if ((cd->src_trk % NTRK) != from || (cd->dst_trk % NTRK) != to) continue;
        v = ts_rt.cord_out[j];
        if (v < 0) v = -v;
        acc += v;
        n = 1u;
    }
    return n ? 1u + (uint32_t)clamp(acc * 7 / 32768, 0, 7) : 0u;
}

/* ----------------------------- DRAWING HELPERS ------------------------------- */
static void ts_cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t fill, uint16_t under)
{
    if (r <= 0) { cv_pset(cx, cy, fill); return; }
    if (r <= 8) {
        cv_rrect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, -r, fill, under);
        return;
    }
    int32_t dy;
    for (dy = -r; dy <= r; dy++) {
        int32_t dx = (int32_t)fm_sqrtf((float)(r * r - dy * dy) + 0.25f);
        cv_rect(cx - dx, cy + dy, 2 * dx + 1, 1, fill);
    }
}

static void ts_cv_ring(int32_t cx, int32_t cy, int32_t r, uint16_t col)
{
    if (r <= 0) { cv_pset(cx, cy, col); return; }
    int32_t x = r, y = 0, err = 1 - x;
    while (x >= y) {
        cv_pset(cx + x, cy + y, col); cv_pset(cx + y, cy + x, col);
        cv_pset(cx - y, cy + x, col); cv_pset(cx - x, cy + y, col);
        cv_pset(cx - x, cy - y, col); cv_pset(cx - y, cy - x, col);
        cv_pset(cx + y, cy - x, col); cv_pset(cx + x, cy - y, col);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x + 1); }
    }
}

static void ts_cv_header(int32_t gw, uint32_t ti, const char *sub, uint16_t tc)
{
    char tbuf[4];
    cv_rrect(4, 2, gw - 8, 15, 3, T_SURF, T_BG);
    cv_rrect(6, 4, 4, 11, 1, tc, T_SURF);
    cv_text_on(14, 4, &AF_S, "TESSERA GENERATIVE", T_THEME, T_SURF);
    tbuf[0] = 'T'; tbuf[1] = (char)('1' + (ti % NTRK)); tbuf[2] = 0;
    if (sub && sub[0]) {
        cv_text_r(gw - 24, 4, &AF_S, sub, T_MID, T_SURF);
    }
    cv_text_r(gw - 7, 4, &AF_S, tbuf, tc, T_SURF);
}

static void ts_atlas_geom(int32_t gw, int32_t gh, int32_t *px, int32_t *py, int32_t *ps)
{
    int32_t top = 21, bot = gh - 6;
    int32_t avail_h = bot - top;
    int32_t max_s = (gw >= 320) ? avail_h - 4 : (avail_h < (gw / 2 - 4) ? avail_h : (gw / 2 - 4));
    int32_t s = clamp(max_s, 64, 180);
    *px = 8;
    *py = top + (avail_h - s) / 2;
    *ps = s;
}

static void ts_eval_atlas_col(uint32_t ti, uint32_t step32, uint8_t *out_hit, uint8_t *out_acc)
{
    const ts_trk_cfg_t *c = &ts_cfg.trk[ti % NTRK];
    const ts_trk_run_t *r = &ts_run[ti % NTRK];
    uint32_t gx = (uint32_t)c->grd_x * 4u, gy = (uint32_t)c->grd_y * 4u;
    uint32_t ix = (uint32_t)clamp((int32_t)(gx >> 8), 0, 3);
    uint32_t iy = (uint32_t)clamp((int32_t)(gy >> 8), 0, 3);
    uint32_t fx = gx & 255u, fy = gy & 255u;
    uint32_t thr = 255u - (uint32_t)c->grd_dens * 255u / 100u;
    uint32_t i00 = DG_MAP[ix][iy], i10 = DG_MAP[ix + 1u][iy];
    uint32_t i01 = DG_MAP[ix][iy + 1u], i11 = DG_MAP[ix + 1u][iy + 1u];
    uint32_t p, miss_best = 255u, hit_mask = 0u, acc_mask = 0u;
    for (p = 0u; p < 3u; p++) {
        uint32_t off = p * 32u + (step32 & 31u);
        uint32_t a = DG_NODE[i00][off], b = DG_NODE[i10][off];
        uint32_t d = DG_NODE[i01][off], e = DG_NODE[i11][off];
        uint32_t t0 = a + (((b - a) * fx) >> 8), t1 = d + (((e - d) * fx) >> 8);
        uint32_t lv = (uint32_t)clamp((int32_t)(t0 + (((t1 - t0) * fy) >> 8)) + r->grd_perturb[p] - (int32_t)c->grd_thin[p] * 2, 0, 255);
        if (lv > thr && c->grd_dens > 0u) {
            hit_mask |= (1u << p);
            if (lv > 210u) acc_mask |= (1u << p);
        } else if (p < 2u && thr > lv && (thr - lv) < miss_best) {
            miss_best = thr - lv;
        }
    }
    if (c->grd_toms > 0u && miss_best <= (uint32_t)c->grd_toms && !(hit_mask & 3u))
        hit_mask |= 8u;
    *out_hit = (uint8_t)hit_mask;
    *out_acc = (uint8_t)acc_mask;
}

/* ----------------------------- SIGNATURE ------------------------------------- */
static uint32_t ts_ui_sig(uint32_t g)
{
    uint32_t ti = song.sel % NTRK;
    const ts_trk_cfg_t *c = &ts_cfg.trk[ti];
    const ts_trk_run_t *r = &ts_run[ti];
    uint32_t h = (g * 2654435761u) ^ (ti << 16) ^ ((uint32_t)ts_ui_sublayer << 20);

    switch (g) {
    case GR_TS_GEN:
        h ^= ((uint32_t)c->mode << 24) ^ ((uint32_t)c->seed * 31u) ^ ((uint32_t)r->step_cnt * 131u) ^
             ((uint32_t)r->step_idx << 8) ^ ((uint32_t)r->last_note * 17u) ^ r->gate_on;
        if (c->mode == TS_ENG_ATLAS)
            h ^= ((uint32_t)c->grd_x << 8) ^ c->grd_y ^ ((uint32_t)c->grd_dens << 16) ^ c->grd_toms;
        else if (c->mode == TS_ENG_BOUNCE)
            h ^= ((uint32_t)r->bx[0] << 8) ^ r->by[0] ^ ((uint32_t)r->lx[0] << 16) ^ r->bnc_hit;
        else if (c->mode == TS_ENG_CONSTEL)
            h ^= ((uint32_t)r->cs_auto_y << 8) ^ r->cs_pos ^ ((uint32_t)c->cs_size << 16);
        else if (c->mode == TS_ENG_CHORD)
            h ^= ((uint32_t)r->ch_idx << 8) ^ ((uint32_t)r->ch_cur_notes[0] << 12) ^ c->ch_prog;
        else if (c->mode == TS_ENG_QUAD)
            h ^= ((uint32_t)ts_quad.pos[ti] << 8) ^ ts_quad.pos[0] ^ ((uint32_t)ts_cfg.qcol[ti] << 14);
        else if (c->mode == TS_ENG_ANSWER)
            h ^= ((uint32_t)r->an_status << 8) ^ r->an_step ^ r->an_n;
        return h;
    case GR_TS_GEN2:
        return h ^ ((uint32_t)c->lyr_mode << 8) ^ c->seq_dir ^ c->grd_y ^ r->step_cnt ^
               ((uint32_t)ts_ui_print_bars << 16) ^ ((uint32_t)r->last_commit << 21) ^
               ((uint32_t)r->undo_valid << 29);
    case GR_TS_SEVO:
        return h ^ ((uint32_t)r->step_idx << 8) ^ ts_acc_cur[ti][r->step_idx % NSTEP] ^ c->se_amount ^ c->ev_amount;
    case GR_TS_FORM:
        return h ^ ((uint32_t)c->form << 8) ^ ((uint32_t)r->fm_sec << 12) ^ c->contrast ^ c->develop ^ ts_cfg.fm_follow[ti];
    case GR_TS_TWK1:
        return h ^ ((uint32_t)c->tw_fol << 8) ^ c->tw_shift ^ c->tw_drop ^ r->last_note;
    case GR_TS_TWK2:
        return h ^ ((uint32_t)c->tw_logic << 8) ^ (r->gate_on << 12) ^ ts_cfg.tw_cond[ti] ^ r->step_cnt;
    case GR_TS_LEN:
        return h ^ ((uint32_t)ts_cfg.nl_shape[ti] << 8) ^ c->nl_len ^ r->nl_last_dur ^ (uint32_t)ts_organic_out(ti, 0u);
    case GR_TS_TIMING:
        return h ^ ((uint32_t)ts_cfg.sub_div[ti] << 8) ^ c->sub_ratch ^ c->sub_chance ^ r->step_idx ^ (uint32_t)r->sub_last_off;
    case GR_TS_ENERGY:
        return h ^ (uint32_t)ts_rt.energy_q15 ^ ((uint32_t)ts_rt.lf_blk << 8) ^ ts_cfg.lf.en_arc ^ (uint32_t)(uint8_t)ts_cfg.lf.en_level ^ ts_cfg.lf.en_depth[ti];
    case GR_TS_CORDS:
        return h ^ ((uint32_t)ts_ui_cord_sel << 8) ^ ts_rt.sc_w ^ (uint32_t)ts_rt.cord_out[ts_ui_cord_sel % TS_CORD_LIVE];
    case GR_TS_MATRIX: {
        uint32_t i, lv = 0u;
        for (i = 0u; i < NTRK; i++) lv = lv * 17u + ts_mx_level(i, ts_ui_mx_to);
        return h ^ ((uint32_t)ts_ui_mx_from << 8) ^ ((uint32_t)ts_ui_mx_to << 12) ^ ts_ui_mx_k ^ lv;
    }
    case GR_TS_ORG:
        return h ^ (uint32_t)ts_organic_out(ti, 0u) ^ ((uint32_t)ts_organic_out(ti, 3u) << 12) ^ (uint32_t)ts_rt.bus_val[0];
    case GR_TS_SCL:
        return h ^ ((uint32_t)c->micro_scl << 8) ^ ts_ui_usr_deg ^ ul_kbm_sel[ti];
    case GR_TS_KEY:
        return h ^ ((uint32_t)ts_cfg.key_link << 8) ^ ((uint32_t)trk[ti].p[P_ROOT] << 12) ^ trk[ti].p[P_SCALE] ^ ts_cfg.qnt_own[ti];
    case GR_TS_PIECE:
        return h ^ ((uint32_t)ts_cfg.lf.pl_shape << 8) ^ (ts_rt.pl_blk >> 2) ^ ts_cfg.lf.pl_peak;
    case GR_TS_CHAIN:
        return h ^ ((uint32_t)ts_cfg.lf.ch_form << 8) ^ ((uint32_t)ts_rt.ch_sec << 12) ^ ts_ui_chain_pos ^ ts_rt.ch_rep_cnt;
    case GR_TS_LONG:
        return h ^ ((uint32_t)ts_rt.ent_fade_q12[0] << 4) ^ ts_rt.ent_mute[0] ^ ts_rt.ent_mute[1] ^ ts_cfg.lf.ent_amt;
    case GR_TS_MAKE:
        return h ^ ((uint32_t)ts_cfg.lf.gen_style << 8) ^ ts_cfg.lf.gen_seed ^ ((uint32_t)ts_gen_bak.valid << 16);
    case GR_TS_LAND:
        return h ^ (ts_rt.lf_blk << 4) ^ ((uint32_t)ts_rt.land_w << 12) ^ ts_run[ti].step_cnt;
    case GR_TS_PERF:
        return h ^ ((uint32_t)(uint8_t)ts_cfg.perf_macro[0]) ^ (((uint32_t)(uint8_t)ts_cfg.perf_macro[1]) << 8) ^
                   (((uint32_t)(uint8_t)ts_cfg.perf_macro[2]) << 16) ^ (((uint32_t)(uint8_t)ts_cfg.perf_macro[3]) << 24);
    default:
        return h;
    }
}

/* ----------------------------- CARDS (KNOB LABELS) --------------------------- */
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
            if (tc->mode == TS_ENG_ATLAS && ts_ui_sublayer) {
                *lb = "MAP Y";
                fmt_int(val, tc->grd_y);
                *ratio = (int32_t)tc->grd_y * 1000 / 255;
                return 1;
            }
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
            case TS_ENG_AWAKE:   *lb = "LEN A"; v = tc->awk_lena; mx = 16; break;
            case TS_ENG_POLY:    *lb = "SPAN";  v = tc->poly_span; mx = 4; break;
            case TS_ENG_QUAD:    *lb = "DIR";   v = tc->qd_dir; mx = 4; break;
            case TS_ENG_CONSTEL: *lb = "SIZE";  v = tc->cs_size; mx = 7; break;
            case TS_ENG_SERIES:  *lb = "START"; v = tc->sr_start; mx = 64; break;
            case TS_ENG_CHORD:   *lb = "PROG";  v = tc->ch_prog % 8u; mx = 7; break;
            case TS_ENG_ANSWER:  *lb = "STYLE"; v = tc->an_mode; mx = 1; break;
            default:             *lb = "PARAM"; v = 0; mx = 100; break;
            }
            if (tc->mode == TS_ENG_ANSWER) {
                str_cpy(val, tc->an_mode ? "BEND" : "REPLY", 7);
            } else {
                fmt_int(val, v);
            }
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
            case TS_ENG_ATLAS:   *lb = ts_ui_sublayer ? "TOMS" : "DENS";
                                 v = ts_ui_sublayer ? tc->grd_toms : tc->grd_dens; mx = 100; *unit = "%"; break;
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
            *lb = "LAYER";
            static const char *const LYR[TS_LYR_N] = {"OVR", "FILL", "HARM", "ACCMP"};
            str_cpy(val, LYR[tc->lyr_mode % TS_LYR_N], 7);
            *ratio = (int32_t)tc->lyr_mode * 1000 / (TS_LYR_N - 1u);
            return tc->lyr_mode != 0u;
        }
        *lb = "CMMT";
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

    case GR_TS_FORM:
        if (c == 0u) {
            *lb = "FORM";
            str_cpy(val, TS_FORM_NAMES[tc->form % TS_FORM_N], 7);
            *ratio = (int32_t)tc->form * 1000 / (TS_FORM_N - 1u);
            return tc->form > 0u;
        }
        if (c == 1u) {
            *lb = "CNTRST";
            fmt_int(val, tc->contrast); *unit = "%";
            *ratio = (int32_t)tc->contrast * 10;
            return tc->contrast > 0u;
        }
        if (c == 2u) {
            *lb = "DEVLP";
            fmt_int(val, tc->develop); *unit = "%";
            *ratio = (int32_t)tc->develop * 10;
            return tc->develop > 0u;
        }
        {
            static const char *const FLW[4] = {"OWN", "CHAIN", "SKIP", "ROLE"};
            uint8_t fm = ts_cfg.fm_follow[ti] & 3u;
            *lb = "FOLLOW";
            str_cpy(val, FLW[fm], 7);
            *ratio = (int32_t)fm * 333;
            return fm > 0u;
        }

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
        {
            static const char *const CND[5] = {"ALWYS", "1/2", "1/4", "FILL", "!FILL"};
            uint8_t cd = ts_cfg.tw_cond[ti] % 5u;
            *lb = "COND";
            str_cpy(val, CND[cd], 7);
            *ratio = (int32_t)cd * 250;
            return cd > 0u;
        }

    case GR_TS_LEN: {
        static const char *const NLM[6] = {"STEP", "FIXED", "GROW", "RAND", "STACC", "LEGAT"};
        if (c == 0u) {
            *lb = "MODE";
            str_cpy(val, NLM[ts_cfg.nl_shape[ti] % 6u], 7);
            *ratio = (int32_t)(ts_cfg.nl_shape[ti] % 6u) * 200;
            return ts_cfg.nl_shape[ti] > 0u;
        }
        if (c == 1u) {
            *lb = "LEN";
            fmt_int(val, tc->nl_len ? tc->nl_len : 2);
            *unit = "s";
            *ratio = (int32_t)tc->nl_len * 1000 / 64;
            return tc->nl_len > 0u;
        }
        if (c == 2u) {
            *lb = "KEYS";
            str_cpy(val, ts_cfg.nl_keys[ti] ? "HOLD" : "OWN", 7);
            *ratio = ts_cfg.nl_keys[ti] ? 1000 : 0;
            return ts_cfg.nl_keys[ti] != 0u;
        }
        *lb = "GATE";
        fmt_int(val, trk[ti].p[P_SGATE]);
        *unit = "%";
        *ratio = trk[ti].p[P_SGATE] * 10;
        return trk[ti].p[P_SGATE] != 80;
    }

    case GR_TS_TIMING:
        if (ts_ui_sublayer) {
            if (c == 0u) {
                *lb = "SPLIT";
                fmt_int(val, tc->sub_split); *unit = "%";
                *ratio = (int32_t)tc->sub_split * 10;
                return tc->sub_split > 0u;
            }
            if (c == 1u) {
                static const char *const SHW[3] = {"OCT", "SCALE", "CYCLE"};
                *lb = "HOW";
                str_cpy(val, SHW[ts_cfg.sub_split_how[ti] % 3u], 7);
                *ratio = (int32_t)(ts_cfg.sub_split_how[ti] % 3u) * 500;
                return ts_cfg.sub_split_how[ti] > 0u;
            }
        }
        if (c == 0u) {
            *lb = "SUB";
            fmt_int(val, (int32_t)ts_cfg.sub_div[ti] + 1);
            *ratio = (int32_t)ts_cfg.sub_div[ti] * 1000 / 7;
            return ts_cfg.sub_div[ti] > 0u;
        }
        if (c == 1u) {
            *lb = "RATCH";
            fmt_int(val, tc->sub_ratch);
            *ratio = (int32_t)tc->sub_ratch * 250;
            return tc->sub_ratch > 0u;
        }
        if (c == 2u) {
            *lb = "CHANC";
            fmt_int(val, tc->sub_chance); *unit = "%";
            *ratio = (int32_t)tc->sub_chance * 10;
            return tc->sub_chance > 0u;
        }
        *lb = "HUMAN";
        fmt_int(val, ts_cfg.sub_human[ti]); *unit = "%";
        *ratio = (int32_t)ts_cfg.sub_human[ti] * 10;
        return ts_cfg.sub_human[ti] > 0u;

    case GR_TS_ENERGY:
        if (c == 0u) { *lb = "ARC";   fmt_int(val, ts_cfg.lf.en_arc);   *unit = "%"; *ratio = (int32_t)ts_cfg.lf.en_arc * 10; return ts_cfg.lf.en_arc > 0u; }
        if (c == 1u) { *lb = "LEVEL"; fmt_int(val, ts_cfg.lf.en_level); *unit = "%"; *ratio = ((int32_t)ts_cfg.lf.en_level + 100) * 5; return ts_cfg.lf.en_level != 0; }
        if (c == 2u) { *lb = "RESTS"; fmt_int(val, ts_cfg.lf.en_rests);  *unit = "%"; *ratio = (int32_t)ts_cfg.lf.en_rests * 10;  return ts_cfg.lf.en_rests > 0u; }
        {
            uint8_t dep = (ts_cfg.en_depth_set & (1u << ti)) ? ts_cfg.lf.en_depth[ti] : 100u;
            *lb = "DEPTH";
            fmt_int(val, dep); *unit = "%"; *ratio = (int32_t)dep * 10;
            return dep != 100u;
        }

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

    case GR_TS_MATRIX: {
        uint32_t midx = TS_CORD_LIVE;
        uint32_t cnt = ts_mx_cell(ts_ui_mx_from, ts_ui_mx_to, ts_ui_mx_k, &midx);
        if (c == 0u) {
            *lb = "FROM";
            val[0] = 'T'; val[1] = (char)('1' + (ts_ui_mx_from & 3u)); val[2] = 0;
            *ratio = (int32_t)(ts_ui_mx_from & 3u) * 333;
            return 1;
        }
        if (c == 1u) {
            *lb = "TO";
            val[0] = 'T'; val[1] = (char)('1' + (ts_ui_mx_to & 3u)); val[2] = 0;
            *ratio = (int32_t)(ts_ui_mx_to & 3u) * 333;
            return 1;
        }
        if (c == 2u) {
            *lb = "MOD";
            if (!cnt) { str_cpy(val, "NONE", 7); *ratio = 0; return 0; }
            val[0] = 'M'; fmt_int(val + 1, (int32_t)(midx + 1u));
            *ratio = (int32_t)midx * 1000 / (TS_CORD_LIVE - 1u);
            return 1;
        }
        if (!cnt || midx >= TS_CORD_LIVE) {
            *lb = "ADD";
            str_cpy(val, "TURN+", 7);
            *ratio = 0;
            return 0;
        }
        *lb = "AMT";
        fmt_int(val, ts_cfg.cords[midx].amt); *unit = "%";
        *ratio = (ts_cfg.cords[midx].amt + 100) * 1000 / 200;
        return ts_cfg.cords[midx].amt != 0;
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

    case GR_TS_KEY:
        if (c == 0u) {
            static const char *const KL[4] = {"OWN", "TRK 1", "5THS", "REL"};
            *lb = "LINK";
            str_cpy(val, KL[ts_cfg.key_link & 3u], 7);
            *ratio = (int32_t)(ts_cfg.key_link & 3u) * 333;
            return ts_cfg.key_link != 0u;
        }
        if (c == 1u) {
            *lb = "QNT";
            str_cpy(val, ts_cfg.qnt_own[ti] ? "OWN" : "GLOBAL", 7);
            *ratio = ts_cfg.qnt_own[ti] ? 1000 : 0;
            return ts_cfg.qnt_own[ti] != 0u;
        }
        if (c == 2u) {
            uint32_t rt = (uint32_t)clamp(trk[ti].p[P_ROOT], 0, 11);
            *lb = "ROOT";
            str_cpy(val, N_NOTE[rt], 7);
            *ratio = (int32_t)rt * 1000 / 11;
            return rt != 0u;
        }
        {
            int32_t smax = (int32_t)TP[P_SCALE].max;
            int32_t sc = clamp(trk[ti].p[P_SCALE], 0, smax);
            *lb = "SCALE";
            str_cpy(val, N_SCALE[sc], 7);
            *ratio = smax ? sc * 1000 / smax : 0;
            return sc != 0;
        }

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

    case GR_TS_CHAIN:
        if (c == 0u) {
            *lb = "FORM";
            str_cpy(val, TS_FORM_NAMES[ts_cfg.lf.ch_form % TS_FORM_N], 7);
            *ratio = (int32_t)ts_cfg.lf.ch_form * 1000 / (TS_FORM_N - 1u);
            return ts_cfg.lf.ch_form > 0u;
        }
        if (c == 1u) {
            static const uint8_t PB[5] = {4u, 8u, 16u, 32u, 64u};
            uint8_t idx = ts_cfg.lf.ch_phrase % 5u;
            *lb = "PHRASE";
            fmt_int(val, PB[idx]); *unit = "b";
            *ratio = (int32_t)idx * 250;
            return idx != 1u;
        }
        if (c == 2u) {
            *lb = "WANDR";
            fmt_int(val, ts_cfg.lf.ch_wander); *unit = "%";
            *ratio = (int32_t)ts_cfg.lf.ch_wander * 10;
            return ts_cfg.lf.ch_wander > 0u;
        }
        {
            uint32_t pos = ts_ui_chain_pos & 3u;
            uint8_t rep = ts_ch_rep_get(pos);
            static char rl[6] = "REP A";
            rl[4] = (char)('A' + pos);
            *lb = rl;
            fmt_int(val, rep); *unit = "x";
            *ratio = (int32_t)(rep - 1u) * 1000 / 7;
            return rep != 1u;
        }

    case GR_TS_LONG:
        if (c == 0u) {
            *lb = "CHAIN";
            str_cpy(val, TS_FORM_NAMES[ts_cfg.lf.ch_form % TS_FORM_N], 7);
            *ratio = (int32_t)ts_cfg.lf.ch_form * 1000 / (TS_FORM_N - 1u);
            return ts_cfg.lf.ch_form > 0u;
        }
        if (c == 1u) { *lb = "ENTRIE"; fmt_int(val, ts_cfg.lf.ent_amt); *unit = "%"; *ratio = (int32_t)ts_cfg.lf.ent_amt * 10; return ts_cfg.lf.ent_amt > 0u; }
        if (c == 2u) { *lb = "DWELL"; fmt_int(val, ts_cfg.lf.ent_dwell); *unit = "p"; *ratio = (int32_t)ts_cfg.lf.ent_dwell * 1000 / 8; return ts_cfg.lf.ent_dwell != 2u; }
        {
            static const char *const EST[4] = {"FADE", "STEP", "GATE", "DRIFT"};
            *lb = "STYLE";
            str_cpy(val, EST[ts_cfg.lf.ent_style & 3u], 7);
            *ratio = (int32_t)(ts_cfg.lf.ent_style & 3u) * 333;
            return ts_cfg.lf.ent_style > 0u;
        }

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

    case GR_TS_PERF: {
        int8_t v = ts_cfg.perf_macro[c & 3u];
        static const char *const MLB[4] = {"MAC 1", "MAC 2", "MAC 3", "MAC 4"};
        *lb = MLB[c & 3u];
        fmt_int(val, v);
        *unit = "%";
        *ratio = ((int32_t)v + 100) * 1000 / 200;
        return v != 0;
    }

    default:
        return 0;
    }
}

/* ----------------------------- KNOB HANDLING --------------------------------- */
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
            if (tc->mode == TS_ENG_ATLAS && ts_ui_sublayer) {
                tc->grd_y = (uint8_t)clamp((int32_t)tc->grd_y + s * 4, 0, 255);
            } else {
                tc->seed = (uint16_t)clamp((int32_t)tc->seed + s, 1, 9999);
                ts_reset_track_seed(ti);
            }
        } else if (c == 2u) {
            switch (tc->mode) {
            case TS_ENG_TURING:  tc->tur_len   = (uint8_t)clamp((int32_t)tc->tur_len + step, 1, 16); break;
            case TS_ENG_EUCLID:  tc->euc_steps = (uint8_t)clamp((int32_t)tc->euc_steps + step, 1, 32); break;
            case TS_ENG_MARKOV:  tc->mkv_leap  = (uint8_t)clamp((int32_t)tc->mkv_leap + step, 1, 7); break;
            case TS_ENG_MORPH:   tc->mrp_pos   = (uint8_t)clamp((int32_t)tc->mrp_pos + s * 2, 0, 100); break;
            case TS_ENG_ATLAS:   tc->grd_x     = (uint8_t)clamp((int32_t)tc->grd_x + s * 4, 0, 255); break;
            case TS_ENG_BOUNCE:  tc->bnc_speed = (uint8_t)clamp((int32_t)tc->bnc_speed + step, 1, 32); break;
            case TS_ENG_AWAKE:   tc->awk_lena  = (uint8_t)clamp((int32_t)tc->awk_lena + step, 1, 16); break;
            case TS_ENG_POLY:    tc->poly_span = (uint8_t)clamp((int32_t)tc->poly_span + step, 1, 4); break;
            case TS_ENG_QUAD:    tc->qd_dir    = (uint8_t)((tc->qd_dir + 5u + step) % 5u); break;
            case TS_ENG_CONSTEL: tc->cs_size   = (uint8_t)clamp((int32_t)tc->cs_size + step, 0, 7); break;
            case TS_ENG_SERIES:  tc->sr_start  = (uint8_t)clamp((int32_t)tc->sr_start + step, 0, 64); break;
            case TS_ENG_CHORD:   tc->ch_prog   = (uint8_t)((tc->ch_prog + 8u + step) % 8u); break;
            case TS_ENG_ANSWER:  tc->an_mode   = (uint8_t)(tc->an_mode ? 0u : 1u); break;
            default: break;
            }
        } else {
            switch (tc->mode) {
            case TS_ENG_TURING:  tc->tur_prob   = (uint8_t)clamp((int32_t)tc->tur_prob + s * 2, 0, 100); break;
            case TS_ENG_EUCLID:  tc->euc_pulses = (uint8_t)clamp((int32_t)tc->euc_pulses + step, 0, tc->euc_steps ? tc->euc_steps : 16); break;
            case TS_ENG_MARKOV:  tc->mkv_dens   = (uint8_t)clamp((int32_t)tc->mkv_dens + s * 2, 0, 100); break;
            case TS_ENG_MORPH:   tc->mrp_span   = (uint8_t)clamp((int32_t)tc->mrp_span + step, 1, 4); break;
            case TS_ENG_ATLAS:   if (ts_ui_sublayer) tc->grd_toms = (uint8_t)clamp((int32_t)tc->grd_toms + s * 2, 0, 100);
                                 else tc->grd_dens = (uint8_t)clamp((int32_t)tc->grd_dens + s * 2, 0, 100); break;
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
            tc->lyr_mode = (uint8_t)((tc->lyr_mode + TS_LYR_N + step) % TS_LYR_N);
        } else {
            ts_ui_print_bars = (uint8_t)clamp((int32_t)ts_ui_print_bars + step, 1, 32);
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

    case GR_TS_FORM:
        if (c == 0u) {
            tc->form = (uint8_t)((tc->form + TS_FORM_N + step) % TS_FORM_N);
            ts_run[ti].fm_sec = 0u;
            ts_run[ti].fm_rep = 0u;
        } else if (c == 1u) {
            tc->contrast = (uint8_t)clamp((int32_t)tc->contrast + s * 2, 0, 100);
        } else if (c == 2u) {
            tc->develop = (uint8_t)clamp((int32_t)tc->develop + s * 2, 0, 100);
        } else {
            ts_cfg.fm_follow[ti] = (uint8_t)((ts_cfg.fm_follow[ti] + 4u + step) % 4u);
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
        else ts_cfg.tw_cond[ti] = (uint8_t)((ts_cfg.tw_cond[ti] + 5u + step) % 5u);
        break;

    case GR_TS_LEN:
        if (c == 0u) {
            ts_cfg.nl_shape[ti] = (uint8_t)((ts_cfg.nl_shape[ti] + 6u + step) % 6u);
            tc->nl_mode = ts_cfg.nl_shape[ti] == 0u ? TS_NL_STEP : TS_NL_FIXED;
        }
        else if (c == 1u) tc->nl_len = (uint8_t)clamp((int32_t)(tc->nl_len ? tc->nl_len : 2u) + step, 1, 64);
        else if (c == 2u) ts_cfg.nl_keys[ti] = (uint8_t)(ts_cfg.nl_keys[ti] ? 0u : 1u);
        else trk[ti].p[P_SGATE] = (int16_t)clamp((int32_t)trk[ti].p[P_SGATE] + s * 2, 5, 100);
        break;

    case GR_TS_TIMING:
        if (ts_ui_sublayer && c == 0u) {
            tc->sub_split = (uint8_t)clamp((int32_t)tc->sub_split + s * 2, 0, 100);
        } else if (ts_ui_sublayer && c == 1u) {
            ts_cfg.sub_split_how[ti] = (uint8_t)((ts_cfg.sub_split_how[ti] + 3u + step) % 3u);
        } else if (c == 0u) {
            ts_cfg.sub_div[ti] = (uint8_t)clamp((int32_t)ts_cfg.sub_div[ti] + step, 0, 7);
        } else if (c == 1u) {
            tc->sub_ratch = (uint8_t)clamp((int32_t)tc->sub_ratch + step, 0, 4);
        } else if (c == 2u) {
            tc->sub_chance = (uint8_t)clamp((int32_t)tc->sub_chance + s * 2, 0, 100);
        } else {
            ts_cfg.sub_human[ti] = (uint8_t)clamp((int32_t)ts_cfg.sub_human[ti] + s * 2, 0, 100);
        }
        break;

    case GR_TS_ENERGY:
        if (c == 0u) ts_cfg.lf.en_arc = (uint8_t)clamp((int32_t)ts_cfg.lf.en_arc + s * 2, 0, 100);
        else if (c == 1u) ts_cfg.lf.en_level = (int8_t)clamp((int32_t)ts_cfg.lf.en_level + s * 2, -100, 100);
        else if (c == 2u) ts_cfg.lf.en_rests = (uint8_t)clamp((int32_t)ts_cfg.lf.en_rests + s * 2, 0, 100);
        else {
            uint8_t cur = (ts_cfg.en_depth_set & (1u << ti)) ? ts_cfg.lf.en_depth[ti] : 100u;
            ts_cfg.lf.en_depth[ti] = (uint8_t)clamp((int32_t)cur + s * 2, 0, 100);
            ts_cfg.en_depth_set |= (uint8_t)(1u << ti);
        }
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

    case GR_TS_MATRIX: {
        uint32_t midx = TS_CORD_LIVE;
        uint32_t cnt = ts_mx_cell(ts_ui_mx_from, ts_ui_mx_to, ts_ui_mx_k, &midx);
        if (c == 0u) {
            ts_ui_mx_from = (uint8_t)((ts_ui_mx_from + NTRK + step) % NTRK);
            ts_ui_mx_k = 0u;
        } else if (c == 1u) {
            ts_ui_mx_to = (uint8_t)((ts_ui_mx_to + NTRK + step) % NTRK);
            ts_ui_mx_k = 0u;
        } else if (c == 2u) {
            if (cnt) ts_ui_mx_k = (uint8_t)((ts_ui_mx_k + cnt + step) % cnt);
        } else {
            if (cnt && midx < TS_CORD_LIVE) {
                ts_cfg.cords[midx].amt = (int8_t)clamp((int32_t)ts_cfg.cords[midx].amt + s * 2, -100, 100);
                ts_ui_cord_sel = (uint8_t)midx;
            } else if (s > 0) {
                /* Find free cord and wire FROM -> TO -> CUTOFF */
                uint32_t j;
                for (j = 0u; j < TS_CORD_LIVE; j++) {
                    if (!ts_cfg.cords[j].on || !ts_cfg.cords[j].src) {
                        ts_cfg.cords[j].on = 1u;
                        ts_cfg.cords[j].src = TS_CS_LFO;
                        ts_cfg.cords[j].src_trk = ts_ui_mx_from;
                        ts_cfg.cords[j].dst = TS_CD_CUT;
                        ts_cfg.cords[j].dst_trk = ts_ui_mx_to;
                        ts_cfg.cords[j].amt = 25;
                        ts_ui_cord_sel = (uint8_t)j;
                        break;
                    }
                }
            }
        }
        break;
    }

    case GR_TS_ORG:
        if (c == 0u) { uint8_t v = tc->org_speed ? tc->org_speed : 50u; tc->org_speed = (uint8_t)clamp((int32_t)v + s * 2, 1, 100); }
        else if (c == 1u) { uint8_t v = tc->org_rate ? tc->org_rate : 50u; tc->org_rate = (uint8_t)clamp((int32_t)v + s * 2, 1, 100); }
        else if (c == 2u) ts_cfg.bus[0].mode = (uint8_t)((ts_cfg.bus[0].mode + TS_BUS_N + step) % TS_BUS_N);
        else ts_cfg.bus[0].lag = (uint8_t)clamp((int32_t)ts_cfg.bus[0].lag + step, 0, 12);
        break;

    case GR_TS_SCL:
        if (c == 0u) {
            uint32_t total = TS_MICRO_COUNT + 2u + ul_scala_count();
            tc->micro_scl = (uint8_t)((tc->micro_scl + total + step) % total);
        } else if (c == 1u) {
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

    case GR_TS_KEY:
        if (c == 0u) {
            ts_cfg.key_link = (uint8_t)((ts_cfg.key_link + 4u + step) % 4u);
            ts_key_link_sync(ti);
        } else if (c == 1u) {
            ts_cfg.qnt_own[ti] = (uint8_t)(ts_cfg.qnt_own[ti] ? 0u : 1u);
        } else if (c == 2u) {
            trk[ti].p[P_ROOT] = (int16_t)((trk[ti].p[P_ROOT] + 12 + step) % 12);
            ts_key_link_sync(ti);
        } else {
            int32_t smax = (int32_t)TP[P_SCALE].max + 1;
            trk[ti].p[P_SCALE] = (int16_t)((trk[ti].p[P_SCALE] + smax + step) % smax);
            ts_key_link_sync(ti);
        }
        break;

    case GR_TS_PIECE:
        if (c == 0u) ts_cfg.lf.pl_len_idx = (uint8_t)clamp((int32_t)ts_cfg.lf.pl_len_idx + step, 0, 21);
        else if (c == 1u) ts_cfg.lf.pl_shape = (uint8_t)((ts_cfg.lf.pl_shape + TS_PL_N + step) % TS_PL_N);
        else if (c == 2u) ts_cfg.lf.pl_peak = (uint8_t)clamp((int32_t)ts_cfg.lf.pl_peak + s * 2, 10, 90);
        else ts_cfg.lf.pl_end = (uint8_t)((ts_cfg.lf.pl_end + TS_END_N + step) % TS_END_N);
        break;

    case GR_TS_CHAIN:
        if (c == 0u) ts_cfg.lf.ch_form = (uint8_t)((ts_cfg.lf.ch_form + TS_FORM_N + step) % TS_FORM_N);
        else if (c == 1u) ts_cfg.lf.ch_phrase = (uint8_t)((ts_cfg.lf.ch_phrase + 5u + step) % 5u);
        else if (c == 2u) ts_cfg.lf.ch_wander = (uint8_t)clamp((int32_t)ts_cfg.lf.ch_wander + s * 2, 0, 100);
        else ts_ch_rep_set(ts_ui_chain_pos, (uint8_t)clamp((int32_t)ts_ch_rep_get(ts_ui_chain_pos) + step, 1, 8));
        break;

    case GR_TS_LONG:
        if (c == 0u) ts_cfg.lf.ch_form = (uint8_t)((ts_cfg.lf.ch_form + TS_FORM_N + step) % TS_FORM_N);
        else if (c == 1u) ts_cfg.lf.ent_amt = (uint8_t)clamp((int32_t)ts_cfg.lf.ent_amt + s * 2, 0, 100);
        else if (c == 2u) ts_cfg.lf.ent_dwell = (uint8_t)clamp((int32_t)ts_cfg.lf.ent_dwell + step, 1, 8);
        else ts_cfg.lf.ent_style = (uint8_t)((ts_cfg.lf.ent_style + 4u + step) % 4u);
        break;

    case GR_TS_MAKE:
        if (c == 0u) ts_cfg.lf.gen_style = (uint8_t)((ts_cfg.lf.gen_style + 15u + step) % 15u);
        else if (c == 1u) { int32_t v = (ts_cfg.lf.gen_seed ? (int32_t)ts_cfg.lf.gen_seed : 1337) + s; ts_cfg.lf.gen_seed = (uint16_t)clamp(v, 1, 9999); }
        else if (c == 2u) { int32_t v = (ts_cfg.lf.gen_var ? (int32_t)ts_cfg.lf.gen_var : 100) + s * 2; ts_cfg.lf.gen_var = (uint8_t)clamp(v, 5, 100); }
        else { if (s > 0) ts_generate_piece(); else ts_generate_swap(); }
        break;

    case GR_TS_PERF:
        ts_cfg.perf_macro[c & 3u] = (int8_t)clamp((int32_t)ts_cfg.perf_macro[c & 3u] + s * 2, -100, 100);
        break;

    default:
        break;
    }
    ui.force = 1;
}

/* ----------------------------- VISUALIZERS (480x360) ------------------------- */
static void ts_draw_gen(int32_t gw, int32_t gh, uint32_t ti, uint16_t tc)
{
    const ts_trk_cfg_t *cfg = &ts_cfg.trk[ti];
    const ts_trk_run_t *run = &ts_run[ti];
    int32_t top = 21, bot = gh - 6, mid = (top + bot) / 2;
    uint32_t i;

    switch (cfg->mode) {
    case TS_ENG_OFF:
        ts_cv_ring(gw / 2, mid, clamp((bot - top) / 3, 18, 42), T_DIM);
        ts_cv_ring(gw / 2, mid, clamp((bot - top) / 5, 10, 24), T_RAISE);
        cv_text_in(8, mid - 12, gw - 16, &AF_S, "ENGINE OFF (USE KNOB 1)", T_TEXT, T_BG);
        cv_text_in(8, mid + 2, gw - 16, &AF_S, "13 GENERATIVE ENGINES READY", T_DIM, T_BG);
        break;

    case TS_ENG_TURING: {
        uint32_t len = (uint32_t)clamp((int32_t)cfg->tur_len, 1, 16);
        int32_t cell_w = (gw - 24) / (int32_t)len;
        int32_t x0 = (gw - cell_w * (int32_t)len) / 2;
        int32_t rw = cell_w > 4 ? cell_w - 3 : cell_w;
        int32_t by = top + 14;
        cv_text_on(8, top, &AF_S, "16-BIT SHIFT REGISTER", T_MID, T_BG);
        for (i = 0u; i < len; i++) {
            uint32_t bit = (run->reg >> i) & 1u;
            int32_t active = ((run->step_cnt % len) == i);
            uint16_t col = active ? tc : (bit ? T_THEME : T_SURF);
            cv_rrect(x0 + (int32_t)i * cell_w, by, rw, 22, 2, col, T_BG);
            if (active) cv_frame(x0 + (int32_t)i * cell_w - 1, by - 1, rw + 2, 24, T_TEXT);
        }
        /* Lock probability bar + recent output note */
        int32_t py = by + 34;
        cv_rrect(12, py, gw - 24, 14, 3, T_SURF, T_BG);
        cv_rrect(14, py + 2, (gw - 28) * (int32_t)(100 - cfg->tur_prob) / 100, 10, 2, T_ACCENT, T_SURF);
        cv_text_on(14, py + 18, &AF_S, "STABILITY / LOCK", T_MID, T_BG);
        if (run->last_note) {
            char nb[8]; fmt_int(nb, run->last_note);
            cv_text_r(gw - 12, py + 18, &AF_S, nb, tc, T_BG);
        }
        break;
    }

    case TS_ENG_EUCLID: {
        uint32_t n = (uint32_t)clamp((int32_t)cfg->euc_steps, 1, 32);
        uint32_t k = (uint32_t)clamp((int32_t)cfg->euc_pulses, 0, (int32_t)n);
        int32_t cx = gw / 2, cy = mid + 2;
        int32_t rad = clamp((bot - top) / 2 - 14, 24, 72);
        int32_t px0 = 0, py0 = 0, pxp = 0, pyp = 0, have_first = 0;
        ts_cv_ring(cx, cy, rad, T_RAISE);
        for (i = 0u; i < n; i++) {
            uint32_t rot = (i + n - (cfg->euc_rot % n)) % n;
            int hit = (((rot * k) % n) < k) && k > 0u;
            float ang = 6.2831853f * (float)i / (float)n - 1.5707963f;
            int32_t px = cx + (int32_t)(fm_cosf(ang) * (float)rad);
            int32_t py = cy + (int32_t)(fm_sinf(ang) * (float)rad);
            if (hit) {
                if (!have_first) { px0 = px; py0 = py; have_first = 1; }
                else { cv_line(pxp, pyp, px, py, ux_mix(T_SURF, tc, 75)); }
                pxp = px; pyp = py;
            }
        }
        if (have_first) cv_line(pxp, pyp, px0, py0, ux_mix(T_SURF, tc, 75));
        for (i = 0u; i < n; i++) {
            uint32_t rot = (i + n - (cfg->euc_rot % n)) % n;
            int hit = (((rot * k) % n) < k) && k > 0u;
            int cur = ((run->step_idx % n) == i);
            float ang = 6.2831853f * (float)i / (float)n - 1.5707963f;
            int32_t px = cx + (int32_t)(fm_cosf(ang) * (float)rad);
            int32_t py = cy + (int32_t)(fm_sinf(ang) * (float)rad);
            ts_cv_disc(px, py, cur ? 5 : hit ? 3 : 2, cur ? T_TEXT : hit ? tc : T_DIM, T_BG);
        }
        break;
    }

    case TS_ENG_MARKOV: {
        int32_t cx = gw / 2, cy = mid + 2;
        int32_t rad = clamp((bot - top) / 2 - 14, 24, 68);
        int32_t nx[8], ny[8];
        for (i = 0u; i < 8u; i++) {
            float ang = 6.2831853f * (float)i / 8.0f - 1.5707963f;
            nx[i] = cx + (int32_t)(fm_cosf(ang) * (float)rad);
            ny[i] = cy + (int32_t)(fm_sinf(ang) * (float)rad);
        }
        for (i = 0u; i < 8u; i++) {
            uint32_t nxt = (i + (cfg->mkv_leap ? (cfg->mkv_leap % 7u) : 1u)) & 7u;
            cv_line(nx[i], ny[i], nx[nxt], ny[nxt], T_RAISE);
            uint32_t hist_t = run->mk_hist[i][0] & 7u;
            if (hist_t != i) cv_line(nx[i], ny[i], nx[hist_t], ny[hist_t], ux_mix(T_SURF, T_ACCENT, 65));
        }
        for (i = 0u; i < 8u; i++) {
            int cur = ((run->cur_state & 7u) == i);
            ts_cv_disc(nx[i], ny[i], cur ? 6 : 4, cur ? tc : T_SURF, T_BG);
            ts_cv_ring(nx[i], ny[i], cur ? 7 : 4, cur ? T_TEXT : T_DIM);
        }
        break;
    }

    case TS_ENG_MORPH: {
        int32_t cell_w = (gw - 24) / 16;
        int32_t x0 = (gw - cell_w * 16) / 2;
        int32_t rw = cell_w > 3 ? cell_w - 2 : cell_w;
        int32_t yA = top + 12, yM = mid - 6, yB = bot - 28;
        cv_text_on(8, top, &AF_S, "PAT A -> MORPH -> PAT B", T_MID, T_BG);
        for (i = 0u; i < 16u; i++) {
            int ha = ((ts_hash(cfg->seed, i + cfg->mrp_a * 32u) & 3u) == 0u);
            int hb = ((ts_hash(cfg->seed + 77u, i + cfg->mrp_b * 32u) & 3u) == 0u);
            int cur = ((run->step_idx & 15u) == i);
            cv_rect(x0 + (int32_t)i * cell_w, yA, rw, 12, ha ? T_MID : T_SURF);
            cv_rect(x0 + (int32_t)i * cell_w, yB, rw, 12, hb ? T_ACCENT : T_SURF);
            int hm = (cfg->mrp_pos < 50u) ? ha : hb;
            if (cfg->mrp_pos >= 25u && cfg->mrp_pos <= 75u && (i & 1u)) hm = ha || hb;
            cv_rrect(x0 + (int32_t)i * cell_w, yM, rw, 18, 2, cur ? T_TEXT : hm ? tc : T_RAISE, T_BG);
        }
        break;
    }

    case TS_ENG_ATLAS: {
        int32_t bx, by, bs, r, col;
        ts_atlas_geom(gw, gh, &bx, &by, &bs);
        /* Left 5x5 topographic XY pad (directly touchable!) */
        cv_rrect(bx, by, bs, bs, 4, T_SURF, T_BG);
        cv_frame(bx, by, bs, bs, T_RAISE);
        for (r = 0; r < 5; r++) {
            for (col = 0; col < 5; col++) {
                int32_t nx = bx + 6 + (col * (bs - 12)) / 4;
                int32_t ny = by + 6 + (r * (bs - 12)) / 4;
                uint8_t energy = DG_NODE[DG_MAP[col][r]][0];
                uint16_t nc = ux_mix(T_DIM, T_THEME, (int32_t)energy * 100 / 255);
                ts_cv_disc(nx, ny, 2, nc, T_SURF);
            }
        }
        /* Crosshair at (grd_x, grd_y) */
        int32_t cx = bx + ((int32_t)cfg->grd_x * (bs - 8)) / 255 + 4;
        int32_t cy = by + ((int32_t)cfg->grd_y * (bs - 8)) / 255 + 4;
        cv_line(bx + 2, cy, bx + bs - 3, cy, T_RAISE);
        cv_line(cx, by + 2, cx, by + bs - 3, T_RAISE);
        ts_cv_disc(cx, cy, 4, tc, T_SURF);
        ts_cv_ring(cx, cy, 5, T_TEXT);
        cv_text_on(bx + 3, by + 2, &AF_S, "XY TOUCH", T_DIM, T_SURF);

        /* Right 4-lane x 32-step preview matrix */
        int32_t gx = bx + bs + 8, gw_r = gw - gx - 6;
        int32_t cw = gw_r / 16;
        if (cw < 4) cw = 4;
        int32_t lanes_n = 4;
        int32_t lh = (bs - 14) / lanes_n;
        static const char *const LNM[4] = {"BD", "SD", "HH", "TM"};
        uint32_t page_off = (run->step_idx & 16u);
        for (r = 0; r < lanes_n; r++) {
            int32_t ly = by + 12 + r * lh;
            cv_text_on(gx, ly + 2, &AF_S, LNM[r], ((run->grd_last_mask >> r) & 1u) ? tc : T_MID, T_BG);
            for (col = 0; col < 16 && gx + 18 + col * cw + cw <= gw - 4; col++) {
                uint8_t hm = 0u, am = 0u;
                ts_eval_atlas_col(ti, page_off + (uint32_t)col, &hm, &am);
                int hit = (hm >> r) & 1u;
                int acc = (am >> r) & 1u;
                int cur = ((run->step_idx & 15u) == (uint32_t)col);
                uint16_t ccell = cur ? T_TEXT : acc ? T_ACCENT : hit ? tc : T_SURF;
                cv_rect(gx + 18 + col * cw, ly + 2, cw - 1, lh - 4, ccell);
            }
        }
        break;
    }

    case TS_ENG_BOUNCE: {
        int32_t ax = 10, ay = top + 2, aw = gw - 20, ah = bot - top - 4;
        cv_rrect(ax, ay, aw, ah, 3, T_SURF, T_BG);
        if (run->bnc_hit & 1u) cv_rect(ax, ay, aw, 2, T_ACCENT);
        if (run->bnc_hit & 2u) cv_rect(ax, ay + ah - 2, aw, 2, T_ACCENT);
        if (run->bnc_hit & 4u) cv_rect(ax, ay, 2, ah, T_ACCENT);
        if (run->bnc_hit & 8u) cv_rect(ax + aw - 2, ay, 2, ah, T_ACCENT);
        if (cfg->bnc_balls == 5u) {
            cv_text_on(ax + 4, ay + 3, &AF_S, run->gust ? "FALL (GUST)" : "FALL LEAVES", T_MID, T_SURF);
            for (i = 0u; i < 8u; i++) {
                int32_t lx = ax + 6 + ((int32_t)run->lx[i] * (aw - 12)) / 255;
                int32_t ly = ay + ah - 6 - ((int32_t)run->ly[i] * (ah - 14)) / 255;
                ts_cv_disc(lx, ly, 3, (i & 1u) ? T_ACCENT : tc, T_SURF);
            }
        } else {
            uint32_t nb = (uint32_t)clamp((int32_t)cfg->bnc_balls, 1, 4);
            for (i = 0u; i < nb; i++) {
                int32_t bx = ax + 6 + ((int32_t)run->bx[i] * (aw - 12)) / 255;
                int32_t by = ay + 6 + ((int32_t)run->by[i] * (ah - 12)) / 255;
                ts_cv_disc(bx, by, i == 0u ? 5 : 4, i == 0u ? tc : T_ACCENT, T_SURF);
            }
        }
        break;
    }

    case TS_ENG_AWAKE: {
        uint32_t la = (uint32_t)clamp((int32_t)cfg->awk_lena, 1, 16);
        uint32_t lb = (uint32_t)clamp((int32_t)cfg->awk_lenb, 1, 16);
        int32_t wA = (gw - 24) / (int32_t)la, wB = (gw - 24) / (int32_t)lb;
        int32_t yA = top + 14, yB = mid + 10;
        cv_text_on(8, top, &AF_S, "POLYRHYTHM A x B", T_MID, T_BG);
        for (i = 0u; i < la; i++) {
            uint8_t va = (ts_cfg.awake_a[ti][i >> 1] >> ((i & 1u) * 4u)) & 15u;
            int cur = ((run->pos_a % la) == i);
            int32_t bar_h = 6 + (int32_t)(va & 7u) * 3;
            cv_rrect(12 + (int32_t)i * wA, yA + 26 - bar_h, wA > 3 ? wA - 2 : wA, bar_h, 1, cur ? T_TEXT : tc, T_BG);
        }
        for (i = 0u; i < lb; i++) {
            uint8_t vb = (ts_cfg.awake_b[ti][i >> 1] >> ((i & 1u) * 4u)) & 15u;
            int cur = ((run->pos_b % lb) == i);
            int32_t bar_h = 6 + (int32_t)(vb & 7u) * 3;
            cv_rrect(12 + (int32_t)i * wB, yB + 26 - bar_h, wB > 3 ? wB - 2 : wB, bar_h, 1, cur ? T_TEXT : T_ACCENT, T_BG);
        }
        break;
    }

    case TS_ENG_POLY: {
        int32_t lh = (bot - top - 8) / 4;
        for (i = 0u; i < 4u; i++) {
            int32_t ly = top + 4 + (int32_t)i * lh;
            uint32_t dv = cfg->poly_div[i] ? cfg->poly_div[i] : (i + 3u);
            char lb[8]; lb[0] = '/'; fmt_int(lb + 1, (int32_t)dv);
            cv_text_on(8, ly + 4, &AF_S, lb, T_MID, T_BG);
            cv_rrect(36, ly + 3, gw - 44, lh - 8, 2, T_SURF, T_BG);
            uint32_t ph = run->poly_step % dv;
            int fire = (ph == 0u);
            int32_t fill_w = (gw - 48) * (int32_t)(ph + 1u) / (int32_t)dv;
            cv_rrect(38, ly + 5, fill_w, lh - 12, 2, fire ? T_TEXT : tc, T_SURF);
        }
        break;
    }

    case TS_ENG_QUAD: {
        int32_t cw = (gw - 40) / 4, ch = (bot - top - 14) / 4;
        int32_t x0 = (gw - cw * 4) / 2, y0 = top + 10;
        uint32_t r, col;
        for (r = 0u; r < NTRK; r++) {
            for (col = 0u; col < 4u; col++) {
                uint32_t pos = (col + ts_cfg.qcol[r]) & 3u;
                int cur = (ts_quad.pos[r] & 3u) == col;
                int32_t x = x0 + (int32_t)col * cw, y = y0 + (int32_t)r * ch;
                uint16_t bg = cur ? T_TRK(r) : T_SURF;
                char nb[4]; fmt_int(nb, ts_quad.grid[r][pos]);
                cv_rrect(x + 2, y + 2, cw - 4, ch - 4, 3, bg, T_BG);
                cv_text_in(x + 2, y + ch / 2 - 4, cw - 4, &AF_S, nb, cur ? T_INK : T_MID, bg);
            }
        }
        break;
    }

    case TS_ENG_CONSTEL: {
        int32_t sx = 10, sy = top + 2, bw_c = gw - 20, bh_c = bot - top - 4;
        uint32_t c0, r0;
        cv_rrect(sx, sy, bw_c, bh_c, 4, T_SURF, T_BG);
        for (c0 = 0u; c0 < 24u; c0++) {
            for (r0 = 0u; r0 < 15u; r0++) {
                if ((ts_hash(cfg->seed + r0 * 19u, c0) % 100u) < cfg->cs_dens) {
                    int32_t px = sx + 6 + (int32_t)c0 * (bw_c - 12) / 23;
                    int32_t py = sy + 6 + (int32_t)r0 * (bh_c - 12) / 14;
                    cv_rect(px, py, 2, 2, (c0 == (run->cs_pos % 24u)) ? T_TEXT : T_DIM);
                }
            }
        }
        /* Ship trail + beam */
        int32_t ship_x = sx + 6 + (int32_t)(run->cs_pos % 24u) * (bw_c - 12) / 23;
        int32_t ship_y = sy + 6 + (int32_t)clamp((int32_t)run->cs_auto_y, 0, 14) * (bh_c - 12) / 14;
        int32_t beam = (int32_t)cfg->cs_size * (bh_c - 12) / 14;
        cv_rect(ship_x, clamp(ship_y - beam, sy + 2, sy + bh_c - 4), 2, clamp(beam * 2 + 2, 2, bh_c - 4), ux_mix(T_SURF, tc, 50));
        ts_cv_disc(ship_x, ship_y, 5, tc, T_SURF);
        ts_cv_ring(ship_x, ship_y, 6, T_TEXT);
        break;
    }

    case TS_ENG_SERIES: {
        uint32_t lp = cfg->sr_loop ? (uint32_t)clamp((int32_t)cfg->sr_loop, 1, 16) : 16u;
        int32_t cw = (gw - 24) / 16, x0 = (gw - cw * 16) / 2;
        cv_line(8, mid, gw - 8, mid, T_RAISE);
        for (i = 0u; i < 16u; i++) {
            uint32_t idx = (uint32_t)cfg->sr_start + (i % lp);
            int32_t v = clamp(ts_infinity_series(idx), -12, 12);
            int32_t py = mid - (v * (bot - top - 24)) / 24;
            int cur = ((run->sr_n % lp) == (i % lp));
            cv_line(x0 + (int32_t)i * cw + cw / 2, mid, x0 + (int32_t)i * cw + cw / 2, py, cur ? T_TEXT : tc);
            ts_cv_disc(x0 + (int32_t)i * cw + cw / 2, py, cur ? 4 : 2, cur ? T_TEXT : tc, T_BG);
        }
        break;
    }

    case TS_ENG_CHORD: {
        int32_t cw = (gw - 28) / 4, x0 = 12, cy = top + 6;
        uint32_t pr = cfg->ch_prog % 8u, active_ci = (run->ch_idx + 3u) & 3u;
        for (i = 0u; i < 4u; i++) {
            int cur = (i == active_ci);
            uint16_t bg = cur ? tc : T_SURF;
            int32_t deg = (pr == 7u && ts_cfg.chord_user_n) ? ts_cfg.chord_user[i % ts_cfg.chord_user_n] : TS_CH_PROGS[pr < 7u ? pr : 0u][i];
            char nb[6]; fmt_int(nb + 1, deg); nb[0] = 'D';
            cv_rrect(x0 + (int32_t)i * (cw + 2), cy, cw - 2, 26, 3, bg, T_BG);
            cv_text_in(x0 + (int32_t)i * (cw + 2), cy + 8, cw - 2, &AF_S, nb, cur ? T_INK : T_TEXT, bg);
        }
        /* Mini piano showing active chord notes */
        int32_t ky = cy + 36, kw = (gw - 24) / 14;
        for (i = 0u; i < 14u; i++) {
            uint8_t n = (uint8_t)(48u + i * 2u);
            int lit = 0;
            uint32_t j;
            for (j = 0u; j < run->ch_cur_n && j < 4u; j++)
                if ((run->ch_cur_notes[j] % 12u) == (n % 12u)) lit = 1;
            cv_rrect(12 + (int32_t)i * kw, ky, kw - 2, bot - ky - 6, 2, lit ? tc : T_SURF, T_BG);
        }
        break;
    }

    case TS_ENG_ANSWER: {
        static const char *const ST[4] = {"PLAY KEYS TO FEED", "LISTENING...", "ANSWERING", "ENO LOOPS"};
        const char *st = ST[run->an_status & 3u];
        cv_rrect(10, top + 2, gw - 20, 20, 3, T_SURF, T_BG);
        cv_text_in(12, top + 6, gw - 24, &AF_S, st, run->an_status ? tc : T_MID, T_SURF);
        int32_t py = top + 30, ph = bot - py - 6;
        cv_rrect(10, py, gw - 20, ph, 3, T_SURF, T_BG);
        if (cfg->an_mode == 1u) {
            for (i = 0u; i < 16u; i++) {
                if (!ts_bend[ti][i].active) continue;
                int32_t bx = 14 + (int32_t)i * (gw - 28) / 16;
                int32_t bh = clamp((int32_t)ts_bend[ti][i].vel * (ph - 10) / 127, 4, ph - 8);
                cv_rrect(bx, py + ph - 4 - bh, (gw - 28) / 16 - 2, bh, 1, tc, T_SURF);
            }
        } else {
            for (i = 0u; i < run->an_n && i < 16u; i++) {
                int32_t bx = 14 + (int32_t)(run->an_at[i] & 15u) * (gw - 28) / 16;
                int32_t by = py + ph - 8 - clamp((int32_t)(run->an_note[i] - 36) * (ph - 14) / 48, 0, ph - 14);
                int cur = ((run->an_step & 15u) == (run->an_at[i] & 15u));
                ts_cv_disc(bx + 3, by, cur ? 5 : 3, cur ? T_TEXT : tc, T_SURF);
            }
        }
        break;
    }

    default:
        break;
    }
}

static void ts_draw_cords(int32_t gw, int32_t gh, uint32_t ti)
{
    int32_t top = 21, bot = gh - 6;
    int32_t sc_h = bot - top - 34;
    int32_t mid = top + sc_h / 2;
    uint32_t ci = ts_ui_cord_sel % TS_CORD_LIVE;
    const ts_cord_t *cd = &ts_cfg.cords[ci];
    char lbl[32], amt_b[12];
    int32_t x, sc_w = gw - 16, info_h = (sc_h >= 120) ? 26 : 0;
    int32_t scope_y = top + info_h, scope_h = sc_h - info_h;
    int32_t scope_mid = scope_y + scope_h / 2;
    (void)ti;

    if (info_h) {
        int32_t q15 = ts_rt.cord_out[ci];
        int32_t px = 160 + (q15 * 52) / 32767;
        int32_t lx = px < 160 ? px : 160, lw = px < 160 ? (160 - px) : (px - 160);
        if (lw < 2) lw = 2;
        cv_rrect(8, top, sc_w, 22, 3, T_SURF, T_BG);
        str_cpy(lbl, "M", sizeof lbl);
        fmt_int(lbl + 1, (int32_t)ci + 1);
        str_cpy(lbl + str_len(lbl), " ", sizeof lbl - str_len(lbl));
        str_cpy(lbl + str_len(lbl), TS_SRC_NAMES[cd->src % TS_CS_N], 7);
        str_cpy(lbl + str_len(lbl), "->", sizeof lbl - str_len(lbl));
        ts_dst_label(cd->dst, lbl + str_len(lbl));
        cv_text_fit(12, top + 5, &AF_S, lbl, cd->on ? T_TEXT : T_DIM, T_SURF, 94);
        cv_rrect(108, top + 6, 104, 10, 2, T_BG, T_SURF);
        cv_rect(160, top + 7, 1, 8, T_RAISE);
        cv_rrect(lx, top + 8, lw, 6, 1, cd->on ? (q15 < 0 ? T_ACCENT : T_THEME) : T_DIM, T_BG);
        fmt_int(amt_b, cd->amt);
        str_cpy(amt_b + str_len(amt_b), "%", sizeof amt_b - str_len(amt_b));
        cv_text_r(gw - 12, top + 5, &AF_S, amt_b, cd->on ? T_ACCENT : T_DIM, T_SURF);
    }

    cv_rrect(8, scope_y, sc_w, scope_h, 3, T_SURF, T_BG);
    cv_line(8, scope_mid, 8 + sc_w, scope_mid, T_RAISE);
    for (x = 1; x < 112; x++) {
        uint32_t i0 = (ts_rt.sc_w + (uint32_t)x - 1u) % 112u;
        uint32_t i1 = (ts_rt.sc_w + (uint32_t)x) % 112u;
        int32_t sx0 = 8 + ((x - 1) * sc_w) / 111, sx1 = 8 + (x * sc_w) / 111;
        int32_t sy0 = scope_mid - ((int32_t)ts_rt.sc_src[i0] * (scope_h / 2 - 4)) / 127;
        int32_t sy1 = scope_mid - ((int32_t)ts_rt.sc_src[i1] * (scope_h / 2 - 4)) / 127;
        int32_t dy0 = scope_mid - ((int32_t)ts_rt.sc_dst[i0] * (scope_h / 2 - 4)) / 127;
        int32_t dy1 = scope_mid - ((int32_t)ts_rt.sc_dst[i1] * (scope_h / 2 - 4)) / 127;
        cv_line(sx0, sy0, sx1, sy1, T_DIM);
        cv_line_t(sx0, dy0, sx1, dy1, cd->on ? T_THEME : T_MID, 2);
    }
    if (!info_h) {
        str_cpy(lbl, TS_SRC_NAMES[cd->src % TS_CS_N], 7);
        str_cpy(lbl + str_len(lbl), "->", 3);
        ts_dst_label(cd->dst, lbl + str_len(lbl));
        cv_text_on(12, scope_y + 3, &AF_S, lbl, cd->on ? T_TEXT : T_DIM, T_SURF);
    } else {
        static const char *const KN[TS_CK_N] = {"BIPOLAR", "UNIPOLAR", "GATE", "HOLD"};
        cv_text_on(12, scope_y + 4, &AF_S, "OUT TRACE", T_MID, T_SURF);
        cv_text_r(gw - 12, scope_y + 4, &AF_S, KN[cd->kind % TS_CK_N], T_THEME, T_SURF);
    }
    (void)mid;

    /* Bottom 16-cord patch route selector strip (matches ts_ui_touch hit coordinates) */
    int32_t py = top + sc_h + 4, pw = sc_w / 16;
    uint32_t i;
    for (i = 0u; i < 16u; i++) {
        int sel = (i == ci);
        int on = (ts_cfg.cords[i].on && ts_cfg.cords[i].src && ts_cfg.cords[i].dst);
        int32_t bx = 8 + (int32_t)i * pw;
        uint16_t bg = sel ? T_THEME : on ? T_TRK(ts_cfg.cords[i].dst_trk % NTRK) : T_SURF;
        cv_rrect(bx + 1, py, pw - 2, 24, 2, bg, T_BG);
        if (sel) cv_frame(bx, py - 1, pw, 26, T_TEXT);
        char n[4]; fmt_int(n, (int32_t)i + 1);
        cv_text_in(bx + 1, py + 7, pw - 2, &AF_S, n, sel ? T_INK : on ? T_TEXT : T_DIM, bg);
    }
}

static void ts_draw_org(int32_t gw, int32_t gh, uint32_t ti)
{
    int32_t top = 21, bot = gh - 6, h = bot - top;
    int32_t ox = gw / 4 + 2, oy = top + h / 2;
    int32_t orb_r = clamp(h / 2 - 12, 20, 62);
    uint32_t i;

    /* Left: Orbiting Sprott attractors TIDE 1..3 */
    cv_rrect(6, top, gw / 2 - 10, h, 4, T_SURF, T_BG);
    ts_cv_ring(ox, oy, orb_r, T_RAISE);
    ts_cv_ring(ox, oy, orb_r * 2 / 3, T_RAISE);
    for (i = 0u; i < 3u; i++) {
        int32_t vx = ts_organic_out(ti, i);
        int32_t vy = ts_organic_out(ti, (i + 1u) % 3u);
        int32_t px = ox + (vx * (orb_r - 4)) / 32768;
        int32_t py = oy + (vy * (orb_r - 4)) / 32768;
        uint16_t col = i == 0u ? T_THEME : i == 1u ? T_ACCENT : T_TRK(ti);
        cv_line(ox, oy, px, py, ux_mix(T_SURF, col, 65));
        ts_cv_disc(px, py, 4, col, T_SURF);
    }
    cv_text_on(10, top + 3, &AF_S, "TIDE 1-3", T_MID, T_SURF);

    /* Right: 8-channel SWARM LFO + BUS A/B */
    int32_t rx = gw / 2 + 2, rw = gw - rx - 6;
    cv_rrect(rx, top, rw, h, 4, T_SURF, T_BG);
    cv_text_on(rx + 4, top + 3, &AF_S, "SWARM 1-8 + BUS", T_MID, T_SURF);
    int32_t col_w = (rw - 12) / 10;
    int32_t base_y = top + 16 + (h - 24) / 2;
    cv_line(rx + 4, base_y, rx + rw - 4, base_y, T_RAISE);
    for (i = 0u; i < 10u; i++) {
        int32_t v = i < 8u ? ts_organic_out(ti, 3u + i) : (i == 8u ? ts_rt.bus_val[0] : ts_rt.bus_val[1]);
        int32_t bh = (v * ((h - 32) / 2)) / 32768;
        int32_t bx = rx + 6 + (int32_t)i * col_w;
        uint16_t col = i < 8u ? ux_mix(T_ACCENT, T_THEME, (int32_t)i * 12) : T_TEXT;
        if (bh >= 0) cv_rect(bx, base_y - bh, col_w - 2, bh > 1 ? bh : 1, col);
        else         cv_rect(bx, base_y, col_w - 2, -bh > 1 ? -bh : 1, col);
    }
}

static void ts_draw_matrix(int32_t gw, int32_t gh)
{
    int32_t top = 21, bot = gh - 24;
    int32_t ml = 28, mr = gw - 10;
    int32_t cw = (mr - ml) / 4, ch = (bot - top - 16) / 4;
    uint32_t r, k;
    cv_text_on(6, top, &AF_S, "FR\\TO", T_MID, T_BG);
    for (k = 0u; k < NTRK; k++) {
        char n[3] = {'T', (char)('1' + k), 0};
        cv_text_in(ml + (int32_t)k * cw, top, cw, &AF_S, n, T_TRK(k), T_BG);
        cv_text_on(6, top + 16 + (int32_t)k * ch + ch / 2 - 6, &AF_S, n, T_TRK(k), T_BG);
    }
    for (r = 0u; r < NTRK; r++) {
        for (k = 0u; k < NTRK; k++) {
            int32_t x = ml + (int32_t)k * cw, y = top + 16 + (int32_t)r * ch;
            uint32_t lv = ts_mx_level(r, k), midx = 0u, n = ts_mx_cell(r, k, 0u, &midx);
            int sel = (r == ts_ui_mx_from && k == ts_ui_mx_to);
            uint16_t fill = n ? ux_mix(T_RAISE, T_TRK(r), 28 + (int32_t)(lv ? lv - 1u : 0u) * 10) : T_SURF;
            cv_rrect(x + 2, y + 2, cw - 4, ch - 4, 3, fill, T_BG);
            if (sel) cv_frame(x + 1, y + 1, cw - 2, ch - 2, T_TEXT);
            if (n) {
                char m[6];
                if (n > 1u) { fmt_int(m, (int32_t)n); uint32_t sl = str_len(m); m[sl] = '*'; m[sl + 1u] = 0; }
                else        { m[0] = 'M'; fmt_int(m + 1, (int32_t)midx + 1); }
                cv_text_in(x + 2, y + ch / 2 - 7, cw - 4, &AF_S, m, T_TEXT, fill);
                if (ch >= 28) {
                    int32_t bw = clamp((int32_t)lv * (cw - 12) / 7, 2, cw - 12);
                    cv_rect(x + 6, y + ch - 8, bw, 2, T_ACCENT);
                }
            }
        }
    }
    /* Footer route readout */
    uint32_t midx = TS_CORD_LIVE;
    uint32_t cnt = ts_mx_cell(ts_ui_mx_from, ts_ui_mx_to, ts_ui_mx_k, &midx);
    if (cnt && midx < TS_CORD_LIVE) {
        char buf[36]; str_cpy(buf, TS_SRC_NAMES[ts_cfg.cords[midx].src % TS_CS_N], 8);
        str_cpy(buf + str_len(buf), " -> ", 5);
        ts_dst_label(ts_cfg.cords[midx].dst, buf + str_len(buf));
        str_cpy(buf + str_len(buf), " (", 3);
        fmt_int(buf + str_len(buf), ts_cfg.cords[midx].amt);
        str_cpy(buf + str_len(buf), "%)", 3);
        cv_text_in(8, gh - 17, gw - 16, &AF_S, buf, T_THEME, T_BG);
    } else {
        cv_text_in(8, gh - 17, gw - 16, &AF_S, "EMPTY CELL (K4 TO WIRE)", T_DIM, T_BG);
    }
}

static void ts_draw_land(int32_t gw, int32_t gh, uint32_t ti)
{
    int32_t top = 21, bot = gh - 6;
    int32_t map_y = top + 20, map_h = (gh >= 190) ? (bot - map_y - 38) : (bot - map_y - 4);
    int32_t horiz_y = map_y + map_h / 2;
    uint32_t i, ring_cnt = 0u, tr_cnt[NTRK] = {0};
    int32_t prev_x = -1, prev_y = -1;
    char b[32];

    cv_rrect(6, top, gw - 12, bot - top, 5, T_SURF, T_BG);
    /* Top landscape telemetry strip */
    {
        int32_t en_pct = clamp(((int32_t)ts_rt.energy_q15 + 32768) * 100 / 65535, 0, 100);
        str_cpy(b, "ENRG:", sizeof b);
        fmt_int(b + 5, en_pct);
        str_cpy(b + str_len(b), "%  BLK:", sizeof b - str_len(b));
        fmt_int(b + str_len(b), (int32_t)(ts_rt.lf_blk & 9999u));
        cv_text_on(12, top + 4, &AF_S, b, T_MID, T_SURF);
        if (ts_run[ti].last_note) {
            note_name(b, ts_run[ti].last_note);
            cv_text_r(gw - 12, top + 4, &AF_S, b, T_TRK(ti), T_SURF);
        } else {
            cv_text_r(gw - 12, top + 4, &AF_S, "LIVE", T_THEME, T_SURF);
        }
    }

    /* Functional pitch-vs-time attractor topology box */
    cv_rrect(10, map_y, gw - 20, map_h, 4, T_BG, T_SURF);
    cv_line(14, horiz_y, gw - 14, horiz_y, T_RAISE);
    for (i = 0u; i < 16u; i++) {
        uint32_t idx = (ts_rt.land_w + i) & 15u;
        uint8_t n = ts_rt.land_n[idx];
        uint8_t tr = ts_rt.land_t[idx] % NTRK;
        uint8_t vel = ts_rt.land_v[idx];
        if (!n) continue;
        ring_cnt++;
        tr_cnt[tr]++;
        int32_t px = 18 + (int32_t)i * (gw - 36) / 15;
        int32_t py = map_y + map_h - 8 - clamp(((int32_t)n - 24) * (map_h - 16) / 72, 0, map_h - 16);
        int32_t rad = 2 + (int32_t)vel * 4 / 127;
        uint16_t col = T_TRK(tr);
        if (prev_x >= 0)
            cv_line(prev_x, prev_y, px, py, ux_mix(T_BG, col, 60));
        ts_cv_ring(px, py, rad + 2, ux_mix(T_BG, col, 45));
        ts_cv_disc(px, py, rad, col, T_BG);
        prev_x = px; prev_y = py;
    }
    if (!ring_cnt) {
        /* Fallback: plot active track generator states across 4 harmonic lanes */
        for (i = 0u; i < NTRK; i++) {
            uint8_t ln = ts_run[i].last_note ? ts_run[i].last_note : (uint8_t)(48u + i * 7u);
            int32_t px = 36 + (int32_t)i * (gw - 72) / 3;
            int32_t py = map_y + map_h - 10 - clamp(((int32_t)ln - 24) * (map_h - 20) / 72, 0, map_h - 20);
            uint16_t col = ts_cfg.trk[i].mode ? T_TRK(i) : T_DIM;
            ts_cv_ring(px, py, 9, ux_mix(T_BG, col, 50));
            ts_cv_disc(px, py, 4, col, T_BG);
        }
    }

    /* Bottom 4-track density & fade bars */
    if (gh >= 190) {
        int32_t by = bot - 34, bw = (gw - 28) / 4;
        for (i = 0u; i < NTRK; i++) {
            int32_t bx = 10 + (int32_t)i * (bw + 3);
            int32_t fw = clamp((bw - 8) * (int32_t)clamp(ts_rt.ent_fade_q12[i], 0, 4096) / 4096, 2, bw - 8);
            uint16_t bg = (i == ti) ? T_RAISE : T_BG;
            cv_rrect(bx, by, bw, 28, 3, bg, T_SURF);
            b[0] = 'T'; b[1] = (char)('1' + i); b[2] = ':';
            fmt_int(b + 3, (int32_t)tr_cnt[i]);
            cv_text_in(bx, by + 3, bw, &AF_S, b, T_TRK(i), bg);
            cv_rrect(bx + 4, by + 19, bw - 8, 5, 1, T_SURF, bg);
            cv_rrect(bx + 4, by + 19, fw, 5, 1, ts_rt.ent_mute[i] ? T_DIM : T_TRK(i), T_SURF);
        }
    }
}

static void ts_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, i;
    uint16_t tc = T_TRK(ti);
    int32_t gw = (int32_t)(cv_w ? cv_w : 240u);
    int32_t gh = (int32_t)graph_h();
    int32_t top = 21, bot = gh - 6, mid = (top + bot) / 2;
    const ts_trk_cfg_t *cfg = &ts_cfg.trk[ti];
    const ts_trk_run_t *run = &ts_run[ti];

    static const char *const HDR_NM[20] = {
        "LIVE GEN", "GEN MOD", "EVOLVE", "TWEAK", "LOGIC", "CORDS", "TIDE SWM",
        "PIECE", "ENTRIES", "GENERATE", "LANDSCPE", "MICRO 61",
        "FORM", "LENGTH", "TIMING", "ENERGY", "MATRIX", "KEY", "CHAIN", "PERF"
    };
    uint32_t hi = (g >= GR_TS_GEN && g <= GR_TS_SCL) ? (g - GR_TS_GEN) :
                  (g >= GR_TS_FORM && g <= GR_TS_PERF) ? (12u + (g - GR_TS_FORM)) : 0u;
    ts_cv_header(gw, ti, HDR_NM[hi % 20u], tc);

    switch (g) {
    case GR_TS_GEN:
        ts_draw_gen(gw, gh, ti, tc);
        break;

    case GR_TS_GEN2: {
        static const char *const LN[4] = {"OVR", "FILL", "HARM", "ACCMP"};
        char b[28];
        cv_rrect(8, top + 2, gw - 16, 26, 3, T_SURF, T_BG);
        cv_text_on(14, top + 9, &AF_S, "HYBRID LAYER:", T_MID, T_SURF);
        cv_text_r(gw - 16, top + 9, &AF_S, LN[cfg->lyr_mode % 4u], tc, T_SURF);
        int32_t cw = (gw - 24) / 16, yM = top + 34, bt_y = bot - 22;
        cv_text_on(10, yM, &AF_S, "STEP PRESERVE / COMMIT", T_MID, T_BG);
        if (gh >= 190) {
            str_cpy(b, "DIR:", sizeof b);
            str_cpy(b + 4, TS_DIR_NAMES[cfg->seq_dir % TS_DIR_N], sizeof b - 4);
            cv_text_r(gw - 10, yM, &AF_S, b, T_THEME, T_BG);
        }
        {
            int32_t grid_h = bt_y - yM - 17;
            int32_t row_h = (gh >= 190 && grid_h >= 40) ? (grid_h - 18) / 2 : grid_h;
            for (i = 0u; i < 16u; i++) {
                int cur = ((run->step_idx & 15u) == i);
                int filled = trk[ti].step[i].time == ST_NOTE;
                cv_rrect(12 + (int32_t)i * cw, yM + 13, cw - 2, row_h, 2,
                         cur ? T_TEXT : filled ? T_ACCENT : T_SURF, T_BG);
                if (gh >= 190 && grid_h >= 40) {
                    int filled2 = trk[ti].step[16u + i].time == ST_NOTE;
                    int cur2 = ((run->step_idx & 31u) == (16u + i));
                    cv_rrect(12 + (int32_t)i * cw, yM + 16 + row_h, cw - 2, row_h, 2,
                             cur2 ? T_TEXT : filled2 ? tc : T_SURF, T_BG);
                }
            }
            if (gh >= 190 && grid_h >= 40) {
                str_cpy(b, "LAST CMMT:", sizeof b);
                fmt_int(b + 10, (int32_t)run->last_commit);
                str_cpy(b + str_len(b), " STP", sizeof b - str_len(b));
                cv_text_on(12, bt_y - 16, &AF_S, b, run->last_commit ? T_TEXT : T_DIM, T_BG);
            }
        }
        {
            /* Preserve Lote 0 [COMMIT Nb] & [UNDO CMMT] touch pill coordinates */
            int32_t bw = (gw - 28) / 2;
            char cbuf[16];
            str_cpy(cbuf, "COMMIT ", 8);
            fmt_int(cbuf + 7, ts_ui_print_bars);
            str_cpy(cbuf + str_len(cbuf), "b", 2);
            cv_rrect(10, bt_y, bw, 18, 4, cfg->mode ? T_ACCENT : T_SURF, T_BG);
            cv_frame(10, bt_y, bw, 18, cfg->mode ? T_ACCENT : T_DIM);
            cv_text_on(16, bt_y + 5, &AF_S, cbuf, cfg->mode ? T_BG : T_TEXT, cfg->mode ? T_ACCENT : T_SURF);
            cv_rrect(18 + bw, bt_y, bw, 18, 4, run->undo_valid ? T_THEME : T_SURF, T_BG);
            cv_frame(18 + bw, bt_y, bw, 18, run->undo_valid ? T_THEME : T_DIM);
            cv_text_on(24 + bw, bt_y + 5, &AF_S, run->undo_valid ? "UNDO CMMT" : "UNDO (--)",
                       run->undo_valid ? T_BG : T_MID, run->undo_valid ? T_THEME : T_SURF);
        }
        break;
    }

    case GR_TS_SEVO: {
        int32_t cw = (gw - 24) / 16, my = mid + 6;
        cv_line(8, my, gw - 8, my, T_RAISE);
        for (i = 0u; i < 16u; i++) {
            int8_t a = ts_step_acc[ti][i];
            int32_t bh = clamp((int32_t)a * ((bot - top) / 3) / 7, -40, 40);
            int cur = ((run->step_idx & 15u) == i);
            int32_t x = 12 + (int32_t)i * cw;
            if (bh >= 0) cv_rect(x, my - bh, cw - 2, bh ? bh : 2, cur ? T_TEXT : tc);
            else         cv_rect(x, my, cw - 2, -bh, cur ? T_TEXT : T_ACCENT);
        }
        cv_text_on(10, top + 2, &AF_S, "STEP ACC CLIMB + EVOLVE MUTATE", T_MID, T_BG);
        break;
    }

    case GR_TS_FORM: {
        uint32_t flen = cfg->form ? TS_FORM_LEN[cfg->form % TS_FORM_N] : 1u;
        int32_t bw = (gw - 24 - (int32_t)(flen - 1u) * 4) / (int32_t)flen;
        int32_t by = top + 16;
        cv_text_on(8, top + 1, &AF_S, "TRACK FORM", T_MID, T_BG);
        for (i = 0u; i < flen; i++) {
            uint32_t let = cfg->form ? TS_FORMS[cfg->form % TS_FORM_N][i] : 0u;
            int active = (cfg->form && run->fm_sec == let);
            char lb[2] = {(char)('A' + (let % 4u)), 0};
            uint16_t bg = active ? tc : T_SURF;
            int32_t bx = 12 + (int32_t)i * (bw + 4);
            cv_rrect(bx, by, bw, 34, 4, bg, T_BG);
            cv_text_in(bx, by + 11, bw, &AF_S, cfg->form ? lb : "-", active ? T_INK : T_TEXT, bg);
        }
        /* Contrast & Develop dual meters + [CLR] button */
        int32_t my = by + 44;
        cv_rrect(12, my, gw - 74, 14, 2, T_SURF, T_BG);
        cv_rrect(14, my + 2, (gw - 78) * (int32_t)cfg->contrast / 100, 10, 1, T_THEME, T_SURF);
        cv_rrect(12, my + 18, gw - 74, 14, 2, T_SURF, T_BG);
        cv_rrect(14, my + 20, (gw - 78) * (int32_t)cfg->develop / 100, 10, 1, T_ACCENT, T_SURF);
        cv_rrect(gw - 56, my, 46, 32, 3, T_RAISE, T_BG);
        cv_text_in(gw - 56, my + 10, 46, &AF_S, "CLR", T_TEXT, T_RAISE);
        break;
    }

    case GR_TS_TWK1: {
        uint32_t src = (cfg->tw_fol_src ? cfg->tw_fol_src - 1u : ti) % NTRK;
        cv_rrect(12, top + 12, 56, 36, 4, T_TRK(src), T_BG);
        cv_rrect(gw - 68, top + 12, 56, 36, 4, tc, T_BG);
        char s1[3] = {'T', (char)('1' + src), 0}, s2[3] = {'T', (char)('1' + ti), 0};
        cv_text_in(12, top + 24, 56, &AF_S, s1, T_INK, T_TRK(src));
        cv_text_in(gw - 68, top + 24, 56, &AF_S, s2, T_INK, tc);
        cv_line_t(68, top + 30, gw - 68, top + 30, cfg->tw_fol ? T_TEXT : T_DIM, 2);
        cv_rrect(12, bot - 28, gw - 24, 18, 3, T_SURF, T_BG);
        cv_rrect(14, bot - 26, (gw - 28) * (int32_t)(100 - cfg->tw_drop) / 100, 14, 2, T_ACCENT, T_SURF);
        cv_text_in(12, bot - 24, gw - 24, &AF_S, "PROBABILITY / HUMANIZE", T_TEXT, T_SURF);
        break;
    }

    case GR_TS_TWK2: {
        uint32_t bsrc = (cfg->tw_logic_src ? cfg->tw_logic_src - 1u : (ti + 1u)) % NTRK;
        int a_on = run->gate_on != 0u, b_on = ts_run[bsrc].gate_on != 0u;
        cv_rrect(14, top + 16, 44, 34, 4, a_on ? tc : T_SURF, T_BG);
        cv_rrect(14, top + 58, 44, 34, 4, b_on ? T_TRK(bsrc) : T_SURF, T_BG);
        cv_text_in(14, top + 28, 44, &AF_S, "A", a_on ? T_INK : T_DIM, a_on ? tc : T_SURF);
        cv_text_in(14, top + 70, 44, &AF_S, "B", b_on ? T_INK : T_DIM, b_on ? T_TRK(bsrc) : T_SURF);
        static const char *const LOG[TS_LOG_N] = {"THRU", "AND", "OR", "XOR", "NOT"};
        cv_rrect(gw / 2 - 28, mid - 16, 56, 32, 4, T_RAISE, T_BG);
        cv_text_in(gw / 2 - 28, mid - 6, 56, &AF_S, LOG[cfg->tw_logic % TS_LOG_N], T_THEME, T_RAISE);
        cv_line(58, top + 33, gw / 2 - 28, mid - 4, a_on ? tc : T_DIM);
        cv_line(58, top + 75, gw / 2 - 28, mid + 4, b_on ? T_TRK(bsrc) : T_DIM);
        cv_line(gw / 2 + 28, mid, gw - 20, mid, T_TEXT);
        break;
    }

    case GR_TS_LEN: {
        int32_t cw = (gw - 24) / 16;
        cv_text_on(10, top + 2, &AF_S, "16-STEP NOTE GATE DURATION", T_MID, T_BG);
        for (i = 0u; i < 16u; i++) {
            uint32_t d = ts_nl_dur_32nds(ti, i, (uint8_t)(60u + i), run->live_held);
            int32_t max_h = bot - top - 32;
            int32_t bh = clamp((int32_t)d * max_h / 32, 3, max_h);
            int cur = ((run->step_idx & 15u) == i);
            int32_t x = 12 + (int32_t)i * cw;
            cv_rrect(x, bot - 8 - bh, cw - 2, bh, 2, cur ? T_TEXT : tc, T_BG);
        }
        break;
    }

    case GR_TS_TIMING: {
        int32_t cw = (gw - 24) / 16, y0 = top + 22, h0 = bot - top - 40;
        cv_text_on(10, top + 2, &AF_S, ts_ui_sublayer ? "RATCHET + SPLIT MODE" : "SUBDIVISION / RATCHET", T_MID, T_BG);
        for (i = 0u; i < 16u; i++) {
            uint32_t sub = ts_sub_at(ti, i), j;
            int32_t x = 12 + (int32_t)i * cw;
            int cur = ((run->step_idx & 15u) == i);
            for (j = 0u; j < sub && j < 8u; j++) {
                int32_t ry = y0 + (int32_t)j * (h0 / 8);
                cv_rect(x + 1, ry, cw - 3, (h0 / 8) - 2, cur ? T_TEXT : (j == 0u ? tc : T_ACCENT));
            }
        }
        cv_rrect(gw - 62, top + 1, 52, 14, 2, ts_ui_sublayer ? T_THEME : T_SURF, T_BG);
        cv_text_in(gw - 62, top + 3, 52, &AF_S, "SPLIT", ts_ui_sublayer ? T_INK : T_MID, ts_ui_sublayer ? T_THEME : T_SURF);
        break;
    }

    case GR_TS_ENERGY: {
        int32_t px = 10, pw = gw - 20, py = top + 16, ph = (bot - py) * 3 / 5;
        int32_t mid_e = py + ph / 2;
        char b[24];
        str_cpy(b, "TIDE ARC:", sizeof b);
        fmt_int(b + 9, ts_cfg.lf.en_arc);
        str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
        cv_text_on(10, top + 1, &AF_S, b, T_MID, T_BG);
        str_cpy(b, "RST:", sizeof b);
        fmt_int(b + 4, ts_cfg.lf.en_rests);
        str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
        cv_text_r(gw - 10, top + 1, &AF_S, b, ts_rt.energy_rest ? T_ACCENT : T_MID, T_BG);

        cv_rrect(px, py, pw, ph, 4, T_SURF, T_BG);
        cv_line(px + 2, mid_e, px + pw - 3, mid_e, T_RAISE);
        /* Target curve & live cursor */
        int32_t tgt_y = py + ph / 2 - ((int32_t)ts_cfg.lf.en_level * (ph / 2 - 6)) / 100;
        cv_line(px + 2, tgt_y, px + pw - 3, tgt_y, ux_mix(T_SURF, T_ACCENT, 70));
        int32_t prev_y = mid_e;
        for (i = 0u; i < 24u; i++) {
            int32_t x = px + 4 + (int32_t)i * (pw - 8) / 23;
            float phs = 6.2831853f * (float)i / 23.0f + (float)(ts_rt.energy_ph & 255u) * 0.025f;
            int32_t amp = (int32_t)(fm_sinf(phs) * (float)(ph / 2 - 8) * (float)ts_cfg.lf.en_arc / 100.0f);
            int32_t yy = clamp(tgt_y - amp, py + 4, py + ph - 4);
            if (i > 0u) cv_line_t(px + 4 + (int32_t)(i - 1u) * (pw - 8) / 23, prev_y, x, yy, T_THEME, 2);
            prev_y = yy;
        }
        {
            int32_t ey = clamp(py + ph / 2 - ((int32_t)ts_rt.energy_q15 * (ph / 2 - 6)) / 32767, py + 4, py + ph - 4);
            ts_cv_disc(px + pw - 10, ey, 3, T_ACCENT, T_SURF);
        }
        /* Track sensitivity depth bars (touchable in ts_ui_touch) */
        int32_t by = py + ph + 8, bh = bot - by - 4, bw = pw / 4;
        for (i = 0u; i < NTRK; i++) {
            uint8_t dep = (ts_cfg.en_depth_set & (1u << i)) ? ts_cfg.lf.en_depth[i] : 100u;
            int32_t x = px + (int32_t)i * bw;
            cv_rrect(x + 2, by, bw - 4, bh, 2, T_SURF, T_BG);
            if (bh >= 22) {
                b[0] = 'T'; b[1] = (char)('1' + i); b[2] = 0;
                cv_text_in(x + 2, by + 2, bw - 4, &AF_S, b, T_TRK(i), T_SURF);
                cv_rrect(x + 5, by + bh - 9, bw - 10, 6, 1, T_BG, T_SURF);
                cv_rrect(x + 5, by + bh - 9, clamp((bw - 10) * (int32_t)dep / 100, 2, bw - 10), 6, 1, T_TRK(i), T_BG);
            } else {
                cv_rrect(x + 4, by + 2, clamp((bw - 8) * (int32_t)dep / 100, 2, bw - 8), bh - 4, 1, T_TRK(i), T_SURF);
            }
        }
        break;
    }

    case GR_TS_CORDS: ts_draw_cords(gw, gh, ti); break;
    case GR_TS_MATRIX: ts_draw_matrix(gw, gh); break;
    case GR_TS_ORG: ts_draw_org(gw, gh, ti); break;

    case GR_TS_SCL: {
        uint32_t ms = cfg->micro_scl;
        uint32_t cnt = 12u, off_start = 0u, n_bars;
        int32_t period_c100 = 120000;
        const int32_t *ptbl = 0;
        const char *scl_nm = "12-TET";
        char b[28];

        if (ms >= 1u && ms <= TS_MICRO_COUNT) {
            const ts_micro_scale_t *s = &TS_MICRO_SCALE[ms - 1u];
            cnt = s->count ? s->count : 12u;
            ptbl = s->pitch;
            period_c100 = s->pitch[cnt];
            scl_nm = TS_MICRO_NAMES[ms - 1u];
        } else if (ms == TS_MICRO_COUNT + 1u) {
            cnt = 12u;
            scl_nm = "USER 12T";
        } else if (ms >= TS_MICRO_COUNT + 2u) {
            uint32_t sslot = ms - (TS_MICRO_COUNT + 2u);
            if (sslot < ul_scala_count() && ul_scala_bank[sslot].valid && ul_scala_bank[sslot].count) {
                cnt = ul_scala_bank[sslot].count;
                ptbl = ul_scala_bank[sslot].pitch;
                period_c100 = ul_scala_bank[sslot].pitch[cnt];
                scl_nm = ul_scala_bank[sslot].name;
            }
        }
        n_bars = cnt > 12u ? 12u : cnt;
        if (cnt > 12u && ms == TS_MICRO_COUNT + 1u) off_start = 0u;
        else if (cnt > 12u) off_start = (ts_ui_usr_deg % cnt);

        /* Top Scale Banner */
        cv_rrect(8, top, gw - 16, 16, 3, T_SURF, T_BG);
        cv_text_fit(12, top + 2, &AF_S, scl_nm, tc, T_SURF, 118);
        fmt_int(b, (int32_t)cnt);
        str_cpy(b + str_len(b), "D ", 3);
        fmt_int(b + str_len(b), period_c100 / 100);
        str_cpy(b + str_len(b), "c", 2);
        cv_text_r(gw - 12, top + 2, &AF_S, b, T_MID, T_SURF);

        /* Real Cents Deviation Bars (-50c..+50c from 12-TET) */
        int32_t bar_y = top + 20, bar_h = (gh >= 190) ? 74 : (bot - bar_y - 4);
        int32_t base_y = bar_y + bar_h / 2;
        int32_t cw = (gw - 24) / (int32_t)n_bars;
        cv_rrect(8, bar_y, gw - 16, bar_h, 3, T_SURF, T_BG);
        cv_line(12, base_y, gw - 12, base_y, T_RAISE);
        for (i = 0u; i < n_bars; i++) {
            uint32_t deg = (off_start + i) % cnt;
            int32_t c100 = ptbl ? ptbl[deg] : ((int32_t)deg * 10000 + (ms == TS_MICRO_COUNT + 1u ? (int32_t)ts_cfg.user_scale_c10[deg] * 10 : 0));
            int32_t nearest12 = ((c100 + 5000) / 10000) * 10000;
            int32_t dev_c = (ms == TS_MICRO_COUNT + 1u) ? (ts_cfg.user_scale_c10[deg] / 10) : ((c100 - nearest12) / 100);
            int32_t bh = clamp(dev_c * (bar_h / 2 - 6) / 50, -(bar_h / 2 - 6), bar_h / 2 - 6);
            int sel = (ms == TS_MICRO_COUNT + 1u && deg == (ts_ui_usr_deg % 12u));
            int hit = (run->last_note && (((uint32_t)run->last_note % cnt) == deg));
            int32_t bx = 12 + (int32_t)i * cw;
            uint16_t col = sel ? T_TEXT : hit ? T_ACCENT : tc;
            cv_rrect(bx + 1, bh >= 0 ? base_y - bh : base_y, cw - 3, bh ? (bh > 0 ? bh : -bh) : 3, 1, col, T_SURF);
        }

        /* Degree Cents Table (2 columns x 4 rows when full height) */
        if (gh >= 190) {
            int32_t ty0 = bar_y + bar_h + 6;
            uint32_t show_n = cnt < 8u ? cnt : 8u;
            for (i = 0u; i < show_n; i++) {
                uint32_t deg = (off_start + i) % cnt;
                int32_t col_i = (int32_t)(i >> 2), row_i = (int32_t)(i & 3u);
                int32_t rx = 8 + col_i * ((gw - 12) / 2);
                int32_t ry = ty0 + row_i * 22;
                int32_t rw = (gw - 20) / 2;
                int32_t c100 = ptbl ? ptbl[deg] : ((int32_t)deg * 10000 + (ms == TS_MICRO_COUNT + 1u ? (int32_t)ts_cfg.user_scale_c10[deg] * 10 : 0));
                int sel = (ms == TS_MICRO_COUNT + 1u && deg == (ts_ui_usr_deg % 12u));
                uint16_t rbg = sel ? T_RAISE : T_SURF;
                if (ry + 18 > bot) break;
                cv_rrect(rx, ry, rw, 18, 2, rbg, T_BG);
                b[0] = 'D';
                fmt_int(b + 1, (int32_t)deg + 1);
                cv_text_on(rx + 4, ry + 3, &AF_S, b, sel ? T_ACCENT : T_MID, rbg);
                fmt_int(b, c100 / 100);
                str_cpy(b + str_len(b), "c", 2);
                cv_text_r(rx + rw - 4, ry + 3, &AF_S, b, sel ? T_TEXT : tc, rbg);
            }
        }
        break;
    }

    case GR_TS_KEY: {
        static const char *const KL[4] = {"OWN", "LOCK TRK1", "CIRCLE 5TH", "REL M/m"};
        int32_t cw = (gw - 24) / 4;
        cv_text_on(10, top + 2, &AF_S, KL[ts_cfg.key_link & 3u], T_THEME, T_BG);
        for (i = 0u; i < NTRK; i++) {
            int32_t x = 12 + (int32_t)i * cw;
            int32_t y = top + 18;
            uint32_t rt = (uint32_t)clamp(trk[i].p[P_ROOT], 0, 11);
            int cur = (i == ti);
            cv_rrect(x + 2, y, cw - 4, bot - y - 16, 4, cur ? T_TRK(i) : T_SURF, T_BG);
            cv_text_in(x + 2, y + 10, cw - 4, &AF_S, N_NOTE[rt], cur ? T_INK : T_TEXT, cur ? T_TRK(i) : T_SURF);
            cv_text_in(x + 2, y + 26, cw - 4, &AF_S, N_SCALE[clamp(trk[i].p[P_SCALE], 0, (int32_t)TP[P_SCALE].max)],
                       cur ? T_INK : T_DIM, cur ? T_TRK(i) : T_SURF);
        }
        break;
    }

    case GR_TS_PIECE: {
        int32_t px = 10, pw = gw - 20, py = top + 12, ph = bot - py - 10;
        cv_rrect(px, py, pw, ph, 4, T_SURF, T_BG);
        int32_t peak_y = py + ph - 6 - ((int32_t)ts_cfg.lf.pl_peak * (ph - 12)) / 100;
        cv_line(px + 2, peak_y, px + pw - 3, peak_y, T_RAISE);
        int32_t prev_y = py + ph - 8;
        for (i = 0u; i <= 24u; i++) {
            uint32_t xq = i * 65535u / 24u;
            int32_t e = ts_pl_shape_eval(xq);
            int32_t x = px + 6 + (int32_t)i * (pw - 12) / 24;
            int32_t y = py + ph - 8 - ((e * (ph - 16)) >> 15);
            if (i > 0u) cv_line_t(px + 6 + (int32_t)(i - 1u) * (pw - 12) / 24, prev_y, x, y, T_THEME, 2);
            prev_y = y;
        }
        uint32_t cur_xq = ts_pl_x_q16();
        int32_t cx = px + 6 + (int32_t)((cur_xq * (uint32_t)(pw - 12)) >> 16);
        cv_line(cx, py + 2, cx, py + ph - 3, T_TEXT);
        if (ts_cfg.lf.pl_shape == TS_PL_USER) {
            for (i = 0u; i < 8u; i++) {
                int32_t ptx = px + 12 + (int32_t)i * (pw - 24) / 7;
                int32_t pty = py + ph - 8 - ((int32_t)ts_cfg.lf.pl_user[i] * (ph - 16)) / 100;
                ts_cv_disc(ptx, pty, i == ts_ui_piece_pt ? 5 : 3, i == ts_ui_piece_pt ? T_TEXT : T_ACCENT, T_SURF);
            }
        }
        break;
    }

    case GR_TS_CHAIN: {
        uint32_t f = ts_cfg.lf.ch_form % TS_FORM_N;
        uint32_t flen = f ? TS_FORM_LEN[f] : 1u;
        int32_t bw = (gw - 24 - (int32_t)(flen - 1u) * 4) / (int32_t)flen;
        for (i = 0u; i < flen; i++) {
            uint32_t let = f ? TS_FORMS[f][i] : 0u;
            int cur = (f && (ts_rt.ch_sec % flen) == i);
            int sel = ((ts_ui_chain_pos % flen) == i);
            int32_t bx = 12 + (int32_t)i * (bw + 4);
            uint16_t bg = cur ? T_THEME : T_SURF;
            char lb[6] = {(char)('A' + (let % 4u)), 0};
            cv_rrect(bx, top + 14, bw, 44, 4, bg, T_BG);
            if (sel) cv_frame(bx - 1, top + 13, bw + 2, 46, T_TEXT);
            cv_text_in(bx, top + 24, bw, &AF_S, f ? lb : "OFF", cur ? T_INK : T_TEXT, bg);
            char rp[4] = {'x', (char)('0' + ts_ch_rep_get(i)), 0};
            cv_text_in(bx, top + 40, bw, &AF_S, rp, cur ? T_INK : T_MID, bg);
        }
        cv_text_in(8, bot - 18, gw - 16, &AF_S, "TAP BLOCK TO EDIT REPx", T_DIM, T_BG);
        break;
    }

    case GR_TS_LONG: {
        int32_t lh = (bot - top - 8) / 4;
        static const char *const RNM[4] = {"MEL", "HRM", "BAS", "RHY"};
        for (i = 0u; i < NTRK; i++) {
            int32_t ly = top + 2 + (int32_t)i * lh;
            int32_t fw = (gw - 54) * (int32_t)clamp(ts_rt.ent_fade_q12[i], 0, 4096) / 4096;
            cv_text_on(8, ly + 4, &AF_S, RNM[ts_guess_role(i) & 3u], T_TRK(i), T_BG);
            cv_rrect(38, ly + 3, gw - 46, lh - 7, 2, T_SURF, T_BG);
            cv_rrect(40, ly + 5, fw, lh - 11, 2, ts_rt.ent_mute[i] ? T_DIM : T_TRK(i), T_SURF);
        }
        break;
    }

    case GR_TS_MAKE: {
        int32_t cw = (gw - 24) / 3, ch = (bot - top - 30) / 5;
        uint32_t sel = ts_cfg.lf.gen_style % 15u;
        for (i = 0u; i < 15u; i++) {
            int32_t bx = 12 + (int32_t)(i % 3u) * cw, by = top + 2 + (int32_t)(i / 3u) * ch;
            int on = (i == sel);
            uint16_t bg = on ? T_THEME : T_SURF;
            cv_rrect(bx + 1, by + 1, cw - 3, ch - 2, 2, bg, T_BG);
            cv_text_in(bx + 2, by + 2, cw - 5, &AF_S, TS_GEN_STYLE_NAMES[i], on ? T_INK : T_TEXT, bg);
        }
        cv_rrect(12, bot - 22, (gw - 28) / 2, 20, 3, T_THEME, T_BG);
        cv_text_in(12, bot - 17, (gw - 28) / 2, &AF_S, "CREATE", T_INK, T_THEME);
        cv_rrect(16 + (gw - 28) / 2, bot - 22, (gw - 28) / 2, 20, 3, ts_gen_bak.valid ? T_ACCENT : T_SURF, T_BG);
        cv_text_in(16 + (gw - 28) / 2, bot - 17, (gw - 28) / 2, &AF_S, "SWAP", ts_gen_bak.valid ? T_INK : T_DIM, ts_gen_bak.valid ? T_ACCENT : T_SURF);
        break;
    }

    case GR_TS_LAND: ts_draw_land(gw, gh, ti); break;

    case GR_TS_PERF: {
        int32_t fw = (gw - 30) / 4, ftop = top + 8, fh = bot - ftop - 16, mid_y = ftop + fh / 2;
        for (i = 0u; i < 4u; i++) {
            int32_t fx = 12 + (int32_t)i * (fw + 2);
            int8_t v = ts_cfg.perf_macro[i];
            int32_t ky = mid_y - ((int32_t)v * (fh / 2 - 8)) / 100;
            uint16_t col = i == 0u ? T_THEME : i == 1u ? T_ACCENT : T_TRK(i);
            cv_rrect(fx, ftop, fw - 2, fh, 4, T_SURF, T_BG);
            cv_line(fx + 2, mid_y, fx + fw - 4, mid_y, T_RAISE);
            if (v >= 0) cv_rect(fx + 4, ky, fw - 10, mid_y - ky, col);
            else        cv_rect(fx + 4, mid_y, fw - 10, ky - mid_y, col);
            cv_rrect(fx + 2, ky - 4, fw - 6, 8, 2, T_TEXT, T_SURF);
        }
        break;
    }

    default:
        break;
    }
    (void)c;
}

/* ----------------------------- EXPORTED HOOKS -------------------------------- */
static void ts_ui_draw_any(uint32_t g, uint32_t c)
{
    ts_ui_graph(g, c);
}

static void ts_ui_knob_any(uint32_t g, uint32_t c, int32_t s)
{
    ts_ui_knob(g, c, s);
}

static int ts_ui_key_any(uint32_t g, uint32_t btn)
{
    uint32_t ti = song.sel % NTRK;
    if (!ts_ui_page(g)) return 0;

    if (g == GR_TS_TIMING || (g == GR_TS_GEN && ts_cfg.trk[ti].mode == TS_ENG_ATLAS)) {
        if (btn == B_OCTUP || btn == B_OCTDN) {
            ts_ui_sublayer ^= 1u;
            ui.force = 1;
            return 1;
        }
    }
    if (g == GR_TS_FORM) {
        if (btn == B_OCTDN) {
            ts_form_clear(ti);
            ui_message("FORM CLEARED");
            ui.force = 1;
            return 1;
        }
    }
    if (g == GR_TS_CHAIN) {
        if (btn == B_OCTUP || btn == B_OCTDN) {
            int32_t d = (btn == B_OCTUP) ? 1 : -1;
            ts_ui_chain_pos = (uint8_t)((ts_ui_chain_pos + 4 + d) & 3);
            ui.force = 1;
            return 1;
        }
    }
    if (g == GR_TS_MATRIX && (btn == B_OCTUP || btn == B_OCTDN)) {
        uint32_t midx = TS_CORD_LIVE;
        uint32_t cnt = ts_mx_cell(ts_ui_mx_from, ts_ui_mx_to, ts_ui_mx_k, &midx);
        if (cnt && midx < TS_CORD_LIVE) {
            if (btn == B_OCTDN) ts_ui_mx_k = (uint8_t)((ts_ui_mx_k + 1u) % cnt);
            else ts_ui_cord_sel = (uint8_t)midx;
            ui.force = 1;
            return 1;
        }
    }
    if (g == GR_TS_GEN2) {
        if (btn == B_OCTUP) {
            uint32_t w = ts_print_to_steps(ti, ts_ui_print_bars);
            char msg[16];
            fmt_int(msg, (int32_t)w);
            str_cpy(msg + str_len(msg), " STEPS", 7);
            ui_say("COMMIT: ", msg);
            ui.force = 1;
            return 1;
        }
        if (btn == B_OCTDN && ts_undo_commit(ti)) {
            ui_say("COMMIT: ", "UNDONE");
            ui.force = 1;
            return 1;
        }
    }
    if (g == GR_TS_MAKE) {
        if (btn == B_OCTUP) { ts_generate_piece(); ui_message("GENERATED PIECE"); ui.force = 1; return 1; }
        if (btn == B_OCTDN && ts_gen_bak.valid) { ts_generate_swap(); ui_message("SWAPPED PIECE"); ui.force = 1; return 1; }
    }
    return 0;
}

enum { TS_TOUCH_DOWN = 0, TS_TOUCH_MOVE = 1, TS_TOUCH_UP = 2 };

static int ts_ui_touch(uint32_t g, uint32_t kind, int32_t x, int32_t y)
{
    uint32_t ti = song.sel % NTRK;
    int32_t gx0 = (int32_t)(ul_lay.graph_x ? ul_lay.graph_x : 0);
    int32_t gy0 = (int32_t)(ul_lay.graph_y ? ul_lay.graph_y : Y_GRAPH);
    int32_t gw = (int32_t)(ul_view_wide() ? 240u : (ul_lay.graph_w ? ul_lay.graph_w : 240u));
    int32_t gh = (int32_t)(ul_lay.graph_h ? ul_lay.graph_h : graph_h());
    int32_t rx = x - gx0, ry = y - gy0;
    int32_t top = 21, bot = gh - 6;

    if (!ts_ui_page(g) || rx < 0 || rx >= gw) return 0;
    if (kind == TS_TOUCH_UP) {
        ui.force = 1;
        return 1;
    }

    if (g == GR_TS_GEN && ts_cfg.trk[ti].mode == TS_ENG_ATLAS) {
        int32_t bx, by, bs;
        ts_atlas_geom(gw, gh, &bx, &by, &bs);
        if (rx >= bx && rx <= bx + bs && ry >= by && ry <= by + bs) {
            ts_cfg.trk[ti].grd_x = (uint8_t)clamp((rx - bx) * 255 / (bs > 1 ? bs : 1), 0, 255);
            ts_cfg.trk[ti].grd_y = (uint8_t)clamp((ry - by) * 255 / (bs > 1 ? bs : 1), 0, 255);
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_GEN && ts_cfg.trk[ti].mode == TS_ENG_CONSTEL) {
        int32_t sy = top + 2, bh_c = bot - top - 4;
        if (ry >= sy && ry <= sy + bh_c) {
            ts_cfg.trk[ti].cs_auto = 0u;
            ts_cfg.trk[ti].cs_y = (uint8_t)clamp((ry - sy) * 14 / (bh_c > 1 ? bh_c : 1), 0, 14);
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_FORM && kind == TS_TOUCH_DOWN) {
        int32_t by = top + 16, my = by + 44;
        if (rx >= gw - 58 && ry >= my && ry <= my + 34) {
            ts_form_clear(ti);
            ui_message("FORM CLEARED");
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_TIMING && kind == TS_TOUCH_DOWN) {
        if (rx >= gw - 64 && ry <= top + 18) {
            ts_ui_sublayer ^= 1u;
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_ENERGY) {
        int32_t py = top + 16, ph = (bot - py) * 3 / 5;
        if (ry >= py && ry <= py + ph) {
            ts_cfg.lf.en_arc = (uint8_t)clamp((py + ph - ry) * 100 / (ph > 1 ? ph : 1), 0, 100);
            ui.force = 1;
            return 1;
        }
        int32_t by = py + ph + 8;
        if (ry >= by && ry <= bot) {
            int32_t px = 10, pw = gw - 20, bw = pw / 4;
            uint32_t col = (uint32_t)clamp((rx - px) / (bw > 1 ? bw : 1), 0, 3);
            int32_t local_x = rx - px - (int32_t)col * bw;
            ts_cfg.lf.en_depth[col] = (uint8_t)clamp(local_x * 100 / (bw > 4 ? bw - 4 : 1), 0, 100);
            ts_cfg.en_depth_set |= (uint8_t)(1u << col);
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_MATRIX && kind == TS_TOUCH_DOWN) {
        int32_t ml = 28, mr = gw - 10, cw = (mr - ml) / 4, ch = (bot - top - 16) / 4;
        if (rx >= ml && ry >= top + 16 && ry < bot) {
            ts_ui_mx_from = (uint8_t)clamp((ry - (top + 16)) / (ch > 1 ? ch : 1), 0, 3);
            ts_ui_mx_to   = (uint8_t)clamp((rx - ml) / (cw > 1 ? cw : 1), 0, 3);
            ts_ui_mx_k    = 0u;
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_CORDS && kind == TS_TOUCH_DOWN) {
        int32_t sc_h = bot - top - 34, py = top + sc_h + 4, sc_w = gw - 16, pw = sc_w / 16;
        if (ry >= py && rx >= 8 && rx < gw - 8) {
            ts_ui_cord_sel = (uint8_t)clamp((rx - 8) / (pw > 1 ? pw : 1), 0, 15);
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_CHAIN && kind == TS_TOUCH_DOWN) {
        uint32_t flen = ts_cfg.lf.ch_form ? TS_FORM_LEN[ts_cfg.lf.ch_form % TS_FORM_N] : 1u;
        int32_t bw = (gw - 24 - (int32_t)(flen - 1u) * 4) / (int32_t)flen;
        if (rx >= 12 && ry >= top + 12 && ry <= top + 62) {
            ts_ui_chain_pos = (uint8_t)clamp((rx - 12) / (bw + 4 > 1 ? bw + 4 : 1), 0, (int32_t)flen - 1);
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_PIECE) {
        int32_t px = 10, pw = gw - 20, py = top + 12, ph = bot - py - 10;
        if (ts_cfg.lf.pl_shape == TS_PL_USER && rx >= px && rx <= px + pw && ry >= py && ry <= py + ph) {
            if (kind == TS_TOUCH_DOWN)
                ts_ui_piece_pt = (uint8_t)clamp((rx - px) * 8 / (pw > 1 ? pw : 1), 0, 7);
            ts_cfg.lf.pl_user[ts_ui_piece_pt & 7u] = (uint8_t)clamp((py + ph - ry) * 100 / (ph > 1 ? ph : 1), 0, 100);
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_GEN2 && kind == TS_TOUCH_DOWN) {
        int32_t bt_y = bot - 22, bw = (gw - 28) / 2;
        if (ry >= bt_y - 2 && ry <= bot) {
            if (rx >= 10 && rx < 10 + bw) {
                uint32_t w = ts_print_to_steps(ti, ts_ui_print_bars);
                char msg[16];
                fmt_int(msg, (int32_t)w);
                str_cpy(msg + str_len(msg), " STEPS", 7);
                ui_say("COMMIT: ", msg);
                ui.force = 1;
                return 1;
            }
            if (rx >= 18 + bw && rx <= gw - 10 && ts_undo_commit(ti)) {
                ui_say("COMMIT: ", "UNDONE");
                ui.force = 1;
                return 1;
            }
        }
    }

    if (g == GR_TS_MAKE && kind == TS_TOUCH_DOWN) {
        int32_t cw = (gw - 24) / 3, ch = (bot - top - 30) / 5;
        if (ry >= top && ry < bot - 26 && rx >= 12 && rx < gw - 12) {
            uint32_t col = (uint32_t)clamp((rx - 12) / (cw > 1 ? cw : 1), 0, 2);
            uint32_t row = (uint32_t)clamp((ry - top) / (ch > 1 ? ch : 1), 0, 4);
            ts_cfg.lf.gen_style = (uint8_t)(row * 3u + col);
            ui.force = 1;
            return 1;
        }
        if (ry >= bot - 24 && ry <= bot) {
            if (rx < gw / 2) { ts_generate_piece(); ui_message("GENERATED"); }
            else if (ts_gen_bak.valid) { ts_generate_swap(); ui_message("SWAPPED"); }
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_KEY && kind == TS_TOUCH_DOWN) {
        if (ry >= top && ry < top + 16) {
            ts_cfg.key_link = (uint8_t)((ts_cfg.key_link + 1u) & 3u);
            ts_key_link_sync(ti);
            ui.force = 1;
            return 1;
        }
        if (ry >= top + 18 && ry < bot - 16 && rx >= 12 && rx < gw - 12) {
            int32_t cw = (gw - 24) / 4;
            uint32_t col = (uint32_t)clamp((rx - 12) / (cw > 1 ? cw : 1), 0, 3);
            if (!chain_busy()) track_select(col);
            ui.force = 1;
            return 1;
        }
    }

    if (g == GR_TS_PERF) {
        int32_t fw = (gw - 30) / 4, ftop = top + 8, fh = bot - ftop - 16, mid_y = ftop + fh / 2;
        if (ry >= ftop && ry <= ftop + fh && rx >= 10 && rx <= gw - 10) {
            uint32_t col = (uint32_t)clamp((rx - 12) / (fw + 2 > 1 ? fw + 2 : 1), 0, 3);
            int32_t val = clamp((mid_y - ry) * 100 / (fh / 2 > 4 ? fh / 2 - 4 : 1), -100, 100);
            ts_cfg.perf_macro[col] = (int8_t)val;
            ui.force = 1;
            return 1;
        }
    }

    return 0;
}

#endif /* UNLEASHED_TS_UI_C */
