/* @felucca_meta {"name":"Thunder & Lightning","source":"c","midi":true,"params":[{"idx":0,"name":"Strike Depth","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Crack Snap","min":0.0,"max":1.0,"def":0.6,"cc":1},{"idx":2,"name":"Roll Decay","min":0.0,"max":1.0,"def":0.55,"cc":null},{"idx":3,"name":"Distance Echo","min":0.0,"max":1.0,"def":0.5,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.6f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0x6A09E667u;

static float s_crack_env = 0.0f;
static float s_roll_env = 0.0f;
static float s_echo_env = 0.0f;
static float s_trig_vel = 0.0f;
static float s_time = 0.0f;
static int s_echo_timer = 0;
static int s_echo_left = 0;
static FlSvf s_sub, s_mid, s_crack_hp;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_crack_env = 0.0f;
    s_roll_env = 0.0f;
    s_echo_env = 0.0f;
    s_trig_vel = 0.0f;
    s_time = 0.0f;
    s_echo_timer = 0;
    s_echo_left = 0;
    s_sub.ic1 = s_sub.ic2 = 0.0f;
    s_mid.ic1 = s_mid.ic2 = 0.0f;
    s_crack_hp.ic1 = s_crack_hp.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        s_trig_vel = fl_clamp(s_midi.velocity, 0.1f, 1.0f);
        s_crack_env = 1.0f;
        s_roll_env = 1.0f;
        s_echo_env = 0.0f;
        s_time = 0.0f;
        s_echo_left = 3;
        s_echo_timer = (int)(s_sr * (0.18f + 0.14f * s_params[3]));
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 18.0f;
    const float pitch_mul = fl_clamp(fl_midi_to_hz(note_eff) / 261.63f, 0.4f, 2.2f);
    const float snap = fl_clamp(s_params[1] + s_midi.mod_cc1 * 0.35f, 0.0f, 1.0f);
    const float roll_tau = 0.35f + s_params[2] * 1.45f;
    const float dist = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);

    const float crack_dec = fl_exp(-1.0f / (0.018f * s_sr));
    const float roll_dec = fl_exp(-1.0f / ((s_midi.gate ? roll_tau : roll_tau * 0.45f) * s_sr));
    const float echo_dec = fl_exp(-1.0f / ((0.16f + 0.30f * dist) * s_sr));

    const float g_sub = fl_svf_g(fl_clamp(78.0f * pitch_mul, 35.0f, 220.0f), s_sr);
    const float g_mid = fl_svf_g(fl_clamp((220.0f + 350.0f * (1.0f - dist)) * pitch_mul, 80.0f, 1100.0f), s_sr);
    const float g_hp  = fl_svf_g(fl_clamp(1800.0f - dist * 800.0f, 400.0f, 4500.0f), s_sr);

    for (int i = 0; i < nframes; i++) {
        s_time += 1.0f / s_sr;

        if (s_echo_left > 0 && --s_echo_timer <= 0) {
            s_echo_left--;
            s_echo_env = fl_min(1.0f, s_echo_env + (0.45f + 0.3f * fl_rand01(&s_rng)) * (0.4f + 0.6f * dist));
            s_echo_timer = (int)(s_sr * (0.20f + 0.25f * fl_rand01(&s_rng)));
        }

        if (s_crack_env < 1e-5f && s_roll_env < 1e-5f && s_echo_env < 1e-5f) {
            s_crack_env = s_roll_env = s_echo_env = 0.0f;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        float nL = fl_noise(&s_rng);
        float nR = fl_noise(&s_rng);
        float n_mono = 0.5f * (nL + nR);

        float hp_c = 0.0f;
        fl_svf_step(&s_crack_hp, n_mono, g_hp, 0.7f, 0, 0, &hp_c);
        float crack = hp_c * s_crack_env * snap * 0.95f;

        float mod_rumble = 0.72f + 0.28f * fl_sin(s_time * 9.5f) * fl_cos(s_time * 4.1f);
        float rumble_src = n_mono * (s_roll_env + s_echo_env * 0.65f) * mod_rumble;

        float lp_sub = 0.0f, lp_mid = 0.0f;
        fl_svf_step(&s_sub, rumble_src, g_sub, 0.65f, &lp_sub, 0, 0);
        fl_svf_step(&s_mid, rumble_src, g_mid, 0.75f, &lp_mid, 0, 0);

        float body = (lp_sub * 2.25f + lp_mid * (1.10f - 0.45f * dist)) * s_trig_vel;
        float stereo = (nL - nR) * 0.08f * (s_roll_env + s_echo_env) * s_trig_vel;
        outL[i] = 0.78f * fl_tanh((body + crack + stereo) * 0.90f);
        outR[i] = 0.78f * fl_tanh((body + crack - stereo) * 0.90f);

        s_crack_env *= crack_dec;
        s_roll_env *= roll_dec;
        s_echo_env *= echo_dec;
    }
}
