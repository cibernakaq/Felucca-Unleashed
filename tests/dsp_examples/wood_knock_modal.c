/* @felucca_meta {"name":"Wood Knock Modal","source":"c","midi":true,"params":[{"idx":0,"name":"Door Size","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Knocks 1/2/3","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":2,"name":"Hollow Timber","min":0.0,"max":1.0,"def":0.5,"cc":1},{"idx":3,"name":"Damping","min":0.0,"max":1.0,"def":0.45,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.5f, 0.5f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x91A42F13u;

static FlReson s_modes[5];
static float s_imp_env = 0.0f;
static float s_imp_vel = 0.0f;
static int s_knocks_left = 0;
static int s_bounce_samples = 0;

static void _fire_knock(float vel) {
    s_imp_env = 1.0f;
    s_imp_vel = fl_clamp(vel, 0.05f, 1.0f);
}

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    for (int i = 0; i < 5; i++) { s_modes[i].re = 0.0f; s_modes[i].im = 0.0f; }
    s_imp_env = 0.0f;
    s_imp_vel = 0.0f;
    s_knocks_left = 0;
    s_bounce_samples = 0;
    s_rng = 0x91A42F13u;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        int count = (s_params[1] < 0.33f) ? 1 : ((s_params[1] < 0.67f) ? 2 : 3);
        _fire_knock(s_midi.velocity);
        s_knocks_left = count - 1;
        s_bounce_samples = (int)(s_sr * (0.135f + 0.03f * fl_rand01(&s_rng)));
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    static const float ratios[5] = {0.52f, 1.00f, 1.58f, 2.31f, 3.47f};
    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 24.0f;
    const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 0.55f, 55.0f, 900.0f);
    const float hollow = fl_clamp(s_params[2] + s_midi.mod_cc1 * 0.35f, 0.0f, 1.0f);
    const float damp_p = fl_clamp(s_params[3] + (1.0f - s_midi.slide_cc74) * 0.25f, 0.05f, 1.0f);
    const float tau_base = 0.035f + (1.0f - damp_p) * 0.14f;
    const float imp_decay = fl_exp(-1.0f / (0.0022f * s_sr));

    float cw[5], sw[5], dec[5], amp[5];
    for (int m = 0; m < 5; m++) {
        float fc = fl_clamp(base_hz * ratios[m], 40.0f, s_sr * 0.40f);
        float w = FL_TAU * fc / s_sr;
        fl_sincos_unit(w, &sw[m], &cw[m]);
        float tau = tau_base / (1.0f + 0.55f * (float)m);
        dec[m] = fl_exp(-1.0f / (tau * s_sr));
    }
    amp[0] = 0.24f + 0.22f * hollow;
    amp[1] = 0.26f;
    amp[2] = 0.16f * (1.0f - 0.35f * hollow);
    amp[3] = 0.10f * (0.4f + 0.6f * s_midi.slide_cc74);
    amp[4] = 0.06f * (0.3f + 0.7f * s_midi.aftertouch + 0.5f * s_midi.slide_cc74);

    for (int i = 0; i < nframes; i++) {
        if (s_knocks_left > 0) {
            if (--s_bounce_samples <= 0) {
                s_knocks_left--;
                _fire_knock(s_midi.velocity * (0.78f + 0.14f * fl_rand01(&s_rng)));
                s_bounce_samples = (int)(s_sr * (0.125f + 0.03f * fl_rand01(&s_rng)));
            }
        }

        float exc = 0.0f;
        if (s_imp_env > 1e-5f) {
            float n = fl_noise(&s_rng);
            exc = s_imp_env * s_imp_vel * (0.72f + 0.28f * n);
            s_imp_env *= imp_decay;
        } else {
            s_imp_env = 0.0f;
        }

        float sumL = 0.0f, sumR = 0.0f;
        for (int m = 0; m < 5; m++) {
            float y = fl_reson_step(&s_modes[m], exc * amp[m], cw[m], sw[m], dec[m]);
            float pan = (m & 1) ? 0.58f : 0.42f;
            sumL += y * (1.15f - pan * 0.3f);
            sumR += y * (0.85f + pan * 0.3f);
        }
        float thud = exc * 0.12f;
        outL[i] = 0.72f * fl_tanh((sumL + thud) * 0.65f);
        outR[i] = 0.72f * fl_tanh((sumR + thud) * 0.65f);
    }
}
