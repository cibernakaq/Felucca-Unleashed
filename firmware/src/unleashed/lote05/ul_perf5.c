/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 05 (v0.22) DSP Engine:
 *   - XYZ Touch Matrix block slewing
 *   - Mutable Instruments Warps 20-Band Vocoder Inter-Track & ain1 Sidechain */
#ifndef UNLEASHED_UL_PERF5_C
#define UNLEASHED_UL_PERF5_C

#include "../mi/mi_fx.h"

static void ul_xyz_block_tick(uint32_t ti)
{
    ti %= NTRK;
    const ul_xyz_trk_t *xc = &ul_xyz_cfg[ti];
    int32_t tx = clamp(((int32_t)xc->x_off * 32767) / 63, -32767, 32767);
    int32_t ty = clamp(((int32_t)xc->y_off * 32767) / 63, -32767, 32767);
    int32_t tz = clamp(((int32_t)xc->z * 32767) / 127, 0, 32767);

    if (xc->hold && ul_xyz_latched[ti]) return;
    ul_xyz_latched[ti] = xc->hold ? 1u : 0u;

    if (!xc->slew || xc->hold) {
        ul_xyz_cur[ti][0] = tx;
        ul_xyz_cur[ti][1] = ty;
        ul_xyz_cur[ti][2] = tz;
    } else {
        int32_t k = clamp(16384 / (1 + (int32_t)xc->slew / 2), 256, 16384);
        ul_xyz_cur[ti][0] += ((tx - ul_xyz_cur[ti][0]) * k) >> 15;
        ul_xyz_cur[ti][1] += ((ty - ul_xyz_cur[ti][1]) * k) >> 15;
        ul_xyz_cur[ti][2] += ((tz - ul_xyz_cur[ti][2]) * k) >> 15;
    }
}

static void ul_ain_consume_block(uint32_t n)
{
    uint32_t i, avail = ul_ain_w - ul_ain_r;
    if (avail > UL_AIN_LEN) {
        ul_ain_r = ul_ain_w - n;
        avail = n;
    }
    for (i = 0u; i < n; i++) {
        if (ul_ain_r != ul_ain_w) {
            /* Scale s16 audio-in cleanly into Felucca pre-level track range */
            ul_voc_ext_buf[i] = (int32_t)ul_ain_ring[ul_ain_r & (UL_AIN_LEN - 1u)] << 1;
            ul_ain_r++;
        } else {
            ul_voc_ext_buf[i] = 0;
        }
    }
}

static void ul_vocoder_track_process(uint32_t ti, int32_t *b, int32_t *d, uint32_t n)
{
    ti %= NTRK;
    const ul_voc_trk_t *vc = &ul_voc_cfg[ti];
    int32_t wet_buf[CTL], side_buf[CTL];
    const int32_t *mod_ptr;
    int32_t mod_scaled[CTL], car_scaled[CTL];
    uint32_t i;
    int32_t pk = 0;

    if (vc->src == VOC_OFF || !vc->mix || !n) return;

    if (vc->src == VOC_EXT) {
        mod_ptr = ul_voc_ext_buf;
    } else {
        uint32_t mti = (uint32_t)(vc->src - 1u) % NTRK;
        mod_ptr = ul_voc_trk_buf[mti];
    }

    int32_t mg = 64 + (int32_t)vc->mod_gain; /* 14..114 */
    for (i = 0u; i < n; i++) {
        int32_t cs = b[i] >> 1;
        int32_t ms = (mod_ptr[i] >> 1) * mg / 64;
        car_scaled[i] = clamp(cs, -32767, 32767);
        mod_scaled[i] = clamp(ms, -32767, 32767);
    }

    float rel01 = (float)vc->release * 0.01f;
    float frm01 = clamp((int32_t)vc->formant + 50, 0, 100) * 0.01f;
    mi_wrp_vocoder(ti, car_scaled, mod_scaled, wet_buf, side_buf, n, rel01, frm01, 0.90f, 0.85f);

    int32_t mix_q15 = ((int32_t)vc->mix * 32767) / 100;
    for (i = 0u; i < n; i++) {
        /* Scale back to Felucca's pre-level track domain cleanly */
        int32_t w = wet_buf[i] << 1;
        int32_t aw = wet_buf[i] < 0 ? -wet_buf[i] : wet_buf[i];
        if (aw > pk) pk = aw;
        b[i] += mulq15(w - b[i], mix_q15);
        if (d) d[i] += mulq15((side_buf[i] << 1), mix_q15);
    }
    ul_voc_telem[ti] = (int16_t)clamp(pk, 0, 32767);
}

static void ul_voc_track_hook(uint32_t ti, int32_t *b, int32_t *d, uint32_t n)
{
    uint32_t i;
    ti %= NTRK;
    for (i = 0u; i < n; i++)
        ul_voc_trk_buf[ti][i] = b[i];
    ul_vocoder_track_process(ti, b, d, n);
}

static int ul_voc_mod_muted(uint32_t ti)
{
    uint32_t k_v;
    ti %= NTRK;
    for (k_v = 0u; k_v < NTRK; k_v++)
        if (ul_voc_cfg[k_v].src == (uint8_t)(ti + 1u) && (ul_voc_cfg[k_v].flags & VOC_F_MUTE_MOD) && ul_voc_cfg[k_v].mix)
            return 1;
    return 0;
}

static void ul_voc_clear_buf(uint32_t ti, uint32_t n)
{
    uint32_t i;
    ti %= NTRK;
    for (i = 0u; i < n; i++)
        ul_voc_trk_buf[ti][i] = 0;
    ul_voc_telem[ti] = 0;
}

#endif /* UNLEASHED_UL_PERF5_C */
