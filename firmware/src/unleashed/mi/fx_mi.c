/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Mutable Instruments Clouds (4-mode) & Beads (4-media) stereo send processors:
 *   G_RTYPE 9  CLD:GR - Clouds Granular
 *   G_RTYPE 10 CLD:ST - Clouds WSOLA Pitch/Time Stretch
 *   G_RTYPE 11 CLD:LP - Clouds Looping Delay
 *   G_RTYPE 12 CLD:SP - Clouds Spectral Madness (4096-pt STFT Phase Vocoder)
 *   G_RTYPE 13 BDS:DT - Beads Dirty Tape (8-bit mu-law + Wow & Flutter + caveman reverb)
 *   G_RTYPE 14 BDS:CT - Beads Clean Tape (12-bit + 2x stretch + caveman reverb)
 *   G_RTYPE 15 BDS:VN - Beads Vintage Digital (12-bit crisp + reverb)
 *   G_RTYPE 16 BDS:DG - Beads Digital (16-bit full fidelity + studio reverb) */
#ifndef UNLEASHED_MI_FX_C_H
#define UNLEASHED_MI_FX_C_H

#include "mi_fx.h"

static struct {
    int8_t pitch;    /* -24..+24 semitones (default 0) */
    uint8_t dens;    /* 0..127 density (default 78) */
    uint8_t pos;     /* 0..127 position / time (default 32) */
    uint8_t freeze;  /* 0..1 live buffer freeze */
    uint8_t inited;
} mifx;

static void mifx_ensure_defaults(void)
{
    if (!mifx.inited) {
        mifx.pitch = 0;
        mifx.dens = 96;
        mifx.pos = 16;
        mifx.freeze = 0;
        mifx.inited = 1;
    }
}

static void rev_mi_clear(void)
{
    mifx_ensure_defaults();
    mi_cld_clear();
    mi_bds_clear();
}

/* Global MI stereo send processor for G_RTYPE 9..16.
 * Adds mono mid (L+R)/2 to wet[0..n-1] and writes stereo side (L-R)/2 to side[0..n-1]. */
static __attribute__((noinline)) void rev_mi_run(int32_t rt, const int32_t *rev_in,
                                                 int32_t *wet, int32_t *side, uint32_t n)
{
    int32_t sz = clamp(song.g[G_RSIZE], 0, 127);
    int32_t dp = clamp(song.g[G_RDAMP], 0, 127);
    float fsz = (float)sz * (1.0f / 127.0f);
    float fdp = (float)dp * (1.0f / 127.0f);
    float fpos, fdens, fpitch;

    mifx_ensure_defaults();
    fpos = (float)mifx.pos * (1.0f / 127.0f);
    fdens = (float)mifx.dens * (1.0f / 127.0f);
    fpitch = (float)mifx.pitch;

    if (rt >= 9 && rt <= 12) {
        int32_t mode = rt - 9;
        /* Mode 1 (WSOLA) & Mode 2 (Looper): 0.0 is freshest, 1.0 is oldest; map 0..127 -> ~120..680ms */
        float pos = (mode == 1) ? (0.16f + fpos * 0.70f)
                  : (mode == 2) ? (0.20f + fpos * 0.75f)
                  : fpos;
        float size = 0.18f + fsz * 0.78f;
        /* In WSOLA (1) and Looper (2), texture < 0.5 is LP and > 0.5 is HP; keep 0.50 -> 0.14 warm LP */
        float texture = (mode == 1 || mode == 2) ? (0.50f - fdp * 0.36f)
                                                 : (0.15f + (1.0f - fdp) * 0.80f);
        float fb = (mode == 1 || mode == 2) ? (0.48f + fsz * 0.36f)
                                            : (0.16f + fsz * 0.56f);
        float rv = 0.24f + fsz * 0.62f;
        mi_cld_process(mode, rev_in, wet, side, n,
                       pos, size, fpitch, fdens, texture, fb, rv, (int32_t)mifx.freeze);
    } else if (rt >= 13 && rt <= 16) {
        int32_t media = rt - 13;
        /* Quadratic time curve: 0..40 explores 0..350ms right behind write head; 40..127 spans full 4..16s buffer */
        float tpos = fpos * fpos;
        /* Bipolar active grain density: 0..63 regular pulse (0.36->0.04), 64..127 random cloud (0.66->0.98) */
        float bdens = (mifx.dens < 64u)
                          ? (0.36f - ((float)mifx.dens / 63.0f) * 0.32f)
                          : (0.66f + ((float)(mifx.dens - 64u) / 63.0f) * 0.32f);
        /* SIZE 0..126 -> granular grain size; SIZE 127 unlocks Beads' Delay Mode! */
        float size = (sz >= 127) ? 1.0f : (0.18f + fsz * 0.72f);
        float shape = 0.20f + (1.0f - fdp) * 0.65f;
        float fb = 0.18f + fsz * 0.56f;
        float rv = 0.24f + fsz * 0.65f;
        float spread = 0.30f + (1.0f - fdp) * 0.50f;
        mi_bds_process(media, rev_in, wet, side, n,
                       tpos, size, shape, fpitch, bdens, fb, rv, spread, (int32_t)mifx.freeze);
    }
}

#endif /* UNLEASHED_MI_FX_C_H */
