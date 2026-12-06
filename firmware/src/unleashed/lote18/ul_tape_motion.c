/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Lote 5 Carril 5B:
 *   Clean-room A22-inspired 4-Track Synchronized Tape Knob Motion Recorder (SAVE > TAPE MOT)
 *   - 4-lane per-track motion tape (FILT, TIMB, MOD, FX), 32 quantized steps synced to BPM/transport
 *   - Linear step interpolation for zipper-free sweeps across 1 BAR (16), 2 BAR (32), 4 BAR (64 sub-sampled)
 *   - Live ARM + OVERDUB recording from panel knobs/macros & 480x360 touchscreen strokes
 *   - A22-inspired dual spinning vector reel deck + illuminated LEDs + 4 glowing vector lane ribbons */
#include "ul_tape_motion.h"

#ifndef UL_TAPE_MOTION_DSP_DONE
#define UL_TAPE_MOTION_DSP_DONE

static uint32_t ul_tape_nsteps(const ul_tape_trk_t *cfg)
{
    return (cfg->len_mode % UL_TAPE_LEN_N) == UL_TAPE_LEN_1BAR ? 16u : UL_TAPE_STEPS;
}

static uint32_t ul_tape_step_samples(const ul_tape_trk_t *cfg)
{
    uint32_t bs = beat_samples();
    uint32_t s = ((cfg->len_mode % UL_TAPE_LEN_N) == UL_TAPE_LEN_4BAR) ? (bs >> 1) : (bs >> 2);
    return s ? s : 1u;
}

static void ul_tape_ensure_defaults(void)
{
    uint32_t ti, ln;
    if (ul_tape_inited)
        return;
    ul_tape_inited = 1u;
    for (ti = 0u; ti < NTRK; ti++) {
        ul_tape_trk_t *c = &ul_tape_cfg[ti];
        ul_tape_rt_t *rt = &ul_tape_rt[ti];
        if (!c->depth && !c->mode && !c->written[0] && !c->written[1] && !c->written[2] && !c->written[3])
            c->depth = 100u;
        for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
            c->rec_pid[ln] = 0xFFu;
            c->rec_mac[ln] = 0xFFu;
        }
        rt->touch_prev_step = -1;
    }
}

static void ul_tape_disarm_latch(uint32_t ti)
{
    ti %= NTRK;
    ul_tape_trk_t *c = &ul_tape_cfg[ti];
    track_t *t = &trk[ti];
    uint32_t ln;
    for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
        if (c->rec_pid[ln] < P_COUNT) {
            t->p[c->rec_pid[ln]] = c->rec_base_p[ln];
            c->rec_pid[ln] = 0xFFu;
        }
        if (c->rec_mac[ln] < 8u) {
            ul_mac_v[ti][c->rec_mac[ln]] = c->rec_base_m[ln];
            c->rec_mac[ln] = 0xFFu;
        }
    }
    c->rec_latch = 0u;
}

static __attribute__((noinline)) void ul_tape_block_end(track_t *t, uint32_t ti)
{
    ti %= NTRK;
    ul_tape_rt_t *rt = &ul_tape_rt[ti];
    uint32_t j;
    if (!rt->bak_n)
        return;
    for (j = rt->bak_n; j > 0u; j--) {
        uint32_t idx = j - 1u;
        uint32_t pid = rt->bak_id[idx];
        if (pid < P_COUNT)
            t->p[pid] = rt->bak_val[idx];
    }
    rt->bak_n = 0u;
}

static void ul_tape_set_mode(uint32_t ti, uint8_t new_mode)
{
    ti %= NTRK;
    ul_tape_ensure_defaults();
    ul_tape_trk_t *c = &ul_tape_cfg[ti];
    new_mode %= UL_TAPE_MODE_N;
    if (c->mode == new_mode)
        return;
    if (c->mode == UL_TAPE_REC || new_mode == UL_TAPE_OFF)
        ul_tape_disarm_latch(ti);
    if (new_mode == UL_TAPE_OFF) {
        uint32_t ln;
        ul_tape_block_end(&trk[ti], ti);
        for (ln = 0u; ln < UL_TAPE_LANES; ln++)
            ul_tape_rt[ti].out_q8[ln] = 0;
    }
    c->mode = new_mode;
}

static void ul_tape_clear_lane(uint32_t ti, uint32_t lane)
{
    uint32_t s;
    ti %= NTRK;
    lane %= UL_TAPE_LANES;
    ul_tape_ensure_defaults();
    ul_tape_block_end(&trk[ti], ti);
    ul_tape_trk_t *c = &ul_tape_cfg[ti];
    if (c->rec_pid[lane] < P_COUNT) {
        trk[ti].p[c->rec_pid[lane]] = c->rec_base_p[lane];
        c->rec_pid[lane] = 0xFFu;
    }
    if (c->rec_mac[lane] < 8u) {
        ul_mac_v[ti][c->rec_mac[lane]] = c->rec_base_m[lane];
        c->rec_mac[lane] = 0xFFu;
    }
    c->rec_latch &= (uint8_t)~(1u << lane);
    c->last_rec[lane] = 0;
    c->written[lane] = 0u;
    for (s = 0u; s < UL_TAPE_STEPS; s++)
        c->val[lane][s] = 0;
    ul_tape_rt[ti].out_q8[lane] = 0;
}

static void ul_tape_clear_track(uint32_t ti)
{
    uint32_t ln;
    ti %= NTRK;
    ul_tape_ensure_defaults();
    ul_tape_block_end(&trk[ti], ti);
    ul_tape_disarm_latch(ti);
    for (ln = 0u; ln < UL_TAPE_LANES; ln++)
        ul_tape_clear_lane(ti, ln);
}

static void ul_tape_record_step(uint32_t ti, uint32_t lane, uint32_t step, int8_t offset)
{
    ti %= NTRK;
    lane %= UL_TAPE_LANES;
    ul_tape_ensure_defaults();
    ul_tape_trk_t *c = &ul_tape_cfg[ti];
    uint32_t nsteps = ul_tape_nsteps(c);
    uint32_t s = step % nsteps;
    c->val[lane][s] = (int8_t)clamp((int32_t)offset, -64, 63);
    c->written[lane] |= (1u << s);
}

static void ul_tape_capture_snapshot(uint32_t ti)
{
    ti %= NTRK;
    ul_tape_ensure_defaults();
    const track_t *t = &trk[ti];
    ul_tape_trk_t *c = &ul_tape_cfg[ti];
    uint32_t nsteps = ul_tape_nsteps(c), ln, s;
    int32_t snap[UL_TAPE_LANES];

    snap[UL_TAPE_LANE_FILT] = ul_mac_v[ti][2] ? ((int32_t)ul_mac_v[ti][2] * 63) / 100 : (int32_t)t->p[P_ED_FLT];
    snap[UL_TAPE_LANE_TIMB] = ul_mac_v[ti][0] ? ((int32_t)ul_mac_v[ti][0] * 63) / 100
                            : (t->p[P_ED_SHP] ? (int32_t)t->p[P_ED_SHP] : (int32_t)t->p[P_E1] - 64);
    snap[UL_TAPE_LANE_MOD]  = ul_mac_v[ti][4] ? ((int32_t)ul_mac_v[ti][4] * 63) / 100
                            : (t->p[P_LD_FLT] ? (int32_t)t->p[P_LD_FLT] : (int32_t)t->p[P_DEC] - 64);
    snap[UL_TAPE_LANE_FX]   = ul_mac_v[ti][5] ? ((int32_t)ul_mac_v[ti][5] * 63) / 100
                            : (int32_t)t->p[P_REV];

    for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
        int8_t v = (int8_t)clamp(snap[ln], -64, 63);
        for (s = 0u; s < nsteps; s++) {
            c->val[ln][s] = v;
            c->written[ln] |= (1u << s);
        }
    }
    if (c->mode == UL_TAPE_OFF)
        c->mode = UL_TAPE_PLAY;
}

static int ul_tape_param_lane(const track_t *t, uint32_t pid)
{
    uint32_t cut_id = duell_eng_cut_id(t->engine % NENGINES);
    if (pid == P_ED_FLT || (cut_id != 0xFFu && pid == cut_id))
        return UL_TAPE_LANE_FILT;
    if (pid == P_ED_SHP || pid == P_E1)
        return UL_TAPE_LANE_TIMB;
    if (pid == P_LD_FLT || pid == P_LD_SHP || pid == P_LD_PIT || pid == P_LD_AMP ||
        pid == P_LRATE || pid == P_LFADE || pid == P_ATK || pid == P_DEC ||
        pid == P_SUS || pid == P_REL || pid == P_ED_PIT ||
        pid == P_M1AMT || pid == P_M2AMT || pid == P_M3AMT || pid == P_M4AMT)
        return UL_TAPE_LANE_MOD;
    if (pid == P_REV || pid == P_DLY || pid == P_CHOR || pid == P_DIST || pid == P_IMIX)
        return UL_TAPE_LANE_FX;
    return -1;
}

static void ul_tape_on_param_edit(track_t *t, uint32_t pid, int32_t old_val, int32_t new_val)
{
    uint32_t ti;
    int lane;
    if (!t || pid >= P_COUNT)
        return;
    ti = (uint32_t)(t - trk) % NTRK;
    ul_tape_ensure_defaults();
    ul_tape_trk_t *c = &ul_tape_cfg[ti];
    if (c->mode != UL_TAPE_REC)
        return;
    lane = ul_tape_param_lane(t, pid);
    if (lane < 0)
        return;
    {
        uint32_t ln = (uint32_t)lane;
        const param_desc_t *d = duell_pdesc(t, pid);
        int32_t span = d->max - d->min;
        int32_t delta, s;
        int8_t off;
        if (span <= 0)
            return;
        if (c->rec_pid[ln] != (uint8_t)pid) {
            c->rec_pid[ln] = (uint8_t)pid;
            c->rec_base_p[ln] = (int16_t)old_val;
        }
        delta = new_val - (int32_t)c->rec_base_p[ln];
        if (span != 127)
            delta = (delta * 127) / span;
        off = (int8_t)clamp(delta, -64, 63);
        s = (int32_t)(ul_tape_rt[ti].step % ul_tape_nsteps(c));
        c->val[ln][s] = off;
        c->written[ln] |= (1u << (uint32_t)s);
        c->rec_latch |= (uint8_t)(1u << ln);
        c->last_rec[ln] = off;
    }
}

static void ul_tape_on_macro_edit(uint32_t ti, uint32_t mac_idx, int32_t old_val, int32_t new_val)
{
    int lane = -1;
    ti %= NTRK;
    ul_tape_ensure_defaults();
    ul_tape_trk_t *c = &ul_tape_cfg[ti];
    if (c->mode != UL_TAPE_REC)
        return;
    if (mac_idx == 2u) lane = UL_TAPE_LANE_FILT;
    else if (mac_idx == 0u) lane = UL_TAPE_LANE_TIMB;
    else if (mac_idx == 4u || mac_idx == 1u) lane = UL_TAPE_LANE_MOD;
    else if (mac_idx == 5u) lane = UL_TAPE_LANE_FX;
    if (lane < 0)
        return;
    {
        uint32_t ln = (uint32_t)lane;
        int32_t delta, s;
        int8_t off;
        if (c->rec_mac[ln] != (uint8_t)mac_idx) {
            c->rec_mac[ln] = (uint8_t)mac_idx;
            c->rec_base_m[ln] = (int8_t)old_val;
        }
        delta = ((new_val - (int32_t)c->rec_base_m[ln]) * 63) / 100;
        off = (int8_t)clamp(delta, -64, 63);
        s = (int32_t)(ul_tape_rt[ti].step % ul_tape_nsteps(c));
        c->val[ln][s] = off;
        c->written[ln] |= (1u << (uint32_t)s);
        c->rec_latch |= (uint8_t)(1u << ln);
        c->last_rec[ln] = off;
    }
}

static void ul_tape_add_p(track_t *t, ul_tape_rt_t *rt, uint32_t id, int32_t delta)
{
    const param_desc_t *d;
    uint32_t j;
    if (id >= P_COUNT || !delta)
        return;
    d = duell_pdesc(t, id);
    if (d->max <= d->min || d->fmt == F_ENUM)
        return;
    for (j = 0u; j < rt->bak_n && rt->bak_id[j] != id; j++)
        ;
    if (j == rt->bak_n) {
        if (rt->bak_n >= UL_TAPE_BAK_MAX)
            return;
        rt->bak_id[j] = (uint8_t)id;
        rt->bak_val[j] = t->p[id];
        rt->bak_n++;
    }
    t->p[id] = (int16_t)clamp((int32_t)t->p[id] + delta, d->min, d->max);
}

static __attribute__((noinline)) void ul_tape_block_tick(track_t *t, uint32_t ti, uint32_t n)
{
    ti %= NTRK;
    ul_tape_ensure_defaults();
    ul_tape_trk_t *c = &ul_tape_cfg[ti];
    ul_tape_rt_t *rt = &ul_tape_rt[ti];
    uint32_t nsteps, step_samp, ln;

    if (rt->bak_n)
        ul_tape_block_end(t, ti);

    if (c->mode == UL_TAPE_OFF) {
        for (ln = 0u; ln < UL_TAPE_LANES; ln++)
            rt->out_q8[ln] = 0;
        return;
    }

    nsteps = ul_tape_nsteps(c);
    step_samp = ul_tape_step_samples(c);

    if (song.playing) {
        if (!rt->was_playing) {
            rt->step = 0u;
            rt->pos_samp = 0u;
            rt->was_playing = 1u;
            if (c->mode == UL_TAPE_REC && c->rec_latch) {
                for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
                    if ((c->rec_latch >> ln) & 1u) {
                        c->val[ln][0] = c->last_rec[ln];
                        c->written[ln] |= 1u;
                    }
                }
            }
        }
        rt->pos_samp += n;
        while (rt->pos_samp >= step_samp) {
            uint32_t next_s;
            rt->pos_samp -= step_samp;
            next_s = ((uint32_t)rt->step + 1u) % nsteps;
            rt->step = (uint8_t)next_s;
            if (c->mode == UL_TAPE_REC && c->rec_latch) {
                for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
                    if ((c->rec_latch >> ln) & 1u) {
                        c->val[ln][next_s] = c->last_rec[ln];
                        c->written[ln] |= (1u << next_s);
                    }
                }
            }
        }
    } else if (rt->was_playing) {
        rt->was_playing = 0u;
        rt->step = 0u;
        rt->pos_samp = 0u;
        ul_tape_disarm_latch(ti);
    }

    {
        uint32_t s0 = (uint32_t)rt->step % nsteps;
        uint32_t s1 = (s0 + 1u) % nsteps;
        int32_t frac_q12 = (int32_t)((rt->pos_samp * 4096u) / step_samp);
        int32_t depth = clamp((int32_t)c->depth, 0, 100);
        uint32_t ph_num = (s0 << 12) + (uint32_t)clamp(frac_q12, 0, 4096);
        uint32_t cut_id = duell_eng_cut_id(t->engine % NENGINES);

        if (frac_q12 > 4096) frac_q12 = 4096;
        rt->phase_q15 = (uint16_t)((ph_num * 32768u) / (nsteps << 12));

        for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
            int32_t v0, v1, iq8, off;
            if (!c->written[ln] || !depth) {
                rt->out_q8[ln] = 0;
                continue;
            }
            v0 = ((c->written[ln] >> s0) & 1u) ? (int32_t)c->val[ln][s0] : 0;
            v1 = ((c->written[ln] >> s1) & 1u) ? (int32_t)c->val[ln][s1] : 0;
            iq8 = (v0 * 256) + (((v1 - v0) * frac_q12) >> 4);
            iq8 = (iq8 * depth) / 100;
            rt->out_q8[ln] = (int16_t)iq8;

            /* While a lane is physically latched in active REC, the live knob owns t->p[] directly */
            if (c->mode == UL_TAPE_REC && ((c->rec_latch >> ln) & 1u))
                continue;

            off = (iq8 >= 0) ? ((iq8 + 128) >> 8) : -((-iq8 + 128) >> 8);
            if (!off)
                continue;

            if (ln == UL_TAPE_LANE_FILT) {
                ul_tape_add_p(t, rt, P_ED_FLT, off);
                if (cut_id != 0xFFu) {
                    const param_desc_t *cd = duell_pdesc(t, cut_id);
                    int32_t cspan = cd->max - cd->min;
                    if (cspan > 8)
                        ul_tape_add_p(t, rt, cut_id, (off * cspan) / 127);
                }
            } else if (ln == UL_TAPE_LANE_TIMB) {
                const param_desc_t *ed = duell_pdesc(t, P_E1);
                int32_t espan = ed->max - ed->min;
                ul_tape_add_p(t, rt, P_ED_SHP, off);
                if (espan > 8 && ed->fmt != F_ENUM)
                    ul_tape_add_p(t, rt, P_E1, (off * espan) / 127);
            } else if (ln == UL_TAPE_LANE_MOD) {
                ul_tape_add_p(t, rt, P_LD_FLT, off);
                ul_tape_add_p(t, rt, P_DEC, off);
                if (!t->p[P_LSYNC])
                    ul_tape_add_p(t, rt, P_LRATE, off / 2);
            } else {
                ul_tape_add_p(t, rt, P_REV, off);
                ul_tape_add_p(t, rt, P_DLY, (off * 3) / 4);
            }
        }
    }
}

/* ---------------------------------------------------------------------------
 * ED_CRV SysEx Opcode 111: Motion Tape Control & Inspection (7-bit clean)
 *   act 0: GET   [111, 0, trk] -> [111, 0, trk, mode, len_mode, sel_lane, depth, step, m0..m3]
 *   act 1: SET   [111, 1, trk, mode, len_mode, sel_lane, depth] -> GET reply
 *   act 2: WRITE [111, 2, trk, lane, step, val+64] -> GET reply
 *   act 3: READ  [111, 3, trk, lane] -> [111, 3, trk, lane, 32 x (val+64)]
 *   act 4: CLEAR [111, 4, trk, lane(0..3 or >=4 all)] -> GET reply
 *   act 5: SNAP  [111, 5, trk] -> GET reply
 * --------------------------------------------------------------------------- */
static void ul_tape_push7(uint8_t *out, uint32_t max_out, uint32_t *pos, uint32_t v)
{
    if (*pos < max_out)
        out[(*pos)++] = (uint8_t)(v & 127u);
}

static int ul_tape_sysex_exec(uint32_t op, const uint8_t *d, uint32_t len,
                              uint8_t *out, uint32_t max_out, uint32_t *out_len)
{
    uint32_t act, ti, pos = 0u, k;
    const ul_tape_trk_t *c;
    const ul_tape_rt_t *rt;
    if (op != 111u || !out || !out_len || max_out < 16u)
        return 0;
    ul_tape_ensure_defaults();
    act = (len >= 1u) ? d[0] : 0u;
    ti  = (len >= 2u ? d[1] : song.sel) % NTRK;
    c   = &ul_tape_cfg[ti];
    rt  = &ul_tape_rt[ti];

    if (act == 1u) {
        if (len >= 3u) ul_tape_set_mode(ti, d[2]);
        if (len >= 4u) ul_tape_cfg[ti].len_mode = (uint8_t)(d[3] % UL_TAPE_LEN_N);
        if (len >= 5u) ul_tape_cfg[ti].sel_lane = (uint8_t)(d[4] % UL_TAPE_LANES);
        if (len >= 6u) ul_tape_cfg[ti].depth    = (uint8_t)clamp((int32_t)d[5], 0, 100);
    } else if (act == 2u && len >= 5u) {
        uint32_t ln = d[2] % UL_TAPE_LANES;
        uint32_t st = d[3] % UL_TAPE_STEPS;
        int8_t ov = (int8_t)clamp((int32_t)d[4] - 64, -64, 63);
        ul_tape_record_step(ti, ln, st, ov);
    } else if (act == 3u) {
        uint32_t ln = (len >= 3u ? d[2] : c->sel_lane) % UL_TAPE_LANES;
        ul_tape_push7(out, max_out, &pos, 111u);
        ul_tape_push7(out, max_out, &pos, 3u);
        ul_tape_push7(out, max_out, &pos, ti);
        ul_tape_push7(out, max_out, &pos, ln);
        for (k = 0u; k < UL_TAPE_STEPS; k++)
            ul_tape_push7(out, max_out, &pos, (uint32_t)((int32_t)c->val[ln][k] + 64));
        *out_len = pos;
        return 1;
    } else if (act == 4u) {
        uint32_t ln = len >= 3u ? d[2] : UL_TAPE_LANES;
        if (ln < UL_TAPE_LANES) ul_tape_clear_lane(ti, ln);
        else ul_tape_clear_track(ti);
    } else if (act == 5u) {
        ul_tape_capture_snapshot(ti);
    }

    ul_tape_push7(out, max_out, &pos, 111u);
    ul_tape_push7(out, max_out, &pos, act & 127u);
    ul_tape_push7(out, max_out, &pos, ti);
    ul_tape_push7(out, max_out, &pos, c->mode % UL_TAPE_MODE_N);
    ul_tape_push7(out, max_out, &pos, c->len_mode % UL_TAPE_LEN_N);
    ul_tape_push7(out, max_out, &pos, c->sel_lane % UL_TAPE_LANES);
    ul_tape_push7(out, max_out, &pos, clamp((int32_t)c->depth, 0, 100));
    ul_tape_push7(out, max_out, &pos, rt->step % UL_TAPE_STEPS);
    for (k = 0u; k < UL_TAPE_LANES; k++)
        ul_tape_push7(out, max_out, &pos, c->written[k] ? 1u : 0u);
    *out_len = pos;
    return 1;
}

static int ul_tape_sysex_emit(uint32_t op, const uint8_t *d, uint32_t len, void (*emit)(uint32_t))
{
    uint8_t buf[48];
    uint32_t n = 0u, i;
    if (!emit || !ul_tape_sysex_exec(op, d, len, buf, sizeof buf, &n))
        return 0;
    for (i = 0u; i < n; i++)
        emit(buf[i]);
    return 1;
}

#endif /* UL_TAPE_MOTION_DSP_DONE */

/* ---------------------------------------------------------------------------
 * A22-Inspired Vector HUD, Cards, Knobs & Touchscreen (240x240 and 480x360)
 * --------------------------------------------------------------------------- */
#if defined(T_SURF) && !defined(UL_TAPE_MOTION_UI_DONE)
#define UL_TAPE_MOTION_UI_DONE

#ifndef T_REC
#define T_REC T_ACCENT
#endif

static const char *const UL_TAPE_MODE_NAMES[UL_TAPE_MODE_N] = {"OFF", "PLAY", "REC"};
static const char *const UL_TAPE_LEN_NAMES[UL_TAPE_LEN_N]   = {"1BAR", "2BAR", "4BAR"};
static const char *const UL_TAPE_LEN_FULL[UL_TAPE_LEN_N]    = {"1BAR 16", "2BAR 32", "4BAR 64"};
static const char *const UL_TAPE_LANE_NAMES[UL_TAPE_LANES]  = {"FILT", "TIMB", "MOD", "FX"};
static const char *const UL_TAPE_LANE_SHORT[UL_TAPE_LANES]  = {"FLT", "TMB", "MOD", "FX"};
static const char *const UL_TAPE_LANE_FULL[UL_TAPE_LANES]   = {"1:FILT", "2:TIMB", "3:MOD", "4:FX"};

static int ul_tape_ui_page(uint32_t g)
{
    return g == GR_TAPE_MOT;
}

static uint32_t ul_tape_ui_sig(uint32_t ti)
{
    ti %= NTRK;
    ul_tape_ensure_defaults();
    const ul_tape_trk_t *c = &ul_tape_cfg[ti];
    const ul_tape_rt_t *rt = &ul_tape_rt[ti];
    uint32_t h = ((uint32_t)c->mode << 24) ^ ((uint32_t)c->len_mode << 20) ^
                 ((uint32_t)c->sel_lane << 16) ^ ((uint32_t)c->depth << 8) ^
                 ((uint32_t)rt->step << 1) ^ (uint32_t)(rt->phase_q15 >> 9);
    uint32_t ln;
    for (ln = 0u; ln < UL_TAPE_LANES; ln++)
        h = (h ^ c->written[ln] ^ (uint32_t)(uint16_t)rt->out_q8[ln]) * 16777619u;
    return h;
}

static void ul_tape_fmt_signed(char *out, int32_t v)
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

static int ul_tape_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    const ul_tape_trk_t *cfg;
    if (g != GR_TAPE_MOT)
        return 0;
    ul_tape_ensure_defaults();
    cfg = &ul_tape_cfg[ti];
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;
    c &= 3u;

    if (c == 0u) {
        *lb = "MODE";
        str_cpy(val, UL_TAPE_MODE_NAMES[cfg->mode % UL_TAPE_MODE_N], 7);
        *ratio = (int32_t)(cfg->mode % UL_TAPE_MODE_N) * 500;
        return cfg->mode != UL_TAPE_OFF;
    }
    if (c == 1u) {
        *lb = "LANE";
        str_cpy(val, UL_TAPE_LANE_NAMES[cfg->sel_lane % UL_TAPE_LANES], 7);
        *ratio = (int32_t)(cfg->sel_lane % UL_TAPE_LANES) * 333;
        return cfg->written[cfg->sel_lane % UL_TAPE_LANES] != 0u;
    }
    if (c == 2u) {
        *lb = "LEN";
        str_cpy(val, UL_TAPE_LEN_NAMES[cfg->len_mode % UL_TAPE_LEN_N], 7);
        *ratio = (int32_t)(cfg->len_mode % UL_TAPE_LEN_N) * 500;
        return 1;
    }
    *lb = "DEPTH";
    fmt_int(val, clamp((int32_t)cfg->depth, 0, 100));
    *unit = "%";
    *ratio = clamp((int32_t)cfg->depth, 0, 100) * 10;
    return cfg->mode != UL_TAPE_OFF && cfg->depth > 0u;
}

static void ul_tape_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_tape_trk_t *cfg;
    int32_t dir = s > 0 ? 1 : -1;
    if (g != GR_TAPE_MOT || !s)
        return;
    ul_tape_ensure_defaults();
    cfg = &ul_tape_cfg[ti];
    c &= 3u;

    if (c == 0u) {
        uint8_t nxt = (uint8_t)((cfg->mode + UL_TAPE_MODE_N + dir) % UL_TAPE_MODE_N);
        ul_tape_set_mode(ti, nxt);
    } else if (c == 1u) {
        cfg->sel_lane = (uint8_t)((cfg->sel_lane + UL_TAPE_LANES + dir) % UL_TAPE_LANES);
    } else if (c == 2u) {
        cfg->len_mode = (uint8_t)((cfg->len_mode + UL_TAPE_LEN_N + dir) % UL_TAPE_LEN_N);
    } else {
        cfg->depth = (uint8_t)clamp((int32_t)cfg->depth + s * 4, 0, 100);
    }
    ui.force = 1;
}

static void ul_tape_draw_spool(int32_t cx, int32_t cy, int32_t r, uint32_t ang_ph,
                               uint16_t rim_col, uint16_t spoke_col, uint16_t hub_col)
{
    uint32_t k;
    int32_t px = 0, py = 0;
    for (k = 0u; k <= 12u; k++) {
        uint32_t ph = k * 0x15555555u;
        int32_t sx = cx + ((osc_sine(ph + 0x40000000u) * r) >> 15);
        int32_t sy = cy + ((osc_sine(ph) * r) >> 15);
        if (k > 0u)
            cv_line(px, py, sx, sy, rim_col);
        px = sx;
        py = sy;
    }
    for (k = 0u; k < 3u; k++) {
        uint32_t ph = ang_ph + k * 0x55555555u;
        int32_t dx = osc_sine(ph + 0x40000000u);
        int32_t dy = osc_sine(ph);
        int32_t x0 = cx + ((dx * 6) >> 15);
        int32_t y0 = cy + ((dy * 6) >> 15);
        int32_t x1 = cx + ((dx * (r - 2)) >> 15);
        int32_t y1 = cy + ((dy * (r - 2)) >> 15);
        cv_line(x0, y0, x1, y1, spoke_col);
    }
    cv_rrect(cx - 5, cy - 5, 10, 10, 5, hub_col, T_BG);
    cv_rrect(cx - 2, cy - 2, 4, 4, 2, T_INK, hub_col);
}

static void ul_tape_ui_graph(uint32_t c)
{
    uint32_t ti = song.sel % NTRK, ln;
    const ul_tape_trk_t *cfg;
    const ul_tape_rt_t *rt;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h();
    uint32_t nsteps;
    uint16_t led_bg, led_fg, led_dot;
    const char *led_txt;
    char b[24], num[8];
    (void)c;

    ul_tape_ensure_defaults();
    cfg = &ul_tape_cfg[ti];
    rt = &ul_tape_rt[ti];
    nsteps = ul_tape_nsteps(cfg);
    cv_oy = 0;

    if (cfg->mode == UL_TAPE_REC) {
        led_bg = T_REC;
        led_fg = T_INK;
        led_dot = T_INK;
        led_txt = "REC";
    } else if (cfg->mode == UL_TAPE_PLAY) {
        led_bg = T_THEME;
        led_fg = T_INK;
        led_dot = T_ACCENT;
        led_txt = "PLAY";
    } else {
        led_bg = T_RAISE;
        led_fg = T_TEXT;
        led_dot = T_DIM;
        led_txt = "BYPASS";
    }

    if (h >= 180) {
        int32_t row_h = (h >= 238) ? 24 : 20;
        int32_t stride = (h >= 238) ? 26 : 22;
        uint32_t ang_l = ((uint32_t)rt->phase_q15 << 17);
        uint32_t ang_r = ang_l + 0x2AAAAAABu;
        uint32_t disp_steps = (cfg->len_mode == UL_TAPE_LEN_4BAR) ? 64u : nsteps;
        uint32_t disp_cur = ((cfg->len_mode == UL_TAPE_LEN_4BAR) ? ((uint32_t)(rt->step % nsteps) * 2u) : (uint32_t)(rt->step % nsteps)) + 1u;
        int32_t pw = clamp(((int32_t)rt->phase_q15 * 60) / 32768, 2, 60);

        /* Header + Transport LED Indicator */
        cv_text_on(10, 4, &AF_S, "TAPE MOTION", T_THEME, T_SURF);
        cv_rrect(158, 3, 72, 15, 3, led_bg, T_SURF);
        if (cfg->mode != UL_TAPE_OFF) {
            cv_rrect(164, 7, 6, 7, 3, led_dot, led_bg);
            cv_text_in(172, 5, 54, &AF_S, led_txt, led_fg, led_bg);
        } else {
            cv_text_in(158, 5, 72, &AF_S, led_txt, led_fg, led_bg);
        }

        /* Dual Spinning Vector Cassette / Reel-to-Reel Spools */
        cv_rrect(10, 22, 220, 68, 5, T_BG, T_SURF);
        cv_frame(10, 22, 220, 68, T_DIM);
        cv_line(46, 30, 194, 30, T_RAISE);
        cv_line(46, 82, 194, 82, T_RAISE);
        cv_rrect(44, 28, 4, 4, 1, T_MID, T_BG);
        cv_rrect(192, 28, 4, 4, 1, T_MID, T_BG);

        ul_tape_draw_spool(52, 56, 21, ang_l,
                           cfg->mode == UL_TAPE_REC ? T_REC : (cfg->mode == UL_TAPE_PLAY ? T_MID : T_DIM),
                           cfg->mode == UL_TAPE_REC ? T_REC : (cfg->mode == UL_TAPE_PLAY ? T_ACCENT : T_DIM),
                           cfg->mode ? tc : T_RAISE);
        ul_tape_draw_spool(188, 56, 21, ang_r,
                           cfg->mode == UL_TAPE_REC ? T_REC : (cfg->mode == UL_TAPE_PLAY ? T_MID : T_DIM),
                           cfg->mode == UL_TAPE_REC ? T_REC : (cfg->mode == UL_TAPE_PLAY ? T_ACCENT : T_DIM),
                           cfg->mode ? tc : T_RAISE);

        /* Center Cassette Window */
        cv_rrect(84, 35, 72, 42, 4, T_SURF, T_BG);
        cv_text_in(84, 38, 72, &AF_S, UL_TAPE_LEN_FULL[cfg->len_mode % UL_TAPE_LEN_N], T_THEME, T_SURF);
        b[0] = 'S';
        b[1] = (char)('0' + (disp_cur / 10u));
        b[2] = (char)('0' + (disp_cur % 10u));
        b[3] = '/';
        b[4] = (char)('0' + (disp_steps / 10u));
        b[5] = (char)('0' + (disp_steps % 10u));
        b[6] = 0;
        cv_text_in(84, 53, 72, &AF_S, b, cfg->mode ? T_TEXT : T_MID, T_SURF);
        cv_rrect(90, 70, 60, 3, 1, T_RAISE, T_SURF);
        cv_rrect(90, 70, pw, 3, 1, cfg->mode == UL_TAPE_REC ? T_REC : T_ACCENT, T_RAISE);

        /* 4 Soft Transport & Action Tiles */
        {
            uint16_t r_bg = (cfg->mode == UL_TAPE_REC) ? T_REC : T_BG;
            uint16_t r_fg = (cfg->mode == UL_TAPE_REC) ? T_INK : T_TEXT;
            uint16_t p_bg = (cfg->mode == UL_TAPE_PLAY) ? T_THEME : T_BG;
            uint16_t p_fg = (cfg->mode == UL_TAPE_PLAY) ? T_INK : T_TEXT;
            cv_rrect(10,  95, 52, 19, 3, r_bg, T_SURF);
            cv_text_in(10, 98, 52, &AF_S, "REC", r_fg, r_bg);
            cv_rrect(66,  95, 52, 19, 3, p_bg, T_SURF);
            cv_text_in(66, 98, 52, &AF_S, "PLAY", p_fg, p_bg);
            cv_rrect(122, 95, 52, 19, 3, T_BG, T_SURF);
            cv_text_in(122, 98, 52, &AF_S, "SNAP", T_ACCENT, T_BG);
            cv_rrect(178, 95, 52, 19, 3, T_BG, T_SURF);
            cv_text_in(178, 98, 52, &AF_S, "CLR", T_MID, T_BG);
        }

        /* 4 Live Lane Telemetry Bars */
        for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
            int32_t ry = 119 + (int32_t)ln * stride;
            int has = cfg->written[ln] != 0u;
            int sel = (ln == (cfg->sel_lane % UL_TAPE_LANES));
            int32_t val = (rt->out_q8[ln] >= 0) ? ((rt->out_q8[ln] + 128) >> 8) : -((-rt->out_q8[ln] + 128) >> 8);
            int32_t my = ry + row_h / 2 - 3;
            int32_t bw = clamp(((val < 0 ? -val : val) * 58) / 64, 1, 58);
            if (ry + row_h > h - 16)
                break;
            cv_rrect(10, ry, 220, row_h, 3, T_BG, T_SURF);
            if (sel)
                cv_frame(10, ry, 220, row_h, T_ACCENT);
            cv_text_on(16, ry + (row_h - 12) / 2, &AF_S, UL_TAPE_LANE_NAMES[ln],
                       sel ? T_ACCENT : (has ? T_TEXT : T_MID), T_BG);
            cv_rrect(56, my, 122, 6, 2, T_RAISE, T_BG);
            cv_rect(56 + 61, my - 1, 1, 8, T_MID);
            if (has && val != 0) {
                int32_t bx = (val >= 0) ? (56 + 61) : (56 + 61 - bw);
                cv_rrect(bx, my, bw, 6, 2, cfg->mode == UL_TAPE_REC ? T_REC : tc, T_RAISE);
            }
            if (has) ul_tape_fmt_signed(num, val);
            else str_cpy(num, "--", sizeof num);
            cv_text_r(224, ry + (row_h - 12) / 2, &AF_S, num, has ? T_TEXT : T_DIM, T_BG);
        }

        if (h >= 236)
            cv_text_on(10, h - 14, &AF_S, "DRAG RIGHT LANES / TAP TILES", T_DIM, T_SURF);
    } else {
        /* Compact 240x240 Layout */
        int32_t stride = (h - 24) / 4;
        int32_t row_h = stride > 4 ? stride - 2 : stride;
        cv_text_on(10, 3, &AF_S, "TAPE MOT", T_THEME, T_SURF);
        cv_rrect(166, 2, 64, 14, 3, led_bg, T_SURF);
        cv_text_in(166, 3, 64, &AF_S, UL_TAPE_MODE_NAMES[cfg->mode % UL_TAPE_MODE_N], led_fg, led_bg);

        for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
            int32_t ry = 20 + (int32_t)ln * stride;
            int has = cfg->written[ln] != 0u;
            int sel = (ln == (cfg->sel_lane % UL_TAPE_LANES));
            int32_t wx = 46, ww = 180, wy = ry + 3, wh = row_h - 6, mid_y = wy + wh / 2;
            uint32_t s;
            int32_t px = wx, py = mid_y;
            if (ry + row_h > h - 2 || wh < 6)
                break;
            cv_rrect(10, ry, 220, row_h, 3, T_BG, T_SURF);
            if (sel)
                cv_frame(10, ry, 220, row_h, T_ACCENT);
            cv_text_on(14, ry + (row_h - 12) / 2, &AF_S, UL_TAPE_LANE_SHORT[ln],
                       sel ? T_ACCENT : (has ? T_TEXT : T_MID), T_BG);
            cv_rect(wx, mid_y, ww, 1, T_RAISE);
            for (s = 0u; s < nsteps; s++) {
                int32_t sx = wx + (int32_t)(s * (uint32_t)(ww - 1) / (nsteps > 1u ? nsteps - 1u : 1u));
                int32_t sv = ((cfg->written[ln] >> s) & 1u) ? (int32_t)cfg->val[ln][s] : 0;
                int32_t sy = clamp(mid_y - (sv * (wh / 2 - 1)) / 64, wy, wy + wh - 1);
                if (s > 0u)
                    cv_line(px, py, sx, sy, has ? (cfg->mode == UL_TAPE_REC ? T_REC : tc) : T_DIM);
                px = sx;
                py = sy;
            }
            {
                int32_t hx = wx + (int32_t)(((uint32_t)rt->phase_q15 * (uint32_t)(ww - 1)) >> 15);
                cv_rect(hx, wy, 1, wh, cfg->mode == UL_TAPE_REC ? T_REC : T_ACCENT);
            }
        }
    }
}

static void ul_tape_ui_graph_right(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK, ln;
    const ul_tape_trk_t *cfg;
    const ul_tape_rt_t *rt;
    uint16_t tc = T_TRK(ti);
    int32_t h = (int32_t)graph_h();
    int32_t avail_h, stride, lane_h;
    uint32_t nsteps;
    char num[8];
    (void)g;
    (void)c;

    ul_tape_ensure_defaults();
    cfg = &ul_tape_cfg[ti];
    rt = &ul_tape_rt[ti];
    nsteps = ul_tape_nsteps(cfg);
    cv_oy = 0;

    cv_text_on(10, 4, &AF_S, "MOTION RIBBONS", T_THEME, T_SURF);
    cv_rrect(166, 3, 64, 15, 3, T_RAISE, T_SURF);
    cv_text_in(166, 5, 64, &AF_S, UL_TAPE_LEN_FULL[cfg->len_mode % UL_TAPE_LEN_N], T_TEXT, T_RAISE);
    cv_rect(10, 20, 220, 1, T_RAISE);

    avail_h = h - 40;
    if (avail_h < 80) avail_h = 80;
    stride = avail_h / 4;
    lane_h = stride > 4 ? stride - 4 : stride;

    for (ln = 0u; ln < UL_TAPE_LANES; ln++) {
        int32_t ly = 24 + (int32_t)ln * stride;
        int has = cfg->written[ln] != 0u;
        int sel = (ln == (cfg->sel_lane % UL_TAPE_LANES));
        int latched = (cfg->mode == UL_TAPE_REC) && (((cfg->rec_latch >> ln) & 1u) != 0u);
        int32_t wx = 14, wy = ly + 16, ww = 212, wh = lane_h - 19, mid_y = wy + wh / 2;
        uint32_t q, s;
        int32_t px = wx, py = mid_y;
        uint16_t wave_col = latched ? T_REC : (has ? (sel ? T_ACCENT : tc) : T_DIM);
        uint16_t glow_col = latched ? T_REC : (has ? T_RAISE : T_BG);
        const char *tag;
        uint16_t tag_col;

        if (ly + lane_h > h - 16 || wh < 8)
            break;

        cv_rrect(10, ly, 220, lane_h, 4, T_BG, T_SURF);
        if (sel)
            cv_frame(10, ly, 220, lane_h, latched ? T_REC : T_ACCENT);

        cv_text_on(16, ly + 2, &AF_S, UL_TAPE_LANE_FULL[ln],
                   sel ? T_ACCENT : (has ? T_TEXT : T_MID), T_BG);

        if (latched) {
            tag = "ARM";
            tag_col = T_REC;
        } else if (has) {
            int32_t val = (rt->out_q8[ln] >= 0) ? ((rt->out_q8[ln] + 128) >> 8) : -((-rt->out_q8[ln] + 128) >> 8);
            ul_tape_fmt_signed(num, val);
            tag = num;
            tag_col = T_TEXT;
        } else {
            tag = "--";
            tag_col = T_DIM;
        }
        cv_text_r(224, ly + 2, &AF_S, tag, tag_col, T_BG);

        cv_rect(wx, mid_y, ww, 1, T_RAISE);
        for (q = 1u; q < 4u; q++)
            cv_rect(wx + (int32_t)(q * (uint32_t)ww / 4u), wy, 1, wh, T_RAISE);

        for (s = 0u; s < nsteps; s++) {
            int32_t sx = wx + (int32_t)(s * (uint32_t)(ww - 1) / (nsteps > 1u ? nsteps - 1u : 1u));
            int32_t sv = ((cfg->written[ln] >> s) & 1u) ? (int32_t)cfg->val[ln][s] : 0;
            int32_t sy = clamp(mid_y - (sv * (wh / 2 - 2)) / 64, wy + 1, wy + wh - 2);
            if (has && sv != 0) {
                int32_t top = sy < mid_y ? sy : mid_y;
                int32_t bh = (sy < mid_y ? mid_y - sy : sy - mid_y) + 1;
                cv_rect(sx, top, 2, bh, glow_col);
            }
            if (s > 0u)
                cv_line_t(px, py, sx, sy, wave_col, 2);
            px = sx;
            py = sy;
        }

        {
            int32_t hx = wx + (int32_t)(((uint32_t)rt->phase_q15 * (uint32_t)(ww - 1)) >> 15);
            cv_rect(hx, wy, 2, wh, (cfg->mode == UL_TAPE_REC) ? T_REC : T_ACCENT);
        }
    }

    if (h >= 216)
        cv_text_on(10, h - 14, &AF_S, "STROKE LANE TO DRAW MOTION", T_DIM, T_SURF);
}

static void ul_tape_touch_stroke(uint32_t ti, uint32_t ln, int32_t step, int32_t val, uint32_t kind)
{
    ul_tape_trk_t *cfg = &ul_tape_cfg[ti];
    ul_tape_rt_t *rt = &ul_tape_rt[ti];
    int32_t nsteps = (int32_t)ul_tape_nsteps(cfg);
    step = clamp(step, 0, nsteps - 1);
    val = clamp(val, -64, 63);

    if (kind == 0u || rt->touch_prev_step < 0) {
        ul_tape_record_step(ti, ln, (uint32_t)step, (int8_t)val);
    } else {
        int32_t s0 = rt->touch_prev_step;
        int32_t v0 = rt->touch_prev_val;
        int32_t ds = step - s0;
        int32_t ad = ds < 0 ? -ds : ds;
        int32_t dir = ds >= 0 ? 1 : -1;
        int32_t i;
        if (ad == 0) {
            ul_tape_record_step(ti, ln, (uint32_t)step, (int8_t)val);
        } else {
            for (i = 0; i <= ad; i++) {
                int32_t cs = s0 + i * dir;
                int32_t cv = v0 + ((val - v0) * i) / ad;
                ul_tape_record_step(ti, ln, (uint32_t)cs, (int8_t)cv);
            }
        }
    }
    rt->touch_prev_step = (int8_t)step;
    rt->touch_prev_val = (int8_t)val;
    if (cfg->mode == UL_TAPE_OFF)
        cfg->mode = UL_TAPE_PLAY;
}

static int ul_tape_touch(uint32_t g, uint32_t kind, int32_t rx, int32_t ry, int32_t gw, int32_t gh)
{
    uint32_t ti = song.sel % NTRK;
    ul_tape_trk_t *cfg;
    ul_tape_rt_t *rt;
    if (g != GR_TAPE_MOT)
        return 0;
    ul_tape_ensure_defaults();
    cfg = &ul_tape_cfg[ti];
    rt = &ul_tape_rt[ti];

    if (kind == 2u) {
        rt->touch_prev_step = -1;
        ui.force = 1;
        return 1;
    }

    /* Right panel in 480x360 mode: Loop length pill + 4 interactive automation ribbons */
    if (gw >= 360 && rx >= 240 && rx < 480) {
        int32_t lx = rx - 240;
        int32_t avail_h = gh - 40;
        int32_t stride, lane_h, ln_i;
        if (avail_h < 80) avail_h = 80;
        stride = avail_h / 4;
        lane_h = stride > 4 ? stride - 4 : stride;

        if (kind == 0u && ry >= 0 && ry <= 22 && lx >= 158 && lx <= 234) {
            cfg->len_mode = (uint8_t)((cfg->len_mode + 1u) % UL_TAPE_LEN_N);
            ui.force = 1;
            return 1;
        }
        if (ry >= 24 && ry < 24 + 4 * stride) {
            ln_i = clamp((ry - 24) / (stride ? stride : 1), 0, 3);
            cfg->sel_lane = (uint8_t)ln_i;
            {
                int32_t ly = 24 + ln_i * stride;
                int32_t wy = ly + 16, wh = lane_h - 19, mid_y = wy + wh / 2;
                int32_t nsteps = (int32_t)ul_tape_nsteps(cfg);
                int32_t step = clamp(((lx - 14) * nsteps) / 212, 0, nsteps - 1);
                int32_t val = clamp(((mid_y - ry) * 64) / (wh > 4 ? (wh / 2 - 2) : 1), -64, 63);
                ul_tape_touch_stroke(ti, (uint32_t)ln_i, step, val, kind);
            }
            ui.force = 1;
            return 1;
        }
        return 1;
    }

    if (rx < 0 || rx >= 240 || ry < 0 || ry >= gh)
        return 0;

    /* Transport LED pill */
    if (kind == 0u && ry >= 0 && ry <= 21 && rx >= 154 && rx <= 234) {
        ul_tape_set_mode(ti, (uint8_t)((cfg->mode + 1u) % UL_TAPE_MODE_N));
        ui.force = 1;
        return 1;
    }

    if (gh >= 180) {
        int32_t stride = (gh >= 238) ? 26 : 22;
        if (kind == 0u && ry >= 35 && ry <= 77 && rx >= 84 && rx <= 156) {
            cfg->len_mode = (uint8_t)((cfg->len_mode + 1u) % UL_TAPE_LEN_N);
            ui.force = 1;
            return 1;
        }
        if (kind == 0u && ry >= 93 && ry <= 116) {
            if (rx >= 10 && rx < 62) {
                ul_tape_set_mode(ti, (cfg->mode == UL_TAPE_REC) ? UL_TAPE_PLAY : UL_TAPE_REC);
            } else if (rx >= 66 && rx < 118) {
                ul_tape_set_mode(ti, (cfg->mode == UL_TAPE_PLAY) ? UL_TAPE_OFF : UL_TAPE_PLAY);
            } else if (rx >= 122 && rx < 174) {
                ul_tape_capture_snapshot(ti);
                ui_message("TAPE SNAPSHOT");
            } else if (rx >= 178 && rx < 230) {
                ul_tape_clear_lane(ti, cfg->sel_lane);
                ui_message("LANE CLEARED");
            }
            ui.force = 1;
            return 1;
        }
        if (kind == 0u && ry >= 119 && ry < gh - 16) {
            int32_t ln_i = clamp((ry - 119) / (stride ? stride : 1), 0, 3);
            cfg->sel_lane = (uint8_t)ln_i;
            ui.force = 1;
            return 1;
        }
    } else {
        /* Compact 240x240 direct lane drawing */
        int32_t stride = (gh - 24) / 4;
        if (ry >= 20 && ry < 20 + 4 * stride && stride > 4) {
            int32_t ln_i = clamp((ry - 20) / stride, 0, 3);
            int32_t row_h = stride - 2;
            int32_t ry0 = 20 + ln_i * stride;
            int32_t wy = ry0 + 3, wh = row_h - 6, mid_y = wy + wh / 2;
            int32_t nsteps = (int32_t)ul_tape_nsteps(cfg);
            int32_t step = clamp(((rx - 46) * nsteps) / 180, 0, nsteps - 1);
            int32_t val = clamp(((mid_y - ry) * 64) / (wh > 2 ? (wh / 2 - 1) : 1), -64, 63);
            cfg->sel_lane = (uint8_t)ln_i;
            ul_tape_touch_stroke(ti, (uint32_t)ln_i, step, val, kind);
            ui.force = 1;
            return 1;
        }
    }
    return 1;
}

#endif /* T_SURF && !UL_TAPE_MOTION_UI_DONE */
