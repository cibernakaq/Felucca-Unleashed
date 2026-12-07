/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Tracked Unleashed fixed-point PolyBLAMP, 4-point Cubic Hermite, and
 * 1st-order ADAA softclipping helpers (keeps upstream firmware/engines submodule clean).
 */
#ifndef UNLEASHED_UL_DSP_COMPAT_H
#define UNLEASHED_UL_DSP_COMPAT_H

#include <stdint.h>

/* C1 PolyBLAMP residual (Q15 * 1/6) for a unit slope corner at distance dist < d*32768 */
static inline int32_t ul_blamp_res(uint32_t dist, uint32_t d)
{
    int32_t c = 32768 - (int32_t)(dist / d);
    if (c <= 0)
        return 0;
    c = (((c * c) >> 15) * c) >> 15;
    return (c * 5461) >> 15;
}

static inline int32_t ul_osc_tri_blamp(uint32_t ph, uint32_t inc)
{
    int32_t s = (int32_t)(ph >> 15); /* 0..131071 */
    int32_t y = s < 65536 ? s - 32768 : 98303 - s;
    uint32_t d = inc >> 15;
    if (d && inc < 0x80000000u) {
        int32_t D = (int32_t)(inc >> 14);
        uint32_t ph2 = ph ^ 0x80000000u;
        if (ph < inc)
            y += (D * ul_blamp_res(ph, d)) >> 15;
        else if (0u - ph < inc)
            y += (D * ul_blamp_res(0u - ph, d)) >> 15;
        if (ph2 < inc)
            y -= (D * ul_blamp_res(ph2, d)) >> 15;
        else if (0u - ph2 < inc)
            y -= (D * ul_blamp_res(0u - ph2, d)) >> 15;
    }
    return y;
}

/* 4-point Catmull-Rom Cubic Hermite interpolation (f in Q15: 0..32768) */
static inline int32_t hermite4_q15(int32_t f, int32_t y0, int32_t y1, int32_t y2, int32_t y3)
{
    int32_t c1 = (y2 - y0) >> 1;
    int32_t c2 = y0 - ((5 * y1) >> 1) + 2 * y2 - (y3 >> 1);
    int32_t c3 = ((y3 - y0) >> 1) + ((3 * (y1 - y2)) >> 1);
    int32_t r = (int32_t)((((int64_t)c3 * f >> 15) + c2) * f >> 15) + c1;
    return y1 + (int32_t)(((int64_t)r * f) >> 15);
}

/* Fixed-point 1st-order ADAA softclipper (C1 cubic knee on |x|<1.5, unit small-signal gain) */
typedef struct {
    int32_t x1;
    int64_t F1;
} adaa1_q15_t;

static inline int32_t softclip_adaa1(int32_t x, adaa1_q15_t *st)
{
    int32_t ax = x < 0 ? -x : x;
    int64_t Fx;
    int32_t dx = x - st->x1;
    int32_t y;
    if (ax < 49152) {
        int64_t x2 = (int64_t)x * x;
        int64_t x2_15 = x2 >> 15;
        Fx = (x2 >> 1) - (x2_15 * x2_15) / 27;
    } else {
        Fx = ((int64_t)(ax - 18432)) << 15;
    }
    if (dx > -16 && dx < 16) {
        int32_t m = (x + st->x1) >> 1;
        int32_t am = m < 0 ? -m : m;
        if (am >= 49152) {
            y = m < 0 ? -32767 : 32767;
        } else {
            int64_t m2_15 = ((int64_t)m * m) >> 15;
            int32_t m3 = (int32_t)((m2_15 * m) >> 15);
            y = m - ((m3 * 4) / 27);
        }
    } else {
        y = (int32_t)((Fx - st->F1) / dx);
    }
    st->x1 = x;
    st->F1 = Fx;
    return clamp(y, -32767, 32767);
}

#endif /* UNLEASHED_UL_DSP_COMPAT_H */
