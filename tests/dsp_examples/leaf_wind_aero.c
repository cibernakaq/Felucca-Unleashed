/* @felucca_meta {"name":"Leaf Wind Aero","source":"c","midi":true,"params":[{"idx":0,"name":"Pitch Trim","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Breath Edge","min":0.0,"max":1.0,"def":0.55,"cc":1},{"idx":2,"name":"Leaf Flutter","min":0.0,"max":1.0,"def":0.45,"cc":null},{"idx":3,"name":"Formant Open","min":0.0,"max":1.0,"def":0.5,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.55f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x3C71B89Du;

static float s_env = 0.0f;
static float s_phase = 0.0f;
static float s_flut_ph = 0.0f;
static float s_pink = 0.0f;
static FlSvf s_form1, s_form2, s_air;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_env = 0.0f;
    s_phase = 0.0f;
    s_flut_ph = 0.0f;
    s_pink = 0.0f;
    s_form1.ic1 = s_form1.ic2 = 0.0f;
    s_form2.ic1 = s_form2.ic2 = 0.0f;
    s_air.ic1 = s_air.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float target = s_midi.gate ? fl_clamp(0.35f + 0.65f * s_midi.velocity + 0.25f * s_midi.aftertouch, 0.0f, 1.0f) : 0.0f;
    const float atk = 1.0f - fl_exp(-1.0f / (0.022f * s_sr));
    const float rel = 1.0f - fl_exp(-1.0f / (0.065f * s_sr));

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 3.0f + (s_params[0] - 0.5f) * 12.0f;
    const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 1.5f, 180.0f, 3400.0f);
    const float breath = fl_clamp(s_params[1] + s_midi.mod_cc1 * 0.4f, 0.0f, 1.0f);
    const float flut_hz = 14.0f + s_params[2] * 28.0f + s_midi.aftertouch * 12.0f;
    const float flut_inc = flut_hz / s_sr;
    const float f_open = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);

    const float g1 = fl_svf_g(base_hz * (0.95f + 0.25f * f_open), s_sr);
    const float g2 = fl_svf_g(fl_min(base_hz * 2.15f, s_sr * 0.40f), s_sr);
    const float ga = fl_svf_g(1600.0f + f_open * 2400.0f, s_sr);

    for (int i = 0; i < nframes; i++) {
        float c = (target > s_env) ? atk : rel;
        s_env += (target - s_env) * c;
        if (s_env < 1e-6f && target == 0.0f) {
            s_env = 0.0f;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        float w = fl_noise(&s_rng);
        s_pink = s_pink * 0.85f + w * 0.15f;
        float air_bp = 0.0f;
        fl_svf_step(&s_air, s_pink, ga, 0.9f, 0, &air_bp, 0);

        s_flut_ph += flut_inc;
        if (s_flut_ph >= 1.0f) s_flut_ph -= 1.0f;
        float flut = fl_sin(s_flut_ph * FL_TAU);

        float hz = base_hz * (1.0f + 0.045f * s_params[2] * flut + 0.03f * s_pink);
        s_phase += hz / s_sr;
        if (s_phase >= 1.0f) s_phase -= 1.0f;

        /* Asymmetric reed-leaf waveform */
        float saw = (2.0f * s_phase - 1.0f);
        float reed = fl_tanh((saw + 0.35f * fl_sin(s_phase * FL_TAU * 2.0f)) * (1.4f + 1.8f * breath));
        float exc = reed * (0.45f + 0.35f * breath) + air_bp * (0.28f + 0.45f * breath);

        float bp1 = 0.0f, bp2 = 0.0f;
        fl_svf_step(&s_form1, exc, g1, 0.28f, 0, &bp1, 0);
        fl_svf_step(&s_form2, exc, g2, 0.35f, 0, &bp2, 0);

        float sig = (bp1 * 0.34f + bp2 * 0.18f + air_bp * 0.14f) * s_env;
        float mod_pan = 0.5f + 0.14f * flut;
        outL[i] = 0.68f * fl_tanh(sig * (1.1f - 0.2f * mod_pan));
        outR[i] = 0.68f * fl_tanh(sig * (0.9f + 0.2f * mod_pan));
    }
}
