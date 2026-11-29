/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Felucca Unleashed Contributors
 *
 * Universal INIT Preset System across all 43 engines (Lote 15):
 *   - Every engine shows an INIT entry first in SAVE > PRESETS and the EDIT layer
 *     without shifting stored factory preset indices 0..N-1 or modifying git submodules.
 *   - Engines that already ship a native INIT at index 0 (PROPHET, JUNO, CZ, P5 REV4)
 *     keep their single native INIT (no duplicate).
 *   - All other 39 engines get a clean virtual INIT slot (PRESET_INIT_SLOT = 0xFE)
 *     backed by clean_engine_of(), with sensible per-engine defaults (drum kits keep
 *     full percussion envelopes; ACID/DRONE start monophonic; DJ FILT & LATCH reset). */
#ifndef UNLEASHED_STALLION_INIT_PRESETS_H
#define UNLEASHED_STALLION_INIT_PRESETS_H

static int eng_has_native_init(uint32_t e)
{
    return e == ENGI_PROPHET || e == ENGI_JUNO || e == ENGI_CZ || e == ENGI_P5 ||
           e == ENGI_RODEO || e == ENGI_MARE || e == ENGI_FMX || e == ENGI_HYBRID;
}

static uint32_t eng_init_extra(uint32_t e)
{
    return (e < NENGINES && eng_ok(e) && !eng_has_native_init(e)) ? 1u : 0u;
}

static int preset_is_init_entry(uint32_t e, uint32_t k)
{
    if (e >= NENGINES || !eng_ok(e))
        return 0;
    return k == PRESET_INIT_SLOT || (k == 0u && eng_has_native_init(e));
}

static void preset_load_init_of(track_t *t, uint32_t ei)
{
    uint32_t ti = trk_index(t);
    const engine_t *e;
    ei %= NENGINES;
    if (!eng_ok(ei))
        ei = ENGI_FM6;
    e = ENGINES[ei];

    if (eng_has_native_init(ei)) {
        set_engine_of(t, ei);
        crv_filt[ti] = 0;
        t->p[P_LATCH] = 0;
        trk_init_flag[ti] = 0u;
        ui.force = 1;
        return;
    }

    load_begin(t, UNDO_SOUND);
    set_engine_of(t, ei);
    clean_engine_of(t);
    fm1_irq_off();
    if ((ei == ENGI_DRUM || ei == ENGI_DRUMX || ei == ENGI_HEX) && e->npresets) {
        t->p[P_ATK] = e->presets[0].env[0];
        t->p[P_DEC] = e->presets[0].env[1];
        t->p[P_SUS] = e->presets[0].env[2];
        t->p[P_REL] = e->presets[0].env[3];
    } else if (ei == ENGI_ACID || ei == ENGI_DRONE) {
        t->p[P_VOICE] = V_LEGATO;
    }
    crv_filt[ti] = 0;
    t->p[P_LATCH] = 0;
    trk_init_flag[ti] = 1u;
    fm1_irq_on();
    load_end(t);
    ui.force = 1;
}

#endif /* UNLEASHED_STALLION_INIT_PRESETS_H */
