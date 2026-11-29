/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Clipper), Optimist contributors */
/* WAVE: band-limited wavetable synthesis (Clipper 1.1 via Optimist, ported to Felucca Unleashed).
 * EDIT 1 (WAVE): TABL, POS, DTN, SUB   EDIT 2 (FLT): CUT, RES, DRV, KTR */
#include "felucca_wavetables.h"

#define WT_LEVELS 7u
#define WT_PTS (1024u + 512u + 256u + 128u + 64u + 32u + 16u)
static const uint16_t WT_OFF[WT_LEVELS] = {0, 1024, 1536, 1792, 1920, 1984, 2016};
typedef struct {
    volatile int16_t have;
    int16_t building;
    uint8_t next;
} wt_st_t;
static int16_t wt_mip[WT_NF][WT_PTS] __attribute__((section(".pool")));
static wt_st_t wt_st = {-1, -1, 0};
#define wt_have wt_st.have
#define wt_building wt_st.building
#define wt_next wt_st.next
static int32_t wt_fr[1024] __attribute__((section(".pool")));
static int32_t wt_fi[1024] __attribute__((section(".pool")));
#define WT_NALL WT_NFACTORY

static const int16_t (*wt_spec(uint32_t table, uint32_t f))[2] { return WT_SPEC[table % WT_NFACTORY][f]; }
static const int32_t WT_QSIN[257] = {
    0, 6588356, 13176464, 19764076, 26350943, 32936819, 39521455, 46104602,
    52686014, 59265442, 65842639, 72417357, 78989349, 85558366, 92124163, 98686491,
    105245103, 111799753, 118350194, 124896179, 131437462, 137973796, 144504935, 151030634,
    157550647, 164064728, 170572633, 177074115, 183568930, 190056834, 196537583, 203010932,
    209476638, 215934457, 222384147, 228825464, 235258165, 241682010, 248096755, 254502159,
    260897982, 267283981, 273659918, 280025552, 286380643, 292724951, 299058239, 305380268,
    311690799, 317989595, 324276419, 330551034, 336813204, 343062693, 349299266, 355522689,
    361732726, 367929144, 374111709, 380280190, 386434353, 392573967, 398698801, 404808624,
    410903207, 416982319, 423045732, 429093217, 435124548, 441139496, 447137835, 453119340,
    459083786, 465030947, 470960600, 476872522, 482766489, 488642281, 494499676, 500338453,
    506158392, 511959275, 517740883, 523502998, 529245404, 534967884, 540670223, 546352205,
    552013618, 557654248, 563273883, 568872310, 574449320, 580004702, 585538248, 591049748,
    596538995, 602005783, 607449906, 612871159, 618269338, 623644239, 628995660, 634323400,
    639627258, 644907034, 650162530, 655393548, 660599890, 665781362, 670937767, 676068911,
    681174602, 686254647, 691308855, 696337036, 701339000, 706314559, 711263525, 716185713,
    721080937, 725949013, 730789757, 735602987, 740388522, 745146182, 749875788, 754577161,
    759250125, 763894504, 768510122, 773096806, 777654384, 782182683, 786681534, 791150767,
    795590213, 799999706, 804379079, 808728167, 813046808, 817334838, 821592095, 825818421,
    830013654, 834177638, 838310216, 842411232, 846480531, 850517961, 854523370, 858496606,
    862437520, 866345964, 870221790, 874064853, 877875009, 881652112, 885396022, 889106597,
    892783698, 896427186, 900036924, 903612776, 907154608, 910662286, 914135678, 917574653,
    920979082, 924348837, 927683790, 930983817, 934248793, 937478595, 940673101, 943832191,
    946955747, 950043650, 953095785, 956112036, 959092290, 962036435, 964944360, 967815955,
    970651112, 973449725, 976211688, 978936898, 981625251, 984276646, 986890984, 989468165,
    992008094, 994510675, 996975812, 999403415, 1001793390, 1004145648, 1006460100, 1008736660,
    1010975242, 1013175761, 1015338134, 1017462281, 1019548121, 1021595575, 1023604567, 1025575020,
    1027506862, 1029400018, 1031254418, 1033069992, 1034846671, 1036584389, 1038283080, 1039942680,
    1041563127, 1043144360, 1044686319, 1046188946, 1047652185, 1049075980, 1050460278, 1051805027,
    1053110176, 1054375676, 1055601479, 1056787540, 1057933813, 1059040255, 1060106826, 1061133483,
    1062120190, 1063066909, 1063973603, 1064840240, 1065666786, 1066453210, 1067199483, 1067905576,
    1068571464, 1069197120, 1069782521, 1070327646, 1070832474, 1071296985, 1071721163, 1072104991,
    1072448455, 1072751542, 1073014240, 1073236540, 1073418433, 1073559913, 1073660973, 1073721611,
    1073741824,
};

static int32_t wt_sin30(uint32_t i)
{
    i &= 1023u;
    return i < 256u ? WT_QSIN[i] : i < 512u ? WT_QSIN[512u - i] : i < 768u ? -WT_QSIN[i - 512u] : -WT_QSIN[1024u - i];
}

static void wt_ifft(uint32_t N)
{
    uint32_t i, j, k, len, bits = 0;
    while ((1u << bits) < N)
        bits++;
    for (i = 0; i < N; i++) {
        uint32_t r = 0, x = i;
        for (k = 0; k < bits; k++, x >>= 1)
            r = (r << 1) | (x & 1u);
        if (r > i) {
            int32_t t = wt_fr[i];
            wt_fr[i] = wt_fr[r], wt_fr[r] = t;
            t = wt_fi[i];
            wt_fi[i] = wt_fi[r], wt_fi[r] = t;
        }
    }
    for (len = 2; len <= N; len <<= 1) {
        uint32_t half = len >> 1, step = 1024u / len;
        for (i = 0; i < N; i += len)
            for (j = 0; j < half; j++) {
                int32_t wc = wt_sin30(j * step + 256u), ws = wt_sin30(j * step);
                int32_t *ar = &wt_fr[i + j], *ai = &wt_fi[i + j], *br = &wt_fr[i + j + half], *bi = &wt_fi[i + j + half];
                int32_t tr = (int32_t)(((int64_t)*br * wc - (int64_t)*bi * ws + (1 << 29)) >> 30);
                int32_t ti = (int32_t)(((int64_t)*br * ws + (int64_t)*bi * wc + (1 << 29)) >> 30);
                *br = *ar - tr, *bi = *ai - ti;
                *ar += tr, *ai += ti;
            }
    }
}

static void wt_build_frame(uint32_t table, uint32_t f)
{
    const int16_t (*sp)[2] = wt_spec(table, f);
    uint32_t l;
    for (l = 0; l < WT_LEVELS; l++) {
        uint32_t n, h, N = 1024u >> l, H = 128u >> l, h0 = (H * 3u) / 5u;
        int16_t *d = &wt_mip[f][WT_OFF[l]];
        if (!sp) {
            for (n = 0; n < N; n++)
                d[n] = 0;
            continue;
        }
        for (n = 0; n < N; n++)
            wt_fr[n] = wt_fi[n] = 0;
        for (h = 0; h < H; h++) {
            int32_t tap = h + 1u <= h0 ? 32767 : (32767 + SINE[(256u + (h + 1u - h0) * 512u / (H + 1u - h0)) & 1023u]) >> 1;
            int32_t a = (int32_t)(((int64_t)sp[h][0] * tap) >> 8), b = (int32_t)(((int64_t)sp[h][1] * tap) >> 8);
            wt_fr[h + 1u] = a, wt_fi[h + 1u] = -b;
            wt_fr[N - h - 1u] = a, wt_fi[N - h - 1u] = b;
        }
        wt_ifft(N);
        for (n = 0; n < N; n++)
            d[n] = (int16_t)clamp((wt_fr[n] + 128) >> 8, -32767, 32767);
    }
}

static int32_t wt_wanted(void)
{
    uint32_t k;
    for (k = 0; k < NTRK; k++)
        if (trk[k].engine == ENGI_WAVE)
            return (int32_t)((uint32_t)trk[k].p[P_E0] % WT_NALL);
    return -1;
}

static void wt_service(void)
{
    int32_t want = wt_wanted();
    uint32_t k;
    if (want < 0)
        return;
    if (want != wt_have && want != wt_building) {
        wt_have = -1;
        wt_building = (int16_t)want;
        wt_next = 0;
    }
    for (k = 0; k < 4u && wt_building >= 0; k++) {
        wt_build_frame((uint32_t)wt_building, wt_next);
        if (++wt_next >= WT_NF) {
            wt_have = wt_building;
            wt_building = -1;
        }
    }
}

static void wave_block(track_t *t)
{
    (void)t;
    wt_service();
}

static void wave_note_on(track_t *t, voice_t *v)
{
    (void)t;
    if (!v->env && !v->env_out) {
        v->ph[0] = 0;
        v->ph[1] = 0x55555555u;
        v->ph[2] = 0;
        v->s[0] = v->s[1] = 0;
        v->s[7] = -1;
    }
}

AINL uint32_t wt_level(uint32_t inc)
{
    uint32_t r = inc ? 1932735283u / inc : 1000u, l = 0;
    while (l < WT_LEVELS - 1u && (128u >> l) > r)
        l++;
    return l;
}

static void wave_osc(int32_t *acc, uint32_t n, uint32_t *php, uint32_t inc, const int32_t *pos, int32_t g)
{
    uint32_t l = wt_level(inc), N = 1024u >> l, sh = 22u + l, i, ph = *php;
    uint32_t off = WT_OFF[l], mask = N - 1u;
    for (i = 0; i < n; i++, ph += inc) {
        int32_t pq = pos[i], fi = pq >> 8, fr = pq & 255;
        uint32_t k = ph >> sh;
        int32_t t = (int32_t)((ph >> (sh - 15u)) & 0x7FFFu);
        const int16_t *a = &wt_mip[fi][off], *b = &wt_mip[fi < (int32_t)WT_NF - 1 ? fi + 1 : fi][off];
        uint32_t k0 = (k - 1u) & mask, k2 = (k + 1u) & mask, k3 = (k + 2u) & mask;
        int32_t x0 = a[k0] + (((b[k0] - a[k0]) * fr) >> 8), x1 = a[k] + (((b[k] - a[k]) * fr) >> 8);
        int32_t x2 = a[k2] + (((b[k2] - a[k2]) * fr) >> 8), x3 = a[k3] + (((b[k3] - a[k3]) * fr) >> 8);
        int32_t c1 = (x2 - x0) >> 1, c2 = x0 - ((5 * x1) >> 1) + 2 * x2 - (x3 >> 1), c3 = ((x3 - x0) >> 1) + ((3 * (x1 - x2)) >> 1);
        int32_t y = (int32_t)(((((int64_t)c3 * t >> 15) + c2) * t >> 15) + c1);
        y = x1 + (int32_t)(((int64_t)y * t) >> 15);
        acc[i] += mulq15(y, g);
    }
    *php = ph;
}

static void wave_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t acc[CTL], pos[CTL];
    uint32_t want = (uint32_t)(wt_wanted() < 0 ? 0 : wt_wanted()), i, inc1 = m->inc, inc2;
    int32_t det = p[P_E2], sub = p[P_E3] * 258, drive = 32768 + p[P_E6] * 768, dw = p[P_E6] * 258, drv = p[P_E6];
    int32_t cut = (p[P_E4] << 8) + m->cutoff + (p[P_E7] * (v->pitch16 - 60 * 16) >> 4);
    int32_t p1 = clamp((p[P_E1] << 8) + m->shape - (64 << 8), 0, 127 << 8) * (int32_t)(WT_NF - 1u) / 127;
    int32_t p0 = v->s[7] < 0 || v->s[7] > (int32_t)((WT_NF - 1u) << 8) ? p1 : v->s[7];
    int32_t sv[2] = {v->s[0], v->s[1]};
    tsvf_t flt;
    if (n > CTL)
        return;
    if (wt_have != (int32_t)want) {
        v->ph[0] += inc1 * n;
        v->ph[1] += inc1 * n;
        v->ph[2] += (inc1 >> 1) * n;
        return;
    }
    inc2 = inc1 + (uint32_t)(((uint64_t)inc1 * (uint32_t)(det * 38)) >> 16);
    for (i = 0; i < n; i++) {
        acc[i] = 0;
        pos[i] = p0 + (((p1 - p0) * (int32_t)i) >> CTL_LOG2);
    }
    wave_osc(acc, n, &v->ph[0], inc1, pos, det ? 16384 : 32767);
    if (det)
        wave_osc(acc, n, &v->ph[1], inc2, pos, 16384);
    else
        v->ph[1] += inc1 * n;
    if (sub) {
        uint32_t ph = v->ph[2], si = inc1 >> 1;
        for (i = 0; i < n; i++, ph += si)
            acc[i] += mulq15(osc_sine(ph), sub) >> 1;
        v->ph[2] = ph;
    } else {
        v->ph[2] += (inc1 >> 1) * n;
    }
    tsvf_coef(&flt, cut, p[P_E5]);
    for (i = 0; i < n; i++) {
        int32_t s = acc[i];
        if (drv)
            s += mulq15(softclip(((s >> 2) * (drive >> 2)) >> 11) - s, dw);
        {
            int32_t y = tsvf_lp(&flt, s >> 1, &sv[0], &sv[1]);
            int32_t a = y < 0 ? -y : y;
            if (a > 16000) {
                a = 16000 + (softclip((a - 16000) * 2) >> 1);
                y = y < 0 ? -a : a;
            }
            s = y << 1;
        }
        out[i] += VOICE_OUT(s, amp_at(m, i), 1);
    }
    v->s[0] = sv[0];
    v->s[1] = sv[1];
    v->s[7] = p1;
}

static const preset_t WAVE_PRESETS[] = {
    /* {TABL, POS, DTN, SUB, CUT, RES, DRV, KTR}, {A D S R}, fenv, mono */
    {"WT BASIC",    {0, 40,  0,  0, 110, 10,  0, 64}, { 0,  80, 110, 40},  0, 0, FX( 0, 10, 10, 20), PAT(4)},
    {"WT SWEEP",    {6, 10,  8, 40, 122, 20,  0, 64}, {10,  90, 110, 70}, 10, 0, FX( 0, 30, 20, 40), PAT(5)},
    {"PPG PAD",     {6, 30, 10, 30, 118, 10,  0, 40}, {80, 100, 115, 95},  0, 0, FX( 0, 40, 20, 60), PAT(5)},
    {"VOCAL WT",    {2,  0,  6,  0, 110, 10,  0, 64}, {20,  90, 115, 60},  0, 0, FX( 0, 30, 20, 45), PAT(5)},
    {"SYNC BASS",   {4, 20,  0, 60,  80, 30, 30, 64}, { 0,  70,  80, 30}, 20, 1, FX(10,  0,  0,  6), PAT(2)},
    {"FM GROWL",    {5, 30,  0, 40,  85, 40, 40, 64}, { 0,  70,  90, 30},  0, 1, FX(20,  0,  0,  4), PAT(1)},
    {"DIGI BELL",   {7, 60,  0,  0, 120,  0,  0, 64}, { 0, 100,   0, 90},  0, 0, FX( 0, 20, 30, 50), PAT(7)},
    {"RESO SWP",    {3,  0,  7,  0, 110, 10,  0, 64}, { 0,  90, 100, 60},  0, 0, FX( 0, 20, 30, 40), PAT(4)},
    {"PWM STR",     {1, 30,  9,  0,  90, 10,  0, 40}, {60, 100, 120, 90},  0, 0, FX( 0, 60,  0, 55), PAT(5)},
    {"WT BASS",     {0, 60,  0, 80,  60, 30, 20, 64}, { 0,  70,  80, 20}, 20, 1, FX( 0,  0,  0,  5), PAT(2)},
    {"VOCAL PAD",   {2, 40, 10, 20, 100, 10,  0, 40}, {80, 100, 115, 95},  0, 0, FX( 0, 40, 20, 60), PAT(5)},
    {"DIGI PAD",    {6, 20, 12,  0, 100, 10,  0, 40}, {70, 100, 115, 95},  0, 0, FX( 0, 40, 20, 60), PAT(5)},
    {"SYNC SCREAM", {4, 10,  0,  0, 110, 40, 40, 64}, { 2,  70, 110, 40},  0, 1, FX(10, 10, 26, 24), PAT(4)},
#ifdef STALLION_BANK_WAVE
    STALLION_BANK_WAVE
#endif
};

static const engine_t ENG_WAVE = {
    .name = "WAVE",
    .page_title = {"WAVE", "FLT"},
    .edit = {
        PN("TABL", F_ENUM,   0, WT_NALL - 1,  0, WT_NAMES),
        PU("POS",  F_PCT,    0, 127,          0, 0),
        PU("DTN",  F_INT,    0,  50,          0, "ct"),
        PU("SUB",  F_PCT,    0, 127,          0, 0),
        PU("CUT",  F_CUTOFF, 0, 127,        110, 0),
        PU("RES",  F_PCT,    0, 127,         10, 0),
        PU("DRV",  F_PCT,    0, 127,          0, 0),
        PU("KTR",  F_PCT,    0, 127,         64, 0),
    },
    .presets = WAVE_PRESETS,
    .npresets = NELEM(WAVE_PRESETS),
    .knob = {P_E1, P_E4, P_E5, P_E0},
    .keep = 0x03,
    .note_on = wave_note_on,
    .render = wave_render,
    .block = wave_block,
};
