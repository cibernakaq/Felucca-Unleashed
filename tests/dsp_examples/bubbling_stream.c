/* @felucca_meta {"name":"Bubbling Stream","source":"c","midi":true,"params":[{"idx":0,"name":"Brook Pitch","min":0.0,"max":1.0,"def":0.5,"cc":null},{"idx":1,"name":"Flow Rate","min":0.0,"max":1.0,"def":0.55,"cc":1},{"idx":2,"name":"Water Rush","min":0.0,"max":1.0,"def":0.4,"cc":null},{"idx":3,"name":"Bubble Chirp","min":0.0,"max":1.0,"def":0.55,"cc":74}]} */
#include "fl_dsp_common.h"

#define MAX_BUBBLES 6

typedef struct {
    float active;
    float phase;
    float freq;
    float chirp;
    float env;
    float dec;
    float pan;
} BubbleVoice;

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.55f, 0.4f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f};
static FlMidiState s_midi;
static uint32_t s_rng = 0xA943E12Fu;

static float s_env = 0.0f;
static BubbleVoice s_bub[MAX_BUBBLES];
static int s_next_bub = 0;
static FlSvf s_bed;

void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
    fl_midi_init(&s_midi);
    s_env = 0.0f;
    s_next_bub = 0;
    for (int i = 0; i < MAX_BUBBLES; i++) {
        s_bub[i].active = 0.0f;
        s_bub[i].phase = 0.0f;
        s_bub[i].freq = 500.0f;
        s_bub[i].chirp = 0.0f;
        s_bub[i].env = 0.0f;
        s_bub[i].dec = 0.99f;
        s_bub[i].pan = 0.5f;
    }
    s_bed.ic1 = s_bed.ic2 = 0.0f;
}

void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) s_params[idx] = fl_clamp(v01, 0.0f, 1.0f);
}

static void _spawn_bubble(float base_hz, float chirp_amt, float amp) {
    BubbleVoice *b = &s_bub[s_next_bub];
    s_next_bub = (s_next_bub + 1) % MAX_BUBBLES;
    b->active = 1.0f;
    b->phase = 0.0f;
    b->freq = fl_clamp(base_hz * (0.65f + 1.25f * fl_rand01(&s_rng)), 240.0f, 3600.0f);
    b->chirp = 1.0f + (1.8f + 5.5f * chirp_amt) / s_sr;
    b->env = amp;
    float tau = 0.014f + 0.030f * fl_rand01(&s_rng);
    b->dec = fl_exp(-1.0f / (tau * s_sr));
    b->pan = 0.15f + 0.70f * fl_rand01(&s_rng);
}

void fl_dsp_midi(int status, int d1, int d2) {
    fl_midi_handle(&s_midi, status, d1, d2);
    if (s_midi.trigger_pending) {
        s_midi.trigger_pending = 0;
        const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 16.0f;
        const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 1.6f, 280.0f, 2600.0f);
        _spawn_bubble(base_hz, s_params[3], 0.32f * fl_clamp(s_midi.velocity, 0.2f, 1.0f));
    }
}

void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    (void)inL; (void)inR;
    const float target = s_midi.gate ? fl_clamp(0.40f + 0.60f * s_midi.velocity + 0.25f * s_midi.aftertouch, 0.0f, 1.0f) : 0.0f;
    const float atk = 1.0f - fl_exp(-1.0f / (0.045f * s_sr));
    const float rel = 1.0f - fl_exp(-1.0f / (0.150f * s_sr));

    const float note_eff = (float)s_midi.active_note + s_midi.pitch_bend * 4.0f + (s_params[0] - 0.5f) * 16.0f;
    const float base_hz = fl_clamp(fl_midi_to_hz(note_eff) * 1.6f, 280.0f, 2600.0f);
    const float flow = fl_clamp(s_params[1] + s_midi.mod_cc1 * 0.4f + s_midi.aftertouch * 0.3f, 0.05f, 1.0f);
    const float rush = s_params[2];
    const float chirp = fl_clamp(0.5f * (s_params[3] + s_midi.slide_cc74), 0.0f, 1.0f);
    const float bub_prob = (7.0f + flow * 42.0f) / s_sr;
    const float g_bed = fl_svf_g(680.0f + chirp * 700.0f, s_sr);

    for (int i = 0; i < nframes; i++) {
        s_env += (target - s_env) * ((target > s_env) ? atk : rel);

        if (s_env > 0.02f && fl_rand01(&s_rng) < bub_prob * s_env) {
            _spawn_bubble(base_hz, chirp, (0.16f + 0.22f * fl_rand01(&s_rng)) * s_env);
        }

        float n = fl_noise(&s_rng);
        float bp_bed = 0.0f;
        fl_svf_step(&s_bed, n * s_env, g_bed, 0.65f, 0, &bp_bed, 0);
        float bed = bp_bed * (0.08f + 0.22f * rush);

        float sumL = bed, sumR = bed;
        for (int b = 0; b < MAX_BUBBLES; b++) {
            BubbleVoice *v = &s_bub[b];
            if (v->active <= 0.0f) continue;
            v->phase += v->freq / s_sr;
            if (v->phase >= 1.0f) v->phase -= 1.0f;
            /* Minnaert rising bubble pitch chirp */
            v->freq = fl_min(v->freq * v->chirp, s_sr * 0.40f);
            float y = fl_sin(v->phase * FL_TAU) * v->env;
            sumL += y * (1.0f - v->pan) * 1.15f;
            sumR += y * v->pan * 1.15f;
            v->env *= v->dec;
            if (v->env < 1e-5f) {
                v->env = 0.0f;
                v->active = 0.0f;
            }
        }
        outL[i] = 0.72f * fl_tanh(sumL);
        outR[i] = 0.72f * fl_tanh(sumR);
    }
}
