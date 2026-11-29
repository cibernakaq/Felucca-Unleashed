/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic (Caravel)
 * Ported to Felucca Unleashed (FX > INSERT 2 Knob 4: FILT + ED_CRV cmd 99).
 *
 * Bipolar per-track DJ 12 dB/oct filter (-64..+63):
 *   negative = Low-Pass (sweeps from open down to ~150 Hz)
 *   0        = OFF (bit-identical bypass after anti-click ramp)
 *   positive = High-Pass (sweeps from ~30 Hz up to ~7 kHz) */
#ifndef UNLEASHED_CARAVEL_TRACK_FILT_H
#define UNLEASHED_CARAVEL_TRACK_FILT_H

#define CRV_TF_IN 524287
#define CRV_TF_ROWS 63
#define CRV_TF_STEP 256

static const uint16_t CRV_TF_G[64] = {
    217, 239, 264, 292, 322, 355, 392, 432,
    477, 526, 581, 640, 706, 779, 859, 947,
    1044, 1151, 1269, 1398, 1540, 1696, 1868, 2056,
    2263, 2489, 2738, 3010, 3307, 3633, 3989, 4376,
    4799, 5260, 5760, 6304, 6893, 7531, 8220, 8964,
    9764, 10624, 11546, 12532, 13585, 14706, 15896, 17157,
    18491, 19897, 21377, 22931, 24560, 26266, 28050, 29915,
    31867, 33911, 36058, 38324, 40731, 43309, 46106, 49191,
};

typedef struct {
    int32_t z[4];
    int32_t cut;
    int32_t w;
    uint32_t g;
    uint8_t mode; /* 0=none, 1=LP, 2=HP */
} crv_tfilt_t;

static int8_t crv_filt[NTRK];       /* -64..+63 per track (0 = OFF) */
static crv_tfilt_t crv_tf[NTRK];

static inline int32_t crv_tf_pole(int32_t x, int32_t *z, uint32_t g)
{
    int32_t d = mulq16(x - *z, g), y = *z + d;
    *z = y + d;
    return y;
}

static inline int32_t crv_tf_sample(int32_t x, int32_t *z, uint32_t g, uint32_t hp)
{
    int32_t u = clamp(x, -CRV_TF_IN, CRV_TF_IN) << 8, y = crv_tf_pole(u, z, g);
    if (hp) {
        u -= y;
        y = u - crv_tf_pole(u, z + 1, g);
    } else {
        y = crv_tf_pole(y, z + 1, g);
    }
    return (y + 128) >> 8;
}

static void crv_tf_rest(uint32_t ti)
{
    if (ti < NTRK)
        memset(&crv_tf[ti], 0, sizeof(crv_tfilt_t));
}

static __attribute__((noinline))
void crv_track_filter(track_t *t, int32_t *b, int32_t *d, uint32_t n)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, j, hp;
    crv_tfilt_t *s = &crv_tf[ti];
    int32_t v = clamp((int32_t)crv_filt[ti], -64, 63);
    int32_t want = v < 0 ? 1 : v > 0 ? 2 : 0, tgt, tw, i, f;

    if (!s->mode) {
        if (!want)
            return;
        memset(s, 0, sizeof *s);
        s->mode = (uint8_t)want;
        s->cut = want == 1 ? PF_TOP : 0;
        if (want == 1) {
            s->z[0] = s->z[1] = clamp(b[0], -CRV_TF_IN, CRV_TF_IN) << 8;
            if (d)
                s->z[2] = s->z[3] = clamp(d[0], -CRV_TF_IN, CRV_TF_IN) << 8;
        } else {
            s->z[0] = clamp(b[0], -CRV_TF_IN, CRV_TF_IN) << 8;
            if (d)
                s->z[2] = clamp(d[0], -CRV_TF_IN, CRV_TF_IN) << 8;
        }
    }
    hp = s->mode == 2u;
    if (want == s->mode) {
        tgt = hp ? v * (PF_TOP - PF_LOW) / 63 : PF_TOP + v * ((PF_TOP - PF_LOW) / 64);
        tw = 32768;
    } else {
        tgt = hp ? 0 : PF_TOP;
        tw = s->cut == tgt ? 0 : 32768;
    }
    s->cut += clamp(tgt - s->cut, -CRV_TF_STEP, CRV_TF_STEP);
    i = s->cut >> 8;
    f = s->cut & 255;
    s->g = (uint32_t)((int32_t)CRV_TF_G[i] +
                      (((int32_t)CRV_TF_G[i < CRV_TF_ROWS ? i + 1 : CRV_TF_ROWS] - (int32_t)CRV_TF_G[i]) * f >> 8));
    if (s->w == 32768 && tw == 32768) {
        for (j = 0; j < n; j++) {
            b[j] = crv_tf_sample(b[j], s->z, s->g, hp);
            if (d)
                d[j] = crv_tf_sample(d[j], s->z + 2, s->g, hp);
        }
    } else {
        for (j = 0; j < n; j++) {
            int32_t x = b[j];
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            b[j] = pf_mix(x, crv_tf_sample(x, s->z, s->g, hp), s->w);
            if (d) {
                x = d[j];
                d[j] = pf_mix(x, crv_tf_sample(x, s->z + 2, s->g, hp), s->w);
            }
        }
    }
    if (!s->w && !tw)
        memset(s, 0, sizeof *s);
}

#endif /* UNLEASHED_CARAVEL_TRACK_FILT_H */
