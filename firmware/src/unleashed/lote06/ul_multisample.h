/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 3 Carril 3A: Clean-room .sfz Multi-Sample Parser & WAV RIFF PCM Loader
 *   - Supports <global>, <group>, <region>, sample=, lokey=, hikey=, pitch_keycenter=,
 *     lovel=, hivel=, loop_mode= (no_loop, loop_continuous, loop_sustain, one_shot),
 *     loop_start=, loop_end=, offset=, tune= (cents), plus key= and <control> default_path=
 *   - Up to 32 key/velocity zones (UL_SFZ_MAX_ZONES)
 *   - .pool PCM storage: 4 MiB on host/RFM1/WASM, 64 KiB on embedded flash (app.ld safe) */
#ifndef UNLEASHED_UL_MULTISAMPLE_H
#define UNLEASHED_UL_MULTISAMPLE_H

#include <stdint.h>

#define UL_SFZ_MAX_ZONES 32u
#define UL_SFZ_PATH_LEN  64u

#if defined(FM1CORE_RFM1) || defined(__EMSCRIPTEN__) || !defined(FELUCCA_FLASH) || !FELUCCA_FLASH || defined(_WIN32) || defined(__linux__) || defined(__APPLE__)
#define UL_SFZ_POOL_SAMPLES 2097152u  /* 4 * 1024 * 1024 bytes (4 MiB) */
#else
#define UL_SFZ_POOL_SAMPLES 32768u    /* 64 KiB so embedded app.ld never overflows */
#endif

enum {
    UL_SFZ_LOOP_NONE = 0,     /* no_loop */
    UL_SFZ_LOOP_CONTINUOUS,   /* loop_continuous */
    UL_SFZ_LOOP_SUSTAIN,      /* loop_sustain */
    UL_SFZ_LOOP_ONE_SHOT      /* one_shot */
};

typedef struct {
    uint32_t pcm_off;
    uint32_t len;
    uint32_t loop_start;
    uint32_t loop_end;
    uint32_t offset;
    uint32_t sr_hz;
    uint32_t rate_q16;
    int16_t  tune_cents;
    uint8_t  lokey;
    uint8_t  hikey;
    uint8_t  pitch_keycenter;
    uint8_t  lovel;
    uint8_t  hivel;
    uint8_t  loop_mode;
    uint8_t  has_loop_end;
    uint8_t  loaded;
    char     sample[UL_SFZ_PATH_LEN];
} ul_sfz_zone_t;

typedef struct {
    uint32_t      zone_count;
    uint32_t      pool_used;
    uint8_t       loaded;
    ul_sfz_zone_t zones[UL_SFZ_MAX_ZONES];
} ul_sfz_bank_t;

typedef int (*ul_sfz_read_fn)(const char *sample_path, const uint8_t **out_buf, uint32_t *out_len, void *user);

typedef struct {
    const char    *name;
    const uint8_t *data;
    uint32_t       size;
} ul_sfz_mem_file_t;

static int16_t       ul_sfz_pool[UL_SFZ_POOL_SAMPLES] __attribute__((section(".pool")));
static ul_sfz_bank_t ul_sfz_bank __attribute__((section(".pool")));

static void                 ul_sfz_clear(void);
static int                  ul_sfz_parse_note(const char *s, int32_t *out_note);
static int                  ul_sfz_load_wav_memory(uint32_t zone_idx, const uint8_t *wav_buf, uint32_t wav_len);
static int                  ul_sfz_load_from_memory(const char *sfz_text, uint32_t sfz_len,
                                                    ul_sfz_read_fn read_cb, void *user);
static int                  ul_sfz_load_from_mem_table(const char *sfz_text, uint32_t sfz_len,
                                                       const ul_sfz_mem_file_t *files, uint32_t nfiles);
static const ul_sfz_zone_t *ul_sfz_find_zone(uint8_t note, uint8_t vel);
static const ul_sfz_zone_t *ul_sfz_first_loaded_zone(void);
static uint32_t             ul_sfz_zone_count(void);
static uint32_t             ul_sfz_loaded_count(void);

#endif /* UNLEASHED_UL_MULTISAMPLE_H */
