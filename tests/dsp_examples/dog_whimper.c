/* @felucca_meta {"name":"Dog Whimper","source":"c","midi":true,"params":[{"idx":0,"name":"Whine Pitch","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Glide Cry","min":0.0,"max":1.0,"def":0.55,"cc":null},{"idx":2,"name":"Quiver Trem","min":0.0,"max":1.0,"def":0.5,"cc":1},{"idx":3,"name":"Nasal Tone","min":0.0,"max":1.0,"def":0.45,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.55f, 0.5f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x4B82C117u;

static float s_env = 0.0f;
static float s_phase = 0.0f;
static float s_quiv_ph = 0.0f;
static float s_cry_time = 0.0f;
static FlSvf s_nasal, s_throat;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_env = 0.0f;
    s_phase = 0.0f;
    s_quiv_ph = 0.0f;
    s_cry_time = 0.0f;
    s_nasal.ic1 = s_nasal.ic2 = 0.0f;
    s_throat.ic1 = s_throat.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        s_cry_time = 0.0f;
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float target = s_midi.gate ? fl_clamp(0.40f + 0.60f * s_midi.velocity + 0.2f * s_midi.aftertouch, 0.0f, 1.0f) : 0.0f;
    const float atk = 1.0f - fl_exp(-1.0f / (0.045f * s_sr));
    const float rel = 1.0f - fl_exp(-1.0f / (0.110f * s_sr));

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 14.0f;
    const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 1.45f, 220.0f, 1900.0f);
    const float glide_depth = 0.14f + 0.24f * s_params[1];
    const float quiv_depth = fl_clamp(s_params[2] + s_midi.mod_cc1 * 0.45f + s_midi.aftertouch * 0.3f, 0.0f, 1.0f);
    const float nasal_f = 950.0f + fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f) * 1400.0f;

    const float dt = 1.0f / s_sr;
    const float g_nas = fl_svf_g(nasal_f, s_sr);
    const float g_thr = fl_svf_g(base_hz * 1.25f, s_sr);

    for (int i = 0; i < nframes; i++) {
        s_env += (target - s_env) * ((target > s_env) ? atk : rel);
        if (s_env < 1e-6f && target == 0.0f) {
            s_env = 0.0f;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        s_cry_time += dt;
        /* Whimper contour: rising scoop into gentle downward sigh */
        float scoop = 1.0f - glide_depth * fl_exp(-s_cry_time * 9.0f);
        float droop = 1.0f - 0.16f * s_params[1] * fl_min(s_cry_time * 0.65f, 1.0f);
        if (!s_midi.gate) droop *= 0.88f;

        float q_rate = 6.5f + 4.5f * quiv_depth;
        s_quiv_ph += q_rate * dt;
        if (s_quiv_ph >= 1.0f) s_quiv_ph -= 1.0f;
        float quiv = fl_sin(s_quiv_ph * FL_TAU);

        float hz = base_hz * scoop * droop * (1.0f + 0.028f * quiv_depth * quiv);
        s_phase += hz * dt;
        if (s_phase >= 1.0f) s_phase -= 1.0f;

        float w = s_phase * FL_TAU;
        float voice = fl_sin(w) * 0.68f + fl_sin(w * 2.0f) * 0.24f + fl_sin(w * 3.0f) * 0.09f;
        voice += fl_noise(&s_rng) * 0.025f;

        float bp_n = 0.0f, bp_t = 0.0f;
        fl_svf_step(&s_nasal, voice, g_nas, 0.22f, 0, &bp_n, 0);
        fl_svf_step(&s_throat, voice, g_thr, 0.38f, 0, &bp_t, 0);

        float trem = 1.0f - 0.35f * quiv_depth * (0.5f + 0.5f * quiv);
        float sig = (bp_n * 0.55f + bp_t * 0.45f) * s_env * trem;
        float out = 0.72f * fl_tanh(sig * 0.95f);
        outL[i] = out;
        outR[i] = out;
    }
}
