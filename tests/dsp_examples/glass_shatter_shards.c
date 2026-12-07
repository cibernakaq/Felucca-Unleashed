/* @felucca_meta {"name":"Glass Shatter Shards","source":"c","midi":true,"params":[{"idx":0,"name":"Glass Size","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Shard Density","min":0.0,"max":1.0,"def":0.6,"cc":1},{"idx":2,"name":"Shimmer Decay","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":3,"name":"Crack Bright","min":0.0,"max":1.0,"def":0.65,"cc":74}]} */
#include "fl_dsp_common.h"

#define GLASS_MODES 14

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.6f, 0.5f, 0.65f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x7E4B1095u;

static FlReson s_modes[GLASS_MODES];
static float s_crack_env = 0.0f;
static float s_shard_env = 0.0f;
static float s_trig_vel = 0.0f;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    for (int i = 0; i < GLASS_MODES; i++) { s_modes[i].re = 0.0f; s_modes[i].im = 0.0f; }
    s_crack_env = 0.0f;
    s_shard_env = 0.0f;
    s_trig_vel = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        s_crack_env = 1.0f;
        s_shard_env = 1.0f;
        s_trig_vel = fl_clamp(s_midi.velocity, 0.1f, 1.0f);
        for (int m = 0; m < GLASS_MODES; m++) {
            float burst = (0.5f + 0.5f * fl_rand01(&s_rng)) * s_trig_vel * 0.28f;
            s_modes[m].re += burst;
        }
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    static const float ratios[GLASS_MODES] = {
        1.00f, 1.41f, 1.73f, 2.24f, 2.83f, 3.31f, 3.92f,
        4.65f, 5.41f, 6.18f, 7.07f, 8.12f, 9.35f, 10.82f
    };

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 18.0f;
    const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 1.9f, 320.0f, 2400.0f);
    const float density = fl_clamp(s_params[1] + s_midi.mod_cc1 * 0.35f, 0.05f, 1.0f);
    const float tau_base = 0.08f + s_params[2] * 0.42f;
    const float bright = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);

    const float crack_dec = fl_exp(-1.0f / (0.0045f * s_sr));
    const float shard_dec = fl_exp(-1.0f / ((0.18f + s_params[2] * 0.55f) * s_sr));
    const float shard_prob = (15.0f + density * 95.0f) / s_sr;

    float cw[GLASS_MODES], sw[GLASS_MODES], dec[GLASS_MODES];
    for (int m = 0; m < GLASS_MODES; m++) {
        float fc = fl_clamp(base_hz * ratios[m], 200.0f, s_sr * 0.43f);
        float w = FL_TAU * fc / s_sr;
        fl_sincos_unit(w, &sw[m], &cw[m]);
        float tau = tau_base / (1.0f + 0.16f * (float)m);
        dec[m] = fl_exp(-1.0f / (tau * s_sr));
    }

    for (int i = 0; i < nframes; i++) {
        float crack = 0.0f;
        if (s_crack_env > 1e-5f) {
            crack = fl_noise(&s_rng) * s_crack_env * s_trig_vel * (0.35f + 0.45f * bright);
            s_crack_env *= crack_dec;
        } else {
            s_crack_env = 0.0f;
        }

        if (s_shard_env > 1e-4f) {
            if (fl_rand01(&s_rng) < shard_prob * s_shard_env) {
                int m = (int)(fl_rand01(&s_rng) * (float)(GLASS_MODES - 1));
                s_modes[m].re += s_shard_env * s_trig_vel * (0.04f + 0.08f * fl_rand01(&s_rng));
            }
            s_shard_env *= shard_dec;
        } else {
            s_shard_env = 0.0f;
        }

        float sumL = crack * 0.75f, sumR = crack * 0.75f;
        for (int m = 0; m < GLASS_MODES; m++) {
            float y = fl_reson_step(&s_modes[m], 0.0f, cw[m], sw[m], dec[m]);
            float w = (0.55f + 0.45f * bright * ((float)m / (float)GLASS_MODES));
            if (m & 1) sumL += y * w * 0.42f;
            else       sumR += y * w * 0.42f;
        }
        outL[i] = 0.72f * fl_tanh(sumL);
        outR[i] = 0.72f * fl_tanh(sumR);
    }
}
