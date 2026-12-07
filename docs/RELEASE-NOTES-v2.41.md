# FrankenLucca Unleashed `v2.41`

Point maintenance release fixing accidental `+12 st` Shimmer bleed in default **`HALL` (`rt = 2`)** and **`PLATE` (`rt = 3`)** reverbs while preserving the full Signalsmith 8×8 Shimmer & Cloud algorithms globally across all 70 engines under **`FX › REVERB › SHIMR` (`rt = 6`)** and **`CLOUD` (`rt = 8`)**, synchronized with **FrankenLucca Studio `2.4.1`** (`versionCode = 30`).

---

## What's Fixed in `v2.41`

- **Clean Default `HALL`, `PLATE` & `FDN8` Reverbs ([`firmware/src/fx.c`](../firmware/src/fx.c)):**
  - `G_RTYPE` defaults to `2` (`HALL`) at power-on (`params.c`). Previously, `ul_fx_run_hook_rev()` passed raw `rt` (`2`, `3`, `4`) to `ul_w3_hooks.fdn_rev_f32()`, accidentally triggering `W3FdnReverb` `mode = 2` (**`SHIMMER` `+12 st` feedback**) on **`HALL`** and `mode = 3` (**`CLOUD`**) on **`PLATE`** across every engine whose presets have `P_REV > 0`.
  - Fixed `ul_fx_run_hook_rev()` to map `rt == 2` (`HALL`) -> `mode = 0u`, `rt == 3` (`PLATE`) -> `mode = 1u`, and `rt == 4` (`FDN8`) -> `mode = 0u` (with proper modulation & pre-delay scaling).
- **Opt-In Shimmer Preserved for All 70 Engines:**
  - Selecting **`SHIMR` (`rt = 6`)** or **`CLOUD` (`rt = 8`)** in `FX › REVERB › TYPE` (plus `FX › AFTER` `AFTERBURNER`) continues to run the exact `W3FdnReverb` `+12 st` / `Cloud` feedback tank globally for any synthesis engine.
- **Regression Test (`tests/test_reverb_hall_vs_shimmer.c`):**
  - Verifies pure `220 Hz` reverb tail upper-octave ratios (`440 + 880 + 1760 Hz / 220 Hz`) are `< 0.0002` in `HALL` (`0.000004`), `PLATE` (`0.000001`), and `FDN8` (`0.000006`), while `SHIMR` (`0.002597`) delivers `> 50×` stronger `+12/+24 st` harmonic tails.

---

## Companion Packages & Verification
- **Paired Android Host (`FrankenLucca Studio 2.4.1`, `versionCode = 30`):** `FrankenLuccaStudio-2.4.1.apk` (`39,944,767` bytes, SHA-256 `d1ef754e85de7d4512a6dd73db49103da143d6b4fd2ca27eac86ba947f916fd9`) embedding `v2.41` float32 ARM64 Multi-Core, `LiteRT 2.4.1` QNN Hexagon NPU, and Multi-ABI `wasm3` Plugdata/Faust MIDI host.
- **Native DAW Bundle & Browser Wasm:** `FrankenLucca-Unleashed-v2.41-native-daw-bundle.zip` (`10,956,901` bytes, 18 files; `test_daw_plugins` + `test_daw_core_mc` `2/2` passed; `fl_sbc_stub_self_test` `1/1` passed), `build/emu/felucca.wasm` (`5,380,339` bytes, `v2.41`, `emu_test.mjs` all checks passed).
- **Audio & DSP Audits (`v2.41`):** `test_reverb_hall_vs_shimmer` passed (`HALL`/`PLATE`/`FDN8` `≤ 0.000006` vs `SHIMR` `0.002597`), `test_dsp2felucca_midi_abis.py` (`7/7` passed, `0` skipped), `test_all64_rms_audit` (`70` engines / `2,143` presets, `grand_avg_rms = 0.1845`, `0` silent / NaN / clip), `test_all_engines_melody_poly_audit` (`70` engines / `140` presets, `grand_avg_rms = 0.2321`, `0` clicks / clips), and `test_v230_ui_engines` (`19/19` passed).
