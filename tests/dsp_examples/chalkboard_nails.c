/* @felucca_meta {"name":"Chalkboard Nails","source":"c","midi":true,"params":[{"idx":0,"name":"Scrape Pitch","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Pressure Slip","min":0.0,"max":1.0,"def":0.55,"cc":1},{"idx":2,"name":"Slate Grit","min":0.0,"max":1.0,"def":0.45,"cc":null},{"idx":3,"name":"Resonance Bite","min":0.0,"max":1.0,"def":0.6,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.55f, 0.45f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x2F9E81A5u;

static float s_env = 0.0f;
static float s_slip_ph = 0.0f;
static FlSvf s_m1, s_m2, s_m3;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_env = 0.0f;
    s_slip_ph = 0.0f;
    s_m1.ic1 = s_m1.ic2 = 0.0f;
    s_m2.ic1 = s_m2.ic2 = 0.0f;
    s_m3.ic1 = s_m3.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float target = s_midi.gate ? fl_clamp(0.40f + 0.60f * s_midi.velocity + 0.25f * s_midi.aftertouch, 0.0f, 1.0f) : 0.0f;
    const float atk = 1.0f - fl_exp(-1.0f / (0.012f * s_sr));
    const float rel = 1.0f - fl_exp(-1.0f / (0.045f * s_sr));

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 16.0f;
    const float pitch_mul = fl_clamp(fl_midi_to_hz(note_eff) / 261.63f, 0.45f, 2.2f);
    const float pressure = fl_clamp(s_params[1] + s_midi.mod_cc1 * 0.35f + s_midi.aftertouch * 0.25f, 0.05f, 1.0f);
    const float grit = s_params[2];
    const float bite = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.05f, 1.0f);

    const float f1 = fl_min(2150.0f * pitch_mul, s_sr * 0.41f);
    const float f2 = fl_min(3420.0f * pitch_mul, s_sr * 0.42f);
    const float f3 = fl_min(5180.0f * pitch_mul, s_sr * 0.43f);
    const float k_q = 0.08f + (1.0f - bite) * 0.14f;
    const float g1 = fl_svf_g(f1, s_sr);
    const float g2 = fl_svf_g(f2, s_sr);
    const float g3 = fl_svf_g(f3, s_sr);
    const float slip_base = 35.0f + pressure * 65.0f;

    for (int i = 0; i < nframes; i++) {
        s_env += (target - s_env) * ((target > s_env) ? atk : rel);
        if (s_env < 1e-6f && target == 0.0f) {
            s_env = 0.0f;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        float n = fl_noise(&s_rng);
        float slip_hz = slip_base * (1.0f + 0.35f * n * grit);
        s_slip_ph += slip_hz / s_sr;
        if (s_slip_ph >= 1.0f) s_slip_ph -= 1.0f;

        /* Nonlinear stick-slip friction wave */
        float saw = 2.0f * s_slip_ph - 1.0f;
        float stick_slip = fl_tanh(saw * (2.5f + 4.0f * pressure)) - saw * 0.4f;
        float exc = (stick_slip * 0.65f + n * (0.22f + 0.38f * grit)) * s_env;

        float b1 = 0.0f, b2 = 0.0f, b3 = 0.0f;
        fl_svf_step(&s_m1, exc, g1, k_q, 0, &b1, 0);
        fl_svf_step(&s_m2, exc, g2, k_q * 1.15f, 0, &b2, 0);
        fl_svf_step(&s_m3, exc, g3, k_q * 1.3f, 0, &b3, 0);

        float sumL = b1 * 0.24f + b2 * 0.20f + b3 * 0.14f + n * grit * 0.05f * s_env;
        float sumR = b1 * 0.22f + b2 * 0.22f + b3 * 0.15f + n * grit * 0.05f * s_env;
        outL[i] = 0.65f * fl_tanh(sumL * 1.2f);
        outR[i] = 0.65f * fl_tanh(sumR * 1.2f);
    }
}
