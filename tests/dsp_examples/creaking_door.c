/* @felucca_meta {"name":"Creaking Door Hinge","source":"c","midi":true,"params":[{"idx":0,"name":"Hinge Pitch","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Swing Speed","min":0.0,"max":1.0,"def":0.45,"cc":1},{"idx":2,"name":"Rust Friction","min":0.0,"max":1.0,"def":0.55,"cc":null},{"idx":3,"name":"Wood Body","min":0.0,"max":1.0,"def":0.5,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.45f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x8C3D2719u;

static float s_env = 0.0f;
static float s_slip_ph = 0.0f;
static float s_swing_ph = 0.0f;
static FlSvf s_r1, s_r2, s_r3;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_env = 0.0f;
    s_slip_ph = 0.0f;
    s_swing_ph = 0.0f;
    s_r1.ic1 = s_r1.ic2 = 0.0f;
    s_r2.ic1 = s_r2.ic2 = 0.0f;
    s_r3.ic1 = s_r3.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        s_swing_ph = 0.0f;
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float target = s_midi.gate ? fl_clamp(0.45f + 0.55f * s_midi.velocity, 0.0f, 1.0f) : 0.0f;
    const float atk = 1.0f - fl_exp(-1.0f / (0.018f * s_sr));
    const float rel = 1.0f - fl_exp(-1.0f / (0.090f * s_sr));

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 5.0f + (s_params[0] - 0.5f) * 16.0f;
    const float mul = fl_clamp(fl_midi_to_hz(note_eff) / 261.63f, 0.4f, 2.5f);
    const float swing_rate = fl_clamp(0.45f + s_params[1] * 1.4f + s_midi.mod_cc1 * 1.2f + s_midi.aftertouch * 0.8f, 0.2f, 4.0f);
    const float rust = s_params[2];
    const float body = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);

    const float g1 = fl_svf_g(fl_min(290.0f * mul, s_sr * 0.40f), s_sr);
    const float g2 = fl_svf_g(fl_min(740.0f * mul, s_sr * 0.41f), s_sr);
    const float g3 = fl_svf_g(fl_min(1760.0f * mul, s_sr * 0.42f), s_sr);

    for (int i = 0; i < nframes; i++) {
        s_env += (target - s_env) * ((target > s_env) ? atk : rel);
        if (s_env < 1e-6f && target == 0.0f) {
            s_env = 0.0f;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        s_swing_ph += swing_rate / s_sr;
        if (s_swing_ph >= 1.0f) s_swing_ph -= 1.0f;

        /* Organic door swing velocity contour -> stick-slip impulse train */
        float arc = fl_sin(s_swing_ph * FL_TAU);
        float vel = 0.15f + 0.85f * fl_abs(arc);
        float slip_hz = (12.0f + 95.0f * vel * (0.4f + 0.8f * s_params[1])) * (1.0f + 0.22f * s_midi.pitch_bend);
        slip_hz = fl_clamp(slip_hz, 6.0f, 240.0f);

        s_slip_ph += slip_hz / s_sr;
        float imp = 0.0f;
        if (s_slip_ph >= 1.0f) {
            s_slip_ph -= 1.0f;
            imp = (0.7f + 0.3f * fl_rand01(&s_rng)) * (0.55f + 0.45f * rust);
        }
        float exc = (imp * 3.2f + fl_noise(&s_rng) * 0.06f * rust) * s_env * (0.4f + 0.6f * vel);

        float b1 = 0.0f, b2 = 0.0f, b3 = 0.0f;
        fl_svf_step(&s_r1, exc, g1, 0.12f, 0, &b1, 0);
        fl_svf_step(&s_r2, exc, g2, 0.10f, 0, &b2, 0);
        fl_svf_step(&s_r3, exc, g3, 0.16f, 0, &b3, 0);

        float sig = b1 * (0.42f + 0.25f * body) + b2 * 0.34f + b3 * (0.20f + 0.22f * rust);
        float lim = 0.72f * fl_tanh(sig * 0.85f);
        outL[i] = lim;
        outR[i] = lim * 0.94f;
    }
}
