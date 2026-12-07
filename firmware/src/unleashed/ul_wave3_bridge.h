/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 FrankenLucca Contributors
 * Shared Wave 3 Float32 Audio Bus & Optional OSS C++17 DSP Function-Pointer Bridge
 * (Signalsmith DSP / Stretch + chowdsp_wdf + Float32 MI FX).
 * Standalone C tests without mi_dsp.lib link cleanly via pure-C99 fallbacks.
 */
#ifndef UNLEASHED_UL_WAVE3_BRIDGE_H
#define UNLEASHED_UL_WAVE3_BRIDGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef UL_W3_MAX_BLK
#define UL_W3_MAX_BLK 128u
#endif

typedef struct {
    /* Signalsmith DSP 8x8 Hadamard/Householder FDN Reverb @ 44.1 kHz */
    void (*fdn_rev_f32)(uint32_t mode, const float *in_mono, float *wet_m, float *wet_s,
                        uint32_t n, float decay, float damp, float mod, float size, float pre_ms);
    /* Signalsmith RealFFT Partitioned Uniform Convolution for IT_CONVL */
    void (*convl_f32)(uint32_t ti, float *buf, uint32_t n, uint32_t ir_id,
                      float wet, float pre_ms, float tone);
    /* chowdsp_wdf 12AX7 Triode NR Wave-Digital Tube Stage for IT_NNTUBE */
    void (*wdf_tube_f32)(uint32_t ti, float *buf, uint32_t n,
                         float drive, float bias, float tone);
    /* Direct Float32 Mutable Instruments Clouds / Beads / Warps / Vocoder */
    void (*cld_f32)(int32_t mode, const float *in_mono, float *wet_m, float *wet_s, uint32_t n,
                    float pos, float size, float pitch_st, float density,
                    float texture, float feedback, float reverb, int32_t freeze);
    void (*bds_f32)(int32_t media, const float *in_mono, float *wet_m, float *wet_s, uint32_t n,
                    float time_pos, float size, float shape, float pitch_st,
                    float density, float feedback, float reverb, float rnd_spread, int32_t freeze);
    void (*wrp_f32)(uint32_t ti, int32_t easter_egg, const float *in_mono,
                    float *out_m, float *out_s, uint32_t n,
                    float p_a, float b_b, float p_c, float note_midi);
    void (*vocoder_f32)(uint32_t ti, const float *carrier, const float *modulator,
                        float *out_l, float *out_r, uint32_t n,
                        float rel01, float frm01, float mod_gain, float car_gain,
                        uint8_t *mod_bands20, uint8_t *car_bands20);
    /* Signalsmith Stretch phase-locked spectral time/pitch for STRETCH / GRNSM */
    void (*stretch_f32)(uint32_t voice_id, const float *src, uint32_t src_len, uint32_t reset,
                        double *play_pos, double time_ratio, float pitch_st,
                        int formant_keep, int mode, float *out, uint32_t n);
} ul_w3_hooks_t;

#ifdef __cplusplus
extern "C" {
#endif

/* C++17 binders implemented in mi_fx.cc / mi_synth.cc (called when mi_dsp.lib is linked) */
void mi_w3_bind_fx(ul_w3_hooks_t *h);
void mi_w3_bind_synth(ul_w3_hooks_t *h);

#ifdef __cplusplus
}
#endif

static ul_w3_hooks_t ul_w3_hooks;
static float ul_f32_out_l[UL_W3_MAX_BLK];
static float ul_f32_out_r[UL_W3_MAX_BLK];
static uint8_t ul_f32_out_valid;

#ifdef __cplusplus
}
#endif

#endif /* UNLEASHED_UL_WAVE3_BRIDGE_H */
