# Felucca Unleashed — Surge XT & Tuning Data Pack (`v0.39`)

This directory contains the batch-transpiled Surge XT Factory patch library, wavetables, and starter Scala `.scl` + `.kbm` microtunings ready for **Felucca Unleashed (`v0.34+` / `v0.39`)** under **Remote FM-1 (`v0.3.0+` / [`cibernakaq/RemoteFM1Android v0.3.3-fb1`](https://github.com/cibernakaq/RemoteFM1Android/releases/tag/v0.3.3-fb1))** shared `/data/` storage.

## Contents
- `presets/SX_*.u1p` (**15 `ULB1` category banks**, **611 compatible presets** out of 641 Surge XT `patches_factory` `.fxp` files; 30 `Templates/` & `Tutorials/` skipped):
  - `SX_BASSES.u1p` (59), `SX_BRASS.u1p` (11), `SX_CHORDS.u1p` (8), `SX_FX.u1p` (27), `SX_KEYS.u1p` (16), `SX_LEADS.u1p` (131), `SX_MPE.u1p` (9), `SX_PADS.u1p` (65), `SX_PERCUSSI.u1p` (9), `SX_PLUCKS.u1p` (111), `SX_POLYSYNT.u1p` (104), `SX_SEQUENCE.u1p` (45), `SX_SPLITS.u1p` (5), `SX_VOCODER.u1p` (3), `SX_WINDS.u1p` (8)
- `wavetables/*.wt` (**177 Surge XT `.wt` wavetables** compatible with `#49 DWAVE`)
- `tunings/*.scl` & `tunings/*.kbm` (**4 starter Scala scales** `bohlen_pierce.scl`, `carlos_alpha.scl`, `werckmeister_iii.scl`, `just_7limit.scl` + **2 starter `.kbm` keyboard mappings** `432hz_a4.kbm`, `white_keys_7.kbm` imported natively in `v0.38+`/`v0.39`)
- `text/*.txt` (**14 bilingual EN/ES singing lyric phrases**, 7 `es_*.txt` + 7 `en_*.txt`, `<= 60` ASCII uppercase chars for `#54 VOX SING`: Gregorian Latin/ES/EN, ambient choir, synthwave, Andean/*Ayaymama*, solfege, and sci-fi transmissions)
- `surge_manifest.json` — Complete transpilation report

## Installation on Android (`Remote FM-1`)
1. Copy `presets/*.u1p` into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/presets/`.
2. Copy `wavetables/*.wt` (all `177` fit at once in `v0.34`'s `192`-slot `#49 DWAVE` extended bank!) into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/wavetables/`.
3. *(v0.38+/v0.39)* Copy `tunings/*.scl` and `tunings/*.kbm` into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/tunings/`.
4. Copy `text/*.txt` into `<Your_Android_Shared_Folder>/RemoteFM1/data/felucca_unleashed/text/` (or load via `SAVE > FILES > TXT` in `#54 VOX SING`).
5. **Automatic Sync & Deduplication (`v0.34+`):** Felucca Unleashed auto-syncs `/data/presets/`, `/data/wavetables/`, and `/data/tunings/` in the background at startup and on folder changes, verifying preset signatures, `.wt` hashes, and `.scl`/`.kbm` hashes so duplicates are never added. Open **`SAVE > FILES > PRST`** → **`* [ALL: N PRST]`** to browse all synced presets (or **`* [SYNC ALL]`** to rescan manually), scroll `#49 DWAVE` **`EDIT 1 > TBL`** from index `29` upward for `.wt` wavetables, and select `.scl` scales (`MICRO`) + `.kbm` keyboard mappings (`K4 KBM`) under **`SCL > MICRO 61`**!

See [Tutorial 06](../docs/tutorials/06_surge_data_pack_guide.md) for the complete Android walkthrough.

## Attribution & Licence
All factory patches and `.wt` wavetables are transpiled from the official **[Surge XT](https://surge-synthesizer.github.io/)** repository by the **Surge Synth Team**, licensed under **[GPL-3.0-only](../LICENSE)**.
