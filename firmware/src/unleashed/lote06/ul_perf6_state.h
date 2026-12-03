/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Lote 06 (v0.23) State & Data Model:
 *   - Engine #50 GRNSM telemetry & live audio-in freeze snapshot
 *   - Multi-FX Slot 3 (INSERT 3) configuration in .pool (0 = bypassed) */
#ifndef UNLEASHED_UL_PERF6_STATE_H
#define UNLEASHED_UL_PERF6_STATE_H

/* 3rd serial per-track insert FX slot (reuses ul_ins2_cfg_t uniformly) */
static ul_ins2_cfg_t ul_ins3[NTRK] __attribute__((section(".pool")));

/* #50 GRNSM runtime telemetry per track (active grains & peak level) */
static uint8_t ul_grn_active_v[NTRK];
static uint8_t ul_grn_cur_bank[NTRK];
static int16_t ul_grn_peak[NTRK];

/* Lote L6 (v0.38): SCMP beat-locked sidechain clock phase & per-track gain reduction telemetry */
static volatile uint32_t ul_scmp_beat_ph;
static int16_t           ul_scmp_gain_q15[NTRK];

/* Lote 06 / L6 insert algorithms (38..45, processed in fx_ins_ul / ul_perf6_ins.c) */
static void ul_perf6_ins_run(uint32_t si, void *u_void, int32_t *b, uint32_t n,
                             int32_t tw, uint32_t ty, int32_t a, int32_t pb, int32_t pc,
                             int32_t *w_inout, uint32_t ti);

#endif /* UNLEASHED_UL_PERF6_STATE_H */
