/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Wave 4 Track 4B: Super-PPG + Modern Wavetable Engine DSP, SysEx (ED_CRV 107) & Deep UI (WAVE+)
 *   - DSP Section (#ifndef UL_WAVE_PRO_DSP_DONE):
 *       Scan Modes (SMOOTH / PPG STEP / ZC-MORPH / UPPER+SUB),
 *       Phase/Spectral Warps (NONE / FORMANT / PD-KNEE / PWM-WRP / FOLD / SYNC),
 *       Sub-to-Pos Audio-Rate FM, 4-pole PPG-24dB & Diode Ladder Filters, ED_CRV 107 SysEx.
 *   - UI Section (#if defined(T_SURF) && !defined(UL_WAVE_PRO_DSP_ONLY) && !defined(UL_WAVE_PRO_UI_DONE)):
 *       480x360 / 240x240 Wave Slice + 3D Waterfall Stack + 16-bar Harmonic Analyzer + Touch. */
#ifndef UL_WAVE_PRO_DSP_DONE
#define UL_WAVE_PRO_DSP_DONE

static void ul_wave_pro_ensure_defaults(void)
{
    /* Zero-initialized .pool state preserves 100% legacy ENG_WAVE parity by default. */
}

static void ul_wave_pro_sync_preset(const track_t *t)
{
#ifdef WAVE_PRO_NPRESETS
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint8_t cur_p1 = (uint8_t)(t->preset + 1u);
    uint8_t prev_p1 = ul_wp_last_preset_p1[ti];

    if (prev_p1 == cur_p1)
        return;

    if (t->preset >= WAVE_LEGACY_NPRESETS && t->preset < WAVE_NPRESETS) {
        uint32_t idx = (uint32_t)t->preset - WAVE_LEGACY_NPRESETS;
        if (prev_p1 != 0u || ul_wp_is_zero_cfg(&ul_wp_cfg[ti])) {
            if (t->p[P_E0] == WAVE_PRESETS[t->preset].e[0])
                ul_wp_cfg[ti] = WAVE_PRO_CFG[idx];
        }
    } else if (prev_p1 != 0u) {
        memset(&ul_wp_cfg[ti], 0, sizeof ul_wp_cfg[ti]);
    }
    ul_wp_last_preset_p1[ti] = cur_p1;
#else
    (void)t;
#endif
}

static void ul_wave_pro_note_on(uint32_t ti, uint32_t vi)
{
    uint32_t t_idx = ti % NTRK;
    uint32_t v_idx = vi % NVOICE;
    memset(&ul_wp_vrt[t_idx][v_idx], 0, sizeof ul_wp_vrt[t_idx][v_idx]);
}

static void ul_wp_sub_build_frame(uint32_t table, uint32_t f)
{
    uint32_t nh_max = WT_NH;
    const int16_t (*sp)[2] = wt_spec_ex(table, f, &nh_max);
    uint32_t l;
    for (l = 0; l < UL_WP_SUB_LEVELS; l++) {
        uint32_t n, h, N = 128u >> l, H = 64u >> l;
        uint32_t H_use = H < nh_max ? H : nh_max;
        uint32_t h0 = (H * 3u) / 5u;
        int16_t *d = &ul_wp_sub_mip[f][UL_WP_SUB_OFF[l]];
        if (!sp) {
            for (n = 0; n < N; n++)
                d[n] = 0;
            continue;
        }
        for (n = 0; n < N; n++)
            wt_fr[n] = wt_fi[n] = 0;
        for (h = 0; h < H_use; h++) {
            int32_t tap = h + 1u <= h0
                        ? 32767
                        : (32767 + SINE[(256u + (h + 1u - h0) * 512u / (H + 1u - h0)) & 1023u]) >> 1;
            int32_t a = (int32_t)(((int64_t)sp[h][0] * tap) >> 8);
            int32_t b = (int32_t)(((int64_t)sp[h][1] * tap) >> 8);
            wt_fr[h + 1u] = a;
            wt_fi[h + 1u] = -b;
            wt_fr[N - h - 1u] = a;
            wt_fi[N - h - 1u] = b;
        }
        wt_ifft(N);
        for (n = 0; n < N; n++)
            d[n] = (int16_t)clamp((wt_fr[n] + 128) >> 8, -32767, 32767);
    }
}

static void ul_wp_sub_service(uint32_t tbl2)
{
    uint32_t t = tbl2 % WT_NALL;
    uint32_t f;
    if (ul_wp_sub_have == (int16_t)t)
        return;
    for (f = 0; f < WT_NF; f++)
        ul_wp_sub_build_frame(t, f);
    ul_wp_sub_have = (int16_t)t;
}

static void ul_wave_pro_block(track_t *t)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    ul_wave_pro_sync_preset(t);
    if (ul_wp_cfg[ti].scan_mode == WP_SCAN_UPPER_SUB)
        ul_wp_sub_service(ul_wp_cfg[ti].tbl2);
}

static inline uint32_t ul_wp_sub_level(uint32_t inc)
{
    uint32_t r = inc ? 1932735283u / inc : 1000u, l = 0u;
    while (l < UL_WP_SUB_LEVELS - 1u && (64u >> l) > r)
        l++;
    return l;
}

static inline uint32_t ul_wp_warp_phase(uint32_t ph, uint32_t warp_mode, uint32_t warp_amt, int32_t *win_q15)
{
    uint32_t amt = warp_amt > 100u ? 100u : warp_amt;
    *win_q15 = 32767;
    if (!amt || warp_mode == WP_WARP_NONE || warp_mode == WP_WARP_FOLD)
        return ph;

    if (warp_mode == WP_WARP_FORMANT) {
        uint32_t scale_q12 = 4096u + amt * 123u;
        uint64_t scaled = ((uint64_t)ph * scale_q12) >> 12;
        if (scaled >= (1ull << 32)) {
            *win_q15 = 0;
            return 0u;
        }
        uint32_t ph_w = (uint32_t)scaled;
        if (ph_w > 0xE0000000u) {
            uint32_t d = (0xFFFFFFFFu - ph_w) >> 14;
            *win_q15 = clamp((int32_t)d, 0, 32767);
        }
        return ph_w;
    }

    if (warp_mode == WP_WARP_PD_KNEE) {
        uint32_t k = 32768u - amt * 240u; /* 32768 .. 8768 */
        uint32_t k_ph = k << 16;
        if (ph < k_ph)
            return (uint32_t)(((uint64_t)ph * 32768ull) / k);
        return 0x80000000u + (uint32_t)(((uint64_t)(ph - k_ph) * 32768ull) / (65536u - k));
    }

    if (warp_mode == WP_WARP_PWM) {
        uint32_t split = 32768u + amt * 260u; /* 32768 .. 58768 */
        uint32_t sp_ph = split << 16;
        if (ph < sp_ph)
            return (uint32_t)(((uint64_t)ph * 32768ull) / split);
        return 0x80000000u + (uint32_t)(((uint64_t)(ph - sp_ph) * 32768ull) / (65536u - split));
    }

    if (warp_mode == WP_WARP_SYNC) {
        uint32_t ratio_q12 = 4096u + amt * 205u; /* 1.0x .. 6.0x */
        uint32_t edge = (ph < 0x18000000u) ? ph : (0xFFFFFFFFu - ph);
        if (edge < 0x18000000u)
            *win_q15 = clamp((int32_t)(((edge >> 14) * 4u) / 3u), 0, 32767);
        return (uint32_t)((((uint64_t)ph * ratio_q12) >> 12) & 0xFFFFFFFFu);
    }

    return ph;
}

static inline int32_t ul_wp_warp_sample(int32_t y, uint32_t raw_ph, uint32_t warp_mode, uint32_t warp_amt, int32_t win_q15)
{
    uint32_t amt = warp_amt > 100u ? 100u : warp_amt;
    if (win_q15 < 32767)
        y = mulq15(y, win_q15);
    if (!amt)
        return y;

    if (warp_mode == WP_WARP_PD_KNEE) {
        uint32_t mult = 1u + (amt >> 4);
        int32_t res_cos = 16384 + (osc_sine(raw_ph * mult + 0x40000000u) >> 1);
        int32_t win_dec = (int32_t)(32767u - (raw_ph >> 17));
        int32_t y_res = mulq15(mulq15(y, res_cos), win_dec) << 1;
        int32_t amt_q15 = (int32_t)(amt * 327u);
        y = clamp(y + mulq15(y_res - y, amt_q15), -32767, 32767);
    } else if (warp_mode == WP_WARP_FOLD) {
        int32_t gain_q15 = 32768 + (int32_t)(amt * 983u);
        int32_t xf = (int32_t)(((int64_t)y * gain_q15) >> 15);
        uint32_t uz = (uint32_t)(xf + 32768 + 0x40000000);
        uz &= 131071u;
        if (uz > 65535u)
            uz = 131071u - uz;
        y = (int32_t)uz - 32768;
    }
    return y;
}

static void ul_wp_osc_pro(int32_t *acc, uint32_t n, uint32_t *php, uint32_t inc,
                          const int32_t *pos, int32_t g, const ul_wp_cfg_t *cfg,
                          uint32_t *prev_php, uint16_t *zc_posp)
{
    uint32_t amt = cfg->warp_amt > 100u ? 100u : cfg->warp_amt;
    uint32_t eff_inc = (cfg->warp_mode == WP_WARP_SYNC && amt)
                     ? (uint32_t)(((uint64_t)inc * (4096u + amt * 205u)) >> 12)
                     : inc;
    uint32_t l = wt_level(eff_inc), N = 1024u >> l, sh = 22u + l;
    uint32_t off = WT_OFF[l], mask = N - 1u, i, ph = *php;
    uint32_t prev_ph = *prev_php;
    uint16_t zc_pos = *zc_posp;
    uint32_t scan = cfg->scan_mode % UL_WP_SCAN_N;
    int32_t max_pq = (int32_t)((WT_NF - 1u) << 8);

    for (i = 0; i < n; i++, ph += inc) {
        int32_t pq = clamp(pos[i], 0, max_pq);
        int32_t fi, fr, win_q15, y;
        uint32_t ph_w, k, k0, k2, k3;
        int32_t t, x0, x1, x2, x3, c1, c2, c3;

        if (scan == WP_SCAN_PPG_STEP) {
            if (((ph ^ prev_ph) & 0x80000000u) || ph < prev_ph)
                zc_pos = (uint16_t)clamp(((pq + 128) >> 8) << 8, 0, max_pq);
            pq = (int32_t)zc_pos;
            fr = 0;
        } else if (scan == WP_SCAN_ZC_MORPH) {
            if (ph < prev_ph)
                zc_pos = (uint16_t)pq;
            pq = (int32_t)zc_pos;
            fr = pq & 255;
        } else {
            fr = pq & 255;
        }
        prev_ph = ph;

        fi = pq >> 8;
        ph_w = ul_wp_warp_phase(ph, cfg->warp_mode, amt, &win_q15);
        if (win_q15 == 0)
            continue;

        k = ph_w >> sh;
        t = (int32_t)((ph_w >> (sh - 15u)) & 0x7FFFu);
        const int16_t *a = &wt_mip[fi][off];
        const int16_t *b = &wt_mip[fi < (int32_t)WT_NF - 1 ? fi + 1 : fi][off];
        k0 = (k - 1u) & mask;
        k2 = (k + 1u) & mask;
        k3 = (k + 2u) & mask;

        if (fr == 0) {
            x0 = a[k0]; x1 = a[k]; x2 = a[k2]; x3 = a[k3];
        } else {
            x0 = a[k0] + (((b[k0] - a[k0]) * fr) >> 8);
            x1 = a[k]  + (((b[k]  - a[k])  * fr) >> 8);
            x2 = a[k2] + (((b[k2] - a[k2]) * fr) >> 8);
            x3 = a[k3] + (((b[k3] - a[k3]) * fr) >> 8);
        }

        c1 = (x2 - x0) >> 1;
        c2 = x0 - ((5 * x1) >> 1) + 2 * x2 - (x3 >> 1);
        c3 = ((x3 - x0) >> 1) + ((3 * (x1 - x2)) >> 1);
        y = (int32_t)(((((int64_t)c3 * t >> 15) + c2) * t >> 15) + c1);
        y = x1 + (int32_t)(((int64_t)y * t) >> 15);
        y = ul_wp_warp_sample(y, ph, cfg->warp_mode, amt, win_q15);

        if (scan == WP_SCAN_PPG_STEP) {
            /* Subtle PPG 8-bit D/A step quantization character */
            int32_t y8 = (y >= 0 ? (y + 128) : (y - 128)) & ~255;
            y = (y + y8 * 3) >> 2;
        }
        acc[i] += mulq15(y, g);
    }
    *php = ph;
    *prev_php = prev_ph;
    *zc_posp = zc_pos;
}

static void ul_wp_sub_osc(int32_t *sub_buf, uint32_t n, uint32_t *php, uint32_t si,
                          const ul_wp_cfg_t *cfg)
{
    uint32_t i, ph = *php;
    if (cfg->scan_mode == WP_SCAN_UPPER_SUB) {
        uint32_t l = ul_wp_sub_level(si);
        uint32_t N = 128u >> l, sh = 25u + l, off = UL_WP_SUB_OFF[l], mask = N - 1u;
        int32_t pq2 = clamp((int32_t)cfg->pos2, 0, 127) * (int32_t)(WT_NF - 1u) * 256 / 127;
        int32_t fi = pq2 >> 8, fr = pq2 & 255;
        const int16_t *a = &ul_wp_sub_mip[fi][off];
        const int16_t *b = &ul_wp_sub_mip[fi < (int32_t)WT_NF - 1 ? fi + 1 : fi][off];
        for (i = 0; i < n; i++, ph += si) {
            uint32_t k0 = ph >> sh;
            uint32_t k1 = (k0 + 1u) & mask;
            int32_t t = (int32_t)((ph >> (sh - 15u)) & 0x7FFFu);
            int32_t s0 = a[k0] + (((b[k0] - a[k0]) * fr) >> 8);
            int32_t s1 = a[k1] + (((b[k1] - a[k1]) * fr) >> 8);
            sub_buf[i] = s0 + (((s1 - s0) * t) >> 15);
        }
    } else {
        for (i = 0; i < n; i++, ph += si)
            sub_buf[i] = osc_sine(ph);
    }
    *php = ph;
}

static void ul_wave_pro_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    const ul_wp_cfg_t *cfg = &ul_wp_cfg[ti];
    ul_wp_vrt_t *vrt = &ul_wp_vrt[ti][vi];
    const int16_t *p = t->p;
    int32_t acc[CTL], pos[CTL], sub_buf[CTL];
    uint32_t i, inc1 = m->inc, inc2;
    int32_t det = p[P_E2], sub = p[P_E3] * 258;
    int32_t drive = 32768 + p[P_E6] * 768, dw = p[P_E6] * 258, drv = p[P_E6];
    int32_t cut = (p[P_E4] << 8) + m->cutoff + (p[P_E7] * (v->pitch16 - 60 * 16) >> 4);
    int32_t reso = clamp(p[P_E5], 0, 127);
    int32_t p1 = clamp((p[P_E1] << 8) + m->shape - (64 << 8), 0, 127 << 8) * (int32_t)(WT_NF - 1u) / 127;
    int32_t p0 = v->s[7] < 0 || v->s[7] > (int32_t)((WT_NF - 1u) << 8) ? p1 : v->s[7];
    int32_t sv[2] = {v->s[0], v->s[1]};
    int32_t sub_fm = cfg->sub_fm > 100u ? 100 : (int32_t)cfg->sub_fm;
    int32_t sub_fm_depth = (sub_fm * (int32_t)((WT_NF - 1u) << 7)) / 100;
    int32_t sub_gain = (cfg->scan_mode == WP_SCAN_UPPER_SUB && !sub) ? 16384 : sub;
    int need_sub = (sub_gain != 0 || sub_fm > 0);
    tsvf_t flt;
    int32_t lad_a = 0, lad_k = 0;

    if (cfg->scan_mode == WP_SCAN_UPPER_SUB)
        ul_wp_sub_service(cfg->tbl2);

    if (need_sub) {
        ul_wp_sub_osc(sub_buf, n, &v->ph[2], inc1 >> 1, cfg);
    } else {
        v->ph[2] += (inc1 >> 1) * n;
    }

    for (i = 0; i < n; i++) {
        int32_t pq = p0 + (((p1 - p0) * (int32_t)i) >> CTL_LOG2);
        if (sub_fm > 0)
            pq = clamp(pq + ((sub_buf[i] * sub_fm_depth) >> 15), 0, (int32_t)((WT_NF - 1u) << 8));
        pos[i] = pq;
        acc[i] = 0;
    }

    inc2 = inc1 + (uint32_t)(((uint64_t)inc1 * (uint32_t)(det * 38)) >> 16);
    ul_wp_osc_pro(acc, n, &v->ph[0], inc1, pos, det ? 16384 : 32767, cfg, &vrt->prev_ph[0], &vrt->zc_pos[0]);
    if (det)
        ul_wp_osc_pro(acc, n, &v->ph[1], inc2, pos, 16384, cfg, &vrt->prev_ph[1], &vrt->zc_pos[1]);
    else
        v->ph[1] += inc1 * n;

    if (sub_gain) {
        for (i = 0; i < n; i++)
            acc[i] += mulq15(sub_buf[i], sub_gain) >> 1;
    }

    if (cfg->flt_mode == WP_FLT_TSVF) {
        tsvf_coef(&flt, cut, p[P_E5]);
    } else {
        int32_t c_clamped = clamp(cut, 0, 127 << 8);
        int32_t ci = c_clamped >> 8;
        int32_t g = SVF_G[ci];
        if (ci < 127)
            g += ((SVF_G[ci + 1] - g) * (c_clamped & 255)) >> 8;
        int32_t g_os = clamp(g >> 1, 12, 3400);
        lad_a = (int32_t)(((uint32_t)g_os << 15) / (4096u + (uint32_t)g_os));
        lad_k = (reso * 15800) / 127;
    }

    for (i = 0; i < n; i++) {
        int32_t s = acc[i];
        int32_t y;
        if (drv)
            s += mulq15(softclip(((s >> 2) * (drive >> 2)) >> 11) - s, dw);

        if (cfg->flt_mode == WP_FLT_PPG24) {
            int32_t in_q = clamp(s >> 1, -48000, 48000);
            int32_t step;
            for (step = 0; step < 2; step++) {
                int32_t fb = (lad_k * (vrt->lp[3] - (in_q >> 3))) >> 12;
                int32_t u = softclip(((in_q - fb) * 5) >> 2);
                vrt->lp[0] += ((u          - vrt->lp[0]) * lad_a) >> 15;
                vrt->lp[1] += ((vrt->lp[0] - vrt->lp[1]) * lad_a) >> 15;
                vrt->lp[2] += ((vrt->lp[1] - vrt->lp[2]) * lad_a) >> 15;
                vrt->lp[3] += ((vrt->lp[2] - vrt->lp[3]) * lad_a) >> 15;
            }
            y = clamp(vrt->lp[3], -32767, 32767);
        } else if (cfg->flt_mode == WP_FLT_DIODE) {
            int32_t in_q = clamp(s >> 1, -48000, 48000);
            int32_t step;
            for (step = 0; step < 2; step++) {
                int32_t fb = (lad_k * vrt->lp[3]) >> 12;
                int32_t diff = in_q - fb;
                int32_t u = diff > 0 ? softclip((diff * 3) >> 1) : softclip(diff + (diff >> 3));
                vrt->lp[0] += ((u          - vrt->lp[0]) * lad_a) >> 15;
                vrt->lp[1] += ((vrt->lp[0] - vrt->lp[1]) * lad_a) >> 15;
                vrt->lp[2] += ((vrt->lp[1] - vrt->lp[2]) * lad_a) >> 15;
                vrt->lp[3] += ((vrt->lp[2] - vrt->lp[3]) * lad_a) >> 15;
            }
            y = clamp((vrt->lp[2] >> 2) + ((vrt->lp[3] * 3) >> 2), -32767, 32767);
        } else {
            y = tsvf_lp(&flt, s >> 1, &sv[0], &sv[1]);
            int32_t a = y < 0 ? -y : y;
            if (a > 16000) {
                a = 16000 + (softclip((a - 16000) * 2) >> 1);
                y = y < 0 ? -a : a;
            }
        }
        s = y << 1;
        out[i] += VOICE_OUT(s, amp_at(m, i), 1);
    }

    v->s[0] = sv[0];
    v->s[1] = sv[1];
    v->s[7] = p1;
}

/* ---------------------------------------------------------------------------
 * ED_CRV op 107 SysEx handler:
 *   [107, sub(0=get, 1=set, 2=reset, 3=info), trk, scan, warp, w_amt, flt, tbl2, sub_fm, pos2]
 * --------------------------------------------------------------------------- */
static int ul_wave_pro_sysex_exec(uint32_t op, const uint8_t *d, uint32_t len,
                                  uint8_t *out, uint32_t max_out, uint32_t *out_len)
{
    uint32_t sub, ti, pos = 0u;
    ul_wp_cfg_t *c;
    if (op != 107u)
        return 0;
    ul_wave_pro_ensure_defaults();
    if (len > 0u && d && d[0] == 107u) {
        d++;
        len--;
    }
    sub = (len >= 1u && d) ? d[0] : 0u;
    ti = (len >= 2u && d) ? (d[1] % NTRK) : (song.sel % NTRK);
    c = &ul_wp_cfg[ti];

    if (sub == 1u && len >= 6u) {
        c->scan_mode = (uint8_t)((d[2] & 127u) % UL_WP_SCAN_N);
        c->warp_mode = (uint8_t)((d[3] & 127u) % UL_WP_WARP_N);
        c->warp_amt  = (uint8_t)clamp((int32_t)(d[4] & 127u), 0, 100);
        c->flt_mode  = (uint8_t)((d[5] & 127u) % UL_WP_FLT_N);
        if (len >= 7u) c->tbl2   = (uint8_t)((d[6] & 127u) % WT_NALL);
        if (len >= 8u) c->sub_fm = (uint8_t)clamp((int32_t)(d[7] & 127u), 0, 100);
        if (len >= 9u) c->pos2   = (uint8_t)clamp((int32_t)(d[8] & 127u), 0, 127);
        ul_wp_last_preset_p1[ti] = (uint8_t)(trk[ti].preset + 1u);
        ul_wp_ui_dirty = 1u;
    } else if (sub == 2u) {
        memset(c, 0, sizeof *c);
        ul_wp_last_preset_p1[ti] = (uint8_t)(trk[ti].preset + 1u);
        ul_wp_ui_dirty = 1u;
    }

    if (sub == 3u) {
        uint8_t rep[10] = {
            107u, 3u, (uint8_t)ti, (uint8_t)WT_NALL, (uint8_t)WT_NFACTORY,
            (uint8_t)UL_WP_NTABLES,
#ifdef WAVE_NPRESETS
            (uint8_t)WAVE_NPRESETS, (uint8_t)WAVE_LEGACY_NPRESETS,
#else
            13u, 13u,
#endif
            (uint8_t)(ul_wp_sub_pg[ti] & 1u), 0u
        };
        uint32_t k;
        for (k = 0; k < 9u && pos < max_out; k++)
            out[pos++] = rep[k];
    } else {
        uint8_t rep[11] = {
            107u, (uint8_t)ti,
            (uint8_t)(c->scan_mode % UL_WP_SCAN_N),
            (uint8_t)(c->warp_mode % UL_WP_WARP_N),
            (uint8_t)clamp((int32_t)c->warp_amt, 0, 100),
            (uint8_t)(c->flt_mode % UL_WP_FLT_N),
            (uint8_t)(c->tbl2 % WT_NALL),
            (uint8_t)clamp((int32_t)c->sub_fm, 0, 100),
            (uint8_t)clamp((int32_t)c->pos2, 0, 127),
            (uint8_t)((uint32_t)clamp(trk[ti].p[P_E0], 0, (int32_t)WT_NALL - 1)),
            (uint8_t)clamp(trk[ti].p[P_E1], 0, 127)
        };
        uint32_t k;
        for (k = 0; k < 11u && pos < max_out; k++)
            out[pos++] = rep[k];
    }

    ul_wp_syx_len = (uint8_t)(pos < sizeof ul_wp_syx_rep ? pos : sizeof ul_wp_syx_rep);
    for (uint32_t k = 0; k < ul_wp_syx_len; k++)
        ul_wp_syx_rep[k] = out[k];
    if (out_len)
        *out_len = pos;
    return 1;
}

static int ul_wave_pro_sysex_emit(uint32_t op, const uint8_t *d, uint32_t len,
                                  void (*emit)(uint32_t))
{
    uint8_t buf[32];
    uint32_t n = 0u, i;
    if (!ul_wave_pro_sysex_exec(op, d, len, buf, sizeof buf, &n))
        return 0;
    if (emit) {
        for (i = 0u; i < n; i++)
            emit((uint32_t)buf[i]);
    }
    return 1;
}

#endif /* UL_WAVE_PRO_DSP_DONE */

/* ---------------------------------------------------------------------------
 * Deep UI (WAVE+, GR_WAVE_PRO) + 3D Waterfall Stack + 16-Bar Harmonic Analyzer
 * --------------------------------------------------------------------------- */
#if defined(T_SURF) && !defined(UL_WAVE_PRO_DSP_ONLY) && !defined(UL_WAVE_PRO_UI_DONE)
#define UL_WAVE_PRO_UI_DONE

#ifndef UL_WAVE_PRO_PAGES_IN_PARAMS
#ifndef GR_WAVE_PRO
#define GR_WAVE_PRO 120u
#endif
#endif

static const char *const N_WP_SCAN[UL_WP_SCAN_N] = {"SMOOTH", "PPGSTP", "ZCMRP", "UP+SUB"};
static const char *const N_WP_WARP[UL_WP_WARP_N] = {"NONE", "FORMNT", "PDKNEE", "PWMWRP", "FOLD", "SYNC"};
static const char *const N_WP_FLT[UL_WP_FLT_N]   = {"TSVF", "PPG24", "DIODE"};

static int ul_wave_pro_ui_page(uint32_t g)
{
    return g == GR_WAVE_PRO;
}

static int ul_wave_pro_ui_visible(uint32_t g, uint32_t eng)
{
    return g == GR_WAVE_PRO && (eng % NENGINES) == ENGI_WAVE;
}

static uint32_t ul_wave_pro_ui_sig(uint32_t ti)
{
    uint32_t t = ti % NTRK;
    const ul_wp_cfg_t *c = &ul_wp_cfg[t];
    const uint8_t *raw = (const uint8_t *)c;
    uint32_t h = 2166136261u, i;
    for (i = 0; i < (uint32_t)sizeof(*c); i++)
        h = (h ^ raw[i]) * 16777619u;
    h ^= ((uint32_t)ul_wp_sub_pg[t] << 24) ^
         ((uint32_t)(uint16_t)trk[t].p[P_E0] << 8) ^
         ((uint32_t)(uint16_t)trk[t].p[P_E1] << 16) ^
         ((uint32_t)(uint16_t)trk[t].p[P_E5] << 4) ^
         (uint32_t)trk[t].eng_req;
    return h;
}

static int ul_wave_pro_ui_card(uint32_t g, uint32_t c, const char **lb, char *val, const char **unit, int32_t *ratio)
{
    uint32_t ti = song.sel % NTRK;
    const ul_wp_cfg_t *cfg = &ul_wp_cfg[ti];
    uint32_t sub = ul_wp_sub_pg[ti] & 1u;
    if (g != GR_WAVE_PRO)
        return 0;
    *lb = "";
    *unit = "";
    *ratio = -1;
    val[0] = 0;
    c &= 3u;

    if (!sub) {
        if (c == 0u) {
            uint32_t s = cfg->scan_mode % UL_WP_SCAN_N;
            *lb = "SCAN";
            str_cpy(val, N_WP_SCAN[s], 7);
            *ratio = (int32_t)s * 1000 / (int32_t)(UL_WP_SCAN_N - 1u);
            return s != 0u;
        }
        if (c == 1u) {
            uint32_t w = cfg->warp_mode % UL_WP_WARP_N;
            *lb = "WARP";
            str_cpy(val, N_WP_WARP[w], 7);
            *ratio = (int32_t)w * 1000 / (int32_t)(UL_WP_WARP_N - 1u);
            return w != 0u;
        }
        if (c == 2u) {
            int32_t amt = clamp((int32_t)cfg->warp_amt, 0, 100);
            *lb = "W.AMT";
            fmt_int(val, amt);
            *unit = "%";
            *ratio = amt * 10;
            return cfg->warp_mode != 0u && amt > 0;
        }
        {
            uint32_t f = cfg->flt_mode % UL_WP_FLT_N;
            *lb = "FLT";
            str_cpy(val, N_WP_FLT[f], 7);
            *ratio = (int32_t)f * 1000 / (int32_t)(UL_WP_FLT_N - 1u);
            return f != 0u;
        }
    } else {
        if (c == 0u) {
            uint32_t t2 = cfg->tbl2 % WT_NALL;
            *lb = "TBL2";
            str_cpy(val, WT_ALL_NAMES[t2], 7);
            *ratio = (int32_t)t2 * 1000 / (int32_t)(WT_NALL - 1u);
            return cfg->scan_mode == WP_SCAN_UPPER_SUB;
        }
        if (c == 1u) {
            int32_t fm = clamp((int32_t)cfg->sub_fm, 0, 100);
            *lb = "SUBFM";
            fmt_int(val, fm);
            *unit = "%";
            *ratio = fm * 10;
            return fm > 0;
        }
        if (c == 2u) {
            int32_t p2 = clamp((int32_t)cfg->pos2, 0, 127);
            *lb = "POS2";
            fmt_int(val, (p2 * 100 + 63) / 127);
            *unit = "%";
            *ratio = p2 * 1000 / 127;
            return cfg->scan_mode == WP_SCAN_UPPER_SUB && p2 > 0;
        }
        {
            uint32_t tb = (uint32_t)clamp(TSEL->p[P_E0], 0, (int32_t)WT_NALL - 1);
            *lb = "TABL";
            str_cpy(val, WT_ALL_NAMES[tb], 7);
            *ratio = (int32_t)tb * 1000 / (int32_t)(WT_NALL - 1u);
            return 1;
        }
    }
}

static void ul_wave_pro_ui_knob(uint32_t g, uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_wp_cfg_t *cfg = &ul_wp_cfg[ti];
    int32_t dir = s > 0 ? 1 : -1;
    int32_t step = (s > 1 || s < -1) ? s * 4 : s * 2;
    if (g != GR_WAVE_PRO || !s)
        return;
    c &= 3u;
    ul_wp_last_preset_p1[ti] = (uint8_t)(trk[ti].preset + 1u);

    if (!(ul_wp_sub_pg[ti] & 1u)) {
        if (c == 0u)      cfg->scan_mode = (uint8_t)((cfg->scan_mode + UL_WP_SCAN_N + dir) % UL_WP_SCAN_N);
        else if (c == 1u) cfg->warp_mode = (uint8_t)((cfg->warp_mode + UL_WP_WARP_N + dir) % UL_WP_WARP_N);
        else if (c == 2u) cfg->warp_amt  = (uint8_t)clamp((int32_t)cfg->warp_amt + step, 0, 100);
        else              cfg->flt_mode  = (uint8_t)((cfg->flt_mode + UL_WP_FLT_N + dir) % UL_WP_FLT_N);
    } else {
        if (c == 0u)      cfg->tbl2   = (uint8_t)((cfg->tbl2 + WT_NALL + dir) % WT_NALL);
        else if (c == 1u) cfg->sub_fm = (uint8_t)clamp((int32_t)cfg->sub_fm + step, 0, 100);
        else if (c == 2u) cfg->pos2   = (uint8_t)clamp((int32_t)cfg->pos2 + step, 0, 127);
        else              TSEL->p[P_E0] = (int16_t)clamp((int32_t)TSEL->p[P_E0] + dir, 0, (int32_t)WT_NALL - 1);
    }
    ui.force = 1;
}

static void ul_wave_pro_glo_knob(uint32_t c, int32_t s)
{
    uint32_t ti = song.sel % NTRK;
    ul_wp_cfg_t *cfg = &ul_wp_cfg[ti];
    int32_t dir = s > 0 ? 1 : -1;
    int32_t step = (s > 1 || s < -1) ? s * 4 : s * 2;
    if (!s)
        return;
    c &= 3u;
    ul_wp_last_preset_p1[ti] = (uint8_t)(trk[ti].preset + 1u);
    if (c == 0u)      cfg->tbl2   = (uint8_t)((cfg->tbl2 + WT_NALL + dir) % WT_NALL);
    else if (c == 1u) cfg->sub_fm = (uint8_t)clamp((int32_t)cfg->sub_fm + step, 0, 100);
    else if (c == 2u) cfg->pos2   = (uint8_t)clamp((int32_t)cfg->pos2 + step, 0, 127);
    else              cfg->scan_mode = (uint8_t)((cfg->scan_mode + UL_WP_SCAN_N + dir) % UL_WP_SCAN_N);
    ui.force = 1;
}

static int32_t ul_wp_eval_preview_sample(uint32_t table, uint32_t fi, uint32_t ph, const ul_wp_cfg_t *cfg)
{
    uint32_t amt = cfg->warp_amt > 100u ? 100u : cfg->warp_amt;
    int32_t win_q15 = 32767;
    uint32_t ph_w = ul_wp_warp_phase(ph, cfg->warp_mode, amt, &win_q15);
    int32_t y = 0;

    if (win_q15 > 0) {
        if (wt_have == (int32_t)(table % WT_NALL)) {
            uint32_t k0 = (ph_w >> 22) & 1023u;
            uint32_t k1 = (k0 + 1u) & 1023u;
            int32_t t = (int32_t)((ph_w >> 7) & 0x7FFFu);
            const int16_t *w = wt_mip[fi % WT_NF];
            y = w[k0] + (((w[k1] - w[k0]) * t) >> 15);
        } else {
            uint32_t nh_max = WT_NH, h;
            const int16_t (*sp)[2] = wt_spec_ex(table, fi % WT_NF, &nh_max);
            uint32_t h_use = nh_max < 16u ? nh_max : 16u;
            int32_t acc = 0;
            for (h = 0; h < h_use; h++) {
                uint32_t hp = ph_w * (h + 1u);
                int32_t s = osc_sine(hp);
                int32_t c = osc_sine(hp + 0x40000000u);
                acc += ((int32_t)sp[h][0] * c + (int32_t)sp[h][1] * s) >> 15;
            }
            y = clamp(acc, -32767, 32767);
        }
    }
    y = ul_wp_warp_sample(y, ph, cfg->warp_mode, amt, win_q15);
    if ((cfg->scan_mode % UL_WP_SCAN_N) == WP_SCAN_PPG_STEP) {
        int32_t y8 = (y >= 0 ? (y + 128) : (y - 128)) & ~255;
        y = (y + y8 * 3) >> 2;
    }
    return y;
}

static void ul_wave_pro_ui_graph(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK;
    const track_t *t = &trk[ti];
    const ul_wp_cfg_t *cfg = &ul_wp_cfg[ti];
    int32_t h = (int32_t)(cv_h ? cv_h : graph_h());
    int32_t wide = (h >= 180);
    uint32_t table = (uint32_t)clamp(t->p[P_E0], 0, (int32_t)WT_NALL - 1);
    int32_t pos = clamp(t->p[P_E1], 0, 127);
    uint32_t act_f = (uint32_t)((pos * (int32_t)(WT_NF - 1u) + 63) / 127);
    uint16_t tc = T_TRK(ti);
    char b[36], num[8];
    uint32_t i, s;
    (void)c;
    if (g != GR_WAVE_PRO)
        return;
    cv_oy = 0;

    /* Header: Table index/name + Active Scan/Filter badge */
    b[0] = '#';
    b[1] = (char)('0' + (table / 10u));
    b[2] = (char)('0' + (table % 10u));
    b[3] = ' ';
    str_cpy(b + 4, WT_ALL_NAMES[table], sizeof b - 4);
    cv_text_on(10, 4, &AF_S, b, tc, T_SURF);

    str_cpy(b, N_WP_SCAN[cfg->scan_mode % UL_WP_SCAN_N], sizeof b);
    cv_text_r(230, 4, &AF_S, b, cfg->scan_mode ? T_ACCENT : T_MID, T_SURF);

    if (wide) {
        /* Top box: 3D Waterfall Stack (7 stacked perspective wavetable slices) */
        int32_t wf_x = 10, wf_y = 22, wf_w = 220, wf_h = 92;
        cv_rrect(wf_x, wf_y, wf_w, wf_h, 4, T_BG, T_SURF);
        cv_text_on(wf_x + 6, wf_y + 3, &AF_S, "3D WATERFALL", T_DIM, T_BG);
        for (s = 0; s < 7u; s++) {
            uint32_t f_idx = (s * (WT_NF - 1u)) / 6u;
            int is_sel = (f_idx == act_f) || (s == (uint32_t)((pos * 6 + 63) / 127));
            int32_t sx0 = wf_x + 12 + (int32_t)(6u - s) * 5;
            int32_t sw = wf_w - 24 - (int32_t)(6u - s) * 6;
            int32_t base_y = wf_y + 24 + (int32_t)s * 10;
            int32_t px_prev = sx0, py_prev = base_y;
            uint16_t col = is_sel ? T_ACCENT : ux_mix(T_DIM, tc, (int32_t)(25u + s * 10u));
            for (i = 0; i <= 28u; i++) {
                uint32_t ph = (uint32_t)(((uint64_t)i << 32) / 28u);
                int32_t yv = ul_wp_eval_preview_sample(table, f_idx, ph, cfg);
                int32_t px = sx0 + (int32_t)(i * (uint32_t)sw / 28u);
                int32_t py = clamp(base_y - (yv * 9) / 32768, wf_y + 14, wf_y + wf_h - 4);
                if (i > 0u)
                    cv_line(px_prev, py_prev, px, py, col);
                px_prev = px;
                py_prev = py;
            }
        }

        /* Bottom box: Active Wave Slice w/ Warp + PPG Step preview */
        int32_t sl_x = 10, sl_y = 120, sl_w = 220, sl_h = 84;
        int32_t mid_y = sl_y + sl_h / 2 + 4;
        int32_t px_prev = sl_x + 8, py_prev = mid_y;
        cv_rrect(sl_x, sl_y, sl_w, sl_h, 4, T_BG, T_SURF);
        str_cpy(b, "SLICE F", sizeof b);
        fmt_int(num, (int32_t)act_f + 1);
        str_cpy(b + 7, num, sizeof b - 7);
        cv_text_on(sl_x + 6, sl_y + 3, &AF_S, b, T_TEXT, T_BG);
        if (cfg->warp_mode && cfg->warp_amt) {
            str_cpy(b, N_WP_WARP[cfg->warp_mode % UL_WP_WARP_N], sizeof b);
            str_cpy(b + str_len(b), " ", sizeof b - str_len(b));
            fmt_int(num, cfg->warp_amt);
            str_cpy(b + str_len(b), num, sizeof b - str_len(b));
            str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
        } else {
            str_cpy(b, "POS ", sizeof b);
            fmt_int(num, (pos * 100 + 63) / 127);
            str_cpy(b + 4, num, sizeof b - 4);
            str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
        }
        cv_text_r(sl_x + sl_w - 6, sl_y + 3, &AF_S, b, T_THEME, T_BG);
        cv_line(sl_x + 6, mid_y, sl_x + sl_w - 6, mid_y, T_RAISE);
        for (i = 0; i <= 52u; i++) {
            uint32_t ph = (uint32_t)(((uint64_t)i << 32) / 52u);
            int32_t yv = ul_wp_eval_preview_sample(table, act_f, ph, cfg);
            int32_t px = sl_x + 8 + (int32_t)(i * (uint32_t)(sl_w - 16) / 52u);
            int32_t py = clamp(mid_y - (yv * 28) / 32768, sl_y + 18, sl_y + sl_h - 4);
            if (i > 0u)
                cv_line_t(px_prev, py_prev, px, py, tc, 2);
            px_prev = px;
            py_prev = py;
        }
        cv_text_on(10, h - 18, &AF_S, "DRAG X:POS Y:WARP | TAP:PAGE", T_DIM, T_SURF);
    } else {
        /* Compact 240x120 Wave Slice view */
        int32_t sl_x = 10, sl_y = 22, sl_w = 220, sl_h = h - 26;
        int32_t mid_y = sl_y + sl_h / 2;
        int32_t px_prev = sl_x + 6, py_prev = mid_y;
        cv_rrect(sl_x, sl_y, sl_w, sl_h, 4, T_BG, T_SURF);
        cv_line(sl_x + 6, mid_y, sl_x + sl_w - 6, mid_y, T_RAISE);
        for (i = 0; i <= 48u; i++) {
            uint32_t ph = (uint32_t)(((uint64_t)i << 32) / 48u);
            int32_t yv = ul_wp_eval_preview_sample(table, act_f, ph, cfg);
            int32_t px = sl_x + 6 + (int32_t)(i * (uint32_t)(sl_w - 12) / 48u);
            int32_t py = clamp(mid_y - (yv * (sl_h / 2 - 6)) / 32768, sl_y + 4, sl_y + sl_h - 4);
            if (i > 0u)
                cv_line_t(px_prev, py_prev, px, py, tc, 2);
            px_prev = px;
            py_prev = py;
        }
    }
}

static void ul_wave_pro_ui_graph_right(uint32_t g, uint32_t c)
{
    uint32_t ti = song.sel % NTRK;
    const track_t *t = &trk[ti];
    const ul_wp_cfg_t *cfg = &ul_wp_cfg[ti];
    int32_t h = (int32_t)(cv_h ? cv_h : graph_h());
    uint32_t table = (uint32_t)clamp(t->p[P_E0], 0, (int32_t)WT_NALL - 1);
    int32_t pos = clamp(t->p[P_E1], 0, 127);
    uint32_t act_f = (uint32_t)((pos * (int32_t)(WT_NF - 1u) + 63) / 127);
    uint32_t sub = ul_wp_sub_pg[ti] & 1u;
    uint32_t nh_max = WT_NH, k;
    const int16_t (*sp)[2] = wt_spec_ex(table, act_f, &nh_max);
    char b[36], num[8];
    (void)c;
    if (g != GR_WAVE_PRO)
        return;
    cv_oy = 0;
    cv_bg = T_SURF;

    cv_text_on(10, 5, &AF_S, "16-HARM SPECTRUM", T_THEME, T_SURF);
    cv_text_r(228, 5, &AF_S, N_WP_FLT[cfg->flt_mode % UL_WP_FLT_N], cfg->flt_mode ? T_ACCENT : T_MID, T_SURF);
    cv_rect(10, 22, 220, 1, T_RAISE);

    /* 16-bar Harmonic Analyzer Box */
    {
        int32_t hx = 10, hy = 27, hw = 220, hh = (h >= 200) ? 94 : clamp(h - 40, 44, 94);
        cv_rrect(hx, hy, hw, hh, 4, T_BG, T_SURF);
        for (k = 0; k < 16u; k++) {
            int32_t re = (k < nh_max && sp) ? sp[k][0] : 0;
            int32_t im = (k < nh_max && sp) ? sp[k][1] : 0;
            int32_t are = re < 0 ? -re : re;
            int32_t aim = im < 0 ? -im : im;
            int32_t mag = (are > aim) ? (are + (aim >> 1)) : (aim + (are >> 1));
            int32_t bh = clamp((mag * (hh - 14)) / 28000, 2, hh - 14);
            int32_t bx = hx + 8 + (int32_t)k * 13;
            int32_t by = hy + hh - 6 - bh;
            uint16_t bcol = (k == 0u) ? T_ACCENT : ((k & 1u) ? T_THEME : T_TRK(ti));
            cv_rect(bx, by, 9, bh, bcol);
        }
    }

    /* Secondary Parameter Status Cards (TBL2, SUBFM, POS2) */
    if (h >= 200) {
        int32_t ry = 127;
        cv_rrect(10, ry, 220, 24, 3, T_BG, T_SURF);
        cv_text_on(16, ry + 5, &AF_S, "TBL2:", T_MID, T_BG);
        cv_text_on(56, ry + 5, &AF_S, WT_ALL_NAMES[cfg->tbl2 % WT_NALL],
                   cfg->scan_mode == WP_SCAN_UPPER_SUB ? T_ACCENT : T_TEXT, T_BG);
        str_cpy(b, "P2:", sizeof b);
        fmt_int(num, ((int32_t)cfg->pos2 * 100 + 63) / 127);
        str_cpy(b + 3, num, sizeof b - 3);
        str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
        cv_text_r(224, ry + 5, &AF_S, b, cfg->scan_mode == WP_SCAN_UPPER_SUB ? T_ACCENT : T_DIM, T_BG);

        ry += 28;
        cv_rrect(10, ry, 220, 24, 3, T_BG, T_SURF);
        cv_text_on(16, ry + 5, &AF_S, "SUB>POS FM", cfg->sub_fm ? T_TEXT : T_MID, T_BG);
        cv_rrect(102, ry + 8, 84, 8, 2, T_RAISE, T_BG);
        if (cfg->sub_fm)
            cv_rrect(102, ry + 8, clamp((int32_t)cfg->sub_fm * 84 / 100, 3, 84), 8, 2, T_ACCENT, T_RAISE);
        fmt_int(b, cfg->sub_fm);
        str_cpy(b + str_len(b), "%", sizeof b - str_len(b));
        cv_text_r(224, ry + 5, &AF_S, b, cfg->sub_fm ? T_ACCENT : T_DIM, T_BG);

        ry += 28;
        cv_rrect(10, ry, 220, 24, 3, T_BG, T_SURF);
        cv_text_on(16, ry + 5, &AF_S, "WARP:", T_MID, T_BG);
        cv_text_on(58, ry + 5, &AF_S, N_WP_WARP[cfg->warp_mode % UL_WP_WARP_N],
                   cfg->warp_mode ? T_THEME : T_DIM, T_BG);
        cv_text_r(224, ry + 5, &AF_S, N_WP_FLT[cfg->flt_mode % UL_WP_FLT_N],
                  cfg->flt_mode ? T_ACCENT : T_TEXT, T_BG);

        if (h >= 232) {
            cv_rrect(10, h - 22, 92, 18, 3, sub ? T_ACCENT : T_RAISE, T_SURF);
            cv_text_in(12, h - 20, 88, &AF_S, sub ? "PAGE 2/2" : "PAGE 1/2",
                       sub ? T_INK : T_TEXT, sub ? T_ACCENT : T_RAISE);
            cv_text_r(228, h - 20, &AF_S, "GLO+K: TBL2/FM", T_DIM, T_SURF);
        }
    }
}

static int ul_wave_pro_touch(int32_t rx, int32_t ry, int32_t gw, int32_t gh)
{
    uint32_t ti = song.sel % NTRK;
    ul_wp_cfg_t *cfg = &ul_wp_cfg[ti];
    if (gw <= 0 || gh <= 0 || rx < 0 || rx >= gw || ry < 0 || ry >= gh)
        return 0;

    ul_wp_last_preset_p1[ti] = (uint8_t)(trk[ti].preset + 1u);

    /* Right panel in 480-wide mode: page flip pill or SUBFM / TBL2 controls */
    if (gw >= 360 && rx >= 240) {
        int32_t lx = rx - 240;
        if (gh >= 232 && ry >= gh - 24 && lx < 110) {
            ul_wp_sub_pg[ti] ^= 1u;
            ui.force = 1;
            return 1;
        }
        if (ry >= 155 && ry < 182 && lx >= 96 && lx <= 220) {
            cfg->sub_fm = (uint8_t)clamp((lx - 102) * 100 / 84, 0, 100);
            ui.force = 1;
            return 1;
        }
        if (ry >= 183 && ry < 210) {
            cfg->warp_mode = (uint8_t)((cfg->warp_mode + 1u) % UL_WP_WARP_N);
            ui.force = 1;
            return 1;
        }
        return 1;
    }

    /* Left/main graph area: scrub POS horizontally, WARP AMT vertically */
    {
        int32_t area_w = (gw >= 360) ? 240 : gw;
        int32_t pos = clamp(((rx - 10) * 127) / (area_w > 20 ? area_w - 20 : area_w), 0, 127);
        int32_t wamt = clamp(((gh - 20 - ry) * 100) / (gh > 40 ? gh - 40 : gh), 0, 100);
        trk[ti].p[P_E1] = (int16_t)pos;
        cfg->warp_amt = (uint8_t)wamt;
        if (cfg->warp_mode == WP_WARP_NONE && wamt > 5)
            cfg->warp_mode = WP_WARP_FORMANT;
        ui.force = 1;
        return 1;
    }
}

static int ul_wave_pro_ui_touch(uint32_t g, int32_t kind, int32_t x, int32_t y)
{
    int32_t gx = (int32_t)ul_lay.graph_x;
    int32_t gy = (int32_t)ul_lay.graph_y;
    int32_t gw = (int32_t)(ul_lay.graph_w ? ul_lay.graph_w : 240u);
    int32_t gh = (int32_t)(ul_lay.graph_h ? ul_lay.graph_h : graph_h());
    if (g != GR_WAVE_PRO)
        return 0;
    if (kind == 2) {
        ui.force = 1;
        return 1;
    }
    return ul_wave_pro_touch(x - gx, y - gy, gw, gh);
}

#endif /* T_SURF && !UL_WAVE_PRO_DSP_ONLY && !UL_WAVE_PRO_UI_DONE */
