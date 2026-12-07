/* @felucca_meta {"name":"Tin Roof Rain","source":"c","midi":true,"params":[{"idx":0,"name":"Roof Pitch","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Rain Density","min":0.0,"max":1.0,"def":0.55,"cc":1},{"idx":2,"name":"Roof Wash","min":0.0,"max":1.0,"def":0.45,"cc":null},{"idx":3,"name":"Tin Ring","min":0.0,"max":1.0,"def":0.5,"cc":74}]} */
#include "fl_dsp_common.h"

#define MAX_DROPS 6

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.55f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x517CC1B7u;

static float s_env = 0.0f;
static FlReson s_drops[MAX_DROPS];
static float s_drop_cw[MAX_DROPS], s_drop_sw[MAX_DROPS], s_drop_dec[MAX_DROPS], s_drop_pan[MAX_DROPS];
static int s_next_drop = 0;
static FlSvf s_wash;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_env = 0.0f;
    s_next_drop = 0;
    for (int i = 0; i < MAX_DROPS; i++) {
        s_drops[i].re = s_drops[i].im = 0.0f;
        s_drop_cw[i] = 1.0f;
        s_drop_sw[i] = 0.0f;
        s_drop_dec[i] = 0.99f;
        s_drop_pan[i] = 0.5f;
    }
    s_wash.ic1 = s_wash.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

static void _spawn_drop(float base_hz, float ring, float amp) {
    int idx = s_next_drop;
    s_next_drop = (s_next_drop + 1) % MAX_DROPS;
    float fc = fl_clamp(base_hz * (0.75f + 1.35f * fl_rand01(&s_rng)), 350.0f, s_sr * 0.42f);
    float w = FL_TAU * fc / s_sr;
    fl_sincos_unit(w, &s_drop_sw[idx], &s_drop_cw[idx]);
    float tau = 0.012f + ring * 0.055f * (0.6f + 0.8f * fl_rand01(&s_rng));
    s_drop_dec[idx] = fl_exp(-1.0f / (tau * s_sr));
    s_drop_pan[idx] = 0.15f + 0.70f * fl_rand01(&s_rng);
    s_drops[idx].re += amp;
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 16.0f;
        const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 2.4f, 450.0f, 4200.0f);
        _spawn_drop(base_hz, s_params[3], 0.35f * fl_clamp(s_midi.velocity, 0.2f, 1.0f));
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float target = s_midi.gate ? fl_clamp(0.40f + 0.60f * s_midi.velocity + 0.25f * s_midi.aftertouch, 0.0f, 1.0f) : 0.0f;
    const float atk = 1.0f - fl_exp(-1.0f / (0.040f * s_sr));
    const float rel = 1.0f - fl_exp(-1.0f / (0.160f * s_sr));

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 16.0f;
    const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 2.4f, 450.0f, 4200.0f);
    const float density = fl_clamp(s_params[1] + s_midi.mod_cc1 * 0.4f + s_midi.aftertouch * 0.3f, 0.05f, 1.0f);
    const float wash_lvl = s_params[2];
    const float ring = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);
    const float drop_prob = (6.0f + density * 54.0f) / s_sr;
    const float g_wash = fl_svf_g(1500.0f + ring * 2200.0f, s_sr);

    for (int i = 0; i < nframes; i++) {
        s_env += (target - s_env) * ((target > s_env) ? atk : rel);

        if (s_env > 0.02f && fl_rand01(&s_rng) < drop_prob * s_env) {
            _spawn_drop(base_hz, ring, (0.14f + 0.22f * fl_rand01(&s_rng)) * s_env);
        }

        float n = fl_noise(&s_rng);
        float bp_w = 0.0f;
        fl_svf_step(&s_wash, n * s_env, g_wash, 0.65f, 0, &bp_w, 0);
        float wash = bp_w * (0.10f + 0.22f * wash_lvl);

        float sumL = wash, sumR = wash;
        for (int d = 0; d < MAX_DROPS; d++) {
            float y = fl_reson_step(&s_drops[d], 0.0f, s_drop_cw[d], s_drop_sw[d], s_drop_dec[d]);
            sumL += y * (1.0f - s_drop_pan[d]) * 0.9f;
            sumR += y * s_drop_pan[d] * 0.9f;
        }
        outL[i] = 0.72f * fl_tanh(sumL);
        outR[i] = 0.72f * fl_tanh(sumR);
    }
}
