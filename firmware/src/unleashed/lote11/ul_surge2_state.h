/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Engine #53 SURGE XT v2 (Batch 2A, v2.50) Dual-Scene State & Patch Model:
 *   - 12 Surge XT oscillator modes (SG2_CLAS .. SG2_AUDIOIN)
 *   - Dual Scene architecture (Single, Dual, KeySplit, ChSplit)
 *   - 3 oscillators/scene + Noise + Cross-FM / Ring + Dual ZDF Filters + ADAA2 Shaper
 *   - Per-track/scene/osc wavetable bindings into shared ul_wt_cache[] */
#ifndef UNLEASHED_UL_SURGE2_STATE_H
#define UNLEASHED_UL_SURGE2_STATE_H 1

#include "ul_wt_cache.h"

enum {
    SG2_CLAS    = 0,
    SG2_MODRN   = 1,
    SG2_WTBL    = 2,
    SG2_WINDW   = 3,
    SG2_SINE    = 4,
    SG2_FM2     = 5,
    SG2_FM3     = 6,
    SG2_STRING  = 7,
    SG2_TWIST   = 8,
    SG2_ALIAS   = 9,
    SG2_SHNOISE = 10,
    SG2_AUDIOIN = 11,
    SG2_OSC_N   = 12
};

/* Compatibility aliases for ul_surge_pack.h and built-in SURGE_PRESETS */
#define SG_CLAS   SG2_CLAS
#define SG_MODRN  SG2_MODRN
#define SG_WTBL   SG2_WTBL
#define SG_WINDW  SG2_WINDW
#define SG_FM3    SG2_FM3
#define SG_ALIAS  SG2_ALIAS
#define SG_MODE_N SG2_OSC_N

enum {
    SG2_SC_SINGLE   = 0,
    SG2_SC_DUAL     = 1,
    SG2_SC_KEYSPLIT = 2,
    SG2_SC_CHSPLIT  = 3
};

enum {
    SG2_FM_OFF   = 0,
    SG2_FM_2TO1  = 1,
    SG2_FM_3TO2  = 2,
    SG2_FM_RING  = 3
};

enum {
    SG2_FCFG_SER1 = 0,
    SG2_FCFG_SER2 = 1,
    SG2_FCFG_SER3 = 2,
    SG2_FCFG_DUAL = 3,
    SG2_FCFG_STER = 4,
    SG2_FCFG_RING = 5,
    SG2_FCFG_WIDE = 6,
    SG2_FCFG_PARW = 7
};

enum {
    SG2_FLT_LP12   = 0,
    SG2_FLT_LP24   = 1,
    SG2_FLT_LADDER = 2,
    SG2_FLT_OBXD   = 3,
    SG2_FLT_K35    = 4,
    SG2_FLT_DIODE  = 5,
    SG2_FLT_HP     = 6,
    SG2_FLT_BP     = 7,
    SG2_FLT_NOTCH  = 8,
    SG2_FLT_COMB   = 9,
    SG2_FLT_WARP   = 10,
    SG2_FLT_N      = 11
};

enum {
    SG2_WS_OFF   = 0,
    SG2_WS_TANH  = 1,
    SG2_WS_ASYM  = 2,
    SG2_WS_FOLD  = 3,
    SG2_WS_SINE  = 4,
    SG2_WS_FUZZ  = 5,
    SG2_WS_N     = 6
};

typedef struct {
    uint8_t type;       /* 0..11 (SG2_*) */
    uint8_t active;     /* 0 or 1 */
    uint8_t unison_v;   /* 1..8 */
    uint8_t unison_det; /* 0..127 */
    uint8_t level;      /* 0..127 */
    int8_t  pitch;      /* -48..48 semitones */
    int8_t  fine;       /* -50..50 cents */
    int8_t  shape;      /* -64..63 (or 0..127 mapped) */
    int8_t  p1;         /* osc-specific parameter 1 */
    int8_t  p2;         /* osc-specific parameter 2 */
    int8_t  p3;         /* osc-specific parameter 3 */
} ul_sx2_osc_t;

typedef struct {
    ul_sx2_osc_t osc[3];
    uint8_t osc_fm_mode; /* 0..3: Off, 2->1, 3->2, Ring1*2 */
    uint8_t fm_depth;    /* 0..127 */
    uint8_t noise_lvl;   /* 0..127 */
    uint8_t noise_col;   /* 0..127 (0=dark, 64=white, 127=bright) */
    uint8_t flt_cfg;     /* 0..7: Serial1..3, Dual, Stereo, Ring, Wide, ParW */
    uint8_t flt1_type;   /* SG2_FLT_* */
    uint8_t flt1_cut;    /* 0..127 */
    uint8_t flt1_res;    /* 0..127 */
    int8_t  flt1_env;    /* -64..63 (or 0..127 signed) */
    uint8_t flt2_type;   /* SG2_FLT_* */
    uint8_t flt2_cut;    /* 0..127 */
    uint8_t flt2_res;    /* 0..127 */
    int8_t  flt2_env;    /* -64..63 */
    int8_t  flt_bal;     /* -64..63 (Parallel/Stereo Filter1<->Filter2 balance) */
    uint8_t ws_type;     /* SG2_WS_* */
    uint8_t ws_drive;    /* 0..127 */
    uint8_t aeg[4];      /* A D S R (0..127) */
    uint8_t feg[4];      /* A D S R (0..127) */
    int8_t  pitch_semi;  /* -48..48 */
    uint8_t drift;       /* 0..127 analog pitch/filter drift */
} ul_sx2_scene_t;

typedef struct {
    uint8_t version;     /* 2 */
    uint8_t scene_mode;  /* 0=Single, 1=Dual, 2=KeySplit, 3=ChSplit */
    uint8_t split_key;   /* 0..127 (default 60) */
    uint8_t scene_mix;   /* 0..127 (0=A, 64=50/50, 127=B) */
    ul_sx2_scene_t scene[2];
} ul_sx2_cfg_t;

typedef struct {
    uint32_t wt_hash;
    char     wt_name[24];
    int16_t  cache_slot; /* -1 when unbound/unresolved */
    uint8_t  rsv[2];
} ul_sx2_wt_bind_t;

static ul_sx2_cfg_t     ul_sx2_cfg[NTRK] __attribute__((section(".pool")));
static uint8_t          ul_sx2_active[NTRK] __attribute__((section(".pool")));
static ul_sx2_wt_bind_t ul_sx2_wt_bind[NTRK][2][3] __attribute__((section(".pool")));
static uint8_t          ul_sx2_base_e4[NTRK] __attribute__((section(".pool")));
static uint8_t          ul_sx2_base_e1[NTRK] __attribute__((section(".pool")));
static uint8_t          ul_sx2_base_init[NTRK] __attribute__((section(".pool")));

static inline uint8_t sg2_map_legacy_mode(int32_t legacy_m)
{
    static const uint8_t MAP[6] = {
        SG2_CLAS, SG2_MODRN, SG2_WINDW, SG2_ALIAS, SG2_FM3, SG2_WTBL
    };
    if (legacy_m >= 0 && legacy_m < 6)
        return MAP[legacy_m];
    if (legacy_m >= 0 && legacy_m < (int32_t)SG2_OSC_N)
        return (uint8_t)legacy_m;
    return SG2_CLAS;
}

static inline void ul_sx2_init_scene(ul_sx2_scene_t *sc)
{
    uint32_t o;
    memset(sc, 0, sizeof *sc);
    for (o = 0u; o < 3u; o++) {
        sc->osc[o].type = SG2_CLAS;
        sc->osc[o].active = (o == 0u) ? 1u : 0u;
        sc->osc[o].unison_v = 1u;
        sc->osc[o].unison_det = 16u;
        sc->osc[o].level = (o == 0u) ? 110u : 0u;
    }
    sc->noise_col = 64u;
    sc->flt_cfg = SG2_FCFG_SER1;
    sc->flt1_type = SG2_FLT_LP24;
    sc->flt1_cut = 108u;
    sc->flt1_res = 16u;
    sc->flt2_type = SG2_FLT_LP12;
    sc->flt2_cut = 120u;
    sc->flt2_res = 0u;
    sc->aeg[0] = 0u; sc->aeg[1] = 64u; sc->aeg[2] = 127u; sc->aeg[3] = 40u;
    sc->feg[0] = 0u; sc->feg[1] = 64u; sc->feg[2] = 64u;  sc->feg[3] = 40u;
}

static inline void ul_sx2_reset(uint32_t ti)
{
    uint32_t s, o;
    if (ti >= NTRK) return;
    ul_sx2_cfg_t *c = &ul_sx2_cfg[ti];
    memset(c, 0, sizeof *c);
    c->version = 2u;
    c->scene_mode = SG2_SC_SINGLE;
    c->split_key = 60u;
    c->scene_mix = 64u;
    ul_sx2_init_scene(&c->scene[0]);
    ul_sx2_init_scene(&c->scene[1]);
    ul_sx2_active[ti] = 0u;
    ul_sx2_base_init[ti] = 0u;
    ul_sx2_base_e4[ti] = 108u;
    ul_sx2_base_e1[ti] = 36u;
    for (s = 0u; s < 2u; s++) {
        for (o = 0u; o < 3u; o++) {
            ul_sx2_wt_bind[ti][s][o].wt_hash = 0u;
            ul_sx2_wt_bind[ti][s][o].wt_name[0] = '\0';
            ul_sx2_wt_bind[ti][s][o].cache_slot = -1;
        }
    }
}

static inline void ul_sx2_bind_wt(uint32_t ti, uint32_t scene, uint32_t osc, int cache_slot)
{
    if (ti >= NTRK || scene >= 2u || osc >= 3u) return;
    ul_sx2_wt_bind_t *wb = &ul_sx2_wt_bind[ti][scene][osc];
    if (cache_slot >= 0 && (uint32_t)cache_slot < UL_WT_CACHE_SLOTS && ul_wt_cache[cache_slot].valid) {
        wb->wt_hash = ul_wt_cache[cache_slot].hash;
        ul_wt_copy_name(wb->wt_name, ul_wt_cache[cache_slot].name);
        wb->cache_slot = (int16_t)cache_slot;
    } else {
        wb->wt_hash = 0u;
        wb->wt_name[0] = '\0';
        wb->cache_slot = -1;
    }
}

static inline void ul_sx2_sanitize_cfg(ul_sx2_cfg_t *c)
{
    uint32_t s, o;
    c->version = 2u;
    if (c->scene_mode > SG2_SC_CHSPLIT) c->scene_mode = SG2_SC_SINGLE;
    if (c->split_key > 127u) c->split_key = 60u;
    if (c->scene_mix > 127u) c->scene_mix = 127u;
    for (s = 0u; s < 2u; s++) {
        ul_sx2_scene_t *sc = &c->scene[s];
        for (o = 0u; o < 3u; o++) {
            ul_sx2_osc_t *os = &sc->osc[o];
            if (os->type >= SG2_OSC_N) os->type = SG2_CLAS;
            os->active = os->active ? 1u : 0u;
            if (os->unison_v < 1u) os->unison_v = 1u;
            if (os->unison_v > 8u) os->unison_v = 8u;
            if (os->unison_det > 127u) os->unison_det = 127u;
            if (os->level > 127u) os->level = 127u;
            if (os->pitch < -48) os->pitch = -48;
            if (os->pitch > 48)  os->pitch = 48;
            if (os->fine < -50)  os->fine = -50;
            if (os->fine > 50)   os->fine = 50;
        }
        if (sc->osc_fm_mode > SG2_FM_RING) sc->osc_fm_mode = SG2_FM_OFF;
        if (sc->fm_depth > 127u)  sc->fm_depth = 127u;
        if (sc->noise_lvl > 127u) sc->noise_lvl = 127u;
        if (sc->noise_col > 127u) sc->noise_col = 127u;
        if (sc->flt_cfg > SG2_FCFG_PARW) sc->flt_cfg = SG2_FCFG_SER1;
        if (sc->flt1_type >= SG2_FLT_N) sc->flt1_type = SG2_FLT_LP24;
        if (sc->flt1_cut > 127u)  sc->flt1_cut = 127u;
        if (sc->flt1_res > 127u)  sc->flt1_res = 127u;
        if (sc->flt2_type >= SG2_FLT_N) sc->flt2_type = SG2_FLT_LP12;
        if (sc->flt2_cut > 127u)  sc->flt2_cut = 127u;
        if (sc->flt2_res > 127u)  sc->flt2_res = 127u;
        if (sc->ws_type >= SG2_WS_N) sc->ws_type = SG2_WS_OFF;
        if (sc->ws_drive > 127u)  sc->ws_drive = 127u;
        if (sc->pitch_semi < -48) sc->pitch_semi = -48;
        if (sc->pitch_semi > 48)  sc->pitch_semi = 48;
        if (sc->drift > 127u)     sc->drift = 127u;
    }
}

static inline int ul_sx2_apply_blob(uint32_t ti, const uint8_t *b, uint32_t len)
{
    const uint8_t *payload = 0;
    uint32_t rem = 0u;
    if (ti >= NTRK || !b) return 0;

    if (len >= 4u + sizeof(ul_sx2_cfg_t) &&
        ((b[0] == 'S' && b[1] == 'X' && b[2] == '2' && b[3] == 'P') ||
         (b[0] == 'U' && b[1] == 'L' && b[2] == 'P' && b[3] == '2')) &&
        b[4] == 2u) {
        payload = b + 4u;
        rem = len - 4u;
    } else if (len >= sizeof(ul_sx2_cfg_t) && b[0] == 2u) {
        payload = b;
        rem = len;
    } else {
        return 0;
    }

    ul_sx2_reset(ti);
    memcpy(&ul_sx2_cfg[ti], payload, sizeof(ul_sx2_cfg_t));
    ul_sx2_sanitize_cfg(&ul_sx2_cfg[ti]);

    /* Optional trailing 6 x (uint32_t wt_hash + char wt_name[24]) bindings */
    if (rem >= sizeof(ul_sx2_cfg_t) + 6u * 28u) {
        const uint8_t *wp = payload + sizeof(ul_sx2_cfg_t);
        uint32_t s, o;
        for (s = 0u; s < 2u; s++) {
            for (o = 0u; o < 3u; o++) {
                uint32_t h = ul_wt_rd32(wp);
                char nm[24];
                memcpy(nm, wp + 4u, 24u);
                nm[23] = '\0';
                ul_sx2_wt_bind[ti][s][o].wt_hash = h;
                ul_wt_copy_name(ul_sx2_wt_bind[ti][s][o].wt_name, nm);
                ul_sx2_wt_bind[ti][s][o].cache_slot = (int16_t)ul_wt_cache_find(h, nm);
                wp += 28u;
            }
        }
    }

    ul_sx2_active[ti] = 1u;
    return 1;
}

#ifndef UL_SX2_HOOKS_DEFINED
#define UL_SX2_HOOKS_DEFINED 1
static inline int ul_wt_resolve_and_bind(uint32_t ti, uint8_t scene, uint8_t osc,
                                         uint32_t wt_hash, const char *wt_name)
{
    if (ti >= NTRK || scene >= 2u || osc >= 3u) return 0;
    if (!wt_hash && (!wt_name || !wt_name[0])) return 0;
    int slot = ul_wt_cache_find(wt_hash, wt_name);
    if (slot >= 0) {
        ul_sx2_bind_wt(ti, scene, osc, slot);
#ifdef UNLEASHED_ENG_DWAVE_C
        if ((trk[ti].eng_req % NENGINES) == ENGI_DWAVE)
            dwv_bind_cache(ti, slot);
#endif
        return 1;
    }
    /* Store pending hash/name binding for on-demand streaming or dwv_xtab fallback */
    ul_sx2_wt_bind[ti][scene][osc].wt_hash = wt_hash ? wt_hash : ul_wt_name_hash(wt_name);
    ul_wt_copy_name(ul_sx2_wt_bind[ti][scene][osc].wt_name, wt_name ? wt_name : "");
    ul_sx2_wt_bind[ti][scene][osc].cache_slot = -1;
#ifdef UNLEASHED_ENG_DWAVE_C
    if ((trk[ti].eng_req % NENGINES) == ENGI_DWAVE) {
        uint32_t i, h = wt_hash ? wt_hash : dwv_name_hash(wt_name);
        for (i = 0u; i < dwv_xcount; i++) {
            if ((wt_hash && dwv_xhash[i] == wt_hash) ||
                (wt_name && wt_name[0] && dwv_name_hash(dwv_xtab[i].name) == h)) {
                trk[ti].p[P_E0] = (int16_t)(DWV_NTF + DWV_NU + i);
                return 1;
            }
        }
    }
#endif
    return 0;
}
#endif /* UL_SX2_HOOKS_DEFINED */

#endif /* UNLEASHED_UL_SURGE2_STATE_H */
