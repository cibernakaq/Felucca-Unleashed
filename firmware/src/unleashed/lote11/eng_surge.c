/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Engine #53 SURGE (v0.30, Lote 12 - Surge XT Integration Suite):
 *   16-voice multi-algorithm hybrid synthesizer inspired by Surge XT's core oscillators:
 *     0 CLAS  : Classic dual-shape saw/pulse morph + unison spread
 *     1 MODRN : Modern PolyBLEP hard-sync dual oscillator + sub
 *     2 WINDW : Surge Windowed formant/sinc-window wavetable synthesis
 *     3 ALIAS : Surge phase-quantized metallic/digital Alias oscillator
 *     4 FM3   : 3-operator linear/feedback Surge FM stack
 *     5 WTBL  : 4-frame harmonic spectral wavetable morph
 *   Zero heap usage; filter + 5-voice micro-unison state resides cleanly in .pool. */
#ifndef UNLEASHED_ENG_SURGE_C
#define UNLEASHED_ENG_SURGE_C

#include "../dsp_float.h"

enum {
    SG_CLAS = 0,
    SG_MODRN,
    SG_WINDW,
    SG_ALIAS,
    SG_FM3,
    SG_WTBL,
    SG_MODE_N
};

typedef struct {
    uint32_t ph[5];      /* Unison/carrier oscillator phases */
    uint32_t win_ph[5];  /* Per-unison WINDW formant phase */
    uint32_t sync_ph;    /* Sync / window / op2 phase */
    uint32_t mod2_ph;    /* FM3 op3 phase */
    uint32_t sub_ph;     /* Sub-oscillator phase */
    int32_t  fb;         /* FM feedback state */
    int32_t  sync_blep;  /* Hard-sync sub-sample PolyBLEP residual tail */
    int32_t  win_blep[5];/* WINDW per-voice sync PolyBLEP residual tail */
    float    adaa_pre_x1, adaa_pre_F1;
    float    adaa_out_x1, adaa_out_F1;
    float    s1, s2, s3; /* 3-pole ZDF state-variable / ladder filter state */
    float    side_s1, side_s2, side_s3; /* Stereo side SVF state */
    float    rms_sq;
    float    agc_g;
    float    agc_tgt;
#if !defined(__PI32V2__)
    dsp_hiir_2x_t hiir;
    dsp_hiir_2x_t hiir_side;
    fm_adaa2_t    adaa2_pre;
    fm_adaa2_t    adaa2_out;
    fm_adaa2_t    adaa2_side;
    fm_adaa2_t    adaa2_fm_fb;
#endif
} sg_vstate_t;

static sg_vstate_t sg_v[NTRK][NVOICE] __attribute__((section(".pool")));

static const char *const N_SG_MODE[SG_MODE_N] = {
    "CLAS", "MODRN", "WINDW", "ALIAS", "FM3", "WTBL"
};

static inline float sg_clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static float sg_g_lut[128];
static float sg_g3_lut[128];
static float sg_tanh_lut[257];
static uint8_t sg_lut_ready;

static void sg_ensure_luts(void)
{
    uint32_t c;
    if (sg_lut_ready) return;
    for (c = 0; c < 128u; c++) {
        float hz = 20.0f * fm_exp2f((float)c * (9.80f / 127.0f));
        if (hz > (float)FS * 0.42f) hz = (float)FS * 0.42f;
        float g = fm_tanf(3.14159265f * hz / (float)FS);
        sg_g_lut[c] = g;
        sg_g3_lut[c] = g / (1.0f + g);
    }
    for (c = 0; c <= 256u; c++)
        sg_tanh_lut[c] = (float)TANH_Q15[c] * (1.0f / 32767.0f);
    sg_lut_ready = 1u;
}

static inline float sg_fast_tanh(float x)
{
    float ax = x < 0.0f ? -x : x;
    float pos = ax * 128.0f;
    if (pos >= 256.0f) return x < 0.0f ? -1.0f : 1.0f;
    uint32_t i = (uint32_t)pos;
    float y = sg_tanh_lut[i] + (sg_tanh_lut[i + 1u] - sg_tanh_lut[i]) * (pos - (float)i);
    return x < 0.0f ? -y : y;
}

static inline int32_t sg_polyblep(uint32_t ph, uint32_t inc, uint32_t d15)
{
    if (!d15) return 0;
    if (ph < inc) {
        int32_t t = (int32_t)(ph / d15);
        return (t + t) - ((t * t) >> 15) - 32768;
    }
    uint32_t tail = 0xFFFFFFFFu - ph;
    if (tail < inc) {
        int32_t t = -(int32_t)(tail / d15);
        return (t + t) + ((t * t) >> 15) + 32768;
    }
    return 0;
}

static inline int32_t sg_saw(uint32_t ph, uint32_t inc, uint32_t d15)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    return s - sg_polyblep(ph, inc, d15);
}

static inline int32_t sg_pulse(uint32_t ph, uint32_t inc, uint32_t d15, uint32_t pw)
{
    int32_t s = ph < pw ? 32767 : -32767;
    s += sg_polyblep(ph, inc, d15);
    s -= sg_polyblep(ph - pw, inc, d15);
    return s;
}

static void sg_note_on(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    sg_vstate_t *vs = &sg_v[ti][vi];
    uint32_t k;
    memset(vs, 0, sizeof *vs);
    for (k = 0; k < 5u; k++) {
        vs->ph[k] = v->ph[0] + k * 0x33333333u;
        vs->win_ph[k] = v->ph[0];
    }
    vs->sync_ph = v->ph[0];
    vs->mod2_ph = v->ph[0] + 0x40000000u;
    vs->sub_ph = v->ph[0] >> 1;
#if !defined(__PI32V2__)
    dsp_hiir_2x_init(&vs->hiir);
    dsp_hiir_2x_init(&vs->hiir_side);
    fm_adaa2_init(&vs->adaa2_pre);
    fm_adaa2_init(&vs->adaa2_out);
    fm_adaa2_init(&vs->adaa2_side);
    fm_adaa2_init(&vs->adaa2_fm_fb);
#endif
    vs->rms_sq = 0.015f;
    vs->agc_g  = 3.20f;
    vs->agc_tgt = 3.20f;
}

static inline int32_t sg_nyq_taper_q15(uint32_t inc, uint32_t harm)
{
    uint64_t hi = (uint64_t)inc * harm;
    /* Smooth linear rolloff from 0.38*Fs (0x6147AE14) to 0.46*Fs (0x75C28F5C) */
    if (hi <= 0x6147AE14ull) return 32768;
    if (hi >= 0x75C28F5Cull) return 0;
    return (int32_t)(((0x75C28F5Cull - hi) * 32768ull) / (0x75C28F5Cull - 0x6147AE14ull));
}

static void sg_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    static const int8_t DET_MUL[5] = { 0, -2, 2, -1, 1 };
    static const int16_t UNI_PAN_Q15[5] = { 0, -24576, 24576, -12288, 12288 };
    static const int32_t SG_INV_UN[6] = { 0, 32768, 23170, 18919, 16384, 14654 };
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    sg_vstate_t *vs = &sg_v[ti][vi];

    sg_ensure_luts();

    uint32_t mode = (uint32_t)clamp(t->p[P_E0], 0, (int32_t)SG_MODE_N - 1);
    int32_t shp_p = clamp(t->p[P_E1] + ((m->shape - (64 << 8)) >> 8), 0, 127);
    int32_t sub_amt = clamp(t->p[P_E2], 0, 127);
    int32_t unis = clamp(t->p[P_E3], 0, 127);
    int32_t cut_i = clamp(t->p[P_E4] + (m->cutoff >> 8), 0, 127);
    int32_t res_i = clamp(t->p[P_E5], 0, 127);
    int32_t drv_i = clamp(t->p[P_E6], 0, 127);
    int32_t flt_m = clamp(t->p[P_E7], 0, 127);

    uint32_t inc = m->inc ? m->inc : 1u;
    uint32_t sub_inc = inc >> 1;
    uint32_t n_un = (unis >= 24) ? (uint32_t)(2 + ((unis - 24) * 3) / 103) : 1u;
    if (n_un > 5u) n_un = 5u;

    uint32_t det_step = (uint32_t)(((uint64_t)inc * (uint32_t)unis * 11u) >> 14);
    uint32_t uinc[5], ud15[5];
    uint32_t k, i;
    for (k = 0; k < n_un; k++) {
        int32_t di = (int32_t)det_step * DET_MUL[k];
        int64_t s = (int64_t)inc + di;
        uinc[k] = s > 64 ? (uint32_t)s : 64u;
        ud15[k] = uinc[k] >> 15;
    }

    float g = sg_g_lut[cut_i];
    float k_svf = 2.0f - ((float)res_i * (1.0f / 127.0f)) * 1.90f;
    float a1 = 1.0f / (1.0f + g * (g + k_svf));
    float a2 = g * a1;
    float a3 = g * a2;
    float g3 = sg_g3_lut[cut_i];
    float drv_scl = (1.0f + ((float)drv_i * (1.0f / 127.0f)) * 3.2f) * (1.0f / 32768.0f);
    float s1 = vs->s1, s2 = vs->s2, s3 = vs->s3;
    float ss1 = vs->side_s1, ss2 = vs->side_s2, ss3 = vs->side_s3;
    int stereo_un = (n_un > 1u && mode != SG_FM3);
    int32_t *vside = stereo_un ? ul_voice_side_ptr() : 0;
    int32_t wtbl_g2[5], wtbl_g3[5], wtbl_g4[5], wtbl_g5[5], wtbl_g7[5];
    if (mode == SG_WTBL) {
        for (k = 0; k < n_un; k++) {
            wtbl_g2[k] = sg_nyq_taper_q15(uinc[k], 2u);
            wtbl_g3[k] = sg_nyq_taper_q15(uinc[k], 3u);
            wtbl_g4[k] = sg_nyq_taper_q15(uinc[k], 4u);
            wtbl_g5[k] = sg_nyq_taper_q15(uinc[k], 5u);
            wtbl_g7[k] = sg_nyq_taper_q15(uinc[k], 7u);
        }
    }

    /* Hoist block-constant mode parameters & filter mix weights outside sample loop */
    int32_t inv_un = SG_INV_UN[n_un];
    uint32_t pw = (uint32_t)clamp(10 + (shp_p * 107 / 127), 8, 120) << 25;
    uint32_t sync_inc = (uint32_t)(((uint64_t)inc * (uint32_t)(128 + shp_p * 3)) >> 7);
    uint32_t sync_d15 = sync_inc >> 15;
    uint32_t form_inc = (uint32_t)(((uint64_t)inc * (uint32_t)(128 + shp_p * 7)) >> 7);
    uint32_t alias_sh = (uint32_t)(25 + ((shp_p * 5) / 127));
    if (alias_sh > 30u) alias_sh = 30u;
    uint32_t m1_inc = inc << 1, m2_inc = (inc * 3u) >> 1;
    int32_t fb_amt = sub_amt * 1024, fm_idx = (shp_p * 32000) >> 7;
    int32_t wtbl_seg = (shp_p < 43) ? 0 : (shp_p < 85 ? 1 : 2);
    int32_t wtbl_fr = (wtbl_seg == 0) ? (shp_p * 3) : (wtbl_seg == 1 ? ((shp_p - 43) * 3) : ((shp_p - 85) * 3));
    uint8_t f2_t = ul_ext.duell[ti].f2_type;
    uint8_t it1 = (uint8_t)t->p[P_ITYPE];
    uint8_t it2 = ul_ext.ins2[ti].type;
    uint8_t is_mono = (t->p[P_VOICE] == 1 || t->p[P_VOICE] == 2);
    float f2_comp = (f2_t == 15u) ? 0.55f
                  : (f2_t == 8u)  ? 3.60f
                  : (f2_t == 5u || f2_t == 7u || f2_t == 14u) ? 2.55f
                  : (f2_t == 13u) ? 2.15f
                  : (f2_t == 3u)  ? 1.25f : 1.0f;
    float it_comp = (it1 == 40u) ? 0.55f
                  : (it1 == 33u) ? 0.68f
                  : (it1 == 38u) ? 9.50f
                  : (it1 == 18u || it1 == 19u || it1 == 37u) ? 2.35f
                  : 1.0f;
    float it2_comp = (it2 == 18u || it2 == 19u) ? 1.65f : 1.0f;
    float pre_comp = f2_comp * it_comp * it2_comp * (t->p[P_ATK] >= 35 ? 1.35f : 1.0f);
    uint8_t boost_scl = (f2_t == 5u || f2_t == 7u || f2_t == 8u || f2_t == 13u || it1 == 18u || it1 == 19u);
    float post_scl = is_mono ? (boost_scl ? 65000.0f : 52000.0f)
                   : (it1 == 38u ? 65200.0f : (t->p[P_ATK] >= 65 ? 43000.0f : (pre_comp > 1.3f ? 34000.0f : 24000.0f)));
    float w_lp = 0.0f, w_bp = 0.0f, w_hp = 0.0f;
    if (flt_m < 43) {
        float m1 = (float)flt_m * (1.0f / 42.0f);
        w_lp = 1.0f - m1;
        w_bp = m1;
    } else {
        float m2 = (float)(flt_m - 43) * (1.0f / 84.0f);
        w_bp = 1.0f - m2;
        w_hp = m2;
    }
    int use_res_v2 = (res_i > 48);
    float bp_comp = 1.0f + 0.55f * w_bp;
    float inv_n = (n > 0u) ? (1.0f / (float)n) : 1.0f;
    float agc = vs->agc_g;
    float dagc = (vs->agc_tgt - agc) * inv_n;
    float blk_sq = 0.0f;

    for (i = 0; i < n; i++) {
        int32_t osc_acc = 0, side_acc = 0;
        if (mode == SG_CLAS) {
            for (k = 0; k < n_un; k++) {
                uint32_t ph = vs->ph[k];
                int32_t sw = sg_saw(ph, uinc[k], ud15[k]);
                int32_t sq = sg_pulse(ph + 0x10000000u, uinc[k], ud15[k], pw);
                int32_t sk = sw + (((sq - sw) * shp_p) >> 7);
                osc_acc += sk;
                if (stereo_un) side_acc += (sk * UNI_PAN_Q15[k]) >> 15;
                vs->ph[k] = ph + uinc[k];
            }
            if (n_un > 1u) {
                osc_acc = (osc_acc * inv_un) >> 15;
                if (stereo_un) side_acc = (side_acc * inv_un) >> 15;
            }
        } else if (mode == SG_MODRN) {
#if !defined(__PI32V2__)
            float os_m[2] = {0.0f, 0.0f}, os_s[2] = {0.0f, 0.0f};
            uint32_t os;
            uint32_t sync_inc_h = sync_inc >> 1, sync_d15_h = sync_inc_h >> 15;
            for (os = 0u; os < 2u; os++) {
                int32_t sub_acc = 0, sub_side = 0;
                int32_t sync_tail = vs->sync_blep;
                vs->sync_blep = 0;
                for (k = 0; k < n_un; k++) {
                    uint32_t uinc_h = uinc[k] >> 1, ud15_h = uinc_h >> 15;
                    uint32_t prev = vs->ph[k];
                    vs->ph[k] += uinc_h;
                    if (k == 0u && vs->ph[0] < prev) {
                        uint32_t ud0 = ud15_h ? ud15_h : 1u;
                        int32_t frac_q15 = clamp((int32_t)(vs->ph[0] / ud0), 0, 32767);
                        int32_t rem_q15 = 32768 - frac_q15;
                        uint32_t ph_sub = (uint32_t)(((uint64_t)vs->ph[0] * sync_inc_h) / (uinc_h ? uinc_h : 1u));
                        uint32_t old_at_reset = vs->sync_ph + sync_inc_h - ph_sub;
                        int32_t step = -32768 - ((int32_t)(old_at_reset >> 16) - 32768);
                        sync_tail += (((step >> 1) * ((frac_q15 * frac_q15) >> 15)) >> 15) * 3 >> 2;
                        vs->sync_blep = -((((step >> 1) * ((rem_q15 * rem_q15) >> 15)) >> 15) * 3 >> 2);
                        vs->sync_ph = ph_sub;
                    }
                    int32_t s = sg_saw(vs->sync_ph + k * 0x20000000u, sync_inc_h, sync_d15_h);
                    int32_t base_s = sg_saw(vs->ph[k], uinc_h, ud15_h);
                    int32_t sk = (s * 3 + base_s) >> 2;
                    sub_acc += sk;
                    if (stereo_un) sub_side += (sk * UNI_PAN_Q15[k]) >> 15;
                    vs->sync_ph += sync_inc_h;
                }
                sub_acc += sync_tail;
                if (n_un > 1u) {
                    sub_acc = (sub_acc * inv_un) >> 15;
                    if (stereo_un) sub_side = (sub_side * inv_un) >> 15;
                }
                os_m[os] = (float)sub_acc;
                os_s[os] = (float)sub_side;
            }
            osc_acc = (int32_t)dsp_hiir_2x_down(&vs->hiir, os_m[0], os_m[1]);
            if (stereo_un)
                side_acc = (int32_t)dsp_hiir_2x_down(&vs->hiir_side, os_s[0], os_s[1]);
#else
            int32_t sync_tail = vs->sync_blep;
            vs->sync_blep = 0;
            for (k = 0; k < n_un; k++) {
                uint32_t prev = vs->ph[k];
                vs->ph[k] += uinc[k];
                if (k == 0u && vs->ph[0] < prev) {
                    int32_t frac_q15 = clamp((int32_t)(vs->ph[0] / (ud15[0] ? ud15[0] : 1u)), 0, 32767);
                    int32_t rem_q15 = 32768 - frac_q15;
                    uint32_t ph_sub = (uint32_t)(((uint64_t)vs->ph[0] * sync_inc) / (uinc[0] ? uinc[0] : 1u));
                    uint32_t old_at_reset = vs->sync_ph + sync_inc - ph_sub;
                    int32_t step = -32768 - ((int32_t)(old_at_reset >> 16) - 32768);
                    sync_tail += (((step >> 1) * ((frac_q15 * frac_q15) >> 15)) >> 15) * 3 >> 2;
                    vs->sync_blep = -((((step >> 1) * ((rem_q15 * rem_q15) >> 15)) >> 15) * 3 >> 2);
                    vs->sync_ph = ph_sub;
                }
                int32_t s = sg_saw(vs->sync_ph + k * 0x20000000u, sync_inc, sync_d15);
                int32_t base_s = sg_saw(vs->ph[k], uinc[k], ud15[k]);
                int32_t sk = (s * 3 + base_s) >> 2;
                osc_acc += sk;
                if (stereo_un) side_acc += (sk * UNI_PAN_Q15[k]) >> 15;
                vs->sync_ph += sync_inc;
            }
            osc_acc += sync_tail;
            if (n_un > 1u) {
                osc_acc = (osc_acc * inv_un) >> 15;
                if (stereo_un) side_acc = (side_acc * inv_un) >> 15;
            }
#endif
        } else if (mode == SG_WINDW) {
#if !defined(__PI32V2__)
            float os_m[2] = {0.0f, 0.0f}, os_s[2] = {0.0f, 0.0f};
            uint32_t os;
            uint32_t form_inc_h = form_inc >> 1;
            for (os = 0u; os < 2u; os++) {
                float sub_acc = 0.0f, sub_side = 0.0f;
                for (k = 0; k < n_un; k++) {
                    uint32_t uinc_h = uinc[k] >> 1;
                    uint32_t prev = vs->ph[k];
                    vs->ph[k] += uinc_h;
                    if (vs->ph[k] < prev) {
                        vs->win_ph[k] = (uint32_t)(((uint64_t)vs->ph[k] * form_inc_h) / (uinc_h ? uinc_h : 1u));
                    }
                    float win = 0.5f * (1.0f - fm_sin_turns((float)((vs->ph[k] + 0x40000000u)) * (1.0f / 4294967296.0f)));
                    float car = fm_sin_turns((float)(vs->win_ph[k] + k * 0x18000000u) * (1.0f / 4294967296.0f));
                    float sk = car * win * 65535.0f;
                    sub_acc += sk;
                    if (stereo_un) sub_side += sk * ((float)UNI_PAN_Q15[k] * (1.0f / 32768.0f));
                    vs->win_ph[k] += form_inc_h;
                }
                if (n_un > 1u) {
                    float inv_unf = (float)inv_un * (1.0f / 32768.0f);
                    sub_acc *= inv_unf;
                    if (stereo_un) sub_side *= inv_unf;
                }
                os_m[os] = sub_acc;
                os_s[os] = sub_side;
            }
            osc_acc = (int32_t)dsp_hiir_2x_down(&vs->hiir, os_m[0], os_m[1]);
            if (stereo_un)
                side_acc = (int32_t)dsp_hiir_2x_down(&vs->hiir_side, os_s[0], os_s[1]);
#else
            for (k = 0; k < n_un; k++) {
                uint32_t prev = vs->ph[k];
                int32_t wtail = vs->win_blep[k];
                vs->win_blep[k] = 0;
                vs->ph[k] += uinc[k];
                if (vs->ph[k] < prev) {
                    int32_t frac_q15 = clamp((int32_t)(vs->ph[k] / (ud15[k] ? ud15[k] : 1u)), 0, 32767);
                    int32_t rem_q15 = 32768 - frac_q15;
                    uint32_t ph_sub = (uint32_t)(((uint64_t)vs->ph[k] * form_inc) / (uinc[k] ? uinc[k] : 1u));
                    int32_t win_bef = (32767 - sine_i(prev + 0x40000000u)) >> 1;
                    int32_t car_bef = sine_i(vs->win_ph[k] + k * 0x18000000u);
                    int32_t win_aft = (32767 - sine_i(vs->ph[k] + 0x40000000u)) >> 1;
                    int32_t car_aft = sine_i(ph_sub + k * 0x18000000u);
                    int32_t step = ((car_aft * win_aft) - (car_bef * win_bef)) >> 13;
                    wtail += (((step >> 1) * ((frac_q15 * frac_q15) >> 15)) >> 15);
                    vs->win_blep[k] = -(((step >> 1) * ((rem_q15 * rem_q15) >> 15)) >> 15);
                    vs->win_ph[k] = ph_sub;
                }
                int32_t win = (32767 - sine_i(vs->ph[k] + 0x40000000u)) >> 1;
                int32_t car = sine_i(vs->win_ph[k] + k * 0x18000000u);
                int32_t sk = ((car * win) >> 13) + wtail;
                osc_acc += sk;
                if (stereo_un) side_acc += (sk * UNI_PAN_Q15[k]) >> 15;
                vs->win_ph[k] += form_inc;
            }
            if (n_un > 1u) {
                osc_acc = (osc_acc * inv_un) >> 15;
                if (stereo_un) side_acc = (side_acc * inv_un) >> 15;
            }
#endif
        } else if (mode == SG_ALIAS) {
            for (k = 0; k < n_un; k++) {
                uint32_t qph = (vs->ph[k] >> alias_sh) << alias_sh;
                int32_t v1 = sine_i(qph);
                int32_t v2 = (int32_t)(qph >> 16) - 32768;
                int32_t sk = (v1 - v2) >> 1;
                osc_acc += sk;
                if (stereo_un) side_acc += (sk * UNI_PAN_Q15[k]) >> 15;
                vs->ph[k] += uinc[k];
            }
            if (n_un > 1u) {
                osc_acc = (osc_acc * inv_un) >> 15;
                if (stereo_un) side_acc = (side_acc * inv_un) >> 15;
            }
        } else if (mode == SG_FM3) {
#if !defined(__PI32V2__)
            uint32_t inc_h = inc >> 1, m1_inc_h = m1_inc >> 1, m2_inc_h = m2_inc >> 1;
            float s_os[2];
            uint32_t os;
            const float inv_32 = 1.0f / 4294967296.0f;
            for (os = 0u; os < 2u; os++) {
                float fb_lim = fm_tanh_adaa2((float)vs->fb * (1.0f / 32768.0f), &vs->adaa2_fm_fb);
                int32_t fb_q = (int32_t)(fb_lim * 32768.0f);
                float m1f = fm_sin_turns((float)(vs->sync_ph + (uint32_t)(fb_q * fb_amt)) * inv_32);
                float m2f = fm_sin_turns((float)vs->mod2_ph * inv_32);
                int32_t m1 = (int32_t)(m1f * 32767.0f);
                int32_t pm = (int32_t)((m1f + 0.5f * m2f) * 32767.0f * (float)fm_idx);
                vs->fb = (vs->fb + m1) >> 1;
                s_os[os] = fm_sin_turns((float)(vs->ph[0] + (uint32_t)pm) * inv_32) * 32767.0f;
                vs->ph[0] += inc_h;
                vs->sync_ph += m1_inc_h;
                vs->mod2_ph += m2_inc_h;
            }
            osc_acc = (int32_t)dsp_hiir_2x_down(&vs->hiir, s_os[0], s_os[1]);
#else
            int32_t m1 = sine_i(vs->sync_ph + (uint32_t)(vs->fb * fb_amt));
            int32_t m2 = sine_i(vs->mod2_ph);
            int32_t pm = (m1 + (m2 >> 1)) * fm_idx;
            vs->fb = (vs->fb + m1) >> 1;
            osc_acc = sine_i(vs->ph[0] + (uint32_t)pm);
            vs->ph[0] += inc;
            vs->sync_ph += m1_inc;
            vs->mod2_ph += m2_inc;
#endif
        } else {
            /* SG_WTBL: compute only the two adjacent wavetable frames with smooth Nyquist harmonic taper */
            for (k = 0; k < n_un; k++) {
                uint32_t ph = vs->ph[k];
                int32_t s;
                if (wtbl_seg == 0) {
                    int32_t f0 = (sine_i(ph) * 3 + ((sine_i(ph * 2u) * wtbl_g2[k]) >> 15)) >> 2;
                    int32_t f1 = (sine_i(ph) * 2 + ((sine_i(ph * 3u) * wtbl_g3[k]) >> 15) + ((sine_i(ph * 5u) * wtbl_g5[k]) >> 15)) >> 2;
                    s = f0 + (((f1 - f0) * wtbl_fr) >> 7);
                } else if (wtbl_seg == 1) {
                    int32_t f1 = (sine_i(ph) * 2 + ((sine_i(ph * 3u) * wtbl_g3[k]) >> 15) + ((sine_i(ph * 5u) * wtbl_g5[k]) >> 15)) >> 2;
                    int32_t f2 = sg_saw(ph, uinc[k], ud15[k]);
                    s = f1 + (((f2 - f1) * wtbl_fr) >> 7);
                } else {
                    int32_t f2 = sg_saw(ph, uinc[k], ud15[k]);
                    int32_t f3 = ((sine_i(ph) + ((sine_i(ph * 4u) * wtbl_g4[k]) >> 15) + ((sine_i(ph * 7u) * wtbl_g7[k]) >> 15)) * 10923) >> 15;
                    s = f2 + (((f3 - f2) * wtbl_fr) >> 7);
                }
                osc_acc += s;
                if (stereo_un) side_acc += (s * UNI_PAN_Q15[k]) >> 15;
                vs->ph[k] = ph + uinc[k];
            }
            if (n_un > 1u) {
                osc_acc = (osc_acc * inv_un) >> 15;
                if (stereo_un) side_acc = (side_acc * inv_un) >> 15;
            }
        }

        if (mode != SG_FM3 && sub_amt > 0) {
            int32_t sub = sine_i(vs->sub_ph);
            osc_acc = ((osc_acc * (256 - sub_amt)) >> 8) + ((sub * sub_amt) >> 8);
            vs->sub_ph += sub_inc;
        }

        float xf = (float)osc_acc * drv_scl;
        if (drv_i > 0) {
#if !defined(__PI32V2__)
            xf = fm_tanh_adaa2(xf, &vs->adaa2_pre);
#else
            xf = fm_tanh_adaa1(xf, &vs->adaa_pre_x1, &vs->adaa_pre_F1);
#endif
        }
        float v3 = xf - s2;
        float v1 = a1 * s1 + a2 * v3;
        float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        s3 += g3 * (v2 - s3);
        float lp = use_res_v2 ? v2 : s3;
        float bp = v1;
        float hp = xf - k_svf * v1 - v2;
        float fout = (w_lp * lp + w_bp * bp + w_hp * hp + (it1 == 38u ? 0.85f * lp : 0.0f)) * bp_comp;
        blk_sq += fout * fout;
#if !defined(__PI32V2__)
        float y_lim = fm_tanh_adaa2(fout * agc * pre_comp, &vs->adaa2_out);
#else
        float y_lim = fm_tanh_adaa1(fout * agc * pre_comp, &vs->adaa_out_x1, &vs->adaa_out_F1);
#endif
        int32_t samp = (int32_t)(y_lim * post_scl);
        if (samp > 65200) samp = 65200;
        else if (samp < -65200) samp = -65200;
        int32_t amp = amp_at(m, i);
        if (v->stage != 3u && amp > 0 && amp < 32768)
            amp = clamp(amp + ((amp * (32768 - amp)) >> 14), 0, 32768);
        out[i] += VOICE_OUT(samp, amp, 0);
        if (stereo_un) {
            float xs = (float)side_acc * drv_scl;
            float sv3 = xs - ss2;
            float sv1 = a1 * ss1 + a2 * sv3;
            float sv2 = ss2 + a2 * ss1 + a3 * sv3;
            ss1 = 2.0f * sv1 - ss1;
            ss2 = 2.0f * sv2 - ss2;
            ss3 += g3 * (sv2 - ss3);
            float slp = use_res_v2 ? sv2 : ss3;
            float shp = xs - k_svf * sv1 - sv2;
            float sfout = (w_lp * slp + w_bp * sv1 + w_hp * shp + (it1 == 38u ? 0.85f * slp : 0.0f)) * bp_comp;
#if !defined(__PI32V2__)
            float ys = fm_tanh_adaa2(sfout * agc * pre_comp, &vs->adaa2_side);
#else
            float ys = fm_tanhf(sfout * agc * pre_comp);
#endif
            int32_t ssamp = (int32_t)(ys * post_scl);
            if (ssamp > 65200) ssamp = 65200;
            else if (ssamp < -65200) ssamp = -65200;
            vside[i] = VOICE_OUT(ssamp, amp, 0);
        }
        agc += dagc;
    }
    if (stereo_un)
        ul_voice_side_commit();

    {
        float blk_ms = blk_sq * inv_n;
        if (!(blk_ms >= 0.0f && blk_ms <= 64.0f)) blk_ms = 0.025f;
        float rsq = (vs->rms_sq >= 0.0f && vs->rms_sq <= 64.0f) ? vs->rms_sq : 0.025f;
        rsq = fm_flush(rsq + 0.22f * (blk_ms - rsq));
        vs->rms_sq = rsq;
        float rms_est = fm_sqrtf(rsq + 1e-6f);
        float tgt = 0.36f / (rms_est > 0.005f ? rms_est : 0.005f);
        vs->agc_tgt = sg_clampf(tgt, 0.55f, 20.0f);
        vs->agc_g = (agc >= 0.3f && agc <= 24.0f) ? fm_flush(agc) : 3.20f;
    }

    vs->s1 = (s1 >= -12.0f && s1 <= 12.0f) ? fm_flush(s1) : 0.0f;
    vs->s2 = (s2 >= -12.0f && s2 <= 12.0f) ? fm_flush(s2) : 0.0f;
    vs->s3 = (s3 >= -12.0f && s3 <= 12.0f) ? fm_flush(s3) : 0.0f;
    vs->side_s1 = (ss1 >= -12.0f && ss1 <= 12.0f) ? fm_flush(ss1) : 0.0f;
    vs->side_s2 = (ss2 >= -12.0f && ss2 <= 12.0f) ? fm_flush(ss2) : 0.0f;
    vs->side_s3 = (ss3 >= -12.0f && ss3 <= 12.0f) ? fm_flush(ss3) : 0.0f;
}

#include "ul_surge_pack.h"

static const preset_t SURGE_PRESETS[] = {
    { "INIT",      { SG_CLAS,  0,   0,   0, 120,   0,   0,   0 }, { 0,  64, 127,  40 }, 0, 0, FX(0,  0,  0,  0), PAT(0) },
    { "SX REESE",  { SG_CLAS, 44,  68,  96,  62,  34,  48,   0 }, { 4,  88, 127,  52 }, 18, 1, FX(14, 24, 30,  0), PAT(2) },
    { "MODRN SYNC",{ SG_MODRN,72,  24,  48,  94,  52,  42,   0 }, { 0,  72, 108,  48 }, 24, 0, FX(0,  0,  0,  0), PAT(4) },
    { "WINDW VOX", { SG_WINDW,58,  20,  40, 104,  38,  16,   0 }, {48,  86, 118,  72 }, 12, 0, FX(0, 28, 36,  0), PAT(5) },
    { "ALIAS MTL", { SG_ALIAS,64,  18,  52, 110,  44,  32,   0 }, { 0,  68,  68,  56 }, 16, 0, FX(8, 12,  0,  0), PAT(3) },
    { "FM3 BELLS", { SG_FM3,  84,  28,  32, 118,  12,   8,   0 }, { 0,  82,  48,  78 }, 14, 0, FX(4, 32, 44,  0), PAT(7) },
    { "WT ACID",   { SG_WTBL, 76,  42,  18,  48,  84,  68,   0 }, { 0,  54,  48,  34 }, 46, 1, FX(8,  0,  0,  0), PAT(1) },
    { "CLAS PWM",  { SG_CLAS, 88,  36,  72,  96,  24,  18,   0 }, {22,  82, 116,  68 }, 14, 0, FX(6, 24, 34,  0), PAT(5) },
    { "HYPER SAW", { SG_CLAS, 16,  32, 114, 108,  26,  36,   0 }, { 6,  76, 120,  56 }, 20, 0, FX(0, 20, 38,  0), PAT(4) },
    { "SUB PUNCH", { SG_MODRN,18, 104,  20,  56,  32,  56,   0 }, { 0,  52,  68,  32 }, 22, 1, FX(0,  0,  0,  0), PAT(8) },
    { "FORMT PAD", { SG_WINDW,44,  38,  84,  88,  30,  14,   0 }, {24,  96, 116,  86 }, 16, 0, FX(6, 32, 54,  0), PAT(5) },
    { "CYBER PLK", { SG_ALIAS,42,  48,  36,  92,  48,  44,   0 }, { 0,  72,  58,  42 }, 36, 0, FX(8, 12,  0,  0), PAT(3) },
    { "GLASS KEY", { SG_FM3,  56,  32,  24, 114,  10,  20,   0 }, { 0,  74,  76,  60 }, 12, 0, FX(0,  0,  0,  0), PAT(6) },
    { "DARK DRFT", { SG_WTBL, 32,  58,  78,  58,  40,  40,   0 }, {48,  90, 114,  82 }, 18, 0, FX(0, 24, 48,  0), PAT(5) },
    { "WARP LEAD", { SG_MODRN,92,  44,  64, 102,  58,  52,  16 }, { 0,  72, 114,  42 }, 22, 0, FX(0, 28, 32,  0), PAT(4) },
    { "VOWL CHRD", { SG_WINDW,68,  36,  76,  98,  46,  32,  18 }, {12,  82, 112,  64 }, 16, 0, FX(0, 30, 40,  0), PAT(6) },
    { "BAND SWP",  { SG_CLAS, 52,  48,  82,  64,  68,  44,  28 }, {12,  78, 104,  58 }, 18, 0, FX(0,  0,  0,  0), PAT(3) },
    { "FM3 BRASS", { SG_FM3,  68,  44,  48,  90,  22,  28,   0 }, {14,  68, 108,  46 }, 28, 0, FX(0,  0,  0,  0), PAT(4) },
    { "METL PLK",  { SG_ALIAS,88,  38,  28, 104,  56,  52,  14 }, { 0,  72,  54,  44 }, 22, 0, FX(10, 14,  0,  0), PAT(3) },
    { "HOOVR WT",  { SG_WTBL, 98,  64, 118, 100,  38,  46,   0 }, {18,  80, 112,  62 }, 20, 0, FX(0, 22, 34,  0), PAT(4) },
    { "HIGH STAB", { SG_MODRN,60,  46,  92,  62,  36,  48,  52 }, { 0,  72,  58,  36 }, 14, 0, FX(10, 26, 36,  0), PAT(6) },
    { "TALK BASS", { SG_WINDW,86,  78,  28,  62,  66,  62,   0 }, { 0,  62,  84,  36 }, 34, 1, FX(0,  0,  0,  0), PAT(2) },
    { "GLITCH FX", { SG_ALIAS,108, 48,  86,  72,  76,  74,  28 }, { 4,  68,  84,  72 }, 18, 0, FX(0, 38, 48,  0), PAT(13) },
    { "AIR CHOIR", { SG_WTBL, 48,  40, 108, 102,  20,  24,  12 }, {42,  92, 118,  88 }, 12, 0, FX(0, 28, 56,  0), PAT(5) },
    { "SX TAPRTR", { SG_CLAS, 56,  36,  92, 108,  38,  34,   0 }, { 8,  86, 114,  62 }, 24, 0, FX(10, 22, 32,  0), PAT(5) },
    { "SX CWARP",  { SG_MODRN,74,  78,  64, 112,  36,  44,   0 }, { 2,  82, 122,  46 }, 28, 1, FX(24, 34, 18,  0), PAT(4) },
    { "SX RWARP",  { SG_WINDW,68,  32,  56, 116,  30,  46,   0 }, {10,  92, 118,  70 }, 18, 0, FX(0, 26, 44,  0), PAT(5) },
    { "SX TRIPL",  { SG_WTBL, 64,  52,  84, 114,  28,  42,   0 }, {12,  88, 114,  68 }, 22, 0, FX(0, 28, 48,  0), PAT(5) },
    UL_SURGE_PACK_ENTRIES
};

static const engine_t ENG_SURGE = {
    .name       = "SURGE",
    .page_title = { "SURGE OSC", "FILT / DRV" },
    .edit = {
        { "MODE",  F_ENUM, 0, SG_MODE_N - 1, 0,   N_SG_MODE, 0 },
        { "SHAPE", F_PCT,  0, 127,           36,  0,         0 },
        { "SUB",   F_PCT,  0, 127,           24,  0,         0 },
        { "UNIS",  F_PCT,  0, 127,           32,  0,         0 },
        { "CUT",   F_PCT,  0, 127,           108, 0,         0 },
        { "RES",   F_PCT,  0, 127,           18,  0,         0 },
        { "DRIVE", F_PCT,  0, 127,           12,  0,         0 },
        { "FLT",   F_PCT,  0, 127,           0,   0,         0 },
    },
    .presets  = SURGE_PRESETS,
    .npresets = NELEM(SURGE_PRESETS),
    .knob     = { P_E1, P_E3, P_E4, P_E5 },
    .poly     = 16u,
    .keep     = 0u,
    .note_on  = sg_note_on,
    .render   = sg_render,
};

#endif /* UNLEASHED_ENG_SURGE_C */
