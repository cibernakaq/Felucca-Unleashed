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

    ed_b(op);
    ed_b(1u);
    return 1;
}
