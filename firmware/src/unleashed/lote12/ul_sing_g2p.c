/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Bilingual clean-room Grapheme-to-Phoneme (G2P) & Syllabifier for #54 VOX SING (<= 60 chars, ES/EN). */
#ifndef UNLEASHED_UL_SING_G2P_C
#define UNLEASHED_UL_SING_G2P_C

static inline int sing_is_alpha(char c) { return c >= 'A' && c <= 'Z'; }
static inline int sing_is_vowel_ch(char c)
{
    return c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U' || c == 'Y';
}

static uint8_t sing_cons_char(char c, uint32_t lang)
{
    switch (c) {
    case 'P': return SC_P;
    case 'T': return SC_T;
    case 'K': case 'Q': return SC_K;
    case 'B': return SC_B;
    case 'V': return (lang == SING_LANG_ES) ? SC_B : SC_F;
    case 'D': return SC_D;
    case 'G': return SC_G;
    case 'F': return SC_F;
    case 'S': case 'Z': return SC_S;
    case 'J': return (lang == SING_LANG_ES) ? SC_H : SC_CH;
    case 'H': return (lang == SING_LANG_ES) ? SC_NONE : SC_H;
    case 'M': return SC_M;
    case 'N': return SC_N_CONS;
    case 'L': return SC_L;
    case 'R': return SC_R;
    case 'C': return SC_K;
    case 'X': return SC_S;
    case 'W': return SC_NONE;
    default:  return SC_NONE;
    }
}

/* Match 2-char consonant cluster at src[p], return SC_* and advance *step (1 or 2). */
static uint8_t sing_parse_cons(const char *s, uint32_t len, uint32_t p, uint32_t lang, uint32_t *step)
{
    char c0 = s[p], c1 = (p + 1u < len) ? s[p + 1u] : 0;
    *step = 1u;
    if (c0 == 'C' && c1 == 'H') { *step = 2u; return SC_CH; }
    if (c0 == 'S' && c1 == 'H') { *step = 2u; return SC_SH; }
    if (c0 == 'T' && c1 == 'H') { *step = 2u; return SC_TH; }
    if (c0 == 'P' && c1 == 'H') { *step = 2u; return SC_F; }
    if (c0 == 'C' && c1 == 'K') { *step = 2u; return SC_K; }
    if (c0 == 'R' && c1 == 'R') { *step = 2u; return SC_R; }
    if (c0 == 'L' && c1 == 'L') { *step = 2u; return (lang == SING_LANG_ES) ? SC_NONE : SC_L; }
    if (c0 == 'N' && c1 == 'Y') { *step = 2u; return SC_N_CONS; }
    if (c0 == 'Q' && c1 == 'U') { *step = 2u; return SC_K; }
    if (c0 == 'G' && c1 == 'U' && (p + 2u < len) && (s[p + 2u] == 'E' || s[p + 2u] == 'I')) {
        *step = 2u;
        return SC_G;
    }
    if (c0 == 'C' && (c1 == 'E' || c1 == 'I')) return SC_S;
    if (c0 == 'G' && (c1 == 'E' || c1 == 'I')) return (lang == SING_LANG_ES) ? SC_H : SC_CH;
    if (c0 == 'N' && c1 == 'G') { *step = 2u; return SC_N_CONS; }
    return sing_cons_char(c0, lang);
}

static uint8_t sing_map_single_vowel(char v, uint32_t lang)
{
    if (lang == SING_LANG_ES) {
        switch (v) {
        case 'A': return SV_AA;
        case 'E': return SV_EH;
        case 'I': case 'Y': return SV_IY;
        case 'O': return SV_OH;
        case 'U': return SV_OO;
        default:  return SV_AA;
        }
    }
    switch (v) {
    case 'A': return SV_AE;
    case 'E': return SV_EH;
    case 'I': case 'Y': return SV_IY;
    case 'O': return SV_AA;
    case 'U': return SV_AH;
    default:  return SV_AH;
    }
}

/* Parse vowel nucleus at s[p..], sets v1, v2 (0xFF if none), returns chars consumed. */
static uint32_t sing_parse_vowel(const char *s, uint32_t len, uint32_t p, uint32_t lang, uint8_t *v1, uint8_t *v2)
{
    char c0 = s[p], c1 = (p + 1u < len) ? s[p + 1u] : 0;
    *v2 = 0xFFu;
    if (lang == SING_LANG_EN) {
        if ((c0 == 'E' && c1 == 'E') || (c0 == 'E' && c1 == 'A')) { *v1 = SV_IY; return 2u; }
        if (c0 == 'O' && c1 == 'O') { *v1 = SV_OO; return 2u; }
        if (c0 == 'O' && (c1 == 'A' || c1 == 'W')) { *v1 = SV_OH; *v2 = SV_OO; return 2u; }
        if ((c0 == 'A' && (c1 == 'I' || c1 == 'Y')) || (c0 == 'E' && c1 == 'I')) { *v1 = SV_EH; *v2 = SV_IY; return 2u; }
        if (c0 == 'O' && (c1 == 'U' || c1 == 'W')) { *v1 = SV_AA; *v2 = SV_OO; return 2u; }
        if (c0 == 'O' && (c1 == 'I' || c1 == 'Y')) { *v1 = SV_OH; *v2 = SV_IY; return 2u; }
        if ((c0 == 'E' || c0 == 'I' || c0 == 'U') && c1 == 'R') {
            char c2 = (p + 2u < len) ? s[p + 2u] : 0;
            if (!sing_is_vowel_ch(c2)) { *v1 = SV_ER; return 2u; }
        }
        if (c0 == 'A' && c1 == 'U') { *v1 = SV_AA; return 2u; }
        *v1 = sing_map_single_vowel(c0, lang);
        return 1u;
    }
    /* Spanish diphthongs */
    if (sing_is_vowel_ch(c1) && c1 != 'Y') {
        uint8_t a = sing_map_single_vowel(c0, SING_LANG_ES);
        uint8_t b = sing_map_single_vowel(c1, SING_LANG_ES);
        if (a != b) {
            *v1 = a;
            *v2 = b;
            return 2u;
        }
        *v1 = a;
        return 2u;
    }
    *v1 = sing_map_single_vowel(c0, SING_LANG_ES);
    return 1u;
}

static void ul_sing_normalize_str(const char *in, char *out, uint32_t cap)
{
    uint32_t i = 0u, w = 0u;
    int prev_sp = 1;
    if (!cap) return;
    while (in && in[i] && w + 1u < cap) {
        unsigned char uc = (unsigned char)in[i++];
        char c = (char)uc;
        /* UTF-8 Spanish accents C3 xx */
        if (uc == 0xC3u && in[i]) {
            unsigned char u2 = (unsigned char)in[i++];
            if (u2 == 0xA1u || u2 == 0x81u) c = 'A';
            else if (u2 == 0xA9u || u2 == 0x89u) c = 'E';
            else if (u2 == 0xADu || u2 == 0x8Du) c = 'I';
            else if (u2 == 0xB3u || u2 == 0x93u) c = 'O';
            else if (u2 == 0xBAu || u2 == 0x9Au || u2 == 0xBCu || u2 == 0x9Cu) c = 'U';
            else if (u2 == 0xB1u || u2 == 0x91u) {
                if (w + 2u < cap) { out[w++] = 'N'; out[w++] = 'Y'; prev_sp = 0; }
                continue;
            } else c = ' ';
        }
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c == '\r' || c == '\n' || c == '\t' || c == '_' || c == ',' || c == '.') c = ' ';
        if (c == ' ') {
            if (!prev_sp) { out[w++] = ' '; prev_sp = 1; }
        } else if ((c >= 'A' && c <= 'Z') || c == '-' || (c >= '0' && c <= '9')) {
            out[w++] = c;
            prev_sp = 0;
        }
    }
    while (w > 0u && out[w - 1u] == ' ') w--;
    out[w] = 0;
}

static void ul_sing_reparse(uint32_t ti)
{
    ti %= NTRK;
    ul_sing_cfg_t *cfg = &ul_sing_cfg[ti];
    const char *s = cfg->text;
    uint32_t len = (uint32_t)str_len(s);
    uint32_t p = 0u, u = 0u;
    uint32_t lang = cfg->lang % SING_LANG_N;
    int new_word = 1;

    cfg->txt_len = (uint8_t)(len > UL_SING_TXT_MAX ? UL_SING_TXT_MAX : len);
    while (p < len && u < UL_SING_MAX_UNITS) {
        if (s[p] == ' ') { new_word = 1; p++; continue; }
        if (s[p] == '-') { p++; continue; }

        uint32_t start = p;
        uint8_t onset = SC_NONE, v1 = SV_AA, v2 = 0xFFu, coda = SC_NONE;

        /* Absorb leading consonants up to vowel (take the main onset sound) */
        while (p < len && s[p] != ' ' && s[p] != '-' && !sing_is_vowel_ch(s[p])) {
            uint32_t step = 1u;
            uint8_t c = sing_parse_cons(s, len, p, lang, &step);
            if (c != SC_NONE) onset = c;
            p += step;
        }
        /* Handle silent English trailing 'E' after consonant (e.g., "LOVE", "SING") */
        if (lang == SING_LANG_EN && p < len && s[p] == 'E' &&
            (p + 1u == len || s[p + 1u] == ' ' || s[p + 1u] == '-') && u > 0u &&
            !new_word && onset != SC_NONE) {
            /* Append as coda of previous syllable instead of extra fake vowel */
            ul_sing_unit_t *prev = &cfg->units[u - 1u];
            if ((prev->coda_flags & 31u) == SC_NONE)
                prev->coda_flags = (uint8_t)((prev->coda_flags & ~31u) | (onset & 31u));
            p++;
            continue;
        }

        if (p < len && sing_is_vowel_ch(s[p])) {
            p += sing_parse_vowel(s, len, p, lang, &v1, &v2);
        } else {
            /* Consonant-only token (e.g. hum "MMM") */
            v1 = SV_AH;
        }

        /* Optional coda consonant: consume if word ends, hyphen follows, or >= 2 consonants precede next vowel */
        if (p < len && s[p] != ' ' && s[p] != '-' && !sing_is_vowel_ch(s[p])) {
            uint32_t cstep = 1u;
            uint8_t cand = sing_parse_cons(s, len, p, lang, &cstep);
            uint32_t after = p + cstep;
            int at_end = (after >= len || s[after] == ' ' || s[after] == '-');
            int cluster = (after < len && !sing_is_vowel_ch(s[after]) && s[after] != ' ' && s[after] != '-');
            if (at_end || cluster) {
                coda = cand;
                p = after;
            }
        }

        ul_sing_unit_t *ut = &cfg->units[u++];
        ut->onset = onset;
        ut->v1 = v1;
        ut->v2 = v2;
        ut->coda_flags = (uint8_t)((coda & 31u) | (new_word ? 32u : 0u));
        uint32_t ln = p - start;
        if (ln > 4u) ln = 4u;
        uint32_t k;
        for (k = 0u; k < ln; k++) ut->lbl[k] = s[start + k];
        ut->lbl[ln] = 0;
        new_word = 0;
    }

    if (u == 0u) {
        cfg->units[0].onset = SC_L;
        cfg->units[0].v1 = SV_AA;
        cfg->units[0].v2 = 0xFFu;
        cfg->units[0].coda_flags = 32u;
        str_cpy(cfg->units[0].lbl, "LA", 5);
        u = 1u;
    }
    cfg->unit_cnt = (uint8_t)u;
    if (ul_sing_rt[ti].cursor >= u) ul_sing_rt[ti].cursor = 0u;
}

static void ul_sing_ensure_default(uint32_t ti)
{
    ti %= NTRK;
    ul_sing_cfg_t *cfg = &ul_sing_cfg[ti];
    if (!cfg->text[0]) {
        str_cpy(cfg->text, "FRANKENLUCCA UNLEASHED CANTANDO EN CORO", sizeof cfg->text);
        cfg->speed = 64u;
        ul_sing_reparse(ti);
    } else if (cfg->unit_cnt == 0u) {
        ul_sing_reparse(ti);
    }
}

static void ul_sing_set_text(uint32_t ti, const char *txt, int32_t lang_or_neg)
{
    ti %= NTRK;
    ul_sing_cfg_t *cfg = &ul_sing_cfg[ti];
    ul_sing_normalize_str(txt, cfg->text, sizeof cfg->text);
    if (!cfg->text[0]) str_cpy(cfg->text, "LA LE LI LO LU", sizeof cfg->text);
    if (lang_or_neg >= 0) cfg->lang = (uint8_t)(lang_or_neg % SING_LANG_N);
    ul_sing_reparse(ti);
    ul_sing_rt[ti].cursor = 0u;
}

static void ul_sing_block_tick(uint32_t n)
{
    uint32_t ti;
    for (ti = 0u; ti < NTRK; ti++) {
        if (ul_sing_rt[ti].chord_win > n) ul_sing_rt[ti].chord_win -= n;
        else ul_sing_rt[ti].chord_win = 0u;
    }
}

#endif /* UNLEASHED_UL_SING_G2P_C */
