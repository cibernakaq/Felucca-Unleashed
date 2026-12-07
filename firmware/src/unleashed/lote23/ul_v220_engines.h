/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Wave 4 / v2.20 Frontier Synthesis Engines Shared Header & 240x241 Visualizers:
 *   - #65 ENG_PULSAR  (ENGI_PULSAR  = 65u): Pulsar + IRCAM FOF + VOSIM + Stochastic Mask
 *   - #66 ENG_SCANNED (ENGI_SCANNED = 66u): Scanned Synthesis + 2D Passive Mass-Spring Membrane
 *   - #67 ENG_NEURAL  (ENGI_NEURAL  = 67u): Real-Time RTNeural DDSP Resonator + Hexagon NPU Hook
 *
 * Included both by eng_*.c / ul_neural_ddsp.cc (DSP & hook layer) and by ui_graph.c
 * (once T_SURF & cv_* canvas primitives are defined, enabling the 240x241 vector UI).
 */
#ifndef UNLEASHED_UL_V220_ENGINES_H
#define UNLEASHED_UL_V220_ENGINES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef ENGI_PULSAR
#define ENGI_PULSAR  65u
#endif
#ifndef ENGI_SCANNED
#define ENGI_SCANNED 66u
#endif
#ifndef ENGI_NEURAL
#define ENGI_NEURAL  67u
#endif

#define N_PULSAR_PRESETS  24u
#define N_SCANNED_PRESETS 24u
#define N_NEURAL_PRESETS  28u

/* ---- #65 ENG_PULSAR Modes ---- */
enum {
    PLS_PULSAR = 0,
    PLS_FOF,
    PLS_VOSIM,
    PLS_STOCH_MASK,
    PLS_GLISS,
    PLS_DUAL_FORM,
    PLS_MODE_N
};

static const char *const N_PULSAR_MODE[PLS_MODE_N] = {
    "PULSAR", "FOF", "VOSIM", "STOCH", "GLISS", "DUAL-F"
};

/* ---- #66 ENG_SCANNED Topologies ---- */
enum {
    SCN_RING = 0,
    SCN_TORUS,
    SCN_MEMB2D,
    SCN_PINNED,
    SCN_TOPO_N
};

static const char *const N_SCANNED_TOPO[SCN_TOPO_N] = {
    "RING", "TORUS", "MEMB-2D", "PINNED"
};

/* ---- #67 ENG_NEURAL Timbre Models ---- */
enum {
    NRL_CELLO = 0,
    NRL_BRASS,
    NRL_MARIMBA,
    NRL_MOOG,
    NRL_REED,
    NRL_TABLA,
    NRL_FM_MORPH,
    NRL_BIOMECH,
    NRL_NEUR_WT,
    NRL_DDSP_PERC,
    NRL_MODEL_N
};

static const char *const N_NEURAL_MODEL[NRL_MODEL_N] = {
    "CELLO BOW", "NEUR BRS", "MARIMBA", "WARM MOOG",
    "VOCL REED", "TABLA SKN", "FM MORPH", "BIOMECH",
    "NEUR-WT", "DDSP-PERC"
};

/* ---- RTNeural DDSP & Hexagon NPU C/C++ Hook Bridge ---- */
#define UL_NEURAL_HARM_N    16u
#define UL_NEURAL_CURVE_N   33u
#define UL_NEURAL_CTRL_N    6u
#define UL_NEURAL_LATENT_N  4u
#define UL_NEURAL_WT_CTRL_N 32u
#define UL_NEURAL_WT_SIZE   256u

typedef struct {
    void (*ddsp_step)(uint32_t model_id, const float *in_ctrl6, float x_audio,
                      float *out_harm16, float *out_noise_amt, float *out_wave_sample);
    void (*set_hex_latent)(uint32_t part, const float *latent4, uint32_t active);
    void (*get_hex_latent)(uint32_t part, float *out_latent4, uint32_t *out_active);
    void (*eval_curve)(uint32_t model_id, float morph, float drive,
                       const float *latent4, float *out_curve33);
    /* Appended at tail for 100% ABI compatibility with existing hook structs */
    void (*set_wt32)(uint32_t part, const float *wt32, uint32_t active);
    void (*get_wt32)(uint32_t part, float *out32, uint32_t *out_active);
    void (*get_wt256)(uint32_t part, float *out256, uint32_t *out_active);
} ul_v220_neural_hooks_t;

void ul_neural_ddsp_step(uint32_t model_id, const float *in_ctrl6, float x_audio,
                         float *out_harm16, float *out_noise_amt, float *out_wave_sample);
void ul_neural_set_hexagon_latent(uint32_t part, const float *latent4, uint32_t active);
void ul_neural_get_hexagon_latent(uint32_t part, float *out_latent4, uint32_t *out_active);
void ul_neural_eval_curve(uint32_t model_id, float morph, float drive,
                          const float *latent4, float *out_curve33);
void ul_neural_set_wt32(uint32_t part, const float *wt32, uint32_t active);
void ul_neural_get_wt32(uint32_t part, float *out32, uint32_t *out_active);
void ul_neural_get_wt256(uint32_t part, float *out256, uint32_t *out_active);
void mi_v220_bind_neural(ul_v220_neural_hooks_t *h);

#ifdef __cplusplus
}
#endif

/* ---- Host Firmware / Engine Shared Telemetry & Hooks (requires core.h) ---- */
#ifdef NPART

static ul_v220_neural_hooks_t ul_v220_neural_hooks;

/* C-side Hexagon NPU latent fallback storage (synchronized if C++ backend absent) */
typedef struct {
    float   latent[UL_NEURAL_LATENT_N];
    uint8_t active;
} ul_v220_hex_slot_t;

static ul_v220_hex_slot_t ul_v220_hex_fallback[NPART] __attribute__((section(".pool")));

static inline void ul_v220_set_hexagon_latent(uint32_t part, const float *latent4, uint32_t active)
{
    uint32_t p = part % NPART;
    uint32_t k;
    if (latent4) {
        for (k = 0u; k < UL_NEURAL_LATENT_N; k++) {
            float v = latent4[k];
            if (!(v >= -2.0f && v <= 2.0f)) v = 0.0f;
            ul_v220_hex_fallback[p].latent[k] = v;
        }
    }
    ul_v220_hex_fallback[p].active = active ? 1u : 0u;
    if (ul_v220_neural_hooks.set_hex_latent)
        ul_v220_neural_hooks.set_hex_latent(p, ul_v220_hex_fallback[p].latent, active);
}

static inline void ul_v220_get_hexagon_latent(uint32_t part, float *out_latent4, uint32_t *out_active)
{
    uint32_t p = part % NPART;
    uint32_t k;
    if (ul_v220_neural_hooks.get_hex_latent) {
        ul_v220_neural_hooks.get_hex_latent(p, out_latent4, out_active);
        return;
    }
    if (out_latent4) {
        for (k = 0u; k < UL_NEURAL_LATENT_N; k++)
            out_latent4[k] = ul_v220_hex_fallback[p].latent[k];
    }
    if (out_active)
        *out_active = ul_v220_hex_fallback[p].active;
}

/* C-side Neural-INR 32-to-256 Catmull-Rom Wavetable fallback storage */
typedef struct {
    float   wt32[UL_NEURAL_WT_CTRL_N];
    float   frame256[UL_NEURAL_WT_SIZE];
    uint8_t active;
} ul_v220_wt_slot_t;

static ul_v220_wt_slot_t ul_v220_wt_fallback[NPART] __attribute__((section(".pool")));

static inline void ul_v220_expand_wt32_to_256(const float *wt32, float *out256)
{
    uint32_t i;
    float c[UL_NEURAL_WT_CTRL_N];
    float mean = 0.0f;
    float peak = 0.0f;
    if (!wt32 || !out256)
        return;
    for (i = 0u; i < UL_NEURAL_WT_CTRL_N; i++) {
        float v = wt32[i];
        if (!(v >= -4.0f && v <= 4.0f))
            v = 0.0f;
        c[i] = v;
    }
    for (i = 0u; i < UL_NEURAL_WT_SIZE; i++) {
        float pos = (float)i * ((float)UL_NEURAL_WT_CTRL_N / (float)UL_NEURAL_WT_SIZE);
        uint32_t i1 = ((uint32_t)pos) & (UL_NEURAL_WT_CTRL_N - 1u);
        float t = pos - (float)((uint32_t)pos);
        float y0 = c[(i1 + UL_NEURAL_WT_CTRL_N - 1u) & (UL_NEURAL_WT_CTRL_N - 1u)];
        float y1 = c[i1];
        float y2 = c[(i1 + 1u) & (UL_NEURAL_WT_CTRL_N - 1u)];
        float y3 = c[(i1 + 2u) & (UL_NEURAL_WT_CTRL_N - 1u)];
        float t2 = t * t;
        float t3 = t2 * t;
        float v = 0.5f * ((2.0f * y1) + (-y0 + y2) * t +
                          (2.0f * y0 - 5.0f * y1 + 4.0f * y2 - y3) * t2 +
                          (-y0 + 3.0f * y1 - 3.0f * y2 + y3) * t3);
        out256[i] = v;
        mean += v;
    }
    mean *= (1.0f / (float)UL_NEURAL_WT_SIZE);
    for (i = 0u; i < UL_NEURAL_WT_SIZE; i++) {
        float v = out256[i] - mean;
        float av = v < 0.0f ? -v : v;
        out256[i] = v;
        if (av > peak)
            peak = av;
    }
    if (peak > 1e-4f) {
        float inv = 1.0f / peak;
        for (i = 0u; i < UL_NEURAL_WT_SIZE; i++)
            out256[i] *= inv;
    }
}

static inline void ul_v220_set_wt32(uint32_t part, const float *wt32, uint32_t active)
{
    uint32_t p = part % NPART;
    uint32_t k;
    if (wt32) {
        for (k = 0u; k < UL_NEURAL_WT_CTRL_N; k++) {
            float v = wt32[k];
            if (!(v >= -4.0f && v <= 4.0f)) v = 0.0f;
            ul_v220_wt_fallback[p].wt32[k] = v;
        }
        ul_v220_expand_wt32_to_256(ul_v220_wt_fallback[p].wt32, ul_v220_wt_fallback[p].frame256);
    }
    ul_v220_wt_fallback[p].active = active ? 1u : 0u;
    if (ul_v220_neural_hooks.set_wt32)
        ul_v220_neural_hooks.set_wt32(p, wt32 ? ul_v220_wt_fallback[p].wt32 : 0, active);
}

static inline void ul_v220_get_wt32(uint32_t part, float *out32, uint32_t *out_active)
{
    uint32_t p = part % NPART;
    uint32_t k;
    if (ul_v220_neural_hooks.get_wt32) {
        ul_v220_neural_hooks.get_wt32(p, out32, out_active);
        return;
    }
    if (out32) {
        for (k = 0u; k < UL_NEURAL_WT_CTRL_N; k++)
            out32[k] = ul_v220_wt_fallback[p].wt32[k];
    }
    if (out_active)
        *out_active = ul_v220_wt_fallback[p].active;
}

static inline void ul_v220_get_wt256(uint32_t part, float *out256, uint32_t *out_active)
{
    uint32_t p = part % NPART;
    uint32_t k;
    if (ul_v220_neural_hooks.get_wt256) {
        ul_v220_neural_hooks.get_wt256(p, out256, out_active);
        return;
    }
    if (out256) {
        for (k = 0u; k < UL_NEURAL_WT_SIZE; k++)
            out256[k] = ul_v220_wt_fallback[p].frame256[k];
    }
    if (out_active)
        *out_active = ul_v220_wt_fallback[p].active;
}

typedef struct {
    float    wave[64];
    float    spec[8];
    float    duty01;
    float    formant_ratio;
    float    drive01;
    uint32_t mask_hist;
    uint8_t  mode;
    uint8_t  active;
} ul_pulsar_vis_t;

typedef struct {
    float    node_pos[64];
    float    scan_phase01;
    float    scan_phase_r01;
    float    energy;
    uint8_t  topo;
    uint8_t  touch_req;
    uint8_t  touch_node;
    uint8_t  touch_amp;
    uint8_t  active;
} ul_scanned_vis_t;

typedef struct {
    float   harm[UL_NEURAL_HARM_N];
    float   curve[UL_NEURAL_CURVE_N];
    float   noise_mix;
    float   latent[UL_NEURAL_LATENT_N];
    float   drive01;
    uint8_t model;
    uint8_t npu_active;
    uint8_t active;
} ul_neural_vis_t;

static ul_pulsar_vis_t  ul_pulsar_vis[NPART]  __attribute__((section(".pool")));
static ul_scanned_vis_t ul_scanned_vis[NPART] __attribute__((section(".pool")));
static ul_neural_vis_t  ul_neural_vis[NPART]  __attribute__((section(".pool")));

#endif /* NPART */

#endif /* UNLEASHED_UL_V220_ENGINES_H */

/* ============================================================================
 * 240x241 AA Vector Visualizers & Touch Hooks (enabled inside ui_graph.c)
 * ============================================================================ */
#if defined(T_SURF) && !defined(UNLEASHED_UL_V220_ENGINES_UI_H)
#define UNLEASHED_UL_V220_ENGINES_UI_H

static void ul_v220_disc(int32_t cx, int32_t cy, int32_t r, uint16_t fill, uint16_t under)
{
    int32_t dy;
    if (r <= 0) {
        cv_pset(cx, cy, fill);
        return;
    }
    if (r <= 6) {
        cv_rrect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, -r, fill, under);
        return;
    }
    for (dy = -r; dy <= r; dy++) {
        int32_t dx = (int32_t)fm_sqrtf((float)(r * r - dy * dy) + 0.25f);
        cv_rect(cx - dx, cy + dy, 2 * dx + 1, 1, fill);
    }
}

static void ul_v220_ring(int32_t cx, int32_t cy, int32_t r, uint16_t col)
{
    int32_t x = r, y = 0, err = 1 - r;
    if (r <= 0) {
        cv_pset(cx, cy, col);
        return;
    }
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

/* ----------------------------------------------------------------------------
 * #65 ENG_PULSAR Visuals (240x241 Left & Right)
 * ---------------------------------------------------------------------------- */
static void ul_pulsar_draw_left(const track_t *t, uint16_t c, int32_t h)
{
    uint32_t ti = trk_index(t) % NTRK;
    const ul_pulsar_vis_t *pv = &ul_pulsar_vis[ti % NPART];
    uint32_t mode = (uint32_t)clamp(t->p[P_E0], 0, PLS_MODE_N - 1);
    float duty = pv->active ? pv->duty01 : (0.06f + 0.94f * ((float)clamp(t->p[P_E1], 0, 127) / 127.0f));
    float frm = pv->active ? pv->formant_ratio : (0.5f + 15.5f * ((float)clamp(t->p[P_E2], 0, 127) / 127.0f));
    float shp01 = (float)clamp(t->p[P_E3], 0, 127) / 127.0f;
    int32_t box_x = 10, box_y = 24, box_w = 220;
    int32_t box_h = h > 90 ? (h - 68) : 44;
    int32_t mid_y = box_y + box_h / 2 + 4;
    int32_t amp_h = (box_h - 24) / 2;
    int32_t duty_px = clamp((int32_t)(duty * (float)(box_w - 8)), 6, box_w - 8);
    int32_t px = box_x + 4, py = mid_y;
    uint32_t i;
    char hdr[32];

    cv_text_on(12, 5, &AF_S, "PULSAR TRAIN", T_THEME, T_SURF);
    cv_text_r(228, 5, &AF_S, N_PULSAR_MODE[mode], T_ACCENT, T_SURF);
    cv_rect(10, 19, 220, 1, T_RAISE);

    cv_rrect(box_x, box_y, box_w, box_h, 4, T_BG, T_SURF);
    /* Duty gate bar along top of period frame */
    cv_rrect(box_x + 4, box_y + 4, box_w - 8, 7, 2, T_RAISE, T_BG);
    cv_rrect(box_x + 4, box_y + 4, duty_px, 7, 2, c, T_RAISE);
    cv_rect(box_x + 4 + duty_px, box_y + 12, 1, box_h - 16, ux_mix(T_BG, T_ACCENT, 45));
    cv_rect(box_x + 4, mid_y, box_w - 8, 1, T_RAISE);

    for (i = 0u; i < 64u; i++) {
        int32_t x = box_x + 4 + (int32_t)i * (box_w - 9) / 63;
        float y_val;
        if (pv->active) {
            y_val = fm_clampf(pv->wave[i], -1.0f, 1.0f);
        } else {
            float p = (float)i * (1.0f / 63.0f);
            if (p < duty) {
                float u = p / duty;
                float win = 0.5f - 0.5f * fm_cosf(FM_TWO_PI * u);
                if (shp01 > 0.5f)
                    win = win * (1.0f - (shp01 - 0.5f) * 0.7f) + fm_expf(-4.0f * u) * fm_sin_turns(u * 0.5f) * ((shp01 - 0.5f) * 1.4f);
                y_val = fm_sin_turns(u * frm) * win;
            } else {
                y_val = 0.0f;
            }
        }
        int32_t y = clamp(mid_y - (int32_t)(y_val * (float)amp_h), box_y + 14, box_y + box_h - 5);
        if (i > 0u)
            cv_line_t(px, py, x, y, T_ACCENT, 2);
        px = x;
        py = y;
    }

    /* Mask trigger dots row */
    if (h >= 120) {
        int32_t dy = box_y + box_h + 6;
        uint32_t mhist = pv->active ? pv->mask_hist : 0xFFFFu;
        cv_rrect(10, dy, 220, 22, 3, T_BG, T_SURF);
        cv_text_on(16, dy + 5, &AF_S, "MASK", T_MID, T_BG);
        for (i = 0u; i < 16u; i++) {
            int hit = (int)((mhist >> (15u - i)) & 1u);
            int32_t dx = 58 + (int32_t)i * 10 + 4;
            ul_v220_disc(dx, dy + 11, hit ? 3 : 2, hit ? T_ACCENT : T_DIM, T_BG);
        }
    }

    str_cpy(hdr, "DTY:", sizeof hdr);
    fmt_int(hdr + 4, (int32_t)(duty * 100.0f + 0.5f));
    str_cpy(hdr + str_len(hdr), "%  FRM:", sizeof hdr - str_len(hdr));
    fmt_int(hdr + str_len(hdr), (int32_t)(frm * 10.0f + 0.5f));
    cv_text_on(12, h - 16, &AF_S, hdr, T_MID, T_SURF);
    cv_text_r(228, h - 16, &AF_S, pv->active ? "LIVE" : "IDLE", pv->active ? T_OK : T_DIM, T_SURF);
}

static void ul_pulsar_draw_right(const track_t *t, uint16_t c, int32_t h)
{
    uint32_t ti = trk_index(t) % NTRK;
    const ul_pulsar_vis_t *pv = &ul_pulsar_vis[ti % NPART];
    uint32_t mode = (uint32_t)clamp(t->p[P_E0], 0, PLS_MODE_N - 1);
    float frm01 = (float)clamp(t->p[P_E2], 0, 127) / 127.0f;
    float drv01 = (float)clamp(t->p[P_E7], 0, 127) / 127.0f;
    int32_t sy = 24, sh = h > 160 ? 96 : 64;
    uint32_t i;
    char b[24];

    cv_text_on(12, 5, &AF_S, "FORMANT SPECTRUM", T_THEME, T_SURF);
    cv_text_r(228, 5, &AF_S, N_PULSAR_MODE[mode], c, T_SURF);
    cv_rect(10, 19, 220, 1, T_RAISE);

    cv_rrect(10, sy, 220, sh, 4, T_BG, T_SURF);
    cv_rect(16, sy + sh - 10, 208, 1, T_RAISE);
    for (i = 0u; i < 8u; i++) {
        float lvl;
        if (pv->active) {
            lvl = fm_clampf(pv->spec[i], 0.04f, 1.0f);
        } else {
            float center = 1.0f + frm01 * 6.2f;
            float d = (float)i - center;
            lvl = fm_expf(-0.35f * d * d) * 0.85f + 0.10f / (float)(i + 1u);
        }
        int32_t bh = clamp((int32_t)(lvl * (float)(sh - 22)), 4, sh - 22);
        int32_t bx = 20 + (int32_t)i * 25;
        uint16_t bc = (lvl > 0.68f) ? T_ACCENT : c;
        cv_rrect(bx, sy + sh - 11 - bh, 18, bh, 2, bc, T_BG);
    }

    if (h >= 160) {
        static const char *const LBL[4] = {"DUTY", "MASK", "JITT", "DRIV"};
        static const uint8_t PID[4] = {P_E1, P_E4, P_E5, P_E7};
        int32_t y0 = sy + sh + 8;
        for (i = 0u; i < 4u; i++) {
            int32_t ry = y0 + (int32_t)i * 24;
            int32_t val = clamp((int32_t)t->p[PID[i]], 0, 127);
            int32_t bw = clamp((val * 124) / 127, 2, 124);
            if (ry + 20 > h - 4) break;
            cv_rrect(10, ry, 220, 20, 3, T_BG, T_SURF);
            cv_text_on(16, ry + 4, &AF_S, LBL[i], T_MID, T_BG);
            cv_rrect(56, ry + 6, 128, 8, 2, T_RAISE, T_BG);
            cv_rrect(58, ry + 7, bw, 6, 1, (i == 3u && drv01 > 0.6f) ? T_ACCENT : c, T_RAISE);
            fmt_int(b, (val * 100) / 127);
            str_cpy(b + str_len(b), "%", 2);
            cv_text_r(224, ry + 4, &AF_S, b, T_TEXT, T_BG);
        }
    }
}

/* ----------------------------------------------------------------------------
 * #66 ENG_SCANNED Visuals & Touch-to-Pluck Hook (240x241 Left & Right)
 * ---------------------------------------------------------------------------- */
static void ul_scanned_draw_left(const track_t *t, uint16_t c, int32_t h)
{
    uint32_t ti = trk_index(t) % NTRK;
    const ul_scanned_vis_t *sv = &ul_scanned_vis[ti % NPART];
    uint32_t topo = (uint32_t)clamp(t->p[P_E0], 0, SCN_TOPO_N - 1);
    int32_t px0 = 10, py0 = 24, pw = 220;
    int32_t ph = h > 68 ? (h - 46) : 50;
    int32_t cx = px0 + pw / 2, cy = py0 + ph / 2;
    uint32_t i;
    char b[24];

    cv_text_on(12, 5, &AF_S, "SCANNED MEMBRANE", T_THEME, T_SURF);
    cv_text_r(228, 5, &AF_S, N_SCANNED_TOPO[topo], T_ACCENT, T_SURF);
    cv_rect(10, 19, 220, 1, T_RAISE);
    cv_rrect(px0, py0, pw, ph, 4, T_BG, T_SURF);

    if (topo == SCN_TORUS || topo == SCN_MEMB2D) {
        /* 8x8 perspective-deformed 2D membrane mesh */
        int32_t gx[64], gy[64];
        int32_t r, col_i;
        float sx = (float)(pw - 44) / 7.0f;
        float sy_step = (float)(ph - 44) / 7.0f;
        for (r = 0; r < 8; r++) {
            for (col_i = 0; col_i < 8; col_i++) {
                uint32_t idx = (uint32_t)(r * 8 + col_i);
                float d = sv->active ? fm_clampf(sv->node_pos[idx], -1.0f, 1.0f)
                                     : 0.25f * fm_sin_turns((float)col_i * 0.18f) * fm_sin_turns((float)r * 0.18f);
                float tilt = ((float)r - 3.5f) * 3.0f;
                gx[idx] = clamp(px0 + 22 + (int32_t)((float)col_i * sx + tilt), px0 + 4, px0 + pw - 5);
                gy[idx] = clamp(py0 + 24 + (int32_t)((float)r * sy_step - d * 18.0f), py0 + 4, py0 + ph - 5);
            }
        }
        for (r = 0; r < 8; r++) {
            for (col_i = 0; col_i < 8; col_i++) {
                uint32_t idx = (uint32_t)(r * 8 + col_i);
                if (col_i < 7)
                    cv_line(gx[idx], gy[idx], gx[idx + 1u], gy[idx + 1u], ux_mix(T_BG, c, 65));
                if (r < 7)
                    cv_line(gx[idx], gy[idx], gx[idx + 8u], gy[idx + 8u], ux_mix(T_BG, T_THEME, 55));
                ul_v220_disc(gx[idx], gy[idx], 1, T_TEXT, T_BG);
            }
        }
        /* Scanner cursor dot on 8x8 path */
        {
            uint32_t sn = (uint32_t)(sv->scan_phase01 * 64.0f) & 63u;
            ul_v220_ring(gx[sn], gy[sn], 6, T_ACCENT);
            ul_v220_disc(gx[sn], gy[sn], 3, T_ACCENT, T_BG);
        }
    } else {
        /* 64-node closed circular / pinned ring */
        int32_t base_r = (ph < pw ? ph : pw) * 34 / 100;
        int32_t px_a[64], py_a[64];
        ul_v220_ring(cx, cy, base_r, T_RAISE);
        for (i = 0u; i < 64u; i++) {
            float th = (float)i * (1.0f / 64.0f);
            float cs = fm_cosf(th * FM_TWO_PI);
            float sn = fm_sin_turns(th);
            float disp = sv->active ? fm_clampf(sv->node_pos[i], -1.0f, 1.0f)
                                    : 0.22f * fm_sin_turns(th * 3.0f);
            float rr = (float)base_r + disp * (float)(base_r * 38 / 100);
            if (rr < 8.0f) rr = 8.0f;
            px_a[i] = clamp(cx + (int32_t)(cs * rr), px0 + 4, px0 + pw - 5);
            py_a[i] = clamp(cy + (int32_t)(sn * rr), py0 + 4, py0 + ph - 5);
        }
        for (i = 0u; i < 64u; i++) {
            uint32_t nxt = (i + 1u) & 63u;
            if (topo == SCN_PINNED && i == 63u) continue;
            cv_line_t(px_a[i], py_a[i], px_a[nxt], py_a[nxt], c, 2);
        }
        {
            uint32_t s0 = (uint32_t)(sv->scan_phase01 * 64.0f) & 63u;
            uint32_t s1 = (uint32_t)(sv->scan_phase_r01 * 64.0f) & 63u;
            ul_v220_ring(px_a[s0], py_a[s0], 6, T_ACCENT);
            ul_v220_disc(px_a[s0], py_a[s0], 3, T_ACCENT, T_BG);
            if (t->p[P_E6] > 6)
                ul_v220_disc(px_a[s1], py_a[s1], 2, T_THEME, T_BG);
        }
    }

    str_cpy(b, "ENG:", sizeof b);
    fmt_int(b + 4, clamp((int32_t)(sv->energy * 100.0f), 0, 100));
    str_cpy(b + str_len(b), "%", 2);
    cv_text_on(12, h - 16, &AF_S, "TOUCH TO PLUCK", T_MID, T_SURF);
    cv_text_r(228, h - 16, &AF_S, b, sv->active ? T_ACCENT : T_DIM, T_SURF);
}

static void ul_scanned_draw_right(const track_t *t, uint16_t c, int32_t h)
{
    uint32_t ti = trk_index(t) % NTRK;
    const ul_scanned_vis_t *sv = &ul_scanned_vis[ti % NPART];
    int32_t wy = 24, wh = h > 160 ? 86 : 56;
    int32_t mid_y = wy + wh / 2;
    int32_t amp_h = (wh - 12) / 2;
    int32_t px = 14, py = mid_y;
    uint32_t i;
    char b[24];

    cv_text_on(12, 5, &AF_S, "64-MASS SCANNER", T_THEME, T_SURF);
    cv_text_r(228, 5, &AF_S, N_SCANNED_TOPO[clamp(t->p[P_E0], 0, SCN_TOPO_N - 1)], c, T_SURF);
    cv_rect(10, 19, 220, 1, T_RAISE);

    cv_rrect(10, wy, 220, wh, 4, T_BG, T_SURF);
    cv_rect(14, mid_y, 212, 1, T_RAISE);
    for (i = 0u; i < 64u; i++) {
        int32_t x = 14 + (int32_t)i * 211 / 63;
        float d = sv->active ? fm_clampf(sv->node_pos[i], -1.0f, 1.0f) : 0.25f * fm_sin_turns((float)i / 32.0f);
        int32_t y = clamp(mid_y - (int32_t)(d * (float)amp_h), wy + 4, wy + wh - 5);
        if (i > 0u) cv_line_t(px, py, x, y, T_ACCENT, 2);
        px = x; py = y;
    }

    if (h >= 160) {
        static const char *const LBL[4] = {"STIF", "DAMP", "EXCT", "BODY"};
        static const uint8_t PID[4] = {P_E1, P_E2, P_E3, P_E7};
        int32_t y0 = wy + wh + 8;
        for (i = 0u; i < 4u; i++) {
            int32_t ry = y0 + (int32_t)i * 24;
            int32_t val = clamp((int32_t)t->p[PID[i]], 0, 127);
            int32_t bw = clamp((val * 124) / 127, 2, 124);
            if (ry + 20 > h - 4) break;
            cv_rrect(10, ry, 220, 20, 3, T_BG, T_SURF);
            cv_text_on(16, ry + 4, &AF_S, LBL[i], T_MID, T_BG);
            cv_rrect(56, ry + 6, 128, 8, 2, T_RAISE, T_BG);
            cv_rrect(58, ry + 7, bw, 6, 1, c, T_RAISE);
            fmt_int(b, (val * 100) / 127);
            str_cpy(b + str_len(b), "%", 2);
            cv_text_r(224, ry + 4, &AF_S, b, T_TEXT, T_BG);
        }
    }
}

static int ul_scanned_touch(int32_t kind, int32_t rx, int32_t ry, int32_t gw, int32_t gh)
{
    uint32_t ti = song.sel % NTRK;
    const track_t *t = &trk[ti];
    int32_t px0 = 10, py0 = 24, pw = 220;
    int32_t ph = gh > 68 ? (gh - 46) : 50;
    uint32_t topo = (uint32_t)clamp(t->p[P_E0], 0, SCN_TOPO_N - 1);
    (void)gw;

    if (kind != UL_TOUCH_DOWN && kind != UL_TOUCH_MOVE)
        return 0;
    if (rx < px0 || rx >= px0 + pw || ry < py0 || ry >= py0 + ph)
        return 0;

    uint8_t node = 0u;
    if (topo == SCN_TORUS || topo == SCN_MEMB2D) {
        int32_t col_i = clamp(((rx - px0) * 8) / pw, 0, 7);
        int32_t row_i = clamp(((ry - py0) * 8) / ph, 0, 7);
        node = (uint8_t)(row_i * 8 + col_i);
    } else {
        float dx = (float)(rx - (px0 + pw / 2));
        float dy = (float)(ry - (py0 + ph / 2));
        /* Fast quadrant atan2 approximation in [0, 1) turns */
        float ax = dx < 0.0f ? -dx : dx;
        float ay = dy < 0.0f ? -dy : dy;
        float mx = ax > ay ? ax : ay;
        float mn = ax < ay ? ax : ay;
        float ang = (mx > 1e-4f) ? (mn / mx) * 0.125f : 0.0f;
        if (ay > ax) ang = 0.25f - ang;
        if (dx < 0.0f) ang = 0.5f - ang;
        if (dy < 0.0f) ang = 1.0f - ang;
        node = (uint8_t)((uint32_t)(ang * 64.0f) & 63u);
    }

    ul_scanned_vis[ti % NPART].touch_node = node;
    ul_scanned_vis[ti % NPART].touch_amp = (kind == UL_TOUCH_DOWN) ? 115u : 68u;
    ul_scanned_vis[ti % NPART].touch_req = 1u;
    ui.force = 1;
    return 1;
}

/* ----------------------------------------------------------------------------
 * #67 ENG_NEURAL Visuals (240x241 Left & Right)
 * ---------------------------------------------------------------------------- */
static void ul_neural_draw_left(const track_t *t, uint16_t c, int32_t h)
{
    uint32_t ti = trk_index(t) % NTRK;
    const ul_neural_vis_t *nv = &ul_neural_vis[ti % NPART];
    uint32_t model = (uint32_t)clamp(t->p[P_E0], 0, NRL_MODEL_N - 1);
    float morph01 = (float)clamp(t->p[P_E1], 0, 127) / 127.0f;
    float bright01 = (float)clamp(t->p[P_E4], 0, 127) / 127.0f;
    int32_t hy = 24, hh = h > 100 ? (h - 70) : 44;
    uint32_t i;
    char b[28];

    cv_text_on(12, 5, &AF_S, "DDSP HARMONICS", T_THEME, T_SURF);
    cv_text_r(228, 5, &AF_S, N_NEURAL_MODEL[model], T_ACCENT, T_SURF);
    cv_rect(10, 19, 220, 1, T_RAISE);

    cv_rrect(10, hy, 220, hh, 4, T_BG, T_SURF);
    cv_rect(16, hy + hh - 8, 208, 1, T_RAISE);
    for (i = 0u; i < 16u; i++) {
        float mag;
        if (nv->active) {
            mag = fm_clampf(nv->harm[i], 0.02f, 1.0f);
        } else {
            float decay = fm_expf(-0.22f * (1.25f - bright01) * (float)i);
            float mod = 0.5f + 0.5f * fm_sin_turns((float)i * (0.14f + 0.18f * morph01));
            mag = fm_clampf(decay * (0.55f + 0.45f * mod), 0.04f, 1.0f);
        }
        int32_t bh = clamp((int32_t)(mag * (float)(hh - 20)), 3, hh - 20);
        int32_t bx = 18 + (int32_t)i * 13;
        cv_rrect(bx, hy + hh - 9 - bh, 9, bh, 1, (i == 0u || mag > 0.72f) ? T_ACCENT : c, T_BG);
    }

    if (h >= 120) {
        int32_t by = hy + hh + 6;
        uint32_t hex_act = 0u;
        float hex_l[4] = {0};
        ul_v220_get_hexagon_latent(ti % NPART, hex_l, &hex_act);
        int is_hex = (nv->npu_active || hex_act);
        cv_rrect(10, by, 220, 22, 3, T_BG, T_SURF);
        cv_rrect(14, by + 3, 128, 16, 2, is_hex ? T_ACCENT : T_RAISE, T_BG);
        cv_text_in(14, by + 5, 128, &AF_S,
                   ul_v220_neural_hooks.ddsp_step ? "RTNeural / HEXAGON" : "DDSP-C / HEXAGON",
                   is_hex ? T_INK : T_TEXT, is_hex ? T_ACCENT : T_RAISE);
        str_cpy(b, is_hex ? "NPU ON" : "LOCAL", sizeof b);
        cv_text_r(224, by + 5, &AF_S, b, is_hex ? T_OK : T_MID, T_BG);
    }

    str_cpy(b, "NOISE:", sizeof b);
    fmt_int(b + 6, (int32_t)((nv->active ? nv->noise_mix : (float)t->p[P_E3] / 127.0f) * 100.0f));
    str_cpy(b + str_len(b), "%", 2);
    cv_text_on(12, h - 16, &AF_S, b, T_MID, T_SURF);
    cv_text_r(228, h - 16, &AF_S, nv->active ? "ACTIVE" : "READY", nv->active ? T_OK : T_DIM, T_SURF);
}

static void ul_neural_draw_right(const track_t *t, uint16_t c, int32_t h)
{
    uint32_t ti = trk_index(t) % NTRK;
    const ul_neural_vis_t *nv = &ul_neural_vis[ti % NPART];
    float drv01 = (float)clamp(t->p[P_E5], 0, 127) / 127.0f;
    float morph01 = (float)clamp(t->p[P_E1], 0, 127) / 127.0f;
    int32_t cy0 = 24, ch = h > 160 ? 104 : 64;
    int32_t mid_y = cy0 + ch / 2;
    int32_t mid_x = 120;
    int32_t amp_y = (ch - 14) / 2;
    int32_t px = 16, py = mid_y;
    uint32_t i;

    cv_text_on(12, 5, &AF_S, "NEURAL WAVESHAPER", T_THEME, T_SURF);
    cv_text_r(228, 5, &AF_S, ul_v220_neural_hooks.ddsp_step ? "RTNeural" : "C-MLP", T_ACCENT, T_SURF);
    cv_rect(10, 19, 220, 1, T_RAISE);

    cv_rrect(10, cy0, 220, ch, 4, T_BG, T_SURF);
    cv_rect(16, mid_y, 208, 1, T_RAISE);
    cv_rect(mid_x, cy0 + 6, 1, ch - 12, T_RAISE);
    for (i = 0u; i < UL_NEURAL_CURVE_N; i++) {
        float x_in = -1.0f + 2.0f * (float)i / (float)(UL_NEURAL_CURVE_N - 1u);
        float y_out;
        if (nv->active) {
            y_out = fm_clampf(nv->curve[i], -1.0f, 1.0f);
        } else {
            float g = 1.0f + 3.2f * drv01;
            y_out = fm_tanhf(x_in * g + 0.25f * morph01 * fm_sin_pi(x_in * FM_PI));
        }
        int32_t x = 16 + (int32_t)i * 207 / (int32_t)(UL_NEURAL_CURVE_N - 1u);
        int32_t y = clamp(mid_y - (int32_t)(y_out * (float)amp_y), cy0 + 5, cy0 + ch - 6);
        if (i > 0u) cv_line_t(px, py, x, y, T_ACCENT, 2);
        px = x; py = y;
    }

    if (h >= 160) {
        static const char *const LL[4] = {"L0", "L1", "L2", "L3"};
        int32_t ly0 = cy0 + ch + 10;
        cv_text_on(12, ly0, &AF_S, "LATENT MORPH VECTOR", T_MID, T_SURF);
        for (i = 0u; i < 4u; i++) {
            int32_t ry = ly0 + 16 + (int32_t)i * 18;
            float lv = nv->active ? fm_clampf(nv->latent[i], -1.0f, 1.0f)
                                  : ((float)t->p[P_E1 + i] / 63.5f - 1.0f);
            int32_t px_b = 128 + (int32_t)(lv * 88.0f);
            int32_t lx = px_b < 128 ? px_b : 128;
            int32_t lw = px_b < 128 ? (128 - px_b) : (px_b - 128);
            if (lw < 2) lw = 2;
            if (ry + 15 > h - 4) break;
            cv_rrect(10, ry, 220, 15, 2, T_BG, T_SURF);
            cv_text_on(16, ry + 2, &AF_S, LL[i], T_MID, T_BG);
            cv_rrect(40, ry + 4, 176, 7, 2, T_RAISE, T_BG);
            cv_rect(128, ry + 4, 1, 7, T_MID);
            cv_rrect(lx, ry + 5, lw, 5, 1, lv < 0.0f ? T_ACCENT : c, T_RAISE);
        }
    }
}

/* ---- Unified v2.20 Engine Graph & Touch Dispatchers ---- */
static int ul_v220_eng_graph_left(uint32_t eng, const track_t *t, uint16_t c, int32_t h)
{
    if (eng == ENGI_PULSAR) {
        ul_pulsar_draw_left(t, c, h);
        return 1;
    }
    if (eng == ENGI_SCANNED) {
        ul_scanned_draw_left(t, c, h);
        return 1;
    }
    if (eng == ENGI_NEURAL) {
        ul_neural_draw_left(t, c, h);
        return 1;
    }
#ifdef UNLEASHED_UL_MOSAIC_VIS_UI_H
    if (eng == ENGI_MOSAIC) {
        ul_mosaic_draw_left(t, c, h);
        return 1;
    }
#endif
#ifdef UNLEASHED_UL_ATTRACTOR_VIS_UI_H
    if (eng == ENGI_ATTRACTOR) {
        ul_attractor_draw_240(t, c, h);
        return 1;
    }
#endif
#ifdef UNLEASHED_UL_SPECTRA_UI_H
    if (eng == ENGI_SPECTRA) {
        ul_spectra_draw_240(t, c, h);
        return 1;
    }
#endif
    return 0;
}

static int ul_v220_eng_graph_right(uint32_t eng, const track_t *t, uint16_t c, int32_t h)
{
    if (eng == ENGI_PULSAR) {
        ul_pulsar_draw_right(t, c, h);
        return 1;
    }
    if (eng == ENGI_SCANNED) {
        ul_scanned_draw_right(t, c, h);
        return 1;
    }
    if (eng == ENGI_NEURAL) {
        ul_neural_draw_right(t, c, h);
        return 1;
    }
#ifdef UNLEASHED_UL_MOSAIC_VIS_UI_H
    if (eng == ENGI_MOSAIC) {
        ul_mosaic_draw_right(t, c, h);
        return 1;
    }
#endif
    return 0;
}

static int ul_v220_eng_touch(uint32_t eng, int32_t kind, int32_t rx, int32_t ry, int32_t gw, int32_t gh)
{
    if (eng == ENGI_SCANNED)
        return ul_scanned_touch(kind, rx, ry, gw, gh);
    return 0;
}

#endif /* T_SURF && !UNLEASHED_UL_V220_ENGINES_UI_H */
