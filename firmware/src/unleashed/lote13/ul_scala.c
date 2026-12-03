/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote L6 (v0.38): Standard Huygens-Fokker Scala (.scl) microtuning importer & exporter.
 * Stores up to UL_SCALA_SLOTS (16) external .scl tunings in .pool SRAM, loaded via
 * SYNC ALL (/data/tunings/*.scl) or FILES > TUNE > LOAD.
 */
#ifndef UNLEASHED_UL_SCALA_C
#define UNLEASHED_UL_SCALA_C

#define UL_SCALA_SLOTS   16u
#define UL_SCALA_MAX_DEG 32u

typedef struct {
    uint8_t  valid;
    uint8_t  count;
    uint8_t  rsv[2];
    char     name[16];
    int32_t  pitch[UL_SCALA_MAX_DEG + 1u]; /* 1/10000 semitone (= 0.01 cents); pitch[0]=0, pitch[count]=period */
} ul_scala_scale_t;

static ul_scala_scale_t ul_scala_bank[UL_SCALA_SLOTS] __attribute__((section(".pool")));
static uint32_t         ul_scala_hashes[UL_SCALA_SLOTS] __attribute__((section(".pool")));
static uint8_t          ul_scala_cnt;

static uint32_t ul_scala_fnv(const ul_scala_scale_t *s)
{
    uint32_t h = 2166136261u, i;
    h = (h ^ (uint32_t)s->count) * 16777619u;
    for (i = 0; i <= (uint32_t)s->count; i++) {
        uint32_t v = (uint32_t)s->pitch[i];
        h = (h ^ (v & 0xFFu)) * 16777619u;
        h = (h ^ ((v >> 8) & 0xFFu)) * 16777619u;
        h = (h ^ ((v >> 16) & 0xFFu)) * 16777619u;
        h = (h ^ ((v >> 24) & 0xFFu)) * 16777619u;
    }
    return h ? h : 1u;
}

static void ul_scala_make_name(char dst[16], const char *src, const char *fallback)
{
    const char *p = (src && src[0]) ? src : (fallback && fallback[0] ? fallback : "SCALA");
    uint32_t i = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (!*p) p = (fallback && fallback[0]) ? fallback : "SCALA";
    while (p[i] && p[i] != '\r' && p[i] != '\n' && i < 15u) {
        char ch = p[i];
        if (ch == '.' && fallback == p) break; /* strip .scl extension when using filename */
        dst[i++] = (ch >= 32 && ch < 127) ? ch : '_';
    }
    while (i > 0u && dst[i - 1u] == ' ') i--;
    dst[i] = 0;
    if (!dst[0]) {
        dst[0] = 'S'; dst[1] = 'C'; dst[2] = 'L'; dst[3] = 0;
    }
}

static int ul_scala_next_line(const uint8_t *buf, uint32_t bytes, uint32_t *pos,
                              char *line, uint32_t cap, int allow_empty)
{
    while (*pos < bytes) {
        uint32_t start = *pos, len = 0, first_nb = 0;
        while (*pos < bytes && buf[*pos] != '\n' && buf[*pos] != '\r') (*pos)++;
        len = *pos - start;
        if (*pos < bytes && buf[*pos] == '\r') (*pos)++;
        if (*pos < bytes && buf[*pos] == '\n') (*pos)++;
        while (first_nb < len && (buf[start + first_nb] == ' ' || buf[start + first_nb] == '\t'))
            first_nb++;
        if (first_nb < len && buf[start + first_nb] == '!')
            continue; /* comment line */
        if (!allow_empty && first_nb >= len)
            continue;
        {
            uint32_t cp = len < cap - 1u ? len : cap - 1u;
            memcpy(line, buf + start, cp);
            line[cp] = 0;
        }
        return 1;
    }
    return 0;
}

static int ul_scala_parse_value(const char *s, int32_t *out_c100)
{
    uint32_t i = 0, has_dot = 0, has_slash = 0, slash_pos = 0;
    char tok[48];
    uint32_t tlen = 0;
    while (s[i] == ' ' || s[i] == '\t') i++;
    while (s[i] && s[i] != ' ' && s[i] != '\t' && s[i] != '!' && tlen < sizeof(tok) - 1u) {
        if (s[i] == '.') has_dot = 1u;
        if (s[i] == '/' && !has_slash) { has_slash = 1u; slash_pos = tlen; }
        tok[tlen++] = s[i++];
    }
    tok[tlen] = 0;
    if (tlen == 0u) return 0;

    if (has_dot) {
        /* Decimal cents: e.g. "701.955", "-5.0", "1200." */
        double neg = 1.0, val = 0.0, frac = 0.0, div = 1.0;
        uint32_t j = 0, in_frac = 0, digits = 0;
        if (tok[j] == '-') { neg = -1.0; j++; }
        else if (tok[j] == '+') j++;
        for (; j < tlen; j++) {
            char c = tok[j];
            if (c == '.') {
                if (in_frac) return 0;
                in_frac = 1u;
                continue;
            }
            if (c < '0' || c > '9') return 0;
            digits++;
            if (!in_frac) val = val * 10.0 + (double)(c - '0');
            else {
                div *= 10.0;
                frac += (double)(c - '0') / div;
            }
        }
        if (!digits) return 0;
        double c100 = neg * (val + frac) * 100.0;
        *out_c100 = (int32_t)(c100 >= 0.0 ? (c100 + 0.5) : (c100 - 0.5));
        return 1;
    }

    if (has_slash) {
        /* Frequency ratio p/q */
        uint32_t num = 0u, den = 0u, j;
        if (slash_pos == 0u || slash_pos + 1u >= tlen) return 0;
        for (j = 0; j < slash_pos; j++) {
            if (tok[j] < '0' || tok[j] > '9') return 0;
            num = num * 10u + (uint32_t)(tok[j] - '0');
        }
        for (j = slash_pos + 1u; j < tlen; j++) {
            if (tok[j] < '0' || tok[j] > '9') return 0;
            den = den * 10u + (uint32_t)(tok[j] - '0');
        }
        if (num == 0u || den == 0u) return 0;
        double c100 = 120000.0 * log2((double)num / (double)den);
        *out_c100 = (int32_t)(c100 >= 0.0 ? (c100 + 0.5) : (c100 - 0.5));
        return 1;
    }

    /* Integer ratio (k/1) */
    {
        uint32_t num = 0u, j;
        for (j = 0; j < tlen; j++) {
            if (tok[j] < '0' || tok[j] > '9') return 0;
            num = num * 10u + (uint32_t)(tok[j] - '0');
        }
        if (num == 0u) return 0;
        double c100 = 120000.0 * log2((double)num);
        *out_c100 = (int32_t)(c100 >= 0.0 ? (c100 + 0.5) : (c100 - 0.5));
        return 1;
    }
}

static int ul_scala_parse(const uint8_t *buf, uint32_t bytes, const char *filename, ul_scala_scale_t *out)
{
    char line[128];
    uint32_t pos = 0u, i = 0u;
    int32_t cnt = 0;
    if (!buf || !bytes || !out) return 0;
    memset(out, 0, sizeof *out);

    if (!ul_scala_next_line(buf, bytes, &pos, line, sizeof line, 1)) return 0;
    ul_scala_make_name(out->name, line, filename);

    {
        char cnt_line[64];
        const char *p;
        if (!ul_scala_next_line(buf, bytes, &pos, cnt_line, sizeof cnt_line, 0)) return 0;
        p = cnt_line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p < '0' || *p > '9') return 0;
        while (*p >= '0' && *p <= '9') {
            cnt = cnt * 10 + (*p - '0');
            if (cnt > (int32_t)UL_SCALA_MAX_DEG) break;
            p++;
        }
    }
    if (cnt < 1 || cnt > (int32_t)UL_SCALA_MAX_DEG) return 0;

    out->count = (uint8_t)cnt;
    out->pitch[0] = 0;
    for (i = 1u; i <= (uint32_t)cnt; i++) {
        int32_t v = 0;
        if (!ul_scala_next_line(buf, bytes, &pos, line, sizeof line, 0)) return 0;
        if (!ul_scala_parse_value(line, &v)) return 0;
        out->pitch[i] = v;
    }
    if (out->pitch[cnt] <= 0) return 0; /* non-positive period invalid */
    out->valid = 1u;
    return 1;
}

static int ul_scala_import_dedup(const uint8_t *buf, uint32_t bytes, const char *filename, uint8_t *out_slot)
{
    ul_scala_scale_t s;
    uint32_t sig, i;
    if (!ul_scala_parse(buf, bytes, filename, &s)) return -1;
    sig = ul_scala_fnv(&s);
    for (i = 0u; i < ul_scala_cnt && i < UL_SCALA_SLOTS; i++) {
        if (ul_scala_hashes[i] == sig && ul_scala_bank[i].valid &&
            ul_scala_bank[i].count == s.count) {
            if (out_slot) *out_slot = (uint8_t)i;
            return 0;
        }
    }
    if (ul_scala_cnt >= UL_SCALA_SLOTS) return -1;
    i = ul_scala_cnt++;
    ul_scala_bank[i] = s;
    ul_scala_hashes[i] = sig;
    if (out_slot) *out_slot = (uint8_t)i;
    return 1;
}

static uint32_t ul_scala_count(void)
{
    return (uint32_t)ul_scala_cnt;
}

static const char *ul_scala_name(uint32_t slot)
{
    if (slot < ul_scala_cnt && ul_scala_bank[slot].valid)
        return ul_scala_bank[slot].name;
    return "EMPTY";
}

static int32_t ul_scala_pitch_c10(uint32_t slot, int32_t root, int32_t trans, uint8_t note)
{
    const ul_scala_scale_t *s;
    int32_t d, cnt, cyc, idx, target_c100, eq_c100;
    if (slot >= ul_scala_cnt || !ul_scala_bank[slot].valid || !ul_scala_bank[slot].count)
        return 0;
    s = &ul_scala_bank[slot];
    d = (int32_t)note - 60 - root - trans;
    cnt = (int32_t)s->count;
    cyc = d >= 0 ? (d / cnt) : -((-d + cnt - 1) / cnt);
    idx = d - cyc * cnt;
    target_c100 = (60 + root + trans) * 10000 + cyc * s->pitch[cnt] + s->pitch[idx];
    eq_c100 = (int32_t)note * 10000;
    return (target_c100 - eq_c100) / 10; /* tenths of a cent */
}

#endif /* UNLEASHED_UL_SCALA_C */
