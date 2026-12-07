/* @felucca_meta {"name":"Rooster Crow","source":"c","midi":true,"params":[{"idx":0,"name":"Rooster Size","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Crow Speed","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":2,"name":"Glottal Rasp","min":0.0,"max":1.0,"def":0.5,"cc":1},{"idx":3,"name":"Beak Formant","min":0.0,"max":1.0,"def":0.55,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.5f, 0.5f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0xB3E91205u;

static int s_active = 0;
static float s_crow_t = 0.0f;
static float s_rel_env = 0.0f;
static float s_phase = 0.0f;
static float s_trill_ph = 0.0f;
static float s_trig_vel = 0.0f;
static FlSvf s_f1, s_f2;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_active = 0;
    s_crow_t = 0.0f;
    s_rel_env = 0.0f;
    s_phase = 0.0f;
    s_trill_ph = 0.0f;
    s_trig_vel = 0.0f;
    s_f1.ic1 = s_f1.ic2 = 0.0f;
    s_f2.ic1 = s_f2.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        s_active = 1;
        s_crow_t = 0.0f;
        s_rel_env = 1.0f;
        s_trig_vel = fl_clamp(s_midi.velocity, 0.1f, 1.0f);
    }
}

static void _crow_contour(float t, float *amp_out, float *pitch_out) {
    /* 5-syllable "cock-a-doo-dle-dooooo" over ~1.45s normalized time */
    float a = 0.0f, p = 1.0f;
    if (t < 0.12f) {
        float u = t / 0.12f;
        a = fl_sin(u * FL_PI);
        p = 0.88f + 0.16f * u;
    } else if (t < 0.25f) {
        float u = (t - 0.12f) / 0.13f;
        a = fl_sin(u * FL_PI) * 0.78f;
        p = 0.96f - 0.08f * u;
    } else if (t < 0.42f) {
        float u = (t - 0.25f) / 0.17f;
        a = fl_sin(u * FL_PI);
        p = 1.05f + 0.18f * u;
    } else if (t < 0.56f) {
        float u = (t - 0.42f) / 0.14f;
        a = fl_sin(u * FL_PI) * 0.88f;
        p = 1.15f - 0.08f * u;
    } else if (t < 1.45f) {
        float u = (t - 0.56f) / 0.89f;
        float atk = fl_min(u * 8.0f, 1.0f);
        float tail = 1.0f - u * u;
        a = atk * tail;
        p = 1.24f - 0.34f * u * u;
    }
    *amp_out = a;
    *pitch_out = p;
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 14.0f;
    const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 1.65f, 260.0f, 1400.0f);
    const float speed = 0.65f + s_params[1] * 0.85f;
    const float rasp = fl_clamp(s_params[2] + s_midi.mod_cc1 * 0.35f + s_midi.aftertouch * 0.25f, 0.0f, 1.0f);
    const float beak = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);
    const float rel_dec = fl_exp(-1.0f / (0.09f * s_sr));

    const float g1 = fl_svf_g(900.0f + beak * 650.0f, s_sr);
    const float g2 = fl_svf_g(1950.0f + beak * 1100.0f, s_sr);
    const float dt = 1.0f / s_sr;

    for (int i = 0; i < nframes; i++) {
        if (!s_active || s_rel_env < 1e-5f) {
            s_active = 0;
            s_rel_env = 0.0f;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        if (!s_midi.gate) s_rel_env *= rel_dec;
        s_crow_t += dt * speed;
        if (s_crow_t >= 1.46f) {
            s_active = 0;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        float c_amp = 0.0f, c_pitch = 1.0f;
        _crow_contour(s_crow_t, &c_amp, &c_pitch);

        s_trill_ph += 36.0f * dt;
        if (s_trill_ph >= 1.0f) s_trill_ph -= 1.0f;
        float trill = fl_sin(s_trill_ph * FL_TAU);

        float hz = base_hz * c_pitch * (1.0f + 0.045f * rasp * trill);
        s_phase += hz * dt;
        if (s_phase >= 1.0f) s_phase -= 1.0f;

        /* Glottal pulse + rough buzz */
        float saw = 2.0f * s_phase - 1.0f;
        float pulse = fl_tanh(saw * (2.2f + 2.5f * rasp)) * (1.0f - 0.22f * rasp * (0.5f + 0.5f * trill));
        pulse += fl_noise(&s_rng) * 0.08f * rasp;

        float b1 = 0.0f, b2 = 0.0f;
        fl_svf_step(&s_f1, pulse, g1, 0.24f, 0, &b1, 0);
        fl_svf_step(&s_f2, pulse, g2, 0.28f, 0, &b2, 0);

        float sig = (b1 * 0.55f + b2 * 0.45f) * c_amp * s_trig_vel * s_rel_env;
        float out = 0.72f * fl_tanh(sig * 0.95f);
        outL[i] = out;
        outR[i] = out * 0.96f;
    }
}
