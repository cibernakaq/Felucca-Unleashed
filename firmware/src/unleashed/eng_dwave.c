/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hugelton Instruments
 * Copyright (C) 2026 OSCILL/R (DUELL 1.5.1)
 * Adapted for Felucca Unleashed v0.14:
 * Engine #49 DWAVE: DUELL Band-Limited Additive Wavetable Synthesizer
 *   - 26 mathematical multi-frame wavetables (19 frames x 64 harmonics, 5 band-limited levels)
 *   - 3 user wavetable slots (USR1..3) loadable from .wt or .wav via /data/wavetables/
 *   - BEND phase warp, PolyBLEP Hard SYNC, STEP staircase scan w/ hysteresis, Detune (DTN)
 *   - Built-in 2-pole Simper SVF filter (CUT, RES) */
#ifndef UNLEASHED_ENG_DWAVE_C
#define UNLEASHED_ENG_DWAVE_C

#include "dsp_float.h"

#define DWV_NU     3u
#define DWV_NX     192u
#define DWV_NTF    26u
#define DWV_NT     (DWV_NTF + DWV_NU + DWV_NX)
#define DWV_F      19u
#define DWV_NL     5u
#define DWV_H      64u
#define DWV_FS     646u
#define DWV_FUND   645u
#define DWV_NPT    165u
#define DWV_FPMAX  (((int32_t)(DWV_F - 1u) << 16) - 1)
#define DWV_FPQ    ((int32_t)(((DWV_F - 1u) << 26) / (127u << 8)))
#define DWV_SAFE   38196000u
#define DWV_RMS    6350
#define DWV_DF     8u
#define DWV_WT_VER 1u

static const uint16_t DWV_LO[DWV_NL] = {0, 257, 386, 515, 580};
static const uint16_t DWV_N[DWV_NL]  = {256, 128, 128, 64, 64};
static const uint8_t  DWV_SH[DWV_NL] = {24, 25, 25, 26, 26};

typedef struct {
    uint8_t ver, nf, nh, flags;
    char name[8];
    uint8_t amp[DWV_F * DWV_H];
} dwv_wt_obj_t;

typedef struct {
    uint8_t want, have, uver, rsv;
} dwv_hdr_t;

typedef struct {
    dwv_hdr_t h;
    int8_t tab[DWV_F * DWV_FS];
} dwv_mem_t;
ENG_MEM_FITS("DWAVE", sizeof(dwv_mem_t));

static char dwv_uname[DWV_NU][9] = {"USR1", "USR2", "USR3"};
static char dwv_xname[DWV_NX][9] __attribute__((section(".pool")));
static const char *N_DWV_TABLE[DWV_NT] = {
    "SAWSQ", "PWM", "HARM", "ODD", "ORGAN", "VOWEL", "BRASS", "BOWED", "RESO", "COMB", "DIGI",
    "GLASS", "CHIME", "ROUGH", "BAND", "DUAL", "THIN", "PIPE", "REESE", "HOOVR", "GROWL",
    "WOBBL", "YELL", "METAL", "STAIR", "AIR",
    dwv_uname[0], dwv_uname[1], dwv_uname[2]
};
static const char *const N_DWV_STEPS[19] = {
    "OFF", "2", "3", "4", "5", "6", "7", "8", "9", "10",
    "11", "12", "13", "14", "15", "16", "17", "18", "19"
};

static dwv_wt_obj_t dwv_utab[DWV_NU];
static uint8_t dwv_used, dwv_uver[DWV_NU];
static dwv_wt_obj_t dwv_xtab[DWV_NX] __attribute__((section(".pool")));
static uint32_t dwv_xhash[DWV_NX] __attribute__((section(".pool")));
static uint32_t dwv_xchash[DWV_NX] __attribute__((section(".pool")));
static uint8_t dwv_xver[DWV_NX] __attribute__((section(".pool")));
static uint16_t dwv_xcount __attribute__((section(".pool")));
static int32_t dwv_build_a[DWV_H + 1u];
static int32_t dwv_build_oe[2u * DWV_NPT];
static int32_t dwv_ic1[NTRK][NVOICE], dwv_ic2[NTRK][NVOICE];
static uint8_t dwv_stk[NTRK][NVOICE], dwv_stn[NTRK][NVOICE];
static dsp_hiir_2x_t dwv_hiir_up[NTRK][NVOICE] __attribute__((section(".pool")));
static dsp_hiir_2x_t dwv_hiir_dn[NTRK][NVOICE] __attribute__((section(".pool")));
static fm_adaa2_t    dwv_adaa[NTRK][NVOICE] __attribute__((section(".pool")));
#if !defined(__PI32V2__)
#define DWV_F32_NL  7u
#define DWV_F32_PTS 256u
static float   dwv_f32_tab[NPART][DWV_F][DWV_F32_NL][DWV_F32_PTS] __attribute__((section(".pool")));
static uint8_t dwv_f32_have[NPART] __attribute__((section(".pool")));
static uint8_t dwv_f32_uver[NPART] __attribute__((section(".pool")));
#endif
#ifdef UNLEASHED_UL_WT_CACHE_H
static uint8_t dwv_cache_slot_p1[NTRK] __attribute__((section(".pool")));
static inline void dwv_bind_cache(uint32_t ti, int cache_slot)
{
    if (ti >= NTRK) return;
    dwv_cache_slot_p1[ti] = (cache_slot >= 0 && (uint32_t)cache_slot < UL_WT_CACHE_SLOTS)
        ? (uint8_t)(cache_slot + 1) : 0u;
}
static inline int dwv_bind_wt(uint32_t ti, uint32_t wt_hash, const char *wt_name)
{
    int slot = ul_wt_cache_find(wt_hash, wt_name);
    dwv_bind_cache(ti, slot);
    return slot;
}
#endif

static const uint32_t DWV_AMP[16] = {
    65536, 62757, 60097, 57549, 55109, 52773, 50535, 48393,
    46341, 44376, 42495, 40693, 38968, 37316, 35734, 34219
};

static int32_t dwv_wt_q16(uint32_t b)
{
    return b ? (int32_t)(DWV_AMP[(255u - b) & 15u] >> ((255u - b) >> 4)) : 0;
}

static void dwv_wt_names(void)
{
    uint32_t u, i;
    for (u = 0; u < DWV_NU; u++) {
        const char *src = dwv_utab[u].name;
        for (i = 0; i < 9u; i++)
            dwv_uname[u][i] = 0;
        if (!(dwv_used >> u & 1u) || !src[0]) {
            dwv_uname[u][0] = 'U'; dwv_uname[u][1] = 'S'; dwv_uname[u][2] = 'R';
            dwv_uname[u][3] = (char)('1' + u);
        } else {
            for (i = 0; i < 8u && src[i]; i++)
                dwv_uname[u][i] = src[i];
        }
    }
    for (u = 0; u < DWV_NX; u++) {
        N_DWV_TABLE[DWV_NTF + DWV_NU + u] = dwv_xname[u];
        if (u < dwv_xcount && dwv_xtab[u].name[0]) {
            for (i = 0; i < 8u && dwv_xtab[u].name[i]; i++)
                dwv_xname[u][i] = dwv_xtab[u].name[i];
            dwv_xname[u][i] = 0;
        } else {
            dwv_xname[u][0] = '-'; dwv_xname[u][1] = '-'; dwv_xname[u][2] = '-'; dwv_xname[u][3] = 0;
        }
    }
}

static uint64_t dwv_isqrt(uint64_t v)
{
    uint64_t r = 0, b = (uint64_t)1 << 62;
    while (b > v)
        b >>= 2;
    while (b) {
        if (v >= r + b) {
            v -= r + b;
            r = (r >> 1) + b;
        } else {
            r >>= 1;
        }
        b >>= 2;
    }
    return r;
}

static inline uint32_t dwv_rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t dwv_fnv32(const uint8_t *p, uint32_t n)
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < n; i++) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h ? h : 1u;
}

static uint32_t dwv_name_hash(const char *s)
{
    uint32_t h = 2166136261u;
    if (!s) return 0u;
    while (*s) {
        uint8_t c = (uint8_t)*s++;
        if (c >= 'A' && c <= 'Z') c = (uint8_t)(c + 32u);
        h ^= c;
        h *= 16777619u;
    }
    return h ? h : 1u;
}

static void dwv_encode_frame_samples_obj(dwv_wt_obj_t *dst, uint32_t f, const int32_t *sv_128)
{
    int32_t mag[DWV_H + 1u], maxm = 1;
    uint32_t n, k;
    for (k = 1; k <= DWV_H; k++) {
        int64_t acc_s = 0, acc_c = 0;
        for (n = 0; n < 128u; n++) {
            uint32_t ph = ((n * k * 8u) & 1023u);
            acc_s += (int64_t)sv_128[n] * SINE[ph];
            acc_c += (int64_t)sv_128[n] * SINE[(ph + 256u) & 1023u];
        }
        uint64_t ms = (uint64_t)((acc_s >> 15) * (acc_s >> 15) + (acc_c >> 15) * (acc_c >> 15));
        mag[k] = (int32_t)dwv_isqrt(ms);
        if (mag[k] > maxm)
            maxm = mag[k];
    }
    for (k = 1; k <= DWV_H; k++) {
        uint32_t amp = (uint32_t)(((int64_t)mag[k] * 255) / maxm);
        uint8_t enc = 0;
        if (amp > 0u) {
            uint32_t lv = 255u, cur = 255u;
            while (cur > amp && lv > 1u) {
                lv--;
                cur = (uint32_t)((dwv_wt_q16(lv) * 255) >> 16);
            }
            enc = (uint8_t)lv;
        }
        dst->amp[f * DWV_H + k - 1u] = enc;
    }
}

static void dwv_utab_init_obj(dwv_wt_obj_t *dst, const char *name)
{
    uint32_t k;
    memset(dst, 0, sizeof *dst);
    dst->ver = DWV_WT_VER;
    dst->nf = DWV_F;
    dst->nh = DWV_H;
    if (name) {
        for (k = 0; k < 8u && name[k] && name[k] != '.'; k++) {
            char ch = name[k];
            if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
            dst->name[k] = (ch >= 32 && ch <= 126) ? ch : '_';
        }
    }
}

/* Native Surge XT ("vawt") .wt multi-frame decoder (int16 flags&4 or IEEE float32) */
static int dwv_decode_vawt_obj(dwv_wt_obj_t *dst, const uint8_t *b, uint32_t len, const char *name)
{
    if (!dst || len < 16u || b[0] != 'v' || b[1] != 'a' || b[2] != 'w' || b[3] != 't')
        return 0;
    uint32_t wsize = dwv_rd32(b + 4);
    uint32_t wcnt = (uint32_t)b[8] | ((uint32_t)b[9] << 8);
    uint32_t flags = (uint32_t)b[10] | ((uint32_t)b[11] << 8);
    int is_i16 = (flags & 4u) != 0u;
    uint32_t sb = is_i16 ? 2u : 4u;
    if (wsize < 16u || wsize > 4096u || wcnt == 0u || wcnt > 512u)
        return 0;
    if ((uint64_t)12u + (uint64_t)wsize * (uint64_t)wcnt * (uint64_t)sb > (uint64_t)len)
        return 0;

    dwv_utab_init_obj(dst, name ? name : "SURGEWT");
    uint32_t f, n;
    for (f = 0; f < DWV_F; f++) {
        uint32_t sf = wcnt > 1u ? (f * (wcnt - 1u)) / (DWV_F - 1u) : 0u;
        const uint8_t *fp = b + 12u + sf * wsize * sb;
        int32_t sv128[128];
        for (n = 0; n < 128u; n++) {
            uint32_t idx = (n * wsize) >> 7;
            const uint8_t *sp = fp + (idx % wsize) * sb;
            if (is_i16) {
                sv128[n] = (int16_t)((uint16_t)sp[0] | ((uint16_t)sp[1] << 8));
            } else {
                uint32_t u = dwv_rd32(sp);
                float fv;
                memcpy(&fv, &u, sizeof fv);
                if (!(fv >= -2.0f && fv <= 2.0f)) fv = 0.0f;
                sv128[n] = clamp((int32_t)(fv * 32767.0f), -32767, 32767);
            }
        }
        dwv_encode_frame_samples_obj(dst, f, sv128);
    }
    return 1;
}

static int dwv_import_surge_wt(uint32_t slot, const uint8_t *b, uint32_t len, const char *name)
{
    if (slot >= DWV_NU || !dwv_decode_vawt_obj(&dwv_utab[slot], b, len, name))
        return 0;
    dwv_used |= (uint8_t)(1u << slot);
    dwv_uver[slot]++;
    dwv_wt_names();
    return 1;
}

static int dwv_set_user_wt(uint32_t slot, const uint8_t *b, uint32_t len)
{
    uint32_t i, on = 0;
    if (slot < DWV_NU && len >= 16u && b[0] == 'v' && b[1] == 'a' && b[2] == 'w' && b[3] == 't')
        return dwv_import_surge_wt(slot, b, len, "SURGEWT");
    if (slot >= DWV_NU || len != sizeof(dwv_wt_obj_t) || b[0] != DWV_WT_VER || b[1] != DWV_F || b[2] != DWV_H || b[3])
        return 0;
    for (i = 12u; i < len; i++)
        on |= b[i];
    if (!on)
        return 0;
    memcpy(&dwv_utab[slot], b, sizeof(dwv_wt_obj_t));
    dwv_used |= (uint8_t)(1u << slot);
    dwv_uver[slot]++;
    dwv_wt_names();
    return 1;
}

static int dwv_decode_wav_obj(dwv_wt_obj_t *dst, const uint8_t *buf, uint32_t len, const char *name)
{
    uint32_t pos = 12u, fmt_ch = 1u, fmt_bits = 16u, fmt_pcm = 1u, data_off = 0, data_sz = 0;
    uint32_t bpf, nframes, f, n, wlen;
    if (!dst || len < 44u || memcmp(buf, "RIFF", 4) || memcmp(buf + 8, "WAVE", 4))
        return 0;
    while (pos + 8u <= len) {
        uint32_t csz = dwv_rd32(buf + pos + 4);
        if (!memcmp(buf + pos, "fmt ", 4) && pos + 8u + 16u <= len) {
            fmt_pcm = (uint32_t)buf[pos + 8] | ((uint32_t)buf[pos + 9] << 8);
            fmt_ch = (uint32_t)buf[pos + 10] | ((uint32_t)buf[pos + 11] << 8);
            fmt_bits = (uint32_t)buf[pos + 22] | ((uint32_t)buf[pos + 23] << 8);
        } else if (!memcmp(buf + pos, "data", 4)) {
            data_off = pos + 8u;
            data_sz = csz < len - data_off ? csz : len - data_off;
            break;
        }
        pos += 8u + ((csz + 1u) & ~1u);
    }
    if (!data_off || !fmt_ch || (fmt_pcm != 1u && fmt_pcm != 3u))
        return 0;
    bpf = fmt_ch * (fmt_bits >> 3);
    if (!bpf)
        return 0;
    nframes = data_sz / bpf;
    if (nframes < 64u)
        return 0;
    wlen = nframes >= DWV_F * 256u ? nframes / DWV_F : (nframes > 2048u ? 2048u : nframes);
    if (wlen < 64u)
        wlen = 64u;
    dwv_utab_init_obj(dst, name);
    for (f = 0; f < DWV_F; f++) {
        uint32_t start = nframes > wlen ? (uint32_t)(((uint64_t)(nframes - wlen) * f) / (DWV_F - 1u)) : 0u;
        int32_t sv128[128];
        for (n = 0; n < 128u; n++) {
            uint32_t idx = start + (uint32_t)(((uint64_t)n * wlen) / 128u);
            const uint8_t *sp = buf + data_off + (idx % nframes) * bpf;
            int32_t sv = 0;
            if (fmt_pcm == 1u && fmt_bits == 16u)
                sv = (int16_t)((uint16_t)sp[0] | ((uint16_t)sp[1] << 8));
            else if (fmt_pcm == 1u && fmt_bits == 24u)
                sv = ((int32_t)(int8_t)sp[2] << 8) | sp[1];
            else if (fmt_pcm == 1u && fmt_bits == 8u)
                sv = ((int32_t)sp[0] - 128) << 8;
            sv128[n] = sv;
        }
        dwv_encode_frame_samples_obj(dst, f, sv128);
    }
    return 1;
}

static int dwv_import_wav(uint32_t slot, const uint8_t *buf, uint32_t len, const char *name)
{
    if (slot >= DWV_NU || !dwv_decode_wav_obj(&dwv_utab[slot], buf, len, name))
        return 0;
    dwv_used |= (uint8_t)(1u << slot);
    dwv_uver[slot]++;
    dwv_wt_names();
    return 1;
}

static int dwv_ext_has_file(const char *fname)
{
    uint32_t fh = dwv_name_hash(fname), i;
    if (!fh) return 0;
    for (i = 0; i < dwv_xcount; i++)
        if (dwv_xhash[i] == fh)
            return 1;
    return 0;
}

/* Bulk import into extended bank (DWV_NTF + DWV_NU .. DWV_NT-1) with filename & content dedup.
 * Returns: 1 added, 0 skipped duplicate, -1 full or invalid. */
static int dwv_ext_import_dedup(const uint8_t *buf, uint32_t len, const char *fname)
{
    uint32_t fh = dwv_name_hash(fname), ch, i;
    dwv_wt_obj_t *dst;
    if (!buf || len < 16u || dwv_ext_has_file(fname))
        return (!buf || len < 16u) ? -1 : 0;
    ch = dwv_fnv32(buf, len < 256u ? len : 256u) ^ (len * 2654435761u);
    if (!ch) ch = 1u;
    for (i = 0; i < dwv_xcount; i++)
        if (dwv_xchash[i] == ch)
            return 0;
    if (dwv_xcount >= DWV_NX)
        return -1;
    dst = &dwv_xtab[dwv_xcount];
    if (!dwv_decode_vawt_obj(dst, buf, len, fname) && !dwv_decode_wav_obj(dst, buf, len, fname)) {
        if (len == sizeof(dwv_wt_obj_t) && buf[0] == DWV_WT_VER && buf[1] == DWV_F && buf[2] == DWV_H && !buf[3])
            memcpy(dst, buf, sizeof *dst);
        else
            return -1;
    }
    dwv_xhash[dwv_xcount] = fh;
    dwv_xchash[dwv_xcount] = ch;
    dwv_xver[dwv_xcount]++;
    dwv_xcount++;
#ifdef UNLEASHED_UL_WT_CACHE_H
    (void)ul_wt_cache_put(buf, len, fname, fh);
#endif
    dwv_wt_names();
    return 1;
}

static int32_t dwv_sin(uint32_t turn16) { return sine_i(turn16 << 16); }

static int32_t dwv_exp2(int32_t x16)
{
    uint32_t i = (uint32_t)x16 >> 16, f = (uint32_t)x16 & 0xFFFFu;
    uint32_t m = 65536u + ((f * (43024u + ((f * 22512u) >> 16))) >> 16);
    return (int32_t)(m << i);
}

static int32_t dwv_step(int32_t c16, uint32_t j)
{
    int32_t d = c16 - (int32_t)(j - 1u) * 65536;
    return d < 0 ? 0 : d > 65536 ? 65536 : d;
}

static int32_t dwv_res(int64_t d16, int64_t w16)
{
    int64_t w2;
    w16 = w16 < 65536 ? 65536 : w16;
    w2 = w16 * w16;
    return (int32_t)((w2 * 65536) / (w2 + d16 * d16));
}

static const uint16_t DWV_DB[9] = {0, 5843, 8250, 11654, 16462, 23253, 32846, 46395, 65535};
static const uint8_t  DWV_ORG_K[7] = {1, 2, 3, 4, 5, 6, 8};
static const uint8_t  DWV_ORG[5][7] = {
    {8, 0, 0, 0, 0, 0, 0}, {8, 8, 0, 0, 0, 0, 0}, {8, 8, 8, 0, 0, 0, 0},
    {8, 8, 8, 8, 0, 0, 0}, {8, 8, 8, 8, 8, 8, 8}
};
static const uint16_t DWV_VOW[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}};
static const uint16_t DWV_VOW_BW[3] = {90, 110, 170};
static const uint16_t DWV_VOW_A[3]  = {65535, 39000, 23000};
static const uint8_t  DWV_CHIME[10] = {1, 3, 5, 9, 13, 19, 25, 32, 40, 49};
static const uint8_t  DWV_PIPE[10]  = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32};
static const uint32_t DWV_MEMB[8]   = {65536, 104464, 139985, 150471, 173867, 191234, 206832, 229442};
static const uint16_t DWV_GRL[5][3] = {{300, 870, 2240}, {440, 1020, 2240}, {570, 840, 2410}, {730, 1090, 2440}, {660, 1720, 2410}};
static const uint16_t DWV_YEL[5][3] = {{730, 1090, 3000}, {660, 1720, 3000}, {530, 1840, 3000}, {390, 1990, 3000}, {270, 2290, 3000}};
static const uint16_t DWV_FBW[2][3] = {{60, 80, 120}, {90, 110, 300}};
static const uint8_t  DWV_FG[2][4]  = {{4, 64, 48, 24}, {3, 32, 64, 96}};
static const uint8_t  DWV_STEPS[DWV_F] = {64, 48, 40, 32, 26, 22, 19, 16, 14, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3};

static void dwv_fm(uint32_t c, uint32_t m, int32_t i16, int32_t *a)
{
    int32_t *td = dwv_build_oe;
    uint32_t it = (uint32_t)(((int64_t)i16 * 10430) >> 16), n, k;
    for (n = 1; n < 128u; n++) {
        uint32_t ph = c * n * (1u << 24) + (uint32_t)(int32_t)SINE[(m * n * 4u) & 1023u] * it * 2u;
        td[n] = sine_i(ph);
    }
    for (k = 1; k <= DWV_H; k++) {
        int64_t acc = 0;
        uint32_t i;
        for (n = 1, i = 4u * k; n < 128u; n++, i += 4u * k)
            acc += (int64_t)td[n] * SINE[i & 1023u];
        a[k] = (int32_t)(acc >> 20);
    }
}

static void dwv_recipe(uint32_t tb, int32_t x, int32_t *a)
{
    uint32_t k, j, seg = (uint32_t)x * 4u, i4 = seg >> 16 > 3u ? 3u : seg >> 16;
    int32_t f4 = seg >> 16 > 3u ? 65536 : (int32_t)(seg & 0xFFFFu);
    for (k = 0; k <= DWV_H; k++)
        a[k] = 0;
    switch (tb) {
    case 4:
        for (j = 0; j < 7u; j++) {
            int32_t u = DWV_DB[DWV_ORG[i4][j]], w = DWV_DB[DWV_ORG[i4 + 1u][j]];
            a[DWV_ORG_K[j]] = u + (int32_t)(((int64_t)(w - u) * f4) >> 16);
        }
        return;
    case 10:
        dwv_fm(1, 1, x * 7, a);
        return;
    case 11:
        dwv_fm(1, 7, 13107 + x * 3, a);
        return;
    case 12: {
        int32_t r = 19661 + (int32_t)(((int64_t)x * 36045) >> 16), v = 65536;
        for (j = 0; j < 10u; j++, v = (int32_t)(((int64_t)v * r) >> 16))
            a[DWV_CHIME[j]] = v;
        return;
    }
    case 17: {
        int32_t c = 65536 + x * 9;
        for (j = 0; j < 10u; j++) {
            int32_t g = (int32_t)(((int64_t)(65536 - (int32_t)j * 4500) * dwv_step(c, j + 1u)) >> 16);
            for (k = 1; k <= 3u && DWV_PIPE[j] * k <= DWV_H; k++)
                a[DWV_PIPE[j] * k] += g / (int32_t)(k * k);
        }
        return;
    }
    case 23: {
        uint32_t s = (uint32_t)dwv_exp2(65536 + x * 2);
        int32_t lv = 52429;
        a[1] = 65536;
        for (j = 0; j < 8u; j++, lv = (lv * 4) / 5) {
            uint32_t p = (uint32_t)(((uint64_t)DWV_MEMB[j] * s) >> 16), h = p >> 16;
            int32_t fr = (int32_t)(p & 0xFFFFu), sv = j & 1u ? -lv : lv;
            if (h <= DWV_H)
                a[h] += (int32_t)(((int64_t)sv * (65536 - fr)) >> 16);
            if (h + 1u <= DWV_H)
                a[h + 1u] += (int32_t)(((int64_t)sv * fr) >> 16);
        }
        return;
    }
    default:
        break;
    }
    for (k = 1; k <= DWV_H; k++) {
        int32_t v = 65536 / (int32_t)k;
        switch (tb) {
        case 0:
            if (!(k & 1u))
                v = (int32_t)(((int64_t)v * (65536 - x)) >> 16);
            break;
        case 1: {
            uint32_t w = 32768u - (uint32_t)(((int64_t)x * 29491) >> 16);
            v = (dwv_sin((k * w) >> 1) * 2) / (int32_t)k;
            break;
        }
        case 2:
            v = (int32_t)(((int64_t)v * dwv_step(dwv_exp2(x * 6), k)) >> 16);
            break;
        case 3:
            v = k & 1u ? (int32_t)(((int64_t)v * dwv_step(dwv_exp2(x * 5), (k + 1u) >> 1)) >> 16) : 0;
            break;
        case 5: {
            int64_t sum = 0;
            for (j = 0; j < 3u; j++) {
                int32_t fq = DWV_VOW[i4][j] + (int32_t)(((int64_t)(DWV_VOW[i4 + 1u][j] - DWV_VOW[i4][j]) * f4) >> 16);
                int64_t c16 = (int64_t)fq * 501, w16 = (int64_t)DWV_VOW_BW[j] * 501, d = ((int64_t)k << 16) - c16, w2;
                w16 = w16 < 65536 ? 65536 : w16;
                w2 = w16 * w16;
                sum += ((int64_t)DWV_VOW_A[j] * (int32_t)((w2 * 65536) / (w2 + d * d))) >> 16;
            }
            v = (int32_t)(sum * 8 / (8 + (int32_t)k));
            break;
        }
        case 6: {
            int64_t K = (int64_t)dwv_exp2(x * 3) * 3 / 2, K2 = K * K;
            v = (int32_t)((K2 * 65536) / (K2 + ((int64_t)k * k << 32)));
            break;
        }
        case 7: {
            uint32_t b = (uint32_t)(((uint64_t)65536 << 16) / (4u * 65536u + 12u * (uint32_t)x));
            v = (dwv_sin((k * b) >> 1) * 2) / (int32_t)k;
            break;
        }
        case 8: {
            int64_t c = dwv_exp2(65536 + x * 5), r = ((int64_t)k << 32) / c, om = 65536 - ((r * r) >> 16);
            int64_t den = om * om + (r / 6) * (r / 6);
            uint64_t sq = dwv_isqrt((uint64_t)den);
            v = (int32_t)((((int64_t)1 << 32) / (int64_t)(sq ? sq : 1)) / (int32_t)k);
            break;
        }
        case 9: {
            uint32_t t = (uint32_t)(((uint64_t)65536 << 16) / (3u * (uint32_t)dwv_exp2(x * 3)));
            int32_t g = 65536 + ((dwv_sin(k * t + 16384u) * 58982) >> 15);
            v = (int32_t)(((int64_t)v * g) / 124518);
            break;
        }
        case 13: {
            uint32_t h = k * 2654435761u, r = 13107u + (((h >> 16) * 52429u) >> 16);
            int64_t is = ((int64_t)1 << 32) / (int64_t)dwv_isqrt((uint64_t)k << 32);
            int32_t rnd = (int32_t)((((int64_t)x * r >> 16) * is) >> 16);
            v = (int32_t)(((int64_t)v * (65536 - x)) >> 16) + ((h >> 15) & 1u ? -rnd : rnd);
            break;
        }
        case 14: {
            int32_t c = dwv_exp2(65536 + x * 3), hw = c / 5 < 98304 ? 98304 : c / 5, d = ((int32_t)k << 16) - c;
            d = d < 0 ? -d : d;
            v = d < hw ? 32768 + dwv_sin((uint32_t)(((int64_t)d << 15) / hw) + 16384u) : 0;
            v += k == 1u ? 26214 : 0;
            break;
        }
        case 15: {
            int32_t ca = dwv_exp2(65536 + x * 4), cb = dwv_exp2(327680 - x * 4);
            int64_t kk = (int64_t)k << 16;
            v = (16384 + 3 * dwv_res(kk - ca, ca / 5) + 3 * dwv_res(kk - cb, cb / 5)) / (int32_t)k;
            break;
        }
        case 16: {
            int64_t r = ((int64_t)k << 32) / dwv_exp2((x * 5) >> 1), r2 = (r * r) >> 16, r4 = (r2 * r2) >> 16;
            v = (int32_t)(((int64_t)v * (((8192 + r4) * 65536) / (65536 + r4))) >> 16);
            break;
        }
        case 18: {
            int32_t g = 65536 + 4 * dwv_sin(((k * (uint32_t)x) >> 1) + 16384u);
            v = (int32_t)(((int64_t)v * g) / 196608);
            break;
        }
        case 19: {
            uint32_t w = 32768u - (((uint32_t)x * 26214u) >> 16), m, o;
            for (v = 0, o = 0; o < 3u; o++)
                if (!(k & ((1u << o) - 1u))) {
                    m = k >> o;
                    v += (int32_t)(((int64_t)(65536 - (int32_t)o * 16384) * ((32768 + dwv_sin((m * w) >> 1) * 2) / (int32_t)m)) >> 16);
                }
            break;
        }
        case 20:
        case 22: {
            const uint16_t (*fq)[3] = tb == 20u ? DWV_GRL : DWV_YEL;
            uint32_t y = tb == 22u;
            int64_t sum = (int64_t)DWV_FG[y][0] << 12, sc = y ? 501 : 1002;
            for (j = 0; j < 3u; j++) {
                int32_t f = fq[i4][j] + (int32_t)(((int64_t)(fq[i4 + 1u][j] - fq[i4][j]) * f4) >> 16);
                sum += ((int64_t)DWV_FG[y][j + 1u] * dwv_res(((int64_t)k << 16) - f * sc, (int64_t)DWV_FBW[y][j] * sc)) >> 4;
            }
            v = (int32_t)(sum / (int32_t)k);
            break;
        }
        case 21: {
            int64_t r = ((int64_t)k << 32) / dwv_exp2(32768 + x * 3), om = 65536 - ((r * r) >> 16);
            int64_t den = ((om * om) >> 16) + ((r / 3) * (r / 3) >> 16);
            v = (int32_t)((((int64_t)1 << 32) / (den ? den : 1)) / (int32_t)k);
            break;
        }
        case 24: {
            uint32_t s = DWV_STEPS[((uint32_t)x * (DWV_F - 1u) + 32768u) >> 16], r = k % s;
            v = r == 1u || r == s - 1u ? ((k + 1u) / s & 1u ? -v : v) : 0;
            break;
        }
        default: {
            uint32_t h = (k * 2654435761u) ^ (k * 2246822507u >> 13), r;
            int64_t is = ((int64_t)1 << 33) / (int64_t)dwv_isqrt((uint64_t)k << 32);
            int32_t g = 3277 + (int32_t)(((int64_t)x * 36045) >> 16), rnd;
            h *= 2246822507u;
            r = 19661u + (((h >> 16) * 45875u) >> 16);
            rnd = (int32_t)((((int64_t)g * r >> 16) * is) >> 16);
            v = k == 1u ? 65536 : k == 2u ? 13107 : k == 3u ? 6554 : (h >> 15) & 1u ? -rnd : rnd;
            break;
        }
        }
        a[k] = v;
    }
}

static int32_t dwv_q8(int32_t y, uint64_t g)
{
    uint64_t m = (uint64_t)(y < 0 ? -(int64_t)y : y) * g;
    int32_t q = (int32_t)((m + 0x80000000ull) >> 32);
    if (q > 127) q = 127;
    return y < 0 ? -q : q;
}

static void dwv_user_frame(uint32_t u, uint32_t f, int32_t *a)
{
    uint32_t k;
    for (k = 0; k <= DWV_H; k++)
        a[k] = 0;
    if (u < DWV_NU && (dwv_used >> u & 1u)) {
        for (k = 1; k <= DWV_H; k++)
            a[k] = dwv_wt_q16(dwv_utab[u].amp[f * DWV_H + k - 1u]);
    } else if (u >= DWV_NU && (u - DWV_NU) < dwv_xcount) {
        uint32_t x = u - DWV_NU;
        for (k = 1; k <= DWV_H; k++)
            a[k] = dwv_wt_q16(dwv_xtab[x].amp[f * DWV_H + k - 1u]);
    } else {
        a[1] = 65536;
    }
}

static uint8_t dwv_uver_of(uint32_t tb)
{
    if (tb < DWV_NTF) return 0u;
    if (tb < DWV_NTF + DWV_NU) return dwv_uver[tb - DWV_NTF];
    uint32_t x = tb - (DWV_NTF + DWV_NU);
    return x < dwv_xcount ? dwv_xver[x] : 0u;
}

static void dwv_frame_f32(uint32_t part, uint32_t tb, uint32_t f, const int32_t *a, uint64_t g_q32)
{
#if !defined(__PI32V2__)
    const float sc = ((float)g_q32 * (1.0f / 4294967296.0f)) * (32767.0f / 128.0f);
    uint32_t l, n, k;
    for (l = 0; l < DWV_F32_NL; l++) {
        uint32_t H = DWV_H >> l;
        uint32_t h_fade = (H >= 4u) ? ((H * 3u) >> 2) : H;
        float *dst = dwv_f32_tab[part][f][l];
        for (n = 0; n < DWV_F32_PTS; n++) {
            float acc = 0.0f;
            float base_t = (float)n * (1.0f / (float)DWV_F32_PTS);
            for (k = 1u; k <= H; k++) {
                int32_t ak = a[k];
                if (!ak) continue;
                float w = 1.0f;
                if (H >= 4u && k > h_fade) {
                    float u = (float)(k - h_fade) / (float)(H - h_fade + 1u);
                    w = 0.5f * (1.0f + fm_cosf(FM_PI * u));
                }
                acc += (float)ak * w * fm_sin_turns((float)k * base_t);
            }
            dst[n] = acc * sc;
        }
    }
#else
    (void)part; (void)tb; (void)f; (void)a; (void)g_q32;
#endif
}

static void dwv_frame(uint32_t tb, uint32_t f, int8_t *out
#if !defined(__PI32V2__)
                      , uint32_t part_idx
#endif
                      )
{
    int32_t *a = dwv_build_a, *oe = dwv_build_oe, big = 0;
    uint32_t l, k, n, at = 0, top = 0;
    uint64_t pk = 0, ss = 0, g;
    if (tb >= DWV_NTF)
        dwv_user_frame(tb - DWV_NTF, f, a);
    else
        dwv_recipe(tb, (int32_t)((f * 65536u) / (DWV_F - 1u)), a);
    for (k = 1; k <= DWV_H; k++)
        big = a[k] > big ? a[k] : -a[k] > big ? -a[k] : big;
    for (k = 1; k <= DWV_H; k++) {
        a[k] = big ? (int32_t)(((int64_t)a[k] * 1023 + (a[k] < 0 ? -big / 2 : big / 2)) / big) : 0;
        ss += (uint64_t)((int64_t)a[k] * a[k]);
        top = a[k] ? k : top;
    }
    for (l = 0; l < DWV_NL; l++) {
        uint32_t N = DWV_N[l], H = DWV_H >> l < top ? DWV_H >> l : top, q = N / 4u, m = 1024u / N;
        for (n = 0; n <= q; n++, at++) {
            int32_t o = 0, e = 0;
            uint32_t s = 2u * n * m, i;
            for (k = 1, i = n * m; k <= H; k += 2, i += s)
                o += a[k] * SINE[i & 1023u];
            for (k = 2, i = s; k <= H; k += 2, i += s)
                e += a[k] * SINE[i & 1023u];
            oe[2u * at] = o;
            oe[2u * at + 1u] = e;
            {
                uint64_t u = (uint64_t)(o < 0 ? -(int64_t)o : o) + (uint64_t)(e < 0 ? -(int64_t)e : e);
                if (u > pk) pk = u;
            }
        }
    }
    {
        uint64_t rms = dwv_isqrt(ss * 32767ull * 32767ull / 2u);
        g = rms ? ((uint64_t)DWV_RMS << 32) / (rms * 100u) : 0;
        if (pk && (uint64_t)127 << 32 < g * pk)
            g = ((uint64_t)127 << 32) / pk;
    }
#if !defined(__PI32V2__)
    if (part_idx < NPART)
        dwv_frame_f32(part_idx, tb, f, a, g);
#endif
    out[DWV_FUND] = (int8_t)dwv_q8((a[1] * 32767) >> 1, g);
    for (l = 0, at = 0; l < DWV_NL; l++) {
        uint32_t N = DWV_N[l], q = N / 4u;
        int8_t *s = out + DWV_LO[l];
        for (n = 0; n <= q; n++, at++) {
            int32_t o = oe[2u * at], e = oe[2u * at + 1u], u = dwv_q8(o + e, g), w = dwv_q8(o - e, g);
            s[n] = (int8_t)u;
            s[N / 2u - n] = (int8_t)w;
            s[N / 2u + n] = (int8_t)-w;
            s[N - n] = (int8_t)-u;
        }
    }
}

static void dwave_build_all(dwv_mem_t *w, uint32_t part_idx, uint32_t tb)
{
    uint32_t f;
    for (f = 0; f < DWV_F; f++)
        dwv_frame(tb, f, w->tab + f * DWV_FS
#if !defined(__PI32V2__)
                  , part_idx
#endif
                  );
    w->h.want = (uint8_t)(tb + 1u);
    w->h.have = (uint8_t)(tb + 1u);
    w->h.uver = dwv_uver_of(tb);
#if !defined(__PI32V2__)
    if (part_idx < NPART) {
        dwv_f32_have[part_idx] = (uint8_t)(tb + 1u);
        dwv_f32_uver[part_idx] = w->h.uver;
    }
#endif
}

static void dwave_block(track_t *t)
{
    uint32_t p = (uint32_t)(t - trk), tb;
    dwv_mem_t *w = (dwv_mem_t *)ENG_MEM(p);
    if (!w)
        return;
    tb = (uint32_t)clamp(t->p[P_E0], 0, (int32_t)DWV_NT - 1);
    if (w->h.have != (uint8_t)(tb + 1u) ||
        (tb >= DWV_NTF && w->h.uver != dwv_uver_of(tb))
#if !defined(__PI32V2__)
        || dwv_f32_have[p] != (uint8_t)(tb + 1u) ||
        (tb >= DWV_NTF && dwv_f32_uver[p] != dwv_uver_of(tb))
#endif
        )
        dwave_build_all(w, p, tb);
}

static void dwave_note_on(track_t *t, voice_t *v)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, vi = (uint32_t)(v - t->v) % NVOICE;
    dwv_mem_t *w = (dwv_mem_t *)ENG_MEM(ti);
    uint32_t k, tb = (uint32_t)clamp(t->p[P_E0], 0, (int32_t)DWV_NT - 1);
    if (w && (w->h.have != (uint8_t)(tb + 1u) || (tb >= DWV_NTF && w->h.uver != dwv_uver_of(tb))
#if !defined(__PI32V2__)
              || dwv_f32_have[ti] != (uint8_t)(tb + 1u) ||
              (tb >= DWV_NTF && dwv_f32_uver[ti] != dwv_uver_of(tb))
#endif
              ))
        dwave_build_all(w, ti, tb);
    for (k = 0; k < 8u; k++)
        v->s[k] = 0;
    v->s[0] = -1;
    v->s[1] = 32767;
    v->s[7] = t->p[P_E5] ? (int32_t)(DWV_DF << 16) : 0;
    v->ph[1] = v->ph[0] + 0x55555555u;
    v->ph[2] = 0;
    v->s[4] = (int32_t)v->ph[0];
    v->s[5] = (int32_t)v->ph[1];
    dwv_stn[ti][vi] = 0;
    dwv_ic1[ti][vi] = dwv_ic2[ti][vi] = 0;
    dsp_hiir_2x_init(&dwv_hiir_up[ti][vi]);
    dsp_hiir_2x_init(&dwv_hiir_dn[ti][vi]);
    fm_adaa2_init(&dwv_adaa[ti][vi]);
}

static void dwv_read(const int8_t *tab, uint32_t lo, uint32_t sh, const uint32_t *rp,
                     int32_t fp, int32_t dfp, int32_t *dst, uint32_t n)
{
    uint32_t i, mask = (1u << (32u - sh)) - 1u;
    for (i = 0; i < n; i++) {
        uint32_t ph = rp[i], wq = ((uint32_t)fp >> 4) & 0xFFFu;
        const int8_t *f0 = tab + ((uint32_t)fp >> 16) * DWV_FS + lo;
        const int8_t *f1 = f0 + DWV_FS;
        uint32_t k1 = (ph >> sh) & mask;
        uint32_t k0 = (k1 - 1u) & mask;
        uint32_t k2 = (k1 + 1u) & mask;
        uint32_t k3 = (k1 + 2u) & mask;
        int32_t fr15 = (int32_t)((ph >> (sh - 15u)) & 0x7FFFu);
        int32_t l = hermite4_q15(fr15, (int32_t)f0[k0] << 8, (int32_t)f0[k1] << 8,
                                 (int32_t)f0[k2] << 8, (int32_t)f0[k3] << 8);
        int32_t h = hermite4_q15(fr15, (int32_t)f1[k0] << 8, (int32_t)f1[k1] << 8,
                                 (int32_t)f1[k2] << 8, (int32_t)f1[k3] << 8);
        dst[i] = l + (((h - l) * (int32_t)wq) >> 12);
        fp += dfp;
    }
}

static void dwv_read_sine(const int8_t *tab, const uint32_t *rp, int32_t fp, int32_t dfp, int32_t *dst, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        const int8_t *a = tab + ((uint32_t)fp >> 16) * DWV_FS + DWV_FUND;
        int32_t f0 = a[0], fa = (f0 << 12) + (a[DWV_FS] - f0) * (int32_t)(((uint32_t)fp >> 4) & 0xFFFu);
        dst[i] = (sine_i(rp[i]) * (fa >> 6)) >> 12;
        fp += dfp;
    }
}

static void dwv_lvl(const int8_t *tab, uint32_t l, const uint32_t *rp, int32_t fp, int32_t dfp, int32_t *dst, uint32_t n)
{
    if (l < DWV_NL)
        dwv_read(tab, DWV_LO[l], DWV_SH[l], rp, fp, dfp, dst, n);
    else
        dwv_read_sine(tab, rp, fp, dfp, dst, n);
}

static void dwv_osc(const int8_t *tab, uint32_t l, int32_t lw, const uint32_t *rp,
                    int32_t fp, int32_t dfp, int32_t *dst, uint32_t n)
{
    dwv_lvl(tab, l, rp, fp, dfp, dst, n);
    if (lw) {
        int32_t tmp[CTL];
        uint32_t i;
        dwv_lvl(tab, l + 1u, rp, fp, dfp, tmp, n);
        for (i = 0; i < n; i++)
            dst[i] += ((tmp[i] - dst[i]) * lw) >> 12;
    }
}

typedef struct { uint32_t b, k1, k2, slope; } dwv_warp_t;

static void dwv_warp_set(dwv_warp_t *wp, int32_t bend)
{
    uint32_t s = (uint32_t)dwv_exp2(bend * 217706 / 127), b = (0x80000000u / s) << 4;
    wp->b = b;
    wp->k1 = 0x80000000u / b;
    wp->k2 = 0x80000000u / (1048576u - b);
    wp->slope = s;
}

static void dwv_warp(const dwv_warp_t *wp, uint32_t *rp, uint32_t n)
{
    uint32_t i, b = wp->b, k1 = wp->k1, k2 = wp->k2;
    for (i = 0; i < n; i++) {
        uint32_t p = rp[i] >> 12;
        rp[i] = p < b ? p * k1 : 0x80000000u + (p - b) * k2;
    }
}

static uint32_t dwv_phases(uint32_t *php, uint32_t *spp, uint32_t inc, uint32_t r16,
                           uint32_t *rp, uint8_t *ev, uint16_t *et, uint32_t n)
{
    uint32_t ph = *php, sp = *spp, i, ne = 0;
    if (r16 <= 65536u) {
        for (i = 0; i < n; i++) {
            rp[i] = ph;
            ph += inc;
        }
        *php = ph;
        *spp = ph;
        return 0;
    } else {
        uint64_t s64 = ((uint64_t)inc * r16) >> 16;
        uint32_t sinc = s64 > 0x7FFFFFFFu ? 0x7FFFFFFFu : (uint32_t)s64;
        for (i = 0; i < n; i++) {
            rp[i] = sp;
            ph += inc;
            sp += sinc;
            if (ph < inc) {
                sp = (uint32_t)(((uint64_t)ph * r16) >> 16);
                ev[ne] = (uint8_t)(i + 1u);
                et[ne++] = (uint16_t)(ph / ((inc >> 15) | 1u) > 32767u ? 32767u : ph / ((inc >> 15) | 1u));
            }
        }
    }
    *php = ph;
    *spp = sp;
    return ne;
}

static void dwv_blep(int32_t *s, uint32_t n, const uint8_t *ev, const uint16_t *et, uint32_t ne, int32_t end, int32_t *owe)
{
    uint32_t j;
    s[0] += *owe;
    *owe = 0;
    for (j = 0; j < ne; j++) {
        int32_t t = et[j], u = 32768 - t, d = -end, k = ev[j];
        s[k - 1] += (int32_t)(((int64_t)d * ((t * t) >> 15)) >> 16);
        if ((uint32_t)k < n)
            s[k] -= (int32_t)(((int64_t)d * ((u * u) >> 15)) >> 16);
        else
            *owe = -(int32_t)(((int64_t)d * ((u * u) >> 15)) >> 16);
    }
}

static uint32_t dwv_level(uint64_t ie, int32_t *lw)
{
    uint32_t l = 0;
    uint64_t hi, lo;
    while (l < DWV_NL && ie > (uint64_t)DWV_SAFE << l)
        l++;
    hi = (uint64_t)DWV_SAFE << l;
    lo = hi - (hi * 4799u >> 14);
    *lw = l < DWV_NL && ie > lo ? (int32_t)((uint32_t)(ie - lo) / ((uint32_t)(hi - lo) >> 12)) : 0;
    if (*lw > 4096) *lw = 4096;
    return l;
}

static void dwv_line(const dwv_mem_t *w, voice_t *v, uint32_t k, uint32_t inc, uint32_t r16,
                     const dwv_warp_t *wp, uint32_t l, int32_t lw, int32_t fp, int32_t dfp, int32_t *dst, uint32_t n)
{
    uint32_t rp[CTL], ne, sp = (uint32_t)v->s[4u + k];
    uint8_t ev[CTL];
    uint16_t et[CTL];
    ne = dwv_phases(&v->ph[k], &sp, inc, r16, rp, ev, et, n);
    v->s[4u + k] = (int32_t)sp;
    if (wp)
        dwv_warp(wp, rp, n);
    dwv_osc(w->tab, l, lw, rp, fp, dfp, dst, n);
    if (r16 > 65536u) {
        uint32_t pe = (r16 & 0xFFFFu) << 16;
        int32_t end_s = 0;
        if (ne) {
            if (wp) dwv_warp(wp, &pe, 1);
            dwv_lvl(w->tab, l, &pe, fp + dfp * (int32_t)ev[0], 0, &end_s, 1);
        }
        dwv_blep(dst, n, ev, et, ne, end_s, &v->s[2u + k]);
    } else {
        v->s[2u + k] = 0;
    }
}

static uint32_t dwv_speed(uint32_t inc, int32_t sync, int32_t bend, uint32_t *r16, dwv_warp_t *wp, int32_t *lw)
{
    uint64_t ie = inc;
    if (sync > 0) {
        *r16 = (uint32_t)dwv_exp2(sync * 3 * 65536 / 127);
        ie = (ie * *r16) >> 16;
    }
    if (bend > 0) {
        dwv_warp_set(wp, bend);
        ie = (ie * wp->slope) >> 16;
    }
    return dwv_level(ie, lw);
}

static void dwave_steps_shape(track_t *t, voice_t *v, vmod_t *m)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, vi = (uint32_t)(v - t->v) % NVOICE;
    int32_t n1 = clamp(t->p[P_E4], 1, 18), base = t->p[P_E1] << 8, tgt, u, k, d;
    tgt = clamp(base + (m->shape - (64 << 8)), 0, 127 << 8);
    u = tgt * n1;
    k = dwv_stk[ti][vi];
    d = u - k * (127 << 8);
    if (dwv_stn[ti][vi] != (uint8_t)n1 || 4 * (d < 0 ? -d : d) > 3 * (127 << 8)) {
        k = (u + (127 << 7)) / (127 << 8);
        dwv_stk[ti][vi] = (uint8_t)k;
        dwv_stn[ti][vi] = (uint8_t)n1;
    }
    m->shape = (64 << 8) + k * (127 << 8) / n1 - base;
}

#if !defined(__PI32V2__)
static void dwv_read_f32_lvl(uint32_t part, uint32_t l, const uint32_t *rp,
                             int32_t fp, int32_t dfp, float *dst, uint32_t n)
{
    uint32_t i;
    const uint32_t mask = DWV_F32_PTS - 1u;
    for (i = 0; i < n; i++) {
        uint32_t ph = rp[i];
        uint32_t fi = (uint32_t)fp >> 16;
        float wf = (float)((uint32_t)fp & 0xFFFFu) * (1.0f / 65536.0f);
        if (fi >= DWV_F - 1u) { fi = DWV_F - 2u; wf = 1.0f; }
        const float *f0 = dwv_f32_tab[part][fi][l];
        const float *f1 = dwv_f32_tab[part][fi + 1u][l];
        uint32_t k1 = (ph >> 24) & mask;
        uint32_t k0 = (k1 - 1u) & mask;
        uint32_t k2 = (k1 + 1u) & mask;
        uint32_t k3 = (k1 + 2u) & mask;
        float mu = (float)(ph & 0xFFFFFFu) * (1.0f / 16777216.0f);
        float v0 = fm_hermite4(mu, f0[k0], f0[k1], f0[k2], f0[k3]);
        float v1 = fm_hermite4(mu, f1[k0], f1[k1], f1[k2], f1[k3]);
        dst[i] = v0 + (v1 - v0) * wf;
        fp += dfp;
    }
}

static uint32_t dwv_level_f32(uint64_t ie, float *lw)
{
    float fn = (float)ie * (1.0f / 4294967296.0f);
    uint32_t l = 0u;
    while (l + 1u < DWV_F32_NL) {
        float f_max = 0.42f / (float)(DWV_H >> l);
        if (fn <= f_max) {
            float f_lo = 0.75f * f_max;
            *lw = (fn > f_lo) ? (fn - f_lo) / (f_max - f_lo) : 0.0f;
            if (*lw > 1.0f) *lw = 1.0f;
            return l;
        }
        l++;
    }
    *lw = 0.0f;
    return DWV_F32_NL - 1u;
}

static void dwv_osc_f32(uint32_t part, uint32_t l, float lw, const uint32_t *rp,
                        int32_t fp, int32_t dfp, float *dst, uint32_t n)
{
    dwv_read_f32_lvl(part, l, rp, fp, dfp, dst, n);
    if (lw > 0.001f && l + 1u < DWV_F32_NL) {
        float tmp[CTL];
        uint32_t i;
        dwv_read_f32_lvl(part, l + 1u, rp, fp, dfp, tmp, n);
        for (i = 0; i < n; i++)
            dst[i] += (tmp[i] - dst[i]) * lw;
    }
}

static void dwv_line_f32(uint32_t part, voice_t *v, uint32_t k, uint32_t inc, uint32_t r16,
                         const dwv_warp_t *wp, uint32_t l, float lw, int32_t fp, int32_t dfp,
                         int32_t *dst, uint32_t n)
{
    uint32_t rp[CTL], ne, sp = (uint32_t)v->s[4u + k], i;
    uint8_t ev[CTL];
    uint16_t et[CTL];
    float fdst[CTL];
    ne = dwv_phases(&v->ph[k], &sp, inc, r16, rp, ev, et, n);
    v->s[4u + k] = (int32_t)sp;
    if (wp)
        dwv_warp(wp, rp, n);
    dwv_osc_f32(part, l, lw, rp, fp, dfp, fdst, n);
    for (i = 0; i < n; i++)
        dst[i] = (int32_t)(fdst[i] * 32768.0f);
    if (r16 > 65536u) {
        uint32_t pe = (r16 & 0xFFFFu) << 16;
        int32_t end_s = 0;
        if (ne) {
            float es = 0.0f;
            if (wp) dwv_warp(wp, &pe, 1);
            dwv_read_f32_lvl(part, l, &pe, fp + dfp * (int32_t)ev[0], 0, &es, 1);
            end_s = (int32_t)(es * 32768.0f);
        }
        dwv_blep(dst, n, ev, et, ne, end_s, &v->s[2u + k]);
    } else {
        v->s[2u + k] = 0;
    }
}
#endif

#ifdef UNLEASHED_UL_WT_CACHE_H
static void dwv_line_cache(int cache_slot, voice_t *v, uint32_t k, uint32_t inc, uint32_t r16,
                           const dwv_warp_t *wp, int32_t fp, int32_t dfp, int32_t *dst, uint32_t n)
{
    uint32_t rp[CTL], ne, sp = (uint32_t)v->s[4u + k], i;
    uint8_t ev[CTL];
    uint16_t et[CTL];
    uint64_t ie = ((uint64_t)inc * r16) >> 16;
    if (wp) ie = (ie * wp->slope) >> 16;
    float dph = (float)ie * (1.0f / 4294967296.0f);
    ne = dwv_phases(&v->ph[k], &sp, inc, r16, rp, ev, et, n);
    v->s[4u + k] = (int32_t)sp;
    if (wp)
        dwv_warp(wp, rp, n);
    for (i = 0; i < n; i++) {
        float f01 = (float)fp * (1.0f / (float)DWV_FPMAX);
        float p01 = (float)rp[i] * (1.0f / 4294967296.0f);
        float s = ul_wt_sample(cache_slot, f01, p01, dph);
        dst[i] = (int32_t)(s * 24576.0f);
        fp += dfp;
    }
    if (r16 > 65536u) {
        uint32_t pe = (r16 & 0xFFFFu) << 16;
        int32_t end_s = 0;
        if (ne) {
            if (wp) dwv_warp(wp, &pe, 1);
            float f01 = (float)(fp + dfp * (int32_t)ev[0]) * (1.0f / (float)DWV_FPMAX);
            float es = ul_wt_sample(cache_slot, f01, (float)pe * (1.0f / 4294967296.0f), dph);
            end_s = (int32_t)(es * 24576.0f);
        }
        dwv_blep(dst, n, ev, et, ne, end_s, &v->s[2u + k]);
    } else {
        v->s[2u + k] = 0;
    }
}
#endif

static void dwave_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, vi = (uint32_t)(v - t->v) % NVOICE;
    const dwv_mem_t *w = (const dwv_mem_t *)ENG_MEM(ti);
    vmod_t lm = *m;
    int32_t pq, fp1, fp0, dfp, lw, dtn = p[P_E5], bend = p[P_E2], sync = p[P_E3];
    int32_t d0 = (int32_t)((uint32_t)v->s[7] >> 16 & 15u), d1;
    uint32_t i, l, inc = lm.inc, r16 = 65536u;
    int32_t s1[CTL], s2[CTL];
    dwv_warp_t wp;
    tsvf_t fc;
    int32_t ic1 = dwv_ic1[ti][vi], ic2 = dwv_ic2[ti][vi];
    int32_t cut_q8 = (clamp(p[P_E6], 0, 127) << 8) + lm.cutoff;
    int32_t res_k = 8192 - clamp(p[P_E7], 0, 127) * 7400 / 127;

    if (n > CTL) n = CTL;
#ifdef UNLEASHED_UL_WT_CACHE_H
    int cslot = (dwv_cache_slot_p1[ti] > 0u) ? ((int)dwv_cache_slot_p1[ti] - 1) : -1;
    if (cslot >= 0 && ul_wt_cache[cslot].valid) {
        /* Streaming cache active for this track */
    } else {
        cslot = -1;
        if (!w || !w->h.have)
            return;
    }
#else
    if (!w || !w->h.have)
        return;
#endif
    if (p[P_E4] > 0)
        dwave_steps_shape(t, v, &lm);

    pq = clamp((p[P_E1] << 8) + (lm.shape - (64 << 8)), 0, 127 << 8);
    fp1 = (pq * DWV_FPQ) >> 10;
    if (fp1 > DWV_FPMAX) fp1 = DWV_FPMAX;
    fp0 = v->s[0] < 0 ? fp1 : v->s[0];
    dfp = (fp1 - fp0) / (int32_t)CTL;
    v->s[0] = fp0 + dfp * (int32_t)n;

    l = dwv_speed(inc, sync, bend, &r16, &wp, &lw);
#ifdef UNLEASHED_UL_WT_CACHE_H
    if (cslot >= 0) {
        dwv_line_cache(cslot, v, 0, inc, r16, bend > 0 ? &wp : 0, fp0, dfp, s1, n);
        d1 = dtn ? (d0 < (int32_t)DWV_DF ? d0 + 1 : (int32_t)DWV_DF) : (d0 ? d0 - 1 : 0);
        v->s[7] = d1 << 16;
        if (dtn || d0) {
            dwv_line_cache(cslot, v, 1, cents_inc(lm.pitch16, dtn, lm.fine), r16, bend > 0 ? &wp : 0, fp0, dfp, s2, n);
            for (i = 0; i < n; i++)
                s1[i] = (s1[i] + s2[i]) >> 1;
        } else {
            v->ph[1] += inc * n;
            v->s[5] = (int32_t)v->ph[1];
        }
    } else
#endif
#if !defined(__PI32V2__)
    if (dwv_f32_have[ti]) {
        uint64_t ie_f32 = ((uint64_t)inc * r16) >> 16;
        if (bend > 0) ie_f32 = (ie_f32 * wp.slope) >> 16;
        float lw_f = 0.0f;
        uint32_t l_f = dwv_level_f32(ie_f32, &lw_f);
        dwv_line_f32(ti, v, 0, inc, r16, bend > 0 ? &wp : 0, l_f, lw_f, fp0, dfp, s1, n);
        d1 = dtn ? (d0 < (int32_t)DWV_DF ? d0 + 1 : (int32_t)DWV_DF) : (d0 ? d0 - 1 : 0);
        v->s[7] = d1 << 16;
        if (dtn || d0) {
            uint32_t inc2 = cents_inc(lm.pitch16, dtn, lm.fine);
            uint64_t ie2 = ((uint64_t)inc2 * r16) >> 16;
            if (bend > 0) ie2 = (ie2 * wp.slope) >> 16;
            float lw2 = 0.0f;
            uint32_t l2 = dwv_level_f32(ie2, &lw2);
            dwv_line_f32(ti, v, 1, inc2, r16, bend > 0 ? &wp : 0, l2, lw2, fp0, dfp, s2, n);
            for (i = 0; i < n; i++)
                s1[i] = (s1[i] + s2[i]) >> 1;
        } else {
            v->ph[1] += inc * n;
            v->s[5] = (int32_t)v->ph[1];
        }
    } else
#endif
    {
        dwv_line(w, v, 0, inc, r16, bend > 0 ? &wp : 0, l, lw, fp0, dfp, s1, n);
        d1 = dtn ? (d0 < (int32_t)DWV_DF ? d0 + 1 : (int32_t)DWV_DF) : (d0 ? d0 - 1 : 0);
        v->s[7] = d1 << 16;
        if (dtn || d0) {
            dwv_line(w, v, 1, cents_inc(lm.pitch16, dtn, lm.fine), r16, bend > 0 ? &wp : 0, l, lw, fp0, dfp, s2, n);
            for (i = 0; i < n; i++)
                s1[i] = (s1[i] + s2[i]) >> 1;
        } else {
            v->ph[1] += inc * n;
            v->s[5] = (int32_t)v->ph[1];
        }
    }
    if (bend > 0 || sync > 0 || v->s[6]) {
        int32_t dc = v->s[6];
        for (i = 0; i < n; i++) {
            dc += ((s1[i] << 8) - dc) >> 10;
            s1[i] -= dc >> 8;
        }
        v->s[6] = !bend && !sync && dc > -1024 && dc < 1024 ? 0 : dc;
    }
    tsvf_coef_k(&fc, clamp(cut_q8, 0, 127 << 8), res_k);
    {
        dsp_hiir_2x_t *hup = &dwv_hiir_up[ti][vi];
        dsp_hiir_2x_t *hdn = &dwv_hiir_dn[ti][vi];
        fm_adaa2_t *adaa = &dwv_adaa[ti][vi];
        for (i = 0; i < n; i++) {
            int32_t smp = voice_amp(s1[i], &lm, i);
            int32_t v3 = smp - ic2;
            int32_t v1 = (int32_t)(((int64_t)fc.a1 * ic1 + (int64_t)fc.a2 * v3) >> 14);
            int32_t v2 = ic2 + (int32_t)(((int64_t)fc.a2 * ic1 + (int64_t)fc.a3 * v3) >> 14);
            ic1 = clamp(v1 + v1 - ic1, -131072, 131072);
            ic2 = clamp(v2 + v2 - ic2, -131072, 131072);
            float u0, u1;
            dsp_hiir_2x_up(hup, (float)v2 * (0.5f / 32768.0f), &u0, &u1);
            u0 = fm_tanh_adaa2(u0, adaa);
            u1 = fm_tanh_adaa2(u1, adaa);
            float yd = dsp_hiir_2x_down(hdn, u0, u1);
            out[i] += clamp((int32_t)(yd * 65536.0f), -65535, 65535);
        }
    }
    dwv_ic1[ti][vi] = ic1;
    dwv_ic2[ti][vi] = ic2;
}

static const preset_t DWAVE_PRESETS[] = {
    /* TABLE, POS, BEND, SYNC, STEPS, DTN, CUT, RES | {A D S R}, fenv, mono, FX */
    {"INIT",      { 0,   0,  0,  0,  0,  0, 127,  0}, {  0,  64, 127,  24},   0, 0, FX(0,  0,  0,  0), PAT(0)},
    {"GROWL BS",  {20,  40, 24,  0,  0,  8,  92, 48}, {  0,  70,  96,  24},  36, 1, FX(18, 0, 10, 12), PAT(1)},
    {"REESE SWP", {18,  52,  0,  0,  0, 14,  84, 34}, {  5,  88, 100,  44},  28, 1, FX(12, 24, 15, 22), PAT(1)},
    {"HOOVR RVR", {19,  48, 18,  0,  0, 18, 106, 30}, {  4,  90, 110,  52},  22, 0, FX(8, 38, 22, 36), PAT(0)},
    {"VOWEL PAD", { 5,  54, 12,  0,  0,  9,  98, 22}, { 48,  96, 104,  76},  16, 0, FX(0, 42, 26, 62), PAT(5)},
    {"GLASS BEL", {11,  68,  0,  0,  0,  4, 118, 18}, {  0,  78,  18,  68},  24, 0, FX(0, 22, 34, 54), PAT(7)},
    {"WOBBL SUB", {21,  36, 16,  0,  0,  0,  78, 56}, {  0,  66,  92,  26},  42, 1, FX(20, 0, 12, 14), PAT(1)},
    {"METAL PLT", {23,  44, 22, 28,  0,  6, 112, 26}, {  0,  72,  22,  58},  30, 0, FX(6, 16, 28, 48), PAT(7)},
    {"AIR FLUTE", {25,  64,  0,  0,  0,  5, 114, 12}, { 28,  92, 102,  64},  14, 0, FX(0, 32, 22, 58), PAT(5)},
    {"CHIME TUBE",{12,  58,  0,  0,  0,  3, 120, 16}, {  0,  82,  10,  74},  18, 0, FX(0, 20, 32, 60), PAT(7)},
    {"BRASS SWL", { 6,  38,  0,  0,  0, 10,  86, 28}, { 26,  90, 104,  48},  38, 0, FX(0, 28, 18, 42), PAT(5)},
    {"SAWSQ STR", { 0,  28, 14,  0,  0, 11, 100, 22}, { 36,  94, 106,  66},  20, 0, FX(0, 44, 22, 54), PAT(5)},
    {"PWM CHOR",  { 1,  46,  0,  0,  0,  7, 104, 18}, { 22,  90, 104,  58},  18, 0, FX(0, 46, 20, 48), PAT(5)},
    {"DUAL PEAK", {15,  50, 26, 20,  0,  9, 108, 44}, { 10,  86,  90,  46},  32, 0, FX(8, 26, 26, 44), PAT(0)},
    {"YELL FORM", {22,  62, 18,  0,  0,  8, 108, 36}, {  4,  84,  98,  40},  34, 0, FX(10, 20, 22, 34), PAT(4)},
    {"STEP DIGI", {24,  72, 12, 36,  8,  4, 116, 24}, {  0,  76,  72,  42},  28, 0, FX(4, 18, 30, 36), PAT(6)},
    {"UL PHAS8W", {10,  48, 24, 18,  0, 18, 106, 32}, { 24,  90, 116,  68},  20, 0, FX(0, 28, 32, 62), PAT(5)},
    {"UL DUAL WT",{12,  64, 36, 24,  0, 22, 112, 28}, {  4,  82, 104,  52},  26, 0, FX(0, 24, 28, 54), PAT(3)},
    {"SX ROTWT",  {14,  52, 22, 16,  0, 16, 114, 34}, { 18,  88, 114,  64},  22, 0, FX(0, 24, 28, 56), PAT(5)},
};

static const engine_t ENG_DWAVE = {
    .name = "DWAVE",
    .page_title = {"TABLE", "OSC / FLT"},
    .edit = {
        {"TABLE", F_ENUM,   0, DWV_NT - 1, 0, N_DWV_TABLE, 0},
        {"POS",   F_PCT,    0, 127,  0, 0, 0},
        {"BEND",  F_PCT,    0, 127,  0, 0, 0},
        {"SYNC",  F_PCT,    0, 127,  0, 0, 0},
        {"STEPS", F_ENUM,   0,  18,  0, N_DWV_STEPS, 0},
        {"DTN",   F_INT,    0, 127,  0, 0, "ct"},
        {"CUT",   F_CUTOFF, 0, 127, 127, 0, 0},
        {"RES",   F_PCT,    0, 127,  0, 0, 0},
    },
    .presets = DWAVE_PRESETS,
    .npresets = NELEM(DWAVE_PRESETS),
    .note_on = dwave_note_on,
    .render = dwave_render,
    .block = dwave_block,
    .knob = {P_E1, P_E6, P_E7, P_E2},
    .keep = 0xF3,
    .mem = sizeof(dwv_hdr_t),
};

#endif /* UNLEASHED_ENG_DWAVE_C */
