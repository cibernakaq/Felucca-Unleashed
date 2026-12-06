/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Unit & Audio Sanity Test Suite for Wave 4 Track 4A:
 *   ENG_VAPRO ("VA PRO", ENGI_VAPRO = 56u) + ul_vapro_wdf.h + ED_CRV op 106u
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#define __attribute__(x)
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "felucca_tables.h"
#include "../firmware/bsp/chip/libc.c"
#undef memset
#undef memcpy
#undef memcmp

#include "../firmware/src/core.h"
#include "../firmware/engines/src/dsp.c"
#include "../firmware/src/unleashed/unleashed_dsp.h"
#include "../firmware/src/unleashed/lote18/eng_vapro.c"

static uint32_t g_pass = 0u, g_fail = 0u;

static void check(const char *name, int ok)
{
    if (ok) {
        g_pass++;
    } else {
        g_fail++;
        printf("FAIL: %s\n", name);
    }
}

/* Minimal faithful Felucca ADSR + vmod_t runner matching voice.c */
static void host_init_track(uint32_t ti, const preset_t *pr)
{
    track_t *t = &trk[ti];
    uint32_t i;
    memset(t, 0, sizeof *t);
    t->p[P_LEVEL] = 100;
    t->p[P_PAN]   = 0;
    t->p[P_FTYPE] = 0;
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = pr->e[i];
    t->p[P_ATK]    = pr->env[0];
    t->p[P_DEC]    = pr->env[1];
    t->p[P_SUS]    = pr->env[2];
    t->p[P_REL]    = pr->env[3];
    t->p[P_ED_FLT] = pr->fenv;
    t->p[P_VOICE]  = pr->mono ? V_LEGATO : V_POLY;
}

static void host_start_voice(track_t *t, uint32_t vi, uint8_t note, uint8_t vel, uint32_t age)
{
    voice_t *v = &t->v[vi];
    memset(v, 0, sizeof *v);
    v->note = note;
    v->vel  = vel;
    v->gate = 1u;
    v->active = 1u;
    v->stage = 1u;
    v->env = 0;
    v->env_out = 0;
    v->pitch16 = (int32_t)note * 16;
    v->pitch_cur = v->pitch16;
    v->age = age;
    ENG_VAPRO.note_on(t, v);
}

static void host_step_env(track_t *t, voice_t *v, vmod_t *m)
{
    int32_t sus = (int32_t)t->p[P_SUS] << 17;
    if (!v->active) {
        m->amp0 = m->amp1 = 0;
        m->envq15 = 0;
        return;
    }
    switch (v->stage) {
    case 1:
        v->env += (int32_t)ENV_LIN[t->p[P_ATK] & 127];
        if (v->env >= (1 << 24)) {
            v->env = 1 << 24;
            v->stage = 2;
        }
        break;
    case 2:
        v->env += mulq16(sus - v->env, ENV_EXP[t->p[P_DEC] & 127]);
        break;
    case 3:
        v->env -= mulq16(v->env, ENV_EXP[t->p[P_REL] & 127]);
        if (v->env < (1 << 12)) {
            v->env = 0;
            v->stage = 0;
            v->active = 0;
        }
        break;
    default:
        v->env = 0;
        break;
    }
    int32_t envq15 = v->env >> 9;
    m->envq15 = envq15;
    m->amp0 = v->env_out;
    m->amp1 = mulq15(envq15, (int32_t)v->vel * 258);
    v->env_out = m->amp1;
    m->pitch16 = clamp(v->pitch_cur, 0, 2047);
    m->inc = pitch_inc((uint32_t)m->pitch16);
    m->fine = v->fine;
    m->cutoff = (envq15 * t->p[P_ED_FLT]) >> 7;
    m->shape = (64 << 8);
}

static void render_voice_blocks(track_t *t, uint32_t vi, float *dst, uint32_t nblocks)
{
    uint32_t b, i;
    int32_t blk[CTL];
    for (b = 0; b < nblocks; b++) {
        vmod_t m;
        memset(&m, 0, sizeof m);
        host_step_env(t, &t->v[vi], &m);
        memset(blk, 0, sizeof blk);
        if (t->v[vi].active || m.amp0 > 0)
            ENG_VAPRO.render(t, &t->v[vi], blk, CTL, &m);
        for (i = 0; i < CTL; i++)
            dst[b * CTL + i] = (float)blk[i] * (1.0f / 32768.0f);
    }
}

/* 1. Engine Descriptor & Config Defaults */
static void test_metadata(void)
{
    printf("=== 1. Engine Metadata & Defaults ===\n");
    check("ENG_VAPRO name == VA PRO", strcmp(ENG_VAPRO.name, "VA PRO") == 0);
    check("ENG_VAPRO poly == 16", ENG_VAPRO.poly == 16u);
    check("ENG_VAPRO npresets == 36", ENG_VAPRO.npresets == 36u);
    check("ENG_VAPRO hooks non-null", ENG_VAPRO.note_on != NULL && ENG_VAPRO.render != NULL);
    check("ENG_VAPRO edit[4] == CUT", strcmp(ENG_VAPRO.edit[4].label, "CUT") == 0);
    check("ENG_VAPRO edit[5] == RES", strcmp(ENG_VAPRO.edit[5].label, "RES") == 0);
    check("ENG_VAPRO edit[7] == MODEL", strcmp(ENG_VAPRO.edit[7].label, "MODEL") == 0);
    ul_vapro_ensure_defaults();
    check("ul_vapro_cfg[0] initialized", ul_vapro_cfg[0].inited == 1u && ul_vapro_cfg[0].wdf_bias == 64u);
}

/* 2. All 5 WDF Filter Models: Stability, Diversity, LP/BP/HP, Corner Stress */
static void test_wdf_models(void)
{
    printf("=== 2. All 5 WDF Filter Models ===\n");
    enum { NBLK = 400, NSMP = NBLK * CTL };
    static float buf[VP_FLT_N][NSMP];
    uint32_t m1, m2, i;

    for (m1 = 0; m1 < VP_FLT_N; m1++) {
        preset_t pr = VAPRO_PRESETS[0];
        pr.e[4] = 48; /* CUT */
        pr.e[5] = 74; /* RES */
        pr.e[6] = 52; /* DRIVE */
        pr.e[7] = (int8_t)m1;
        memset(ul_vapro_cfg, 0, sizeof ul_vapro_cfg);
        memset(vp_rt, 0, sizeof vp_rt);
        host_init_track(0, &pr);
        host_start_voice(&trk[0], 0, 48, 100, 1u);
        render_voice_blocks(&trk[0], 0, buf[m1], NBLK);

        double sum = 0.0, sq = 0.0;
        float pk = 0.0f;
        int nan_cnt = 0;
        for (i = 0; i < NSMP; i++) {
            float x = buf[m1][i];
            if (!isfinite(x)) nan_cnt++;
            float ax = fabsf(x);
            if (ax > pk) pk = ax;
            sum += x;
            sq += (double)x * (double)x;
        }
        float rms = (float)sqrt(sq / NSMP);
        float dc  = (float)(sum / NSMP);
        printf("  Model %u (%-8s): rms=%.4f peak=%.4f dc=%.5f nan=%d\n",
               m1, N_VAPRO_FULL[m1], rms, pk, dc, nan_cnt);
        check("model finite", nan_cnt == 0);
        check("model audible rms", rms > 0.04f && rms < 0.45f);
        check("model bounded peak", pk <= 0.85f);
        check("model low DC", fabsf(dc) < 0.005f);
    }

    /* Verify all 5 models are pairwise distinct */
    for (m1 = 0; m1 < VP_FLT_N; m1++) {
        for (m2 = m1 + 1u; m2 < VP_FLT_N; m2++) {
            double dsq = 0.0;
            for (i = 0; i < NSMP; i++) {
                double d = (double)buf[m1][i] - (double)buf[m2][i];
                dsq += d * d;
            }
            float dr = (float)sqrt(dsq / NSMP);
            check("WDF models pairwise distinct", dr > 0.008f);
        }
    }

    /* Corner stress on raw ul_vapro_wdf_tick: cut=127, res=127, drive=127, bias=0/127, all 3 ftypes */
    for (m1 = 0; m1 < VP_FLT_N; m1++) {
        uint32_t ft;
        for (ft = 0; ft < 3u; ft++) {
            ul_vapro_wdf_state_t st;
            ul_vapro_wdf_coef_t cf;
            ul_vapro_wdf_reset(&st);
            ul_vapro_wdf_setup(&cf, (uint8_t)m1, (uint8_t)ft, 127 << 8, 1.0f, 1.35f,
                               (ft & 1u) ? -1.0f : 1.0f, 1.0f, 0.75f, (float)FS);
            int bad = 0;
            float pk = 0.0f;
            float ph = 0.0f;
            for (i = 0; i < 4096u; i++) {
                float inp = sinf(ph) * 0.9f;
                ph += 0.14f;
                if (ph > 6.2831853f) ph -= 6.2831853f;
                float y = ul_vapro_wdf_tick(&st, &cf, inp);
                if (!isfinite(y) || fabsf(y) > 2.5f) bad++;
                if (fabsf(y) > pk) pk = fabsf(y);
            }
            ul_vapro_wdf_flush(&st);
            check("WDF extreme corner stability", bad == 0 && pk > 0.01f);
        }
    }
}

/* 3. Self-Oscillation (>85% Resonance) across all 6 Resonator Models + Cutoff Pitch Tracking */
static void test_self_oscillation(void)
{
    printf("=== 3. Self-Oscillation (>85%% Resonance) ===\n");
    uint32_t m;
    for (m = 0; m < VP_FLT_FORMNT; m++) {
        ul_vapro_wdf_state_t st;
        ul_vapro_wdf_coef_t cf;
        uint32_t i;
        ul_vapro_wdf_reset(&st);
        ul_vapro_wdf_setup(&cf, (uint8_t)m, 0u, 56 << 8, 0.94f, 0.25f, 0.0f, 0.4f, 0.85f, (float)FS);

        double sq_tail = 0.0;
        float pk = 0.0f;
        int zc_low = 0, zc_high = 0, nan_cnt = 0;
        float prev = 0.0f;

        for (i = 0; i < 22050u; i++) {
            /* Tiny impulse + thermal noise floor (zero audio signal after sample 0) */
            float inp = (i == 0u) ? 0.05f : (((i & 1u) ? 1.0f : -1.0f) * 1e-4f);
            float y = ul_vapro_wdf_tick(&st, &cf, inp);
            if (!isfinite(y)) nan_cnt++;
            if (fabsf(y) > pk) pk = fabsf(y);
            if (i >= 11025u) {
                sq_tail += (double)y * (double)y;
                if (prev <= 0.0f && y > 0.0f) zc_low++;
            }
            prev = y;
        }
        float rms_tail = (float)sqrt(sq_tail / 11025.0);

        /* Raise cutoff from 56 -> 78 and verify self-oscillation frequency rises */
        ul_vapro_wdf_reset(&st);
        ul_vapro_wdf_setup(&cf, (uint8_t)m, 0u, 78 << 8, 0.94f, 0.25f, 0.0f, 0.4f, 0.85f, (float)FS);
        prev = 0.0f;
        for (i = 0; i < 22050u; i++) {
            float inp = (i == 0u) ? 0.05f : (((i & 1u) ? 1.0f : -1.0f) * 1e-4f);
            float y = ul_vapro_wdf_tick(&st, &cf, inp);
            if (i >= 11025u && prev <= 0.0f && y > 0.0f) zc_high++;
            prev = y;
        }
        printf("  Self-osc %u (%-8s): tail_rms=%.4f pk=%.4f zc(56)=%d zc(78)=%d\n",
               m, N_VAPRO_FULL[m], rms_tail, pk, zc_low, zc_high);
        check("self-osc no NaN & bounded", nan_cnt == 0 && pk <= 1.50f);
        check("self-osc sustained above 85% res", rms_tail > 0.05f);
        check("self-osc tracks cutoff upward", zc_high > zc_low * 2);
    }
}

/* 4. Oscillator Shapes, PWM, Hard-Sync, Sub, Noise, Thermal Drift */
static void test_oscillators_and_drift(void)
{
    printf("=== 4. Oscillators (Shape/PWM/Sync/Sub/Noise/Drift) ===\n");
    enum { NBLK = 200, NSMP = NBLK * CTL };
    static float a[NSMP], b[NSMP], c[NSMP];
    uint32_t i;

    /* Shape: TRI (0) vs SAW (64) vs PWM (115) */
    preset_t pr = VAPRO_PRESETS[0];
    pr.e[4] = 127; /* open filter */
    pr.e[5] = 0;
    pr.e[6] = 0;
    memset(ul_vapro_cfg, 0, sizeof ul_vapro_cfg);
    ul_vapro_ensure_defaults();
    ul_vapro_cfg[0].drift = 0u;

    pr.e[0] = 0;
    host_init_track(0, &pr); host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, a, NBLK);

    pr.e[0] = 64;
    host_init_track(0, &pr); host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, b, NBLK);

    pr.e[0] = 115;
    host_init_track(0, &pr); host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, c, NBLK);

    double d_ts = 0.0, d_sp = 0.0;
    for (i = 0; i < NSMP; i++) {
        d_ts += (double)(a[i] - b[i]) * (a[i] - b[i]);
        d_sp += (double)(b[i] - c[i]) * (b[i] - c[i]);
    }
    check("TRI vs SAW distinct", sqrt(d_ts / NSMP) > 0.05);
    check("SAW vs PWM distinct", sqrt(d_sp / NSMP) > 0.05);

    /* Hard-Sync divergence (DET/SY = -40 vs +8) */
    pr.e[0] = 64;
    pr.e[1] = 7;
    pr.e[2] = 8;
    host_init_track(0, &pr); host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, a, NBLK);

    pr.e[2] = -40;
    host_init_track(0, &pr); host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, b, NBLK);

    double d_syn = 0.0;
    for (i = 0; i < NSMP; i++) d_syn += (double)(a[i] - b[i]) * (a[i] - b[i]);
    check("Hard-sync diverges cleanly", sqrt(d_syn / NSMP) > 0.05);

    /* Sub-oscillator & Noise divergence */
    pr.e[1] = 0; pr.e[2] = 8; pr.e[3] = 0;
    host_init_track(0, &pr); host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, a, NBLK);

    pr.e[3] = 56; /* Sub */
    host_init_track(0, &pr); host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, b, NBLK);

    pr.e[3] = -56; /* Pink/white noise */
    host_init_track(0, &pr); host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, c, NBLK);

    double d_sub = 0.0, d_nz = 0.0;
    for (i = 0; i < NSMP; i++) {
        d_sub += (double)(a[i] - b[i]) * (a[i] - b[i]);
        d_nz  += (double)(a[i] - c[i]) * (a[i] - c[i]);
    }
    check("Sub-osc alters signal", sqrt(d_sub / NSMP) > 0.04);
    check("Analog noise alters signal", sqrt(d_nz / NSMP) > 0.02);

    /* Thermal Drift: deterministic at 0, active when drift = 110 */
    pr.e[3] = 0;
    ul_vapro_cfg[0].drift = 0u;
    host_init_track(0, &pr);
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, a, NBLK);
    host_start_voice(&trk[0], 1, 60, 100, 1u);
    render_voice_blocks(&trk[0], 1, b, NBLK);
    double d_nodrift = 0.0;
    for (i = 0; i < NSMP; i++) d_nodrift += fabs((double)a[i] - (double)b[i]);
    check("Drift=0 deterministic across voices", d_nodrift < 1e-6);

    ul_vapro_cfg[0].drift = 110u;
    host_start_voice(&trk[0], 0, 60, 100, 1u);
    render_voice_blocks(&trk[0], 0, a, NBLK);
    host_start_voice(&trk[0], 1, 60, 100, 2u);
    render_voice_blocks(&trk[0], 1, b, NBLK);
    double d_drift = 0.0;
    for (i = 0; i < NSMP; i++) d_drift += (double)(a[i] - b[i]) * (a[i] - b[i]);
    check("Drift>0 introduces subtle analog divergence", sqrt(d_drift / NSMP) > 0.002);
}

/* 5. ED_CRV op 106 SysEx Roundtrip & UI Card/Knob Sync */
static void test_sysex_and_ui(void)
{
    printf("=== 5. ED_CRV op 106 SysEx & UI Cards/Knobs ===\n");
    uint8_t rep[32];
    uint32_t rlen = 0u;

    memset(ul_vapro_cfg, 0, sizeof ul_vapro_cfg);
    memset(vp_rt, 0, sizeof vp_rt);
    ul_vapro_ensure_defaults();

    /* Non-106 op must be ignored */
    uint8_t bad_req[2] = {105u, 0u};
    check("SysEx ignores op != 106", ul_vapro_sysex(105u, bad_req, 2u, rep, sizeof rep, &rlen) == 0);

    /* SET on track 2: model=2 (K35-SK), wdf_drive=95, wdf_bias=18, drift=72, bass_comp=88, slope=44, sub_pg=1 */
    uint8_t set_req[10] = {106u, 1u, 2u, 2u, 95u, 18u, 72u, 88u, 44u, 1u};
    check("SysEx op 106 SET accepted", ul_vapro_sysex(106u, set_req, 10u, rep, sizeof rep, &rlen) == 1);
    check("SysEx reply length == 12", rlen == 12u);
    check("SysEx SET synced trk[2].p[P_E7]", trk[2].p[P_E7] == 2);

    /* GET on track 2 (without leading op byte) */
    uint8_t get_req[2] = {0u, 2u};
    rlen = 0u;
    check("SysEx op 106 GET accepted", ul_vapro_sysex(106u, get_req, 2u, rep, sizeof rep, &rlen) == 1);
    check("SysEx roundtrip matches",
          rep[0] == 106u && rep[1] == 2u && rep[2] == 2u && rep[3] == 95u &&
          rep[4] == 18u  && rep[5] == 72u && rep[6] == 88u && rep[7] == 44u && rep[8] == 1u);

    /* UI Cards & Knobs on track 2 */
    song.sel = 2u;
    const char *lb = 0, *unit = 0;
    char val[8];
    int32_t ratio = -1;
    check("UI card 0 active", ul_vapro_ui_card(0u, &lb, val, &unit, &ratio) == 1);
    check("UI card 0 shows K35-SK", strcmp(lb, "MODEL") == 0 && strcmp(val, "K35-SK") == 0);
    ul_vapro_ui_knob(0u, 1); /* cycle 2 -> 3 (OB-OTA) */
    check("UI knob 0 cycles model & syncs P_E7", ul_vapro_cfg[2].flt_model == 3u && trk[2].p[P_E7] == 3);

    /* MASK query (sub 3) */
    uint8_t m_req[2] = {106u, 3u};
    check("SysEx op 106 MASK", ul_vapro_sysex(106u, m_req, 2u, rep, sizeof rep, &rlen) == 1 && rep[2] == 0x0Fu && rep[5] == 3u);

    /* SET on track 3 with model = VP_FLT_STATE_MRPH (7) */
    uint8_t set_sm[10] = {106u, 1u, 3u, VP_FLT_STATE_MRPH, 60u, 0u, 16u, 32u, 127u, 1u};
    check("SysEx op 106 SET model 7 (ST-MRPH)", ul_vapro_sysex(106u, set_sm, 10u, rep, sizeof rep, &rlen) == 1 &&
          rep[2] == VP_FLT_STATE_MRPH && trk[3].p[P_E7] == VP_FLT_STATE_MRPH);
    song.sel = 3u;
    check("UI card 0 shows ST-MRPH", ul_vapro_ui_card(0u, &lb, val, &unit, &ratio) == 1 &&
          strcmp(lb, "MODEL") == 0 && strcmp(val, "ST-MRPH") == 0 && ratio == 1000);
    check("UI card 2 on sub_pg=1 SLOPE active for ST-MRPH",
          ul_vapro_ui_card(2u, &lb, val, &unit, &ratio) == 1 && strcmp(lb, "SLOPE") == 0);

    /* RESET (sub 2) */
    uint8_t r_req[3] = {106u, 2u, 2u};
    check("SysEx op 106 RESET", ul_vapro_sysex(106u, r_req, 3u, rep, sizeof rep, &rlen) == 1 &&
          rep[3] == 28u && rep[4] == 64u && rep[5] == 24u && rep[6] == 48u);
}

/* 6. 16-Voice Polyphony Stress Test */
static void test_16voice_poly_stress(void)
{
    printf("=== 6. 16-Voice Polyphony Stress ===\n");
    uint32_t m, vi, b, i;
    int32_t mix[CTL];

    for (m = 0; m < VP_FLT_N; m++) {
        preset_t pr = VAPRO_PRESETS[15]; /* LADDER5 */
        pr.e[5] = 96;  /* high res */
        pr.e[6] = 84;  /* high drive */
        pr.e[7] = (int8_t)m;
        memset(ul_vapro_cfg, 0, sizeof ul_vapro_cfg);
        memset(vp_rt, 0, sizeof vp_rt);
        host_init_track(0, &pr);
        ul_vapro_cfg[0].drift = 64u;
        ul_vapro_cfg[0].wdf_bias = 88u;

        for (vi = 0; vi < 16u; vi++)
            host_start_voice(&trk[0], vi, (uint8_t)(36u + vi * 3u), 100u, vi + 1u);

        int nan_cnt = 0;
        double sum = 0.0, sq = 0.0;
        float pk = 0.0f, tail_pk = 0.0f;
        uint32_t gate_blks = FS / CTL;        /* 1.0 s hold */
        uint32_t tot_blks  = (FS * 2u) / CTL; /* 1.0 s release */

        for (b = 0; b < tot_blks; b++) {
            if (b == gate_blks) {
                for (vi = 0; vi < 16u; vi++) {
                    trk[0].v[vi].gate = 0u;
                    trk[0].v[vi].stage = 3u;
                }
            }
            memset(mix, 0, sizeof mix);
            for (vi = 0; vi < 16u; vi++) {
                vmod_t vm;
                memset(&vm, 0, sizeof vm);
                host_step_env(&trk[0], &trk[0].v[vi], &vm);
                if (trk[0].v[vi].active || vm.amp0 > 0)
                    ENG_VAPRO.render(&trk[0], &trk[0].v[vi], mix, CTL, &vm);
            }
            for (i = 0; i < CTL; i++) {
                /* Normalize 16-voice sum gently (as track mixer / limiter would) */
                float s = (float)mix[i] * (1.0f / (32768.0f * 4.0f));
                if (!isfinite(s)) nan_cnt++;
                float ax = fabsf(s);
                if (ax > pk) pk = ax;
                if (b >= tot_blks - 32u && ax > tail_pk) tail_pk = ax;
                sum += s;
                sq += (double)s * (double)s;
            }
        }
        printf("  16-voice model %u (%-8s): rms=%.4f pk=%.4f tail=%.6f nan=%d\n",
               m, N_VAPRO_FULL[m], (float)sqrt(sq / (tot_blks * CTL)), pk, tail_pk, nan_cnt);
        check("16-voice finite", nan_cnt == 0);
        check("16-voice clean tail", tail_pk < 0.002f);
        check("16-voice low DC", fabsf((float)(sum / (tot_blks * CTL))) < 0.005f);
    }
}

/* 7. All 24 Presets Audio Sanity Audit */
static void test_all_24_presets(void)
{
    printf("=== 7. 24-Preset Audio Sanity Audit ===\n");
    uint32_t pi, b, i;
    int32_t blk[CTL];
    static float smp[44100 * 3];

    for (pi = 0; pi < 24u; pi++) {
        const preset_t *pr = &VAPRO_PRESETS[pi];
        uint32_t hold_s = (pr->env[0] > 30) ? 52920u : 26460u; /* longer hold for slow-attack pads */
        uint32_t rel_s  = (pr->env[3] > 70) ? 66150u : 35280u;
        uint32_t hold_b = hold_s / CTL;
        uint32_t tot_b  = (hold_s + rel_s) / CTL;
        uint32_t nsmp   = tot_b * CTL;

        memset(ul_vapro_cfg, 0, sizeof ul_vapro_cfg);
        memset(vp_rt, 0, sizeof vp_rt);
        host_init_track(0, pr);
        host_start_voice(&trk[0], 0, pr->mono ? 45u : 60u, 100u, pi + 1u);

        int nan_cnt = 0;
        double sum = 0.0, sq_hold = 0.0;
        float pk = 0.0f, tail_pk = 0.0f;

        for (b = 0; b < tot_b; b++) {
            if (b == hold_b) {
                trk[0].v[0].gate = 0u;
                trk[0].v[0].stage = 3u;
            }
            vmod_t vm;
            memset(&vm, 0, sizeof vm);
            host_step_env(&trk[0], &trk[0].v[0], &vm);
            memset(blk, 0, sizeof blk);
            if (trk[0].v[0].active || vm.amp0 > 0)
                ENG_VAPRO.render(&trk[0], &trk[0].v[0], blk, CTL, &vm);
            for (i = 0; i < CTL; i++) {
                float x = (float)blk[i] * (1.0f / 32768.0f);
                smp[b * CTL + i] = x;
                if (!isfinite(x)) nan_cnt++;
                float ax = fabsf(x);
                if (ax > pk) pk = ax;
                sum += x;
                if (b < hold_b) sq_hold += (double)x * (double)x;
                if (b >= tot_b - 32u && ax > tail_pk) tail_pk = ax;
            }
        }
        float rms = (float)sqrt(sq_hold / (hold_b * CTL));
        float dc  = (float)(sum / nsmp);
        int ok = (nan_cnt == 0) && (rms >= 0.060f && rms <= 0.225f) && (pk <= 0.65f) &&
                 (fabsf(dc) < 0.005f) && (tail_pk < 0.005f);
        printf("  #%02u %-9s [%-8s]: rms=%.4f pk=%.4f dc=%.5f tail=%.5f %s\n",
               pi, pr->name, N_VAPRO_FULL[(uint8_t)pr->e[7] % VP_FLT_N],
               rms, pk, dc, tail_pk, ok ? "PASS" : "FAIL");
        check("preset audio sanity", ok);
    }
}

/* Helper: measure steady-state RMS of a sine wave through VP_FLT_STATE_MRPH */
static float measure_sm_sine_rms(float freq_hz, int32_t cut_q8, float res01, float drv01,
                                 float bias_bi, float slope01, int *nan_cnt)
{
    ul_vapro_wdf_state_t st;
    ul_vapro_wdf_coef_t cf;
    uint32_t i;
    double sq = 0.0;
    float ph = 0.0f;
    float dph = 6.28318530718f * freq_hz / (float)FS;

    ul_vapro_wdf_reset(&st);
    ul_vapro_wdf_setup(&cf, VP_FLT_STATE_MRPH, 0u, cut_q8, res01, drv01, bias_bi, 0.0f, slope01, (float)FS);

    for (i = 0; i < 4096u; i++) {
        float x = sinf(ph) * 0.35f;
        ph += dph;
        if (ph >= 6.28318530718f) ph -= 6.28318530718f;
        float y = ul_vapro_wdf_tick(&st, &cf, x);
        if (!isfinite(y)) (*nan_cnt)++;
        if (i >= 2048u)
            sq += (double)y * (double)y;
    }
    return (float)sqrt(sq / 2048.0);
}

/* 8. VP_FLT_STATE_MRPH: LP/BP/HP/Notch, 2p/4p Slope, Continuous Morph, Self-Oscillation */
static void test_state_mrph(void)
{
    printf("=== 8. VP_FLT_STATE_MRPH (2p/4p TPT SVF Morph) ===\n");
    int nan_cnt = 0;
    /* cut_q8 = 80 << 8 (~1435 Hz at 44.1 kHz): low=180 Hz, mid=1435 Hz, high=9000 Hz */
    const int32_t cut_q8 = 80 << 8;
    const float f_lo = 180.0f, f_hi = 9000.0f;
    ul_vapro_wdf_coef_t tmp_c;
    ul_vapro_wdf_setup(&tmp_c, VP_FLT_STATE_MRPH, 0u, cut_q8, 0.35f, 0.0f, 0.0f, 0.0f, 0.0f, (float)FS);
    const float f_mid = tmp_c.fc_hz;

    /* A. 2-pole (slope=0.0) and 4-pole (slope=1.0) LP / BP / HP / NOTCH frequency responses */
    for (uint32_t pmode = 0; pmode < 2u; pmode++) {
        float slp = (pmode == 0u) ? 0.0f : 1.0f;
        float lp_lo  = measure_sm_sine_rms(f_lo,  cut_q8, 0.20f, 0.0f, -1.0f,        slp, &nan_cnt);
        float lp_mid = measure_sm_sine_rms(f_mid, cut_q8, 0.20f, 0.0f, -1.0f,        slp, &nan_cnt);
        float lp_hi  = measure_sm_sine_rms(f_hi,  cut_q8, 0.20f, 0.0f, -1.0f,        slp, &nan_cnt);

        float bp_lo  = measure_sm_sine_rms(f_lo,  cut_q8, 0.35f, 0.0f, -1.0f / 3.0f, slp, &nan_cnt);
        float bp_mid = measure_sm_sine_rms(f_mid, cut_q8, 0.35f, 0.0f, -1.0f / 3.0f, slp, &nan_cnt);
        float bp_hi  = measure_sm_sine_rms(f_hi,  cut_q8, 0.35f, 0.0f, -1.0f / 3.0f, slp, &nan_cnt);

        float hp_lo  = measure_sm_sine_rms(f_lo,  cut_q8, 0.20f, 0.0f,  1.0f / 3.0f, slp, &nan_cnt);
        float hp_mid = measure_sm_sine_rms(f_mid, cut_q8, 0.20f, 0.0f,  1.0f / 3.0f, slp, &nan_cnt);
        float hp_hi  = measure_sm_sine_rms(f_hi,  cut_q8, 0.20f, 0.0f,  1.0f / 3.0f, slp, &nan_cnt);

        float nt_lo  = measure_sm_sine_rms(f_lo,  cut_q8, 0.20f, 0.0f,  1.0f,        slp, &nan_cnt);
        float nt_mid = measure_sm_sine_rms(f_mid, cut_q8, 0.20f, 0.0f,  1.0f,        slp, &nan_cnt);
        float nt_hi  = measure_sm_sine_rms(f_hi,  cut_q8, 0.20f, 0.0f,  1.0f,        slp, &nan_cnt);

        printf("  %up LP: lo=%.4f mid=%.4f hi=%.4f\n", pmode ? 4u : 2u, lp_lo, lp_mid, lp_hi);
        printf("  %up BP: lo=%.4f mid=%.4f hi=%.4f\n", pmode ? 4u : 2u, bp_lo, bp_mid, bp_hi);
        printf("  %up HP: lo=%.4f mid=%.4f hi=%.4f\n", pmode ? 4u : 2u, hp_lo, hp_mid, hp_hi);
        printf("  %up NT: lo=%.4f mid=%.4f hi=%.4f\n", pmode ? 4u : 2u, nt_lo, nt_mid, nt_hi);

        check("ST-MRPH LP passes low, cuts high", lp_lo > lp_hi * 4.0f && lp_lo > 0.12f);
        check("ST-MRPH BP peaks at fc",           bp_mid > bp_lo * 2.5f && bp_mid > bp_hi * 2.5f);
        check("ST-MRPH HP passes high, cuts low", hp_hi > hp_lo * 4.0f && hp_hi > 0.12f);
        check("ST-MRPH NOTCH dips at fc",         nt_lo > nt_mid * 4.0f && nt_hi > nt_mid * 4.0f);
        (void)lp_mid;
        (void)hp_mid;
    }

    /* Verify 4-pole has steeper stopband rejection than 2-pole */
    {
        float lp2_hi = measure_sm_sine_rms(f_hi, cut_q8, 0.15f, 0.0f, -1.0f,       0.0f, &nan_cnt);
        float lp4_hi = measure_sm_sine_rms(f_hi, cut_q8, 0.15f, 0.0f, -1.0f,       1.0f, &nan_cnt);
        float hp2_lo = measure_sm_sine_rms(f_lo, cut_q8, 0.15f, 0.0f, 1.0f / 3.0f, 0.0f, &nan_cnt);
        float hp4_lo = measure_sm_sine_rms(f_lo, cut_q8, 0.15f, 0.0f, 1.0f / 3.0f, 1.0f, &nan_cnt);
        check("ST-MRPH 4p LP steeper than 2p", lp4_hi < lp2_hi * 0.25f);
        check("ST-MRPH 4p HP steeper than 2p", hp4_lo < hp2_lo * 0.25f);
    }

    /* B. Morph continuity across full wdf_bias sweep (-1.0 -> +1.0) */
    {
        ul_vapro_wdf_state_t st;
        ul_vapro_wdf_coef_t cf;
        uint32_t i;
        float ph = 0.0f, prev_y = 0.0f, max_step = 0.0f;
        int jump_bad = 0;

        ul_vapro_wdf_reset(&st);
        for (i = 0; i < 8192u; i++) {
            float bias_bi = -1.0f + 2.0f * ((float)i / 8191.0f);
            if ((i & 31u) == 0u) {
                ul_vapro_wdf_setup(&cf, VP_FLT_STATE_MRPH, 0u, cut_q8, 0.45f, 0.5f, bias_bi, 0.3f, 0.75f, (float)FS);
            }
            float x = 0.30f * sinf(ph) + 0.18f * sinf(3.0f * ph) + 0.10f * sinf(7.0f * ph);
            ph += 6.28318530718f * 320.0f / (float)FS;
            if (ph >= 6.28318530718f) ph -= 6.28318530718f;
            float y = ul_vapro_wdf_tick(&st, &cf, x);
            if (!isfinite(y)) nan_cnt++;
            if (i > 64u) {
                float d = fabsf(y - prev_y);
                if (d > max_step) max_step = d;
                if (d > 0.35f) jump_bad++;
            }
            prev_y = y;
        }
        printf("  Morph sweep max sample-to-sample step=%.4f jumps=%d\n", max_step, jump_bad);
        check("ST-MRPH morph continuous (no clicks)", jump_bad == 0 && max_step < 0.35f);
    }

    /* C. Self-oscillation stability & cutoff tracking in both 2p and 4p */
    for (uint32_t pmode = 0; pmode < 2u; pmode++) {
        float slp = (pmode == 0u) ? 0.0f : 1.0f;
        ul_vapro_wdf_state_t st;
        ul_vapro_wdf_coef_t cf;
        uint32_t i;
        double sq_tail = 0.0;
        float pk = 0.0f, prev = 0.0f;
        int zc_low = 0, zc_high = 0;

        ul_vapro_wdf_reset(&st);
        ul_vapro_wdf_setup(&cf, VP_FLT_STATE_MRPH, 0u, 56 << 8, 0.94f, 0.25f, -1.0f, 0.3f, slp, (float)FS);
        for (i = 0; i < 22050u; i++) {
            float inp = (i == 0u) ? 0.05f : (((i & 1u) ? 1.0f : -1.0f) * 1e-4f);
            float y = ul_vapro_wdf_tick(&st, &cf, inp);
            if (!isfinite(y)) nan_cnt++;
            if (fabsf(y) > pk) pk = fabsf(y);
            if (i >= 11025u) {
                sq_tail += (double)y * (double)y;
                if (prev <= 0.0f && y > 0.0f) zc_low++;
            }
            prev = y;
        }
        float rms_tail = (float)sqrt(sq_tail / 11025.0);

        ul_vapro_wdf_reset(&st);
        ul_vapro_wdf_setup(&cf, VP_FLT_STATE_MRPH, 0u, 78 << 8, 0.94f, 0.25f, -1.0f, 0.3f, slp, (float)FS);
        prev = 0.0f;
        for (i = 0; i < 22050u; i++) {
            float inp = (i == 0u) ? 0.05f : (((i & 1u) ? 1.0f : -1.0f) * 1e-4f);
            float y = ul_vapro_wdf_tick(&st, &cf, inp);
            if (!isfinite(y)) nan_cnt++;
            if (fabsf(y) > pk) pk = fabsf(y);
            if (i >= 11025u && prev <= 0.0f && y > 0.0f) zc_high++;
            prev = y;
        }
        printf("  ST-MRPH %up self-osc: tail_rms=%.4f pk=%.4f zc(56)=%d zc(78)=%d\n",
               pmode ? 4u : 2u, rms_tail, pk, zc_low, zc_high);
        check("ST-MRPH self-osc sustained & bounded", rms_tail > 0.05f && pk <= 1.50f);
        check("ST-MRPH self-osc tracks cutoff",       zc_high > zc_low * 2);
    }

    /* D. Extreme drive + max Q + high cutoff stress (0 NaNs) */
    {
        ul_vapro_wdf_state_t st;
        ul_vapro_wdf_coef_t cf;
        uint32_t i;
        ul_vapro_wdf_reset(&st);
        ul_vapro_wdf_setup(&cf, VP_FLT_STATE_MRPH, 0u, 127 << 8, 1.0f, 1.35f, -0.5f, 1.0f, 1.0f, (float)FS);
        for (i = 0; i < 16384u; i++) {
            float x = sinf((float)i * 0.37f) * 1.2f;
            float y = ul_vapro_wdf_tick(&st, &cf, x);
            if (!isfinite(y) || fabsf(y) > 2.5f) nan_cnt++;
        }
        check("ST-MRPH 0 NaNs across all tests", nan_cnt == 0);
    }
}

int main(void)
{
    test_metadata();
    test_wdf_models();
    test_self_oscillation();
    test_oscillators_and_drift();
    test_sysex_and_ui();
    test_16voice_poly_stress();
    test_all_24_presets();
    test_state_mrph();

    printf("\nSUMMARY: %u passed, %u failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
