/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Extra stereo reverb models ported from Optimist:
 *   3 PLATE  - Dattorro 1997 figure-of-eight modulated stereo plate
 *   4 FDN8   - Jot / Costello 8-line Householder modulated stereo FDN (32 KiB ring)
 *   5 VTINY  - Airwindows VerbTiny 4x4 Householder early-digital reverb (Chris Johnson, MIT) */
#ifndef UNLEASHED_REV_UL_H
#define UNLEASHED_REV_UL_H

#define FELUCCA_FX_REVERB 1
#define FELUCCA_REV_PLATE 1
#define FELUCCA_REV_FDN8 1
#define FELUCCA_REV_AIRWIN 1
#define FELUCCA_REV_POOL 1
#define FXM_NEED 0
#define FXZ_REV_N 1u
#define REV_LINE_OWN 1u
#ifdef __PI32V2__
#define REV_SECTION __attribute__((section(".pool")))
#else
#define REV_SECTION
#endif

#include "rev_math.c"
#include "reverb_alt.c"
#include "reverb_airwin.c"
#include "qg/rev_qg.c"
#include "mi/fx_mi.c"

static struct {
    int32_t xp, mp, sp, hp, he;   /* half-rate decimation/upsampling + ~110 Hz input lowcut */
} rvu;

static void rev_ul_clear(void)
{
    memset(rev_line, 0, sizeof rev_line);
    rv_cells_clear();
    rva_clear();
    rev_qg_clear();
    rev_mi_clear();
    rv.size = -1;
    rv.damp = -1;
    rvu.xp = rvu.mp = rvu.sp = rvu.hp = rvu.he = 0;
}

/* Run extra stereo reverb rt (3 PLATE, 4 FDN8, 5 VTINY, 6 SHIMR, 7 RESO, 8 CLOUD,
 * 9..12 Clouds 4-mode, 13..16 Beads 4-media).
 * Adds mono mid (L+R)/2 to wet[0..n-1] and writes stereo side (L-R)/2 to side[0..n-1]. */
static __attribute__((noinline)) void rev_ul_run(int32_t rt, const int32_t *rev_in, int32_t *wet, int32_t *side, uint32_t n)
{
    uint32_t i, nh = n >> 1;
    int32_t wr = 0, xp = rvu.xp, mp = rvu.mp, sp = rvu.sp, hp = rvu.hp, he = rvu.he;
    int32_t sz = song.g[G_RSIZE], dp = song.g[G_RDAMP];

    if (rt >= 9) {
        rev_mi_run(rt, rev_in, wet, side, n);
        return;
    }
    if (rt >= 6) {
        rev_qg_run(rt, rev_in, wet, side, n);
        return;
    }

    if (rv.size != sz || rv.damp != dp) {
        if (rt == 3)
            rvp_params();
        else if (rt == 4)
            rvf_params();
        else
            rva_params();
    }
    if (rt == 3)
        rvp_lfo();
    else if (rt == 4)
        rvf_lfo();

    for (i = 0; i < nh; i++) {
        int32_t x = (xp + 2 * rev_in[2u * i] + rev_in[2u * i + 1u]) >> 2;
        int32_t e, d, l, r = 0, m, s;
        xp = rev_in[2u * i + 1u];
        /* ~110 Hz lowcut on input so long tails stay clean */
        e = x - hp + he;
        d = e >> 5;
        he = e - (d << 5);
        hp += d;
        x -= hp;
        if (rt == 3)
            l = rvp_step(x, &r, &wr);
        else if (rt == 4)
            l = rvf_step(x, &r, &wr);
        else
            l = rva_step(x, &r, &wr);
        m = (l + r) >> 1;
        s = (l - r) >> 1;
        wet[2u * i] += (mp + m) >> 1;
        wet[2u * i + 1u] += m;
        side[2u * i] = (sp + s) >> 1;
        side[2u * i + 1u] = s;
        mp = m;
        sp = s;
    }
    if (n & 1u) {
        wet[n - 1u] += mp;
        side[n - 1u] = sp;
    }
    rvu.xp = xp;
    rvu.mp = mp;
    rvu.sp = sp;
    rvu.hp = hp;
    rvu.he = he;
    (void)wr;
}

#endif /* UNLEASHED_REV_UL_H */
