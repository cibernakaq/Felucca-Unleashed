/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote B (v0.26): Modern Arpeggiator Extensions & Live Pattern Capture State */
#ifndef UNLEASHED_UL_SEQ_ARP_STATE_H
#define UNLEASHED_UL_SEQ_ARP_STATE_H

typedef struct {
    uint8_t ratch_prob; /* 0..100% probability of x2..x3 micro-ratchet per arp trigger */
    uint8_t oct_prob;   /* 0..100% probability of +/-1 octave jump per arp step */
    uint8_t mutate;     /* 0..100% scale-snapped harmonic mutation (dice / spice) */
    uint8_t euclid_k;   /* 0=auto (5/8 in AM_EUCLID), 1..16=explicit pulses over 16 steps */
} ul_arp_cfg_t;

typedef struct {
    uint8_t  hist_note[16];
    uint8_t  hist_vel[16];
    uint8_t  hist_rat[16];
    uint8_t  hist_w, hist_cnt;
    uint8_t  markov_st;
    uint8_t  skip_step;
    uint8_t  rat_left;
    uint32_t rat_dur, rat_rem;
    step_t   undo_step[16];
    uint16_t undo_slen;
    uint8_t  undo_valid;
    uint16_t last_cap;
} ul_arp_rt_t;

static ul_arp_cfg_t ul_arp_cfg[NTRK] __attribute__((section(".pool")));
static ul_arp_rt_t  ul_arp_rt[NTRK]  __attribute__((section(".pool")));

static uint32_t ul_arp_pick(track_t *t, uint32_t m, const uint32_t *list, uint32_t len);
static uint8_t  ul_arp_process_note(track_t *t, uint8_t note, uint32_t vel, uint32_t period);
static void     ul_arp_ratchet_tick(track_t *t, uint32_t n);
static uint32_t ul_arp_capture_to_seq(uint32_t ti);
static int      ul_arp_undo_capture(uint32_t ti);
static uint32_t ts_commit_to_steps(uint32_t ti, uint32_t bars, uint32_t prt_mode);
static int      ts_undo_commit(uint32_t ti);

#endif /* UNLEASHED_UL_SEQ_ARP_STATE_H */
