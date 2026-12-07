/* SPDX-License-Identifier: GPL-3.0-only
 * Shared native C core interface for FrankenLucca Unleashed DAW plugins
 * (CLAP / LV2 / VST3). Compiles Felucca Unleashed firmware natively at 44.1 kHz
 * with 4-point Lagrange host-rate resampling, multi-core worker pool, MIDI + 8 Macro CCs (56..63),
 * SysEx ED_CRV 112-115, .f11 / .u1p state serialization, and 240x180 / 480x360 framebuffer render hook. */
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct fl_daw_ctx fl_daw_t;

enum {
    FL_DAW_PARAM_MACRO0 = 0, /* CC 56 .. 63 -> Macro 0 .. 7 (-100 .. +100) */
    FL_DAW_PARAM_MACRO1 = 1,
    FL_DAW_PARAM_MACRO2 = 2,
    FL_DAW_PARAM_MACRO3 = 3,
    FL_DAW_PARAM_MACRO4 = 4,
    FL_DAW_PARAM_MACRO5 = 5,
    FL_DAW_PARAM_MACRO6 = 6,
    FL_DAW_PARAM_MACRO7 = 7,
    FL_DAW_PARAM_TRACK  = 8, /* Active track 0..3 */
    FL_DAW_PARAM_ENGINE = 9, /* Active track engine 0..NENGINES-1 */
    FL_DAW_PARAM_MASTER = 10,/* Master level 0..1023 */
    FL_DAW_PARAM_BPM    = 11,/* Tempo 40..240 BPM */
    FL_DAW_PARAM_COUNT  = 12
};

/* Lifecycle */
fl_daw_t *fl_daw_create(double host_sample_rate);
void      fl_daw_destroy(fl_daw_t *ctx);
void      fl_daw_activate(fl_daw_t *ctx, double host_sample_rate);
void      fl_daw_deactivate(fl_daw_t *ctx);
void      fl_daw_reset(fl_daw_t *ctx);

/* Audio rendering (stereo float32 non-interleaved, with automatic resampling if != 44100 Hz) */
void      fl_daw_push_audio_in_f32(fl_daw_t *ctx, const float *in_l, const float *in_r, uint32_t frames);
void      fl_daw_process(fl_daw_t *ctx, float *out_l, float *out_r, uint32_t frames);

/* MIDI & SysEx input / output */
void      fl_daw_midi_msg(fl_daw_t *ctx, uint8_t status, uint8_t d1, uint8_t d2);
void      fl_daw_sysex_in(fl_daw_t *ctx, const uint8_t *data, uint32_t len);
uint32_t  fl_daw_pop_sysex(fl_daw_t *ctx, uint8_t *out_buf, uint32_t max_len);

/* Parameters (8 Macros + Track + Engine + Master + BPM) */
double    fl_daw_get_param(const fl_daw_t *ctx, uint32_t id);
void      fl_daw_set_param(fl_daw_t *ctx, uint32_t id, double val);
void      fl_daw_param_bounds(uint32_t id, double *out_min, double *out_max, double *out_def);
const char *fl_daw_param_name(uint32_t id);

/* Project (.f11) and Preset (.u1p) serialization */
uint32_t  fl_daw_state_max_bytes(void);
uint32_t  fl_daw_state_save_f11(fl_daw_t *ctx, uint8_t *out_buf, uint32_t cap);
int       fl_daw_state_load_f11(fl_daw_t *ctx, const uint8_t *buf, uint32_t len);
uint32_t  fl_daw_preset_save_u1p(fl_daw_t *ctx, const char *name, uint8_t *out_buf, uint32_t cap);
int       fl_daw_preset_load_u1p(fl_daw_t *ctx, const uint8_t *buf, uint32_t len);

/* Framebuffer render hook (240x180 or 480x360 RGB565 big-endian) */
int       fl_daw_render_fb(fl_daw_t *ctx, int width, int height, uint16_t *out_rgb565);

/* Diagnostics */
uint32_t  fl_daw_active_engine(const fl_daw_t *ctx);
uint32_t  fl_daw_active_track(const fl_daw_t *ctx);
uint32_t  fl_daw_engine_count(void);
double    fl_daw_sample_rate(const fl_daw_t *ctx);
uint32_t  fl_daw_mc_workers(void);

#ifdef __cplusplus
}
#endif
