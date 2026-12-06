/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Lote 5C: #7 WHEEL (ENG_WHEEL_UL) — OrganVave B3 Upgrades
 * Wraps upstream firmware/engines/src/eng_wheel.c without modifying the
 * Felucca-Engines submodule:
 *   - 32 curated B3 registrations & 32 B3 presets (UL_OV_B3_PRESETS)
 *   - 9-drawbar Q15 gain table (UL_OV_B3_LV_Q15)
 *   - Multi-contact key-click transient (ul_ov_b3_click_t)
 *   - 9-stage Scanner Chorus/Vibrato V1..V3, C1..C3 (ul_ov_b3_cv_t)
 *   - Dual-rotor Leslie Horn/Drum crossover + stereo Doppler/AM (ul_ov_b3_leslie_t)
 */
#ifndef UNLEASHED_UL_WHEEL_B3_C
#define UNLEASHED_UL_WHEEL_B3_C

#include "ul_guru_b3_ext.h"

static int32_t wheel_b3_side[NPART][CTL];
static uint8_t wheel_b3_sd[NPART];

static ul_ov_b3_click_t wheel_b3_click[NPART][NVOICE];
static ul_ov_b3_cv_t    wheel_b3_cv[NPART];
static ul_ov_b3_leslie_t wheel_b3_leslie[NPART];
static uint8_t          wheel_b3_init[NPART];
static int32_t          wheel_b3_rwet[NPART];

static inline int32_t wheel_ul_level(const int16_t *p, uint32_t k)
{
    int32_t d = (int32_t)ul_ov_b3_reg_digit((uint32_t)p[P_E0], k);
    d += k < 2u ? p[P_E1] : k < 4u ? p[P_E2] : p[P_E3];
    return clamp(d, 0, 8);
}

static void wheel_ul_ensure_part(uint32_t p_idx)
{
    if (!wheel_b3_init[p_idx]) {
        ul_ov_b3_cv_reset(&wheel_b3_cv[p_idx]);
        ul_ov_b3_leslie_reset(&wheel_b3_leslie[p_idx]);
        wheel_b3_rwet[p_idx] = 0;
        wheel_b3_init[p_idx] = 1u;
    }
}

static void wheel_ul_block(track_t *t)
{
    uint32_t p_idx = drw_part(t);
    drw_trk_t *T = &drw_t[p_idx];
    const int16_t *p = t->p;
    uint32_t k, perc = (uint32_t)p[P_E4] % 7u, rot = (uint32_t)p[P_E7] % 3u;
    int32_t s = 0, lv[DRW_NP];
    uint32_t norm;

    wheel_ul_ensure_part(p_idx);
    for (k = 0; k < DRW_NP; k++) {
        lv[k] = (perc && k == DRW_NP - 1u) ? 0 : (int32_t)UL_OV_B3_LV_Q15[wheel_ul_level(p, k)];
        s += lv[k];
    }
    norm = (uint32_t)(2u * 39322u * 32768u) / (uint32_t)(s + 49152);
    if (perc == 1u || perc == 2u || perc == 5u || perc == 6u)
        norm = (norm * 23170u) >> 15;
    for (k = 0; k < DRW_NP; k++)
        T->g[k] = (int32_t)(((uint32_t)lv[k] * norm) >> 15);
    T->pk = perc ? (int32_t)(3u + ((perc - 1u) & 1u)) : DRW_NP;
    T->plev = (perc == 3u || perc == 4u) ? 12000 : 24000;
    T->pdec = perc >= 5u ? FE_WHEEL_PDEC_SLOW : FE_WHEEL_PDEC_FAST;
    T->clk = p[P_E5] * 180;
    if (p[P_E6]) {
        T->dg = 256 + p[P_E6] * 6;
        T->dcomp = (6 * 256 * 256) / (512 + T->dg);
    } else {
        T->dg = 0;
    }
    wheel_b3_rwet[p_idx] += ((rot ? 32767 : 0) - wheel_b3_rwet[p_idx]) >> (5 + FE_OCT);
    T->rwet = wheel_b3_rwet[p_idx];
}

static void wheel_ul_note_on(track_t *t, voice_t *v)
{
    uint32_t p_idx = drw_part(t);
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE, k, held = 0u;
    drw_vc_t *V = &drw_v[p_idx][vi];
    float clk_amp;

    for (k = 0; k < NVOICE; k++)
        if (&t->v[k] != v && t->v[k].active && t->v[k].gate && t->v[k].stage != 4u)
            held = 1u;
    if (!V->init) {
        for (k = 0; k < DRW_NP; k++)
            V->ph[k] = (k * 0x9E3779B9u) ^ (vi * 0x7F4A7C15u);
        V->nz = 0x13579BDF + (int32_t)vi;
        V->init = 1;
    }
    V->perc = held ? 0 : 32767;
    V->clk = 0;
    V->hp = 0;
    V->gate = 1;
    clk_amp = (float)clamp(t->p[P_E5], 0, 127) * (1.0f / 127.0f);
    ul_ov_b3_click_trig(&wheel_b3_click[p_idx][vi], clk_amp,
                        0xB307C11Cu ^ (vi * 0x9E3779B9u) ^ (v->age * 2654435761u));
}

static void wheel_ul_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t p_idx = drw_part(t);
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    const drw_trk_t *T = &drw_t[p_idx];
    drw_vc_t *V = &drw_v[p_idx][vi];
    ul_ov_b3_click_t *clk = &wheel_b3_click[p_idx][vi];
    int32_t acc[CTL], perc1;
    uint32_t i, k;
    float clk_scale;

    if (n > CTL)
        n = CTL;
    for (i = 0; i < n; i++)
        acc[i] = 0;
    perc1 = (int32_t)(((uint32_t)V->perc * T->pdec) >> 16);
    for (k = 0; k < DRW_NP; k++) {
        uint32_t x = m->inc, inc, ph = V->ph[k];
        int32_t g1 = T->g[k], g0 = V->gp[k];
        if ((int32_t)k == T->pk)
            g1 += mulq15(T->plev, perc1);
        while (x > DRW_FOLD_LIM[k])
            x >>= 1;
        inc = drw_ratio(k, x);
        V->gp[k] = g1;
        if (!g0 && !g1) {
            V->ph[k] = ph + inc * n;
            continue;
        }
        if (g0 == g1) {
            for (i = 0; i < n; i++) {
                ph += inc;
                acc[i] += (SINE[ph >> 22] * g1) >> 15;
            }
        } else {
            int32_t gq = g0 << 5, dg = g1 - g0;
            for (i = 0; i < n; i++) {
                ph += inc;
                gq += dg;
                acc[i] += (SINE[ph >> 22] * (gq >> 5)) >> 15;
            }
        }
        V->ph[k] = ph;
    }
    V->perc = perc1;

    if (V->gate && !v->gate) {
        V->gate = 0;
        clk_scale = (float)clamp(t->p[P_E5], 0, 127) * (0.5f / 127.0f);
        ul_ov_b3_click_trig(clk, clk_scale, 0xB307C11Cu ^ (vi * 0x7F4A7C15u));
    }
    if (clk->env > 1e-4f) {
        for (i = 0; i < n; i++) {
            float cy = ul_ov_b3_click_tick(clk, (float)FS);
            acc[i] += (int32_t)(cy * 24000.0f);
        }
    }
    if (T->dg) {
        int32_t dg = T->dg, dcomp = T->dcomp;
        for (i = 0; i < n; i++)
            acc[i] = (softclip((acc[i] * dg) >> 9) * dcomp) >> 8;
    }
    for (i = 0; i < n; i++)
        out[i] += shl(voice_amp(acc[i] >> 1, m, i), 1);
}

static uint32_t wheel_ul_post(track_t *t, int32_t *out, uint32_t n)
{
    uint32_t p_idx = drw_part(t), i;
    uint32_t rot = (uint32_t)t->p[P_E7] % 3u;
    uint32_t cv_mode = UL_B3_CV_OFF;
    float rwet_f;
    int any = 0;

    wheel_ul_ensure_part(p_idx);
    wheel_b3_sd[p_idx] = 0u;
    if (n == 0u || n > CTL)
        return 0u;

    if (t->p[P_FTYPE] == 1)
        cv_mode = UL_B3_CV_C2;
    else if (t->p[P_FTYPE] == 2)
        cv_mode = UL_B3_CV_C3;
    else if (t->p[P_CHOR] > 0)
        cv_mode = 1u + ((uint32_t)clamp(t->p[P_CHOR], 1, 127) * (UL_B3_CV_N - 2u)) / 127u;

    for (i = 0; i < n; i++) {
        if (out[i] != 0) {
            any = 1;
            break;
        }
    }
    if (!any && wheel_b3_rwet[p_idx] == 0)
        return 0u;

    rwet_f = (float)wheel_b3_rwet[p_idx] * (1.0f / 32768.0f);
    for (i = 0; i < n; i++) {
        float x = (float)out[i] * (1.0f / 32768.0f);
        float cv_out = ul_ov_b3_cv_tick(&wheel_b3_cv[p_idx], x, cv_mode, (float)FS);
        float ls_l = cv_out, ls_r = cv_out;
        ul_ov_b3_leslie_tick(&wheel_b3_leslie[p_idx], cv_out, rot, (float)FS, &ls_l, &ls_r);
        float mid = cv_out + rwet_f * (0.5f * (ls_l + ls_r) - cv_out);
        float side = rwet_f * (0.5f * (ls_l - ls_r));
        out[i] = (int32_t)(fm_flush(mid) * 32768.0f);
        wheel_b3_side[p_idx][i] = (int32_t)(fm_flush(side) * 32768.0f);
    }
    if (wheel_b3_rwet[p_idx] > 0)
        wheel_b3_sd[p_idx] = 1u;
    return 0u;
}

static const engine_t ENG_WHEEL_UL = {
    .name = "WHEEL",
    .page_title = {"BARS", "TONE"},
    .edit = {
        {"REG", F_ENUM, 0, UL_OV_B3_NPRESETS - 1, 0, N_UL_OV_B3_REG, 0},
        {"SUB", F_INT, -8, 8, 0, 0, 0},
        {"BODY", F_INT, -8, 8, 0, 0, 0},
        {"TOP", F_INT, -8, 8, 0, 0, 0},
        {"PERC", F_ENUM, 0, 6, 0, N_DRW_PERC, 0},
        {"CLICK", F_PCT, 0, 127, 40, 0, 0},
        {"DRV", F_PCT, 0, 127, 0, 0, 0},
        {"ROTR", F_ENUM, 0, 2, 1, N_DRW_ROTR, 0},
    },
    .presets = UL_OV_B3_PRESETS,
    .npresets = NELEM(UL_OV_B3_PRESETS),
    .note_on = wheel_ul_note_on,
    .render = wheel_ul_render,
    .knob = {P_E0, P_E4, P_E6, P_E7},
    .block = wheel_ul_block,
    .post = wheel_ul_post,
};

#endif /* UNLEASHED_UL_WHEEL_B3_C */
