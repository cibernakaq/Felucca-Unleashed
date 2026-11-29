/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Frederic Valente (@fvalente), Guillermo Lauria (Quantum GammaWave)
 * Adapted for Felucca Unleashed: Live MIDI Punch-In FX on the FX hold layer (PF_VIB .. PF_RND).
 * Zero overhead and bit-identical when idle. */
#ifndef UNLEASHED_QG_PFX_H
#define UNLEASHED_QG_PFX_H

/* Bits in perf_held / perf_latched corresponding to PF_VIB .. PF_RND (defined in perform.c) */
#define QGP_MASK (PF_BIT(PF_VIB) | PF_BIT(PF_DIVE) | PF_BIT(PF_STUT8) | PF_BIT(PF_STUT16) | \
                  PF_BIT(PF_HALF) | PF_BIT(PF_DSHT) | PF_BIT(PF_DLNG) | PF_BIT(PF_ATK) | PF_BIT(PF_RND))

static struct {
    uint32_t blk, vph, dvn, seed;
    int16_t vib_pit;                         /* global VIBRATO + DIVE pitch offset, 1/16 semitones */
    uint8_t active_mask;                     /* bits 0..3: track has temporary param overrides to restore */
    uint8_t half_on;                         /* 1/2 TEMPO active */
    uint8_t half_flip[NPART];                /* alternating tick skip per track */
    uint8_t rnd_on;                          /* RANDOM active */
    uint8_t rep_on;                          /* STUT 1/8 or 1/16 active */
    uint8_t dec_on[NPART], atk_on[NPART];
    int16_t keep[NPART][4];                  /* saved DEC, REL, ATK, SUS */
    /* Stutter last-chord capture per track */
    uint32_t lblk[NPART];
    uint8_t ln[NPART][4], lv[NPART][4], lnn[NPART];
    uint8_t sn[NPART][4], snn[NPART];        /* currently sounding stutter notes */
    uint32_t sc[NPART];
    uint8_t in_rep;
} qgp = {.seed = 0x9E3779B9u};

static int32_t qgp_pit_of(uint32_t ti)
{
    (void)ti;
    return (int32_t)qgp.vib_pit;
}

static int qgp_holds(void)
{
    return !qgp.in_rep && qgp.rep_on != 0u;
}

static inline int qgp_half_skip(uint32_t ti)
{
    if (!qgp.half_on)
        return 0;
    qgp.half_flip[ti % NPART] ^= 1u;
    return qgp.half_flip[ti % NPART] != 0u;
}

/* Called before trk_note_on starts a note: captures chords for STUTTER & returns random pitch offset (st) */
static int32_t qgp_on_note(track_t *t, uint32_t note, uint32_t vel)
{
    uint32_t ti = (uint32_t)(t - trk) % NPART;
    if (!qgp.in_rep) {
        if (qgp.lblk[ti] != qgp.blk) {
            qgp.lblk[ti] = qgp.blk;
            qgp.lnn[ti] = 0;
        }
        if (qgp.lnn[ti] < 4u) {
            qgp.ln[ti][qgp.lnn[ti]] = (uint8_t)note;
            qgp.lv[ti][qgp.lnn[ti]] = (uint8_t)vel;
            qgp.lnn[ti]++;
        }
    }
    if (qgp.rnd_on) {
        static const int8_t R[8] = {0, 0, 12, -12, 7, -5, 0, 12};
        qgp.seed = qgp.seed * 1664525u + 1013904223u;
        if (ENGINES[eng_idx(t->eng_req)]->oneshot)
            return (int32_t)(qgp.seed >> 29) - 3;
        return R[qgp.seed >> 29];
    }
    return 0;
}

static void qgp_hush(uint32_t ti)
{
    uint32_t j;
    track_t *t = &trk[ti];
    for (j = 0; j < qgp.snn[ti]; j++)
        trk_note_off(t, qgp.sn[ti][j]);
    qgp.snn[ti] = 0;
}

static void qgp_fire(uint32_t ti)
{
    uint32_t j;
    track_t *t = &trk[ti];
    qgp_hush(ti);
    qgp.in_rep = 1;
    for (j = 0; j < qgp.lnn[ti]; j++) {
        trk_note_on(t, qgp.ln[ti][j], qgp.lv[ti][j]);
        qgp.sn[ti][j] = qgp.ln[ti][j];
    }
    qgp.snn[ti] = qgp.lnn[ti];
    qgp.in_rep = 0;
}

static __attribute__((noinline)) void qgp_block(uint32_t n)
{
    uint32_t on = perf_kill ? 0u : ((perf_held | perf_latched) & QGP_MASK);
    uint32_t b, k, rep, per;
    qgp.blk++;
    if (!on && !qgp.vib_pit && !qgp.rep_on && !qgp.half_on && !qgp.rnd_on && !qgp.active_mask)
        return;
    b = beat_samples();
    /* VIBRATO (±0.5 st @ 5.4 Hz) & DIVE (-2 octaves over 1 beat, quadratic curve) */
    qgp.vph = (on & PF_BIT(PF_VIB)) ? qgp.vph + n * 8u : 0u;
    qgp.dvn = (on & PF_BIT(PF_DIVE)) ? (qgp.dvn < b ? qgp.dvn + n : b) : 0u;
    {
        uint32_t x = b ? qgp.dvn * 256u / b : 0u;
        qgp.vib_pit = (int16_t)(((on & PF_BIT(PF_VIB)) ? ((osc_sine(qgp.vph << 16) * 8) >> 15) : 0) -
                                (int32_t)((384u * x * x) >> 16));
    }
    qgp.half_on = (on & PF_BIT(PF_HALF)) ? 1u : 0u;
    qgp.rnd_on = (on & PF_BIT(PF_RND)) ? 1u : 0u;
    rep = on & (PF_BIT(PF_STUT8) | PF_BIT(PF_STUT16));
    per = (rep & PF_BIT(PF_STUT16)) ? (b / 4u) : (b / 2u);
    if (per < CTL)
        per = CTL;
    if (rep && !qgp.rep_on) {
        for (k = 0; k < NPART; k++)
            qgp.sc[k] = per;
    } else if (!rep && qgp.rep_on) {
        for (k = 0; k < NPART; k++)
            qgp_hush(k);
    }
    qgp.rep_on = rep ? 1u : 0u;
    qgp.active_mask = 0;
    for (k = 0; k < NPART; k++) {
        track_t *t = &trk[k];
        int oneshot = ENGINES[eng_idx(t->engine)]->oneshot;
        qgp.dec_on[k] = 0;
        qgp.atk_on[k] = 0;
        if (rep && qgp.lnn[k]) {
            qgp.sc[k] += n;
            if (qgp.sc[k] >= per) {
                qgp.sc[k] = qgp.sc[k] - per < per ? qgp.sc[k] - per : 0u;
                qgp_fire(k);
            } else if (qgp.snn[k] && qgp.sc[k] >= per / 2u) {
                qgp_hush(k);
            }
        }
        if (on & (PF_BIT(PF_DSHT) | PF_BIT(PF_DLNG))) {
            int sh = (on & PF_BIT(PF_DSHT)) != 0u;
            qgp.dec_on[k] = 1;
            qgp.active_mask |= (uint8_t)(1u << k);
            if (oneshot) {
                qgp.keep[k][0] = t->p[P_E3];
                t->p[P_E3] = (int16_t)clamp(t->p[P_E3] + (sh ? -40 : 40), 0, 127);
            } else {
                qgp.keep[k][0] = t->p[P_DEC];
                qgp.keep[k][1] = t->p[P_REL];
                qgp.keep[k][3] = t->p[P_SUS];
                t->p[P_DEC] = (int16_t)(sh ? t->p[P_DEC] / 3 : t->p[P_DEC] + (127 - t->p[P_DEC]) * 2 / 3);
                t->p[P_REL] = (int16_t)(sh ? t->p[P_REL] / 3 : t->p[P_REL] + (127 - t->p[P_REL]) * 2 / 3);
                if (sh)
                    t->p[P_SUS] = 0;
            }
        }
        if ((on & PF_BIT(PF_ATK)) && !oneshot) {
            qgp.atk_on[k] = 1;
            qgp.active_mask |= (uint8_t)(1u << k);
            qgp.keep[k][2] = t->p[P_ATK];
            t->p[P_ATK] = (int16_t)(t->p[P_ATK] + (127 - t->p[P_ATK]) * 2 / 3);
        }
    }
}

static __attribute__((noinline)) void qgp_end(void)
{
    uint32_t k;
    if (!qgp.active_mask)
        return;
    for (k = 0; k < NPART; k++) {
        track_t *t = &trk[k];
        int oneshot = ENGINES[eng_idx(t->engine)]->oneshot;
        if (qgp.dec_on[k]) {
            if (oneshot) {
                t->p[P_E3] = qgp.keep[k][0];
            } else {
                t->p[P_DEC] = qgp.keep[k][0];
                t->p[P_REL] = qgp.keep[k][1];
                t->p[P_SUS] = qgp.keep[k][3];
            }
            qgp.dec_on[k] = 0;
        }
        if (qgp.atk_on[k]) {
            t->p[P_ATK] = qgp.keep[k][2];
            qgp.atk_on[k] = 0;
        }
    }
    qgp.active_mask = 0;
}

#endif /* UNLEASHED_QG_PFX_H */
