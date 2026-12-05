// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Felucca Unleashed Contributors
// Portions adapted from KARMA (Ariel Muchnik, GPL-3.0-only).
// Wraps Emilie Gillet's MIT-licensed Mutable Instruments DSP (Plaits, Elements Ominous, Rings, Braids).
#include "mi_synth.h"

#include <new>
#include <cstring>

#include "stmlib/utils/buffer_allocator.h"
#include "stmlib/dsp/limiter.h"
#include "stmlib/dsp/units.h"

/* Plaits 19 C++ models + LPG/Envelope */
#include "plaits/resources.h"
#include "plaits/dsp/envelope.h"
#include "plaits/dsp/fx/low_pass_gate.h"
#include "plaits/dsp/engine/virtual_analog_engine.h"
#include "plaits/dsp/engine/fm_engine.h"
#include "plaits/dsp/engine/grain_engine.h"
#include "plaits/dsp/engine/noise_engine.h"
#include "plaits/dsp/engine/string_engine.h"
#include "plaits/dsp/engine/modal_engine.h"
#include "plaits/dsp/engine/bass_drum_engine.h"
#include "plaits/dsp/engine/snare_drum_engine.h"
#include "plaits/dsp/engine/hi_hat_engine.h"
#include "plaits/dsp/engine/speech_engine.h"
#include "plaits/dsp/engine/particle_engine.h"
#include "plaits/dsp/engine2/chiptune_engine.h"
#include "plaits/dsp/engine2/phase_distortion_engine.h"
#include "plaits/dsp/engine2/six_op_engine.h"
#include "plaits/dsp/engine2/string_machine_engine.h"
#include "plaits/dsp/engine2/virtual_analog_vcf_engine.h"
#include "plaits/dsp/engine2/wave_terrain_engine.h"

/* Elements Ominous Voice */
#include "elements/dsp/ominous_voice.h"
#include "elements/dsp/patch.h"

/* Rings Part (6 official modes, kSampleRate = 44100.0f) */
#include "rings/dsp/part.h"

/* Braids MacroOscillator (48 shapes) + VCO Jitter */
#include "braids/macro_oscillator.h"
#include "braids/vco_jitter_source.h"

namespace {

/* ==================== 1. PLAITS ==================== */
const float kPlxTuneOffset = 1.42071f; /* 12 log2(47872.34 / 44100) */

struct PlxBase {
  stmlib::Limiter limiter;
  stmlib::Limiter aux_limiter;
  plaits::Engine *engine;
  plaits::LPGEnvelope lpg_env;
  plaits::DecayEnvelope decay_env;
  plaits::LowPassGate lpg_out;
  plaits::LowPassGate lpg_aux;
};
template <class E> struct PlxInst : PlxBase {
  E e;
};

template <class E> unsigned plx_need(unsigned buffer) {
  return (unsigned)((sizeof(PlxInst<E>) + 7u) & ~7u) + buffer + 16u;
}
template <class E> PlxBase *plx_make(void *mem, unsigned n, const uint8_t *user, float gain, float aux_gain, bool env) {
  PlxInst<E> *in = new (mem) PlxInst<E>();
  unsigned head = (unsigned)((sizeof(PlxInst<E>) + 7u) & ~7u);
  stmlib::BufferAllocator a((char *)mem + head, n - head);
  in->engine = &in->e;
  in->limiter.Init();
  in->aux_limiter.Init();
  in->lpg_env.Init();
  in->decay_env.Init();
  in->lpg_out.Init();
  in->lpg_aux.Init();
  in->e.Init(&a);
  in->e.LoadUserData(user);
  in->e.Reset();
  in->e.post_processing_settings.out_gain = gain;
  in->e.post_processing_settings.aux_gain = aux_gain;
  in->e.post_processing_settings.already_enveloped = env;
  return in;
}

#define MI_PLX_MODELS(X) \
  X(MI_PLX_VA, plaits::VirtualAnalogEngine, 96, 0, 0.8f, 0.8f, 0) \
  X(MI_PLX_VCF, plaits::VirtualAnalogVCFEngine, 0, 0, 1.0f, 1.0f, 0) \
  X(MI_PLX_PD, plaits::PhaseDistortionEngine, 384, 0, 0.7f, 0.7f, 0) \
  X(MI_PLX_FM, plaits::FMEngine, 0, 0, 0.6f, 0.6f, 0) \
  X(MI_PLX_6OP_A, plaits::SixOpEngine, 5568, plaits::fm_patches_table[0], 1.0f, 1.0f, 1) \
  X(MI_PLX_6OP_B, plaits::SixOpEngine, 5568, plaits::fm_patches_table[1], 1.0f, 1.0f, 1) \
  X(MI_PLX_6OP_C, plaits::SixOpEngine, 5568, plaits::fm_patches_table[2], 1.0f, 1.0f, 1) \
  X(MI_PLX_GRAIN, plaits::GrainEngine, 0, 0, 0.7f, 0.6f, 0) \
  X(MI_PLX_TERRAIN, plaits::WaveTerrainEngine, 384, 0, 0.7f, 0.7f, 0) \
  X(MI_PLX_STRMACH, plaits::StringMachineEngine, 4332, 0, 0.8f, 0.8f, 0) \
  X(MI_PLX_CHIP, plaits::ChiptuneEngine, 236, 0, 0.5f, 0.5f, 0) \
  X(MI_PLX_STRING, plaits::StringEngine, 15520, 0, -1.0f, 0.8f, 1) \
  X(MI_PLX_MODAL, plaits::ModalEngine, 96, 0, -1.0f, 0.8f, 1) \
  X(MI_PLX_NOISE, plaits::NoiseEngine, 96, 0, -1.0f, -1.0f, 0) \
  X(MI_PLX_SPEECH, plaits::SpeechEngine, 14656, 0, -0.7f, -0.7f, 0) \
  X(MI_PLX_PARTICLE, plaits::ParticleEngine, 16384, 0, -2.0f, 1.0f, 0) \
  X(MI_PLX_BD, plaits::BassDrumEngine, 0, 0, 0.8f, 0.8f, 1) \
  X(MI_PLX_SD, plaits::SnareDrumEngine, 0, 0, 0.8f, 0.8f, 1) \
  X(MI_PLX_HH, plaits::HiHatEngine, 192, 0, 0.8f, 0.8f, 1)

/* ==================== 2. ELEMENTS OMINOUS VOICE ==================== */
const float kElxTuneOffset = 6.4493f;       /* 12 log2(32000 / 22050) */
const float kElxCutoffLift = 11.55f / 140.0f;

static float elx_shape_makeup(float m) {
  float db;
  if (m <= 0.4f) db = 0.0f;
  else if (m < 0.5f) db = (m - 0.4f) * 170.0f;
  else if (m < 0.63f) db = 17.0f;
  else db = 17.0f - (m - 0.63f) * (7.0f / 0.37f);
  return stmlib::SemitonesToRatio(db * (12.0f / 6.0206f));
}

struct ElxOmin {
  elements::OminousVoice voice;
  elements::Patch patch;
  float makeup;
  float h[3];
  float carry;
  int has_carry;
};

/* ==================== 3. RINGS PART ==================== */
struct RgxInst {
  rings::Part part;
  uint16_t reverb_buf[32768];
  int last_model;
  int last_poly;
};

/* ==================== 4. BRAIDS MACRO OSCILLATOR ==================== */
struct BrxInst {
  braids::MacroOscillator osc;
  braids::VcoJitterSource jitter;
  uint32_t drift_rng;
  int32_t drift_lp;
  int32_t prev_s;
};

static_assert(sizeof(ElxOmin) <= MI_ELX_STRIDE, "MI_ELX_STRIDE too small");
static_assert(sizeof(RgxInst) <= MI_RGX_STRIDE, "MI_RGX_STRIDE too small");
static_assert(sizeof(BrxInst) <= MI_BRX_STRIDE, "MI_BRX_STRIDE too small");

}  // namespace

extern "C" {

const int16_t *const mi_plx_waves = plaits::wav_integrated_waves;

unsigned mi_plx_size(int model) {
  switch (model) {
#define X(id, E, buf, user, gain, again, env) case id: return plx_need<E>(buf);
    MI_PLX_MODELS(X)
#undef X
  }
  return 0;
}

int mi_plx_init(int model, void *mem, unsigned n) {
  if (n < mi_plx_size(model) || !mem)
    return 1;
  switch (model) {
#define X(id, E, buf, user, gain, again, env) case id: plx_make<E>(mem, n, user, gain, again, env); return 0;
    MI_PLX_MODELS(X)
#undef X
  }
  return 1;
}

void mi_plx_render(void *mem, const mi_plx_params_t *p, float *out, float *aux, unsigned n) {
  PlxBase *b = (PlxBase *)mem;
  plaits::EngineParameters e;
  bool enveloped = b->engine->post_processing_settings.already_enveloped;
  float g = b->engine->post_processing_settings.out_gain;
  float ag = b->engine->post_processing_settings.aux_gain;
  bool pro_env = (p->decay > 0.0f) || (p->fm_amt != 0.0f);
  float short_decay = 0.0f, d = 0.0f, col = 0.0f;
  e.trigger = p->trigger;
  e.note = p->note + kPlxTuneOffset;
  e.timbre = p->timbre;
  e.morph = p->morph;
  e.harmonics = p->harmonics;
  e.accent = p->accent;
  if (n > MI_PLX_MAX_BLOCK)
    n = MI_PLX_MAX_BLOCK;
  if (pro_env) {
    if (p->trigger & MI_PLX_TRIG_RISE) {
      b->lpg_env.Trigger();
      b->decay_env.Trigger();
    }
    d = p->decay > 0.0f ? (p->decay > 1.0f ? 1.0f : p->decay) : 0.35f;
    col = p->lpg_colour < 0.0f ? 0.0f : (p->lpg_colour > 1.0f ? 1.0f : p->lpg_colour);
    short_decay = (200.0f * (float)n / 44100.0f) * stmlib::SemitonesToRatio(-96.0f * d);
    if (short_decay > 1.0f) short_decay = 1.0f;
    if (p->fm_amt != 0.0f) {
      float fa = p->fm_amt < -1.0f ? -1.0f : (p->fm_amt > 1.0f ? 1.0f : p->fm_amt);
      float abs_fa = fa < 0.0f ? -fa : fa;
      float fm = fa * (abs_fa > 0.05f ? abs_fa - 0.05f : 0.05f) * 1.05f;
      b->decay_env.Process(short_decay);
      e.note += 60.0f * fm * b->decay_env.value();
    }
  }
  b->engine->Render(e, out, aux, n, &enveloped);
  if (g < 0.0f) {
    b->limiter.Process(-g, out, n);
  } else {
    for (unsigned i = 0; i < n; ++i)
      out[i] *= g;
  }
  if (ag < 0.0f) {
    b->aux_limiter.Process(-ag, aux, n);
  } else {
    for (unsigned i = 0; i < n; ++i)
      aux[i] *= ag;
  }
  if (p->decay > 0.0f && !enveloped) {
    float attack = plaits::NoteToFrequency(e.note) * (float)n * 2.0f;
    float decay_tail;
    if (attack > 1.0f) attack = 1.0f;
    if (attack < 0.05f) attack = 0.05f;
    decay_tail = (20.0f * (float)n / 44100.0f) * stmlib::SemitonesToRatio(-72.0f * d + 12.0f * col) - short_decay;
    if (decay_tail < 0.0f) decay_tail = 0.0f;
    if (decay_tail > 1.0f) decay_tail = 1.0f;
    b->lpg_env.ProcessPing(attack, short_decay, decay_tail, col);
    b->lpg_out.Process(b->lpg_env.gain(), b->lpg_env.frequency(), b->lpg_env.hf_bleed(), out, n);
    b->lpg_aux.Process(b->lpg_env.gain(), b->lpg_env.frequency(), b->lpg_env.hf_bleed(), aux, n);
  }
}

/* ---- Elements Ominous ---- */
unsigned mi_elx_size(void) { return (unsigned)((sizeof(ElxOmin) + 7u) & ~7u); }

void mi_elx_init(void *mem) {
  ElxOmin *o = new (mem) ElxOmin();
  o->voice.Init();
  o->h[0] = o->h[1] = o->h[2] = o->carry = 0.0f;
  o->makeup = 1.0f;
  o->has_carry = 0;
  elements::Patch &p = o->patch;
  p.exciter_envelope_shape = 0.8f;
  p.exciter_bow_level = 0.0f;
  p.exciter_bow_timbre = 0.3f;
  p.exciter_blow_level = 1.0f;
  p.exciter_blow_meta = 0.5f;
  p.exciter_blow_timbre = 0.5f;
  p.exciter_strike_level = 0.8f;
  p.exciter_strike_meta = 0.5f;
  p.exciter_strike_timbre = 0.5f;
  p.exciter_signature = 0.5f;
  p.resonator_geometry = 0.3f;
  p.resonator_brightness = 0.5f;
  p.resonator_damping = 0.5f;
  p.resonator_position = 0.3f;
  p.resonator_modulation_frequency = 0.5f;
  p.resonator_modulation_offset = 0.1f;
  p.reverb_diffusion = 0.5f;
  p.reverb_lp = 0.5f;
  p.space = 0.0f;
  p.modulation_frequency = 0.5f;
}

void mi_elx_render(void *mem, const mi_elx_params_t *q, int gate, float *out, unsigned n) {
  static const float zero[elements::kMaxBlockSize] = {0};
  float raw[elements::kMaxBlockSize], sides[elements::kMaxBlockSize], half[elements::kMaxBlockSize];
  ElxOmin *o = (ElxOmin *)mem;
  elements::Patch &p = o->patch;
  unsigned i = 0, need, j;
  if (n > MI_ELX_MAX_BLOCK)
    n = MI_ELX_MAX_BLOCK;
  if (o->has_carry && n) {
    out[i++] = o->carry;
    o->has_carry = 0;
  }
  need = (n - i + 1u) / 2u;
  if (!need)
    return;
  p.exciter_blow_meta = q->ratio;
  p.exciter_strike_meta = q->ratio * 0.9f + 0.05f;
  p.exciter_blow_timbre = q->fm;
  p.exciter_strike_timbre = q->fm;
  p.exciter_bow_timbre = q->feedback;
  p.exciter_bow_level = q->detune;
  p.resonator_brightness = q->brightness + kElxCutoffLift > 1.0f ? 1.0f : q->brightness + kElxCutoffLift;
  p.resonator_geometry = q->shape;
  p.resonator_position = q->space;
  o->voice.Process(p, q->note + kElxTuneOffset, q->strength, gate != 0, zero, zero, raw, half, sides, need);
  {
    const float g1 = elx_shape_makeup(q->shape), dg = (g1 - o->makeup) / (float)need;
    float g = o->makeup;
    for (j = 0; j < need; j++) {
      g += dg;
      half[j] *= g;
    }
    o->makeup = g1;
  }
  for (j = 0; j < need; j++) {
    float x = half[j];
    float a = (9.0f * (o->h[1] + o->h[2]) - o->h[0] - x) * (1.0f / 16.0f);
    float b = o->h[2];
    o->h[0] = o->h[1];
    o->h[1] = o->h[2];
    o->h[2] = x;
    out[i++] = a;
    if (i < n) {
      out[i++] = b;
    } else {
      o->carry = b;
      o->has_carry = 1;
    }
  }
}

/* ---- Rings Part ---- */
unsigned mi_rgx_size(void) { return (unsigned)((sizeof(RgxInst) + 7u) & ~7u); }

void mi_rgx_init(void *mem) {
  RgxInst *r = new (mem) RgxInst();
  std::memset(r->reverb_buf, 0, sizeof(r->reverb_buf));
  r->part.Init(r->reverb_buf);
  r->part.set_model(rings::RESONATOR_MODEL_MODAL);
  r->part.set_polyphony(4);
  r->last_model = 0;
  r->last_poly = 4;
}

void mi_rgx_render(void *mem, const mi_rgx_params_t *p, float *out, float *aux, unsigned n) {
  static const float zero[MI_RGX_MAX_BLOCK] = {0};
  RgxInst *r = (RgxInst *)mem;
  rings::PerformanceState perf;
  rings::Patch patch;
  int mdl = p->model < 0 ? 0 : (p->model >= MI_RGX_COUNT ? MI_RGX_COUNT - 1 : p->model);
  int poly = p->poly <= 1 ? 1 : (p->poly <= 2 ? 2 : 4);
  if (n > MI_RGX_MAX_BLOCK)
    n = MI_RGX_MAX_BLOCK;
  if (mdl != r->last_model) {
    r->part.set_model((rings::ResonatorModel)mdl);
    r->last_model = mdl;
  }
  if (poly != r->last_poly) {
    r->part.set_polyphony(poly);
    r->last_poly = poly;
  }
  perf.strum = p->strum != 0;
  perf.internal_exciter = true;
  perf.internal_strum = false;
  perf.internal_note = false;
  perf.tonic = 12.0f;
  perf.note = p->note - 12.0f;
  perf.fm = 0.0f;
  perf.chord = (int32_t)(p->structure * (float)(rings::kNumChords - 1));
  patch.structure = p->structure;
  patch.brightness = p->brightness;
  patch.damping = p->damping;
  patch.position = p->position;
  r->part.Process(perf, patch, zero, out, aux, n);
}

/* ---- Braids MacroOscillator (2x OS 88.2 kHz -> 44.1 kHz, +188 pitch comp for 96 kHz LUTs) ---- */
unsigned mi_brx_size(void) { return (unsigned)((sizeof(BrxInst) + 7u) & ~7u); }

void mi_brx_init(void *mem) {
  BrxInst *b = new (mem) BrxInst();
  b->osc.Init();
  b->osc.set_shape(braids::MACRO_OSC_SHAPE_CSAW);
  b->jitter.Init();
  b->drift_rng = 0x6A09E667u;
  b->drift_lp = 0;
  b->prev_s = 0;
}

void mi_brx_render(void *mem, const mi_brx_params_t *p, int16_t *out, unsigned n) {
  static const uint8_t no_sync[24] = {0};
  int16_t os[24];
  BrxInst *b = (BrxInst *)mem;
  int sh = p->shape < 0 ? 0 : (p->shape >= (int)MI_BRX_NSHAPES ? (int)MI_BRX_NSHAPES - 1 : p->shape);
  int32_t pitch = (int32_t)p->pitch16 * 8 + 188;
  unsigned done = 0;
  if (p->drift > 0u) {
    b->drift_rng = b->drift_rng * 1664525u + 1013904223u;
    int32_t target = (int32_t)(b->drift_rng >> 16) - 32768;
    b->drift_lp += (target - b->drift_lp) >> 7;
    pitch += b->jitter.Render((int32_t)p->drift >> 2) + ((b->drift_lp * (int32_t)p->drift) >> 15);
  }
  if (pitch < 0) pitch = 0;
  if (pitch > 16383) pitch = 16383;
  b->osc.set_shape((braids::MacroOscillatorShape)sh);
  b->osc.set_pitch((int16_t)pitch);
  b->osc.set_parameters(p->timbre, p->color);
  if (p->strike)
    b->osc.Strike();
  while (done < n) {
    unsigned k = n - done;
    if (k > 12u) k = 12u;
    b->osc.Render(no_sync, os, k * 2u);
    for (unsigned i = 0; i < k; ++i) {
      int32_t s0 = os[i * 2u], s1 = os[i * 2u + 1u];
      int32_t y = (b->prev_s + 2 * s0 + s1) >> 2;
      b->prev_s = s1;
      out[done + i] = (int16_t)y;
    }
    done += k;
  }
}

}  // extern "C"
