/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Clean-room Bioacoustic Synthesis Engine for Felucca Unleashed:
 *   #62 FAUNA (ENG_FAUNA, ENGI_FAUNA = 62u) — 16 Species / 32 Presets
 *   Inspired by:
 *     - Mindlin & Laje avian syrinx dynamical ODEs ("birdsongs", Hopf / Bogdanov-Takens)
 *     - Faust physmodels.lib vocal tract & acoustic horn physical models
 *     - Andy Farnell procedural bioacoustics (stridulation, vocal sacs, larynx, whale song)
 *     - Subharmonic fold bifurcation, bilabial nasal-oral tract & Doppler wingbeat models
 *
 * Zero copyrighted samples, zero heap allocations, zero libm calls (uses dsp_float.h),
 * NaN/denormal guarded, ENG_MEM <= 34816 B.
 */
#ifndef UNLEASHED_ENG_FAUNA_C
#define UNLEASHED_ENG_FAUNA_C

#include "../dsp_float.h"

#ifndef ENGI_FAUNA
#define ENGI_FAUNA 62u
#endif

#define FAUNA_POLY        16u
#define FAUNA_TRACHEA_MAX 72u

enum {
    FNA_SP_SONGBIRD = 0,
    FNA_SP_CICADA,
    FNA_SP_CRICKET,
    FNA_SP_TREEFROG,
    FNA_SP_BULLFROG,
    FNA_SP_WOLF,
    FNA_SP_GROWL,
    FNA_SP_CETACEAN,
    FNA_SP_AYAYMAMA,
    FNA_SP_OWL_HOOT,
    FNA_SP_BARN_OWL,
    FNA_SP_LION_ROAR,
    FNA_SP_BELLOW,
    FNA_SP_BOVINE_MOO,
    FNA_SP_CANID_BARK,
    FNA_SP_BEE_BUZZ,
    FNA_SP_N
};

enum {
    FNA_PLAY_TUNED = 0,
    FNA_PLAY_BIOCALL,
    FNA_PLAY_N
};

static const char *const N_FAUNA_SPECIES[FNA_SP_N] = {
    "SONGBIRD",   "CICADA",    "CRICKET",   "TREEFROG",
    "BULLFROG",   "WOLF HWL",  "GROWL",     "CETACEAN",
    "AYAYMAMA",   "OWL HOOT",  "BARN OWL",  "LION ROAR",
    "BELLOW",     "BOVINE MOO","CANID BARK","BEE BUZZ"
};

static const char *const N_FAUNA_PLAY[FNA_PLAY_N] = {
    "TUNED", "BIO-CALL"
};

typedef struct {
    float base_hz;          /* Natural fundamental / carrier register in BIO-CALL (Hz) */
    float f1_hz;            /* Primary vocal-tract formant F1 (Hz) */
    float f2_hz;            /* Secondary vocal-tract formant F2 (Hz) */
    float k_f1, k_f2;       /* Formant SVF damping */
    float trachea_len;      /* Base tracheal waveguide delay (samples at 44.1 kHz) */
    float trachea_refl;     /* Waveguide reflection feedback */
    float breath_amt;       /* Aspiration turbulence weight */
    float out_gain;         /* Output calibration gain */
} fauna_sp_spec_t;

static const fauna_sp_spec_t FAUNA_SPEC[FNA_SP_N] = {
    /* 0: SONGBIRD — Mindlin/Laje avian syrinx + bright trachea & OEC horn */
    { 2150.0f, 2400.0f, 4300.0f, 0.34f, 0.42f,  7.5f, 0.24f, 0.14f, 1.08f },
    /* 1: CICADA   — High-Q thoracic tympanum stridulation + swarm */
    { 3850.0f, 3400.0f, 6200.0f, 0.22f, 0.30f,  5.0f, 0.30f, 0.10f, 1.32f },
    /* 2: CRICKET  — Wing-file tooth-scrape resonant syllable bursts */
    { 4200.0f, 3900.0f, 5400.0f, 0.18f, 0.26f,  4.2f, 0.26f, 0.06f, 1.05f },
    /* 3: TREEFROG — Resonant nasal vocal-sac peep/croak */
    { 1320.0f, 1450.0f, 2850.0f, 0.24f, 0.32f, 11.0f, 0.32f, 0.08f, 1.06f },
    /* 4: BULLFROG — Deep gular Helmholtz vocal sac + subharmonic glottal pulse */
    {   96.0f,  260.0f,  780.0f, 0.28f, 0.36f, 28.0f, 0.36f, 0.12f, 1.10f },
    /* 5: WOLF HWL — Sweeping laryngeal LF-glottal howl + nasal/muzzle formants */
    {  240.0f,  520.0f, 1380.0f, 0.30f, 0.38f, 22.0f, 0.28f, 0.16f, 1.06f },
    /* 6: GROWL    — Chaotic diplophonic fold pair + guttural throat cavity */
    {   86.0f,  340.0f,  980.0f, 0.32f, 0.40f, 32.0f, 0.34f, 0.24f, 1.12f },
    /* 7: CETACEAN — Whale/dolphin harmonic whistle + echolocation clicks */
    {  460.0f,  720.0f, 2100.0f, 0.32f, 0.40f, 18.0f, 0.34f, 0.10f, 1.08f },
    /* 8: AYAYMAMA — Nyctibius griseus pure Hopf whistle descending phrase */
    { 1180.0f, 1450.0f, 2900.0f, 0.38f, 0.48f, 11.5f, 0.22f, 0.07f, 1.12f },
    /* 9: OWL HOOT — Paired breathy low syrinx resonators ("HOO -- hoo-hoo-HOOOO") */
    {  410.0f,  430.0f,  920.0f, 0.24f, 0.42f, 20.0f, 0.34f, 0.24f, 1.16f },
    /* 10: BARN OWL — Lechuza / Tyto alba broadband turbulent shriek + metallic fold */
    { 1950.0f, 1750.0f, 3450.0f, 0.24f, 0.26f,  8.5f, 0.38f, 0.62f, 1.04f },
    /* 11: LION ROAR — Subharmonic fold bifurcation + open-to-closed tract + chest waveguide */
    {  105.0f,  560.0f, 1050.0f, 0.26f, 0.34f, 38.0f, 0.42f, 0.48f, 1.14f },
    /* 12: BELLOW — Stag / Moose / Alligator thoracic-horn bellow + breathing swell */
    {   96.0f,  390.0f, 1180.0f, 0.20f, 0.26f, 30.0f, 0.40f, 0.22f, 1.12f },
    /* 13: BOVINE MOO — Bilabial nasal murmur (250 Hz) -> sustained oral tract (500/950 Hz) */
    {  138.0f,  500.0f,  950.0f, 0.24f, 0.32f, 26.0f, 0.32f, 0.14f, 1.14f },
    /* 14: CANID BARK — Short ballistic glottal-plosive burst + wide oral cavity */
    {  340.0f,  750.0f, 1350.0f, 0.26f, 0.34f, 18.0f, 0.28f, 0.30f, 1.16f },
    /* 15: BEE BUZZ — 120-240 Hz periodic wingbeat comb wave + spatial Doppler AM/pitch */
    {  178.0f,  420.0f, 1150.0f, 0.30f, 0.36f, 14.0f, 0.34f, 0.12f, 1.15f },
};

typedef struct {
    float    x, y;          /* Primary Mindlin/Laje syrinx ODE state */
    float    x2, y2;        /* Secondary bronchus / swarm oscillator state */
    float    ph, ph2, ph3;  /* Carrier / subharmonic / swarm phase accumulators */
    float    mod_ph;        /* Rib / flutter / click-train modulator phase */
    float    trill_ph;      /* Rapid vibrato / trill phase */
    float    dop_ph;        /* Spatial Doppler AM / wingbeat micro-LFO phase */
    float    call_t;        /* Elapsed BIO-CALL phrase clock (seconds) */
    float    note_t;        /* Elapsed note-on clock (seconds) for TUNED articulation */
    float    env_g;         /* Smoothed bio-call excitation envelope */
    float    env_p;         /* Smoothed bio-call pitch offset (semitones) */
    float    tract_open;    /* Smoothed pharyngeal / oral openness (0..1) */
    float    click_env;     /* Transient click / tooth-impact / plosive burst state */
    float    f1_s1, f1_s2;  /* Vocal-tract Formant 1 ZDF SVF */
    float    f2_s1, f2_s2;  /* Vocal-tract Formant 2 ZDF SVF */
    float    bp_s1, bp_s2;  /* Broadband turbulence bandpass ZDF SVF (Barn Owl shriek) */
    float    lp_s1, lp_s2;  /* Output damping ZDF SVF */
    float    tr_dl[FAUNA_TRACHEA_MAX];
    uint32_t tr_wp;
    float    tr_lp;
    float    dc_x, dc_y;
    float    adaa_src_x1, adaa_src_F1;
    float    adaa_out_x1, adaa_out_F1;
    float    nz_lp;
    uint32_t rng;
    uint8_t  species;
    uint8_t  inited;
} fauna_vst_t;

typedef struct {
    fauna_vst_t v[FAUNA_POLY];
} fauna_mem_t;

#ifdef ENG_MEM_FITS
ENG_MEM_FITS("FAUNA", sizeof(fauna_mem_t));
#else
_Static_assert(sizeof(fauna_mem_t) <= 34816u, "FAUNA state over ENG_MEM_PART");
#endif

static inline float fauna_clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static inline float fauna_flushf(float x)
{
    if (!(x >= -16.0f && x <= 16.0f))
        return 0.0f;
    return fm_flush(x);
}

static inline float fauna_wrap01(float p)
{
    return p - fm_floorf(p);
}

static inline float fauna_tanhf(float x)
{
    if (x >= 3.0f) return 1.0f;
    if (x <= -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline uint32_t fauna_rng(uint32_t *s)
{
    uint32_t x = *s ? *s : 0xFA0A6201u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static inline float fauna_rand_bi(uint32_t *s)
{
    return ((int32_t)(fauna_rng(s) >> 16) - 32768) * (1.0f / 32768.0f);
}

/* Smooth syllable window inside [t0, t1) with raised-cosine edges */
static inline float fauna_syll(float u, float t0, float t1, float edge)
{
    if (u < t0 || u >= t1)
        return 0.0f;
    float d0 = u - t0;
    float d1 = t1 - u;
    float w = 1.0f;
    if (d0 < edge)
        w = 0.5f - 0.5f * fm_cosf(FM_PI * (d0 / edge));
    else if (d1 < edge)
        w = 0.5f - 0.5f * fm_cosf(FM_PI * (d1 / edge));
    return w;
}

/* Per-block bio-call phrase generator for BIO-CALL play mode */
static void fauna_biocall_eval(uint32_t sp, float call_t, float rate01, float tens01,
                               float *amp_out, float *semi_out, float *trill_amt,
                               float *click_prob, float *tract_out)
{
    float rate_mul = 0.55f + 1.45f * rate01;
    float amp = 1.0f, semi = 0.0f, trill = 0.0f, clk = 0.0f, tract = 1.0f;
    float tc = tens01 - 0.5f;

    switch (sp) {
    case FNA_SP_SONGBIRD: {
        float u = fauna_wrap01(call_t * 0.62f * rate_mul);
        float s1 = fauna_syll(u, 0.00f, 0.21f, 0.03f);
        float s2 = fauna_syll(u, 0.26f, 0.47f, 0.03f);
        float s3 = fauna_syll(u, 0.52f, 0.88f, 0.04f);
        amp = s1 + s2 + s3;
        if (s1 > 0.0f) {
            float p = u / 0.21f;
            semi = (-2.0f + 9.5f * p) * (0.6f + 0.8f * tens01);
        } else if (s2 > 0.0f) {
            float p = (u - 0.26f) / 0.21f;
            semi = (7.5f - 6.5f * p) * (0.6f + 0.8f * tens01);
        } else if (s3 > 0.0f) {
            float p = (u - 0.52f) / 0.36f;
            semi = (2.0f + 3.5f * fm_sin_turns(p * 1.5f)) + tc * 4.0f;
            trill = 0.65f + 0.35f * tens01;
        }
        break;
    }
    case FNA_SP_CICADA: {
        float u = fauna_wrap01(call_t * 0.42f * rate_mul);
        float swell = fauna_syll(u, 0.00f, 0.88f, 0.06f);
        amp = 0.25f + 0.75f * swell;
        semi = (u > 0.55f ? -2.8f * ((u - 0.55f) / 0.35f) : 1.2f * fm_sin_turns(u)) + tc * 5.0f;
        trill = 0.45f;
        break;
    }
    case FNA_SP_CRICKET: {
        float u = fauna_wrap01(call_t * 1.05f * rate_mul);
        float c0 = fauna_syll(u, 0.00f, 0.11f, 0.015f);
        float c1 = fauna_syll(u, 0.15f, 0.26f, 0.015f);
        float c2 = fauna_syll(u, 0.30f, 0.41f, 0.015f);
        float c3 = fauna_syll(u, 0.45f, 0.56f, 0.015f);
        amp = c0 + c1 + c2 + c3;
        float sub = fauna_wrap01(u / 0.15f);
        semi = 1.8f * sub + tc * 4.0f;
        clk = (amp > 0.2f) ? 0.30f : 0.0f;
        break;
    }
    case FNA_SP_TREEFROG: {
        float u = fauna_wrap01(call_t * 1.15f * rate_mul);
        float q0 = fauna_syll(u, 0.00f, 0.18f, 0.025f);
        float q1 = fauna_syll(u, 0.24f, 0.42f, 0.025f);
        float q2 = fauna_syll(u, 0.48f, 0.68f, 0.025f);
        amp = q0 + q1 + q2;
        float sub = fauna_wrap01(u / 0.24f);
        semi = (-2.0f + (6.5f + 5.0f * tens01) * fm_sqrtf(fauna_clampf(sub, 0.0f, 1.0f)));
        break;
    }
    case FNA_SP_BULLFROG: {
        float u = fauna_wrap01(call_t * 0.65f * rate_mul);
        float b0 = fauna_syll(u, 0.00f, 0.22f, 0.04f);
        float b1 = fauna_syll(u, 0.28f, 0.48f, 0.04f);
        float b2 = fauna_syll(u, 0.54f, 0.88f, 0.05f);
        amp = b0 + 0.90f * b1 + 1.00f * b2;
        if (b2 > 0.0f) {
            float p = (u - 0.54f) / 0.34f;
            semi = 1.5f - (4.5f + 3.0f * tens01) * p;
        } else {
            semi = 1.0f * fm_sin_turns(u * 2.0f) + tc * 3.0f;
        }
        break;
    }
    case FNA_SP_WOLF: {
        float u = fauna_wrap01(call_t * 0.36f * rate_mul);
        amp = 0.08f + 0.92f * fauna_syll(u, 0.00f, 0.90f, 0.12f);
        if (u < 0.22f) {
            float p = u / 0.22f;
            semi = -3.0f + (9.5f + 4.0f * tens01) * (p * p * (3.0f - 2.0f * p));
        } else if (u < 0.62f) {
            semi = (6.5f + 4.0f * tens01) + 0.45f * fm_sin_turns((u - 0.22f) * 6.0f);
            trill = 0.22f;
        } else {
            float p = (u - 0.62f) / 0.38f;
            semi = (6.5f + 4.0f * tens01) - 10.5f * p;
        }
        break;
    }
    case FNA_SP_GROWL: {
        float u = fauna_wrap01(call_t * 0.72f * rate_mul);
        amp = 0.22f + 0.78f * fauna_syll(u, 0.00f, 0.88f, 0.08f);
        semi = 2.5f * fm_sin_turns(u * 1.25f) - 2.0f * u + tc * 5.0f;
        trill = 0.60f;
        break;
    }
    case FNA_SP_CETACEAN: {
        float u = fauna_wrap01(call_t * 0.40f * rate_mul);
        float song_w = fauna_syll(u, 0.00f, 0.64f, 0.08f);
        float click_w = fauna_syll(u, 0.68f, 0.96f, 0.03f);
        amp = song_w + 0.85f * click_w;
        if (song_w > 0.0f) {
            float p = u / 0.64f;
            semi = -3.0f + (10.0f + 5.0f * tens01) * fm_sin_turns(p * 0.65f);
            trill = 0.18f;
        } else {
            semi = 4.0f + tc * 4.0f;
            clk = click_w * (0.35f + 0.55f * rate01);
        }
        break;
    }
    case FNA_SP_AYAYMAMA: {
        /* Nyctibius griseus: 6-note descending step/slide whistle (~2.2 kHz -> 700 Hz)
         * with progressive exponential syllable amplitude decay fading to a ghostly whisper */
        static const float ay_t0[6]   = { 0.00f, 0.21f, 0.34f, 0.46f, 0.58f, 0.69f };
        static const float ay_t1[6]   = { 0.19f, 0.32f, 0.44f, 0.56f, 0.67f, 0.79f };
        static const float ay_amp[6]  = { 1.00f, 0.72f, 0.50f, 0.34f, 0.21f, 0.12f };
        static const float ay_semi[6] = { 10.5f,  6.5f,  3.0f, -1.0f, -5.0f, -8.8f };
        float u = fauna_wrap01(call_t * 0.24f * rate_mul);
        float span = 0.75f + 0.50f * tens01;
        uint32_t k;
        amp = 0.0f;
        semi = ay_semi[5] * span;
        for (k = 0u; k < 6u; k++) {
            float w = fauna_syll(u, ay_t0[k], ay_t1[k], 0.022f);
            if (w > 0.0f) {
                float p = (u - ay_t0[k]) / (ay_t1[k] - ay_t0[k]);
                amp = w * ay_amp[k];
                semi = (ay_semi[k] - 0.65f * p) * span;
                trill = (k == 0u || k == 5u) ? 0.14f : 0.06f;
                break;
            }
            if (u < ay_t0[k]) {
                semi = ay_semi[k] * span;
                break;
            }
        }
        break;
    }
    case FNA_SP_OWL_HOOT: {
        /* Authentic "HOO -- hoo-hoo-HOOOO" phrasing (~340-520 Hz) */
        float u = fauna_wrap01(call_t * 0.30f * rate_mul);
        float s0 = fauna_syll(u, 0.00f, 0.18f, 0.045f);
        float s1 = fauna_syll(u, 0.30f, 0.40f, 0.030f);
        float s2 = fauna_syll(u, 0.42f, 0.52f, 0.030f);
        float s3 = fauna_syll(u, 0.55f, 0.88f, 0.055f);
        amp = 0.94f * s0 + 0.72f * s1 + 0.78f * s2 + 1.00f * s3;
        if (s0 > 0.0f) {
            float p = u / 0.18f;
            semi = (0.8f + 1.4f * p - 0.7f * p * p) + tc * 3.0f;
        } else if (s1 > 0.0f) {
            semi = 0.5f + tc * 3.0f;
        } else if (s2 > 0.0f) {
            semi = 1.0f + tc * 3.0f;
        } else if (s3 > 0.0f) {
            float p = (u - 0.55f) / 0.33f;
            semi = (2.0f - 2.4f * p * p) + tc * 3.0f;
            trill = 0.14f;
        } else {
            semi = 1.0f + tc * 3.0f;
        }
        break;
    }
    case FNA_SP_BARN_OWL: {
        /* Lechuza / Tyto alba eerie nocturnal broadband shriek */
        float u = fauna_wrap01(call_t * 0.42f * rate_mul);
        float s0 = fauna_syll(u, 0.00f, 0.56f, 0.030f);
        float s1 = fauna_syll(u, 0.65f, 0.86f, 0.030f);
        amp = s0 + 0.78f * s1;
        if (s0 > 0.0f) {
            float p = u / 0.56f;
            semi = (-1.5f + 5.5f * fm_sin_turns(p * 0.60f) - 2.5f * p) + tc * 5.0f;
        } else if (s1 > 0.0f) {
            float p = (u - 0.65f) / 0.21f;
            semi = (1.5f - 4.0f * p) + tc * 5.0f;
        } else {
            semi = tc * 5.0f;
        }
        trill = 0.65f;
        clk = (amp > 0.15f) ? 0.35f : 0.0f;
        break;
    }
    case FNA_SP_LION_ROAR: {
        /* Predator roar: F0 sweep 115 -> 48 Hz + open-to-closed pharyngeal sweep */
        float u = fauna_wrap01(call_t * 0.28f * rate_mul);
        float r0 = fauna_syll(u, 0.00f, 0.64f, 0.035f);
        float r1 = fauna_syll(u, 0.69f, 0.89f, 0.040f);
        amp = r0 + 0.58f * r1;
        if (r0 > 0.0f) {
            float p = u / 0.64f;
            semi = (p < 0.18f)
                 ? (-1.0f + 2.6f * (p / 0.18f))
                 : (1.6f - 15.1f * ((p - 0.18f) / 0.82f));
            semi += tc * 3.0f;
            tract = 1.0f - fauna_clampf((p - 0.08f) / 0.85f, 0.0f, 1.0f);
        } else if (r1 > 0.0f) {
            float p = (u - 0.69f) / 0.20f;
            semi = (-10.5f - 3.0f * p) + tc * 3.0f;
            tract = 0.22f * (1.0f - 0.5f * p);
        } else {
            semi = -11.0f + tc * 3.0f;
            tract = 0.15f;
        }
        trill = 0.55f;
        break;
    }
    case FNA_SP_BELLOW: {
        /* Sustained thoracic-horn bellow (70-130 Hz) + slow breathing swell */
        float u = fauna_wrap01(call_t * 0.32f * rate_mul);
        float b0 = fauna_syll(u, 0.00f, 0.88f, 0.055f);
        float p = fauna_clampf(u / 0.88f, 0.0f, 1.0f);
        float swell = 0.62f + 0.38f * fm_sin_turns(p * 1.5f);
        amp = b0 * swell;
        semi = (p < 0.35f)
             ? (-3.5f + 8.0f * (p / 0.35f))
             : (4.5f - 6.5f * ((p - 0.35f) / 0.65f));
        semi += tc * 4.0f;
        trill = 0.24f;
        tract = 0.45f + 0.55f * swell;
        break;
    }
    case FNA_SP_BOVINE_MOO: {
        /* Bilabial nasal murmur MM (~250 Hz) opening into sustained vocal tract (500/950 Hz) */
        float u = fauna_wrap01(call_t * 0.34f * rate_mul);
        float m0 = fauna_syll(u, 0.00f, 0.86f, 0.045f);
        float p = fauna_clampf(u / 0.86f, 0.0f, 1.0f);
        amp = m0;
        tract = fauna_clampf((p - 0.08f) / 0.16f, 0.0f, 1.0f);
        semi = (-1.2f + 3.2f * fm_sin_turns(p * 0.55f) - 1.5f * p) + tc * 4.0f;
        trill = 0.14f;
        break;
    }
    case FNA_SP_CANID_BARK: {
        /* Short ballistic glottal-plosive burst (60-140 ms steep pitch drop) */
        float u = fauna_wrap01(call_t * 0.78f * rate_mul);
        float k0 = fauna_syll(u, 0.00f, 0.11f, 0.014f);
        float k1 = fauna_syll(u, 0.24f, 0.34f, 0.014f);
        amp = k0 + 0.82f * k1;
        if (k0 > 0.0f) {
            float p = u / 0.11f;
            semi = (7.5f - 13.5f * p) + tc * 4.0f;
            tract = 1.0f - 0.35f * p;
        } else if (k1 > 0.0f) {
            float p = (u - 0.24f) / 0.10f;
            semi = (5.5f - 12.0f * p) + tc * 4.0f;
            tract = 0.90f - 0.35f * p;
        } else {
            semi = -3.0f + tc * 4.0f;
            tract = 0.65f;
        }
        clk = (amp > 0.20f) ? 0.55f : 0.0f;
        break;
    }
    case FNA_SP_BEE_BUZZ:
    default: {
        /* 120-240 Hz periodic wingbeat buzz + spatial Doppler fly-by */
        float u = fauna_wrap01(call_t * 0.48f * rate_mul);
        amp = 0.30f + 0.70f * (0.5f - 0.5f * fm_cosf(FM_TWO_PI * u));
        semi = (1.8f + 1.2f * tens01) * fm_cosf(FM_PI * u) + tc * 5.0f;
        trill = 0.32f;
        break;
    }
    }

    *amp_out = fauna_clampf(amp, 0.0f, 1.0f);
    *semi_out = fauna_clampf(semi, -18.0f, 24.0f);
    *trill_amt = trill;
    *click_prob = clk;
    *tract_out = fauna_clampf(tract, 0.0f, 1.0f);
}

static void fauna_note_on(track_t *t, voice_t *v)
{
    uint32_t p = (uint32_t)(t - trk) % NPART;
    uint32_t vi = (uint32_t)(v - t->v);
    fauna_mem_t *fm = (fauna_mem_t *)ENG_MEM(p);
    fauna_vst_t *vs;

    if (vi >= FAUNA_POLY)
        return;
    vs = &fm->v[vi];
    memset(vs, 0, sizeof *vs);

    vs->rng = (v->age * 2654435761u) ^ ((p + 1u) * 0x9E3779B9u) ^ ((vi + 1u) * 0x85EBCA6Bu) ^ 0xFA621001u;
    vs->species = (uint8_t)clamp(t->p[P_E0], 0, FNA_SP_N - 1);

    /* Small Hopf/Bogdanov-Takens syrinx seed so dynamical ODE builds cleanly on sample 0 */
    vs->x  = 0.18f + 0.06f * fauna_rand_bi(&vs->rng);
    vs->y  = 0.04f * fauna_rand_bi(&vs->rng);
    vs->x2 = -0.15f + 0.05f * fauna_rand_bi(&vs->rng);
    vs->y2 = 0.03f * fauna_rand_bi(&vs->rng);

    vs->ph  = fauna_wrap01((float)v->ph[0] * (1.0f / 4294967296.0f));
    vs->ph2 = fauna_wrap01(vs->ph + 0.37f);
    vs->ph3 = fauna_wrap01(vs->ph + 0.71f);
    vs->mod_ph   = 0.0f;
    vs->trill_ph = 0.0f;
    vs->dop_ph   = 0.0f;
    vs->call_t   = 0.0f;
    vs->note_t   = 0.0f;
    vs->env_g    = (t->p[P_E1] == FNA_PLAY_BIOCALL) ? 0.85f : 1.0f;
    vs->env_p    = 0.0f;
    vs->tract_open = (vs->species == FNA_SP_BOVINE_MOO) ? 0.0f : 1.0f;
    vs->click_env = 0.85f;
    vs->inited   = 1u;
}

static void fauna_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t p_idx = (uint32_t)(t - trk) % NPART;
    uint32_t vi = (uint32_t)(v - t->v);
    fauna_mem_t *fm = (fauna_mem_t *)ENG_MEM(p_idx);
    fauna_vst_t *vs;
    const int16_t *p = t->p;

    if (vi >= FAUNA_POLY || n == 0u || n > CTL)
        return;
    vs = &fm->v[vi];
    if (!vs->inited)
        fauna_note_on(t, v);

    uint32_t sp   = (uint32_t)clamp(p[P_E0], 0, FNA_SP_N - 1);
    uint32_t play = (uint32_t)clamp(p[P_E1], 0, FNA_PLAY_N - 1);
    const fauna_sp_spec_t *spec = &FAUNA_SPEC[sp];

    float excit01   = fauna_clampf(((float)p[P_E2] + (float)(m->shape - (64 << 8)) * (0.5f / 256.0f)) * (1.0f / 127.0f), 0.0f, 1.0f);
    float tension01 = (float)clamp(p[P_E3], 0, 127) * (1.0f / 127.0f);
    float trachea01 = (float)clamp(p[P_E4], 0, 127) * (1.0f / 127.0f);
    float rate01    = (float)clamp(p[P_E5], 0, 127) * (1.0f / 127.0f);
    float spread01  = (float)clamp(p[P_E6], 0, 127) * (1.0f / 127.0f);
    float damp01    = (float)clamp(p[P_E7], 0, 127) * (1.0f / 127.0f);

    /* Base pitch increment from Felucca voice allocator */
    uint32_t base_inc = m->inc ? m->inc : 1u;
    float fine_mul = 1.0f + (float)m->fine * (1.0f / 4096.0f);
    float dt_tuned = fauna_clampf((float)base_inc * (1.0f / 4294967296.0f) * fine_mul, 1e-5f, 0.42f);

    /* Bio-call phrase modulation */
    float call_amp = 1.0f, call_semi = 0.0f, trill_amt = 0.0f, click_prob = 0.0f, call_tract = 1.0f;
    vs->note_t += (float)n * (1.0f / (float)FS);
    if (vs->note_t > 60.0f)
        vs->note_t = 60.0f;
    if (play == FNA_PLAY_BIOCALL) {
        fauna_biocall_eval(sp, vs->call_t, rate01, tension01, &call_amp, &call_semi, &trill_amt, &click_prob, &call_tract);
        vs->call_t += (float)n * (1.0f / (float)FS);
        if (vs->call_t > 60.0f)
            vs->call_t -= 60.0f;
    } else {
        /* TUNED mode: RATE adds subtle natural vibrato/flutter; TENSION shapes contour/bite */
        trill_amt = 0.12f * rate01;
        call_amp = 1.0f;
        call_semi = (tension01 - 0.5f) * 0.25f * (float)m->envq15 * (1.0f / 32768.0f);
        if (sp == FNA_SP_BOVINE_MOO)
            call_tract = fauna_clampf((vs->note_t - 0.04f) / 0.14f, 0.0f, 1.0f);
        else if (sp == FNA_SP_LION_ROAR)
            call_tract = 1.0f - fauna_clampf(vs->note_t / 0.65f, 0.0f, 1.0f);
    }

    vs->env_g += 0.28f * (call_amp - vs->env_g);
    vs->env_p += 0.28f * (call_semi - vs->env_p);
    vs->tract_open += 0.22f * (call_tract - vs->tract_open);

    /* Effective carrier/fundamental frequency */
    float f_hz;
    if (play == FNA_PLAY_TUNED) {
        f_hz = dt_tuned * (float)FS * fm_exp2f(vs->env_p * (1.0f / 12.0f));
    } else {
        float key_ratio = (dt_tuned * (float)FS) * (1.0f / 261.625565f);
        key_ratio = fauna_clampf(key_ratio, 0.25f, 4.0f);
        f_hz = spec->base_hz * key_ratio * fm_exp2f((vs->env_p + (tension01 - 0.5f) * 7.0f) * (1.0f / 12.0f));
    }

    float dt_trill = (4.0f + 22.0f * rate01) / (float)FS;
    float trill_depth = (play == FNA_PLAY_BIOCALL) ? (0.045f * trill_amt + 0.020f * tension01) : (0.018f * rate01);

    /* Vocal-tract dual formant ZDF SVF coefficients */
    float tr_scale = 0.52f + 1.18f * trachea01;
    float f1_base = spec->f1_hz;
    float f2_base = spec->f2_hz;
    if (sp == FNA_SP_LION_ROAR) {
        /* Open-to-closed pharyngeal F1/F2 sweep: 800->320 Hz, 1400->700 Hz */
        f1_base = 320.0f + 480.0f * vs->tract_open;
        f2_base = 700.0f + 700.0f * vs->tract_open;
    } else if (sp == FNA_SP_BOVINE_MOO) {
        /* Bilabial nasal murmur MM (~250 Hz) -> sustained oral tract (500 / 950 Hz) */
        f1_base = 250.0f + 250.0f * vs->tract_open;
        f2_base = 600.0f + 350.0f * vs->tract_open;
    }
    float f1_hz = f1_base * tr_scale;
    float f2_hz = f2_base * (0.60f + 1.05f * trachea01);
    if (play == FNA_PLAY_TUNED && sp != FNA_SP_CICADA && sp != FNA_SP_CRICKET) {
        /* Subtle pitch-tracking blend in TUNED mode so higher notes stay full */
        float track_f1 = f_hz * 1.4f;
        if (track_f1 > f1_hz)
            f1_hz = 0.65f * f1_hz + 0.35f * track_f1;
    }
    f1_hz = fauna_clampf(f1_hz, 80.0f, (float)FS * 0.40f);
    f2_hz = fauna_clampf(f2_hz, 160.0f, (float)FS * 0.43f);

    float g_f1 = fm_tanf(FM_PI * f1_hz / (float)FS);
    float k_f1 = spec->k_f1 * (1.35f - 0.55f * trachea01);
    float a1_f1 = 1.0f / (1.0f + g_f1 * (g_f1 + k_f1));
    float a2_f1 = g_f1 * a1_f1;
    float a3_f1 = g_f1 * a2_f1;

    float g_f2 = fm_tanf(FM_PI * f2_hz / (float)FS);
    float k_f2 = spec->k_f2 * (1.30f - 0.45f * trachea01);
    float a1_f2 = 1.0f / (1.0f + g_f2 * (g_f2 + k_f2));
    float a2_f2 = g_f2 * a1_f2;
    float a3_f2 = g_f2 * a2_f2;

    /* Broadband shriek noise bandpass ZDF SVF (~1.4-3.8 kHz, used by BARN OWL) */
    float fc_bp = fauna_clampf((2100.0f + 1200.0f * tension01) * (0.75f + 0.50f * trachea01), 900.0f, (float)FS * 0.40f);
    float g_bp = fm_tanf(FM_PI * fc_bp / (float)FS);
    float k_bp = 0.42f;
    float a1_bp = 1.0f / (1.0f + g_bp * (g_bp + k_bp));
    float a2_bp = g_bp * a1_bp;
    float a3_bp = g_bp * a2_bp;

    /* Output brightness / damping ZDF SVF (tracks P_E7 DAMP + m->cutoff) */
    int32_t cut_q8 = (p[P_E7] << 8) + m->cutoff + ((v->pitch16 - 60 * 16) << 1);
    float cut_c = fauna_clampf((float)cut_q8 * (1.0f / 256.0f), 0.0f, 127.0f);
    float fc_lp = 160.0f * fm_exp2f(cut_c * (7.20f / 127.0f));
    if (fc_lp > (float)FS * 0.44f) fc_lp = (float)FS * 0.44f;
    float g_lp = fm_tanf(FM_PI * fc_lp / (float)FS);
    float k_lp = 1.45f - 0.35f * damp01;
    float a1_lp = 1.0f / (1.0f + g_lp * (g_lp + k_lp));
    float a2_lp = g_lp * a1_lp;
    float a3_lp = g_lp * a2_lp;

    /* Tracheal waveguide delay length */
    float tr_dly_smp = spec->trachea_len * ((float)FS * (1.0f / 44100.0f)) * (0.45f + 1.15f * trachea01);
    tr_dly_smp = fauna_clampf(tr_dly_smp, 2.0f, (float)(FAUNA_TRACHEA_MAX - 3u));
    uint32_t tr_d0 = (uint32_t)tr_dly_smp;
    float tr_frac = tr_dly_smp - (float)tr_d0;
    float tr_refl = spec->trachea_refl * (0.25f + 0.75f * trachea01);

    float det_ratio = fm_exp2f((3.0f + 38.0f * spread01) * (1.0f / 1200.0f));
    float dt_mod = (sp == FNA_SP_CICADA)
                 ? fauna_clampf((120.0f + 210.0f * rate01) / (float)FS, 0.001f, 0.15f)
                 : (sp == FNA_SP_GROWL || sp == FNA_SP_LION_ROAR)
                   ? fauna_clampf((24.0f + 38.0f * rate01) / (float)FS, 0.0002f, 0.05f)
                   : (sp == FNA_SP_CRICKET)
                     ? fauna_clampf((32.0f + 65.0f * rate01) / (float)FS, 0.0004f, 0.08f)
                     : fauna_clampf((10.0f + 28.0f * rate01) / (float)FS, 0.0002f, 0.05f);
    float dt_dop = fauna_clampf((2.5f + 12.0f * rate01) / (float)FS, 0.00004f, 0.02f);

    float x = vs->x, y = vs->y, x2 = vs->x2, y2 = vs->y2;
    float f1_s1 = vs->f1_s1, f1_s2 = vs->f1_s2;
    float f2_s1 = vs->f2_s1, f2_s2 = vs->f2_s2;
    float bp_s1 = vs->bp_s1, bp_s2 = vs->bp_s2;
    float lp_s1 = vs->lp_s1, lp_s2 = vs->lp_s2;
    float tr_lp = vs->tr_lp;
    float dc_x = vs->dc_x, dc_y = vs->dc_y, nz_lp = vs->nz_lp;
    float env_g = vs->env_g;
    float click_env = vs->click_env;

    uint32_t i;
    for (i = 0u; i < n; i++) {
        vs->trill_ph = fauna_wrap01(vs->trill_ph + dt_trill);
        vs->mod_ph   = fauna_wrap01(vs->mod_ph + dt_mod);
        vs->dop_ph   = fauna_wrap01(vs->dop_ph + dt_dop);

        float trill_s = fm_sin_turns(vs->trill_ph);
        float dop_pitch = (sp == FNA_SP_BEE_BUZZ) ? (0.015f * fm_sin_turns(vs->dop_ph)) : 0.0f;
        float f_inst = f_hz * (1.0f + trill_depth * trill_s + dop_pitch);
        float dt_c = fauna_clampf(f_inst / (float)FS, 1e-5f, 0.42f);

        /* Aspiration turbulence noise */
        float wn = fauna_rand_bi(&vs->rng);
        nz_lp = nz_lp * 0.72f + wn * 0.28f;
        float breath = nz_lp * spec->breath_amt * (0.30f + 0.90f * excit01);

        /* Echolocation / tooth-impact click trigger */
        if (click_prob > 0.01f) {
            if (vs->mod_ph < dt_mod)
                click_env = 1.0f;
        }
        click_env = (click_env < 1e-12f) ? 0.0f : click_env * 0.965f;

        float src = 0.0f;
        switch (sp) {
        case FNA_SP_SONGBIRD: {
            /* Mindlin & Laje 2D avian syrinx Hopf/Stuart-Landau ODE (4x substepped symplectic Euler) */
            float mu = -0.02f + (0.28f + 1.15f * excit01) * env_g;
            float omega = FM_TWO_PI * dt_c;
            if (omega > 1.45f) omega = 1.45f;
            float h = omega * 0.25f;
            uint32_t s;
            for (s = 0u; s < 4u; s++) {
                float r2 = x * x + y * y;
                float x_new = x + h * y;
                float dy = -x_new + (mu - r2) * y + breath * 0.25f;
                y = fauna_clampf(y + h * dy, -3.5f, 3.5f);
                x = fauna_clampf(x_new, -3.5f, 3.5f);
            }
            float r2_out = x * x + y * y;
            float p_s = fm_tanh_adaa1((x + 0.30f * tension01 * (x * x - 0.5f * r2_out) + 0.38f * tension01 * x * x * x) * 0.78f,
                                      &vs->adaa_src_x1, &vs->adaa_src_F1);
            if (spread01 > 0.02f) {
                float omega2 = omega * det_ratio;
                if (omega2 > 1.45f) omega2 = 1.45f;
                float h2 = omega2 * 0.25f;
                for (s = 0u; s < 4u; s++) {
                    float r2_2 = x2 * x2 + y2 * y2;
                    float x_new = x2 + h2 * y2;
                    float dy = -x_new + (mu - r2_2) * y2;
                    y2 = fauna_clampf(y2 + h2 * dy, -3.5f, 3.5f);
                    x2 = fauna_clampf(x_new, -3.5f, 3.5f);
                }
                float p_s2 = fauna_tanhf(x2 * 0.78f);
                p_s = p_s * (1.0f - 0.35f * spread01) + p_s2 * spread01;
            }
            src = p_s * 0.72f + breath * 0.35f;
            break;
        }
        case FNA_SP_CICADA: {
            /* Rib-buckling pulse train driving high-Q tympanum oscillations + swarm */
            float rib = fm_sin_turns(vs->mod_ph);
            float rib_gate = 0.25f + 0.75f * (rib > 0.0f ? fm_powf(rib, 1.5f + 2.0f * excit01) : 0.0f);
            float fm_amt = 0.20f + 0.65f * tension01;
            float car1 = fm_sin_turns(vs->ph  + fm_amt * fm_sin_turns(vs->ph * 2.0f));
            float car2 = fm_sin_turns(vs->ph2 + fm_amt * fm_sin_turns(vs->ph2 * 2.0f));
            float car3 = fm_sin_turns(vs->ph3);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * det_ratio);
            vs->ph3 = fauna_wrap01(vs->ph3 + dt_c / det_ratio);
            float sw = car1 + spread01 * 0.55f * (car2 + car3);
            src = (sw / (1.0f + spread01)) * rib_gate * env_g + breath * 0.25f * rib_gate;
            break;
        }
        case FNA_SP_CRICKET: {
            /* File-and-scraper tooth-impact carrier modulated into crisp syllable pulses */
            float tooth = fm_sin_turns(vs->mod_ph);
            float tooth_env = 0.30f + 0.70f * (tooth > 0.0f ? tooth : 0.0f);
            float car = fm_sin_turns(vs->ph + (0.18f + 0.55f * tension01) * fm_sin_turns(vs->ph));
            float car2 = fm_sin_turns(vs->ph2);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * (1.0f + 0.015f * spread01));
            src = (0.75f * car + 0.35f * spread01 * car2) * tooth_env * env_g + click_env * wn * 0.18f;
            break;
        }
        case FNA_SP_TREEFROG: {
            /* Nasal harmonic vocal-sac pulse oscillator with tension-controlled harmonic saturation */
            float s_raw = fm_sin_turns(vs->ph + (0.35f + 0.75f * excit01) * fm_sin_turns(vs->ph));
            float s2 = fm_sin_turns(vs->ph2);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * det_ratio);
            float pulse = fauna_tanhf((s_raw + 0.45f * fm_sin_turns(vs->ph * 2.0f)) * (1.4f + 1.8f * tension01));
            src = (pulse * (1.0f - 0.30f * spread01) + s2 * 0.40f * spread01) * env_g + breath * 0.20f;
            break;
        }
        case FNA_SP_BULLFROG: {
            /* Deep glottal pulse + subharmonic gular rumble */
            float p0 = vs->ph;
            float glot = (p0 < 0.38f) ? fm_sin_turns(p0 * (1.0f / 0.38f)) : -0.25f * fm_sin_turns((p0 - 0.38f) * (1.0f / 0.62f));
            float sub  = fm_sin_turns(vs->ph2);
            float grd  = fm_sin_turns(vs->ph3);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * 0.50f);
            vs->ph3 = fauna_wrap01(vs->ph3 + dt_c * 1.50f * det_ratio);
            float fold = fauna_tanhf((glot + (0.28f + 0.45f * excit01) * sub + 0.25f * spread01 * grd) * (1.2f + 1.2f * tension01));
            src = fold * env_g + breath * 0.24f;
            break;
        }
        case FNA_SP_WOLF: {
            /* Expressive LF-glottal derivative pulse + breathy howl harmonics */
            float p0 = vs->ph;
            float te = 0.55f - 0.18f * excit01;
            float glot = (p0 < te) ? fm_sin_turns(p0 * (0.5f / te)) : -0.30f * fm_expf(-(p0 - te) * 8.0f);
            float pack = fm_sin_turns(vs->ph2 + 0.22f * fm_sin_turns(vs->ph2));
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * det_ratio);
            float osc = fauna_tanhf((glot * 1.15f + 0.35f * spread01 * pack) * (1.1f + 0.8f * tension01));
            src = osc * env_g + breath * (0.45f + 0.35f * (1.0f - env_g * 0.5f));
            break;
        }
        case FNA_SP_GROWL: {
            /* Diplophonic subharmonic fold oscillation + myoelastic flutter */
            float flutter = 0.65f + 0.35f * fm_sin_turns(vs->mod_ph + 0.18f * nz_lp);
            float p1 = fm_sin_turns(vs->ph  + (0.55f + 0.85f * excit01) * fm_sin_turns(vs->ph2));
            float p2 = fm_sin_turns(vs->ph2 + 0.35f * tension01 * p1);
            float p3 = fm_sin_turns(vs->ph3);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * (0.50f + 0.03f * spread01));
            vs->ph3 = fauna_wrap01(vs->ph3 + dt_c * det_ratio * 1.5f);
            float raw = fauna_tanhf((0.70f * p1 + 0.55f * p2 + 0.30f * spread01 * p3) * (1.4f + 1.5f * excit01));
            src = raw * flutter * env_g + breath * 0.55f;
            break;
        }
        case FNA_SP_CETACEAN: {
            /* Underwater harmonic syrinx whistle + echolocation click bursts */
            float w1 = fm_sin_turns(vs->ph + (0.12f + 0.50f * tension01) * fm_sin_turns(vs->ph * 2.0f));
            float w2 = fm_sin_turns(vs->ph2);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * det_ratio);
            float click = click_env * (fm_sin_turns(vs->ph * 3.0f) + 0.45f * wn) * (0.35f + 0.65f * excit01);
            float whistle = (w1 * (1.0f - 0.30f * spread01) + w2 * 0.45f * spread01) * env_g;
            src = whistle * 0.82f + click * 0.55f + breath * 0.18f;
            break;
        }
        case FNA_SP_AYAYMAMA: {
            /* Pure Hopf limit-cycle syrinx whistle (4x substepped symplectic Euler) */
            float mu = (env_g > 0.01f) ? (0.04f + (0.28f + 1.05f * excit01) * env_g) : -0.04f;
            float omega = FM_TWO_PI * dt_c;
            if (omega > 1.45f) omega = 1.45f;
            float h = omega * 0.25f;
            uint32_t s;
            for (s = 0u; s < 4u; s++) {
                float r2 = x * x + y * y;
                float x_new = x + h * y;
                float dy = -x_new + (mu - r2) * y + breath * 0.12f;
                y = fauna_clampf(y + h * dy, -3.5f, 3.5f);
                x = fauna_clampf(x_new, -3.5f, 3.5f);
            }
            float p_s = fauna_tanhf((x + 0.12f * tension01 * x * x * x) * 0.72f);
            if (spread01 > 0.02f) {
                float omega2 = omega * det_ratio;
                if (omega2 > 1.45f) omega2 = 1.45f;
                float h2 = omega2 * 0.25f;
                for (s = 0u; s < 4u; s++) {
                    float r2_2 = x2 * x2 + y2 * y2;
                    float x_new = x2 + h2 * y2;
                    float dy = -x_new + (mu - r2_2) * y2;
                    y2 = fauna_clampf(y2 + h2 * dy, -3.5f, 3.5f);
                    x2 = fauna_clampf(x_new, -3.5f, 3.5f);
                }
                p_s = p_s * (1.0f - 0.30f * spread01) + fauna_tanhf(x2 * 0.72f) * (0.45f * spread01);
            }
            float whisper = (play == FNA_PLAY_BIOCALL) ? (0.18f + 0.82f * env_g) : 1.0f;
            src = p_s * 0.78f * whisper + breath * 0.25f * whisper;
            break;
        }
        case FNA_SP_OWL_HOOT: {
            /* Paired breathy low-frequency syrinx resonators + soft breathy onset */
            float o1 = fm_sin_turns(vs->ph) + (0.10f + 0.18f * tension01) * fm_sin_turns(vs->ph * 2.0f);
            float o2 = fm_sin_turns(vs->ph2);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * (1.0f + 0.004f * spread01));
            float puff = (env_g > 0.03f) ? (0.45f + 0.85f * (1.0f - env_g)) : 0.10f;
            float hoot = fauna_tanhf((o1 * (1.0f - 0.25f * spread01) + o2 * (0.35f * spread01)) * (0.85f + 0.55f * excit01));
            src = hoot * 0.76f * env_g + breath * puff * 0.65f;
            break;
        }
        case FNA_SP_BARN_OWL: {
            /* Band-passed broadband aspiration shriek + inharmonic metallic fold modulation */
            float bv3 = wn - bp_s2;
            float bv1 = a1_bp * bp_s1 + a2_bp * bv3;
            float bv2 = bp_s2 + a2_bp * bp_s1 + a3_bp * bv3;
            bp_s1 = 2.0f * bv1 - bp_s1;
            bp_s2 = 2.0f * bv2 - bp_s2;

            float mod_f = fm_sin_turns(vs->ph2 + (0.45f + 0.75f * tension01) * fm_sin_turns(vs->ph3));
            float fold = fm_sin_turns(vs->ph + (0.40f + 0.80f * excit01) * mod_f + 0.16f * bv1);
            float fold2 = fm_sin_turns(vs->ph2);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * (1.414f + 0.18f * spread01));
            vs->ph3 = fauna_wrap01(vs->ph3 + dt_c * 2.732f);
            float shriek = fauna_tanhf((bv1 * (1.20f + 1.10f * excit01) + 0.68f * fold + 0.28f * spread01 * fold2) * 1.15f);
            src = shriek * (0.40f + 0.60f * env_g) * (env_g > 0.02f ? 1.0f : 0.08f) + breath * 0.35f * env_g;
            break;
        }
        case FNA_SP_LION_ROAR: {
            /* Infrasonic subharmonic fold bifurcation + heavy laryngeal turbulence */
            float p0 = vs->ph;
            float te = 0.52f - 0.18f * excit01;
            float glot = (p0 < te) ? fm_sin_turns(p0 * (0.5f / te)) : -0.35f * fm_expf(-(p0 - te) * 7.5f);
            float sub1 = fm_sin_turns(vs->ph2 + 0.45f * tension01 * glot);
            float sub2 = fm_sin_turns(vs->ph3 + 0.22f * nz_lp);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * (0.50f + 0.02f * spread01));
            vs->ph3 = fauna_wrap01(vs->ph3 + dt_c * 0.3333f * det_ratio);
            float turb = (nz_lp * 0.70f + wn * 0.30f) * (0.45f + 0.85f * excit01);
            float roar = fauna_tanhf((0.82f * glot + (0.48f + 0.40f * tension01) * sub1 + (0.28f + 0.30f * spread01) * sub2 + 0.42f * turb) * (1.30f + 1.10f * excit01));
            src = roar * env_g + breath * 0.40f;
            break;
        }
        case FNA_SP_BELLOW: {
            /* Resonant thoracic-horn brass-like vocal fold + slow breathing swell */
            float b1 = fm_sin_turns(vs->ph + (0.35f + 0.75f * excit01) * fm_sin_turns(vs->ph));
            float b2 = fm_sin_turns(vs->ph * 2.0f + 0.25f * tension01 * b1);
            float b3 = fm_sin_turns(vs->ph2);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * det_ratio);
            float horn = fauna_tanhf((0.78f * b1 + 0.38f * b2 + 0.34f * spread01 * b3) * (1.15f + 1.05f * tension01));
            src = horn * env_g + breath * 0.24f;
            break;
        }
        case FNA_SP_BOVINE_MOO: {
            /* Warm Rosenberg/LF glottal source feeding bilabial MM -> oral OOO tract */
            float p0 = vs->ph;
            float te = 0.62f - 0.16f * excit01;
            float glot = (p0 < te) ? fm_sin_turns(p0 * (0.5f / te)) : -0.22f * fm_expf(-(p0 - te) * 9.0f);
            float ch2 = fm_sin_turns(vs->ph2);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * det_ratio);
            float nasal_soft = 0.72f + 0.28f * vs->tract_open;
            float moo = fauna_tanhf((glot * 1.12f + 0.30f * spread01 * ch2) * (1.05f + 0.65f * tension01));
            src = moo * nasal_soft * env_g + breath * 0.20f;
            break;
        }
        case FNA_SP_CANID_BARK: {
            /* Short ballistic glottal-plosive burst + wide open oral cavity */
            float p0 = vs->ph;
            float te = 0.42f - 0.14f * excit01;
            float glot = (p0 < te) ? fm_sin_turns(p0 * (0.5f / te)) : -0.36f * fm_expf(-(p0 - te) * 10.5f);
            float snp = fm_sin_turns(vs->ph2 + 0.30f * tension01 * glot);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * det_ratio);
            float plos = (play == FNA_PLAY_BIOCALL) ? (click_env * wn * 0.48f) : ((vs->note_t < 0.06f) ? ((1.0f - vs->note_t / 0.06f) * wn * 0.42f) : 0.0f);
            float bark = fm_tanh_adaa1((glot * 1.25f + 0.36f * spread01 * snp) * (1.20f + 0.90f * tension01),
                                       &vs->adaa_src_x1, &vs->adaa_src_F1);
            src = (bark + plos) * env_g + breath * 0.26f;
            break;
        }
        case FNA_SP_BEE_BUZZ:
        default: {
            /* 120-240 Hz periodic wingbeat glottal comb wave + spatial Doppler AM */
            float am_dop = 0.78f + 0.22f * fm_sin_turns(vs->dop_ph);
            float w1 = 0.55f * fm_sin_turns(vs->ph)
                     + 0.35f * fm_sin_turns(vs->ph * 2.0f)
                     + 0.22f * fm_sin_turns(vs->ph * 3.0f)
                     + 0.14f * fm_sin_turns(vs->ph * 4.0f)
                     + (0.08f + 0.12f * excit01) * fm_sin_turns(vs->ph * 5.0f);
            float w2 = fm_sin_turns(vs->ph2) + 0.45f * fm_sin_turns(vs->ph2 * 2.0f);
            float w3 = fm_sin_turns(vs->ph3) + 0.35f * fm_sin_turns(vs->ph3 * 2.0f);
            vs->ph  = fauna_wrap01(vs->ph + dt_c);
            vs->ph2 = fauna_wrap01(vs->ph2 + dt_c * det_ratio);
            vs->ph3 = fauna_wrap01(vs->ph3 + dt_c / det_ratio);
            float comb = fm_tanh_adaa1((w1 + spread01 * 0.45f * (w2 + w3)) * (0.95f + 0.75f * tension01) / (1.0f + 0.65f * spread01),
                                       &vs->adaa_src_x1, &vs->adaa_src_F1);
            src = comb * am_dop * env_g + breath * 0.15f;
            break;
        }
        }

        /* Tracheal acoustic waveguide reflection (4-point Catmull-Rom Cubic Hermite) */
        uint32_t r0 = (vs->tr_wp + FAUNA_TRACHEA_MAX - tr_d0) % FAUNA_TRACHEA_MAX;
        uint32_t rm1 = (r0 + 1u) % FAUNA_TRACHEA_MAX;
        uint32_t r1 = (r0 + FAUNA_TRACHEA_MAX - 1u) % FAUNA_TRACHEA_MAX;
        uint32_t r2 = (r1 + FAUNA_TRACHEA_MAX - 1u) % FAUNA_TRACHEA_MAX;
        float d_rd = fm_hermite4(tr_frac, vs->tr_dl[rm1], vs->tr_dl[r0], vs->tr_dl[r1], vs->tr_dl[r2]);
        tr_lp = fm_flush(tr_lp * 0.42f + d_rd * 0.58f);
        float tr_sig = fm_flush(fauna_tanhf(src + tr_refl * tr_lp));
        vs->tr_dl[vs->tr_wp] = tr_sig;
        vs->tr_wp++;
        if (vs->tr_wp >= FAUNA_TRACHEA_MAX)
            vs->tr_wp = 0u;

        /* Dual Vocal-Tract ZDF Formant Resonators (F1 + F2) */
        float v3_1 = tr_sig - f1_s2;
        float v1_1 = a1_f1 * f1_s1 + a2_f1 * v3_1;
        float v2_1 = f1_s2 + a2_f1 * f1_s1 + a3_f1 * v3_1;
        f1_s1 = 2.0f * v1_1 - f1_s1;
        f1_s2 = 2.0f * v2_1 - f1_s2;

        float v3_2 = tr_sig - f2_s2;
        float v1_2 = a1_f2 * f2_s1 + a2_f2 * v3_2;
        float v2_2 = f2_s2 + a2_f2 * f2_s1 + a3_f2 * v3_2;
        f2_s1 = 2.0f * v1_2 - f2_s1;
        f2_s2 = 2.0f * v2_2 - f2_s2;

        float tract_mix = 0.25f + 0.65f * trachea01;
        float f2_w = (sp == FNA_SP_BOVINE_MOO) ? (0.12f + 0.32f * vs->tract_open) : 0.42f;
        float formed = tr_sig * (1.0f - 0.35f * tract_mix) + (v1_1 * 0.62f + v1_2 * f2_w) * tract_mix;

        /* Output brightness / damping ZDF SVF */
        float lv3 = formed - lp_s2;
        float lv1 = a1_lp * lp_s1 + a2_lp * lv3;
        float lv2 = lp_s2 + a2_lp * lp_s1 + a3_lp * lv3;
        lp_s1 = 2.0f * lv1 - lp_s1;
        lp_s2 = 2.0f * lv2 - lp_s2;

        float fout = (p[P_FTYPE] == 1) ? lv1 : (p[P_FTYPE] == 2 ? (formed - k_lp * lv1 - lv2) : lv2);

        /* DC blocker + smooth bioacoustic limiter */
        float dc = fout - dc_x + 0.9965f * dc_y;
        dc_x = fout;
        dc_y = dc;

        float y_out = fm_tanh_adaa1(dc * (spec->out_gain * 1.75f), &vs->adaa_out_x1, &vs->adaa_out_F1);
        int32_t samp = (int32_t)(y_out * 40500.0f);
        out[i] += voice_amp(samp, m, i);
    }

    vs->x = fauna_flushf(x);
    vs->y = fauna_flushf(y);
    vs->x2 = fauna_flushf(x2);
    vs->y2 = fauna_flushf(y2);
    vs->f1_s1 = fauna_flushf(f1_s1);
    vs->f1_s2 = fauna_flushf(f1_s2);
    vs->f2_s1 = fauna_flushf(f2_s1);
    vs->f2_s2 = fauna_flushf(f2_s2);
    vs->bp_s1 = fauna_flushf(bp_s1);
    vs->bp_s2 = fauna_flushf(bp_s2);
    vs->lp_s1 = fauna_flushf(lp_s1);
    vs->lp_s2 = fauna_flushf(lp_s2);
    vs->tr_lp = fauna_flushf(tr_lp);
    vs->dc_x  = fauna_flushf(dc_x);
    vs->dc_y  = fauna_flushf(dc_y);
    vs->nz_lp = fauna_flushf(nz_lp);
    vs->env_g = fauna_flushf(vs->env_g);
    vs->env_p = fauna_flushf(vs->env_p);
    vs->tract_open = fauna_flushf(vs->tract_open);
    vs->click_env = fauna_flushf(click_env);
}

/* ---------------------------------------------------------------------------
 * 32 Curated Factory Presets (BIO-CALL realism + TUNED playable textures; ZERO "INIT")
 *   Slots 0..15 preserved verbatim; Slots 16..31 cover Ayaymama, Nocturnal Cricket 2,
 *   Owl Hoot, Barn Owl (Lechuza), Lion Roar, Stag Bellow, Bovine Moo, Canid Bark, Bee Buzz.
 * {SPECIES, PLAY, EXCIT, TENSION, TRACHEA, RATE, SPREAD, DAMP}, {A,D,S,R}, fenv, mono, FX, PAT
 * --------------------------------------------------------------------------- */
static const preset_t FAUNA_PRESETS[32] = {
    { "DAWN WREN",  { FNA_SP_SONGBIRD,    FNA_PLAY_BIOCALL, 86, 74, 68, 72, 34,  98 }, {  4, 88, 114, 58 }, 16, 0, FX(0, 18, 32, 62), PAT(3)  },
    { "SYRINX FLT", { FNA_SP_SONGBIRD,    FNA_PLAY_TUNED,   76, 56, 62, 42, 28,  92 }, {  8, 84, 112, 48 }, 18, 0, FX(0, 24, 28, 52), PAT(4)  },
    { "SMR CICADA", { FNA_SP_CICADA,      FNA_PLAY_BIOCALL, 88, 64, 72, 68, 76, 108 }, { 14, 90, 116, 64 }, 12, 0, FX(0, 22, 24, 58), PAT(5)  },
    { "SWARM BUZZ", { FNA_SP_CICADA,      FNA_PLAY_TUNED,   78, 58, 66, 54, 84,  96 }, {  2, 82, 108, 42 }, 22, 0, FX(4, 30, 22, 44), PAT(13) },

    { "NGT CRICKT", { FNA_SP_CRICKET,     FNA_PLAY_BIOCALL, 84, 68, 74, 76, 42, 112 }, {  0, 84, 110, 44 }, 14, 0, FX(0, 14, 28, 56), PAT(7)  },
    { "CHIRP BELL", { FNA_SP_CRICKET,     FNA_PLAY_TUNED,   72, 52, 64, 48, 36,  94 }, {  0, 82,  68, 56 }, 24, 0, FX(0, 24, 34, 58), PAT(7)  },
    { "RAIN PEEPR", { FNA_SP_TREEFROG,    FNA_PLAY_BIOCALL, 82, 78, 70, 64, 26,  96 }, {  2, 84, 110, 48 }, 20, 0, FX(0, 16, 26, 54), PAT(3)  },
    { "REED QUACK", { FNA_SP_TREEFROG,    FNA_PLAY_TUNED,   74, 66, 58, 38, 32,  86 }, {  0, 76,  88, 34 }, 28, 0, FX(0, 22, 20, 38), PAT(6)  },

    { "BAYOU FROG", { FNA_SP_BULLFROG,    FNA_PLAY_BIOCALL, 90, 62, 54, 56, 38,  78 }, {  6, 88, 114, 52 }, 18, 1, FX(4, 12, 18, 48), PAT(2)  },
    { "GULAR BASS", { FNA_SP_BULLFROG,    FNA_PLAY_TUNED,   84, 54, 48, 28, 26,  72 }, {  0, 74,  96, 28 }, 32, 1, FX(6,  8,  0, 14), PAT(2)  },
    { "TMBR WOLF",  { FNA_SP_WOLF,        FNA_PLAY_BIOCALL, 86, 72, 64, 52, 48,  88 }, { 16, 92, 116, 72 }, 14, 0, FX(0, 26, 36, 70), PAT(5)  },
    { "PACK CHOIR", { FNA_SP_WOLF,        FNA_PLAY_TUNED,   78, 60, 68, 40, 72,  86 }, { 32, 92, 118, 78 }, 16, 0, FX(0, 38, 30, 66), PAT(5)  },

    { "BEAST SNRL", { FNA_SP_GROWL,       FNA_PLAY_BIOCALL, 96, 74, 56, 68, 52,  82 }, {  4, 86, 112, 44 }, 26, 1, FX(8, 14, 16, 38), PAT(1)  },
    { "SUB DIPLO",  { FNA_SP_GROWL,       FNA_PLAY_TUNED,   88, 62, 50, 44, 42,  76 }, {  0, 76, 102, 26 }, 34, 1, FX(8, 10,  0, 16), PAT(2)  },
    { "OCEAN WHAL", { FNA_SP_CETACEAN,    FNA_PLAY_BIOCALL, 82, 68, 66, 54, 58,  92 }, { 22, 94, 118, 82 }, 14, 0, FX(0, 34, 42, 78), PAT(5)  },
    { "SONAR LEAD", { FNA_SP_CETACEAN,    FNA_PLAY_TUNED,   74, 56, 60, 46, 44,  96 }, {  6, 84, 108, 54 }, 20, 0, FX(0, 28, 36, 62), PAT(4)  },

    /* 16..31: Lote A1 Bioacoustic Expansion */
    { "AYAYMAMA",   { FNA_SP_AYAYMAMA,    FNA_PLAY_BIOCALL, 80, 66, 60, 58, 28,  94 }, {  6, 90, 116, 68 }, 12, 0, FX(0, 20, 38, 74), PAT(5)  },
    { "POTOO FLT",  { FNA_SP_AYAYMAMA,    FNA_PLAY_TUNED,   72, 48, 58, 36, 32,  90 }, { 10, 86, 114, 54 }, 16, 0, FX(0, 24, 34, 64), PAT(4)  },
    { "GRILLO PRU", { FNA_SP_CRICKET,     FNA_PLAY_BIOCALL, 88, 72, 66, 88, 64, 114 }, {  0, 84, 112, 48 }, 12, 0, FX(0, 18, 32, 62), PAT(7)  },
    { "OWL HOOT",   { FNA_SP_OWL_HOOT,    FNA_PLAY_BIOCALL, 82, 58, 64, 52, 30,  78 }, { 12, 92, 116, 64 }, 14, 0, FX(0, 14, 34, 68), PAT(5)  },

    { "HOOT OCARN", { FNA_SP_OWL_HOOT,    FNA_PLAY_TUNED,   74, 52, 60, 38, 26,  84 }, {  8, 86, 110, 46 }, 18, 0, FX(0, 20, 28, 56), PAT(3)  },
    { "LECHUZA",    { FNA_SP_BARN_OWL,    FNA_PLAY_BIOCALL, 92, 78, 68, 62, 48, 108 }, {  2, 86, 112, 52 }, 20, 0, FX(4, 18, 30, 62), PAT(6)  },
    { "SHRIEK LD",  { FNA_SP_BARN_OWL,    FNA_PLAY_TUNED,   84, 68, 62, 44, 54, 102 }, {  0, 80,  96, 38 }, 26, 0, FX(6, 26, 26, 48), PAT(4)  },
    { "LION ROAR",  { FNA_SP_LION_ROAR,   FNA_PLAY_BIOCALL, 94, 72, 74, 54, 46,  80 }, {  8, 92, 116, 58 }, 24, 1, FX(8, 10, 20, 46), PAT(2)  },

    { "ROAR BASS",  { FNA_SP_LION_ROAR,   FNA_PLAY_TUNED,   88, 64, 66, 34, 32,  74 }, {  0, 78, 104, 28 }, 34, 1, FX(8,  6,  0, 14), PAT(8)  },
    { "STAG BELLO", { FNA_SP_BELLOW,      FNA_PLAY_BIOCALL, 86, 70, 68, 50, 40,  86 }, { 14, 92, 116, 62 }, 18, 1, FX(2, 16, 24, 56), PAT(5)  },
    { "HORN PAD",   { FNA_SP_BELLOW,      FNA_PLAY_TUNED,   78, 62, 64, 38, 66,  88 }, { 34, 94, 118, 76 }, 16, 0, FX(0, 36, 30, 68), PAT(5)  },
    { "PASTOR MOO", { FNA_SP_BOVINE_MOO,  FNA_PLAY_BIOCALL, 82, 58, 62, 52, 34,  82 }, { 10, 90, 114, 54 }, 16, 1, FX(0, 12, 18, 44), PAT(2)  },

    { "NASAL KEYS", { FNA_SP_BOVINE_MOO,  FNA_PLAY_TUNED,   76, 54, 60, 34, 30,  88 }, {  4, 82, 106, 40 }, 22, 0, FX(0, 22, 24, 48), PAT(6)  },
    { "CANID BARK", { FNA_SP_CANID_BARK,  FNA_PLAY_BIOCALL, 90, 74, 64, 60, 36,  96 }, {  0, 82, 108, 42 }, 22, 1, FX(4, 10, 22, 46), PAT(6)  },
    { "PLOSIV PLK", { FNA_SP_CANID_BARK,  FNA_PLAY_TUNED,   80, 66, 58, 28, 28,  92 }, {  0, 70,  48, 34 }, 28, 0, FX(2, 18, 26, 44), PAT(3)  },
    { "HORNET BZZ", { FNA_SP_BEE_BUZZ,    FNA_PLAY_BIOCALL, 86, 68, 62, 64, 62,  94 }, {  4, 88, 114, 48 }, 18, 0, FX(2, 24, 22, 46), PAT(13) },
};

static const engine_t ENG_FAUNA = {
    .name       = "FAUNA",
    .page_title = { "SYRINX", "TRACT" },
    .edit = {
        { "SPECIES", F_ENUM,   0, FNA_SP_N - 1,   0, N_FAUNA_SPECIES, 0 },
        { "PLAY",    F_ENUM,   0, FNA_PLAY_N - 1, 0, N_FAUNA_PLAY,    0 },
        { "EXCIT",   F_PCT,    0, 127,           76, 0,               0 },
        { "TENSION", F_PCT,    0, 127,           64, 0,               0 },
        { "TRACHEA", F_PCT,    0, 127,           62, 0,               0 },
        { "RATE",    F_PCT,    0, 127,           52, 0,               0 },
        { "SPREAD",  F_PCT,    0, 127,           36, 0,               0 },
        { "DAMP",    F_CUTOFF, 0, 127,           90, 0,               0 },
    },
    .presets  = FAUNA_PRESETS,
    .npresets = NELEM(FAUNA_PRESETS),
    .knob     = { P_E2, P_E3, P_E4, P_E5 },
    .poly     = FAUNA_POLY,
    .mem      = (uint16_t)sizeof(fauna_mem_t),
    .keep     = 0u,
    .note_on  = fauna_note_on,
    .render   = fauna_render,
};

#endif /* UNLEASHED_ENG_FAUNA_C */
