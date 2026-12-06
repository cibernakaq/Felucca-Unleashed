/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 3 Carril 3A + Pro SoundFont 2.04 Expansion:
 *   Clean-room .sfz & SoundFont 2.04 (.sf2) Multi-Sample Parser & WAV RIFF PCM Loader
 *   - Supports .sfz (<control>, <global>, <group>, <region>, seq_length=, seq_position=, etc.)
 *   - Supports SoundFont 2.04 RIFF 'sfbk' ('sdta'/'smpl' 16-bit PCM + 'pdta' phdr/pbag/pgen/inst/ibag/igen/shdr)
 *   - Up to 128 key/velocity/round-robin zones (UL_SFZ_MAX_ZONES)
 *   - .pool PCM storage: 8 MiB on host/RFM1/WASM, 64 KiB on embedded flash (app.ld safe) */
#ifndef UNLEASHED_UL_MULTISAMPLE_H
#define UNLEASHED_UL_MULTISAMPLE_H

#include <stdint.h>

#define UL_SFZ_MAX_ZONES 128u
#define UL_SFZ_PATH_LEN  64u

#if defined(FM1CORE_RFM1) || defined(__EMSCRIPTEN__) || !defined(FELUCCA_FLASH) || !FELUCCA_FLASH || defined(_WIN32) || defined(__linux__) || defined(__APPLE__)
#define UL_SFZ_POOL_SAMPLES 4194304u  /* 4M x 2 B = 8 MiB PCM pool on host/RFM1/WASM */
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
    uint8_t  seq_length;
    uint8_t  seq_position;
    uint8_t  exclusive_class;
    int8_t   pan;
    uint8_t  root_set;
    char     sample[UL_SFZ_PATH_LEN];
} ul_sfz_zone_t;

typedef struct {
    uint32_t      zone_count;
    uint32_t      pool_used;
    uint8_t       loaded;
    uint8_t       is_sf2;
    uint8_t       manual_load;
    uint32_t      sf2_n_presets;
    int32_t       sf2_cur_preset;
    char          bank_name[32];
    char          preset_name[24];
    char          source_file[UL_SFZ_PATH_LEN];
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

typedef struct {
    uint8_t active;
    int8_t  preset_idx;
    char    file[UL_SFZ_PATH_LEN];
} ul_sf2_auto_req_t;
static ul_sf2_auto_req_t ul_sf2_auto_req __attribute__((section(".pool")));

static void                 ul_sfz_clear(void);
static int                  ul_sfz_parse_note(const char *s, int32_t *out_note);
static int                  ul_sfz_load_wav_memory(uint32_t zone_idx, const uint8_t *wav_buf, uint32_t wav_len);
static int                  ul_sfz_load_from_memory(const char *sfz_text, uint32_t sfz_len,
                                                    ul_sfz_read_fn read_cb, void *user);
static int                  ul_sfz_load_from_mem_table(const char *sfz_text, uint32_t sfz_len,
                                                       const ul_sfz_mem_file_t *files, uint32_t nfiles);
static int                  ul_sf2_load_from_memory(const uint8_t *sf2, uint32_t len,
                                                    int preset_idx, uint32_t *out_n_presets);
static const ul_sfz_zone_t *ul_sfz_find_zone(uint8_t note, uint8_t vel);
static const ul_sfz_zone_t *ul_sfz_find_zone_rr(uint8_t note, uint8_t vel, uint32_t rr_seq);
static const ul_sfz_zone_t *ul_sfz_first_loaded_zone(void);
static uint32_t             ul_sfz_zone_count(void);
static uint32_t             ul_sfz_loaded_count(void);

#endif /* UNLEASHED_UL_MULTISAMPLE_H */
