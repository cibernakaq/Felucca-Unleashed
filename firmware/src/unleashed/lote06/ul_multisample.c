/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 3 Carril 3A: Clean-room .sfz Multi-Sample Parser & WAV RIFF PCM Loader */
#ifndef UNLEASHED_UL_MULTISAMPLE_C
#define UNLEASHED_UL_MULTISAMPLE_C

#include "ul_multisample.h"

#ifndef FS
#define FS 44100u
#endif

static inline char ul_sfz_tolower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}

static inline int ul_sfz_is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static inline int ul_sfz_is_ident(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

static uint32_t ul_sfz_strlen(const char *s)
{
    uint32_t n = 0u;
    if (!s) return 0u;
    while (s[n]) n++;
    return n;
}

static int ul_sfz_streq_ci(const char *a, const char *b)
{
    uint32_t i = 0u;
    if (!a || !b) return 0;
    while (a[i] && b[i]) {
        if (ul_sfz_tolower(a[i]) != ul_sfz_tolower(b[i]))
            return 0;
        i++;
    }
    return a[i] == 0 && b[i] == 0;
}

static const char *ul_sfz_basename(const char *p)
{
    const char *base = p;
    if (!p) return "";
    while (*p) {
        if (*p == '/' || *p == '\\')
            base = p + 1;
        p++;
    }
    return base;
}

static void ul_sfz_copy_path(char *dst, uint32_t cap, const char *prefix, const char *src)
{
    uint32_t i = 0u, j = 0u;
    if (!cap) return;
    if (prefix && prefix[0]) {
        while (prefix[j] && i + 1u < cap) {
            char c = prefix[j++];
            dst[i++] = (c == '\\') ? '/' : c;
        }
    }
    if (src) {
        j = 0u;
        while (src[j] && i + 1u < cap) {
            char c = src[j++];
            dst[i++] = (c == '\\') ? '/' : c;
        }
    }
    dst[i] = 0;
}

static inline int32_t ul_sfz_clamp_i32(int32_t v, int32_t lo, int32_t hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

static int ul_sfz_parse_i32(const char *s, int32_t *out)
{
    int32_t sign = 1, val = 0;
    uint32_t i = 0u, digits = 0u;
    if (!s || !s[0]) return 0;
    if (s[i] == '-') {
        sign = -1;
        i++;
    } else if (s[i] == '+') {
        i++;
    }
    while (s[i] >= '0' && s[i] <= '9') {
        if (val < 100000000)
            val = val * 10 + (int32_t)(s[i] - '0');
        digits++;
        i++;
    }
    if (!digits || s[i] != 0)
        return 0;
    *out = val * sign;
    return 1;
}

static int ul_sfz_parse_u32(const char *s, uint32_t *out)
{
    int32_t v = 0;
    if (!ul_sfz_parse_i32(s, &v) || v < 0)
        return 0;
    *out = (uint32_t)v;
    return 1;
}

/* Parse MIDI note number 0..127 or note name (C4=60, C-1=0, c3=48, f#4=66, bb2=46, G9=127) */
static int ul_sfz_parse_note(const char *s, int32_t *out_note)
{
    static const int8_t LETTER_SEMI[7] = { 9, 11, 0, 2, 4, 5, 7 }; /* A B C D E F G */
    int32_t num = 0;
    if (!s || !s[0]) return 0;
    if (ul_sfz_parse_i32(s, &num)) {
        *out_note = ul_sfz_clamp_i32(num, 0, 127);
        return 1;
    }
    char ch = ul_sfz_tolower(s[0]);
    if (ch < 'a' || ch > 'g')
        return 0;
    int32_t semi = LETTER_SEMI[ch - 'a'];
    uint32_t idx = 1u;
    if (s[idx] == '#') {
        semi += 1;
        idx++;
    } else if (ul_sfz_tolower(s[idx]) == 'b') {
        semi -= 1;
        idx++;
    }
    int32_t oct = 0;
    if (!ul_sfz_parse_i32(s + idx, &oct))
        return 0;
    int32_t midi = (oct + 1) * 12 + semi;
    *out_note = ul_sfz_clamp_i32(midi, 0, 127);
    return 1;
}

static inline uint16_t ul_sfz_rd16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static inline uint32_t ul_sfz_rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void ul_sfz_clear(void)
{
    memset(&ul_sfz_bank, 0, sizeof(ul_sfz_bank));
}

static void ul_sfz_zone_init_defaults(ul_sfz_zone_t *z)
{
    memset(z, 0, sizeof(*z));
    z->lokey           = 0u;
    z->hikey           = 127u;
    z->pitch_keycenter = 60u;
    z->lovel           = 0u;
    z->hivel           = 127u;
    z->loop_mode       = UL_SFZ_LOOP_NONE;
    z->rate_q16        = 65536u;
    z->sr_hz           = FS;
    z->seq_length      = 1u;
    z->seq_position    = 1u;
}

static int ul_sfz_load_wav_memory(uint32_t zone_idx, const uint8_t *wav_buf, uint32_t wav_len)
{
    uint32_t pos = 12u, fmt_tag = 0u, nch = 0u, sr = 0u, bps = 0u;
    uint32_t data_off = 0u, data_sz = 0u;
    uint32_t k;

    if (zone_idx >= ul_sfz_bank.zone_count || !wav_buf || wav_len < 44u)
        return 0;
    if (memcmp(wav_buf, "RIFF", 4) != 0 || memcmp(wav_buf + 8, "WAVE", 4) != 0)
        return 0;

    ul_sfz_zone_t *z = &ul_sfz_bank.zones[zone_idx];

    /* Reuse already-decoded PCM in .pool if another zone references the identical sample path */
    if (z->sample[0]) {
        for (k = 0u; k < ul_sfz_bank.zone_count; k++) {
            if (k == zone_idx) continue;
            const ul_sfz_zone_t *other = &ul_sfz_bank.zones[k];
            if (other->loaded && other->len > 0u && ul_sfz_streq_ci(other->sample, z->sample)) {
                z->pcm_off  = other->pcm_off;
                z->len      = other->len;
                z->sr_hz    = other->sr_hz;
                z->rate_q16 = other->rate_q16;
                z->loaded   = 1u;
                if (z->offset >= z->len) z->offset = z->len - 1u;
                if (!z->has_loop_end || z->loop_end == 0u || z->loop_end > z->len)
                    z->loop_end = z->len;
                if (z->loop_start >= z->loop_end)
                    z->loop_start = 0u;
                ul_sfz_bank.loaded = 1u;
                return 1;
            }
        }
    }

    while (pos + 8u <= wav_len) {
        uint32_t csz = ul_sfz_rd32(wav_buf + pos + 4u);
        uint32_t avail = wav_len - (pos + 8u);
        uint32_t cuse = csz <= avail ? csz : avail;
        if (memcmp(wav_buf + pos, "fmt ", 4) == 0 && cuse >= 16u) {
            const uint8_t *f = wav_buf + pos + 8u;
            fmt_tag = ul_sfz_rd16(f + 0u);
            nch     = ul_sfz_rd16(f + 2u);
            sr      = ul_sfz_rd32(f + 4u);
            bps     = ul_sfz_rd16(f + 14u);
            if (fmt_tag == 0xFFFEu && cuse >= 26u) {
                uint32_t sub = ul_sfz_rd16(f + 24u);
                if (sub == 1u || sub == 3u)
                    fmt_tag = sub;
            }
        } else if (memcmp(wav_buf + pos, "data", 4) == 0) {
            data_off = pos + 8u;
            data_sz  = cuse;
        }
        if (csz > avail)
            break;
        pos += 8u + ((csz + 1u) & ~1u);
    }

    if (!data_off || !data_sz || !nch || sr < 4000u || sr > 192000u)
        return 0;
    if (!((fmt_tag == 1u && (bps == 8u || bps == 16u || bps == 24u || bps == 32u)) ||
          (fmt_tag == 3u && bps == 32u)))
        return 0;

    uint32_t bytes_per_smp = bps >> 3;
    uint32_t frame_bytes   = bytes_per_smp * nch;
    if (!frame_bytes)
        return 0;

    uint32_t frames = data_sz / frame_bytes;
    uint32_t pool_rem = (UL_SFZ_POOL_SAMPLES > ul_sfz_bank.pool_used)
                      ? (UL_SFZ_POOL_SAMPLES - ul_sfz_bank.pool_used) : 0u;
    if (frames > pool_rem)
        frames = pool_rem;
    if (frames < 8u)
        return 0;

    const uint8_t *src = wav_buf + data_off;
    int16_t       *dst = &ul_sfz_pool[ul_sfz_bank.pool_used];
    uint32_t       mix_ch = nch > 2u ? 2u : nch;
    uint32_t       i, c;

    for (i = 0u; i < frames; i++) {
        int32_t acc = 0;
        for (c = 0u; c < mix_ch; c++) {
            const uint8_t *sp = src + c * bytes_per_smp;
            int32_t sv = 0;
            if (fmt_tag == 3u) {
                float fv = 0.0f;
                memcpy(&fv, sp, 4u);
                if (fv > 1.0f) fv = 1.0f;
                else if (fv < -1.0f) fv = -1.0f;
                sv = (int32_t)(fv * 32767.0f);
            } else if (bps == 8u) {
                sv = ((int32_t)sp[0] - 128) << 8;
            } else if (bps == 16u) {
                sv = (int16_t)ul_sfz_rd16(sp);
            } else if (bps == 24u) {
                int32_t v24 = (int32_t)((uint32_t)sp[0] | ((uint32_t)sp[1] << 8) | ((uint32_t)sp[2] << 16));
                if (v24 & 0x800000) v24 |= (int32_t)0xFF000000u;
                sv = v24 >> 8;
            } else { /* 32-bit signed PCM */
                sv = (int32_t)ul_sfz_rd32(sp) >> 16;
            }
            acc += sv;
        }
        dst[i] = (int16_t)(mix_ch == 2u ? (acc >> 1) : acc);
        src += frame_bytes;
    }

    z->pcm_off  = ul_sfz_bank.pool_used;
    z->len      = frames;
    z->sr_hz    = sr;
    z->rate_q16 = (uint32_t)(((uint64_t)sr << 16) / FS);
    z->loaded   = 1u;
    ul_sfz_bank.pool_used += frames;
    ul_sfz_bank.loaded = 1u;

    if (z->offset >= frames)
        z->offset = frames - 1u;
    if (!z->has_loop_end || z->loop_end == 0u || z->loop_end > frames)
        z->loop_end = frames;
    if (z->loop_start >= z->loop_end)
        z->loop_start = 0u;
    return 1;
}

static void ul_sfz_apply_opcode(ul_sfz_zone_t *z, const char *key, const char *val, const char *def_path)
{
    int32_t iv = 0;
    uint32_t uv = 0u;
    if (ul_sfz_streq_ci(key, "sample")) {
        ul_sfz_copy_path(z->sample, UL_SFZ_PATH_LEN, def_path, val);
    } else if (ul_sfz_streq_ci(key, "lokey")) {
        if (ul_sfz_parse_note(val, &iv)) z->lokey = (uint8_t)iv;
    } else if (ul_sfz_streq_ci(key, "hikey")) {
        if (ul_sfz_parse_note(val, &iv)) z->hikey = (uint8_t)iv;
    } else if (ul_sfz_streq_ci(key, "pitch_keycenter")) {
        if (ul_sfz_parse_note(val, &iv)) z->pitch_keycenter = (uint8_t)iv;
    } else if (ul_sfz_streq_ci(key, "key")) {
        if (ul_sfz_parse_note(val, &iv)) {
            z->lokey = (uint8_t)iv;
            z->hikey = (uint8_t)iv;
            z->pitch_keycenter = (uint8_t)iv;
        }
    } else if (ul_sfz_streq_ci(key, "lovel")) {
        if (ul_sfz_parse_i32(val, &iv)) z->lovel = (uint8_t)ul_sfz_clamp_i32(iv, 0, 127);
    } else if (ul_sfz_streq_ci(key, "hivel")) {
        if (ul_sfz_parse_i32(val, &iv)) z->hivel = (uint8_t)ul_sfz_clamp_i32(iv, 0, 127);
    } else if (ul_sfz_streq_ci(key, "loop_mode")) {
        if (ul_sfz_streq_ci(val, "no_loop"))             z->loop_mode = UL_SFZ_LOOP_NONE;
        else if (ul_sfz_streq_ci(val, "loop_continuous")) z->loop_mode = UL_SFZ_LOOP_CONTINUOUS;
        else if (ul_sfz_streq_ci(val, "loop_sustain"))    z->loop_mode = UL_SFZ_LOOP_SUSTAIN;
        else if (ul_sfz_streq_ci(val, "one_shot"))        z->loop_mode = UL_SFZ_LOOP_ONE_SHOT;
    } else if (ul_sfz_streq_ci(key, "loop_start")) {
        if (ul_sfz_parse_u32(val, &uv)) z->loop_start = uv;
    } else if (ul_sfz_streq_ci(key, "loop_end")) {
        if (ul_sfz_parse_u32(val, &uv)) {
            z->loop_end = uv;
            z->has_loop_end = 1u;
        }
    } else if (ul_sfz_streq_ci(key, "offset")) {
        if (ul_sfz_parse_u32(val, &uv)) z->offset = uv;
    } else if (ul_sfz_streq_ci(key, "tune")) {
        if (ul_sfz_parse_i32(val, &iv)) z->tune_cents = (int16_t)ul_sfz_clamp_i32(iv, -2400, 2400);
    } else if (ul_sfz_streq_ci(key, "seq_length")) {
        if (ul_sfz_parse_i32(val, &iv)) z->seq_length = (uint8_t)ul_sfz_clamp_i32(iv, 1, 16);
    } else if (ul_sfz_streq_ci(key, "seq_position")) {
        if (ul_sfz_parse_i32(val, &iv)) z->seq_position = (uint8_t)ul_sfz_clamp_i32(iv, 1, 16);
    }
}

static void ul_sfz_commit_region(const ul_sfz_zone_t *reg, ul_sfz_read_fn read_cb, void *user)
{
    if (!reg->sample[0] || ul_sfz_bank.zone_count >= UL_SFZ_MAX_ZONES)
        return;
    uint32_t zi = ul_sfz_bank.zone_count++;
    ul_sfz_bank.zones[zi] = *reg;
    if (read_cb) {
        const uint8_t *wbuf = 0;
        uint32_t wlen = 0u;
        if (read_cb(ul_sfz_bank.zones[zi].sample, &wbuf, &wlen, user) && wbuf && wlen)
            (void)ul_sfz_load_wav_memory(zi, wbuf, wlen);
    }
}

/* Returns 1 if p starts a new SFZ opcode "ident=" (after optional spaces) */
static int ul_sfz_starts_opcode(const char *p, uint32_t rem)
{
    uint32_t k = 0u;
    if (!rem || !ul_sfz_is_ident(p[0])) return 0;
    while (k < rem && k < 32u && ul_sfz_is_ident(p[k])) k++;
    return (k > 0u && k < rem && p[k] == '=');
}

static int ul_sfz_load_from_memory(const char *sfz_text, uint32_t sfz_len,
                                   ul_sfz_read_fn read_cb, void *user)
{
    enum { SEC_NONE = 0, SEC_CONTROL, SEC_GLOBAL, SEC_GROUP, SEC_REGION, SEC_OTHER };
    ul_sfz_zone_t glob_tpl, grp_tpl, cur_reg;
    char def_path[UL_SFZ_PATH_LEN];
    uint32_t sec = SEC_NONE;
    uint32_t p = 0u;

    ul_sfz_clear();
    if (!sfz_text || !sfz_len)
        return 0;

    ul_sfz_zone_init_defaults(&glob_tpl);
    grp_tpl = glob_tpl;
    cur_reg = grp_tpl;
    def_path[0] = 0;

    while (p < sfz_len) {
        /* Skip whitespace and // comments */
        while (p < sfz_len && ul_sfz_is_space(sfz_text[p])) p++;
        if (p + 1u < sfz_len && sfz_text[p] == '/' && sfz_text[p + 1u] == '/') {
            p += 2u;
            while (p < sfz_len && sfz_text[p] != '\n' && sfz_text[p] != '\r') p++;
            continue;
        }
        if (p >= sfz_len) break;

        /* Header tag <...> */
        if (sfz_text[p] == '<') {
            char hdr[24];
            uint32_t hl = 0u;
            p++;
            while (p < sfz_len && sfz_text[p] != '>' && sfz_text[p] != '\n' && sfz_text[p] != '\r') {
                if (hl + 1u < sizeof(hdr)) hdr[hl++] = sfz_text[p];
                p++;
            }
            if (p < sfz_len && sfz_text[p] == '>') p++;
            hdr[hl] = 0;

            if (sec == SEC_REGION)
                ul_sfz_commit_region(&cur_reg, read_cb, user);

            if (ul_sfz_streq_ci(hdr, "control")) {
                sec = SEC_CONTROL;
                def_path[0] = 0;
            } else if (ul_sfz_streq_ci(hdr, "global")) {
                sec = SEC_GLOBAL;
                ul_sfz_zone_init_defaults(&glob_tpl);
                grp_tpl = glob_tpl;
            } else if (ul_sfz_streq_ci(hdr, "group")) {
                sec = SEC_GROUP;
                grp_tpl = glob_tpl;
            } else if (ul_sfz_streq_ci(hdr, "region")) {
                sec = SEC_REGION;
                cur_reg = grp_tpl;
            } else {
                sec = SEC_OTHER;
            }
            continue;
        }

        /* Opcode key=value */
        char key[32];
        uint32_t kl = 0u;
        uint32_t kstart = p;
        while (p < sfz_len && ul_sfz_is_ident(sfz_text[p])) {
            if (kl + 1u < sizeof(key)) key[kl++] = sfz_text[p];
            p++;
        }
        key[kl] = 0;
        if (kl == 0u || p >= sfz_len || sfz_text[p] != '=') {
            /* Advance past unexpected token */
            p = kstart;
            while (p < sfz_len && !ul_sfz_is_space(sfz_text[p]) && sfz_text[p] != '<') p++;
            continue;
        }
        p++; /* skip '=' */

        char val[UL_SFZ_PATH_LEN];
        uint32_t vl = 0u;
        int is_path_key = ul_sfz_streq_ci(key, "sample") || ul_sfz_streq_ci(key, "default_path");
        if (is_path_key) {
            /* Allow spaces in sample paths up to EOL, //, <, or next opcode= */
            while (p < sfz_len && sfz_text[p] != '\n' && sfz_text[p] != '\r' && sfz_text[p] != '<') {
                if (p + 1u < sfz_len && sfz_text[p] == '/' && sfz_text[p + 1u] == '/')
                    break;
                if (ul_sfz_is_space(sfz_text[p])) {
                    uint32_t q = p;
                    while (q < sfz_len && (sfz_text[q] == ' ' || sfz_text[q] == '\t')) q++;
                    if (q >= sfz_len || sfz_text[q] == '\n' || sfz_text[q] == '\r' || sfz_text[q] == '<' ||
                        (q + 1u < sfz_len && sfz_text[q] == '/' && sfz_text[q + 1u] == '/') ||
                        ul_sfz_starts_opcode(sfz_text + q, sfz_len - q)) {
                        p = q;
                        break;
                    }
                }
                if (vl + 1u < sizeof(val)) val[vl++] = sfz_text[p];
                p++;
            }
            while (vl > 0u && ul_sfz_is_space(val[vl - 1u])) vl--;
        } else {
            while (p < sfz_len && !ul_sfz_is_space(sfz_text[p]) && sfz_text[p] != '<') {
                if (p + 1u < sfz_len && sfz_text[p] == '/' && sfz_text[p + 1u] == '/')
                    break;
                if (vl + 1u < sizeof(val)) val[vl++] = sfz_text[p];
                p++;
            }
        }
        val[vl] = 0;

        if (sec == SEC_CONTROL) {
            if (ul_sfz_streq_ci(key, "default_path"))
                ul_sfz_copy_path(def_path, sizeof(def_path), 0, val);
        } else if (sec == SEC_GLOBAL) {
            ul_sfz_apply_opcode(&glob_tpl, key, val, def_path);
            grp_tpl = glob_tpl;
        } else if (sec == SEC_GROUP) {
            ul_sfz_apply_opcode(&grp_tpl, key, val, def_path);
        } else if (sec == SEC_REGION) {
            ul_sfz_apply_opcode(&cur_reg, key, val, def_path);
        }
    }

    if (sec == SEC_REGION)
        ul_sfz_commit_region(&cur_reg, read_cb, user);

    return (int)ul_sfz_bank.zone_count;
}

typedef struct {
    const ul_sfz_mem_file_t *files;
    uint32_t                 nfiles;
} ul_sfz_mem_table_ctx_t;

static int ul_sfz_mem_table_read(const char *sample_path, const uint8_t **out_buf, uint32_t *out_len, void *user)
{
    const ul_sfz_mem_table_ctx_t *ctx = (const ul_sfz_mem_table_ctx_t *)user;
    const char *req_base = ul_sfz_basename(sample_path);
    uint32_t i;
    if (!ctx || !ctx->files) return 0;
    for (i = 0u; i < ctx->nfiles; i++) {
        if (ul_sfz_streq_ci(ctx->files[i].name, sample_path)) {
            *out_buf = ctx->files[i].data;
            *out_len = ctx->files[i].size;
            return 1;
        }
    }
    for (i = 0u; i < ctx->nfiles; i++) {
        if (ul_sfz_streq_ci(ul_sfz_basename(ctx->files[i].name), req_base)) {
            *out_buf = ctx->files[i].data;
            *out_len = ctx->files[i].size;
            return 1;
        }
    }
    return 0;
}

static int ul_sfz_load_from_mem_table(const char *sfz_text, uint32_t sfz_len,
                                      const ul_sfz_mem_file_t *files, uint32_t nfiles)
{
    ul_sfz_mem_table_ctx_t ctx;
    ctx.files  = files;
    ctx.nfiles = nfiles;
    return ul_sfz_load_from_memory(sfz_text, sfz_len, files ? ul_sfz_mem_table_read : 0, &ctx);
}

static const ul_sfz_zone_t *ul_sfz_find_zone(uint8_t note, uint8_t vel)
{
    uint32_t i;
    if (note > 127u) note = 127u;
    if (vel > 127u) vel = 127u;
    for (i = 0u; i < ul_sfz_bank.zone_count; i++) {
        const ul_sfz_zone_t *z = &ul_sfz_bank.zones[i];
        if (!z->loaded || z->len == 0u) continue;
        if (note >= z->lokey && note <= z->hikey &&
            vel >= z->lovel && vel <= z->hivel)
            return z;
    }
    return 0;
}

static const ul_sfz_zone_t *ul_sfz_find_zone_rr(uint8_t note, uint8_t vel, uint32_t rr_seq)
{
    uint16_t matches[UL_SFZ_MAX_ZONES];
    uint32_t n_match = 0u, i;
    uint8_t  max_seq = 1u;
    if (note > 127u) note = 127u;
    if (vel > 127u) vel = 127u;
    for (i = 0u; i < ul_sfz_bank.zone_count; i++) {
        const ul_sfz_zone_t *z = &ul_sfz_bank.zones[i];
        if (!z->loaded || z->len == 0u) continue;
        if (note >= z->lokey && note <= z->hikey &&
            vel >= z->lovel && vel <= z->hivel) {
            matches[n_match++] = (uint16_t)i;
            if (z->seq_length > max_seq)
                max_seq = z->seq_length;
        }
    }
    if (n_match == 0u)
        return 0;
    if (max_seq > 1u) {
        uint8_t want_pos = (uint8_t)((rr_seq % (uint32_t)max_seq) + 1u);
        for (i = 0u; i < n_match; i++) {
            const ul_sfz_zone_t *z = &ul_sfz_bank.zones[matches[i]];
            if (z->seq_length > 1u && z->seq_position == want_pos)
                return z;
        }
    }
    return &ul_sfz_bank.zones[matches[rr_seq % n_match]];
}

/* ---------------- SoundFont 2.04 (.sf2) RIFF 'sfbk' Loader ---------------- */

enum {
    SF2_GEN_START_OFF        = 0,
    SF2_GEN_END_OFF          = 1,
    SF2_GEN_STARTLOOP_OFF    = 2,
    SF2_GEN_ENDLOOP_OFF      = 3,
    SF2_GEN_START_COARSE     = 4,
    SF2_GEN_END_COARSE       = 12,
    SF2_GEN_PAN              = 17,
    SF2_GEN_INSTRUMENT       = 41,
    SF2_GEN_KEY_RANGE        = 43,
    SF2_GEN_VEL_RANGE        = 44,
    SF2_GEN_STARTLOOP_COARSE = 45,
    SF2_GEN_ENDLOOP_COARSE   = 50,
    SF2_GEN_COARSE_TUNE      = 51,
    SF2_GEN_FINE_TUNE        = 52,
    SF2_GEN_SAMPLE_ID        = 53,
    SF2_GEN_SAMPLE_MODES     = 54,
    SF2_GEN_EXCLUSIVE_CLASS  = 57,
    SF2_GEN_OVERRIDING_ROOT  = 58
};

typedef struct {
    int32_t  start_off;
    int32_t  end_off;
    int32_t  startloop_off;
    int32_t  endloop_off;
    int32_t  coarse_tune;
    int32_t  fine_tune;
    int32_t  pan;
    uint16_t instrument;
    uint16_t sample_id;
    uint16_t excl_class;
    uint8_t  lokey, hikey;
    uint8_t  lovel, hivel;
    uint8_t  sample_mode;
    uint8_t  overriding_root;
    uint8_t  root_set;
    uint8_t  has_inst;
    uint8_t  has_sample;
} ul_sf2_gen_t;

static void ul_sf2_gen_init(ul_sf2_gen_t *g, int is_preset)
{
    memset(g, 0, sizeof(*g));
    g->lokey = 0u;
    g->hikey = 127u;
    g->lovel = 0u;
    g->hivel = 127u;
    (void)is_preset;
}

static void ul_sf2_copy_zstr(char *dst, uint32_t cap, const uint8_t *src, uint32_t src_len)
{
    uint32_t i = 0u, last_nb = 0u;
    if (!cap) return;
    while (i < src_len && i + 1u < cap && src[i] != 0u) {
        char c = (char)src[i];
        dst[i] = c;
        if (c != ' ')
            last_nb = i + 1u;
        i++;
    }
    dst[last_nb] = 0;
}

static void ul_sf2_apply_gen_list(ul_sf2_gen_t *g, const uint8_t *gen_base, uint32_t g0, uint32_t g1)
{
    uint32_t idx;
    for (idx = g0; idx < g1; idx++) {
        const uint8_t *gp = gen_base + idx * 4u;
        uint16_t oper = ul_sfz_rd16(gp);
        uint16_t raw  = ul_sfz_rd16(gp + 2u);
        int16_t  sval = (int16_t)raw;
        switch (oper) {
        case SF2_GEN_START_OFF:        g->start_off += (int32_t)sval; break;
        case SF2_GEN_END_OFF:          g->end_off += (int32_t)sval; break;
        case SF2_GEN_STARTLOOP_OFF:    g->startloop_off += (int32_t)sval; break;
        case SF2_GEN_ENDLOOP_OFF:      g->endloop_off += (int32_t)sval; break;
        case SF2_GEN_START_COARSE:     g->start_off += (int32_t)sval * 32768; break;
        case SF2_GEN_END_COARSE:       g->end_off += (int32_t)sval * 32768; break;
        case SF2_GEN_STARTLOOP_COARSE: g->startloop_off += (int32_t)sval * 32768; break;
        case SF2_GEN_ENDLOOP_COARSE:   g->endloop_off += (int32_t)sval * 32768; break;
        case SF2_GEN_PAN:              g->pan = (int32_t)sval; break;
        case SF2_GEN_KEY_RANGE: {
            uint8_t lo = (uint8_t)(raw & 0xFFu);
            uint8_t hi = (uint8_t)((raw >> 8) & 0xFFu);
            g->lokey = lo <= 127u ? lo : 127u;
            g->hikey = hi <= 127u ? hi : 127u;
            break;
        }
        case SF2_GEN_VEL_RANGE: {
            uint8_t lo = (uint8_t)(raw & 0xFFu);
            uint8_t hi = (uint8_t)((raw >> 8) & 0xFFu);
            g->lovel = lo <= 127u ? lo : 127u;
            g->hivel = hi <= 127u ? hi : 127u;
            break;
        }
        case SF2_GEN_COARSE_TUNE:     g->coarse_tune = (int32_t)sval; break;
        case SF2_GEN_FINE_TUNE:       g->fine_tune = (int32_t)sval; break;
        case SF2_GEN_SAMPLE_MODES:    g->sample_mode = (uint8_t)(raw & 3u); break;
        case SF2_GEN_EXCLUSIVE_CLASS: g->excl_class = raw; break;
        case SF2_GEN_OVERRIDING_ROOT:
            if (raw <= 127u) {
                g->overriding_root = (uint8_t)raw;
                g->root_set = 1u;
            }
            break;
        case SF2_GEN_INSTRUMENT:
            g->instrument = raw;
            g->has_inst = 1u;
            break;
        case SF2_GEN_SAMPLE_ID:
            g->sample_id = raw;
            g->has_sample = 1u;
            break;
        default:
            break;
        }
    }
}

static int ul_sf2_load_from_memory(const uint8_t *sf2, uint32_t len, int preset_idx, uint32_t *out_n_presets)
{
    uint32_t riff_sz, end, pos = 12u;
    uint32_t smpl_off = 0u, smpl_sz = 0u;
    uint32_t phdr_off = 0u, phdr_sz = 0u;
    uint32_t pbag_off = 0u, pbag_sz = 0u;
    uint32_t pgen_off = 0u, pgen_sz = 0u;
    uint32_t inst_off = 0u, inst_sz = 0u;
    uint32_t ibag_off = 0u, ibag_sz = 0u;
    uint32_t igen_off = 0u, igen_sz = 0u;
    uint32_t shdr_off = 0u, shdr_sz = 0u;
    uint32_t inam_off = 0u, inam_sz = 0u;
    uint16_t zone_shdr[UL_SFZ_MAX_ZONES];
    uint32_t zone_sstart[UL_SFZ_MAX_ZONES];
    uint32_t zone_send[UL_SFZ_MAX_ZONES];

    if (out_n_presets) *out_n_presets = 0u;
    ul_sfz_clear();
    if (!sf2 || len < 24u)
        return 0;
    if (memcmp(sf2, "RIFF", 4) != 0 || memcmp(sf2 + 8, "sfbk", 4) != 0)
        return 0;

    riff_sz = ul_sfz_rd32(sf2 + 4u);
    end = (riff_sz <= len - 8u) ? (riff_sz + 8u) : len;

    while (pos + 8u <= end) {
        uint32_t csz = ul_sfz_rd32(sf2 + pos + 4u);
        uint32_t avail = end - (pos + 8u);
        uint32_t cuse = csz <= avail ? csz : avail;
        if (memcmp(sf2 + pos, "LIST", 4) == 0 && cuse >= 4u) {
            const uint8_t *ltype = sf2 + pos + 8u;
            uint32_t sub = pos + 12u;
            uint32_t lend = pos + 8u + cuse;
            int is_info = (memcmp(ltype, "INFO", 4) == 0);
            int is_sdta = (memcmp(ltype, "sdta", 4) == 0);
            int is_pdta = (memcmp(ltype, "pdta", 4) == 0);
            while (sub + 8u <= lend) {
                uint32_t scsz = ul_sfz_rd32(sf2 + sub + 4u);
                uint32_t savail = lend - (sub + 8u);
                uint32_t scuse = scsz <= savail ? scsz : savail;
                uint32_t soff = sub + 8u;
                if (is_info && memcmp(sf2 + sub, "INAM", 4) == 0) {
                    inam_off = soff; inam_sz = scuse;
                } else if (is_sdta && memcmp(sf2 + sub, "smpl", 4) == 0) {
                    smpl_off = soff; smpl_sz = scuse;
                } else if (is_pdta) {
                    if (memcmp(sf2 + sub, "phdr", 4) == 0)      { phdr_off = soff; phdr_sz = scuse; }
                    else if (memcmp(sf2 + sub, "pbag", 4) == 0) { pbag_off = soff; pbag_sz = scuse; }
                    else if (memcmp(sf2 + sub, "pgen", 4) == 0) { pgen_off = soff; pgen_sz = scuse; }
                    else if (memcmp(sf2 + sub, "inst", 4) == 0) { inst_off = soff; inst_sz = scuse; }
                    else if (memcmp(sf2 + sub, "ibag", 4) == 0) { ibag_off = soff; ibag_sz = scuse; }
                    else if (memcmp(sf2 + sub, "igen", 4) == 0) { igen_off = soff; igen_sz = scuse; }
                    else if (memcmp(sf2 + sub, "shdr", 4) == 0) { shdr_off = soff; shdr_sz = scuse; }
                }
                if (scsz > savail) break;
                uint32_t step = 8u + ((scsz + 1u) & ~1u);
                if (step < 8u || sub + step > lend) break;
                sub += step;
            }
        }
        if (csz > avail) break;
        uint32_t step = 8u + ((csz + 1u) & ~1u);
        if (step < 8u || pos + step > end) break;
        pos += step;
    }

    if (!smpl_off || smpl_sz < 16u ||
        phdr_sz < 76u || pbag_sz < 8u || pgen_sz < 4u ||
        inst_sz < 44u || ibag_sz < 8u || igen_sz < 4u || shdr_sz < 92u)
        return 0;

    uint32_t n_presets = (phdr_sz / 38u) - 1u;
    uint32_t n_pbag    = pbag_sz / 4u;
    uint32_t n_pgen    = pgen_sz / 4u;
    uint32_t n_inst    = (inst_sz / 22u) - 1u;
    uint32_t n_ibag    = ibag_sz / 4u;
    uint32_t n_igen    = igen_sz / 4u;
    uint32_t n_shdr    = (shdr_sz / 46u) - 1u;
    uint32_t smpl_frames_tot = smpl_sz / 2u;

    if (out_n_presets)
        *out_n_presets = n_presets;

    uint32_t target_p = (preset_idx < 0) ? 0u : (uint32_t)preset_idx;
    if (target_p >= n_presets)
        return 0;

    const uint8_t *phdr = sf2 + phdr_off;
    const uint8_t *pbag = sf2 + pbag_off;
    const uint8_t *pgen = sf2 + pgen_off;
    const uint8_t *inst = sf2 + inst_off;
    const uint8_t *ibag = sf2 + ibag_off;
    const uint8_t *igen = sf2 + igen_off;
    const uint8_t *shdr = sf2 + shdr_off;

    ul_sfz_bank.is_sf2 = 1u;
    ul_sfz_bank.sf2_n_presets = n_presets;
    ul_sfz_bank.sf2_cur_preset = (int32_t)target_p;
    if (inam_off && inam_sz)
        ul_sf2_copy_zstr(ul_sfz_bank.bank_name, sizeof(ul_sfz_bank.bank_name), sf2 + inam_off, inam_sz);
    ul_sf2_copy_zstr(ul_sfz_bank.preset_name, sizeof(ul_sfz_bank.preset_name), phdr + target_p * 38u, 20u);

    uint32_t pb0 = ul_sfz_rd16(phdr + target_p * 38u + 24u);
    uint32_t pb1 = ul_sfz_rd16(phdr + (target_p + 1u) * 38u + 24u);
    if (pb1 >= n_pbag) pb1 = n_pbag - 1u;
    if (pb0 >= pb1) return 0;

    ul_sf2_gen_t p_glob;
    ul_sf2_gen_init(&p_glob, 1);
    uint32_t pb_start = pb0;
    {
        uint32_t pg0 = ul_sfz_rd16(pbag + pb0 * 4u);
        uint32_t pg1 = ul_sfz_rd16(pbag + (pb0 + 1u) * 4u);
        if (pg1 > n_pgen) pg1 = n_pgen;
        if (pg0 < pg1) {
            ul_sf2_gen_t probe;
            ul_sf2_gen_init(&probe, 1);
            ul_sf2_apply_gen_list(&probe, pgen, pg0, pg1);
            if (!probe.has_inst) {
                p_glob = probe;
                pb_start = pb0 + 1u;
            }
        }
    }

    uint32_t pb;
    for (pb = pb_start; pb < pb1 && ul_sfz_bank.zone_count < UL_SFZ_MAX_ZONES; pb++) {
        uint32_t pg0 = ul_sfz_rd16(pbag + pb * 4u);
        uint32_t pg1 = ul_sfz_rd16(pbag + (pb + 1u) * 4u);
        if (pg1 > n_pgen) pg1 = n_pgen;
        if (pg0 >= pg1) continue;

        ul_sf2_gen_t pz = p_glob;
        pz.has_inst = 0u;
        ul_sf2_apply_gen_list(&pz, pgen, pg0, pg1);
        if (!pz.has_inst || pz.instrument >= n_inst) continue;

        uint32_t ii = pz.instrument;
        uint32_t ib0 = ul_sfz_rd16(inst + ii * 22u + 20u);
        uint32_t ib1 = ul_sfz_rd16(inst + (ii + 1u) * 22u + 20u);
        if (ib1 >= n_ibag) ib1 = n_ibag - 1u;
        if (ib0 >= ib1) continue;

        ul_sf2_gen_t i_glob;
        ul_sf2_gen_init(&i_glob, 0);
        uint32_t ib_start = ib0;
        {
            uint32_t ig0 = ul_sfz_rd16(ibag + ib0 * 4u);
            uint32_t ig1 = ul_sfz_rd16(ibag + (ib0 + 1u) * 4u);
            if (ig1 > n_igen) ig1 = n_igen;
            if (ig0 < ig1) {
                ul_sf2_gen_t probe;
                ul_sf2_gen_init(&probe, 0);
                ul_sf2_apply_gen_list(&probe, igen, ig0, ig1);
                if (!probe.has_sample) {
                    i_glob = probe;
                    ib_start = ib0 + 1u;
                }
            }
        }

        uint32_t ib;
        for (ib = ib_start; ib < ib1 && ul_sfz_bank.zone_count < UL_SFZ_MAX_ZONES; ib++) {
            uint32_t ig0 = ul_sfz_rd16(ibag + ib * 4u);
            uint32_t ig1 = ul_sfz_rd16(ibag + (ib + 1u) * 4u);
            if (ig1 > n_igen) ig1 = n_igen;
            if (ig0 >= ig1) continue;

            ul_sf2_gen_t iz = i_glob;
            iz.has_sample = 0u;
            ul_sf2_apply_gen_list(&iz, igen, ig0, ig1);
            if (!iz.has_sample || iz.sample_id >= n_shdr) continue;

            uint8_t lokey = iz.lokey > pz.lokey ? iz.lokey : pz.lokey;
            uint8_t hikey = iz.hikey < pz.hikey ? iz.hikey : pz.hikey;
            uint8_t lovel = iz.lovel > pz.lovel ? iz.lovel : pz.lovel;
            uint8_t hivel = iz.hivel < pz.hivel ? iz.hivel : pz.hivel;
            if (lokey > hikey || lovel > hivel) continue;

            const uint8_t *sp = shdr + (uint32_t)iz.sample_id * 46u;
            uint32_t dw_start     = ul_sfz_rd32(sp + 20u);
            uint32_t dw_end       = ul_sfz_rd32(sp + 24u);
            uint32_t dw_loop_s    = ul_sfz_rd32(sp + 28u);
            uint32_t dw_loop_e    = ul_sfz_rd32(sp + 32u);
            uint32_t sr           = ul_sfz_rd32(sp + 36u);
            uint8_t  orig_pitch   = sp[40];
            int8_t   pitch_corr   = (int8_t)sp[41];
            uint16_t sample_link  = ul_sfz_rd16(sp + 42u);
            uint16_t sample_type  = ul_sfz_rd16(sp + 44u);

            if (sample_type & 0x8000u) continue; /* ROM sample not in smpl */
            if (sr < 4000u || sr > 192000u) continue;

            /* Skip redundant stereo rightSample when linked leftSample already covers the same split */
            if (sample_type == 2u) {
                uint32_t k;
                int dup_lr = 0;
                for (k = 0u; k < ul_sfz_bank.zone_count; k++) {
                    const ul_sfz_zone_t *ez = &ul_sfz_bank.zones[k];
                    if (zone_shdr[k] == sample_link &&
                        ez->lokey == lokey && ez->hikey == hikey &&
                        ez->lovel == lovel && ez->hivel == hivel) {
                        dup_lr = 1;
                        break;
                    }
                }
                if (dup_lr) continue;
            }

            int64_t s_start = (int64_t)dw_start + (int64_t)iz.start_off;
            int64_t s_end   = (int64_t)dw_end + (int64_t)iz.end_off;
            if (s_start < 0 || s_end <= s_start + 7 || (uint64_t)s_end > (uint64_t)smpl_frames_tot)
                continue;

            uint32_t us_start = (uint32_t)s_start;
            uint32_t us_end   = (uint32_t)s_end;
            uint32_t frames   = us_end - us_start;
            uint32_t pcm_off  = 0u;
            int      reused   = 0;

            {
                uint32_t k;
                for (k = 0u; k < ul_sfz_bank.zone_count; k++) {
                    if (ul_sfz_bank.zones[k].loaded &&
                        zone_shdr[k] == iz.sample_id &&
                        zone_sstart[k] == us_start &&
                        zone_send[k] == us_end) {
                        pcm_off = ul_sfz_bank.zones[k].pcm_off;
                        frames  = ul_sfz_bank.zones[k].len;
                        reused  = 1;
                        break;
                    }
                }
            }

            if (!reused) {
                uint32_t pool_rem = (UL_SFZ_POOL_SAMPLES > ul_sfz_bank.pool_used)
                                  ? (UL_SFZ_POOL_SAMPLES - ul_sfz_bank.pool_used) : 0u;
                if (frames > pool_rem)
                    frames = pool_rem;
                if (frames < 8u)
                    continue;
                pcm_off = ul_sfz_bank.pool_used;
                const uint8_t *src = sf2 + smpl_off + us_start * 2u;
                int16_t       *dst = &ul_sfz_pool[pcm_off];
                uint32_t       i;
                for (i = 0u; i < frames; i++)
                    dst[i] = (int16_t)ul_sfz_rd16(src + i * 2u);
                ul_sfz_bank.pool_used += frames;
            }

            uint32_t zi = ul_sfz_bank.zone_count++;
            ul_sfz_zone_t *z = &ul_sfz_bank.zones[zi];
            ul_sfz_zone_init_defaults(z);
            ul_sf2_copy_zstr(z->sample, UL_SFZ_PATH_LEN, sp, 20u);
            z->pcm_off         = pcm_off;
            z->len             = frames;
            z->sr_hz           = sr;
            z->rate_q16        = (uint32_t)(((uint64_t)sr << 16) / FS);
            z->lokey           = lokey;
            z->hikey           = hikey;
            z->lovel           = lovel;
            z->hivel           = hivel;
            z->pitch_keycenter = iz.root_set ? iz.overriding_root : (orig_pitch <= 127u ? orig_pitch : 60u);
            z->root_set        = iz.root_set;

            int32_t tot_cents = (iz.coarse_tune + pz.coarse_tune) * 100 +
                                iz.fine_tune + pz.fine_tune + (int32_t)pitch_corr;
            z->tune_cents      = (int16_t)ul_sfz_clamp_i32(tot_cents, -2400, 2400);
            z->exclusive_class = (uint8_t)(iz.excl_class & 0xFFu);
            z->pan             = (int8_t)ul_sfz_clamp_i32(((iz.pan + pz.pan) * 63) / 500, -63, 63);

            int64_t ls = (int64_t)dw_loop_s + (int64_t)iz.startloop_off - (int64_t)us_start;
            int64_t le = (int64_t)dw_loop_e + (int64_t)iz.endloop_off   - (int64_t)us_start;
            if (ls < 0) ls = 0;
            if (le > (int64_t)frames) le = (int64_t)frames;

            if ((iz.sample_mode == 1u || iz.sample_mode == 3u) && le > ls + 4) {
                z->loop_mode    = (iz.sample_mode == 3u) ? UL_SFZ_LOOP_SUSTAIN : UL_SFZ_LOOP_CONTINUOUS;
                z->loop_start   = (uint32_t)ls;
                z->loop_end     = (uint32_t)le;
                z->has_loop_end = 1u;
            } else {
                z->loop_mode    = UL_SFZ_LOOP_NONE;
                z->loop_start   = 0u;
                z->loop_end     = frames;
                z->has_loop_end = 0u;
            }
            z->loaded = 1u;

            zone_shdr[zi]   = iz.sample_id;
            zone_sstart[zi] = us_start;
            zone_send[zi]   = us_end;
            ul_sfz_bank.loaded = 1u;
        }
    }

    return (int)ul_sfz_loaded_count();
}

static const ul_sfz_zone_t *ul_sfz_first_loaded_zone(void)
{
    uint32_t i;
    for (i = 0u; i < ul_sfz_bank.zone_count; i++) {
        const ul_sfz_zone_t *z = &ul_sfz_bank.zones[i];
        if (z->loaded && z->len > 0u)
            return z;
    }
    return 0;
}

static uint32_t ul_sfz_zone_count(void)
{
    return ul_sfz_bank.zone_count;
}

static uint32_t ul_sfz_loaded_count(void)
{
    uint32_t i, c = 0u;
    for (i = 0u; i < ul_sfz_bank.zone_count; i++) {
        if (ul_sfz_bank.zones[i].loaded && ul_sfz_bank.zones[i].len > 0u)
            c++;
    }
    return c;
}

#endif /* UNLEASHED_UL_MULTISAMPLE_C */
