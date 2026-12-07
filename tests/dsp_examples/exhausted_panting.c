/* @felucca_meta {"name":"Exhausted Panting","source":"c","midi":true,"params":[{"idx":0,"name":"Breath Pitch","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Pace Rate","min":0.0,"max":1.0,"def":0.5,"cc":1},{"idx":2,"name":"Effort Voice","min":0.0,"max":1.0,"def":0.55,"cc":null},{"idx":3,"name":"Mouth Open","min":0.0,"max":1.0,"def":0.5,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.5f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x5A19D421u;

static float s_env = 0.0f;
static float s_cycle_ph = 0.0f;
static float s_vox_ph = 0.0f;
static float s_pink = 0.0f;
static FlSvf s_f1, s_f2, s_f3;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_env = 0.0f;
    s_cycle_ph = 0.0f;
    s_vox_ph = 0.0f;
    s_pink = 0.0f;
    s_f1.ic1 = s_f1.ic2 = 0.0f;
    s_f2.ic1 = s_f2.ic2 = 0.0f;
    s_f3.ic1 = s_f3.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        s_cycle_ph = 0.05f;
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float target = s_midi.gate ? fl_clamp(0.45f + 0.55f * s_midi.velocity + 0.2f * s_midi.aftertouch, 0.0f, 1.0f) : 0.0f;
    const float atk = 1.0f - fl_exp(-1.0f / (0.015f * s_sr));
    const float rel = 1.0f - fl_exp(-1.0f / (0.080f * s_sr));

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 3.0f + (s_params[0] - 0.5f) * 12.0f;
    const float vox_hz = fl_clamp(fl_midi_to_hz(note_eff) * 0.5f, 85.0f, 340.0f);
    const float pace_hz = fl_clamp(1.3f + s_params[1] * 2.8f + s_midi.mod_cc1 * 1.4f, 0.8f, 6.0f);
    const float effort = fl_clamp(s_params[2] + s_midi.aftertouch * 0.35f, 0.0f, 1.0f);
    const float open = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);

    const float cyc_inc = pace_hz / s_sr;

    for (int i = 0; i < nframes; i++) {
        s_env += (target - s_env) * ((target > s_env) ? atk : rel);
        if (s_env < 1e-6f && target == 0.0f) {
            s_env = 0.0f;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        s_cycle_ph += cyc_inc;
        if (s_cycle_ph >= 1.0f) s_cycle_ph -= 1.0f;

        /* 0..0.45: exhale ("haah"), 0.5..0.92: inhale ("hih") */
        int is_exhale = (s_cycle_ph < 0.48f);
        float sub = is_exhale ? (s_cycle_ph / 0.48f) : ((s_cycle_ph - 0.48f) / 0.52f);
        float pulse = fl_sin(sub * FL_PI);
        pulse = pulse * pulse;
        if (!is_exhale) pulse *= 0.68f;

        float n = fl_noise(&s_rng);
        s_pink = s_pink * 0.78f + n * 0.22f;

        s_vox_ph += (vox_hz * (is_exhale ? (1.0f - 0.12f * sub) : 1.15f)) / s_sr;
        if (s_vox_ph >= 1.0f) s_vox_ph -= 1.0f;
        float glottal = (2.0f * s_vox_ph - 1.0f) * (is_exhale ? 0.55f : 0.15f) * effort;

        float src = (s_pink * (0.75f + 0.35f * effort) + glottal) * pulse;

        float f1_hz = is_exhale ? (520.0f + open * 320.0f) : (720.0f + open * 360.0f);
        float f2_hz = is_exhale ? (1180.0f + open * 420.0f) : (1750.0f + open * 550.0f);
        float f3_hz = 2650.0f + open * 450.0f;

        float b1 = 0.0f, b2 = 0.0f, b3 = 0.0f;
        fl_svf_step(&s_f1, src, fl_svf_g(f1_hz, s_sr), 0.24f, 0, &b1, 0);
        fl_svf_step(&s_f2, src, fl_svf_g(f2_hz, s_sr), 0.28f, 0, &b2, 0);
        fl_svf_step(&s_f3, src, fl_svf_g(f3_hz, s_sr), 0.35f, 0, &b3, 0);

        float out = (b1 * 0.55f + b2 * 0.42f + b3 * 0.25f) * s_env;
        float lim = 0.72f * fl_tanh(out * 1.1f);
        outL[i] = lim;
        outR[i] = lim * 0.96f;
    }
}
