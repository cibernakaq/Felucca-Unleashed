# Felucca Unleashed — Surge XT & Tuning Data Pack (`v2.50+`)

This directory contains the batch-transpiled Surge XT Factory patch library (`ULB2` / `ULP2` targeting `#53 SURGE v2`), normalized `"vawt"` wavetables, starter Scala `.scl` + `.kbm` microtunings, VOX SING bilingual phrases, and machine-readable preset catalogs (`surge_catalog.json` + `factory_catalog.json`).

## Contents
- `presets/SX_*.u2p` (**17 `ULB2` category banks**, **641 patches** — 100% of Surge XT `patches_factory` `.fxp` files including `Templates/`, `Tutorials/`, and `AudioIn`, with `SX2P` Dual-Scene state, `SMAT` modulation routes, `WTBL` wavetable bindings, `MODQ`, `META` & continuous `INS1..INS3` FX):
  - `SX_BASSES.u2p` (59), `SX_BRASS.u2p` (11), `SX_CHORDS.u2p` (8), `SX_FX.u2p` (27), `SX_KEYS.u2p` (16), `SX_LEADS.u2p` (131), `SX_MPE.u2p` (9), `SX_PADS.u2p` (65), `SX_PERCUSSI.u2p` (9), `SX_PLUCKS.u2p` (111), `SX_POLYSYNT.u2p` (104), `SX_SEQUENCE.u2p` (45), `SX_SPLITS.u2p` (5), `SX_TEMPLATE.u2p` (16), `SX_TUTORIAL.u2p` (14), `SX_VOCODER.u2p` (3), `SX_WINDS.u2p` (8)
- `wavetables/*.wt` (**221 normalized `"vawt"` Surge XT `.wt` wavetables**: 178 preserved factory `.wt` + 10 converted factory `.wav` + 33 unique embedded factory wavetables)
- `tunings/*.scl` & `tunings/*.kbm` (**4 starter Scala scales** + **2 starter `.kbm` keyboard mappings**)
- `text/*.txt` (**14 bilingual EN/ES singing lyric phrases** for `#54 VOX SING`)
- `surge_catalog.json` — Compact catalog of all 641 Surge Factory patches
- `factory_catalog.json` — Complete catalog of all 2,081 built-in factory presets across all 70 internal engines
- `surge_manifest.json` — Complete transpilation report

## Installation on Android (`FrankenLucca Studio`)
1. Copy `presets/*.u2p` into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/presets/`.
2. Copy `wavetables/*.wt` into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/wavetables/`.
3. Copy `tunings/*.scl` and `tunings/*.kbm` into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/tunings/`.
4. Copy `text/*.txt` into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/text/`.
5. **Automatic Sync & Deduplication:** Felucca Unleashed auto-syncs `/data/presets/`, `/data/wavetables/`, and `/data/tunings/` at startup and on folder changes.

See [Tutorial 06](../docs/tutorials/06_surge_data_pack_guide.md) for the complete Android walkthrough.

## Attribution & Licence
All factory patches and `.wt` wavetables are transpiled from the official **[Surge XT](https://surge-synthesizer.github.io/)** repository by the **Surge Synth Team**, licensed under **[GPL-3.0-only](../LICENSE)**.
