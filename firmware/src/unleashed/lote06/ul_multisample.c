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
