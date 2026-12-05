/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 * Editor Command 97 (ED_MI): Mutable Instruments Clouds/Beads MI FX control/inspection.
 *   op 0: GET MIFX  [0]                              -> [0, pitch+24, dens, pos, freeze]
 *   op 1: SET MIFX  [1, pitch+24, dens, pos, freeze] -> [1, rc]
 * Plus reserved ED_CRV (cmd 99) ops 102..105 via mi_pro_sysex():
 *   op 102: PLAITS+ [sub(0=get,1=set,2=rst), trk, lpg_dec, fm+64, timb_e+64, mrph_e+64, oct+2, trig, aux_w(, lpg_col)]
 *   op 103: BRAIDS+ [sub(0=get,1=set,2=rst), trk, drift, srate, strike, timb_e+64, colr_e+64, sub_oct, flt_mode]
 *   op 104: MI PRO UI [sub(0=info,1=set_model,2=set_subpg), trk, val]
 *   op 105: MI PRO MASK [sub(0=info,1=reset_trk), trk] */
#define ED_MI 97u

static int mi_pro_sysex(uint32_t op, const uint8_t *d, uint32_t len)
{
    uint32_t sub, ti;
    mi_pro_cfg_t *c;
    if (op < 102u || op > 105u)
        return 0;
    mi_pro_ensure_defaults();
    if (len > 0u && d && d[0] == op) {
        d++;
        len--;
    }
    sub = (len >= 1u && d) ? d[0] : 0u;
    ti = (len >= 2u && d) ? (d[1] % NTRK) : (song.sel % NTRK);
    c = &mi_pro_cfg[ti];

    if (op == 102u) {
        if (sub == 1u && len >= 9u) {
            c->pl_lpg_dec = (uint8_t)clamp((int32_t)(d[2] & 127u), 0, 127);
            c->pl_fm_amt = (int8_t)clamp((int32_t)(d[3] & 127u) - 64, -64, 63);
            c->pl_timb_env = (int8_t)clamp((int32_t)(d[4] & 127u) - 64, -64, 63);
            c->pl_mrph_env = (int8_t)clamp((int32_t)(d[5] & 127u) - 64, -64, 63);
            c->pl_oct = (int8_t)clamp((int32_t)(d[6] & 127u) - 2, -2, 2);
            c->pl_trig_mode = (uint8_t)((d[7] & 127u) % MI_PL_TRIG_N);
            c->pl_aux_width = (uint8_t)clamp((int32_t)(d[8] & 127u), 0, 127);
            if (len >= 10u)
                c->pl_lpg_col = (uint8_t)clamp((int32_t)(d[9] & 127u), 0, 127);
            ui.force = 1;
        } else if (sub == 2u) {
            c->pl_lpg_dec = 0u;
            c->pl_fm_amt = 0;
            c->pl_timb_env = 0;
            c->pl_mrph_env = 0;
            c->pl_oct = 0;
            c->pl_trig_mode = 0u;
            c->pl_aux_width = 0u;
            c->pl_lpg_col = 0u;
            ui.force = 1;
        }
        ed_b(102u);
        ed_b(ti);
        ed_b(c->pl_lpg_dec & 127u);
        ed_b((uint32_t)((int32_t)c->pl_fm_amt + 64) & 127u);
        ed_b((uint32_t)((int32_t)c->pl_timb_env + 64) & 127u);
        ed_b((uint32_t)((int32_t)c->pl_mrph_env + 64) & 127u);
        ed_b((uint32_t)((int32_t)c->pl_oct + 2) & 127u);
        ed_b(c->pl_trig_mode % MI_PL_TRIG_N);
        ed_b(c->pl_aux_width & 127u);
        ed_b(c->pl_lpg_col & 127u);
        ed_b((uint32_t)clamp(trk[ti].p[P_E0], 0, 127));
        return 1;
    }

    if (op == 103u) {
        if (sub == 1u && len >= 9u) {
            c->br_drift = (uint8_t)clamp((int32_t)(d[2] & 127u), 0, 127);
            c->br_srate = (uint8_t)clamp((int32_t)(d[3] & 127u), 0, 127);
            c->br_strike = (uint8_t)((d[4] & 127u) % MI_BR_STRK_N);
            c->br_timb_env = (int8_t)clamp((int32_t)(d[5] & 127u) - 64, -64, 63);
            c->br_colr_env = (int8_t)clamp((int32_t)(d[6] & 127u) - 64, -64, 63);
            c->br_sub_oct = (uint8_t)((d[7] & 127u) ? 1u : 0u);
            c->br_flt_mode = (uint8_t)((d[8] & 127u) % MI_BR_FLT_N);
            ui.force = 1;
        } else if (sub == 2u) {
            c->br_drift = 0u;
            c->br_srate = 0u;
            c->br_strike = 0u;
            c->br_timb_env = 0;
            c->br_colr_env = 0;
            c->br_sub_oct = 0u;
            c->br_flt_mode = 0u;
            ui.force = 1;
        }
        ed_b(103u);
        ed_b(ti);
        ed_b(c->br_drift & 127u);
        ed_b(c->br_srate & 127u);
        ed_b(c->br_strike % MI_BR_STRK_N);
        ed_b((uint32_t)((int32_t)c->br_timb_env + 64) & 127u);
        ed_b((uint32_t)((int32_t)c->br_colr_env + 64) & 127u);
        ed_b(c->br_sub_oct & 1u);
        ed_b(c->br_flt_mode % MI_BR_FLT_N);
        ed_b((uint32_t)clamp(trk[ti].p[P_E0], 0, 127));
        return 1;
    }

    if (op == 104u) {
        uint32_t eng = trk[ti].eng_req % NENGINES;
        if (sub == 1u && len >= 3u) {
            if (eng == ENGI_PRISM)
                trk[ti].p[P_E0] = (int16_t)clamp((int32_t)(d[2] & 127u), 0, (int32_t)MIP_COUNT - 1);
            else if (eng == ENGI_MACRO)
                trk[ti].p[P_E0] = (int16_t)clamp((int32_t)(d[2] & 127u), 0, (int32_t)MI_BRX_NSHAPES - 1);
            ui.force = 1;
        } else if (sub == 2u && len >= 3u) {
            mi_pro_sub_pg[ti] = (uint8_t)(d[2] != 0u);
            ui.force = 1;
        }
        ed_b(104u);
        ed_b(ti);
        ed_b(eng & 127u);
        ed_b((uint32_t)clamp(trk[ti].p[P_E0], 0, 127));
        ed_b(mi_pro_sub_pg[ti] & 1u);
        ed_b(eng == ENGI_PRISM ? 1u : 0u);
        ed_b(eng == ENGI_MACRO ? 1u : 0u);
        return 1;
    }

    /* op == 105u: active mask / full reset */
    if (sub == 1u) {
        memset(c, 0, sizeof *c);
        c->inited = 1u;
        mi_pro_sub_pg[ti] = 0u;
        ui.force = 1;
    }
    {
        uint32_t pm = 0u, bm = 0u, im = 0u, k;
        for (k = 0; k < NTRK; k++) {
            const mi_pro_cfg_t *ck = &mi_pro_cfg[k];
            if (ck->pl_lpg_dec || ck->pl_fm_amt || ck->pl_timb_env || ck->pl_mrph_env ||
                ck->pl_oct || ck->pl_trig_mode || ck->pl_aux_width || ck->pl_lpg_col)
                pm |= 1u << k;
            if (ck->br_drift || ck->br_srate || ck->br_strike || ck->br_timb_env ||
                ck->br_colr_env || ck->br_sub_oct || ck->br_flt_mode)
                bm |= 1u << k;
            if (ck->inited)
                im |= 1u << k;
        }
        ed_b(105u);
        ed_b(pm);
        ed_b(bm);
        ed_b(im);
    }
    return 1;
}

static int ed_mi_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t op;
    if (cmd != ED_MI)
        return 0;
    mifx_ensure_defaults();
    op = n ? a[0] : 127u;
    if (op == 0u) {
        ed_b(0u);
        ed_b((uint32_t)(mifx.pitch + 24));
        ed_b((uint32_t)mifx.dens);
        ed_b((uint32_t)mifx.pos);
        ed_b((uint32_t)mifx.freeze);
        return 1;
    }
    if (op == 1u) {
        uint32_t rc = (n < 5u || a[1] > 48u || a[2] > 127u || a[3] > 127u || a[4] > 1u) ? 1u : 0u;
        if (!rc) {
            mifx.pitch = (int8_t)((int32_t)a[1] - 24);
            mifx.dens = a[2];
            mifx.pos = a[3];
            mifx.freeze = a[4];
            ui.force = 1;
        }
        ed_b(1u);
        ed_b(rc);
        return 1;
    }
    ed_b(op);
    ed_b(1u);
    return 1;
}
