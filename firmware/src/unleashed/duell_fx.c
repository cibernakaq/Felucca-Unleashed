/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hugelton Instruments
 * Copyright (C) 2026 OSCILL/R (DUELL 1.5.1)
 * Adapted for Felucca Unleashed v0.14:
 *   1. BBD CHORUS (stereo 80s analog bucket-brigade chorus w/ ~9 kHz pre/post LPF & HISS toggle)
 *   2. ANALOG WARMTH (master ~96 Hz low lift, asymmetric tanh color, HF rolloff, DC blocker)
 *   3. BASS MONO (stereo sub-bass ~120 Hz mono summing on master bus)
 *   4. REVERB LOW CUT (clean 1-pole HPF on shared reverb return)
 *   5. STOP ALL FX Tail Flush (25 ms click-free buffer clear) */
#ifndef UNLEASHED_DUELL_FX_C
#define UNLEASHED_DUELL_FX_C

/* ----------------------------------------------------------- BBD CHORUS --- */
#define BBD_CHO_BASE 75u
#define BBD_CHO_LPK  23700

static struct {
    int32_t bl, lpl, lpr;
    uint32_t rng;
    int32_t side[CTL];
    uint8_t has_side;
} duell_bbd;

static inline uint32_t duell_fx_noise32(uint32_t *st)
{
    uint32_t x = *st ? *st : 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *st = x;
    return x;
}

static void duell_bbd_block(const int32_t *cho_in, int32_t *wet, uint32_t n,
                            int32_t cdepth, uint32_t cinc, int add_to_wet)
{
    uint32_t i;
    int32_t span = (cdepth * 22) >> 1;   /* Q8 samples modulation swing around 5.3 ms */
    int32_t hiss_amp = ul_ext.bbd_hiss ? 5 : 0;
    int32_t bl = duell_bbd.bl, lpl = duell_bbd.lpl, lpr = duell_bbd.lpr;
    duell_bbd.has_side = 1u;
    for (i = 0; i < n; i++) {
        int32_t x = clamp(soft_knee(cho_in[i] >> 1, 16384), -32767, 32767), lfo, rl, rr, cl, cr, mid, sd, ns = 0;
        uint32_t ril, rir;
        int32_t fl, fr;
        bl += ((x - bl) * BBD_CHO_LPK) >> 15;
        cho_buf[fx.cho_w & (CHO_LEN - 1u)] = (int16_t)clamp(bl, -32768, 32767);
        fx.cho_ph += cinc;
        lfo = osc_sine(fx.cho_ph);
        rl = (int32_t)(235 << 8) + ((lfo * span) >> 15);
        rr = (int32_t)(235 << 8) - ((lfo * span) >> 15);
        if (rl < (int32_t)(BBD_CHO_BASE << 8)) rl = (int32_t)(BBD_CHO_BASE << 8);
        if (rr < (int32_t)(BBD_CHO_BASE << 8)) rr = (int32_t)(BBD_CHO_BASE << 8);
        ril = (uint32_t)rl >> 8;
        rir = (uint32_t)rr >> 8;
        fl = rl & 255;
        fr = rr & 255;
        cl = cho_buf[(fx.cho_w - ril) & (CHO_LEN - 1u)];
        cl += ((cho_buf[(fx.cho_w - ril - 1u) & (CHO_LEN - 1u)] - cl) * fl) >> 8;
        cr = cho_buf[(fx.cho_w - rir) & (CHO_LEN - 1u)];
        cr += ((cho_buf[(fx.cho_w - rir - 1u) & (CHO_LEN - 1u)] - cr) * fr) >> 8;
        if (hiss_amp)
            ns = ((int32_t)(duell_fx_noise32(&duell_bbd.rng) >> 24) - 128) * hiss_amp >> 6;
        lpl += (((cl + ns - lpl) * BBD_CHO_LPK) >> 15);
        lpr += (((cr - ns - lpr) * BBD_CHO_LPK) >> 15);
        fx.cho_w++;
        mid = (lpl + lpr);
        sd = (lpl - lpr);
        if (add_to_wet)
            wet[i] += mid;
        else
            wet[i] = mid;
        duell_bbd.side[i] = sd;
    }
    duell_bbd.bl = bl;
    duell_bbd.lpl = lpl;
    duell_bbd.lpr = lpr;
}

/* -------------------------------------------------------- REVERB LOW CUT --- */
static struct {
    int32_t lp_m, lp_s;
} duell_rlc;

static void duell_rev_locut_apply(int32_t *wet_m, int32_t *wet_s, const int32_t *pre_m, uint32_t n)
{
    int32_t lc = clamp(ul_ext.rev_locut, 0, 127);
    int32_t k, lpm = duell_rlc.lp_m, lps = duell_rlc.lp_s;
    uint32_t i;
    if (!lc) {
        duell_rlc.lp_m = duell_rlc.lp_s = 0;
        return;
    }
    /* Q15 coefficient ~ 30 Hz (lc=1) .. ~750 Hz (lc=127) at 44.1 kHz */
    k = 140 + (lc * lc * 3400) / (127 * 127);
    for (i = 0; i < n; i++) {
        int32_t rm = wet_m[i] - pre_m[i];
        int32_t hm;
        lpm += (rm * 256 - lpm > 0) ? ((rm * 256 - lpm) * k) >> 15 : -(((lpm - rm * 256) * k) >> 15);
        hm = rm - (lpm >> 8);
        wet_m[i] = pre_m[i] + hm;
        if (wet_s) {
            int32_t rs = wet_s[i];
            lps += ((rs * 256 - lps) * k) >> 15;
            wet_s[i] = rs - (lps >> 8);
        }
    }
    duell_rlc.lp_m = lpm;
    duell_rlc.lp_s = lps;
}

/* -------------------------------------------------------- ANALOG WARMTH --- */
static struct {
    int32_t a, lp[2], top[2], dx[2], dy[2];
} duell_aw;

static void duell_warm_stage(int32_t *l, int32_t *r, uint32_t n)
{
    int32_t tgt = clamp(ul_ext.warm_amt, 0, 100) << 8, a, g, ginv, bias, s0, sh, c, k;
    uint32_t i, ch;
    duell_aw.a += clamp(tgt - duell_aw.a, -64, 64);
    a = duell_aw.a;
    if (!a) {
        memset(&duell_aw, 0, sizeof duell_aw);
        return;
    }
    g = 4096 + a * 5734 / 25600;
    ginv = 16777216 / g;
    bias = a * 7864 / 25600;
    s0 = softclip((bias * g) >> 12);
    sh = a * 17039 / 25600;
    c = 32768 - a * 7864 / 25600;
    k = a >= 2560 ? 32768 : a * 32768 / 2560;
    for (ch = 0; ch < 2u; ch++) {
        int32_t *b = ch ? r : l;
        int32_t lp = duell_aw.lp[ch], top = duell_aw.top[ch], dx = duell_aw.dx[ch], dy = duell_aw.dy[ch];
        for (i = 0; i < n; i++) {
            int32_t x = b[i], u, y, d;
            d = (x << 8) - lp;
            lp += (d >> 6) - (d >> 9);
            u = clamp(x + (((clamp(lp >> 8, -200000, 200000) >> 1) * sh) >> 14), -200000, 200000);
            y = ((softclip(((u + bias) * g) >> 12) - s0) * ginv) >> 12;
            top += (((y - top) >> 1) * c) >> 14;
            y = top - dx + dy - (dy >> 10);
            dx = top;
            dy = y;
            b[i] = k == 32768 ? y : x + ((((y - x) >> 4) * (k >> 4)) >> 7);
        }
        duell_aw.lp[ch] = lp;
        duell_aw.top[ch] = top;
        duell_aw.dx[ch] = dx;
        duell_aw.dy[ch] = dy;
    }
}

/* ----------------------------------------------------------- BASS MONO --- */
static int32_t duell_bm_lp;

static void duell_bass_mono(int32_t *l, int32_t *r, uint32_t n)
{
    int32_t amt = clamp(ul_ext.bass_mono, 0, 100);
    int32_t lp = duell_bm_lp, att;
    uint32_t i;
    if (!amt) {
        duell_bm_lp = 0;
        return;
    }
    att = amt * 32768 / 100;   /* 0..32768 (100% attenuates low side completely) */
    for (i = 0; i < n; i++) {
        int32_t side = (l[i] - r[i]) >> 1;
        int32_t rm;
        lp += ((side << 8) - lp) >> 6;   /* ~110 Hz side low-pass */
        rm = ((lp >> 8) * att) >> 15;
        l[i] -= rm;
        r[i] += rm;
    }
    duell_bm_lp = lp;
}

/* ----------------------------------------------------- STOP ALL FX FLUSH --- */
static struct {
    uint8_t st;     /* 0 idle, 1 fade down, 2 fade up */
    int32_t g;      /* Q15 gain 32768 -> 0 -> 32768 */
} duell_fl;

static void duell_fx_flush_clear(void)
{
    memset(dly_buf, 0, sizeof dly_buf);
    memset(cho_buf, 0, sizeof cho_buf);
    memset(rev_comb, 0, sizeof rev_comb);
    memset(&rev_u, 0, sizeof rev_u);
    memset(&hl, 0, sizeof hl);
    memset(&duell_bbd, 0, sizeof duell_bbd);
    memset(&duell_rlc, 0, sizeof duell_rlc);
#if FELUCCA_UNLEASHED
    memset(&qgd, 0, sizeof qgd);
    memset(&afb, 0, sizeof afb);
#endif
}

static void duell_fx_flush_apply(int32_t *wet_m, int32_t *rev_sd, int32_t *cho_sd, uint32_t n)
{
    uint32_t i;
    if (fx_flush_req) {
        fx_flush_req = 0;
        if (!duell_fl.st) {
            duell_fl.st = 1u;
            duell_fl.g = 32768;
        }
    }
    if (!duell_fl.st)
        return;
    for (i = 0; i < n; i++) {
        if (duell_fl.st == 1u) {
            duell_fl.g -= 32;            /* ~23 ms smooth fade down */
            if (duell_fl.g <= 0) {
                duell_fl.g = 0;
                duell_fx_flush_clear();
                duell_fl.st = 2u;
            }
        } else {
            duell_fl.g += 36;            /* ~20 ms smooth fade up over clean buffers */
            if (duell_fl.g >= 32768) {
                duell_fl.g = 32768;
                duell_fl.st = 0u;
                break;
            }
        }
        wet_m[i] = mulq15(wet_m[i], duell_fl.g);
        if (rev_sd) rev_sd[i] = mulq15(rev_sd[i], duell_fl.g);
        if (cho_sd) cho_sd[i] = mulq15(cho_sd[i], duell_fl.g);
    }
}

/* PATCH TRIM: centered at 64 (trim_off == 0 -> 4096 Q12, 0 dB), -12 dB .. +12 dB */
static inline int32_t duell_trim_q12(int8_t trim_off)
{
    static const uint16_t TRIM_Q12[17] = {
        1028, 1223, 1455, 1730, 2058, 2448, 2911, 3461,
        4096,
        4871, 5793, 6889, 8192, 9742, 11585, 13777, 16307
    };
    int32_t v, idx, frac, a, b;
    if (!trim_off)
        return 4096;
    v = clamp(64 + (int32_t)trim_off, 0, 127);
    if (v <= 64) {
        idx = (v * 8) >> 6;
        frac = (v * 8) & 63;
        a = TRIM_Q12[idx];
        b = TRIM_Q12[idx + 1];
    } else {
        int32_t u = v - 64;
        idx = 8 + ((u * 8) / 63);
        frac = (u * 8) % 63;
        a = TRIM_Q12[idx];
        b = idx < 16 ? TRIM_Q12[idx + 1] : TRIM_Q12[16];
        return a + ((b - a) * frac) / 63;
    }
    return a + (((b - a) * frac) >> 6);
}

#endif /* UNLEASHED_DUELL_FX_C */
