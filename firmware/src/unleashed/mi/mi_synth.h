/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * C interface to Mutable Instruments C++ synthesis engines (MIT, Emilie Gillet):
 *   - mi_plx_*: Plaits 19 C++ models (VA..HIHAT) + shared wavetable pointer
 *   - mi_elx_*: Elements Ominous Voice (polyphonic in Felucca Unleashed)
 *   - mi_rgx_*: Rings Part (all 6 official modes at 44.1 kHz)
 *   - mi_brx_*: Braids MacroOscillator (all 47 shapes, 2x OS 88.2 -> 44.1 kHz) */
#ifndef UNLEASHED_MI_SYNTH_H
#define UNLEASHED_MI_SYNTH_H

#include <stdint.h>
#include "../ul_wave3_bridge.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- 1. Plaits (19 C++ models) ---- */
enum {
    MI_PLX_VA, MI_PLX_VCF, MI_PLX_PD, MI_PLX_FM,
    MI_PLX_6OP_A, MI_PLX_6OP_B, MI_PLX_6OP_C,
    MI_PLX_GRAIN, MI_PLX_TERRAIN, MI_PLX_STRMACH, MI_PLX_CHIP,
    MI_PLX_STRING, MI_PLX_MODAL, MI_PLX_NOISE, MI_PLX_SPEECH, MI_PLX_PARTICLE,
    MI_PLX_BD, MI_PLX_SD, MI_PLX_HH,
    MI_PLX_COUNT
};

#define MI_PLX_MAX_BLOCK 24u
enum { MI_PLX_TRIG_LOW = 0, MI_PLX_TRIG_RISE = 1, MI_PLX_TRIG_UNPATCHED = 2, MI_PLX_TRIG_HIGH = 4 };

typedef struct {
    int trigger;
    float note;
    float timbre, morph, harmonics, accent;
    float decay;        /* 0.0f = legacy bypass; >0..1.0f = authentic Plaits LPG decay */
    float lpg_colour;   /* 0.0f..1.0f = Plaits LPG vactrol colour (HF bleed & tail) */
    float fm_amt;       /* -1.0f..+1.0f = Plaits internal envelope -> pitch FM depth */
} mi_plx_params_t;

extern const int16_t *const mi_plx_waves;
unsigned mi_plx_size(int model);
int mi_plx_init(int model, void *mem, unsigned n);
void mi_plx_render(void *mem, const mi_plx_params_t *p, float *out, float *aux, unsigned n);

/* ---- 2. Elements Ominous Voice ---- */
#define MI_ELX_MAX_BLOCK 16u
#define MI_ELX_STRIDE    8192u
typedef struct {
    float note;
    float strength;
    float ratio;
    float fm;
    float feedback;
    float detune;
    float brightness;
    float shape;
    float space;
} mi_elx_params_t;

unsigned mi_elx_size(void);
void mi_elx_init(void *mem);
void mi_elx_render(void *mem, const mi_elx_params_t *q, int gate, float *out, unsigned n);

/* ---- 3. Rings Part (6 official modes at 44.1 kHz) ---- */
#define MI_RGX_MAX_BLOCK 24u
#define MI_RGX_STRIDE    262144u
enum {
    MI_RGX_MODAL, MI_RGX_SYMP, MI_RGX_STRING,
    MI_RGX_FM, MI_RGX_SYMP_Q, MI_RGX_STRING_REV,
    MI_RGX_COUNT
};

typedef struct {
    int model;          /* 0..5 (MI_RGX_*) */
    int poly;           /* 1, 2, or 4 internal Rings voices */
    int strum;          /* 1 on note trigger edge */
    float note;         /* MIDI note */
    float structure;    /* 0..1 */
    float brightness;   /* 0..1 */
    float damping;      /* 0..1 */
    float position;     /* 0..1 */
    float exc_level;    /* 0..1 velocity / external burst scale */
} mi_rgx_params_t;

unsigned mi_rgx_size(void);
void mi_rgx_init(void *mem);
void mi_rgx_render(void *mem, const mi_rgx_params_t *p, float *out, float *aux, unsigned n);

/* ---- 4. Braids MacroOscillator (48 shapes, 2x OS 88.2 kHz -> 44.1 kHz) ---- */
#define MI_BRX_NSHAPES   48u
#define MI_BRX_MAX_BLOCK 32u
#define MI_BRX_STRIDE    17408u

typedef struct {
    int shape;          /* 0..47 (MACRO_OSC_SHAPE_*) */
    int strike;         /* 1 on note trigger edge */
    int16_t pitch16;    /* Felucca Q4 MIDI note (note * 16) */
    int16_t timbre;     /* 0..32767 */
    int16_t color;      /* 0..32767 */
    uint8_t drift;      /* 0..127: VCO analog jitter/drift intensity (0 = off) */
} mi_brx_params_t;

unsigned mi_brx_size(void);
void mi_brx_init(void *mem);
void mi_brx_render(void *mem, const mi_brx_params_t *p, int16_t *out, unsigned n);

#ifdef __cplusplus
}
#endif

#endif /* UNLEASHED_MI_SYNTH_H */
