// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Felucca Unleashed Contributors
//
// Light Real-Time Neural DDSP Resonator & Waveshaper (RTNeural::ModelT + Hexagon NPU hook):
//   - Uses compile-time RTNeural::ModelT (RTNEURAL_STL=1) with ZERO JSON parsing and ZERO
//     audio-thread heap allocations.
//   - Thread-safe per-thread neural bank initialization for multi-worker polyphonic rendering.
//   - 8 clean-room calibrated timbre weight sets:
//       0: CELLO BOW, 1: NEURAL BRASS, 2: GLASS MARIMBA, 3: WARM MOOG,
//       4: VOCAL REED, 5: TABLA SKIN, 6: FM MORPH, 7: BIOMECH
//   - Lock-free atomic Hexagon NPU / LiteRT latent vector bridge for Android HexagonAiCompanion.

#ifndef RTNEURAL_STL
#define RTNEURAL_STL 1
#endif
#ifndef RTNEURAL_DEFAULT_ALIGNMENT
#define RTNEURAL_DEFAULT_ALIGNMENT 16
#endif

#include "RTNeural/RTNeural.h"
#include "../lote23/ul_v220_engines.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

constexpr uint32_t kNeuralModels = NRL_MODEL_N;
constexpr uint32_t kMaxParts = 8u;
constexpr uint32_t kWtCtrlN = UL_NEURAL_WT_CTRL_N;
constexpr uint32_t kWtSize  = UL_NEURAL_WT_SIZE;

using DDSPNet = RTNeural::ModelT<
    float, 6, 17,
    RTNeural::DenseT<float, 6, 16>,
    RTNeural::TanhActivationT<float, 16>,
    RTNeural::DenseT<float, 16, 17>,
    RTNeural::SigmoidActivationT<float, 17>
>;

using WaveNet = RTNeural::ModelT<
    float, 3, 1,
    RTNeural::DenseT<float, 3, 8>,
    RTNeural::TanhActivationT<float, 8>,
    RTNeural::DenseT<float, 8, 1>,
    RTNeural::TanhActivationT<float, 1>
>;

struct HexLatentAtomic {
    std::atomic<float>    latent[UL_NEURAL_LATENT_N];
    std::atomic<uint32_t> active;
};

static HexLatentAtomic g_hex_latents[kMaxParts];

struct NeuralWtSlot {
    float                 wt32[2][kWtCtrlN];
    float                 frame256[2][kWtSize];
    std::atomic<uint32_t> front_idx{0u};
    std::atomic<uint32_t> seq{0u};
    std::atomic<uint32_t> active{0u};
};

static NeuralWtSlot g_neural_wt[kMaxParts];

static void expand_wt32_catmull_rom(const float *wt32, float *out32, float *out256)
{
    float ctrl[kWtCtrlN];
    for (uint32_t k = 0u; k < kWtCtrlN; ++k) {
        float v = wt32[k];
        if (!std::isfinite(v) || v < -4.0f || v > 4.0f) {
            v = std::isfinite(v) ? (v < -4.0f ? -4.0f : 4.0f) : 0.0f;
        }
        ctrl[k] = v;
        if (out32 != nullptr)
            out32[k] = v;
    }

    float mean = 0.0f;
    for (uint32_t i = 0u; i < kWtSize; ++i) {
        float pos = static_cast<float>(i) * (static_cast<float>(kWtCtrlN) / static_cast<float>(kWtSize));
        uint32_t i1 = static_cast<uint32_t>(pos) & (kWtCtrlN - 1u);
        float t = pos - static_cast<float>(static_cast<uint32_t>(pos));
        float y0 = ctrl[(i1 + kWtCtrlN - 1u) & (kWtCtrlN - 1u)];
        float y1 = ctrl[i1];
        float y2 = ctrl[(i1 + 1u) & (kWtCtrlN - 1u)];
        float y3 = ctrl[(i1 + 2u) & (kWtCtrlN - 1u)];
        float t2 = t * t;
        float t3 = t2 * t;
        float v = 0.5f * ((2.0f * y1) + (-y0 + y2) * t +
                          (2.0f * y0 - 5.0f * y1 + 4.0f * y2 - y3) * t2 +
                          (-y0 + 3.0f * y1 - 3.0f * y2 + y3) * t3);
        out256[i] = v;
        mean += v;
    }

    mean /= static_cast<float>(kWtSize);
    float peak = 0.0f;
    for (uint32_t i = 0u; i < kWtSize; ++i) {
        float v = out256[i] - mean;
        out256[i] = v;
        float av = std::fabs(v);
        if (av > peak)
            peak = av;
    }

    if (peak > 1e-4f) {
        float inv = 1.0f / peak;
        for (uint32_t i = 0u; i < kWtSize; ++i)
            out256[i] *= inv;
    }
}

struct ModelSpec {
    float harm_base[16];     // Base harmonic profile (0..1)
    float morph_tilt[16];    // Morph axis sensitivity
    float form_center;       // Primary formant harmonic center (1..12)
    float form_width;        // Formant bandwidth
    float noise_base;        // Base noise exciter weight
    float wave_asym;         // Asymmetric waveshaper bias
    float wave_fold;         // Multi-knee / Bessel fold intensity
    float wave_gain;         // Output waveshaper gain
};

static const ModelSpec kSpecs[kNeuralModels] = {
    // 0: CELLO BOW — rich 1/k bowed string + woody chest resonance + gentle tube curve
    {
        { 0.96f, 0.78f, 0.62f, 0.48f, 0.36f, 0.28f, 0.22f, 0.16f,
          0.12f, 0.09f, 0.07f, 0.05f, 0.04f, 0.03f, 0.02f, 0.015f },
        { 0.05f, 0.15f, 0.28f, 0.36f, 0.42f, 0.40f, 0.35f, 0.28f,
          0.22f, 0.18f, 0.14f, 0.10f, 0.08f, 0.06f, 0.04f, 0.03f },
        3.2f, 2.2f, 0.14f, 0.22f, 0.10f, 1.15f
    },
    // 1: NEURAL BRASS — prominent mid harmonics + bright envelope flare + brass saturation
    {
        { 0.84f, 0.88f, 0.82f, 0.72f, 0.58f, 0.46f, 0.34f, 0.25f,
          0.18f, 0.13f, 0.09f, 0.06f, 0.04f, 0.03f, 0.02f, 0.015f },
        { -0.1f, 0.12f, 0.32f, 0.48f, 0.55f, 0.52f, 0.46f, 0.38f,
          0.30f, 0.24f, 0.18f, 0.14f, 0.10f, 0.08f, 0.06f, 0.04f },
        5.0f, 2.4f, 0.10f, 0.12f, 0.24f, 1.25f
    },
    // 2: GLASS MARIMBA — sparse modal bar (1, 4, 10) + clean transparent transfer
    {
        { 0.98f, 0.14f, 0.18f, 0.72f, 0.10f, 0.12f, 0.08f, 0.14f,
          0.09f, 0.46f, 0.06f, 0.05f, 0.04f, 0.08f, 0.03f, 0.02f },
        { 0.00f, 0.26f, 0.22f, 0.18f, 0.24f, 0.18f, 0.28f, 0.14f,
          0.22f, 0.34f, 0.16f, 0.12f, 0.10f, 0.14f, 0.08f, 0.06f },
        4.0f, 1.4f, 0.08f, 0.04f, 0.06f, 1.05f
    },
    // 3: WARM MOOG — dense 1/k sawtooth ladder profile + saturated transistor knee
    {
        { 0.96f, 0.68f, 0.52f, 0.42f, 0.34f, 0.28f, 0.24f, 0.20f,
          0.17f, 0.14f, 0.12f, 0.10f, 0.08f, 0.07f, 0.06f, 0.05f },
        { -0.1f, 0.08f, 0.20f, 0.32f, 0.40f, 0.44f, 0.46f, 0.44f,
          0.40f, 0.36f, 0.32f, 0.28f, 0.24f, 0.20f, 0.16f, 0.12f },
        2.5f, 2.8f, 0.06f, 0.18f, 0.18f, 1.32f
    },
    // 4: VOCAL REED — odd-harmonic clarinet/vocal formant peaks + breath noise
    {
        { 0.90f, 0.24f, 0.78f, 0.28f, 0.62f, 0.22f, 0.48f, 0.20f,
          0.34f, 0.14f, 0.22f, 0.10f, 0.14f, 0.06f, 0.09f, 0.04f },
        { 0.00f, 0.44f, 0.14f, 0.48f, 0.22f, 0.42f, 0.34f, 0.36f,
          0.28f, 0.30f, 0.22f, 0.20f, 0.16f, 0.14f, 0.10f, 0.08f },
        6.2f, 1.9f, 0.22f, 0.34f, 0.16f, 1.18f
    },
    // 5: TABLA SKIN — pitched membrane partials + transient skin snap
    {
        { 0.94f, 0.66f, 0.56f, 0.24f, 0.48f, 0.18f, 0.16f, 0.36f,
          0.12f, 0.10f, 0.22f, 0.08f, 0.07f, 0.12f, 0.05f, 0.04f },
        { -0.1f, 0.24f, 0.36f, 0.28f, 0.42f, 0.30f, 0.26f, 0.38f,
          0.22f, 0.18f, 0.26f, 0.14f, 0.12f, 0.16f, 0.10f, 0.08f },
        3.8f, 2.0f, 0.28f, 0.26f, 0.28f, 1.24f
    },
    // 6: FM MORPH — Bessel sideband clusters shifting with latent morph + fold wave
    {
        { 0.76f, 0.54f, 0.68f, 0.42f, 0.58f, 0.64f, 0.36f, 0.48f,
          0.42f, 0.28f, 0.32f, 0.22f, 0.18f, 0.14f, 0.11f, 0.08f },
        { -0.3f, -0.1f, 0.28f, 0.46f, 0.32f, -0.2f, 0.54f, 0.60f,
          0.48f, 0.38f, 0.44f, 0.36f, 0.28f, 0.24f, 0.20f, 0.16f },
        7.4f, 2.2f, 0.12f, 0.08f, 0.68f, 1.22f
    },
    // 7: BIOMECH — dense resonant formant clusters + industrial neural grit
    {
        { 0.86f, 0.44f, 0.74f, 0.66f, 0.32f, 0.58f, 0.68f, 0.42f,
          0.26f, 0.48f, 0.52f, 0.30f, 0.22f, 0.32f, 0.24f, 0.16f },
        { -0.2f, 0.34f, 0.18f, -0.2f, 0.52f, 0.46f, 0.28f, 0.54f,
          0.48f, 0.36f, 0.42f, 0.46f, 0.38f, 0.30f, 0.26f, 0.22f },
        8.5f, 2.6f, 0.26f, 0.28f, 0.82f, 1.35f
    },
    // 8: NEUR-WT — balanced harmonic bank for anti-aliased morphing with 256-pt SIREN wavetable
    {
        { 0.92f, 0.72f, 0.56f, 0.44f, 0.34f, 0.26f, 0.20f, 0.16f,
          0.13f, 0.10f, 0.08f, 0.06f, 0.05f, 0.04f, 0.03f, 0.02f },
        { -0.15f, 0.18f, 0.34f, 0.42f, 0.38f, 0.32f, 0.28f, 0.24f,
          0.20f, 0.18f, 0.15f, 0.12f, 0.10f, 0.08f, 0.06f, 0.04f },
        4.4f, 2.4f, 0.10f, 0.14f, 0.22f, 1.18f
    },
    // 9: DDSP-PERC — sparse resonant modal-bank profile + crisp transient noise exciter
    {
        { 0.96f, 0.28f, 0.68f, 0.18f, 0.54f, 0.42f, 0.14f, 0.46f,
          0.12f, 0.34f, 0.10f, 0.26f, 0.08f, 0.18f, 0.06f, 0.12f },
        { 0.00f, 0.36f, 0.18f, 0.44f, 0.22f, 0.38f, 0.30f, 0.26f,
          0.34f, 0.20f, 0.28f, 0.16f, 0.22f, 0.14f, 0.16f, 0.10f },
        5.6f, 1.8f, 0.32f, 0.16f, 0.34f, 1.24f
    }
};

static inline float logit_clamp(float p)
{
    float c = p < 0.02f ? 0.02f : (p > 0.98f ? 0.98f : p);
    return std::log(c / (1.0f - c));
}

static void init_ddsp_net(uint32_t m, DDSPNet &net)
{
    const ModelSpec &sp = kSpecs[m % kNeuralModels];

    // Layer 0: DenseT<float, 6, 16>
    // Inputs: [0]=pitch_norm, [1]=morph01, [2]=res01, [3]=bright01, [4]=env01, [5]=hex_latent
    std::vector<std::vector<float>> w1(16, std::vector<float>(6, 0.0f));
    std::vector<float> b1(16, 0.0f);

    for (int h = 0; h < 16; ++h) {
        float hf = static_cast<float>(h + 1);
        // Neuron h encodes harmonic/formant basis features across inputs
        w1[h][0] = -0.35f * (hf / 16.0f);                                // Pitch damping on upper partials
        w1[h][1] = 1.45f * std::cos(hf * 0.42f + static_cast<float>(m)); // Morph spectral wave
        w1[h][2] = 1.30f * std::exp(-0.18f * (hf - sp.form_center) * (hf - sp.form_center) / sp.form_width);
        w1[h][3] = 1.15f * ((hf - 3.5f) / 12.5f);                        // Brightness tilt
        w1[h][4] = 0.85f * (0.35f + 0.65f * (hf / 16.0f));               // Envelope harmonic opening
        w1[h][5] = 1.25f * std::sin(hf * 0.55f + static_cast<float>(m) * 0.7f); // Hexagon NPU latent axis
        b1[h]    = -0.30f + 0.15f * std::sin(hf * 0.31f);
    }

    // Layer 2: DenseT<float, 16, 17>
    std::vector<std::vector<float>> w2(17, std::vector<float>(16, 0.0f));
    std::vector<float> b2(17, 0.0f);

    for (int out_i = 0; out_i < 16; ++out_i) {
        float base_p = sp.harm_base[out_i];
        b2[out_i] = logit_clamp(base_p);
        for (int hid = 0; hid < 16; ++hid) {
            float d = static_cast<float>(out_i - hid);
            float kernel = std::exp(-0.28f * d * d);
            w2[out_i][hid] = (0.65f * kernel + 0.25f * sp.morph_tilt[out_i]) * 0.85f;
        }
        // Reinforce local harmonic neuron connection
        w2[out_i][out_i] += 0.95f + 0.55f * sp.morph_tilt[out_i];
    }

    // Output 16: filtered noise mix ratio
    b2[16] = logit_clamp(sp.noise_base);
    for (int hid = 0; hid < 16; ++hid) {
        w2[16][hid] = (hid >= 10) ? 0.24f : -0.06f;
    }

    net.get<0>().setWeights(w1);
    net.get<0>().setBias(b1.data());
    net.get<2>().setWeights(w2);
    net.get<2>().setBias(b2.data());
    net.reset();
}

static void init_wave_net(uint32_t m, WaveNet &net)
{
    const ModelSpec &sp = kSpecs[m % kNeuralModels];

    // Layer 0: DenseT<float, 3, 8>
    // Inputs: [0]=x_audio, [1]=morph/hex bias, [2]=drive_norm
    std::vector<std::vector<float>> w1(8, std::vector<float>(3, 0.0f));
    std::vector<float> b1(8, 0.0f);

    static const float kSigns[8] = { 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f };
    static const float kOffsets[8] = { 0.0f, 0.15f, -0.35f, 0.35f, -0.75f, 0.75f, -1.20f, 1.20f };

    for (int h = 0; h < 8; ++h) {
        float slope = 1.05f + 0.45f * static_cast<float>(h / 2) * (0.4f + sp.wave_fold);
        w1[h][0] = kSigns[h] * slope;
        w1[h][1] = 0.22f * sp.wave_asym * kSigns[h];
        w1[h][2] = 0.28f * (0.3f + 0.7f * sp.wave_fold) * kSigns[h];
        b1[h]    = kOffsets[h] * (0.35f + 0.65f * sp.wave_fold) + sp.wave_asym * 0.18f;
    }

    // Layer 2: DenseT<float, 8, 1>
    std::vector<std::vector<float>> w2(1, std::vector<float>(8, 0.0f));
    std::vector<float> b2(1, 0.0f);

    for (int h = 0; h < 8; ++h) {
        float weight = (h < 2) ? 0.58f : ((h < 4) ? (0.32f * (0.5f + sp.wave_fold)) : (0.28f * sp.wave_fold));
        w2[0][h] = kSigns[h] * weight * sp.wave_gain;
    }
    b2[0] = 0.0f;

    net.get<0>().setWeights(w1);
    net.get<0>().setBias(b1.data());
    net.get<2>().setWeights(w2);
    net.get<2>().setBias(b2.data());
    net.reset();
}

struct NeuralThreadBank {
    DDSPNet ddsp[kNeuralModels];
    WaveNet wave[kNeuralModels];
    bool    initialized = false;

    void ensure_init()
    {
        if (initialized)
            return;
        for (uint32_t m = 0u; m < kNeuralModels; ++m) {
            init_ddsp_net(m, ddsp[m]);
            init_wave_net(m, wave[m]);
        }
        initialized = true;
    }
};

static inline NeuralThreadBank &thread_bank()
{
    thread_local NeuralThreadBank bank;
    bank.ensure_init();
    return bank;
}

} // namespace

extern "C" {

void ul_neural_ddsp_step(uint32_t model_id, const float *in_ctrl6, float x_audio,
                         float *out_harm16, float *out_noise_amt, float *out_wave_sample)
{
    NeuralThreadBank &bank = thread_bank();
    uint32_t m = model_id % kNeuralModels;

    if ((out_harm16 != nullptr || out_noise_amt != nullptr) && in_ctrl6 != nullptr) {
        float ctrl[6];
        for (int i = 0; i < 6; ++i) {
            float v = in_ctrl6[i];
            if (!(v >= -4.0f && v <= 4.0f)) v = 0.0f;
            ctrl[i] = v;
        }
        bank.ddsp[m].forward(ctrl);
        const float *outs = bank.ddsp[m].getOutputs();
        if (out_harm16 != nullptr) {
            for (int h = 0; h < 16; ++h) {
                float y = outs[h];
                if (!(y >= 0.0f && y <= 1.0f)) y = 0.0f;
                out_harm16[h] = y;
            }
        }
        if (out_noise_amt != nullptr) {
            float n = outs[16];
            if (!(n >= 0.0f && n <= 1.0f)) n = 0.0f;
            *out_noise_amt = n;
        }
    }

    if (out_wave_sample != nullptr) {
        float morph = in_ctrl6 ? in_ctrl6[1] : 0.5f;
        float hex   = in_ctrl6 ? in_ctrl6[5] : 0.0f;
        float drv   = in_ctrl6 ? in_ctrl6[2] : 0.35f;
        if (!(x_audio >= -8.0f && x_audio <= 8.0f)) x_audio = 0.0f;
        float win[3] = {
            x_audio,
            (morph * 2.0f - 1.0f) + 0.35f * hex,
            drv * 2.0f - 1.0f
        };
        float y = bank.wave[m].forward(win);
        // Zero-input DC offset compensation so static bias never leaks DC
        float z_in[3] = { 0.0f, win[1], win[2] };
        float dc0 = bank.wave[m].forward(z_in);
        float out = y - dc0;
        if (!(out >= -2.0f && out <= 2.0f)) out = 0.0f;
        *out_wave_sample = out;
    }
}

void ul_neural_set_hexagon_latent(uint32_t part, const float *latent4, uint32_t active)
{
    uint32_t p = part % kMaxParts;
    if (latent4 != nullptr) {
        for (uint32_t k = 0u; k < UL_NEURAL_LATENT_N; ++k) {
            float v = latent4[k];
            if (!(v >= -2.0f && v <= 2.0f)) v = 0.0f;
            g_hex_latents[p].latent[k].store(v, std::memory_order_relaxed);
        }
    }
    g_hex_latents[p].active.store(active ? 1u : 0u, std::memory_order_release);
}

void ul_neural_get_hexagon_latent(uint32_t part, float *out_latent4, uint32_t *out_active)
{
    uint32_t p = part % kMaxParts;
    uint32_t act = g_hex_latents[p].active.load(std::memory_order_acquire);
    if (out_latent4 != nullptr) {
        for (uint32_t k = 0u; k < UL_NEURAL_LATENT_N; ++k)
            out_latent4[k] = g_hex_latents[p].latent[k].load(std::memory_order_relaxed);
    }
    if (out_active != nullptr)
        *out_active = act;
}

void ul_neural_eval_curve(uint32_t model_id, float morph, float drive,
                          const float *latent4, float *out_curve33)
{
    if (out_curve33 == nullptr)
        return;
    float hex = latent4 ? latent4[0] : 0.0f;
    float ctrl[6] = { 0.0f, morph, drive, 0.6f, 0.8f, hex };
    float gain = 0.90f + 2.20f * (drive < 0.0f ? 0.0f : (drive > 1.0f ? 1.0f : drive));
    for (uint32_t i = 0u; i < UL_NEURAL_CURVE_N; ++i) {
        float x = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(UL_NEURAL_CURVE_N - 1u);
        float y = 0.0f;
        ul_neural_ddsp_step(model_id, ctrl, x * gain, nullptr, nullptr, &y);
        out_curve33[i] = y;
    }
}

void ul_neural_set_wt32(uint32_t part, const float *wt32, uint32_t active)
{
    uint32_t p = part % kMaxParts;
    NeuralWtSlot &slot = g_neural_wt[p];
    if (wt32 != nullptr) {
        uint32_t cur = slot.front_idx.load(std::memory_order_relaxed) & 1u;
        uint32_t back = cur ^ 1u;
        expand_wt32_catmull_rom(wt32, slot.wt32[back], slot.frame256[back]);
        std::atomic_thread_fence(std::memory_order_release);
        slot.front_idx.store(back, std::memory_order_release);
        slot.seq.fetch_add(1u, std::memory_order_release);
    }
    slot.active.store(active ? 1u : 0u, std::memory_order_release);
}

void ul_neural_get_wt32(uint32_t part, float *out32, uint32_t *out_active)
{
    uint32_t p = part % kMaxParts;
    const NeuralWtSlot &slot = g_neural_wt[p];
    uint32_t act = slot.active.load(std::memory_order_acquire);
    if (out32 != nullptr) {
        uint32_t s1 = slot.seq.load(std::memory_order_acquire);
        for (int attempt = 0; attempt < 4; ++attempt) {
            uint32_t front = slot.front_idx.load(std::memory_order_acquire) & 1u;
            for (uint32_t k = 0u; k < kWtCtrlN; ++k)
                out32[k] = slot.wt32[front][k];
            std::atomic_thread_fence(std::memory_order_acquire);
            uint32_t s2 = slot.seq.load(std::memory_order_acquire);
            if (s1 == s2)
                break;
            s1 = s2;
        }
    }
    if (out_active != nullptr)
        *out_active = act;
}

void ul_neural_get_wt256(uint32_t part, float *out256, uint32_t *out_active)
{
    uint32_t p = part % kMaxParts;
    const NeuralWtSlot &slot = g_neural_wt[p];
    uint32_t act = slot.active.load(std::memory_order_acquire);
    if (out256 != nullptr) {
        uint32_t s1 = slot.seq.load(std::memory_order_acquire);
        for (int attempt = 0; attempt < 4; ++attempt) {
            uint32_t front = slot.front_idx.load(std::memory_order_acquire) & 1u;
            for (uint32_t i = 0u; i < kWtSize; ++i)
                out256[i] = slot.frame256[front][i];
            std::atomic_thread_fence(std::memory_order_acquire);
            uint32_t s2 = slot.seq.load(std::memory_order_acquire);
            if (s1 == s2)
                break;
            s1 = s2;
        }
    }
    if (out_active != nullptr)
        *out_active = act;
}

void mi_v220_bind_neural(ul_v220_neural_hooks_t *h)
{
    if (!h)
        return;
    h->ddsp_step = ul_neural_ddsp_step;
    h->set_hex_latent = ul_neural_set_hexagon_latent;
    h->get_hex_latent = ul_neural_get_hexagon_latent;
    h->eval_curve = ul_neural_eval_curve;
    h->set_wt32 = ul_neural_set_wt32;
    h->get_wt32 = ul_neural_get_wt32;
    h->get_wt256 = ul_neural_get_wt256;
}

} // extern "C"
