/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Expanded 16-preset bank + constant-power pan compensation trim for #11 NOISE
 * without modifying the upstream Felucca-Engines submodule (`firmware/engines/`).
 */
#ifndef UNLEASHED_UL_NOISE_BANK_H
#define UNLEASHED_UL_NOISE_BANK_H

static void ul_noise_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    int32_t pre[CTL];
    uint32_t i;
    if (n > CTL) {
        noise_render(t, v, out, n, m);
        return;
    }
    for (i = 0u; i < n; i++)
        pre[i] = out[i];
    noise_render(t, v, out, n, m);
    for (i = 0u; i < n; i++) {
        int32_t d = out[i] - pre[i];
        out[i] = pre[i] + (d * 6) / 5;
    }
}

/* {MODE, COLR, FREQ, RES, TRK, DENS, DRFT, CRSH / CLK} */
static const preset_t UL_NOISE_PRESETS[] = {
    {"WIND",       {NZ_ANLG,  64,  70, 100, 127,   0, 70,  0}, {90, 90, 110, 90},  0, 0, FX( 0, 30, 20, 80), PAT(5)},
    {"RAIN",       {NZ_DUST,  30,  88,  80,  64, 105, 40,  0}, {10, 90, 127, 70},  0, 0, FX( 0,  0, 20, 70), PAT(5)},
    {"ARCADE",     {NZ_LFSR,   0, 127,   0, 127, 112,  0, 84}, { 0, 80,   0, 50},  0, 0, FX( 0,  0, 10, 20), PAT(3)},
    {"METAL",      {NZ_META,   0, 100,  40, 100,  32,  0,  0}, { 0, 75,  40, 60}, 10, 0, FX( 0, 20, 30, 45), PAT(7)},
    {"SUB SURF",   {NZ_ANLG, 112,  42,  62,  24,   0, 88,  0}, {76, 86, 118, 96}, 18, 0, FX( 0, 34, 24, 72), PAT(5)},
    {"CRYST DUST", {NZ_DUST,  12, 104, 108,  96,  82, 54, 14}, { 8, 84, 112, 78},  0, 0, FX( 0, 28, 42, 76), PAT(7)},
    {"VINYL CRKL", {NZ_DUST,  78,  76,  46,  20,  58, 32, 24}, { 6, 70, 118, 56},  0, 0, FX( 4,  0, 12, 34), PAT(5)},
    {"TAPE HISS",  {NZ_ANLG,  82,  74,  18,  16,  18, 26,  0}, {34, 88, 120, 74},  0, 0, FX( 2, 18, 16, 48), PAT(5)},
    {"JET SWEEP",  {NZ_ANLG,  28,  56, 114,  84,   0, 48,  0}, {64, 96,  94, 84}, 52, 0, FX(10, 44, 34, 68), PAT(5)},
    {"FM TELEM",   {NZ_LFSR,  16,  96,  72, 110,  64, 68, 48}, { 0, 68,  76, 44}, 20, 0, FX( 0, 16, 38, 46), PAT(3)},
    {"RETRO ZAP",  {NZ_LFSR,   0, 118,  36, 127,  96, 22, 72}, { 0, 44,   0, 26}, 48, 0, FX( 6,  0, 22, 30), PAT(1)},
    {"GLASS HISS", {NZ_ANLG,  18,  98,  92, 116,  12, 42,  0}, {48, 86, 114, 86}, 24, 0, FX( 0, 42, 32, 82), PAT(5)},
    {"STATIC DRN", {NZ_LFSR,  56,  78,  64,  96,  16, 52, 36}, {42, 92, 122, 88}, 16, 0, FX(12, 30, 28, 72), PAT(8)},
    {"METL BELL",  {NZ_META,   8, 108,  52, 118,  96, 10, 12}, { 0, 72,  18, 62}, 28, 0, FX( 0, 24, 34, 64), PAT(7)},
    {"THUNDER",    {NZ_ANLG, 124,  34,  42,  16,  34, 96, 12}, {12, 98,  48, 98}, 36, 0, FX(18, 10, 36, 88), PAT(8)},
    {"SNARE BURST",{NZ_ANLG,  14,  96,  38,  48,  42,  0, 18}, { 0, 42,   0, 30}, 32, 0, FX(12,  0, 10, 34), PAT(12)},
};

static const engine_t ENG_NOISE_UL = {
    .name = "NOISE",
    .page_title = {"SRC", "MOVE"},
    .edit = {
        {"MODE", F_ENUM, 0, 3, 0, N_NOISE_MODE, 0},
        {"COLR", F_PCT, 0, 127, 64, 0, 0},
        {"FREQ", F_CUTOFF, 0, 127, 80, 0, 0},
        {"RES", F_PCT, 0, 127, 30, 0, 0},
        {"TRK", F_PCT, 0, 127, 64, 0, 0},
        {"DENS", F_PCT, 0, 127, 0, 0, 0},
        {"DRFT", F_PCT, 0, 127, 0, 0, 0},
        {"CRSH", F_PCT, 0, 127, 0, 0, 0},
    },
    .presets = UL_NOISE_PRESETS,
    .npresets = NELEM(UL_NOISE_PRESETS),
    .note_on = noise_note_on,
    .render = ul_noise_render,
    .knob = {P_E2, P_E3, P_E1, P_REL},
    .keep = 0xF3,
    .desc = noise_desc,
};

#endif /* UNLEASHED_UL_NOISE_BANK_H */
