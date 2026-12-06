/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Standalone Host Unit & Audio Verification Suite for Lote 5 CFW Engines:
 *   1. #58 FRODHES  (ENG_FRODHES, eng_frodhes.c)
 *   2. #59 BS-MONO  (ENG_BSMONO,  eng_bs2.c)
 *   3. #60 GRIMM    (ENG_GRIMM,   eng_grimm.c)
 *   4. All 24 x 3 = 72 showcase presets (none named "INIT", RMS > 0.04, peak < 0.90, 0 NaNs, 0 clips)
 *      + INIT fallback/edit defs for each engine
 *   5. ul_guru_b3_ext.h (#7 WHEEL OrganVave B3, #48 P600 Guru-600 1.5 PM D2/Slope, Space Echo RE-201)
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
static void part_silence_track(uint32_t ti) { (void)ti; }
#include "../firmware/engines/src/dsp.c"
#include "../firmware/src/unleashed/unleashed_dsp.h"

/* Host ENG_MEM harness matching engines.c */
#define ENG_MEM_PART 34816u
static union {
    uint64_t align;
    uint8_t b[ENG_MEM_PART];
} host_eng_mem[NPART];
#define ENG_MEM(p) ((void *)host_eng_mem[(p) % NPART].b)
#define ENG_MEM_FITS(name, size) _Static_assert((size) <= ENG_MEM_PART, name " state over ENG_MEM_PART")

#include "../firmware/src/unleashed/lote20/eng_frodhes.c"
#include "../firmware/src/unleashed/lote20/eng_bs2.c"
#include "../firmware/src/unleashed/lote20/eng_grimm.c"
#include "../firmware/src/unleashed/lote20/ul_guru_b3_ext.h"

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

static void host_init_track(uint32_t ti, const engine_t *eng, const preset_t *pr)
{
    track_t *t = &trk[ti];
    uint32_t i;
    memset(t, 0, sizeof *t);
    if (eng->mem > 0u)
        memset(ENG_MEM(ti), 0, eng->mem);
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

static void host_init_from_edit(uint32_t ti, const engine_t *eng)
{
    preset_t init_pr;
    uint32_t i;
    memset(&init_pr, 0, sizeof init_pr);
    init_pr.name = "INIT";
    for (i = 0; i < 8u; i++)
        init_pr.e[i] = (int8_t)eng->edit[i].def;
    init_pr.env[0] = 0u;
    init_pr.env[1] = 64u;
    init_pr.env[2] = 127u;
    init_pr.env[3] = 40u;
    init_pr.fenv   = 0;
    init_pr.mono   = 0u;
    host_init_track(ti, eng, &init_pr);
}

static void host_start_voice(const engine_t *eng, track_t *t, uint32_t vi, uint8_t note, uint8_t vel, uint32_t age)
{
    voice_t *v = &t->v[vi];
    memset(v, 0, sizeof *v);
    v->note      = note;
    v->vel       = vel;
    v->gate      = 1u;
    v->active    = 1u;
    v->stage     = 1u;
    v->env       = 0;
    v->env_out   = 0;
    v->pitch16   = (int32_t)note * 16;
    v->pitch_cur = v->pitch16;
    v->age       = age;
    eng->note_on(t, v);
}

static void host_step_env(track_t *t, voice_t *v, vmod_t *m)
{
    int32_t sus = (int32_t)t->p[P_SUS] << 17;
    if (!v->active) {
        m->amp0 = m->amp1 = 0;
        m->envq15 = 0;
        return;
    }
    if (!v->gate && v->stage < 3u)
        v->stage = 3u;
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
    m->envq15  = envq15;
    m->amp0    = v->env_out;
    m->amp1    = mulq15(envq15, (int32_t)v->vel * 258);
    v->env_out = m->amp1;
    m->pitch16 = clamp(v->pitch_cur, 0, 2047);
    m->inc     = pitch_inc((uint32_t)m->pitch16);
    m->fine    = v->fine;
    m->cutoff  = (envq15 * t->p[P_ED_FLT]) >> 7;
    m->shape   = (64 << 8);
}

static void render_engine_blocks(const engine_t *eng, track_t *t, uint32_t vi,
                                 float *dst, uint32_t nblocks, uint32_t gate_off_blk)
{
    uint32_t b, i;
    int32_t blk[CTL];
    for (b = 0; b < nblocks; b++) {
        vmod_t m;
        if (gate_off_blk > 0u && b == gate_off_blk)
            t->v[vi].gate = 0u;
        memset(&m, 0, sizeof m);
        if (eng->block)
            eng->block(t);
        host_step_env(t, &t->v[vi], &m);
        memset(blk, 0, sizeof blk);
        if (t->v[vi].active || m.amp0 > 0)
            eng->render(t, &t->v[vi], blk, CTL, &m);
        if (eng->post)
            (void)eng->post(t, blk, CTL);
        for (i = 0; i < CTL; i++)
            dst[b * CTL + i] = (float)blk[i] * (1.0f / 32768.0f);
    }
}

typedef struct {
    float rms;
    float peak;
    float dc;
    int   nan_cnt;
    int   clip_cnt;
} audio_stats_t;

static audio_stats_t analyze_audio(const float *buf, uint32_t nsmp)
{
    audio_stats_t st;
    double sum = 0.0, sq = 0.0;
    uint32_t i;
    memset(&st, 0, sizeof st);
    for (i = 0; i < nsmp; i++) {
        float x = buf[i];
        if (!isfinite(x)) {
            st.nan_cnt++;
            continue;
        }
        float ax = fabsf(x);
        if (ax > st.peak) st.peak = ax;
        if (ax >= 0.90f) st.clip_cnt++;
        sum += x;
        sq  += (double)x * (double)x;
    }
    st.rms = (float)sqrt(sq / (double)nsmp);
    st.dc  = (float)(sum / (double)nsmp);
    return st;
}

static float buf_diff_rms(const float *a, const float *b, uint32_t nsmp)
{
    double sq = 0.0;
    uint32_t i;
    for (i = 0; i < nsmp; i++) {
        double d = (double)a[i] - (double)b[i];
        sq += d * d;
    }
    return (float)sqrt(sq / (double)nsmp);
}

/* 1. Metadata, ENG_MEM & INIT Fallback Checks */
static void test_metadata_and_init(void)
{
    printf("=== 1. Engine Metadata, ENG_MEM & INIT Edit Defaults ===\n");
    const engine_t *engines[3] = { &ENG_FRODHES, &ENG_BSMONO, &ENG_GRIMM };
    const char *names[3] = { "FRODHES", "BS-MONO", "GRIMM" };
    enum { NBLK = 320, NSMP = NBLK * CTL };
    static float buf[NSMP];
    uint32_t e, k;

    for (e = 0; e < 3u; e++) {
        const engine_t *eng = engines[e];
        check("engine name matches", strcmp(eng->name, names[e]) == 0);
        check("engine npresets == 24", eng->npresets == 24u);
        check("engine mem <= 34816 B", eng->mem > 0u && eng->mem <= ENG_MEM_PART);
        check("engine poly > 0", eng->poly > 0u && eng->poly <= NVOICE);
        check("engine hooks valid", eng->note_on != NULL && eng->render != NULL);
        for (k = 0; k < 8u; k++) {
            check("edit label non-empty", eng->edit[k].label != NULL && eng->edit[k].label[0] != 0);
            check("edit def in [min,max]", eng->edit[k].def >= eng->edit[k].min && eng->edit[k].def <= eng->edit[k].max);
        }
        song.g[G_BPM] = 120;
        host_init_from_edit(0, eng);
        host_start_voice(eng, &trk[0], 0, (e == 1u) ? 36u : 57u, 104u, 1u + e);
        render_engine_blocks(eng, &trk[0], 0, buf, NBLK, 0u);
        audio_stats_t st = analyze_audio(buf, NSMP);
        printf("  %-7s INIT: mem=%5u B rms=%.4f peak=%.4f dc=%.5f nan=%d clip=%d\n",
               eng->name, (unsigned)eng->mem, st.rms, st.peak, st.dc, st.nan_cnt, st.clip_cnt);
        check("INIT finite & 0 clips", st.nan_cnt == 0 && st.clip_cnt == 0);
        check("INIT audible RMS > 0.04 & peak < 0.90", st.rms > 0.04f && st.peak < 0.90f);
    }
}

/* 2. All 24 x 3 = 72 Curated Showcase Presets */
static void test_all_72_presets(void)
{
    printf("=== 2. All 24 x 3 = 72 Curated Showcase Presets ===\n");
    const engine_t *engines[3] = { &ENG_FRODHES, &ENG_BSMONO, &ENG_GRIMM };
    enum { NBLK = 420, NSMP = NBLK * CTL };
    static float buf[NSMP];
    uint32_t e, p_i;

    song.g[G_BPM] = 124;
    for (e = 0; e < 3u; e++) {
        const engine_t *eng = engines[e];
        uint32_t pass_before = g_pass;
        uint32_t fail_before = g_fail;
        for (p_i = 0; p_i < eng->npresets; p_i++) {
            const preset_t *pr = &eng->presets[p_i];
            int not_init = (pr->name != NULL && pr->name[0] != 0 &&
                            strcmp(pr->name, "INIT") != 0 && strstr(pr->name, "INIT") == NULL);
            check("preset not named INIT", not_init);

            host_init_track(0, eng, pr);
            uint8_t note = (e == 1u) ? 36u : (e == 0u ? 60u : 48u);
            host_start_voice(eng, &trk[0], 0, note, 108u, 100u + e * 32u + p_i);
            render_engine_blocks(eng, &trk[0], 0, buf, NBLK, 320u);

            audio_stats_t st = analyze_audio(buf, NSMP);
            if (!(st.rms > 0.04f && st.peak < 0.90f && st.nan_cnt == 0 && st.clip_cnt == 0)) {
                printf("  ISSUE %-7s [%02u] %-10s: rms=%.4f peak=%.4f nan=%d clip=%d\n",
                       eng->name, p_i, pr->name, st.rms, st.peak, st.nan_cnt, st.clip_cnt);
            }
            check("preset 0 NaNs", st.nan_cnt == 0);
            check("preset 0 clips (<0.90)", st.clip_cnt == 0 && st.peak < 0.90f);
            check("preset RMS > 0.04", st.rms > 0.04f);
            check("preset low DC", fabsf(st.dc) < 0.02f);
        }
        printf("  %-7s 24 presets: +%u checks passed, +%u failed\n",
               eng->name, g_pass - pass_before, g_fail - fail_before);
    }
}

/* 3. FRODHES (#58) Specific Physical Model Tests */
static void test_frodhes_dsp(void)
{
    printf("=== 3. #58 FRODHES Physical Modeling Checks ===\n");
    enum { NBLK = 300, NSMP = NBLK * CTL };
    static float mbuf[FRD_MDL_N][NSMP];
    static float soft_v[NSMP], hard_v[NSMP];
    uint32_t m1, m2, i;

    for (m1 = 0; m1 < FRD_MDL_N; m1++) {
        host_init_from_edit(0, &ENG_FRODHES);
        trk[0].p[P_E0] = (int16_t)m1;
        trk[0].p[P_E1] = 68;
        trk[0].p[P_E2] = 64;
        trk[0].p[P_E3] = 72;
        trk[0].p[P_E5] = 48;
        host_start_voice(&ENG_FRODHES, &trk[0], 0, 60u, 108u, 1u + m1);
        render_engine_blocks(&ENG_FRODHES, &trk[0], 0, mbuf[m1], NBLK, 0u);
        audio_stats_t st = analyze_audio(mbuf[m1], NSMP);
        check("FRODHES model valid", st.nan_cnt == 0 && st.clip_cnt == 0 && st.rms > 0.04f && st.peak < 0.90f);
    }
    for (m1 = 0; m1 < FRD_MDL_N; m1++) {
        for (m2 = m1 + 1u; m2 < FRD_MDL_N; m2++) {
            float d = buf_diff_rms(mbuf[m1], mbuf[m2], NSMP);
            check("FRODHES models pairwise distinct", d > 0.01f);
        }
    }

    /* Velocity / Hammer hardness sensitivity */
    host_init_from_edit(0, &ENG_FRODHES);
    trk[0].p[P_E1] = 16;
    host_start_voice(&ENG_FRODHES, &trk[0], 0, 57u, 44u, 20u);
    render_engine_blocks(&ENG_FRODHES, &trk[0], 0, soft_v, NBLK, 0u);

    host_init_from_edit(0, &ENG_FRODHES);
    trk[0].p[P_E1] = 116;
    host_start_voice(&ENG_FRODHES, &trk[0], 0, 57u, 124u, 21u);
    render_engine_blocks(&ENG_FRODHES, &trk[0], 0, hard_v, NBLK, 0u);
    audio_stats_t s_soft = analyze_audio(soft_v, NSMP);
    audio_stats_t s_hard = analyze_audio(hard_v, NSMP);
    check("FRODHES velocity/hammer increases RMS", s_hard.rms > s_soft.rms * 1.4f && s_hard.peak < 0.90f);

    /* Stereo tremolo/pan side channel active on MK1 TINE */
    host_init_from_edit(0, &ENG_FRODHES);
    trk[0].p[P_E0] = FRD_MDL_MK1;
    trk[0].p[P_E4] = 64;
    trk[0].p[P_E5] = 96;
    host_start_voice(&ENG_FRODHES, &trk[0], 0, 60u, 108u, 30u);
    int32_t blk[CTL];
    double side_sq = 0.0;
    for (uint32_t b = 0; b < 120u; b++) {
        vmod_t vm;
        memset(&vm, 0, sizeof vm);
        ENG_FRODHES.block(&trk[0]);
        host_step_env(&trk[0], &trk[0].v[0], &vm);
        memset(blk, 0, sizeof blk);
        ENG_FRODHES.render(&trk[0], &trk[0].v[0], blk, CTL, &vm);
        ENG_FRODHES.post(&trk[0], blk, CTL);
        if (frodhes_sd[0]) {
            for (i = 0; i < CTL; i++) {
                float sx = (float)frodhes_side[0][i] * (1.0f / 32768.0f);
                side_sq += (double)sx * (double)sx;
            }
        }
    }
    check("FRODHES stereo motor tremolo produces side signal", sqrt(side_sq / (120.0 * CTL)) > 0.01f);
}

/* 4. BS-MONO (#59) Specific Bass/Acid/K-WASUB/LFO-Grid Tests */
static void test_bsmono_dsp(void)
{
    printf("=== 4. #59 BS-MONO Bass/Acid/Sub/LFO-Grid Checks ===\n");
    enum { NBLK = 300, NSMP = NBLK * CTL };
    static float off_buf[NSMP], sub_buf[NSMP], fm0[NSMP], fm1[NSMP], ota24[NSMP], dio12[NSMP];
    static float wob120[NSMP], wob240[NSMP];
    uint32_t s;

    song.g[G_BPM] = 120;
    host_init_from_edit(0, &ENG_BSMONO);
    trk[0].p[P_E2] = BS2_SUB_OFF;
    host_start_voice(&ENG_BSMONO, &trk[0], 0, 36u, 108u, 1u);
    render_engine_blocks(&ENG_BSMONO, &trk[0], 0, off_buf, NBLK, 0u);

    for (s = 1u; s < BS2_SUB_N; s++) {
        host_init_from_edit(0, &ENG_BSMONO);
        trk[0].p[P_E2] = (int16_t)s;
        host_start_voice(&ENG_BSMONO, &trk[0], 0, 36u, 108u, 2u + s);
        render_engine_blocks(&ENG_BSMONO, &trk[0], 0, sub_buf, NBLK, 0u);
        audio_stats_t st = analyze_audio(sub_buf, NSMP);
        check("BS-MONO sub mode valid & distinct from OFF",
              st.nan_cnt == 0 && st.clip_cnt == 0 && buf_diff_rms(off_buf, sub_buf, NSMP) > 0.015f);
    }

    /* Osc-to-Filter FM */
    host_init_from_edit(0, &ENG_BSMONO);
    trk[0].p[P_E3] = 0; trk[0].p[P_E4] = 56; trk[0].p[P_E5] = 84;
    host_start_voice(&ENG_BSMONO, &trk[0], 0, 36u, 110u, 20u);
    render_engine_blocks(&ENG_BSMONO, &trk[0], 0, fm0, NBLK, 0u);

    host_init_from_edit(0, &ENG_BSMONO);
    trk[0].p[P_E3] = 112; trk[0].p[P_E4] = 56; trk[0].p[P_E5] = 84;
    host_start_voice(&ENG_BSMONO, &trk[0], 0, 36u, 110u, 21u);
    render_engine_blocks(&ENG_BSMONO, &trk[0], 0, fm1, NBLK, 0u);
    audio_stats_t st_fm = analyze_audio(fm1, NSMP);
    float fm_diff = buf_diff_rms(fm0, fm1, NSMP);
    printf("  BS-MONO FM1: rms=%.4f peak=%.4f nan=%d clip=%d diff=%.4f\n",
           st_fm.rms, st_fm.peak, st_fm.nan_cnt, st_fm.clip_cnt, fm_diff);
    check("BS-MONO Filter FM distinct & stable",
          st_fm.nan_cnt == 0 && st_fm.clip_cnt == 0 && fm_diff > 0.02f);

    /* OTA 24dB vs Diode 12dB Acid Ladder */
    host_init_from_edit(0, &ENG_BSMONO);
    trk[0].p[P_E6] = 16; trk[0].p[P_E5] = 96;
    host_start_voice(&ENG_BSMONO, &trk[0], 0, 36u, 110u, 30u);
    render_engine_blocks(&ENG_BSMONO, &trk[0], 0, ota24, NBLK, 0u);

    host_init_from_edit(0, &ENG_BSMONO);
    trk[0].p[P_E6] = 118; trk[0].p[P_E5] = 96;
    host_start_voice(&ENG_BSMONO, &trk[0], 0, 36u, 110u, 31u);
    render_engine_blocks(&ENG_BSMONO, &trk[0], 0, dio12, NBLK, 0u);
    audio_stats_t st_dio = analyze_audio(dio12, NSMP);
    check("BS-MONO Diode 12dB vs OTA 24dB distinct & unclipped",
          st_dio.nan_cnt == 0 && st_dio.clip_cnt == 0 && buf_diff_rms(ota24, dio12, NSMP) > 0.02f);

    /* LFO GRID tempo sync reacts to G_BPM */
    song.g[G_BPM] = 120;
    host_init_from_edit(0, &ENG_BSMONO);
    trk[0].p[P_E7] = BS2_GRID_1_8;
    trk[0].p[P_E4] = 52; trk[0].p[P_E5] = 72;
    host_start_voice(&ENG_BSMONO, &trk[0], 0, 36u, 108u, 40u);
    render_engine_blocks(&ENG_BSMONO, &trk[0], 0, wob120, NBLK, 0u);

    song.g[G_BPM] = 240;
    host_init_from_edit(0, &ENG_BSMONO);
    trk[0].p[P_E7] = BS2_GRID_1_8;
    trk[0].p[P_E4] = 52; trk[0].p[P_E5] = 72;
    host_start_voice(&ENG_BSMONO, &trk[0], 0, 36u, 108u, 41u);
    render_engine_blocks(&ENG_BSMONO, &trk[0], 0, wob240, NBLK, 0u);
    check("BS-MONO LFO GRID tempo-synced wobble tracks BPM", buf_diff_rms(wob120, wob240, NSMP) > 0.02f);
    song.g[G_BPM] = 120;
}

/* 5. GRIMM (#60) Specific Dark Ambient / Formant / Tape / Cavern Checks */
static void test_grimm_dsp(void)
{
    printf("=== 5. #60 GRIMM Dark Ambient / Ghost-Choir / Cavern Checks ===\n");
    enum { NBLK = 320, NSMP = NBLK * CTL };
    static float gbuf[GRM_MDL_N][NSMP];
    uint32_t m1, m2;

    for (m1 = 0; m1 < GRM_MDL_N; m1++) {
        host_init_from_edit(0, &ENG_GRIMM);
        trk[0].p[P_E7] = (int16_t)m1;
        host_start_voice(&ENG_GRIMM, &trk[0], 0, 48u, 104u, 1u + m1);
        render_engine_blocks(&ENG_GRIMM, &trk[0], 0, gbuf[m1], NBLK, 0u);
        audio_stats_t st = analyze_audio(gbuf[m1], NSMP);
        check("GRIMM mode valid", st.nan_cnt == 0 && st.clip_cnt == 0 && st.rms > 0.04f && st.peak < 0.90f);
    }
    for (m1 = 0; m1 < GRM_MDL_N; m1++) {
        for (m2 = m1 + 1u; m2 < GRM_MDL_N; m2++) {
            check("GRIMM modes pairwise distinct", buf_diff_rms(gbuf[m1], gbuf[m2], NSMP) > 0.008f);
        }
    }

    /* Verify cavernous feedback tail decays & terminates cleanly */
    host_init_from_edit(0, &ENG_GRIMM);
    trk[0].p[P_E6] = 110;
    host_start_voice(&ENG_GRIMM, &trk[0], 0, 45u, 108u, 20u);
    int32_t blk[CTL];
    for (uint32_t b = 0; b < 60u; b++) {
        vmod_t vm;
        memset(&vm, 0, sizeof vm);
        host_step_env(&trk[0], &trk[0].v[0], &vm);
        memset(blk, 0, sizeof blk);
        ENG_GRIMM.render(&trk[0], &trk[0].v[0], blk, CTL, &vm);
        ENG_GRIMM.post(&trk[0], blk, CTL);
    }
    check("GRIMM stereo cavern side active", grimm_sd[0] == 1u);
    uint32_t still_on = 1u;
    for (uint32_t b = 0; b <= GRIMM_TAIL_MAX + 5u; b++) {
        memset(blk, 0, sizeof blk);
        still_on = ENG_GRIMM.post(&trk[0], blk, CTL);
        if (!still_on) break;
    }
    check("GRIMM cavern tail terminates cleanly", still_on == 0u);
}

/* 6. ul_guru_b3_ext.h Checks (OrganVave B3, Guru-600 1.5, RE-201) */
static void test_guru_b3_ext(void)
{
    printf("=== 6. ul_guru_b3_ext.h (#7 WHEEL B3, #48 P600, RE-201) Checks ===\n");
    uint32_t i, b;

    /* OrganVave B3 9-drawbar table & 32 presets */
    check("B3 9 drawbars", UL_OV_B3_NBARS == 9u && UL_OV_B3_RATIO[0] == 0.5f && UL_OV_B3_RATIO[8] == 8.0f);
    check("B3 32 presets", UL_OV_B3_NPRESETS == 32u);
    int reg_ok = 1;
    for (i = 0; i < UL_OV_B3_NPRESETS; i++) {
        if (strcmp(UL_OV_B3_PRESETS[i].name, "INIT") == 0) reg_ok = 0;
        for (b = 0; b < UL_OV_B3_NBARS; b++) {
            uint32_t d = ul_ov_b3_reg_digit(i, b);
            if (d > 8u) reg_ok = 0;
        }
    }
    check("B3 32 registrations valid & non-INIT", reg_ok);

    /* Key-click, Scanner C/V, and Leslie Horn/Drum */
    ul_ov_b3_click_t clk;
    memset(&clk, 0, sizeof clk);
    ul_ov_b3_click_trig(&clk, 1.0f, 0x1234u);
    float clk_peak = 0.0f;
    for (i = 0; i < 256u; i++) {
        float y = ul_ov_b3_click_tick(&clk, 44100.0f);
        if (fabsf(y) > clk_peak) clk_peak = fabsf(y);
    }
    check("B3 key-click fires & decays", clk_peak > 0.02f && clk.env < 0.05f);

    ul_ov_b3_cv_t cv;
    ul_ov_b3_cv_reset(&cv);
    double cv_sq = 0.0;
    for (i = 0; i < 2048u; i++) {
        float x = sinf((float)i * 0.06f) * 0.5f;
        float y = ul_ov_b3_cv_tick(&cv, x, UL_B3_CV_C3, 44100.0f);
        if (isfinite(y)) cv_sq += (double)y * (double)y;
    }
    check("B3 Scanner C3 finite & audible", sqrt(cv_sq / 2048.0) > 0.1f);

    ul_ov_b3_leslie_t ls;
    ul_ov_b3_leslie_reset(&ls);
    double ls_diff = 0.0;
    for (i = 0; i < 4096u; i++) {
        float x = sinf((float)i * 0.04f) * 0.4f + sinf((float)i * 0.25f) * 0.3f;
        float ol, or_;
        ul_ov_b3_leslie_tick(&ls, x, 2u, 44100.0f, &ol, &or_);
        if (isfinite(ol) && isfinite(or_))
            ls_diff += (double)(ol - or_) * (double)(ol - or_);
    }
    check("B3 Leslie Horn/Drum stereo quadrature active", sqrt(ls_diff / 4096.0) > 0.01f);

    /* Guru-600 1.5 PM D2 & 12dB/24dB Ladder Slope */
    int32_t dr = 0, dpb = 0, dnz = 0;
    ul_guru_pmd2_eval(UL_PMD2_ALL, 16384, 100, &dr, &dpb, &dnz);
    check("Guru-600 PM D2 ALL produces RES/OSCB/NOISE offsets", dr != 0 && dpb != 0 && dnz > 0);

    int32_t st24[4] = {0}, st12[4] = {0};
    int32_t g = 9500, b_c = 32768 - g, k24 = 4096;
    int32_t g2 = (g * g) >> 15, g4 = (g2 * g2) >> 15;
    int32_t inv4 = (int32_t)((1u << 30) / (uint32_t)(32768 + ((k24 * g4) >> 12)));
    double slope_diff = 0.0;
    for (i = 0; i < 512u; i++) {
        int32_t inp = (int32_t)(sinf((float)i * 0.22f) * 12000.0f);
        int32_t y24 = ul_guru_ladder_step(g, b_c, k24, inv4, inp, st24, UL_GURU_SLOPE_24DB);
        int32_t y12 = ul_guru_ladder_step(g, b_c, k24, inv4, inp, st12, UL_GURU_SLOPE_12DB);
        double d = (double)(y24 - y12);
        slope_diff += d * d;
    }
    check("Guru-600 12dB vs 24dB ladder slope distinct", sqrt(slope_diff / 512.0) > 50.0);

    /* Space Echo RE-201 Multi-Head Tap Curve */
    uint32_t taps[3];
    float gains[3];
    int tap_ok = 1;
    for (i = 0; i < UL_RE201_NMODES; i++) {
        ul_re201_tap_curve(i, 4000u, 65536u, taps, gains);
        float gsum = gains[0] + gains[1] + gains[2];
        if (taps[0] != 4000u || taps[1] <= taps[0] || taps[2] <= taps[1] || gsum <= 0.1f || gsum > 1.001f)
            tap_ok = 0;
    }
    check("RE-201 12 modes multi-head tap curve & normalized gains", tap_ok);
    uint32_t rph = 0u;
    float flt = ul_re201_flutter_offset(&rph, 1.0f, 44100.0f);
    check("RE-201 tape saturation & flutter bounded",
          fabsf(ul_re201_tape_sat(5.0f)) <= 1.0f && fabsf(flt) <= 13.0f);
}

/* 7. Extreme Corner Stress (high/low notes, vel=127, max P_E0..P_E7) */
static void test_corner_stress(void)
{
    printf("=== 7. Extreme Corner Stress (Notes 24/108, Max Params) ===\n");
    const engine_t *engines[3] = { &ENG_FRODHES, &ENG_BSMONO, &ENG_GRIMM };
    static const uint8_t NOTES[2] = { 24u, 108u };
    enum { NBLK = 200, NSMP = NBLK * CTL };
    static float buf[NSMP];
    uint32_t e, ni;

    for (e = 0; e < 3u; e++) {
        const engine_t *eng = engines[e];
        for (ni = 0; ni < 2u; ni++) {
            host_init_from_edit(0, eng);
            for (uint32_t k = 0; k < 8u; k++)
                trk[0].p[P_E0 + k] = eng->edit[k].max;
            host_start_voice(eng, &trk[0], 0, NOTES[ni], 127u, 200u + e * 4u + ni);
            render_engine_blocks(eng, &trk[0], 0, buf, NBLK, 0u);
            audio_stats_t st = analyze_audio(buf, NSMP);
            check("corner stress 0 NaNs & bounded (<0.95)", st.nan_cnt == 0 && st.peak < 0.95f);
        }
    }
}

int main(void)
{
    test_metadata_and_init();
    test_all_72_presets();
    test_frodhes_dsp();
    test_bsmono_dsp();
    test_grimm_dsp();
    test_guru_b3_ext();
    test_corner_stress();

    printf("\n=== SUMMARY: %u passed, %u failed ===\n", g_pass, g_fail);
    return (g_fail == 0u) ? 0 : 1;
}
