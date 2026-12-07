/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Frederic Valente (@fvalente), Guillermo Lauria (Quantum GammaWave)
 * Adapted for Felucca Unleashed: Advanced Stereo / Grain / Analog Delay (FX > DLY 2).
 *
 * All 4 DLY 2 controls pack cleanly into the inert song.g[G_MIDI] 15-bit slot
 * (0 = STD, PITCH=0, SPRAY=0, WIDE=0 -> bit-identical to stock Felucca delay!):
 *   bits  0..1 : mode   (0 STD, 1 PING, 2 ANLG, 3 A+PP)
 *   bits  2..6 : pcode  (0 -> 0 st, 1..12 -> +1..+12 st, 13..24 -> -12..-1 st)
 *   bits  7..10: spray4 (0..15 -> 0..127)
 *   bits 11..14: wide4  (0..15 -> 0..127) */
#ifndef UNLEASHED_QG_DLY_H
#define UNLEASHED_QG_DLY_H

#include "../dsp_float.h"

#define QG_GR_LEN  2048u
#define QG_DLY_EDGE 256u

static const uint32_t QG_GR_RATIO[25] = {
    32768, 34716, 36781, 38968, 41285, 43740, 46341, 49097, 52016, 55109, 58386, 61858,
    65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715, 131072
};

static const char *const N_QGDMODE[] = {"STD", "PING", "ANLG", "A+PP"};

static struct {
    uint32_t gr_ph, gr_sp[2], dw_ph, df_ph, rng;
    int32_t gr_s[2], dc, lp2;
    float tpt_lp;
    int32_t side[CTL];
    uint8_t has_side;
} qgd;

static inline uint32_t qgd_pack(int32_t mode, int32_t pitch, int32_t spray, int32_t wide)
{
    uint32_t m = (uint32_t)clamp(mode, 0, 3);
    int32_t p = clamp(pitch, -12, 12);
    uint32_t pc = (uint32_t)(p == 0 ? 0 : p > 0 ? p : 25 + p);
    uint32_t sp = (uint32_t)((clamp(spray, 0, 127) * 15 + 63) / 127);
    uint32_t wd = (uint32_t)((clamp(wide, 0, 127) * 15 + 63) / 127);
    return m | (pc << 2) | (sp << 7) | (wd << 11);
}

static inline int32_t qgd_mode(void)  { return (int32_t)((uint32_t)song.g[G_MIDI] & 3u); }
static inline int32_t qgd_pitch(void)
{
    uint32_t pc = ((uint32_t)song.g[G_MIDI] >> 2) & 31u;
    if (pc == 0u || pc > 24u)
        return 0;
    return pc <= 12u ? (int32_t)pc : (int32_t)pc - 25;
}
static inline int32_t qgd_spray(void) { return (int32_t)((((uint32_t)song.g[G_MIDI] >> 7) & 15u) * 127u / 15u); }
static inline int32_t qgd_wide(void)  { return (int32_t)((((uint32_t)song.g[G_MIDI] >> 11) & 15u) * 127u / 15u); }

static inline void qgd_set(int32_t mode, int32_t pitch, int32_t spray, int32_t wide)
{
    song.g[G_MIDI] = (int16_t)qgd_pack(mode, pitch, spray, wide);
}

static inline int32_t qgd_sat(int32_t u)
{
    int32_t a = u < 0 ? -u : u, d;
    if (a <= 16384)
        return u;
    d = a - 16384;
    if (d > 32768)
        d = 32768;
    a = 16384 + d - ((d * d) >> 16);
    if (a > 32767)
        a = 32767;
    return u < 0 ? -a : a;
}

static uint32_t qgd_rand(void)
{
    qgd.rng = (qgd.rng ? qgd.rng : 0xA341316Cu) * 1664525u + 1013904223u;
    return qgd.rng >> 8;
}

static int32_t qgd_rd_lin(uint32_t d_q8)
{
    uint32_t di = d_q8 >> 8;
    float f = (float)(d_q8 & 255u) * (1.0f / 256.0f);
    float ym1, y0, y1, y2, fm1, fm2, fp1, c0, c1, c2, c3;
    if (di < 2u)
        di = 2u;
    if (di > DLY_LEN - 4u)
        di = DLY_LEN - 4u;
    ym1 = (float)dly_buf[(fx.dly_w - di + 1u) & (DLY_LEN - 1u)];
    y0  = (float)dly_buf[(fx.dly_w - di) & (DLY_LEN - 1u)];
    y1  = (float)dly_buf[(fx.dly_w - di - 1u) & (DLY_LEN - 1u)];
    y2  = (float)dly_buf[(fx.dly_w - di - 2u) & (DLY_LEN - 1u)];
    fm1 = f - 1.0f;
    fm2 = f - 2.0f;
    fp1 = f + 1.0f;
    c0 = -f * fm1 * fm2 * (1.0f / 6.0f);
    c1 = fp1 * fm1 * fm2 * 0.5f;
    c2 = -fp1 * f * fm2 * 0.5f;
    c3 = fp1 * f * fm1 * (1.0f / 6.0f);
    return (int32_t)(c0 * ym1 + c1 * y0 + c2 * y1 + c3 * y2);
}

static int32_t qgd_grain_sample(uint32_t dl, int32_t pitch, int32_t spray)
{
    int32_t x = 0;
    uint32_t j;
    qgd.gr_ph = (qgd.gr_ph + 65536u / QG_GR_LEN) & 0xFFFFu;
    for (j = 0; j < 2u; j++) {
        if (((qgd.gr_ph + j * 32768u) & 0xFFFFu) < 65536u / QG_GR_LEN) {
            qgd.gr_sp[j] = spray ? qgd_rand() % ((uint32_t)spray * 64u + 1u) : 0u;
            qgd.gr_s[j] = (int32_t)QG_GR_RATIO[clamp(pitch, -12, 12) + 12] - 65536;
        }
        {
            int32_t s = qgd.gr_s[j];
            uint32_t e = (QG_GR_LEN * (uint32_t)(s < 0 ? -s : s)) >> 8;
            uint32_t ph = (qgd.gr_ph + j * 32768u) & 0xFFFFu, gl = dl, d;
            int32_t w = (int32_t)(ph < 32768u ? ph : 65535u - ph);
            if (gl + qgd.gr_sp[j] > DLY_LEN - 2u - QG_GR_LEN * 2u)
                gl = DLY_LEN - 2u - QG_GR_LEN * 2u - qgd.gr_sp[j];
            d = ((gl + qgd.gr_sp[j]) << 8) + ((e * ((s > 0 ? 65535u - ph : ph) >> 4)) >> 12);
            x += (qgd_rd_lin(d) * w) >> 15;
        }
    }
    return x;
}

/* Extended delay block when song.g[G_MIDI] != 0.
 * Adds mono mid (L+R)/2 into wet[i] and writes stereo side (L-R)/2 into qgd.side[i]. */
static __attribute__((noinline)) void qgd_block(const int32_t *dly_in, int32_t *wet, uint32_t n,
                                                uint32_t dl, int32_t fb, int32_t col, int32_t dmix)
{
    int32_t mode = qgd_mode(), pitch = qgd_pitch(), spray = qgd_spray(), wide = qgd_wide();
    int32_t anlg = (mode == 2 || mode == 3);
    int32_t rand_ev = (ul_ext.dly_ev == 1u), oct_ev = (ul_ext.dly_ev == 2u);
    int32_t eff_pitch = oct_ev && pitch == 0 ? 12 : pitch;
    int32_t grain = (eff_pitch != 0 || spray != 0 || rand_ev);
    int32_t eff_spray = rand_ev && spray < 48 ? 64 : spray;
    int32_t ping = ((mode == 1 || mode == 3 || oct_ev) && !grain);
    int32_t fb_eff = anlg ? (song.g[G_DFDBK] <= 80 ? song.g[G_DFDBK] * 255
                                                   : clamp(20400 + (song.g[G_DFDBK] - 80) * 410, 0, 36864))
                          : fb;
    int32_t fb2 = (int32_t)(((int64_t)fb_eff * fb_eff) >> 15);
    uint32_t dl_p = ping && dl > (DLY_LEN - QG_DLY_EDGE) / 2u ? (DLY_LEN - QG_DLY_EDGE) / 2u : dl;
    uint32_t eff_wide = (oct_ev || rand_ev) && wide < 48 ? 72u : (uint32_t)wide;
    uint32_t dr = dl_p + (eff_wide && !ping ? (div_samples(3) * eff_wide) / 127u : 0u);
    uint32_t i;
    float fc_tpt = 600.0f * fm_exp2f((float)clamp(song.g[G_DCOLOR], 0, 127) * (4.9f / 127.0f));
    float g_tan = fm_tanf(FM_PI * fm_clampf(fc_tpt, 200.0f, 18000.0f) * (1.0f / (float)FS));
    float g_tpt = g_tan / (1.0f + g_tan);
    (void)col;
#ifdef UNLEASHED_UL_GURU_B3_EXT_H
    uint32_t re_taps[UL_RE201_NHEADS] = { dl_p, dl_p, dl_p };
    float re_gains[UL_RE201_NHEADS] = { 1.0f, 0.0f, 0.0f };
    if (anlg) {
        uint32_t re_mode = ul_ext.duell_rsv[0] ? (uint32_t)(ul_ext.duell_rsv[0] - 1u) : 6u; /* H123 default */
        ul_re201_tap_curve(re_mode, dl_p, DLY_LEN - QG_DLY_EDGE, re_taps, re_gains);
    }
#endif
    if (dr > DLY_LEN - QG_DLY_EDGE)
        dr = DLY_LEN - QG_DLY_EDGE;
    qgd.has_side = (uint8_t)(ping || eff_wide > 0u);
    for (i = 0; i < n; i++) {
        int32_t wow = 0, xl, xr, fb_tap, u, mid, sd;
        if (anlg) {
#ifdef UNLEASHED_UL_GURU_B3_EXT_H
            float flt = ul_re201_flutter_offset(&qgd.dw_ph, 0.45f, (float)FS);
            qgd.df_ph += (uint32_t)(5.3 * 4294967296.0 / FS);
            wow = (int32_t)(flt * 256.0f) + ((osc_sine(qgd.df_ph) * 28) >> 15);
#else
            qgd.dw_ph += (uint32_t)(0.6 * 4294967296.0 / FS);
            qgd.df_ph += (uint32_t)(5.3 * 4294967296.0 / FS);
            wow = ((osc_sine(qgd.dw_ph) * 28) >> 12) + ((osc_sine(qgd.df_ph) * 28) >> 15);
#endif
        }
        if (grain) {
            xl = qgd_grain_sample(dl_p, eff_pitch, eff_spray);
            xr = eff_wide ? qgd_rd_lin((uint32_t)((int32_t)(dr << 8) + wow)) : xl;
            fb_tap = xl;
        } else if (ping) {
            /* Left tap at TIME, right tap at 2*TIME (loop feeds back at 2*TIME with fb^2 -> L, R, L, R...) */
            xl = qgd_rd_lin((uint32_t)((int32_t)(dl_p << 8) + wow));
            xr = mulq15(qgd_rd_lin((uint32_t)((int32_t)((dl_p * 2u) << 8) + wow)), fb_eff);
            fb_tap = qgd_rd_lin((uint32_t)((int32_t)((dl_p * 2u) << 8) + wow));
        } else {
#ifdef UNLEASHED_UL_GURU_B3_EXT_H
            if (anlg) {
                float sum_h = 0.0f;
                uint32_t h;
                for (h = 0; h < UL_RE201_NHEADS; h++) {
                    if (re_gains[h] > 0.0f)
                        sum_h += re_gains[h] * (float)qgd_rd_lin((uint32_t)((int32_t)(re_taps[h] << 8) + wow));
                }
                xl = (int32_t)sum_h;
            } else {
                xl = qgd_rd_lin((uint32_t)((int32_t)(dl_p << 8) + wow));
            }
#else
            xl = qgd_rd_lin((uint32_t)((int32_t)(dl_p << 8) + wow));
#endif
            xr = wide ? qgd_rd_lin((uint32_t)((int32_t)(dr << 8) + wow)) : xl;
            fb_tap = xl;
        }
        {
            float v_tpt = ((float)fb_tap - qgd.tpt_lp) * g_tpt;
            float lp_tpt = v_tpt + qgd.tpt_lp;
            qgd.tpt_lp = lp_tpt + v_tpt;
            fx.dly_lp = (int32_t)lp_tpt;
        }
        u = (dly_in[i] >> 1) + mulq15(fx.dly_lp, ping ? fb2 : fb_eff);
        if (anlg) {
            qgd.dc += ((u << 8) - qgd.dc) >> 10;
#ifdef UNLEASHED_UL_GURU_B3_EXT_H
            u = (int32_t)(ul_re201_tape_sat((float)(u - (qgd.dc >> 8)) * (1.0f / 32768.0f)) * 32767.0f);
#else
            u = qgd_sat(u - (qgd.dc >> 8));
#endif
        } else {
            u = clamp(u, -32768, 32767);
        }
        dly_buf[fx.dly_w & (DLY_LEN - 1u)] = (int16_t)u;
        fx.dly_w++;
        mid = mulq15(xl + xr, dmix);                    /* (xl+xr)/2 * 2 = xl+xr */
        sd = mulq15(xl - xr, dmix);                     /* (xl-xr)/2 * 2 = xl-xr */
        wet[i] += mid;
        qgd.side[i] = sd;
    }
    qgd.tpt_lp = fm_flush(qgd.tpt_lp);
}

#endif /* UNLEASHED_QG_DLY_H */
