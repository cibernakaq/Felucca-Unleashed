# Felucca Unleashed — Surge XT Factory Pack (`v0.34`)

This directory contains the batch-transpiled Surge XT Factory patch library and wavetables ready for **Felucca Unleashed (`v0.34+`)** under **Remote FM-1 (`v0.3.0+`)** shared `/data/` storage.

## Contents
- `presets/SX_*.u1p` (**15 `ULB1` category banks**, **611 compatible presets** out of 641 Surge XT `patches_factory` `.fxp` files; 30 `Templates/` & `Tutorials/` skipped):
  - `SX_BASSES.u1p` (59), `SX_BRASS.u1p` (11), `SX_CHORDS.u1p` (8), `SX_FX.u1p` (27), `SX_KEYS.u1p` (16), `SX_LEADS.u1p` (131), `SX_MPE.u1p` (9), `SX_PADS.u1p` (65), `SX_PERCUSSI.u1p` (9), `SX_PLUCKS.u1p` (111), `SX_POLYSYNT.u1p` (104), `SX_SEQUENCE.u1p` (45), `SX_SPLITS.u1p` (5), `SX_VOCODER.u1p` (3), `SX_WINDS.u1p` (8)
- `wavetables/*.wt` (**177 Surge XT `.wt` wavetables** compatible with `#49 DWAVE`)
- `surge_manifest.json` — Complete transpilation report

## Installation on Android (`Remote FM-1`)
1. Copy `presets/*.u1p` into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/presets/`.
2. Copy `wavetables/*.wt` (all `177` fit at once in `v0.34`'s `192`-slot `#49 DWAVE` extended bank!) into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/wavetables/`.
3. **Automatic Sync & Deduplication (`v0.34`):** Felucca Unleashed auto-syncs `/data/presets/` and `/data/wavetables/` in the background at startup and on folder changes, verifying preset signatures and `.wt` hashes so duplicates are never added. Open **`SAVE > FILES > PRST`** → **`* [ALL: N PRST]`** to browse all synced presets (or **`* [SYNC ALL]`** to rescan manually), and scroll `#49 DWAVE` **`EDIT 1 > TBL`** from index `29` upward to play every synced `.wt` wavetable!

See [Tutorial 06](../docs/tutorials/06_surge_data_pack_guide.md) for the complete Android walkthrough.

## Attribution & Licence
All factory patches and `.wt` wavetables are transpiled from the official **[Surge XT](https://surge-synthesizer.github.io/)** repository by the **Surge Synth Team**, licensed under **[GPL-3.0-only](../LICENSE)**.
