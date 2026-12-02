/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote B (v0.26): Modern Arpeggiator Modes (POLY, EUCLID, MARKOV, BROKEN, HOLLOW),
 * Live Ratchet/Octave/Mutate Engine & 16-Step ARP -> SEQ Capture. */
#ifndef UNLEASHED_UL_SEQ_ARP_C
#define UNLEASHED_UL_SEQ_ARP_C

static int ul_arp_euclid_hit(uint32_t step, uint32_t k, uint32_t n)
{
    if (!n || !k) return 0;
    if (k >= n) return 1;
    return ((step % n) * k) % n < k;
}

static uint32_t ul_arp_pick(track_t *t, uint32_t m, const uint32_t *list, uint32_t len)
{
    uint32_t ti = trk_index(t) % NTRK;
    ul_arp_rt_t *rt = &ul_arp_rt[ti];
    const ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
    uint32_t i = t->arp_idx;
    rt->skip_step = 0u;
    if (!len) return 0u;

    /* Optional global Euclidean gate mask across any Arp mode */
    if (ac->euclid_k > 0u && m != AM_EUCLID) {
        if (!ul_arp_euclid_hit(i, ac->euclid_k, 16u)) {
            rt->skip_step = 1u;
            return i % len;
        }
    }

    switch (m) {
    case AM_POLY: {
        /* 5-step polyrhythmic octave/contour multiplier decoupled from held length */
        static const uint32_t POLY_STEP[5] = {0u, 1u, 3u, 1u, 2u};
        return (i + POLY_STEP[i % 5u]) % len;
    }
    case AM_EUCLID: {
        uint32_t k = ac->euclid_k ? (uint32_t)ac->euclid_k : 5u;
        uint32_t n = ac->euclid_k ? 16u : 8u;
        if (!ul_arp_euclid_hit(i, k, n)) {
            rt->skip_step = 1u;
            return 0u;
        }
        /* Advance pitch only on active Euclidean pulses */
        uint32_t p_idx = (i * k) / n;
        return p_idx % len;
    }
    case AM_MARKOV: {
        uint32_t cur = rt->markov_st % len;
        uint32_t r = rng() % 100u;
        if (len > 1u) {
            if (r < 45u)      cur = (cur + 1u) % len;
            else if (r < 70u) cur = (cur + len - 1u) % len;
            else if (r < 85u) cur = (cur + 2u) % len;
            else if (r < 95u) cur = len - 1u;
            else              cur = 0u;
        }
        rt->markov_st = (uint8_t)cur;
        return cur;
    }
    case AM_BROKEN: {
        /* Broken chord contour: skips thirds/fifths before filling inner voices */
        static const uint8_t BROKEN[8] = {0u, 2u, 1u, 3u, 2u, 4u, 3u, 1u};
        return (uint32_t)BROKEN[i & 7u] % len;
    }
    case AM_HOLLOW: {
        /* Hollow outer-voice emphasis: skips central interval on >= 3 notes */
        if (len <= 2u) return i % len;
        uint32_t phase = i & 5u;
        if ((i & 3u) == 0u) return 0u;
        if ((i & 3u) == 1u) return len - 1u;
        if ((i & 3u) == 2u) return (phase >= 3u) ? (len - 2u) : 0u;
        return len - 1u;
    }
    default:
        return i % len;
    }
}

static uint8_t ul_arp_process_note(track_t *t, uint8_t note, uint32_t vel, uint32_t period)
{
    uint32_t ti = trk_index(t) % NTRK;
    const ul_arp_cfg_t *ac = &ul_arp_cfg[ti];
    ul_arp_rt_t *rt = &ul_arp_rt[ti];
    int32_t out = (int32_t)note;

    /* Octave jump probability */
    if (ac->oct_prob && (rng() % 100u) < ac->oct_prob) {
        int32_t dir = ((rng() & 3u) == 0u) ? -12 : 12;
        out = clamp(out + dir, 24, 108);
    }

    /* Mutate (scale-snapped harmonic variation) */
    if (ac->mutate && (rng() % 100u) < ac->mutate) {
        static const int8_t OFF[6] = {2, -2, 4, 7, -5, 5};
        int32_t delta = (int32_t)OFF[rng() % 6u];
        out = (int32_t)ts_snap_to_scale(t, clamp(out + delta, 24, 108));
    }

    /* Micro-ratchet roll (x2 or x3 rapid repeats inside step period) */
    rt->rat_left = 0u;
    if (ac->ratch_prob && period > 256u && (rng() % 100u) < ac->ratch_prob) {
        uint32_t cnt = ((rng() % 100u) < (uint32_t)(ac->ratch_prob / 2u)) ? 3u : 2u;
        rt->rat_left = (uint8_t)(cnt - 1u);
        rt->rat_dur = period / cnt;
        if (rt->rat_dur < 64u) rt->rat_dur = 64u;
        rt->rat_rem = rt->rat_dur;
    }

    /* Push to 16-step live ring buffer for visualizer & ARP -> SEQ capture */
    uint32_t w = rt->hist_w & 15u;
    rt->hist_note[w] = (uint8_t)out;
    rt->hist_vel[w] = (uint8_t)clamp((int32_t)vel, 1, 127);
    rt->hist_rat[w] = (uint8_t)(rt->rat_left + 1u);
    rt->hist_w = (uint8_t)((w + 1u) & 15u);
    if (rt->hist_cnt < 16u) rt->hist_cnt++;

    return (uint8_t)out;
}

static void ul_arp_ratchet_tick(track_t *t, uint32_t n)
{
    uint32_t ti = trk_index(t) % NTRK;
    ul_arp_rt_t *rt = &ul_arp_rt[ti];
    if (!rt->rat_left || !t->arp_note) return;
    if (rt->rat_rem > n) {
        rt->rat_rem -= n;
        return;
    }
    /* Re-trigger same arp pitch as a micro-ratchet hit */
    uint8_t nte = t->arp_note;
    rt->rat_left--;
    rt->rat_rem = rt->rat_dur;
    trk_note_off(t, nte);
    trk_note_on(t, nte, 92u);
    t->arp_off = (rt->rat_dur * 3u) >> 2;
}

static uint32_t ul_arp_capture_to_seq(uint32_t ti)
{
    ti %= NTRK;
    track_t *t = &trk[ti];
    ul_arp_rt_t *rt = &ul_arp_rt[ti];
    uint32_t cnt = rt->hist_cnt ? (uint32_t)rt->hist_cnt : 0u;
    uint32_t i, start;
    if (!cnt) return 0u;
    if (cnt > 16u) cnt = 16u;
    /* Save undo snapshot */
    for (i = 0; i < 16u; i++) rt->undo_step[i] = t->step[i];
    rt->undo_slen = (uint16_t)t->p[P_SLEN];
    rt->undo_valid = 1u;

    start = (rt->hist_cnt >= 16u) ? (uint32_t)rt->hist_w : 0u;
    for (i = 0; i < cnt; i++) {
        uint32_t idx = (start + i) & 15u;
        step_t *s = &t->step[i];
        memset(s, 0, sizeof(*s));
        s->time = ST_NOTE;
        s->n = 1u;
        s->note[0] = rt->hist_note[idx] ? rt->hist_note[idx] : 60u;
        step_set_vel(s, rt->hist_vel[idx] ? rt->hist_vel[idx] : 100u);
        if (rt->hist_rat[idx] > 1u)
            step_set_ratchet(s, clamp((int32_t)rt->hist_rat[idx], 1, 4));
        sk_step[ti][i] = 0u;
    }
    t->p[P_SLEN] = (int16_t)cnt;
    t->seq_active = 1u;
    rt->last_cap = (uint16_t)cnt;
    return cnt;
}

static int ul_arp_undo_capture(uint32_t ti)
{
    ti %= NTRK;
    track_t *t = &trk[ti];
    ul_arp_rt_t *rt = &ul_arp_rt[ti];
    uint32_t i;
    if (!rt->undo_valid) return 0;
    for (i = 0; i < 16u; i++) t->step[i] = rt->undo_step[i];
    t->p[P_SLEN] = (int16_t)rt->undo_slen;
    rt->undo_valid = 0u;
    return 1;
}

#endif /* UNLEASHED_UL_SEQ_ARP_C */
