/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * C++ bridge for Mutable Instruments Clouds, Beads, and Warps (MIT, Emilie Gillet). */
#include "mi_fx.h"

#include <string.h>
#include <math.h>
#include <new>

#include "clouds/dsp/granular_processor.h"
#include "beads/dsp/processor.h"
#include "beads/dsp/synth.h"
#include "warps/dsp/modulator.h"

static inline float mi_clampf(float x, float lo, float hi) {
  return x < lo ? lo : (x > hi ? hi : x);
}

static inline int32_t mi_clamp32(int32_t x, int32_t lo, int32_t hi) {
  return x < lo ? lo : (x > hi ? hi : x);
}

/* ============================================================================
 * 1. Mutable Instruments CLOUDS (4 modes: Granular / Stretch / Looper / Spectral)
 * ============================================================================ */
static uint8_t cld_large_buf[118784];
static uint8_t cld_small_buf[65536 - 128];
static clouds::GranularProcessor cld_proc;
static uint8_t cld_ready = 0;

extern "C" void mi_cld_init(void) {
  memset(cld_large_buf, 0, sizeof(cld_large_buf));
  memset(cld_small_buf, 0, sizeof(cld_small_buf));
  cld_proc.Init(cld_large_buf, sizeof(cld_large_buf),
                cld_small_buf, sizeof(cld_small_buf));
  cld_proc.set_playback_mode(clouds::PLAYBACK_MODE_GRANULAR);
  cld_proc.set_quality(0); /* Stereo 16-bit */
  cld_proc.Prepare();
  cld_ready = 1;
}

extern "C" void mi_cld_clear(void) {
  if (cld_ready) {
    cld_ready = 0;
  }
}

extern "C" void mi_cld_process(int32_t mode, const int32_t *in_mono,
                               int32_t *wet_mid, int32_t *wet_side, uint32_t n,
                               float pos, float size, float pitch_st,
                               float density, float texture, float feedback,
                               float reverb, int32_t freeze) {
  if (!cld_ready) {
    mi_cld_init();
  }
  clouds::PlaybackMode pm = static_cast<clouds::PlaybackMode>(
      mode < 0 ? 0 : (mode > 3 ? 3 : mode));
  if (cld_proc.playback_mode() != pm) {
    cld_proc.set_playback_mode(pm);
    cld_proc.Prepare();
  }

  clouds::Parameters *p = cld_proc.mutable_parameters();
  p->position = mi_clampf(pos, 0.0f, 1.0f);
  p->size = mi_clampf(size, 0.0f, 1.0f);
  p->pitch = mi_clampf(pitch_st, -24.0f, 24.0f);
  p->density = mi_clampf(density, 0.0f, 1.0f);
  p->texture = mi_clampf(texture, 0.0f, 1.0f);
  p->dry_wet = 1.0f; /* 100% wet send bus */
  p->stereo_spread = 0.72f;
  p->feedback = mi_clampf(feedback, 0.0f, 0.92f);
  p->reverb = mi_clampf(reverb, 0.0f, 1.0f);
  p->freeze = (freeze != 0);
  p->trigger = false;
  p->gate = false;
  p->granular.stereo_spread = 0.75f;

  uint32_t off = 0;
  while (off < n) {
    uint32_t chunk = n - off;
    if (chunk > 32u) chunk = 32u;
    clouds::ShortFrame in_f[32];
    clouds::ShortFrame out_f[32];
    for (uint32_t i = 0; i < chunk; ++i) {
      /* Scale Felucca send bus cleanly into Q15 with headroom */
      int32_t s = mi_clamp32(in_mono[off + i] >> 1, -32767, 32767);
      in_f[i].l = static_cast<short>(s);
      in_f[i].r = static_cast<short>(s);
    }
    cld_proc.Process(in_f, out_f, chunk);
    cld_proc.Prepare();
    for (uint32_t i = 0; i < chunk; ++i) {
      int32_t l = static_cast<int32_t>(out_f[i].l);
      int32_t r = static_cast<int32_t>(out_f[i].r);
      wet_mid[off + i] += (l + r) >> 1;
      wet_side[off + i] = (l - r) >> 1;
    }
    off += chunk;
  }
}

/* ============================================================================
 * 2. Mutable Instruments BEADS (4 media: Dirty Tape / Clean Tape / Vintage / Digital)
 * ============================================================================ */
static uint8_t bds_delay_1[512 * 1024];
static uint8_t bds_delay_2[256 * 1024];
static uint16_t bds_rev_buf[32768];
static beads::Processor bds_proc;
static uint8_t bds_ready = 0;
static int32_t bds_cur_media = -1;

extern "C" void mi_bds_init(void) {
  memset(bds_delay_1, 0, sizeof(bds_delay_1));
  memset(bds_delay_2, 0, sizeof(bds_delay_2));
  memset(bds_rev_buf, 0, sizeof(bds_rev_buf));
  uint8_t *bufs[3] = {
    bds_delay_1,
    bds_delay_1 + (256 * 1024),
    bds_delay_2
  };
  bds_proc.Init(bufs, bds_rev_buf);
  bds_proc.Configure(beads::Processor::MEDIA_DIGITAL, false);
  bds_cur_media = 3;
  bds_ready = 1;
}

extern "C" void mi_bds_clear(void) {
  if (bds_ready) {
    bds_ready = 0;
    bds_cur_media = -1;
  }
}

extern "C" void mi_bds_process(int32_t media, const int32_t *in_mono,
                               int32_t *wet_mid, int32_t *wet_side, uint32_t n,
                               float time_pos, float size, float shape,
                               float pitch_st, float density, float feedback,
                               float reverb, float rnd_spread, int32_t freeze) {
  if (!bds_ready) {
    mi_bds_init();
  }
  int32_t m = media < 0 ? 0 : (media > 3 ? 3 : media);
  if (m != bds_cur_media) {
    bds_proc.Configure(static_cast<beads::Processor::Media>(m), false);
    bds_cur_media = m;
  }

  beads::Parameters p;
  p.time.base = mi_clampf(time_pos, 0.0f, 1.0f);
  p.time.attenuverter = mi_clampf(rnd_spread * 0.45f, 0.0f, 0.85f);
  p.time.cv = 0.0f;
  p.time.has_cv = false;

  p.size.base = mi_clampf(size, 0.0f, 1.0f);
  p.size.attenuverter = mi_clampf(rnd_spread * 0.25f, 0.0f, 0.5f);
  p.size.cv = 0.0f;
  p.size.has_cv = false;

  p.shape.base = mi_clampf(shape, 0.0f, 1.0f);
  p.shape.attenuverter = 0.0f;
  p.shape.cv = 0.0f;
  p.shape.has_cv = false;

  p.pitch.base = mi_clampf(pitch_st, -24.0f, 24.0f);
  p.pitch.attenuverter = 0.0f;
  p.pitch.cv = 0.0f;
  p.pitch.has_cv = false;
  p.monophonic_mode = false;

  beads::ModulatedParameter dens;
  dens.base = mi_clampf(density, 0.0f, 1.0f);
  dens.cv = 0.0f;

  beads::Processor::MixParameters mp;
  mp.feedback = mi_clampf(feedback, 0.0f, 0.92f);
  mp.dry_wet = 1.0f; /* 100% wet send bus */
  mp.reverb_amount = mi_clampf(reverb, 0.0f, 1.0f);
  mp.output_gate = false;

  uint32_t off = 0;
  while (off < n) {
    uint32_t chunk = n - off;
    if (chunk > 32u) chunk = 32u;
    beads::FloatFrame in_f[32];
    beads::FloatFrame out_f[32];
    bool frz[32];
    for (uint32_t i = 0; i < chunk; ++i) {
      float s = mi_clampf(static_cast<float>(in_mono[off + i]) * (1.0f / 42000.0f), -1.0f, 1.0f);
      in_f[i].l = s;
      in_f[i].r = s;
      frz[i] = (freeze != 0);
    }
    bds_proc.Process(
        beads::SEED_BUTTON_STATE_LOCKED,
        NULL,
        frz,
        dens,
        p,
        mp,
        in_f,
        out_f,
        chunk);
    float out_gain = (m == 0) ? 31000.0f : 24000.0f;
    for (uint32_t i = 0; i < chunk; ++i) {
      int32_t l = mi_clamp32(static_cast<int32_t>(out_f[i].l * out_gain), -32767, 32767);
      int32_t r = mi_clamp32(static_cast<int32_t>(out_f[i].r * out_gain), -32767, 32767);
      wet_mid[off + i] += (l + r) >> 1;
      wet_side[off + i] = (l - r) >> 1;
    }
    off += chunk;
  }
}

/* ============================================================================
 * 3. Mutable Instruments WARPS (per-track Xmod + 20-Band Vocoder + Freq Shifter)
 * ============================================================================ */
static warps::Modulator wrp_mod[12];
static uint8_t wrp_init_flag[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

extern "C" void mi_wrp_reset(uint32_t ti) {
  if (ti >= 12u) return;
  wrp_mod[ti].Init(44100.0f);
  wrp_init_flag[ti] = 1;
}

extern "C" void mi_wrp_process(uint32_t ti, int32_t easter_egg, const int32_t *in_mono,
                               int32_t *out_mid, int32_t *out_side, uint32_t n,
                               float p_a, float p_b, float p_c, float note_midi) {
  if (ti >= 12u) return;
  if (!wrp_init_flag[ti]) {
    mi_wrp_reset(ti);
  }
  warps::Modulator &mod = wrp_mod[ti];
  warps::Parameters *p = mod.mutable_parameters();

  if (easter_egg) {
    mod.set_easter_egg(true);
    p->carrier_shape = 1; /* Internal quadrature oscillator shifts incoming track */
    p->frequency_shift_pot = mi_clampf(p_a, 0.0f, 1.0f);
    p->frequency_shift_cv = 0.0f;
    p->phase_shift = 0.0f;
    p->modulation_parameter = mi_clampf(p_b, 0.0f, 1.0f); /* Up/Down sideband mix */
    p->channel_drive[0] = mi_clampf(p_c * 0.85f, 0.0f, 0.90f); /* Feedback */
    p->channel_drive[1] = 1.0f; /* 100% wet (Felucca P_IMIX handles dry/wet) */
  } else {
    mod.set_easter_egg(false);
    p->modulation_algorithm = mi_clampf(p_a, 0.0f, 1.0f);
    p->modulation_parameter = mi_clampf(p_b, 0.0f, 1.0f);
    int32_t cs = static_cast<int32_t>(mi_clampf(p_c, 0.0f, 0.999f) * 4.0f);
    /* In Vocoder region (algo >= 0.72), always engage an internal carrier (Saw/Pulse/Noise)
     * if user left CARR at 0 so the 20-band vocoder works immediately! */
    if (p->modulation_algorithm >= 0.72f && cs == 0) {
      cs = 1;
    }
    p->carrier_shape = cs;
    p->channel_drive[0] = 0.75f;
    p->channel_drive[1] = 0.75f;
    p->note = mi_clampf(note_midi, 24.0f, 96.0f);
  }

  uint32_t off = 0;
  while (off < n) {
    uint32_t chunk = n - off;
    if (chunk > 32u) chunk = 32u;
    warps::ShortFrame in_f[32];
    warps::ShortFrame out_f[32];
    for (uint32_t i = 0; i < chunk; ++i) {
      int32_t s = mi_clamp32(in_mono[off + i], -32767, 32767);
      if (easter_egg) {
        /* Easter egg adds in.l + in.r when carrier_shape != 0, so put half on each */
        int32_t h = s >> 1;
        in_f[i].l = static_cast<short>(h);
        in_f[i].r = static_cast<short>(h);
      } else {
        /* Channel 0 = carrier (or self-mod / FM input when internal carrier active),
         * Channel 1 = modulator (the track signal) */
        in_f[i].l = (p->carrier_shape == 0) ? static_cast<short>(s) : static_cast<short>(s >> 3);
        in_f[i].r = static_cast<short>(s);
      }
    }
    mod.Process(in_f, out_f, chunk);
    for (uint32_t i = 0; i < chunk; ++i) {
      int32_t l = static_cast<int32_t>(out_f[i].l);
      int32_t r = static_cast<int32_t>(out_f[i].r);
      if (easter_egg) {
        out_mid[off + i] = (l + r) >> 1;
        out_side[off + i] = (l - r) >> 1;
      } else {
        out_mid[off + i] = l;
        out_side[off + i] = (l - r) >> 2;
      }
    }
    off += chunk;
  }
}

/* Dedicated 20-Band Vocoder instances with true dual-input carrier & modulator */
static warps::Modulator wrp_voc[4];
static uint8_t wrp_voc_ready[4] = {0, 0, 0, 0};

extern "C" void mi_wrp_vocoder_reset(uint32_t ti) {
  if (ti >= 4u) return;
  wrp_voc[ti].Init(44100.0f);
  wrp_voc_ready[ti] = 1;
}

extern "C" void mi_wrp_vocoder(uint32_t ti, const int32_t *carrier, const int32_t *modulator,
                               int32_t *out_l, int32_t *out_r, uint32_t n,
                               float release01, float formant01, float mod_gain, float car_gain) {
  if (ti >= 4u) return;
  if (!wrp_voc_ready[ti]) {
    mi_wrp_vocoder_reset(ti);
  }
  warps::Modulator &mod = wrp_voc[ti];
  warps::Parameters *p = mod.mutable_parameters();
  mod.set_easter_egg(false);
  p->carrier_shape = 0; /* External Carrier = in_f.l, External Modulator = in_f.r */
  p->modulation_algorithm = 0.76f + 0.23f * mi_clampf(release01, 0.0f, 1.0f);
  p->modulation_parameter = mi_clampf(formant01, 0.0f, 1.0f);
  p->channel_drive[0] = mi_clampf(car_gain, 0.0f, 1.0f);
  p->channel_drive[1] = mi_clampf(mod_gain, 0.0f, 1.0f);
  p->note = 60.0f;

  uint32_t off = 0;
  while (off < n) {
    uint32_t chunk = n - off;
    if (chunk > 32u) chunk = 32u;
    warps::ShortFrame in_f[32];
    warps::ShortFrame out_f[32];
    for (uint32_t i = 0; i < chunk; ++i) {
      in_f[i].l = static_cast<short>(mi_clamp32(carrier[off + i], -32767, 32767));
      in_f[i].r = static_cast<short>(mi_clamp32(modulator[off + i], -32767, 32767));
    }
    mod.Process(in_f, out_f, chunk);
    for (uint32_t i = 0; i < chunk; ++i) {
      int32_t l = static_cast<int32_t>(out_f[i].l);
      int32_t r = static_cast<int32_t>(out_f[i].r);
      out_l[off + i] = l;
      out_r[off + i] = (l - r) >> 2;
    }
    off += chunk;
  }
}

/* ============================================================================
 * 4. Mutable Instruments BEADS Hidden Wavetable Granular Synth (#39 BEADS)
 * ============================================================================ */
struct BdsVoiceInst {
  beads::WavetableVoice voice;
  beads::WavetableGranularPlayer grains;
  beads::TriggerGenerator trig;
};
static_assert(sizeof(BdsVoiceInst) <= MI_BSV_STRIDE, "MI_BSV_STRIDE too small for BdsVoiceInst");

static beads::Reverb bsv_rev[4];
static beads::Limiter bsv_lim[4];
static uint16_t bsv_rev_buf[4][32768];
static uint8_t bsv_rev_ready[4] = {0, 0, 0, 0};

extern "C" void mi_bsv_init(void *mem) {
  BdsVoiceInst *v = new (mem) BdsVoiceInst();
  v->voice.Init(44100.0f);
  v->grains.Init(44100.0f);
  v->trig.Init(44100.0f);
}

extern "C" void mi_bsv_render(void *mem, int32_t bank, int32_t res_mode,
                              float note_midi, float wave_pos, float g_size,
                              float g_shape, float g_dens, float g_wet,
                              int32_t freeze, float *out_l, float *out_r, uint32_t n) {
  BdsVoiceInst *v = static_cast<BdsVoiceInst *>(mem);
  static const int cont_shift[4] = { 4, 16, 7, 16 };
  static const int grain_shift[4] = { 4, 6, 7, 16 };
  int b = bank < 0 ? 0 : (bank >= static_cast<int>(beads::kNumBanks) ? static_cast<int>(beads::kNumBanks) - 1 : bank);
  int rm = res_mode < 0 ? 0 : (res_mode > 3 ? 3 : res_mode);

  /* kWavetableRootNote = 130.81 Hz = MIDI 48 (C3) */
  beads::Parameters p;
  p.time.base = mi_clampf(wave_pos, 0.0f, 1.0f);
  p.time.attenuverter = 0.08f;
  p.time.cv = 0.0f;
  p.time.has_cv = false;

  p.size.base = mi_clampf(g_size, 0.0f, 0.95f);
  p.size.attenuverter = 0.0f;
  p.size.cv = 0.0f;
  p.size.has_cv = false;

  p.shape.base = mi_clampf(g_shape, 0.0f, 1.0f);
  p.shape.attenuverter = 0.0f;
  p.shape.cv = 0.0f;
  p.shape.has_cv = false;

  p.pitch.base = mi_clampf(note_midi - 48.0f, -36.0f, 60.0f);
  p.pitch.attenuverter = 0.0f;
  p.pitch.cv = 0.0f;
  p.pitch.has_cv = false;
  p.monophonic_mode = false;

  float dry_w = (1.0f - g_wet) * (1.0f + g_wet) * 0.55f;
  float wet_w = g_wet * (2.0f - g_wet) * 0.95f;

  uint32_t off = 0;
  while (off < n) {
    uint32_t chunk = n - off;
    if (chunk > 32u) chunk = 32u;
    beads::FloatFrame buf[32];
    beads::TriggerGenerator::Output trigs[32];
    bool frz[32];
    for (uint32_t i = 0; i < chunk; ++i) {
      buf[i].l = 0.0f;
      buf[i].r = 0.0f;
      frz[i] = (freeze != 0);
    }
    v->voice.Render(b, cont_shift[rm], frz, p, buf, chunk);
    if (g_wet > 0.01f) {
      v->trig.Render(beads::SEED_BUTTON_STATE_LOCKED, NULL,
                     mi_clampf(g_dens, 0.0f, 1.0f), 0.0f, 0.0f, trigs, chunk);
      for (uint32_t i = 0; i < chunk; ++i) {
        beads::FloatFrame w;
        w.l = 0.0f;
        w.r = 0.0f;
        v->grains.Render(b, grain_shift[rm], trigs[i], frz[i], p, &w);
        out_l[off + i] = buf[i].l * dry_w + w.l * wet_w;
        out_r[off + i] = buf[i].r * dry_w + w.r * wet_w;
      }
    } else {
      for (uint32_t i = 0; i < chunk; ++i) {
        out_l[off + i] = buf[i].l * dry_w;
        out_r[off + i] = buf[i].r * dry_w;
      }
    }
    off += chunk;
  }
}

extern "C" void mi_bsv_rev_init(uint32_t part) {
  if (part >= 4u) return;
  memset(bsv_rev_buf[part], 0, sizeof(bsv_rev_buf[part]));
  bsv_rev[part].Init(bsv_rev_buf[part], 44100.0f);
  bsv_lim[part].Init(1.0f / (44100.0f * 6.0f), 0.9f);
  bsv_rev_ready[part] = 1;
}

extern "C" void mi_bsv_rev_process(uint32_t part, float rev_amt,
                                   float *io_l, float *io_r, uint32_t n) {
  if (part >= 4u) return;
  if (!bsv_rev_ready[part]) {
    mi_bsv_rev_init(part);
  }
  float rv = mi_clampf(rev_amt, 0.0f, 1.0f);
  bsv_rev[part].set_mix(rv * rv * 0.8f);
  bsv_rev[part].set_time(0.32f + 0.60f * rv * rv * rv);
  bsv_rev[part].set_lp(0.62f);

  uint32_t off = 0;
  while (off < n) {
    uint32_t chunk = n - off;
    if (chunk > 32u) chunk = 32u;
    beads::FloatFrame f[32];
    for (uint32_t i = 0; i < chunk; ++i) {
      f[i].l = io_l[off + i];
      f[i].r = io_r[off + i];
    }
    if (rv > 0.005f) {
      bsv_rev[part].Process(f, chunk);
    }
    bsv_lim[part].Process(f, chunk);
    for (uint32_t i = 0; i < chunk; ++i) {
      io_l[off + i] = f[i].l;
      io_r[off + i] = f[i].r;
    }
    off += chunk;
  }
}
