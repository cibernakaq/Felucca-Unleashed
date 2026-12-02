/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 06 (v0.23) Studio & MiniFreak Multi-FX Algorithms (38..41):
 *   38 OTT   - 3-Band Upward/Downward Multiband Compressor
 *   39 DSTR  - Destroy (Asymmetric Fold + Downsample + Resonant Grit)
 *   40 PHAS8 - 8-Stage Analog Stereo Cascaded All-Pass Phaser
 *   41 MAXM  - Peak-Tracking Brickwall Maximizer & Ceiling */
#ifndef UNLEASHED_UL_PERF6_INS_C
#define UNLEASHED_UL_PERF6_INS_C

typedef struct {
    float lo1, lo2, hi1, hi2;
    float env[3];
    float ap_l[8], ap_r[8];
    float fb_l, fb_r;
    float d_lp1, d_lp2, d_hold;
    uint8_t d_cnt;
    float mx_env;
    uint32_t ph;
} ul_ins6_st_t;

static ul_ins6_st_t ul_ins6_st[3u * NTRK] __attribute__((section(".pool")));

static void ul_perf6_ins_reset(uint32_t slot, uint32_t ti)
{
    uint32_t si = (slot % 3u) * NTRK + (ti % NTRK);
    memset(&ul_ins6_st[si], 0, sizeof(ul_ins6_st_t));
    ul_ins6_st[si].mx_env = 1.0f;
}

static void ul_perf6_ins_run(uint32_t si, void *u_void, int32_t *b, uint32_t n,
                             int32_t tw, uint32_t ty, int32_t a, int32_t pb, int32_t pc,
                             int32_t *w_inout, uint32_t ti)
{
    ul_ins6_st_t *st = &ul_ins6_st[si % (3u * NTRK)];
    int32_t w = *w_inout;
    uint32_t i;
    (void)u_void;

    if (ty == 38u) { /* OTT: 3-Band Upward/Downward Comp (A=DEPTH, B=AMT, C=GAIN) */
        const float kl = 0.035f, kh = 0.30f; /* ~250 Hz, ~2.5 kHz @ 44.1k */
        float depth = (float)clamp(a, 0, 127) / 127.0f;
        float amt   = (float)clamp(pb, 0, 127) / 127.0f;
        float mk    = 0.65f + (float)clamp(pc, 0, 127) / 64.0f;
        for (i = 0u; i < n; i++) {
            int32_t x = b[i];
            float xf = (float)x / 32768.0f;
            st->lo1 += (xf - st->lo1) * kl;
            st->lo2 += (st->lo1 - st->lo2) * kl;
            st->hi1 += (xf - st->hi1) * kh;
            st->hi2 += (st->hi1 - st->hi2) * kh;
            float bl = st->lo2;
            float bm = st->hi2 - st->lo2;
            float bh = xf - st->hi2;
            float bd[3] = {bl, bm, bh};
            float sum = 0.0f;
            uint32_t k;
            for (k = 0u; k < 3u; k++) {
                float av = bd[k] < 0.0f ? -bd[k] : bd[k];
                float c = av > st->env[k] ? 0.06f : 0.003f;
                st->env[k] += (av - st->env[k]) * c;
                float e = st->env[k] + 0.0005f;
                /* Upward boost below 0.22 + downward squash above 0.22 */
                float tgt = 0.22f;
                float g = (e < tgt)
                    ? (1.0f + depth * 2.4f * (tgt - e) / tgt)
                    : (tgt / (tgt + (e - tgt) * (1.0f + depth * 2.5f)) * 1.45f);
                g = 1.0f + (g - 1.0f) * amt;
                if (g > 4.0f) g = 4.0f;
                sum += bd[k] * g;
            }
            float y = tanhf(sum * mk * 0.85f) * 32767.0f;
            w += clamp(tw - w, -SL_SLOPE, SL_SLOPE);
            b[i] = ul_ins_mix(x, clamp((int32_t)y, -32767, 32767), w);
        }
    } else if (ty == 39u) { /* DSTR: Destroy (A=FOLD, B=TONE, C=GRIT) */
        uint32_t hold = 1u + ((uint32_t)clamp(pc, 0, 127) >> 4);
        float drv = 1.0f + ((float)clamp(a, 0, 127) / 127.0f) * 9.0f;
        float grit = (float)clamp(pc, 0, 127) / 127.0f;
        float lpk = 0.04f + ((float)clamp(pb, 0, 127) / 127.0f) * 0.90f;
        for (i = 0u; i < n; i++) {
            int32_t x = b[i];
            if (!st->d_cnt) {
                float s = ((float)x / 32768.0f) * drv + grit * 0.28f;
                /* Smooth fold + asymmetric crush */
                float fld = sinf(s * 1.5708f);
                st->d_hold = fld + grit * (tanhf(s * 2.2f) - fld) * 0.5f;
                st->d_cnt = (uint8_t)hold;
            }
            st->d_cnt--;
            st->d_lp1 += (st->d_hold - st->d_lp1) * lpk;
            st->d_lp2 += (st->d_lp1 - st->d_lp2) * lpk;
            w += clamp(tw - w, -SL_SLOPE, SL_SLOPE);
            b[i] = ul_ins_mix(x, clamp((int32_t)(st->d_lp2 * 28000.0f), -32767, 32767), w);
        }
    } else if (ty == 40u) { /* PHAS8: 8-Stage Analog Stereo Phaser (A=RATE, B=DPTH, C=FDBK) */
        uint32_t inc = LFO_INC[clamp(a, 0, 127)] >> CTL_LOG2;
        float dpth = (float)clamp(pb, 0, 127) / 127.0f;
        float fb = ((float)clamp(pc, 0, 127) / 127.0f) * 0.82f;
        float tr_l = (float)((int32_t)(pf_tri(st->ph) >> 8)) / 128.0f;
        float tr_r = (float)((int32_t)(pf_tri(st->ph + 0x40000000u) >> 8)) / 128.0f;
        float cl = -0.35f + tr_l * 0.48f * dpth;
        float cr = -0.35f + tr_r * 0.48f * dpth;
        for (i = 0u; i < n; i++) {
            int32_t x = b[i];
            float xf = (float)x / 32768.0f;
            float yl = xf + st->fb_l * fb;
            float yr = xf + st->fb_r * fb;
            uint32_t k;
            for (k = 0u; k < 8u; k++) {
                float nl = cl * yl + st->ap_l[k];
                st->ap_l[k] = yl - cl * nl;
                yl = nl;
                float nr = cr * yr + st->ap_r[k];
                st->ap_r[k] = yr - cr * nr;
                yr = nr;
            }
            st->fb_l = tanhf(yl);
            st->fb_r = tanhf(yr);
            float out_l = 0.55f * (xf + yl);
            float out_r = 0.55f * (xf + yr);
            int32_t mid = clamp((int32_t)(0.5f * (out_l + out_r) * 32767.0f), -32767, 32767);
            int32_t sd  = clamp((int32_t)(0.5f * (out_l - out_r) * 32767.0f), -32767, 32767);
            w += clamp(tw - w, -SL_SLOPE, SL_SLOPE);
            b[i] = ul_ins_mix(x, mid, w);
            if (ti < NPART) {
                int32_t sw = mulq15(sd, w);
                if (ins_ul_sd[ti]) ins_ul_side[ti][i] += sw;
                else ins_ul_side[ti][i] = sw;
            }
        }
        st->ph += n * inc;
        if (ti < NPART) ins_ul_sd[ti] = 1u;
    } else if (ty == 41u) { /* MAXM: Brickwall Maximizer (A=PUSH, B=CEIL, C=REL) */
        float push = 1.0f + ((float)clamp(a, 0, 127) / 127.0f) * 3.5f;
        float ceil_v = 0.15f + ((float)clamp(pb, 0, 127) / 127.0f) * 0.85f;
        float rel = 0.0005f + (1.0f - (float)clamp(pc, 0, 127) / 127.0f) * 0.02f;
        for (i = 0u; i < n; i++) {
            int32_t x = b[i];
            float xf = ((float)x / 32768.0f) * push;
            float ax = xf < 0.0f ? -xf : xf;
            if (ax > st->mx_env) st->mx_env += (ax - st->mx_env) * 0.35f;
            else                 st->mx_env += (ax - st->mx_env) * rel;
            if (st->mx_env < ceil_v) st->mx_env = ceil_v;
            float g = ceil_v / st->mx_env;
            float y = tanhf((xf * g) / (ceil_v + 0.01f)) * ceil_v * 32767.0f;
            w += clamp(tw - w, -SL_SLOPE, SL_SLOPE);
            b[i] = ul_ins_mix(x, clamp((int32_t)y, -32767, 32767), w);
        }
    }
    *w_inout = w;
}

#endif /* UNLEASHED_UL_PERF6_INS_C */
