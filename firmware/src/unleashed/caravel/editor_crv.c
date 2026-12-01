/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Editor Command 99 (ED_CRV): Caravel features control & inspection
 *   op 0: GET AFTERBURNER   [0]                                           -> [0, on, time(10..60), amt, damp]
 *   op 1: SET AFTERBURNER   [1, on, time, amt, damp]                      -> [1, rc]
 *   op 2: GET TRACK FILTER  [2, trk]                                      -> [2, trk, filt+64]
 *   op 3: SET TRACK FILTER  [3, trk, filt+64]                             -> [3, rc]
 *   op 4: GET LFO2          [4, trk]                                      -> [4, trk, rate, wave, phs, fade, sync, trig, pol]
 *   op 5: SET LFO2          [5, trk, rate, wave, phs, fade, sync, trig, pol] -> [5, rc]
 *   op 6: GET CHORD EXT     [6, trk]                                      -> [6, trk, src, ext, oct+2, mode, nactive, n0, n1, n2]
 *   op 7: SET CHORD EXT     [7, trk, src, ext, oct+2, mode]               -> [7, rc]
 *   op 8: CAPTURE INSPECT   [8, trk]                                      -> [8, trk, state, len_idx, quant, rn, ln]
 *   op 9: CAPTURE CMD       [9, trk, subop, val]                          -> [9, rc, state, ln]
 *         subop: 0=REC, 1=TOGGLE, 2=WIPE, 3=SET_LEN(0..5), 4=SET_QUANT(0..5)
 *   op 10: LOAD INIT        [10, trk, eng]                                -> [10, rc, trk, eng]
 *   op 11: BROWSER AUDIT    [11, eng]                                     -> [11, eng, npresets, abbr_len, cat_ok, init_total]
 *   op 12: GET PARTS        [12]                                          -> [12, mode, split+36, off_m, lyr_m, slo_m, shi_m]
 *   op 13: SET PARTS        [13, mode, split+36, off_m, lyr_m, slo_m, shi_m] -> [13, rc]
 *   op 14: GET CURVE        [14]                                          -> [14, pro_flag]
 *   op 15: SET CURVE        [15, pro_flag]                                -> [15, rc] */
#define ED_CRV 99u

static int ed_crv_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t op;
    if (cmd != ED_CRV)
        return 0;
    afb_ensure_defaults();
    lfo2_ensure_defaults();
    cap_ensure_defaults();
    op = n ? a[0] : 127u;

    if (op == 0u) {
        ed_b(0u);
        ed_b(afb_cfg.on);
        ed_b(afb_cfg.time);
        ed_b(afb_cfg.amt);
        ed_b(afb_cfg.damp);
        return 1;
    }
    if (op == 1u) {
        uint32_t rc = (n < 5u || a[1] > 1u || a[2] < 10u || a[2] > 60u || a[3] > 127u || a[4] > 127u) ? 1u : 0u;
        if (!rc) {
            afb_cfg.on = a[1];
            afb_cfg.time = a[2];
            afb_cfg.amt = a[3];
            afb_cfg.damp = a[4];
            ui.force = 1;
        }
        ed_b(1u);
        ed_b(rc);
        return 1;
    }
    if (op == 2u) {
        if (n < 2u || a[1] >= NTRK) {
            ed_b(2u);
            ed_b(127u);
            return 1;
        }
        ed_b(2u);
        ed_b(a[1]);
        ed_b((uint32_t)((int32_t)crv_filt[a[1]] + 64));
        return 1;
    }
    if (op == 3u) {
        uint32_t rc = (n < 3u || a[1] >= NTRK || a[2] > 127u) ? 1u : 0u;
        if (!rc) {
            crv_filt[a[1]] = (int8_t)((int32_t)a[2] - 64);
            ui.force = 1;
        }
        ed_b(3u);
        ed_b(rc);
        return 1;
    }
    if (op == 4u) {
        if (n < 2u || a[1] >= NTRK) {
            ed_b(4u);
            ed_b(127u);
            return 1;
        }
        {
            const lfo2_cfg_t *c = &lfo2_cfg[a[1]];
            uint32_t k;
            ed_b(4u);
            ed_b(a[1]);
            for (k = 0; k < L2_N; k++)
                ed_b(c->p[k]);
        }
        return 1;
    }
    if (op == 5u) {
        uint32_t rc = (n < 9u || a[1] >= NTRK || a[2] > 127u || a[3] >= NELEM(N_LWAVE) ||
                       a[4] > 127u || a[5] > 127u || a[6] >= NELEM(N_LSYNC) ||
                       a[7] > 1u || a[8] > 1u) ? 1u : 0u;
        if (!rc) {
            lfo2_cfg_t *c = &lfo2_cfg[a[1]];
            uint32_t k;
            for (k = 0; k < L2_N; k++)
                c->p[k] = a[2u + k];
            ui.force = 1;
        }
        ed_b(5u);
        ed_b(rc);
        return 1;
    }
    if (op == 6u) {
        if (n < 2u || a[1] >= NTRK) {
            ed_b(6u);
            ed_b(127u);
            return 1;
        }
        {
            const cext_cfg_t *c = &cext_cfg[a[1]];
            const cext_st_t *st = &cext_st[a[1]];
            ed_b(6u);
            ed_b(a[1]);
            ed_b(c->src);
            ed_b(c->ext);
            ed_b((uint32_t)((int32_t)c->oct + 2));
            ed_b(c->mode);
            ed_b(st->nactive);
            ed_b(st->nactive > 0u ? st->active[0] : 0u);
            ed_b(st->nactive > 1u ? st->active[1] : 0u);
            ed_b(st->nactive > 2u ? st->active[2] : 0u);
        }
        return 1;
    }
    if (op == 7u) {
        uint32_t rc = (n < 6u || a[1] >= NTRK || a[2] > NTRK || a[3] > 2u || a[4] > 4u || a[5] > 1u) ? 1u : 0u;
        if (!rc) {
            cext_cfg_t *c = &cext_cfg[a[1]];
            c->src = a[2];
            c->ext = a[3];
            c->oct = (int8_t)((int32_t)a[4] - 2);
            c->mode = a[5];
            cext_sync_follower(a[1]);
            ui.force = 1;
        }
        ed_b(7u);
        ed_b(rc);
        return 1;
    }
    if (op == 8u) {
        if (n < 2u || a[1] >= NTRK) {
            ed_b(8u);
            ed_b(127u);
            return 1;
        }
        {
            uint32_t ti = a[1];
            ed_b(8u);
            ed_b(ti);
            ed_b(cap.state[ti]);
            ed_b(cap.len_idx[ti]);
            ed_b(cap.quant[ti]);
            ed_b(cap.rn[ti] > 127u ? 127u : cap.rn[ti]);
            ed_b(cap.ln[ti] > 127u ? 127u : cap.ln[ti]);
        }
        return 1;
    }
    if (op == 9u) {
        uint32_t ti = n >= 2u ? a[1] : 255u;
        uint32_t sub = n >= 3u ? a[2] : 255u;
        uint32_t val = n >= 4u ? a[3] : 0u;
        uint32_t rc = (ti >= NTRK || sub > 4u) ? 1u : 0u;
        if (!rc) {
            switch (sub) {
            case 0u:
                if (!cap_rec(ti))
                    rc = 2u;
                break;
            case 1u:
                cap_toggle(ti);
                break;
            case 2u:
                cap_wipe(ti);
                break;
            case 3u:
                if (val > 5u) rc = 1u;
                else cap.len_idx[ti] = (uint8_t)val;
                break;
            default:
                if (val > 5u) rc = 1u;
                else cap_set_quant(ti, val);
                break;
            }
            ui.force = 1;
        }
        ed_b(9u);
        ed_b(rc);
        ed_b(ti < NTRK ? cap.state[ti] : 0u);
        ed_b(ti < NTRK ? (cap.ln[ti] > 127u ? 127u : cap.ln[ti]) : 0u);
        return 1;
    }
    if (op == 10u) {
        uint32_t ti = n >= 2u ? a[1] : 255u;
        uint32_t ei = n >= 3u ? a[2] : 255u;
        uint32_t rc = (ti >= NTRK || ei >= NENGINES || !eng_ok(ei)) ? 1u : 0u;
        if (!rc)
            preset_load_init_of(&trk[ti], ei);
        ed_b(10u);
        ed_b(rc);
        ed_b(ti < NTRK ? ti : 0u);
        ed_b(ei < NENGINES ? ei : 0u);
        return 1;
    }
    if (op == 11u) {
        uint32_t ei = n >= 2u ? a[1] : 255u;
        if (ei >= NENGINES || !eng_ok(ei)) {
            ed_b(11u);
            ed_b(127u);
            return 1;
        }
        {
            const engine_t *en = ENGINES[ei];
            const char *ab = eng_abbr(en->name);
            const char *cs = ei < NELEM(PRESET_CAT) && PRESET_CAT[ei] ? PRESET_CAT[ei] : "";
            uint32_t alen = str_len(ab), clen = str_len(cs);
            uint32_t cat_ok = (clen >= en->npresets) ? 1u : 0u;
            uint32_t init_cnt = 0u, r;
            for (r = 0; r < NENG_SHOWN; r++) {
                uint32_t e2 = eng_vis(r);
                init_cnt += eng_init_extra(e2) + (eng_has_native_init(e2) ? 1u : 0u);
            }
            ed_b(11u);
            ed_b(ei);
            ed_b(en->npresets > 127u ? 127u : en->npresets);
            ed_b(alen > 127u ? 127u : alen);
            ed_b(cat_ok);
            ed_b(init_cnt > 127u ? 127u : init_cnt);
        }
        return 1;
    }
    if (op == 12u) {
        parts_normalize();
        ed_b(12u);
        ed_b((uint32_t)parts_mode());
        ed_b((uint32_t)(clamp(song.g[G_INFO], -36, 36) + 36));
        ed_b(parts_off_mask());
        ed_b(parts_lyr_mask());
        ed_b(parts_spl_lo());
        ed_b(parts_spl_hi());
        return 1;
    }
    if (op == 13u) {
        uint32_t rc = (n < 7u || a[1] >= PT_N || a[2] > 72u || a[3] > 15u ||
                       parts_pop4(a[3]) > 3u || a[4] > 15u || a[5] > 15u || a[6] > 15u) ? 1u : 0u;
        if (!rc) {
            uint32_t prev_off = parts_off_mask(), ti;
            song.g[G_SYNC] = (int16_t)a[1];
            song.g[G_INFO] = (int16_t)((int32_t)a[2] - 36);
            parts_write(a[3], a[4], a[5], a[6]);
            for (ti = 0; ti < NTRK; ti++)
                if (((a[3] >> ti) & 1u) && !((prev_off >> ti) & 1u))
                    part_silence_track(ti);
            ui.force = 1;
        }
        ed_b(13u);
        ed_b(rc);
        return 1;
    }
    if (op == 14u) {
        ed_b(14u);
        ed_b(ul_curve_pro ? 1u : 0u);
        return 1;
    }
    if (op == 15u) {
        uint32_t rc = (n < 2u || a[1] > 1u) ? 1u : 0u;
        if (!rc) {
            ui_ul_prefs = (uint8_t)(a[1] ? (ui_ul_prefs & ~UL_PREF_STOCK) : (ui_ul_prefs | UL_PREF_STOCK));
            ul_curve_pro = a[1];
            ui.force = 1;
        }
        ed_b(15u);
        ed_b(rc);
        return 1;
    }
    if (op == 16u) {
        uint32_t k;
        ed_b(16u);
        ed_b(fs1.ready);
        ed_b(fs1.available);
        ed_b(fs1.job);
        ed_b(fs1.kind);
        for (k = 0; k < FS1_KIND_N; k++)
            ed_b(fs1.count[k]);
        return 1;
    }
    if (op == 17u) {
        char nm[FS1_NAME_LEN];
        uint32_t j = 0;
        if (n >= 2u && a[1] < FS1_KIND_N) {
            for (j = 0; j + 2u < n && j < FS1_NAME_LEN - 1u; j++)
                nm[j] = (char)a[j + 2u];
            nm[j] = 0;
            {
                int rc = fs1_save_named(a[1], j ? nm : 0);
                ed_b(17u);
                ed_b(rc > 0 ? 0u : 1u);
                return 1;
            }
        }
        ed_b(17u);
        ed_b(2u);
        return 1;
    }
    if (op == 18u) {
        char nm[FS1_NAME_LEN];
        uint32_t j = 0;
        if (n >= 3u && a[1] < FS1_KIND_N) {
            for (j = 0; j + 2u < n && j < FS1_NAME_LEN - 1u; j++)
                nm[j] = (char)a[j + 2u];
            nm[j] = 0;
            {
                int rc = fs1_start_read(a[1], nm, fs1_on_read_done);
                ed_b(18u);
                ed_b(rc > 0 ? 0u : 1u);
                return 1;
            }
        }
        ed_b(18u);
        ed_b(2u);
        return 1;
    }
    if (op == 19u) {
        uint32_t k = (n >= 2u && a[1] < FS1_KIND_N) ? a[1] : fs1.kind;
        int rc = fs1_start_list(k);
        ed_b(19u);
        ed_b(rc > 0 ? 0u : 1u);
        ed_b(fs1.count[k]);
        return 1;
    }
    if (op == 20u) {
        uint32_t ti = (n >= 2u ? a[1] : song.sel) % NTRK;
        ul_ins2_cfg_t *c2 = &ul_ext.ins2[ti];
        if (n >= 7u) {
            c2->type = a[2] < IT_N ? a[2] : 0u;
            c2->a = a[3] <= 127u ? a[3] : 127u;
            c2->b = a[4] <= 127u ? a[4] : 127u;
            c2->c = a[5] <= 127u ? a[5] : 127u;
            c2->mix = a[6] <= 127u ? a[6] : 127u;
            ui.force = 1;
        }
        ed_b(20u);
        ed_b(ti);
        ed_b(c2->type);
        ed_b(c2->a);
        ed_b(c2->b);
        ed_b(c2->c);
        ed_b(c2->mix);
        return 1;
    }
    if (op == 21u) {
        if (n >= 2u) {
            uint32_t off = a[1] != 0u;
            ui_ul_prefs = (uint8_t)(off ? (ui_ul_prefs | UL_PREF_FX_OFF) : (ui_ul_prefs & ~UL_PREF_FX_OFF));
            fx_all_off = (uint8_t)off;
            ui.force = 1;
        }
        ed_b(21u);
        ed_b(fx_all_off ? 1u : 0u);
        return 1;
    }
    if (op == 22u) {
        uint32_t sub = n >= 2u ? a[1] : 0u;
        if (sub == 1u && n >= 5u) {
            uint32_t b = (uint32_t)a[2] | ((uint32_t)a[3] << 7);
            uint32_t pos = a[4] <= 100u ? a[4] : 100u;
            mph_set(b, pos);
            ui.force = 1;
        } else if (sub == 2u && n >= 3u) {
            ui.mph_amt = (uint8_t)clamp((int32_t)a[2], 1, 127);
            mph_mutate();
            ui.force = 1;
        }
        ed_b(22u);
        ed_b(ui.mph_b & 0x7Fu);
        ed_b(ui.mph_b >> 7);
        ed_b(ui.mph_pos);
        ed_b(ui.mph_amt ? ui.mph_amt : 40u);
        return 1;
    }
    if (op == 23u) {
        uint32_t ti = (n >= 2u ? a[1] : song.sel) % NTRK;
        if (n >= 5u) {
            ul_ext.cmem[ti][0] = a[2] < 32u ? a[2] : 31u;
            ul_ext.cmem[ti][1] = a[3] < 32u ? a[3] : 31u;
            ul_ext.cmem[ti][2] = a[4] < 32u ? a[4] : 31u;
            if (n >= 6u && a[5])
                trk[ti].p[P_CHRD] = CH_MEM;
            ui.force = 1;
        }
        ed_b(23u);
        ed_b(ti);
        ed_b(ul_ext.cmem[ti][0]);
        ed_b(ul_ext.cmem[ti][1]);
        ed_b(ul_ext.cmem[ti][2]);
        ed_b((uint32_t)trk[ti].p[P_CHRD]);
        return 1;
    }
    if (op == 24u) {
        uint32_t i, h = 2166136261u, nz = 0;
        if (n >= 2u) {
            ui_ul_g3d = a[1] < 13u ? a[1] : 0u;
            ui.force = 1;
        }
        if (ui_ul_g3d) {
            uint32_t k = g3_kind();
            cv_begin(240, graph_h(), T_BG);
            cv_rrect(3, 0, 234, graph_h(), 5, T_SURF, T_BG);
            cv_bg = T_SURF;
            if (k && k != G3_TRACKS)
                g3_draw(k);
            for (i = 0; i < 240u * (uint32_t)graph_h(); i++) {
                uint16_t px = cv_px[i];
                if (px != swap16(T_SURF) && px != swap16(T_BG))
                    nz++;
                h = (h ^ px) * 16777619u;
            }
        }
        ed_b(24u);
        ed_b(ui_ul_g3d);
        ed_b(g3_kind());
        ed_b(g3_style());
        ed_b(nz ? 1u : 0u);
        ed_b(h & 0x7Fu);
        ed_b((h >> 7) & 0x7Fu);
        ed_b((h >> 14) & 0x7Fu);
        ed_b((h >> 21) & 0x7Fu);
        return 1;
    }
    if (op == 25u) { /* GET/SET DUELL Voice Chain: [25, subop(0=get,1=set), trk, sub_lvl, sub_w, sub_oct, sub_harm, f2_ty, f2_cut, f2_res, f2_drv, f2_rte, f2_bld+64, f2_lnk, f2_env+64, f2_ktr, drift, trim+64, cyc_m, cyc_r, cyc_f, cyc_c+64, cyc_s] */
        uint32_t sub = n >= 2u ? a[1] : 0u;
        uint32_t ti = (n >= 3u ? a[2] : song.sel) % NTRK;
        ul_duell_trk_t *d = &ul_ext.duell[ti];
        if (sub == 1u && n >= 23u) {
            d->sub_lvl = a[3] & 127u;
            d->sub_wave = a[4] & 3u;
            d->sub_oct = a[5] <= 2u ? a[5] : 2u;
            d->sub_harm = a[6] & 127u;
            d->f2_type = a[7] < F2_N ? a[7] : 0u;
            duell_f2_cut_set(d, (int32_t)(a[8] & 127u));
            d->f2_res = a[9] & 127u;
            d->f2_drv = a[10] & 127u;
            d->f2_route = a[11] & 1u;
            d->f2_blend = (int8_t)(clamp((int32_t)a[12] - 64, -64, 63) - 63);
            d->f2_link = a[13] & 1u;
            d->f2_env = (int8_t)clamp((int32_t)a[14] - 64, -64, 63);
            d->f2_ktrk = a[15] & 127u;
            d->drift = a[16] & 127u;
            duell_trim_set(d, (int32_t)(a[17] & 127u));
            d->cyc_mode = a[18] & 1u;
            duell_cyc_rise_set(d, (int32_t)(a[19] & 127u));
            duell_cyc_fall_set(d, (int32_t)(a[20] & 127u));
            d->cyc_curve = (int8_t)clamp((int32_t)a[21] - 64, -64, 63);
            d->cyc_sync = a[22] & 1u;
            ui.force = 1;
        }
        ed_b(25u);
        ed_b(ti);
        ed_b(d->sub_lvl); ed_b(d->sub_wave); ed_b(d->sub_oct); ed_b(d->sub_harm);
        ed_b(d->f2_type); ed_b((uint32_t)duell_f2_cut_get(d)); ed_b(d->f2_res); ed_b(d->f2_drv);
        ed_b(d->f2_route); ed_b((uint32_t)(63 + (int32_t)d->f2_blend + 64)); ed_b(d->f2_link); ed_b((uint32_t)((int32_t)d->f2_env + 64));
        ed_b(d->f2_ktrk); ed_b(d->drift); ed_b((uint32_t)duell_trim_get(d));
        ed_b(d->cyc_mode); ed_b((uint32_t)duell_cyc_rise_get(d)); ed_b((uint32_t)duell_cyc_fall_get(d));
        ed_b((uint32_t)((int32_t)d->cyc_curve + 64)); ed_b(d->cyc_sync);
        return 1;
    }
    if (op == 26u) { /* GET/SET DUELL FX/Perf: [26, sub(0=get,1=set), bbd_on, bbd_hiss, rev_lc, warm, bmono, dk_src, dk_ch, dk_not, dly_ev, xfade, duel, wild] */
        if (n >= 2u && a[1] == 1u && n >= 14u) {
            ul_ext.bbd_on = a[2] & 1u;
            ul_ext.bbd_hiss = a[3] & 1u;
            ul_ext.rev_locut = a[4] & 127u;
            ul_ext.warm_amt = a[5] <= 100u ? a[5] : 100u;
            ul_ext.bass_mono = a[6] <= 100u ? a[6] : 100u;
            ul_ext.duck_src = a[7] & 3u;
            ul_ext.duck_ch = a[8] <= 16u ? a[8] : 16u;
            ul_ext.duck_note = a[9] <= 128u ? a[9] : 128u;
            ul_ext.dly_ev = a[10] <= 2u ? a[10] : 2u;
            ul_ext.lyr_xfade = a[11] <= 100u ? a[11] : 100u;
            ul_ext.parts_duel = a[12] & 1u;
            ul_ext.mph_wild = a[13] & 1u;
            ui.force = 1;
        }
        ed_b(26u);
        ed_b(ul_ext.bbd_on); ed_b(ul_ext.bbd_hiss); ed_b(ul_ext.rev_locut); ed_b(ul_ext.warm_amt);
        ed_b(ul_ext.bass_mono); ed_b(ul_ext.duck_src); ed_b(ul_ext.duck_ch); ed_b(ul_ext.duck_note);
        ed_b(ul_ext.dly_ev); ed_b(ul_ext.lyr_xfade); ed_b(ul_ext.parts_duel); ed_b(ul_ext.mph_wild);
        return 1;
    }
    if (op == 27u) { /* GET/SET DUELL 5 Macros: [27, sub(0=get,1=set,2=reset), trk, lo0..lo4, hi_mask] (7-bit SysEx: u = mv + 100 in 0..200) */
        uint32_t sub = n >= 2u ? a[1] : 0u;
        uint32_t ti = (n >= 3u ? a[2] : song.sel) % NTRK;
        uint32_t k, hi = 0;
        if (sub == 1u && n >= 9u) {
            uint32_t hm = a[8];
            for (k = 0; k < 5u; k++) {
                int32_t u = (int32_t)(a[3u + k] & 0x7Fu) | (int32_t)(((hm >> k) & 1u) << 7);
                ul_mac_v[ti][k] = (int8_t)clamp(u - 100, -100, 100);
            }
            ui.force = 1;
        } else if (sub == 2u) {
            ul_duell_reset_macros(ti);
            ui.force = 1;
        }
        ed_b(27u);
        ed_b(ti);
        for (k = 0; k < 5u; k++) {
            uint32_t u = (uint32_t)((int32_t)ul_mac_v[ti][k] + 100);
            ed_b(u & 0x7Fu);
            if (u & 0x80u) hi |= 1u << k;
        }
        ed_b(hi);
        return 1;
    }
    if (op == 28u) { /* STOP ALL FX Tail Flush trigger [28] -> [28, 1] */
        fx_flush_req = 1u;
        transport_req = 2u;
        ed_b(28u);
        ed_b(1u);
        return 1;
    }
    if (op == 29u) { /* DWAVE user harmonic wavetable inspect/load: [29, sub(0=get,1=set_harm), slot(0..2), harm0..15] */
        uint32_t sub = n >= 2u ? a[1] : 0u;
        uint32_t slot = (n >= 3u ? a[2] : 0u) % DWV_NU;
        if (sub == 1u && n >= 19u) {
            dwv_wt_obj_t obj;
            uint32_t f, i;
            memset(&obj, 0, sizeof obj);
            obj.ver = DWV_WT_VER;
            obj.nf = DWV_F;
            obj.nh = DWV_H;
            str_cpy(obj.name, "USRWT", sizeof obj.name);
            for (f = 0; f < DWV_F; f++)
                for (i = 0; i < 16u; i++)
                    obj.amp[f * DWV_H + i] = (uint8_t)clamp((int32_t)(a[3u + i] & 127u) * 2, 0, 255);
            dwv_set_user_wt(slot, (const uint8_t *)&obj, (uint32_t)sizeof obj);
        }
        ed_b(29u);
        ed_b(slot);
        ed_b((dwv_used >> slot) & 1u);
        ed_b(DWV_NT);
        return 1;
    }
    if (op == 30u) { /* GET/SET FuMi-1 Global Tuning: [30, sub(0=get,1=set), temper(0..3), depth_lo7, depth_hi1, a4_hz-430, u0+50..u11+50] */
        uint32_t sub = n >= 2u ? a[1] : 0u, k;
        if (sub == 1u && n >= 6u) {
            ul_ext.fumi_temper = (uint8_t)(a[2] % FUMI_TN_N);
            fumi_depth_set((int32_t)(a[3] & 127u) | ((int32_t)(a[4] & 1u) << 7));
            fumi_a4_set(430 + clamp((int32_t)(a[5] & 127u), 0, 15));
            for (k = 0; k < 12u && 6u + k < n; k++)
                ul_ext.fumi_user_cents[k] = (int8_t)clamp((int32_t)(a[6u + k] & 127u) - 50, -50, 50);
            ui.force = 1;
        }
        int32_t dp = fumi_depth_pct();
        ed_b(30u);
        ed_b(ul_ext.fumi_temper % FUMI_TN_N);
        ed_b((uint32_t)dp & 127u);
        ed_b(((uint32_t)dp >> 7) & 1u);
        ed_b((uint32_t)(fumi_a4_hz() - 430));
        for (k = 0; k < 12u; k++)
            ed_b((uint32_t)(clamp((int32_t)ul_ext.fumi_user_cents[k] + 50, 0, 100)));
        return 1;
    }
    if (op == 31u) { /* GET/SET FuMi-1 Per-Track Art/Trill: [31, sub(0=get,1=set), trk, yoin, hikiiro, atooshi, oshide, b_tgt, b_time_ms/2-10, pair, ta, jit, oro] */
        uint32_t sub = n >= 2u ? a[1] : 0u;
        uint32_t trk_i = (n >= 3u ? a[2] : song.sel) % NTRK;
        ul_fumi_trk_t *ft = &ul_ext.fumi[trk_i];
        if (sub == 1u && n >= 13u) {
            ft->yoin = (uint8_t)clamp((int32_t)(a[3] & 127u), 0, 100);
            ft->hikiiro = (uint8_t)clamp((int32_t)(a[4] & 127u), 0, 100);
            ft->atooshi = (uint8_t)clamp((int32_t)(a[5] & 127u), 0, 100);
            ft->oshide = (uint8_t)clamp((int32_t)(a[6] & 127u), 0, 127);
            ft->bend_tgt = (uint8_t)(a[7] % FUMI_BT_N);
            int32_t bms = clamp((int32_t)(a[8] & 127u) * 2 + 20, 20, 274);
            ft->bend_time = (bms == 90) ? 0u : (uint8_t)((bms - 20) / 2);
            ft->pair_gap = (uint8_t)clamp((int32_t)(a[9] & 127u), 30, 50);
            ft->ta_lvl = (uint8_t)clamp((int32_t)(a[10] & 127u), 30, 100);
            ft->jitter = (uint8_t)(clamp((int32_t)(a[11] & 127u), 0, 20) + 1);
            ft->oro_len = (uint8_t)(a[12] % FUMI_ORO_N);
            ui.force = 1;
        }
        ed_b(31u);
        ed_b(trk_i);
        ed_b(ft->yoin);
        ed_b(ft->hikiiro);
        ed_b(ft->atooshi);
        ed_b(ft->oshide);
        ed_b(ft->bend_tgt % FUMI_BT_N);
        ed_b((uint32_t)((fumi_bend_time_ms(ft) - 20) / 2));
        ed_b((uint32_t)fumi_pair_gap(ft));
        ed_b((uint32_t)fumi_ta_lvl(ft));
        ed_b((uint32_t)fumi_jitter_pct(ft));
        ed_b(ft->oro_len % FUMI_ORO_N);
        return 1;
    }
    if (op == 32u) { /* Trigger FuMi-1 Sprung Hermite S-Curve Bend: [32, trk, dir_up(0/1), down(0/1), flick(0/1)] */
        uint32_t trk_i = (n >= 2u ? a[1] : song.sel) % NTRK;
        int dir_up = n >= 3u ? (a[2] != 0u) : 1;
        int down = n >= 4u ? (a[3] != 0u) : 1;
        int flick = n >= 5u ? (a[4] != 0u) : 0;
        fumi_bend_trigger(trk_i, dir_up, down, flick);
        ed_b(32u);
        ed_b(trk_i);
        ed_b((uint32_t)dir_up);
        ed_b((uint32_t)down);
        ed_b((uint32_t)flick);
        return 1;
    }
    if (op == 33u) { /* GET/SET Skiff Step Ext: [33, sub, trk, step_lo7, step_hi2, ties, flam, nudge64+32, dir, rec_feel] */
        uint32_t sub = n >= 2u ? a[1] : 0u;
        uint32_t trk_i = (n >= 3u ? a[2] : song.sel) % NTRK;
        uint32_t st_i = (n >= 5u ? ((uint32_t)(a[3] & 127u) | ((uint32_t)(a[4] & 3u) << 7)) : ui.cursor) % NSTEP;
        step_t *s = &trk[trk_i].step[st_i];
        if (sub == 1u && n >= 8u) {
            sk_step_set_ties(trk_i, st_i, a[5] & 15u);
            sk_step_set_flam(trk_i, st_i, a[6] != 0u);
            sk_step_set_nudge64(trk_i, st_i, s, (int32_t)(a[7] & 63u) - 32);
            if (n >= 9u) ul_ext.sk[trk_i].dir = (uint8_t)(a[8] % DIR_N);
            if (n >= 10u) ul_ext.sk_rec_feel = a[9] != 0u;
            ui.force = 1;
        }
        int32_t n64 = sk_step_nudge64(trk_i, st_i, s);
        ed_b(33u);
        ed_b(trk_i);
        ed_b(st_i & 127u);
        ed_b((st_i >> 7) & 3u);
        ed_b((uint32_t)sk_step[trk_i][st_i] & SK_TIE_MASK);
        ed_b(sk_step_flam(trk_i, st_i));
        ed_b((uint32_t)(n64 + 32) & 63u);
        ed_b(ul_ext.sk[trk_i].dir % DIR_N);
        ed_b(ul_ext.sk_rec_feel != 0u);
        ed_b(trk[trk_i].seq_idx & 127u);
        ed_b((trk[trk_i].seq_idx >> 7) & 3u);
        return 1;
    }
    if (op == 34u) { /* GET/SET Skiff Track Cfg: [34, sub, trk, dir, strum, strum_dir, fol_src, fol_map, fol_root+12, eg2_a..r, thr_ret] */
        uint32_t sub = n >= 2u ? a[1] : 0u;
        uint32_t trk_i = (n >= 3u ? a[2] : song.sel) % NTRK;
        ul_skiff_trk_t *sk = &ul_ext.sk[trk_i];
        if (sub == 1u && n >= 14u) {
            sk->dir = (uint8_t)(a[3] % DIR_N);
            sk->strum = (uint8_t)clamp((int32_t)(a[4] & 127u), 0, 100);
            sk->strum_dir = (uint8_t)(a[5] % STRUM_N);
            sk->fol_src = (uint8_t)(a[6] <= NTRK ? a[6] : 0u);
            sk->fol_map = (uint8_t)(a[7] % FOL_N);
            sk->fol_root = (int8_t)clamp((int32_t)(a[8] & 127u) - 12, -12, 12);
            sk->eg2_atk = (uint8_t)(a[9] & 127u);
            sk->eg2_dec = (uint8_t)(a[10] & 127u);
            sk->eg2_sus = (uint8_t)(a[11] & 127u);
            sk->eg2_rel = (uint8_t)(a[12] & 127u);
            sk->thr_ret = (uint8_t)(a[13] % THR_N);
            ui.force = 1;
        }
        ed_b(34u);
        ed_b(trk_i);
        ed_b(sk->dir % DIR_N);
        ed_b(sk->strum);
        ed_b(sk->strum_dir % STRUM_N);
        ed_b(sk->fol_src);
        ed_b(sk->fol_map % FOL_N);
        ed_b((uint32_t)((int32_t)sk->fol_root + 12));
        ed_b(sk->eg2_atk);
        ed_b(sk->eg2_dec);
        ed_b(sk->eg2_sus);
        ed_b(sk->eg2_rel);
        ed_b(sk->thr_ret % THR_N);
        return 1;
    }
    if (op == 35u) { /* GET/SET Drum Lane Mix: [35, sub, trk, lane, pan+63, tune+24, decay+64, usr_role] */
        uint32_t sub = n >= 2u ? a[1] : 0u;
        uint32_t trk_i = (n >= 3u ? a[2] : song.sel) % NTRK;
        uint32_t ln = (n >= 4u ? a[3] : 0u) & 7u;
        ul_skiff_trk_t *sk = &ul_ext.sk[trk_i];
        if (sub == 1u && n >= 8u) {
            sk->dlane_pan[ln] = (int8_t)clamp((int32_t)(a[4] & 127u) - 63, -63, 63);
            sk->dlane_tune[ln] = (int8_t)clamp((int32_t)(a[5] & 127u) - 24, -24, 24);
            sk->dlane_decay[ln] = (int8_t)clamp((int32_t)(a[6] & 127u) - 64, -64, 63);
            ul_ext.sk_usr_kit[ln] = (uint8_t)(a[7] <= DVT_COUNT ? a[7] : 0u);
            ui.force = 1;
        }
        ed_b(35u);
        ed_b(trk_i);
        ed_b(ln);
        ed_b((uint32_t)((int32_t)sk->dlane_pan[ln] + 63));
        ed_b((uint32_t)((int32_t)sk->dlane_tune[ln] + 24));
        ed_b((uint32_t)((int32_t)sk->dlane_decay[ln] + 64));
        ed_b(ul_ext.sk_usr_kit[ln]);
        return 1;
    }
    if (op == 36u) { /* FREE TAKE: [36, act(0=inspect,1=push,2=analyze,3=commit,4=clear), ...] */
        uint32_t act = n >= 2u ? a[1] : 0u;
        if (act == 4u) {
            sk_take_clear();
        } else if (act == 1u && n >= 8u) {
            uint32_t ti = a[2] % NTRK, nt = a[3] & 127u, vl = a[4] & 127u, on = a[5] != 0u;
            uint32_t dt_ms = ((uint32_t)(a[6] & 127u) << 7) | (a[7] & 127u);
            sk_take_samp_acc += dt_ms * 441u / 10u;
            sk_take_record_ev(ti, nt, vl, on);
        } else if (act == 2u) {
            uint32_t bpm = 120u, bars = 1u; int32_t off = 0;
            sk_take_analyze(&bpm, &off, &bars);
        } else if (act == 3u && n >= 4u) {
            uint32_t ti = a[2] % NTRK;
            int keep_feel = a[3] != 0u;
            uint32_t bpm = sk_free_bpm ? sk_free_bpm : 120u, bars = sk_free_bars ? sk_free_bars : 1u;
            int32_t off = sk_free_off_samp;
            if (n >= 6u) bpm = ((uint32_t)(a[4] & 127u) << 7) | (a[5] & 127u);
            uint32_t wr = sk_take_commit(ti, bpm, off, bars, keep_feel);
            ed_b(36u); ed_b(wr & 127u); ed_b(bpm & 127u); ed_b((bpm >> 7) & 3u);
            ed_b((uint32_t)trk[ti].p[P_SLEN] & 127u); ed_b(((uint32_t)trk[ti].p[P_SLEN] >> 7) & 3u);
            return 1;
        }
        ed_b(36u);
        ed_b(sk_take_cnt & 127u);
        ed_b(sk_free_bpm & 127u);
        ed_b((sk_free_bpm >> 7) & 3u);
        ed_b(sk_free_bars & 127u);
        return 1;
    }
    if (op == 37u) { /* THROW & PERFORM extra: [37, act(0=get,1=add(trk,k,d+64),2=rel,3=pf_set(gate,dub)), ...] */
        uint32_t act = n >= 2u ? a[1] : 0u;
        uint32_t trk_i = (n >= 3u ? a[2] : song.sel) % NTRK;
        if (act == 1u && n >= 5u) sk_throw_add(trk_i, a[3] & 3u, (int32_t)(a[4] & 127u) - 64);
        else if (act == 2u) sk_throw_release();
        else if (act == 3u && n >= 4u) {
            if (a[2]) perf_held |= PF_BIT(PF_GATE); else perf_held &= ~PF_BIT(PF_GATE);
            if (a[3]) perf_held |= PF_BIT(PF_DUB);  else perf_held &= ~PF_BIT(PF_DUB);
        }
        ed_b(37u);
        ed_b(trk_i);
        ed_b((uint32_t)clamp(sk_thr_off[trk_i][0] + 64, 0, 127));
        ed_b((uint32_t)clamp(sk_thr_off[trk_i][1] + 64, 0, 127));
        ed_b(sk_thr_rel[trk_i]);
        ed_b((perf_held & PF_BIT(PF_GATE)) != 0u);
        ed_b((perf_held & PF_BIT(PF_DUB)) != 0u);
        return 1;
    }
    if (op == 38u) { /* SONG SND override: [38, sub, row, trk, on, eng, preset, global_on] */
        uint32_t sub = n >= 2u ? a[1] : 0u;
        uint32_t row = (n >= 3u ? a[2] : 0u) % CHAIN_ROWS;
        uint32_t trk_i = (n >= 4u ? a[3] : 0u) % NTRK;
        sk_song_snd_t *ss = &sk_song_snd[row][trk_i];
        if (sub == 1u && n >= 8u) {
            ss->on = a[4] != 0u;
            ss->engine = a[5] % NENGINES;
            ss->preset = a[6] & 127u;
            ul_ext.sk_song_snd_on = a[7] != 0u;
            ui.force = 1;
        }
        ed_b(38u);
        ed_b(row);
        ed_b(trk_i);
        ed_b(ss->on);
        ed_b(ss->engine);
        ed_b(ss->preset);
        ed_b(ul_ext.sk_song_snd_on != 0u);
        return 1;
    }
    if (op == 39u) { /* Palette / Theme / Notes span helper: [39, act(0=info,1=set_pal,2=resize_span), ...] */
        uint32_t act = n >= 2u ? a[1] : 0u;
        if (act == 1u && n >= 3u) {
            palette_choose(a[2] % NPALETTES);
            ui.force = 1;
        } else if (act == 2u && n >= 8u) {
            uint32_t ti = a[2] % NTRK;
            uint32_t st = ((uint32_t)(a[3] & 127u) | ((uint32_t)(a[4] & 3u) << 7)) % NSTEP;
            uint32_t olen = a[5] & 127u, nlen = a[6] & 127u;
            uint8_t nt = a[7] & 127u;
            sk_notes_resize_span(ti, st, olen, nlen, nt);
            ui.force = 1;
        }
        ed_b(39u);
        ed_b(NPALETTES);
        ed_b(palette_cur() & 127u);
        ed_b(ux.skiff);
        ed_b(ux.crypt);
        ed_b(ux.neon);
        ed_b(ux.quark);
        ed_b((uint32_t)(T_TRK(0) & 127u));
        ed_b((uint32_t)(T_TRK(1) & 127u));
        ed_b((uint32_t)(T_TRK(2) & 127u));
        ed_b((uint32_t)(T_TRK(3) & 127u));
        return 1;
    }

    ed_b(op);
    ed_b(1u);
    return 1;
}
