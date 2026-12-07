/* SPDX-License-Identifier: GPL-3.0-only */
/* Zero-libm portable float32 DSP & MIDI helpers for Felucca User DSP .wasm examples */
#ifndef FL_DSP_COMMON_H
#define FL_DSP_COMMON_H

#include <stdint.h>

#define FL_PI  3.14159265358979f
#define FL_TAU 6.28318530717959f

static inline float fl_abs(float x) { return x < 0.0f ? -x : x; }
static inline float fl_min(float a, float b) { return a < b ? a : b; }
static inline float fl_max(float a, float b) { return a > b ? a : b; }
static inline float fl_clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

static inline float fl_floor(float x) {
    int i = (int)x;
    return (float)(x < (float)i ? i - 1 : i);
}

static inline float fl_sqrt(float x) {
    if (x <= 0.0f) return 0.0f;
    float r = x > 1.0f ? x * 0.5f : 1.0f;
    for (int i = 0; i < 6; i++) r = 0.5f * (r + x / r);
    return r;
}

static inline float fl_sin(float x) {
    x -= FL_TAU * fl_floor(x * 0.159154943f + 0.5f);
    float u = x * 0.318309886f;
    float s = u * (1.0f - fl_abs(u)) * 4.0f;
    return s * (0.775f + 0.225f * fl_abs(s));
}

static inline float fl_cos(float x) {
    return fl_sin(x + 1.57079633f);
}

static inline float fl_exp2(float x) {
    if (x < -24.0f) return 0.0f;
    if (x > 24.0f) x = 24.0f;
    int k = (int)fl_floor(x);
    float f = x - (float)k;
    float p = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * 0.0096181f)));
    union { float f; uint32_t u; } u;
    u.u = (uint32_t)(k + 127) << 23;
    return u.f * p;
}

static inline float fl_exp(float x) {
    return fl_exp2(x * 1.44269504f);
}

static inline float fl_tanh(float x) {
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline float fl_midi_to_hz(float note) {
    return 440.0f * fl_exp2((note - 69.0f) * (1.0f / 12.0f));
}

static inline float fl_noise(uint32_t *rng) {
    uint32_t x = *rng;
    if (x == 0u) x = 0x12345678u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *rng = x;
    return ((float)(x >> 8) * (1.0f / 8388608.0f)) - 1.0f;
}

static inline float fl_rand01(uint32_t *rng) {
    return 0.5f + 0.5f * fl_noise(rng);
}

static inline float fl_svf_g(float fc, float sr) {
    float ratio = fl_clamp(fc / fl_max(sr, 1000.0f), 0.0001f, 0.43f);
    float w = FL_PI * ratio;
    return fl_sin(w) / fl_max(0.18f, fl_cos(w));
}

typedef struct {
    float ic1;
    float ic2;
} FlSvf;

static inline void fl_svf_step(FlSvf *s, float in, float g, float k, float *lp, float *bp, float *hp) {
    float a1 = 1.0f / (1.0f + g * (g + k));
    float a2 = g * a1;
    float a3 = g * a2;
    float v3 = in - s->ic2;
    float v1 = a1 * s->ic1 + a2 * v3;
    float v2 = s->ic2 + a2 * s->ic1 + a3 * v3;
    s->ic1 = 2.0f * v1 - s->ic1;
    s->ic2 = 2.0f * v2 - s->ic2;
    if (fl_abs(s->ic1) < 1e-18f) s->ic1 = 0.0f;
    if (fl_abs(s->ic2) < 1e-18f) s->ic2 = 0.0f;
    if (lp) *lp = v2;
    if (bp) *bp = v1;
    if (hp) *hp = in - k * v1 - v2;
}

static inline void fl_sincos_unit(float w, float *s_out, float *c_out) {
    float s = fl_sin(w);
    float c = fl_cos(w);
    float r = fl_sqrt(s * s + c * c);
    float inv = (r > 1e-6f) ? (1.0f / r) : 1.0f;
    *s_out = s * inv;
    *c_out = c * inv;
}

typedef struct {
    float re;
    float im;
} FlReson;

static inline float fl_reson_step(FlReson *r, float exc, float cos_w, float sin_w, float decay) {
    float d = fl_clamp(decay, 0.0f, 0.9997f);
    float nre = (r->re * cos_w - r->im * sin_w) * d + exc;
    float nim = (r->re * sin_w + r->im * cos_w) * d;
    if (fl_abs(nre) < 1e-18f) nre = 0.0f;
    if (fl_abs(nim) < 1e-18f) nim = 0.0f;
    r->re = nre;
    r->im = nim;
    return nre;
}

typedef struct {
    int active_note;
    int note_held;
    int gate;
    int sustain;
    int trigger_pending;
    float velocity;
    float pitch_bend;
    float mod_cc1;
    float slide_cc74;
    float aftertouch;
} FlMidiState;

static inline void fl_midi_init(FlMidiState *m) {
    m->active_note = 60;
    m->note_held = 0;
    m->gate = 0;
    m->sustain = 0;
    m->trigger_pending = 0;
    m->velocity = 0.0f;
    m->pitch_bend = 0.0f;
    m->mod_cc1 = 0.0f;
    m->slide_cc74 = 0.5f;
    m->aftertouch = 0.0f;
}

static inline void fl_midi_handle(FlMidiState *m, int status, int d1, int d2) {
    int msg = status & 0xF0;
    d1 &= 0x7F;
    d2 &= 0x7F;
    if (msg == 0x90 && d2 > 0) {
        m->active_note = d1;
        m->note_held = 1;
        m->gate = 1;
        m->velocity = (float)d2 * (1.0f / 127.0f);
        m->trigger_pending = 1;
    } else if (msg == 0x80 || (msg == 0x90 && d2 == 0)) {
        if (d1 == m->active_note) {
            m->note_held = 0;
            if (!m->sustain) m->gate = 0;
        }
    } else if (msg == 0xE0) {
        int raw = (d2 << 7) | d1;
        m->pitch_bend = (float)(raw - 8192) * (1.0f / 8192.0f);
    } else if (msg == 0xB0) {
        if (d1 == 1) {
            m->mod_cc1 = (float)d2 * (1.0f / 127.0f);
        } else if (d1 == 74) {
            m->slide_cc74 = (float)d2 * (1.0f / 127.0f);
        } else if (d1 == 64) {
            m->sustain = (d2 >= 64) ? 1 : 0;
            if (!m->sustain && !m->note_held) m->gate = 0;
        } else if (d1 == 120 || d1 == 123) {
            m->note_held = 0;
            m->sustain = 0;
            m->gate = 0;
        }
    } else if (msg == 0xD0) {
        m->aftertouch = (float)d1 * (1.0f / 127.0f);
    } else if (msg == 0xA0) {
        if (d1 == m->active_note) {
            m->aftertouch = (float)d2 * (1.0f / 127.0f);
        }
    }
}

#endif
