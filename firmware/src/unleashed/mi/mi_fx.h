/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * C bridge for Mutable Instruments Eurorack C++ FX & Synth DSP (MIT, Emilie Gillet):
 *   - Clouds 4-mode (Granular / WSOLA Stretch / Looping Delay / Spectral Madness)
 *   - Beads 4-media (Dirty Tape w/ Wow&Flutter / Clean Tape / Vintage Digital / Digital)
 *   - Warps (6x-OS Cross-Mod + 20-Band Vocoder + Bode Frequency Shifter Easter Egg)
 *   - Beads Hidden Wavetable Granular Synth (12 wavetable banks, 4 bit depths, stereo reverb) */
#ifndef UNLEASHED_MI_FX_H
#define UNLEASHED_MI_FX_H

#include <stdint.h>
#include "../ul_wave3_bridge.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Clouds 4-mode (global stereo send processor) ---- */
void mi_cld_init(void);
void mi_cld_clear(void);
void mi_cld_process(int32_t mode, const int32_t *in_mono,
                    int32_t *wet_mid, int32_t *wet_side, uint32_t n,
                    float pos, float size, float pitch_st,
                    float density, float texture, float feedback,
                    float reverb, int32_t freeze);

/* ---- Beads 4-media (global stereo send processor) ---- */
void mi_bds_init(void);
void mi_bds_clear(void);
void mi_bds_process(int32_t media, const int32_t *in_mono,
                    int32_t *wet_mid, int32_t *wet_side, uint32_t n,
                    float time_pos, float size, float shape,
                    float pitch_st, float density, float feedback,
                    float reverb, float rnd_spread, int32_t freeze);

/* ---- Warps per-track insert (ti = 0..3; easter_egg = 0 Xmod/Vocoder, 1 Freq Shifter) ---- */
void mi_wrp_reset(uint32_t ti);
void mi_wrp_process(uint32_t ti, int32_t easter_egg, const int32_t *in_mono,
                    int32_t *out_mid, int32_t *out_side, uint32_t n,
                    float p_a, float p_b, float p_c, float note_midi);
void mi_wrp_vocoder_reset(uint32_t ti);
void mi_wrp_vocoder(uint32_t ti, const int32_t *carrier, const int32_t *modulator,
                    int32_t *out_l, int32_t *out_r, uint32_t n,
                    float release01, float formant01, float mod_gain, float car_gain);

/* ---- Beads Hidden Wavetable Granular Synth (#39 BEADS) ---- */
#define MI_BSV_STRIDE 8192u
void mi_bsv_init(void *mem);
void mi_bsv_render(void *mem, int32_t bank, int32_t res_mode,
                   float note_midi, float wave_pos, float g_size,
                   float g_shape, float g_dens, float g_wet,
                   int32_t freeze, float *out_l, float *out_r, uint32_t n);
void mi_bsv_rev_init(uint32_t part);
void mi_bsv_rev_process(uint32_t part, float rev_amt,
                        float *io_l, float *io_r, uint32_t n);

#ifdef __cplusplus
}
#endif

#endif /* UNLEASHED_MI_FX_H */
