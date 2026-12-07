# FrankenLucca Unleashed `v2.40`

Release of the **Multi-ABI Plugdata (`hvcc`) & Faust (`.wasm`) MIDI/MPE Creator Toolchain & `12` Procedural `.wasm` Examples**, synchronized with **FrankenLucca Studio `2.4.0`** (`versionCode = 29`) for Android.

---

## Highlights in `v2.40`

### 1. Unified Creator CLI (`tools/dsp2felucca.py`) for Plugdata (`hvcc`), Faust & C
- **Zero On-Device Compilation Required:** Compile `.pd` (`hvcc`), `.dsp` (`faust -lang c`), or `.c` modules offline on PC into compact, self-contained `.wasm` files (`-O3 -flto -ffast-math -fno-math-errno -Wl,--strip-all`, auto-detecting Windows LLVM `clang.exe` + `wasm-ld`).
- **Embedded `.felucca_meta` Custom Section:** Packages module name, author, version, mode (`synth` / `insert`), and parameter descriptors directly inside the `.wasm` binary (no companion `.json` needed) while continuing to support standard **Heavy (`hvcc`)** and **Official Faust (`faust -lang wasm`)** exports.
- **Full MIDI / MPE Event Hook (`fl_dsp_midi`):** Routes live Note On/Off, Velocity, Pitch Bend, Mod Wheel/CC, Channel/Poly Aftertouch, RibbonStrip, and MPE per-note expression into compiled Plugdata (`__hv_notein`, `__hv_ctlin`, `__hv_bendin`, `__hv_touchin`, `__hv_polytouchin`, `__hv_pgmin`), Faust (`freq`/`gain`/`gate` + `[midi:ctrl]`), and C modules.
- **Self-Validating CLI & Unit Test Suite:** `python tools/dsp2felucca.py --demo-sine -o build/demo_sine.wasm --verify` (`demo_sine.wasm`, `746` bytes) + `python -m unittest tests/test_dsp2felucca_midi_abis.py -v` verifying all 3 ABIs, zero external imports, zero NaNs, and clean RMS envelopes.

### 2. Twelve Bundled Procedural Foley & Instrument `.wasm` Examples (`tests/dsp_examples/`)
Every build ships all **`12` curated procedural `.wasm` examples** (`3.7–5.2 KB` each, zero external imports) + `demo_sine.wasm`:
1. `wood_knock_modal.wasm` — 3-mode hollow wooden door knock (`1–3` knock bursts)
2. `leaf_wind_aero.wasm` — Aerodynamic wind/breath noise & fluttering dry leaf resonance
3. `glass_shatter_shards.wasm` — Initial brittle crack + cascading high-Q shard partials
4. `exhausted_panting.wasm` — Rhythmically breathing/panting vocal tract noise + fatigue formant
5. `dog_whimper.wasm` — Pitch-bent crying/whimpering canine vocal tract
6. `chalkboard_nails.wasm` — Bow-slip stick-friction high screech & chalk cavity modes
7. `creaking_door.wasm` — Stick-slip impulse train into creaking wooden hinge modes
8. `thunder_lightning.wasm` — Sharp close lightning crack into long modulated thunder rumble
9. `rooster_crow.wasm` — Cock-a-doodle-doo formant sweep + vibrato phrasing
10. `child_giggle.wasm` — Pitch-bouncing bright airy child laugh syllables
11. `tin_roof_rain.wasm` — Density-controlled Poisson raindrop pinging on resonant tin roof
12. `bubbling_stream.wasm` — Harmonic-swept resonant water bubbles + flowing brook floor

### 3. New Documentation (`Tutorial 15`)
- Added **[Tutorial 15 — Pre-Compiled Plugdata (`hvcc`) & Faust (`.wasm`) MIDI Instruments](tutorials/15_plugdata_hvcc_faust_wasm_guide.md)** across `README.md`, `docs/MANUAL.md`, and the online Showcase Hub.

---

## Companion Packages & Verification
- **Paired Android Host (`FrankenLucca Studio 2.4.0`, `versionCode = 29`):** `FrankenLuccaStudio-2.4.0.apk` (`39,944,495` bytes, SHA-256 `F5343EB28EA8E11599BD6EE5F8444A408ED3C9C96F35E79AD3FCE87DCB4A3AFB`) embedding `libfm1core_frankenlucca.so` (`v2.40` float32 ARM64 Multi-Core), `LiteRT 2.4.1` QNN Hexagon NPU, and the Multi-ABI `wasm3` Plugdata/Faust MIDI host.
- **Native DAW Bundle & Browser Wasm:** `FrankenLucca-Unleashed-v2.40-native-daw-bundle.zip` (`10,956,604` bytes, 18 files; `test_daw_plugins` + `test_daw_core_mc` 2/2 passed; `fl_sbc_stub_self_test` 1/1 passed), `demo_sine.wasm` (`746` bytes, SHA-256 `fb76c459c8567cfc0794b6c54f8254fa0610cb1dd9819fb986778f436357037a`), and WebAssembly `build/emu/felucca.wasm` (`5,380,232` bytes, `v2.40`, `emu_test.mjs` all checks passed).
- **Audio & ABI Verification:** `test_dsp2felucca_midi_abis.py` (`7/7` passed, `0` skipped), `test_all64_rms_audit` (`70` engines / `2,143` presets, `grand_avg_rms = 0.1860`, `0` silent / NaN / clip), `test_all_engines_melody_poly_audit` (`70` engines / `140` complex presets, `grand_avg_rms = 0.2353`, `0` clicks / clips), and `test_v230_ui_engines` (`19/19` passed).
- **Asset Checksums (`SHA256SUMS.txt`):** Generated during release packaging via `tools/publish_releases.py`.
