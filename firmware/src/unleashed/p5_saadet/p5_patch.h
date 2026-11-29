/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Kerem Kilic (Ellic Studio) */
/* Rev-4 wire patches (ported from Saadet prophet_patch.c).
 * Sequential's 2025 v1.03 files use ID 0x32 and 19 full packed groups (133 raw bytes).
 * The 1.4 MIDI guide instead says ID 0x31 and 128 raw bytes. Keep both explicit layouts,
 * including every opaque byte; interpreting a parameter never modifies its stored value. */
#pragma once
#include <stdint.h>
#include <string.h>

#define P5S_RAW_MAX 133u
#define P5S_FRAME_MAX 159u

enum {
    P5S_FREQ_A, P5S_FREQ_B, P5S_FINE_B, P5S_SAW_A, P5S_PULSE_A,
    P5S_SAW_B, P5S_TRI_B, P5S_PULSE_B, P5S_PW_A, P5S_PW_B,
    P5S_SYNC, P5S_LOW_B, P5S_KEY_B, P5S_GLIDE, P5S_LEVEL_A, P5S_LEVEL_B,
    P5S_NOISE, P5S_CUTOFF, P5S_RESONANCE, P5S_KEY_FILTER, P5S_FILTER_REV,
    P5S_LFO_RATE, P5S_LFO_INITIAL, P5S_LFO_SAW, P5S_LFO_TRI, P5S_LFO_PULSE,
    P5S_WHEEL_MIX, P5S_WHEEL_FREQ_A, P5S_WHEEL_FREQ_B, P5S_WHEEL_PW_A,
    P5S_WHEEL_PW_B, P5S_WHEEL_FILTER, P5S_POLY_ENV, P5S_POLY_B,
    P5S_POLY_FREQ, P5S_POLY_PW, P5S_POLY_FILTER, P5S_VINTAGE,
    P5S_PRESS_FILTER, P5S_PRESS_LFO, P5S_ENV_FILTER, P5S_VEL_FILTER,
    P5S_VEL_AMP, P5S_ATTACK_FILTER, P5S_ATTACK_AMP, P5S_DECAY_FILTER,
    P5S_DECAY_AMP, P5S_SUSTAIN_FILTER, P5S_SUSTAIN_AMP, P5S_RELEASE_FILTER,
    P5S_RELEASE_AMP, P5S_RELEASE_ON, P5S_UNISON, P5S_UNISON_COUNT,
    P5S_UNISON_DETUNE,
    P5S_NAME = 65, P5S_NAME_LEN = 20, P5S_BEND = 86, P5S_RETRIGGER = 87
};

typedef struct {
    uint8_t raw[P5S_RAW_MAX];
    uint8_t size, model, command, group, program;
} p5s_patch_t;

static void p5s_patch_init(p5s_patch_t *p)
{
    memset(p, 0, sizeof *p);
    p->size = P5S_RAW_MAX;
    p->model = 0x32;
    p->command = 3;
    p->raw[P5S_FREQ_A] = p->raw[P5S_FREQ_B] = 24;
    p->raw[P5S_FINE_B] = 0;
    p->raw[P5S_VINTAGE] = 0;       /* 0: stable Rev 4 .. 127: loose Rev 1 */
    p->raw[P5S_SAW_A] = p->raw[P5S_KEY_B] = 1;
    p->raw[P5S_PW_A] = p->raw[P5S_PW_B] = 64;
    p->raw[P5S_LEVEL_A] = p->raw[P5S_CUTOFF] = 127;
    p->raw[P5S_FILTER_REV] = 1;    /* 0: Rev 1/2 (SSI); 1: Rev 3/4 (Curtis) */
    p->raw[P5S_DECAY_FILTER] = p->raw[P5S_DECAY_AMP] = 60;
    p->raw[P5S_SUSTAIN_FILTER] = p->raw[P5S_SUSTAIN_AMP] = 127;
    p->raw[P5S_RELEASE_FILTER] = p->raw[P5S_RELEASE_AMP] = 35;
    p->raw[P5S_RELEASE_ON] = 1;
    p->raw[P5S_BEND] = 1;          /* +-2 semitones default */
    p->raw[P5S_UNISON_COUNT] = 5;
    memset(p->raw + P5S_NAME, ' ', P5S_NAME_LEN);
    memcpy(p->raw + P5S_NAME, "P5 INIT", 7);
}

/* Atomic on error, including malformed masks and extra/truncated bytes. */
static int p5s_patch_decode(p5s_patch_t *out, const uint8_t *f, uint32_t n)
{
    p5s_patch_t p;
    uint32_t start, packed, size, pos = 0, i, j;
    if (!f || n < 5u || f[0] != 0xF0u || f[n - 1u] != 0xF7u || f[1] != 1u ||
        (f[2] != 0x32u && f[2] != 0x31u) || (f[3] != 2u && f[3] != 3u))
        return 0;
    start = f[3] == 2u ? 6u : 4u;
    if (n <= start || (f[3] == 2u && (f[4] > 9u || f[5] > 39u)))
        return 0;
    packed = n - start - 1u;
    size = packed == 152u ? 133u : packed == 147u ? 128u : 0u;
    if (!size)
        return 0;
    memset(&p, 0, sizeof p);
    p.size = (uint8_t)size;
    p.model = f[2];
    p.command = f[3];
    if (p.command == 2u) {
        p.group = f[4];
        p.program = f[5];
    }
    for (i = start; i < n - 1u;) {
        uint32_t k = size - pos < 7u ? size - pos : 7u, mask = f[i++];
        if (mask >= 128u || (mask >> k))
            return 0;
        for (j = 0; j < k; j++) {
            uint32_t b = f[i++];
            if (b >= 128u)
                return 0;
            p.raw[pos++] = (uint8_t)(b | (((mask >> j) & 1u) << 7));
        }
    }
    *out = p;
    return 1;
}

static uint32_t p5s_patch_encode(const p5s_patch_t *p, uint8_t *f, uint32_t cap)
{
    uint32_t size = p->size, n = p->command == 2u ? 6u : 4u, pos, j;
    if ((size != 128u && size != 133u) || (p->model != 0x31u && p->model != 0x32u) ||
        (p->command != 2u && p->command != 3u) ||
        (p->command == 2u && (p->group > 9u || p->program > 39u)) ||
        cap < n + size + (size + 6u) / 7u + 1u)
        return 0;
    f[0] = 0xF0u;
    f[1] = 1u;
    f[2] = p->model;
    f[3] = p->command;
    if (p->command == 2u) {
        f[4] = p->group;
        f[5] = p->program;
    }
    for (pos = 0; pos < size;) {
        uint32_t k = size - pos < 7u ? size - pos : 7u, mask = n++;
        f[mask] = 0;
        for (j = 0; j < k; j++, pos++) {
            f[mask] |= (uint8_t)((p->raw[pos] >> 7) << j);
            f[n++] = p->raw[pos] & 127u;
        }
    }
    f[n++] = 0xF7u;
    return n;
}

static void p5s_patch_name(char *name, const p5s_patch_t *p)
{
    uint32_t end = 0, i;
    for (i = 0; i < P5S_NAME_LEN; i++) {
        uint8_t c = p->raw[P5S_NAME + i];
        name[i] = (char)(c >= 32u && c <= 126u ? c : ' ');
        if (name[i] != ' ')
            end = i + 1u;
    }
    name[end] = 0;
}
