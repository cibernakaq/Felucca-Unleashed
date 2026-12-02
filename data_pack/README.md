# Felucca Unleashed — Surge XT Factory Pack (`v0.33`)

This directory contains the batch-transpiled Surge XT Factory patch library and wavetables ready for **Felucca Unleashed (`v0.33+`)** under **Remote FM-1 (`v0.3.0+`)** shared `/data/` storage.

## Contents
- `presets/SX_*.u1p` (**15 `ULB1` category banks**, **611 compatible presets** out of 641 Surge XT `patches_factory` `.fxp` files; 30 `Templates/` & `Tutorials/` skipped):
  - `SX_BASSES.u1p` (59), `SX_BRASS.u1p` (11), `SX_CHORDS.u1p` (8), `SX_FX.u1p` (27), `SX_KEYS.u1p` (16), `SX_LEADS.u1p` (131), `SX_MPE.u1p` (9), `SX_PADS.u1p` (65), `SX_PERCUSSI.u1p` (9), `SX_PLUCKS.u1p` (111), `SX_POLYSYNT.u1p` (104), `SX_SEQUENCE.u1p` (45), `SX_SPLITS.u1p` (5), `SX_VOCODER.u1p` (3), `SX_WINDS.u1p` (8)
- `wavetables/*.wt` (**177 Surge XT `.wt` wavetables** compatible with `#49 DWAVE` `USR1..3`)
- `surge_manifest.json` — Complete transpilation report

## Installation
1. Copy `presets/*.u1p` into your Remote FM-1 shared folder under `/data/presets/`.
2. Copy up to 64 `.wt` files at a time from `wavetables/` into `/data/wavetables/` for `#49 DWAVE` (`USR1..USR3`).
3. On Felucca Unleashed: open **`SAVE > FILES`** (`TYPE = PRST` or `WTAB`), pick any `SX_*.u1p` bank, press **`LOAD`** to open its preset list in RAM, scroll with **`K1` (`FILE`)**, and press **`LOAD`** on any preset (select `< BACK` + `LOAD` to return to the bank list). You can also save your current sound as an 80-byte **`ULP1`** `.u1p` file via **`SAVE`**!

## Attribution & Licence
All factory patches and `.wt` wavetables are transpiled from the official **[Surge XT](https://surge-synthesizer.github.io/)** repository by the **Surge Synth Team**, licensed under **[GPL-3.0-only](../LICENSE)**.
