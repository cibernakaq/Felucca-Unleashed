/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Memory-only (NO_STDIO) single-header audio decoders for Vocoder File Modulator Deck:
 *   - WAV / AIFF / RF64 / W64 (dr_wav.h)
 *   - MP3 (dr_mp3.h)
 *   - FLAC / Ogg-FLAC (dr_flac.h)
 *   - OGG Vorbis (stb_vorbis.c)
 * Compiles cleanly on Windows, Linux, Android, and Emscripten -sFILESYSTEM=0 Wasm. */
#ifndef UNLEASHED_UL_VOC_DECODERS_C
#define UNLEASHED_UL_VOC_DECODERS_C

#if !defined(__PI32V2__)

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifdef __attribute__
#pragma push_macro("__attribute__")
#undef __attribute__
#define UL_VOC_RESTORE_ATTR 1
#endif

#define DR_WAV_NO_STDIO
#define DR_WAV_NO_WCHAR
#define DR_WAV_IMPLEMENTATION
#define DRWAV_API static
#define DRWAV_PRIVATE static
#include "../../../../third_party/audio_decoders/dr_wav.h"

#define DR_MP3_NO_STDIO
#define DR_MP3_IMPLEMENTATION
#define DRMP3_API static
#define DRMP3_PRIVATE static
#include "../../../../third_party/audio_decoders/dr_mp3.h"

#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_WCHAR
#define DR_FLAC_IMPLEMENTATION
#define DRFLAC_API static
#define DRFLAC_PRIVATE static
#include "../../../../third_party/audio_decoders/dr_flac.h"

#define STB_VORBIS_NO_STDIO
#include "../../../../third_party/audio_decoders/stb_vorbis.c"

#ifdef UL_VOC_RESTORE_ATTR
#pragma pop_macro("__attribute__")
#undef UL_VOC_RESTORE_ATTR
#endif
#undef L
#undef C
#undef R
#undef PLAYBACK_MONO
#undef PLAYBACK_LEFT
#undef PLAYBACK_RIGHT
#undef TRUE
#undef FALSE
#undef CHECK
#undef MAX_BLOCKSIZE_LOG
#undef MAX_BLOCKSIZE
#undef LINE_OP
#undef DECODE
#undef DECODE_RAW
#undef CODEBOOK_ELEMENT
#undef CODEBOOK_ELEMENT_FAST
#undef CODEBOOK_ELEMENT_BASE
#undef CODEBOOK_LIMIT
#undef SAMPLE_unknown
#undef NO_CODE
#undef INVALID_BITS
#undef EOP
#undef STBV_NOTUSED
#undef STBV_CDECL

#define UL_VOC_DEC_CHUNK 1024u

typedef struct {
    double   step;
    double   pos;
    float    prev_s;
    uint32_t out_n;
    uint8_t  started;
} ul_voc_resamp_t;

static void ul_voc_resamp_init(ul_voc_resamp_t *r, uint32_t src_sr)
{
    r->step = (double)src_sr / 44100.0;
    r->pos = 1.0;
    r->prev_s = 0.0f;
    r->out_n = 0u;
    r->started = 0u;
}

static void ul_voc_resamp_push(ul_voc_resamp_t *r, const float *interleaved,
                               uint32_t nch, uint32_t frames, float *mono_scratch)
{
    uint32_t i, c;
    if (!frames || r->out_n >= UL_VOC_FILE_MAX)
        return;
    if (nch == 1u) {
        for (i = 0u; i < frames; i++)
            mono_scratch[1u + i] = interleaved[i];
    } else if (nch == 2u) {
        for (i = 0u; i < frames; i++)
            mono_scratch[1u + i] = 0.5f * (interleaved[2u * i] + interleaved[2u * i + 1u]);
    } else {
        float inv = 1.0f / (float)nch;
        for (i = 0u; i < frames; i++) {
            float acc = 0.0f;
            for (c = 0u; c < nch; c++)
                acc += interleaved[i * nch + c];
            mono_scratch[1u + i] = acc * inv;
        }
    }
    if (!r->started) {
        mono_scratch[0] = mono_scratch[1];
        r->pos = 1.0;
        r->started = 1u;
    } else {
        mono_scratch[0] = r->prev_s;
    }
    while (r->pos < (double)frames && r->out_n < UL_VOC_FILE_MAX) {
        uint32_t idx0 = (uint32_t)r->pos;
        float frac = (float)(r->pos - (double)idx0);
        float s0 = mono_scratch[idx0];
        float s1 = mono_scratch[idx0 + 1u];
        float fv = s0 + (s1 - s0) * frac;
        if (!(fv >= -1.0f && fv <= 1.0f))
            fv = fv > 1.0f ? 1.0f : (fv < -1.0f ? -1.0f : 0.0f);
        long sv = lroundf(fv * 32767.0f);
        if (sv > 32767L) sv = 32767L;
        if (sv < -32767L) sv = -32767L;
        ul_voc_file_buf[r->out_n++] = (int16_t)sv;
        r->pos += r->step;
    }
    r->prev_s = mono_scratch[frames];
    r->pos -= (double)frames;
}

static void ul_voc_resamp_finish(ul_voc_resamp_t *r)
{
    if (r->started && r->pos <= 0.5 && r->out_n < UL_VOC_FILE_MAX) {
        float fv = r->prev_s;
        if (!(fv >= -1.0f && fv <= 1.0f))
            fv = fv > 1.0f ? 1.0f : (fv < -1.0f ? -1.0f : 0.0f);
        long sv = lroundf(fv * 32767.0f);
        if (sv > 32767L) sv = 32767L;
        if (sv < -32767L) sv = -32767L;
        ul_voc_file_buf[r->out_n++] = (int16_t)sv;
    }
}

static void ul_voc_copy_name(char *dst, uint32_t cap, const char *src)
{
    const char *base = src;
    uint32_t i = 0u;
    if (!cap) return;
    if (!src || !src[0]) {
        dst[0] = 0;
        return;
    }
    while (*src) {
        if (*src == '/' || *src == '\\')
            base = src + 1;
        src++;
    }
    while (base[i] && i + 1u < cap) {
        dst[i] = base[i];
        i++;
    }
    dst[i] = 0;
}

static int ul_voc_decode_wav(const uint8_t *data, uint32_t len, uint32_t *out_n, uint32_t *out_sr)
{
    drwav wav;
    if (!drwav_init_memory(&wav, data, (size_t)len, NULL))
        return 0;
    if (wav.channels == 0u || wav.channels > 16u || wav.sampleRate < 4000u || wav.sampleRate > 192000u) {
        drwav_uninit(&wav);
        return 0;
    }
    float *pcm = (float *)malloc((size_t)UL_VOC_DEC_CHUNK * wav.channels * sizeof(float));
    float *mono = (float *)malloc((size_t)(UL_VOC_DEC_CHUNK + 1u) * sizeof(float));
    if (!pcm || !mono) {
        free(pcm);
        free(mono);
        drwav_uninit(&wav);
        return 0;
    }
    ul_voc_resamp_t r;
    ul_voc_resamp_init(&r, wav.sampleRate);
    while (r.out_n < UL_VOC_FILE_MAX) {
        drwav_uint64 got = drwav_read_pcm_frames_f32(&wav, UL_VOC_DEC_CHUNK, pcm);
        if (got == 0u) break;
        ul_voc_resamp_push(&r, pcm, wav.channels, (uint32_t)got, mono);
    }
    ul_voc_resamp_finish(&r);
    free(pcm);
    free(mono);
    drwav_uninit(&wav);
    *out_n = r.out_n;
    *out_sr = wav.sampleRate;
    return r.out_n >= 32u ? 1 : 0;
}

static int ul_voc_decode_mp3(const uint8_t *data, uint32_t len, uint32_t *out_n, uint32_t *out_sr)
{
    drmp3 mp3;
    if (!drmp3_init_memory(&mp3, data, (size_t)len, NULL))
        return 0;
    if (mp3.channels == 0u || mp3.channels > 16u || mp3.sampleRate < 4000u || mp3.sampleRate > 192000u) {
        drmp3_uninit(&mp3);
        return 0;
    }
    float *pcm = (float *)malloc((size_t)UL_VOC_DEC_CHUNK * mp3.channels * sizeof(float));
    float *mono = (float *)malloc((size_t)(UL_VOC_DEC_CHUNK + 1u) * sizeof(float));
    if (!pcm || !mono) {
        free(pcm);
        free(mono);
        drmp3_uninit(&mp3);
        return 0;
    }
    ul_voc_resamp_t r;
    ul_voc_resamp_init(&r, mp3.sampleRate);
    while (r.out_n < UL_VOC_FILE_MAX) {
        drmp3_uint64 got = drmp3_read_pcm_frames_f32(&mp3, UL_VOC_DEC_CHUNK, pcm);
        if (got == 0u) break;
        ul_voc_resamp_push(&r, pcm, mp3.channels, (uint32_t)got, mono);
    }
    ul_voc_resamp_finish(&r);
    free(pcm);
    free(mono);
    drmp3_uninit(&mp3);
    *out_n = r.out_n;
    *out_sr = mp3.sampleRate;
    return r.out_n >= 32u ? 1 : 0;
}

static int ul_voc_decode_flac(const uint8_t *data, uint32_t len, uint32_t *out_n, uint32_t *out_sr)
{
    drflac *flac = drflac_open_memory(data, (size_t)len, NULL);
    if (!flac)
        return 0;
    if (flac->channels == 0u || flac->channels > 16u || flac->sampleRate < 4000u || flac->sampleRate > 192000u) {
        drflac_close(flac);
        return 0;
    }
    float *pcm = (float *)malloc((size_t)UL_VOC_DEC_CHUNK * flac->channels * sizeof(float));
    float *mono = (float *)malloc((size_t)(UL_VOC_DEC_CHUNK + 1u) * sizeof(float));
    if (!pcm || !mono) {
        free(pcm);
        free(mono);
        drflac_close(flac);
        return 0;
    }
    ul_voc_resamp_t r;
    ul_voc_resamp_init(&r, flac->sampleRate);
    while (r.out_n < UL_VOC_FILE_MAX) {
        drflac_uint64 got = drflac_read_pcm_frames_f32(flac, UL_VOC_DEC_CHUNK, pcm);
        if (got == 0u) break;
        ul_voc_resamp_push(&r, pcm, flac->channels, (uint32_t)got, mono);
    }
    ul_voc_resamp_finish(&r);
    free(pcm);
    free(mono);
    drflac_close(flac);
    *out_n = r.out_n;
    *out_sr = flac->sampleRate;
    return r.out_n >= 32u ? 1 : 0;
}

static int ul_voc_decode_ogg(const uint8_t *data, uint32_t len, uint32_t *out_n, uint32_t *out_sr)
{
    int err = 0;
    stb_vorbis *v = stb_vorbis_open_memory(data, (int)len, &err, NULL);
    if (!v)
        return 0;
    stb_vorbis_info info = stb_vorbis_get_info(v);
    if (info.channels <= 0 || info.channels > 16 || info.sample_rate < 4000u || info.sample_rate > 192000u) {
        stb_vorbis_close(v);
        return 0;
    }
    uint32_t nch = (uint32_t)info.channels;
    float *pcm = (float *)malloc((size_t)UL_VOC_DEC_CHUNK * nch * sizeof(float));
    float *mono = (float *)malloc((size_t)(UL_VOC_DEC_CHUNK + 1u) * sizeof(float));
    if (!pcm || !mono) {
        free(pcm);
        free(mono);
        stb_vorbis_close(v);
        return 0;
    }
    ul_voc_resamp_t r;
    ul_voc_resamp_init(&r, info.sample_rate);
    while (r.out_n < UL_VOC_FILE_MAX) {
        int got = stb_vorbis_get_samples_float_interleaved(v, (int)nch, pcm, (int)(UL_VOC_DEC_CHUNK * nch));
        if (got <= 0) break;
        ul_voc_resamp_push(&r, pcm, nch, (uint32_t)got, mono);
    }
    ul_voc_resamp_finish(&r);
    free(pcm);
    free(mono);
    stb_vorbis_close(v);
    *out_n = r.out_n;
    *out_sr = info.sample_rate;
    return r.out_n >= 32u ? 1 : 0;
}

static void ul_voc_file_clear(void)
{
    memset(&ul_voc_file, 0, sizeof ul_voc_file);
}

static int ul_voc_load_audio_mem(const uint8_t *data, uint32_t len, const char *name)
{
    uint32_t out_n = 0u, src_sr = 0u;
    const char *fmt = NULL;
    int ok = 0;

    if (!data || len < 16u) {
        ul_voc_file_clear();
        return 0;
    }

    /* Pause active file playback while replacing buffer */
    ul_voc_file.playing = 0u;
    ul_voc_file.loaded = 0u;

    if ((len >= 12u && memcmp(data, "RIFF", 4) == 0 && memcmp(data + 8, "WAVE", 4) == 0) ||
        memcmp(data, "RF64", 4) == 0 || memcmp(data, "FORM", 4) == 0 || memcmp(data, "riff", 4) == 0) {
        ok = ul_voc_decode_wav(data, len, &out_n, &src_sr);
        fmt = "WAV";
    } else if (memcmp(data, "fLaC", 4) == 0) {
        ok = ul_voc_decode_flac(data, len, &out_n, &src_sr);
        fmt = "FLAC";
    } else if (memcmp(data, "OggS", 4) == 0) {
        ok = ul_voc_decode_ogg(data, len, &out_n, &src_sr);
        if (ok) {
            fmt = "OGG";
        } else {
            ok = ul_voc_decode_flac(data, len, &out_n, &src_sr);
            fmt = "FLAC";
        }
    } else if (memcmp(data, "ID3", 3) == 0 || (data[0] == 0xFFu && (data[1] & 0xE0u) == 0xE0u)) {
        ok = ul_voc_decode_mp3(data, len, &out_n, &src_sr);
        fmt = "MP3";
    } else {
        /* Fallback scan for raw MP3 frame sync */
        ok = ul_voc_decode_mp3(data, len, &out_n, &src_sr);
        fmt = "MP3";
    }

    if (!ok || out_n < 32u) {
        memset(&ul_voc_file, 0, sizeof ul_voc_file);
        return 0;
    }

    ul_voc_file.len = out_n;
    ul_voc_file.pos = 0u;
    ul_voc_file.src_sr = src_sr;
    ul_voc_file.loop = 1u;
    ul_voc_file.auto_trig = 1u;
    ul_voc_file.gain = 100u;
    memset(ul_voc_file.fmt_tag, 0, sizeof ul_voc_file.fmt_tag);
    if (fmt) {
        uint32_t k = 0u;
        while (fmt[k] && k + 1u < sizeof ul_voc_file.fmt_tag) {
            ul_voc_file.fmt_tag[k] = fmt[k];
            k++;
        }
    }
    ul_voc_copy_name(ul_voc_file.name, sizeof ul_voc_file.name, name && name[0] ? name : "AUDIO");
    ul_voc_file.loaded = 1u;
    ul_voc_file.playing = 1u;
    return (int)out_n;
}

#else

static void ul_voc_file_clear(void)
{
    memset(&ul_voc_file, 0, sizeof ul_voc_file);
}

static int ul_voc_load_audio_mem(const uint8_t *data, uint32_t len, const char *name)
{
    (void)data; (void)len; (void)name;
    return 0;
}

#endif /* !defined(__PI32V2__) */

#endif /* UNLEASHED_UL_VOC_DECODERS_C */
