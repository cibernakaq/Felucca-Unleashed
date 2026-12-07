/* @felucca_meta {"name":"Child Giggle","source":"c","midi":true,"params":[{"idx":0,"name":"Voice Pitch","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Giggle Speed","min":0.0,"max":1.0,"def":0.55,"cc":1},{"idx":2,"name":"Playful Jitter","min":0.0,"max":1.0,"def":0.45,"cc":null},{"idx":3,"name":"Bright Formant","min":0.0,"max":1.0,"def":0.6,"cc":74}]} */
#include "fl_dsp_common.h"

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.55f, 0.45f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0xD24A8F71u;

static float s_env = 0.0f;
static float s_burst_ph = 0.0f;
static float s_vox_ph = 0.0f;
static float s_burst_jit = 0.0f;
static FlSvf s_f1, s_f2, s_f3;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_env = 0.0f;
    s_burst_ph = 0.0f;
    s_vox_ph = 0.0f;
    s_burst_jit = 0.0f;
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
        s_burst_ph = 0.02f;
        s_burst_jit = (fl_rand01(&s_rng) - 0.5f) * 0.16f;
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float target = s_midi.gate ? fl_clamp(0.45f + 0.55f * s_midi.velocity + 0.2f * s_midi.aftertouch, 0.0f, 1.0f) : 0.0f;
    const float atk = 1.0f - fl_exp(-1.0f / (0.012f * s_sr));
    const float rel = 1.0f - fl_exp(-1.0f / (0.065f * s_sr));

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 12.0f;
    const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 1.70f, 290.0f, 920.0f);
    const float speed_hz = fl_clamp(4.5f + s_params[1] * 4.5f + s_midi.mod_cc1 * 2.5f, 3.0f, 12.0f);
    const float jitter = s_params[2];
    const float bright = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);

    const float g1 = fl_svf_g(760.0f + bright * 340.0f, s_sr);
    const float g2 = fl_svf_g(1850.0f + bright * 650.0f, s_sr);
    const float g3 = fl_svf_g(3100.0f + bright * 500.0f, s_sr);
    const float dt = 1.0f / s_sr;

    for (int i = 0; i < nframes; i++) {
        s_env += (target - s_env) * ((target > s_env) ? atk : rel);
        if (s_env < 1e-6f && target == 0.0f) {
            s_env = 0.0f;
            outL[i] = 0.0f;
            outR[i] = 0.0f;
            continue;
        }

        s_burst_ph += speed_hz * (1.0f + s_burst_jit * jitter) * dt;
        if (s_burst_ph >= 1.0f) {
            s_burst_ph -= 1.0f;
            s_burst_jit = (fl_rand01(&s_rng) - 0.5f) * 0.28f;
        }

        /* Staccato "ha" envelope on first 62% of each giggle cycle */
        float ha = 0.0f;
        if (s_burst_ph < 0.62f) {
            float u = s_burst_ph / 0.62f;
            ha = fl_sin(u * FL_PI);
            ha = ha * (0.5f + 0.5f * ha);
        }

        /* Rising playful inflection per "ha" */
        float inflect = 1.0f + 0.14f * fl_sin(s_burst_ph * FL_PI) + s_burst_jit * jitter * 0.35f;
        float hz = base_hz * inflect;
        s_vox_ph += hz * dt;
        if (s_vox_ph >= 1.0f) s_vox_ph -= 1.0f;

        float w = s_vox_ph * FL_TAU;
        float glot = (fl_sin(w) * 0.62f + fl_sin(w * 2.0f) * 0.28f + fl_sin(w * 3.0f) * 0.12f);
        float breath = fl_noise(&s_rng) * 0.14f;
        float src = (glot + breath) * ha * s_env;

        float b1 = 0.0f, b2 = 0.0f, b3 = 0.0f;
        fl_svf_step(&s_f1, src, g1, 0.24f, 0, &b1, 0);
        fl_svf_step(&s_f2, src, g2, 0.28f, 0, &b2, 0);
        fl_svf_step(&s_f3, src, g3, 0.34f, 0, &b3, 0);

        float sig = b1 * 0.50f + b2 * 0.42f + b3 * 0.22f;
        float out = 0.72f * fl_tanh(sig * 0.95f);
        outL[i] = out;
        outR[i] = out * 0.97f;
    }
}
