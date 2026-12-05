/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Lote 16: Section-Wise Mutator (OSC / FLT / ENV / MOD / FX / ALL)
 * with bounded safe randomization, smart FX/Env explorer, and 1-step Undo.
 */
#ifndef UL_MUTATOR_C
#define UL_MUTATOR_C

typedef struct {
    uint8_t       valid;
    uint8_t       trk;
    uint8_t       sect;
    uint8_t       eng;
    int16_t       p[P_COUNT];
    ul_duell_trk_t duell;
    ul_ins2_cfg_t ins2;
    ul_ins2_cfg_t ins3;
    uint8_t       eg2_atk, eg2_dec, eg2_sus, eg2_rel;
    ul_mseg_t     mseg;
    lfo2_cfg_t    lfo2;
    ul_smod_slot_t smat[UL_SMAT_SLOTS];
} ul_mut_snap_t;

static ul_mut_snap_t ul_mut_snap;

static int ul_mut_undo_avail(uint32_t ti)
{
    return ul_mut_snap.valid && ul_mut_snap.trk == (uint8_t)(ti % NTRK);
}

static void ul_mut_snapshot(uint32_t ti)
{
    uint32_t k;
    ti %= NTRK;
    ul_mut_snap.valid = 1u;
    ul_mut_snap.trk = (uint8_t)ti;
    ul_mut_snap.sect = ul_mut_sect % UL_MUT_SECT_N;
    ul_mut_snap.eng = trk[ti].eng_req;
    for (k = 0; k < P_COUNT; k++)
        ul_mut_snap.p[k] = trk[ti].p[k];
    ul_mut_snap.duell = ul_ext.duell[ti];
    ul_mut_snap.ins2 = ul_ext.ins2[ti];
    ul_mut_snap.ins3 = ul_ins3[ti];
    ul_mut_snap.eg2_atk = ul_ext.sk[ti].eg2_atk;
    ul_mut_snap.eg2_dec = ul_ext.sk[ti].eg2_dec;
    ul_mut_snap.eg2_sus = ul_ext.sk[ti].eg2_sus;
    ul_mut_snap.eg2_rel = ul_ext.sk[ti].eg2_rel;
    ul_mut_snap.mseg = ul_mseg_cfg[ti];
    ul_mut_snap.lfo2 = lfo2_cfg[ti];
    for (k = 0; k < UL_SMAT_SLOTS; k++)
        ul_mut_snap.smat[k] = ul_smat[ti][k];
}

static int ul_mut_undo(void)
{
    uint32_t ti = song.sel % NTRK, k;
    track_t *t = &trk[ti];
    if (!ul_mut_undo_avail(ti)) {
        ui_message("NO MUTATE UNDO");
        return 0;
    }
    fm1_irq_off();
    for (k = 0; k < P_COUNT; k++)
        if (!param_kept(k))
            t->p[k] = ul_mut_snap.p[k];
    ul_ext.duell[ti] = ul_mut_snap.duell;
    ul_ext.ins2[ti] = ul_mut_snap.ins2;
    ul_ins3[ti] = ul_mut_snap.ins3;
    ul_ext.sk[ti].eg2_atk = ul_mut_snap.eg2_atk;
    ul_ext.sk[ti].eg2_dec = ul_mut_snap.eg2_dec;
    ul_ext.sk[ti].eg2_sus = ul_mut_snap.eg2_sus;
    ul_ext.sk[ti].eg2_rel = ul_mut_snap.eg2_rel;
    ul_mseg_cfg[ti] = ul_mut_snap.mseg;
    lfo2_cfg[ti] = ul_mut_snap.lfo2;
    for (k = 0; k < UL_SMAT_SLOTS; k++)
        ul_smat[ti][k] = ul_mut_snap.smat[k];
    ul_smat_refresh_flags(ti);
    ul_mut_snap.valid = 0u;
    fm1_irq_on();
    ui.force = 1;
    ui_message("MUTATE UNDONE");
    return 1;
}

static void ul_mut_step_sect(int32_t dir)
{
    int32_t s = (int32_t)ul_mut_sect + (dir > 0 ? 1 : -1);
    if (s < 0) s = UL_MUT_SECT_N - 1;
    if (s >= UL_MUT_SECT_N) s = 0;
    ul_mut_sect = (uint8_t)s;
    ui.force = 1;
}

static int32_t ul_mut_delta(int32_t cur, int32_t lo, int32_t hi, uint32_t amt_127)
{
    int32_t span = hi - lo;
    int32_t r;
    if (span <= 0)
        return cur;
    r = span * (int32_t)amt_127 / 256 + 1;
    cur += (int32_t)(mph_rng() % (uint32_t)(2 * r + 1)) - r;
    return clamp(cur, lo, hi);
}

static void ul_mut_osc(track_t *t, int16_t *dst, const int16_t *ref, uint32_t amt, int wild)
{
    static const uint8_t OSC_IDS[6] = {P_E0, P_E0 + 1, P_E0 + 2, P_E0 + 3, P_DETUNE, P_SPRD};
    static const uint8_t P6_OSC[4] = {P_FM4_ATK, P_M4AMT, P_M3AMT, P_FM4_LEVEL};
    uint32_t k, ti = trk_index(t), eng = t->eng_req % NENGINES;
    uint32_t cut_id = duell_eng_cut_id(eng);
    for (k = 0; k < NELEM(OSC_IDS); k++) {
        uint32_t id = OSC_IDS[k];
        if (id == cut_id && !wild)
            continue;
        dst[id] = (int16_t)mph_smart_step(t, id, dst[id], ref[id], amt, wild);
    }
    /* Engine-specific extra tonal knobs E6/E7 when not filter/cut */
    for (k = P_E0 + 6u; k <= P_E0 + 7u; k++) {
        if (k == cut_id && !wild)
            continue;
        dst[k] = (int16_t)mph_smart_step(t, k, dst[k], ref[k], amt, wild);
    }
    if (eng == ENGI_P600) {
        for (k = 0; k < NELEM(P6_OSC); k++) {
            uint32_t id = P6_OSC[k];
            dst[id] = (int16_t)mph_smart_step(t, id, dst[id], ref[id], amt, wild);
        }
        if (!dst[P_E0] && !dst[P_E0 + 2])
            dst[P_E0] = 1;
    }
    if (dst == t->p) {
        ul_duell_trk_t *d = &ul_ext.duell[ti];
        if (d->sub_lvl > 0 || wild) {
            int32_t sl = ul_mut_delta((int32_t)d->sub_lvl, 0, wild ? 110 : 88, amt);
            d->sub_lvl = (uint8_t)sl;
            d->sub_harm = (uint8_t)ul_mut_delta((int32_t)d->sub_harm, 0, 127, amt);
        }
        d->drift = (uint8_t)ul_mut_delta((int32_t)d->drift, 0, wild ? 127 : 64, amt);
    }
}

static void ul_mut_flt(track_t *t, int16_t *dst, const int16_t *ref, uint32_t amt, int wild)
{
    uint32_t ti = trk_index(t), eng = t->eng_req % NENGINES;
    uint32_t cut_id = duell_eng_cut_id(eng);
    if (cut_id < P_COUNT)
        dst[cut_id] = (int16_t)mph_smart_step(t, cut_id, dst[cut_id], ref[cut_id], amt, wild);
    dst[P_E4] = (int16_t)mph_smart_step(t, P_E4, dst[P_E4], ref[P_E4], amt, wild);
    dst[P_E5] = (int16_t)mph_smart_step(t, P_E5, dst[P_E5], ref[P_E5], amt, wild);
    if (wild)
        dst[P_FTYPE] = (int16_t)mph_smart_step(t, P_FTYPE, dst[P_FTYPE], ref[P_FTYPE], amt, wild);
    dst[P_ED_FLT] = (int16_t)mph_smart_step(t, P_ED_FLT, dst[P_ED_FLT], ref[P_ED_FLT], amt, wild);
    if (!wild && cut_id < P_COUNT && dst[cut_id] < 28)
        dst[cut_id] = 28;
    if (!wild && eng == ENGI_P600 && dst[P_E4] < 28)
        dst[P_E4] = 28;
    if (dst == t->p) {
        ul_duell_trk_t *d = &ul_ext.duell[ti];
        if (d->f2_type != F2_OFF || (wild && (mph_rng() & 3u) == 0u)) {
            if (d->f2_type == F2_OFF)
                d->f2_type = (uint8_t)(1u + (mph_rng() % (F2_N - 1u)));
            int32_t c = ul_mut_delta(duell_f2_cut_get(d), wild ? 0 : 28, 127, amt);
            int32_t r = ul_mut_delta((int32_t)d->f2_res, 0, wild ? 127 : 102, amt);
            int32_t drv = ul_mut_delta((int32_t)d->f2_drv, 0, wild ? 127 : 80, amt);
            duell_f2_cut_set(d, c);
            d->f2_res = (uint8_t)r;
            d->f2_drv = (uint8_t)drv;
            d->f2_env = (int8_t)ul_mut_delta((int32_t)d->f2_env, wild ? -64 : -48, wild ? 63 : 56, amt);
        }
    }
}

static void ul_mut_env(track_t *t, int16_t *dst, const int16_t *ref, uint32_t amt, int wild)
{
    static const uint8_t ENV_IDS[7] = {P_ATK, P_DEC, P_SUS, P_REL, P_ED_FLT, P_ED_PIT, P_ED_SHP};
    static const uint8_t P6_ENV[14] = {
        P_FM1_ATK, P_FM1_DEC, P_FM1_SUS, P_FM1_REL,
        P_FM2_ATK, P_FM2_DEC, P_FM2_SUS, P_FM2_REL,
        P_FM3_ATK, P_FM3_DEC, P_FM3_SUS,
        P_FM4_DEC, P_FM4_SUS, P_FM4_REL
    };
    uint32_t k, ti = trk_index(t), eng = t->eng_req % NENGINES;
    for (k = 0; k < NELEM(ENV_IDS); k++) {
        uint32_t id = ENV_IDS[k];
        dst[id] = (int16_t)mph_smart_step(t, id, dst[id], ref[id], amt, wild);
    }
    /* Smart Envelope Explorer guard: ensure playable attack & sustain/decay body */
    if (!wild) {
        if (dst[P_ATK] > 88) dst[P_ATK] = 88;
        if (dst[P_SUS] < 24 && dst[P_DEC] < 36) dst[P_DEC] = 36;
        if (dst[P_REL] < 12) dst[P_REL] = 12;
        if (dst[P_ED_PIT] > 28) dst[P_ED_PIT] = 28;
        if (dst[P_ED_PIT] < -28) dst[P_ED_PIT] = -28;
    }
    if (eng == ENGI_P600) {
        for (k = 0; k < NELEM(P6_ENV); k++) {
            uint32_t id = P6_ENV[k];
            dst[id] = (int16_t)mph_smart_step(t, id, dst[id], ref[id], amt, wild);
        }
    }
    if (dst == t->p) {
        ul_skiff_trk_t *sk = &ul_ext.sk[ti];
        ul_mseg_t *ms = &ul_mseg_cfg[ti];
        sk->eg2_atk = (uint8_t)ul_mut_delta((int32_t)sk->eg2_atk, 0, wild ? 127 : 96, amt);
        sk->eg2_dec = (uint8_t)ul_mut_delta((int32_t)sk->eg2_dec, 12, 127, amt);
        sk->eg2_sus = (uint8_t)ul_mut_delta((int32_t)sk->eg2_sus, 0, 127, amt);
        sk->eg2_rel = (uint8_t)ul_mut_delta((int32_t)sk->eg2_rel, 8, 127, amt);
        if (ms->mode != 0u) {
            for (k = 1u; k < UL_MSEG_PTS - 1u; k++)
                ms->lvl[k] = (int8_t)ul_mut_delta((int32_t)ms->lvl[k], -100, 100, amt);
        }
    }
}

static void ul_mut_mod(track_t *t, int16_t *dst, const int16_t *ref, uint32_t amt, int wild)
{
    static const uint8_t MOD_IDS[5] = {P_LRATE, P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP};
    uint32_t k, ti = trk_index(t);
    for (k = 0; k < NELEM(MOD_IDS); k++) {
        uint32_t id = MOD_IDS[k];
        dst[id] = (int16_t)mph_smart_step(t, id, dst[id], ref[id], amt, wild);
    }
    if (!wild) {
        if (dst[P_LD_PIT] > 28) dst[P_LD_PIT] = 28;
        if (dst[P_LD_PIT] < -28) dst[P_LD_PIT] = -28;
    }
    for (k = 0; k < 4u; k++) {
        uint32_t aid = P_M1AMT + 3u * k;
        if (wild || ref[aid] != 0)
            dst[aid] = (int16_t)mph_smart_step(t, aid, dst[aid], ref[aid], amt, wild);
    }
    if (dst == t->p) {
        lfo2_cfg_t *l2 = &lfo2_cfg[ti];
        l2->p[L2_RATE] = (uint8_t)ul_mut_delta((int32_t)l2->p[L2_RATE], 0, 127, amt);
        l2->p[L2_PHASE] = (uint8_t)ul_mut_delta((int32_t)l2->p[L2_PHASE], 0, 127, amt);
        if (wild)
            l2->p[L2_WAVE] = (uint8_t)(mph_rng() % 5u);
        for (k = 0; k < UL_SMAT_SLOTS; k++) {
            if (ul_smat[ti][k].dst != SM_DST_OFF && (wild || ul_smat[ti][k].amt != 0))
                ul_smat[ti][k].amt = (int8_t)ul_mut_delta((int32_t)ul_smat[ti][k].amt, -100, 100, amt);
        }
        ul_smat_refresh_flags(ti);
    }
}

static void ul_mut_fx(track_t *t, int16_t *dst, const int16_t *ref, uint32_t amt, int wild)
{
    /* Smart FX Explorer: tasteful musical sends + Insert 1/2/3 shaping without runaway gain/feedback */
    static const uint8_t FX_IDS[4] = {P_DIST, P_CHOR, P_DLY, P_REV};
    static const uint8_t SAFE_INS_TYPES[8] = {1, 6, 7, 8, 9, 10, 13, 17}; /* SOFT, PHASR, FLANG, CHOR, TREM, WAH, LOFI, SHIM */
    uint32_t k, ti = trk_index(t);
    for (k = 0; k < NELEM(FX_IDS); k++) {
        uint32_t id = FX_IDS[k];
        dst[id] = (int16_t)mph_smart_step(t, id, dst[id], ref[id], amt, wild);
    }
    if (!wild) {
        if (dst[P_DIST] > 76) dst[P_DIST] = 76;
        if (dst[P_CHOR] > 104) dst[P_CHOR] = 104;
        if (dst[P_DLY] > 96) dst[P_DLY] = 96;
        if (dst[P_REV] > 108) dst[P_REV] = 108;
    }
    if (dst[P_ITYPE] > 0 || (amt >= 32u && (mph_rng() % 3u) == 0u)) {
        if (dst[P_ITYPE] == 0) {
            dst[P_ITYPE] = SAFE_INS_TYPES[mph_rng() % NELEM(SAFE_INS_TYPES)];
            dst[P_IMIX] = (int16_t)(36 + (int32_t)(mph_rng() % 56u));
        }
        dst[P_IA] = (int16_t)ul_mut_delta(dst[P_IA], 12, wild ? 127 : 108, amt);
        dst[P_IB] = (int16_t)ul_mut_delta(dst[P_IB], 12, wild ? 127 : 108, amt);
        dst[P_IC] = (int16_t)ul_mut_delta(dst[P_IC], 12, wild ? 127 : 108, amt);
        dst[P_IMIX] = (int16_t)ul_mut_delta(dst[P_IMIX], 24, wild ? 127 : 100, amt);
    }
    if (dst == t->p) {
        ul_ins2_cfg_t *c2 = &ul_ext.ins2[ti];
        ul_ins2_cfg_t *c3 = &ul_ins3[ti];
        if (c2->type > 0u) {
            c2->a = (uint8_t)ul_mut_delta((int32_t)c2->a, 8, wild ? 127 : 108, amt);
            c2->b = (uint8_t)ul_mut_delta((int32_t)c2->b, 8, wild ? 127 : 108, amt);
            c2->mix = (uint8_t)ul_mut_delta((int32_t)c2->mix, 16, wild ? 127 : 96, amt);
        }
        if (c3->type > 0u) {
            c3->a = (uint8_t)ul_mut_delta((int32_t)c3->a, 8, wild ? 127 : 108, amt);
            c3->b = (uint8_t)ul_mut_delta((int32_t)c3->b, 8, wild ? 127 : 108, amt);
            c3->mix = (uint8_t)ul_mut_delta((int32_t)c3->mix, 16, wild ? 127 : 96, amt);
        }
    }
}

static void ul_mut_apply(track_t *t, int16_t *dst, const int16_t *ref, uint32_t sect, uint32_t amt_127, int wild)
{
    uint32_t s = sect % UL_MUT_SECT_N;
    ul_mut_last_sect = (uint8_t)s;
    ul_mut_count++;
    if (s == UL_MUT_ALL || s == UL_MUT_OSC) ul_mut_osc(t, dst, ref, amt_127, wild);
    if (s == UL_MUT_ALL || s == UL_MUT_FLT) ul_mut_flt(t, dst, ref, amt_127, wild);
    if (s == UL_MUT_ALL || s == UL_MUT_ENV) ul_mut_env(t, dst, ref, amt_127, wild);
    if (s == UL_MUT_ALL || s == UL_MUT_MOD) ul_mut_mod(t, dst, ref, amt_127, wild);
    if (s == UL_MUT_ALL || s == UL_MUT_FX)  ul_mut_fx(t, dst, ref, amt_127, wild);
}

#endif /* UL_MUTATOR_C */
