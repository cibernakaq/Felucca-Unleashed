/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Shared On-Demand Streaming Wavetable LRU Cache (Batch 2A, v2.50):
 *   - 64-slot float32 LRU cache in .pool (up to 32 frames x 256 samples/frame)
 *   - Native decoders for Surge XT ("vawt") .wt (int16 flags&4 and IEEE float32)
 *     and single-cycle / multi-frame .wav (PCM 8/16/24/32 and IEEE float32)
 *   - Normalized [-1.0f, +1.0f] multi-frame tables with 4-point Catmull-Rom
 *     cubic Hermite interpolation + pitch-adaptive anti-alias smoothing
 *   - Shared by Engine #49 DWAVE and Engine #53 SURGE v2 */
#ifndef UNLEASHED_UL_WT_CACHE_H
#define UNLEASHED_UL_WT_CACHE_H

#include "../dsp_float.h"

#define UL_WT_CACHE_SLOTS 64u
#define UL_WT_MAX_FRAMES  32u
#define UL_WT_FRAME_PTS   256u

typedef struct {
    uint32_t hash;
    char     name[24];
    uint32_t nf;
    uint8_t  valid;
    uint8_t  rsv[3];
    uint32_t lru_tick;
    float    table[UL_WT_MAX_FRAMES][UL_WT_FRAME_PTS];
} ul_wt_lru_t;

static ul_wt_lru_t ul_wt_cache[UL_WT_CACHE_SLOTS] __attribute__((section(".pool")));
static uint32_t    ul_wt_lru_clock __attribute__((section(".pool")));

static inline uint32_t ul_wt_rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline uint16_t ul_wt_rd16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static inline uint32_t ul_wt_fnv1a(const uint8_t *p, uint32_t len)
{
    uint32_t h = 2166136261u, i;
    if (!p) return 0u;
    for (i = 0u; i < len; i++) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h ? h : 1u;
}

static inline uint32_t ul_wt_name_hash(const char *s)
{
    uint32_t h = 2166136261u;
    if (!s || !s[0]) return 0u;
    while (*s) {
        uint8_t c = (uint8_t)*s++;
        if (c >= 'A' && c <= 'Z') c = (uint8_t)(c + 32u);
        h ^= c;
        h *= 16777619u;
    }
    return h ? h : 1u;
}

static inline int ul_wt_name_eq_ci(const char *a, const char *b)
{
    uint32_t i;
    if (!a || !b || !a[0] || !b[0]) return 0;
    for (i = 0u; i < 24u; i++) {
        uint8_t ca = (uint8_t)a[i];
        uint8_t cb = (uint8_t)b[i];
        if (ca >= 'A' && ca <= 'Z') ca = (uint8_t)(ca + 32u);
        if (cb >= 'A' && cb <= 'Z') cb = (uint8_t)(cb + 32u);
        if (ca != cb) return 0;
        if (ca == 0u) return 1;
    }
    return 1;
}

static inline void ul_wt_copy_name(char dst[24], const char *src)
{
    uint32_t i = 0u;
    if (src) {
        while (i < 23u && src[i]) {
            char ch = src[i];
            dst[i] = (ch >= 32 && ch <= 126) ? ch : '_';
            i++;
        }
    }
    while (i < 24u) dst[i++] = '\0';
}

static inline void ul_wt_normalize_table(ul_wt_lru_t *slot)
{
    uint32_t f, n;
    float pk = 0.0f;
    for (f = 0u; f < slot->nf; f++) {
        for (n = 0u; n < UL_WT_FRAME_PTS; n++) {
            float v = slot->table[f][n];
            if (!(v >= -16.0f && v <= 16.0f)) v = 0.0f;
            slot->table[f][n] = v;
            float av = fm_fabsf(v);
            if (av > pk) pk = av;
        }
    }
    if (pk > 1e-5f) {
        float sc = 1.0f / pk;
        for (f = 0u; f < slot->nf; f++)
            for (n = 0u; n < UL_WT_FRAME_PTS; n++)
                slot->table[f][n] *= sc;
    }
}

static inline float ul_wt_read_vawt_samp(const uint8_t *fp, uint32_t idx, int is_i16)
{
    if (is_i16) {
        const uint8_t *sp = fp + idx * 2u;
        int16_t iv = (int16_t)((uint16_t)sp[0] | ((uint16_t)sp[1] << 8));
        return (float)iv * (1.0f / 32768.0f);
    } else {
        uint32_t u = ul_wt_rd32(fp + idx * 4u);
        float fv;
        memcpy(&fv, &u, sizeof fv);
        if (!(fv >= -8.0f && fv <= 8.0f)) fv = 0.0f;
        return fv;
    }
}

static int ul_wt_validate_vawt(const uint8_t *b, uint32_t len, uint32_t *out_wsize, uint32_t *out_wcnt, int *out_i16)
{
    uint32_t wsize, wcnt, flags, sb;
    int is_i16;
    if (!b || len < 16u || b[0] != 'v' || b[1] != 'a' || b[2] != 'w' || b[3] != 't')
        return 0;
    wsize = ul_wt_rd32(b + 4u);
    wcnt = (uint32_t)ul_wt_rd16(b + 8u);
    flags = (uint32_t)ul_wt_rd16(b + 10u);
    is_i16 = (flags & 4u) != 0u;
    sb = is_i16 ? 2u : 4u;
    if (wsize < 16u || wsize > 4096u || wcnt == 0u || wcnt > 512u)
        return 0;
    if ((uint64_t)12u + (uint64_t)wsize * (uint64_t)wcnt * (uint64_t)sb > (uint64_t)len)
        return 0;
    if (out_wsize) *out_wsize = wsize;
    if (out_wcnt)  *out_wcnt  = wcnt;
    if (out_i16)   *out_i16   = is_i16;
    return 1;
}

static int ul_wt_decode_vawt(ul_wt_lru_t *dst, const uint8_t *b, uint32_t len)
{
    uint32_t wsize = 0u, wcnt = 0u, out_nf, f, n;
    int is_i16 = 0;
    uint32_t sb;
    if (!dst || !ul_wt_validate_vawt(b, len, &wsize, &wcnt, &is_i16))
        return 0;
    sb = is_i16 ? 2u : 4u;
    out_nf = (wcnt <= UL_WT_MAX_FRAMES) ? wcnt : UL_WT_MAX_FRAMES;
    dst->nf = out_nf;
    for (f = 0u; f < out_nf; f++) {
        uint32_t sf = (out_nf > 1u) ? (f * (wcnt - 1u)) / (out_nf - 1u) : 0u;
        const uint8_t *fp = b + 12u + sf * wsize * sb;
        for (n = 0u; n < UL_WT_FRAME_PTS; n++) {
            float pos = ((float)n * (float)wsize) * (1.0f / (float)UL_WT_FRAME_PTS);
            uint32_t i0 = (uint32_t)pos % wsize;
            uint32_t i1 = (i0 + 1u) % wsize;
            float mu = pos - (float)((uint32_t)pos);
            float s0 = ul_wt_read_vawt_samp(fp, i0, is_i16);
            float s1 = ul_wt_read_vawt_samp(fp, i1, is_i16);
            dst->table[f][n] = s0 + (s1 - s0) * mu;
        }
    }
    ul_wt_normalize_table(dst);
    return 1;
}

typedef struct {
    uint32_t fmt_pcm;
    uint32_t fmt_ch;
    uint32_t fmt_bits;
    uint32_t data_off;
    uint32_t bpf;
    uint32_t nframes;
} ul_wt_wav_info_t;

static int ul_wt_parse_wav(const uint8_t *buf, uint32_t len, ul_wt_wav_info_t *info)
{
    uint32_t pos = 12u, fmt_pcm = 0u, fmt_ch = 0u, fmt_bits = 0u, data_off = 0u, data_sz = 0u;
    uint32_t bpf, nframes;
    if (!buf || !info || len < 44u || memcmp(buf, "RIFF", 4) || memcmp(buf + 8, "WAVE", 4))
        return 0;
    while (pos + 8u <= len) {
        uint32_t csz = ul_wt_rd32(buf + pos + 4u);
        if (!memcmp(buf + pos, "fmt ", 4) && pos + 8u + 16u <= len) {
            fmt_pcm  = (uint32_t)ul_wt_rd16(buf + pos + 8u);
            fmt_ch   = (uint32_t)ul_wt_rd16(buf + pos + 10u);
            fmt_bits = (uint32_t)ul_wt_rd16(buf + pos + 22u);
            if (fmt_pcm == 0xFFFEu && csz >= 40u && pos + 8u + 26u <= len)
                fmt_pcm = (uint32_t)ul_wt_rd16(buf + pos + 32u);
        } else if (!memcmp(buf + pos, "data", 4)) {
            data_off = pos + 8u;
            data_sz = csz < (len - data_off) ? csz : (len - data_off);
            break;
        }
        if (csz > len - pos - 8u) break;
        pos += 8u + ((csz + 1u) & ~1u);
    }
    if (!data_off || !fmt_ch || (fmt_pcm != 1u && fmt_pcm != 3u))
        return 0;
    if (fmt_pcm == 1u && fmt_bits != 8u && fmt_bits != 16u && fmt_bits != 24u && fmt_bits != 32u)
        return 0;
    if (fmt_pcm == 3u && fmt_bits != 32u)
        return 0;
    bpf = fmt_ch * (fmt_bits >> 3);
    if (!bpf) return 0;
    nframes = data_sz / bpf;
    if (nframes < 16u) return 0;
    info->fmt_pcm  = fmt_pcm;
    info->fmt_ch   = fmt_ch;
    info->fmt_bits = fmt_bits;
    info->data_off = data_off;
    info->bpf      = bpf;
    info->nframes  = nframes;
    return 1;
}

static inline float ul_wt_read_wav_frame(const uint8_t *buf, const ul_wt_wav_info_t *info, uint32_t idx)
{
    const uint8_t *sp = buf + info->data_off + (idx % info->nframes) * info->bpf;
    uint32_t ch, step = info->fmt_bits >> 3;
    float acc = 0.0f;
    for (ch = 0u; ch < info->fmt_ch; ch++) {
        const uint8_t *cp = sp + ch * step;
        float fv = 0.0f;
        if (info->fmt_pcm == 3u && info->fmt_bits == 32u) {
            uint32_t u = ul_wt_rd32(cp);
            memcpy(&fv, &u, sizeof fv);
            if (!(fv >= -8.0f && fv <= 8.0f)) fv = 0.0f;
        } else if (info->fmt_bits == 16u) {
            int16_t iv = (int16_t)ul_wt_rd16(cp);
            fv = (float)iv * (1.0f / 32768.0f);
        } else if (info->fmt_bits == 24u) {
            int32_t iv = ((int32_t)(int8_t)cp[2] * 65536) + ((int32_t)cp[1] << 8) + (int32_t)cp[0];
            fv = (float)iv * (1.0f / 8388608.0f);
        } else if (info->fmt_bits == 8u) {
            fv = ((float)cp[0] - 128.0f) * (1.0f / 128.0f);
        } else if (info->fmt_bits == 32u) {
            int32_t iv = (int32_t)ul_wt_rd32(cp);
            fv = (float)iv * (1.0f / 2147483648.0f);
        }
        acc += fv;
    }
    return acc / (float)info->fmt_ch;
}

static int ul_wt_decode_wav(ul_wt_lru_t *dst, const uint8_t *buf, uint32_t len)
{
    ul_wt_wav_info_t info;
    uint32_t wlen = 0u, wcnt = 1u, out_nf, f, n;
    if (!dst || !ul_wt_parse_wav(buf, len, &info))
        return 0;

    if (info.nframes >= 2048u && (info.nframes % 2048u) == 0u) {
        wlen = 2048u;
        wcnt = info.nframes / 2048u;
    } else if (info.nframes >= 1024u && (info.nframes % 1024u) == 0u && info.nframes <= 1024u * 256u) {
        wlen = 1024u;
        wcnt = info.nframes / 1024u;
    } else if (info.nframes >= 512u && (info.nframes % 512u) == 0u && info.nframes <= 512u * 256u) {
        wlen = 512u;
        wcnt = info.nframes / 512u;
    } else if (info.nframes >= 256u && (info.nframes % 256u) == 0u && info.nframes <= 256u * 256u) {
        wlen = 256u;
        wcnt = info.nframes / 256u;
    } else if (info.nframes <= 4096u) {
        wlen = info.nframes;
        wcnt = 1u;
    } else {
        out_nf = UL_WT_MAX_FRAMES;
        wlen = info.nframes / out_nf;
        if (wlen > 2048u) wlen = 2048u;
        if (wlen < 64u)   wlen = 64u;
        wcnt = out_nf;
    }

    out_nf = (wcnt <= UL_WT_MAX_FRAMES) ? wcnt : UL_WT_MAX_FRAMES;
    if (out_nf == 0u) out_nf = 1u;
    dst->nf = out_nf;

    for (f = 0u; f < out_nf; f++) {
        uint32_t start;
        if (wcnt == out_nf && (uint64_t)wcnt * (uint64_t)wlen <= (uint64_t)info.nframes) {
            start = f * wlen;
        } else if (wcnt > 1u && info.nframes > wlen) {
            uint32_t sf = (out_nf > 1u) ? (f * (wcnt - 1u)) / (out_nf - 1u) : 0u;
            start = sf * wlen;
            if (start + wlen > info.nframes)
                start = (uint32_t)(((uint64_t)(info.nframes - wlen) * f) / (out_nf > 1u ? out_nf - 1u : 1u));
        } else {
            start = 0u;
        }
        for (n = 0u; n < UL_WT_FRAME_PTS; n++) {
            float pos = ((float)n * (float)wlen) * (1.0f / (float)UL_WT_FRAME_PTS);
            uint32_t i0 = (uint32_t)pos % wlen;
            uint32_t i1 = (i0 + 1u) % wlen;
            float mu = pos - (float)((uint32_t)pos);
            float s0 = ul_wt_read_wav_frame(buf, &info, start + i0);
            float s1 = ul_wt_read_wav_frame(buf, &info, start + i1);
            dst->table[f][n] = s0 + (s1 - s0) * mu;
        }
    }
    ul_wt_normalize_table(dst);
    return 1;
}

static int ul_wt_cache_find(uint32_t hash, const char *name)
{
    uint32_t i;
    uint32_t nh = (name && name[0]) ? ul_wt_name_hash(name) : 0u;
    if (hash == 0u && nh == 0u)
        return -1;
    for (i = 0u; i < UL_WT_CACHE_SLOTS; i++) {
        if (!ul_wt_cache[i].valid) continue;
        if ((hash != 0u && ul_wt_cache[i].hash == hash) ||
            (nh != 0u && ul_wt_name_eq_ci(ul_wt_cache[i].name, name))) {
            ul_wt_cache[i].lru_tick = ++ul_wt_lru_clock;
            return (int)i;
        }
    }
    return -1;
}

static int ul_wt_cache_put(const uint8_t *blob, uint32_t len, const char *name, uint32_t hash_hint)
{
    uint32_t i, h;
    int existing, victim = -1;
    ul_wt_wav_info_t winfo;
    int is_vawt, is_wav;

    if (!blob || len < 16u)
        return -1;

    is_vawt = ul_wt_validate_vawt(blob, len, 0, 0, 0);
    is_wav  = !is_vawt && ul_wt_parse_wav(blob, len, &winfo);
    if (!is_vawt && !is_wav)
        return -1;

    h = hash_hint ? hash_hint :
        ((name && name[0]) ? ul_wt_name_hash(name) :
         (ul_wt_fnv1a(blob, len < 256u ? len : 256u) ^ (len * 2654435761u)));
    if (!h) h = 1u;

    existing = ul_wt_cache_find(h, name);
    if (existing >= 0)
        return existing;

    for (i = 0u; i < UL_WT_CACHE_SLOTS; i++) {
        if (!ul_wt_cache[i].valid) {
            victim = (int)i;
            break;
        }
    }
    if (victim < 0) {
        uint32_t best_tick = 0xFFFFFFFFu;
        victim = 0;
        for (i = 0u; i < UL_WT_CACHE_SLOTS; i++) {
            if (ul_wt_cache[i].lru_tick <= best_tick) {
                best_tick = ul_wt_cache[i].lru_tick;
                victim = (int)i;
            }
        }
    }

    {
        ul_wt_lru_t *dst = &ul_wt_cache[victim];
        int ok = is_vawt ? ul_wt_decode_vawt(dst, blob, len) : ul_wt_decode_wav(dst, blob, len);
        if (!ok) return -1;
        dst->hash = h;
        ul_wt_copy_name(dst->name, (name && name[0]) ? name : (is_vawt ? "SURGEWT" : "WAVETAB"));
        dst->valid = 1u;
        dst->lru_tick = ++ul_wt_lru_clock;
    }
    return victim;
}

static inline float ul_wt_sample_frame_cubic(const float *tab, float phase01)
{
    float p = phase01 - fm_floorf(phase01);
    float x = p * (float)UL_WT_FRAME_PTS;
    uint32_t k1 = ((uint32_t)x) & (UL_WT_FRAME_PTS - 1u);
    uint32_t k0 = (k1 - 1u) & (UL_WT_FRAME_PTS - 1u);
    uint32_t k2 = (k1 + 1u) & (UL_WT_FRAME_PTS - 1u);
    uint32_t k3 = (k1 + 2u) & (UL_WT_FRAME_PTS - 1u);
    float mu = x - (float)((uint32_t)x);
    return fm_hermite4(mu, tab[k0], tab[k1], tab[k2], tab[k3]);
}

static inline float ul_wt_sample_raw(const ul_wt_lru_t *wt, uint32_t f0, uint32_t f1, float wf, float phase01)
{
    float s0 = ul_wt_sample_frame_cubic(wt->table[f0], phase01);
    if (f1 == f0 || wf <= 1e-4f)
        return s0;
    float s1 = ul_wt_sample_frame_cubic(wt->table[f1], phase01);
    return s0 + (s1 - s0) * wf;
}

static inline float ul_wt_sample(int slot, float frame01, float phase01, float dphase)
{
    if (slot < 0 || (uint32_t)slot >= UL_WT_CACHE_SLOTS)
        return 0.0f;
    const ul_wt_lru_t *wt = &ul_wt_cache[slot];
    if (!wt->valid || wt->nf == 0u)
        return 0.0f;

    float f01 = fm_clampf(frame01, 0.0f, 1.0f);
    uint32_t nf = wt->nf;
    float fpos = (nf > 1u) ? f01 * (float)(nf - 1u) : 0.0f;
    uint32_t f0 = (uint32_t)fpos;
    if (f0 >= nf) f0 = nf - 1u;
    uint32_t f1 = (f0 + 1u < nf) ? (f0 + 1u) : f0;
    float wf = fpos - (float)f0;

    float c = ul_wt_sample_raw(wt, f0, f1, wf, phase01);
    float adp = fm_fabsf(dphase);
    /* Pitch-adaptive anti-aliasing filter when step exceeds 1 wavetable sample */
    if (adp > (1.0f / (float)UL_WT_FRAME_PTS)) {
        float span = fm_minf(adp * 0.5f, 0.125f);
        float blend = fm_clampf((adp * (float)UL_WT_FRAME_PTS - 1.0f) * 0.35f, 0.0f, 1.0f);
        float sm = 0.25f * ul_wt_sample_raw(wt, f0, f1, wf, phase01 - span)
                 + 0.50f * c
                 + 0.25f * ul_wt_sample_raw(wt, f0, f1, wf, phase01 + span);
        c = c + (sm - c) * blend;
    }
    return c;
}

#endif /* UNLEASHED_UL_WT_CACHE_H */
