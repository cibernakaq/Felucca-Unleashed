# FrankenLucca Unleashed `v2.60` Release Notes

**Release date:** 2026-12-08  
**Paired host:** [FrankenLucca Studio `2.6.0`](https://github.com/cibernakaq/FrankenLucca-Studio) (`versionCode = 32`, `NATIVE MC` `float32`)  
**Browser Demo:** [FrankenLucca WebAssembly Studio (`/demo/`)](https://cibernakaq.github.io/FrankenLucca/demo/)

---

## Highlights in `v2.60`

### 1. Core Hardware Workstation DAW Bridge (`ED_CRV op 85` & Poly-AT Punch-In FX `op 117`)
- **Direct Mixer, Send, Mute & Transport Control (`ED_CRV op 85` / `0x55` in `firmware/src/unleashed/caravel/editor_crv.c`):**
  - **`sub 0` (Master Volume):** Sets global workstation `song.master_q12` directly and synchronizes `ul_master_pot_sync` across `master.c` and `daw/src/fl_daw_core.c`.
  - **`sub 1` (Global Sends & Tempo):** Adjusts Reverb Send/Size (`G_RSIZE`), Delay Mix (`G_DMIX`), Dual-Scene `#53 SURGE v2` crossfade (`scene_mix`) / Vocoder mix, and global Tempo (`G_BPM` `40..240`).
  - **`sub 2` (`PARTS 2` Mute / Solo):** Per-track mute/unmute/toggle with `MIN 1 PART ON` voice-steal safeguard.
  - **`sub 3` (Parameter Page Turn):** Bidirectional `PAGE - / +` (`page_turn`) keeping controller OLEDs, `op 113` telemetry, and tablet UI in sync.
  - **`sub 4` (Skiff 16-Step, Metronome, Loop & Retrospective Capture):** Toggle Skiff steps `0..15`, toggle click/loop flags, trigger `cap_rec(ti)`, and read a 22-byte 7-bit telemetry frame (`master7`, `bpm`, transport flags, `off_mask`, active track, 16-bit step mask, and moving `play_step16` playhead).
- **Pressure-Modulated Punch-In FX (`ED_CRV op 117 action == 4`):**
  - Accepts continuous 7-bit Polyphonic Aftertouch pressure (`0..127`) on Punch-In FX pads to morph filter cutoff, modulation depth, repeat throw, and insert FX intensity in real time while held, cleanly restoring snapshots on release with bit-identical idle audio.

### 2. Full Paired Novation Launchkey 49 MK4 Integration Ecosystem
- Designed in tandem with **FrankenLucca Studio `2.6.0`** to unlock **64 Virtual RGB Pads** (4 banks: `FX + Poly-AT`, `Ch 10 Drums + Poly-AT`, `16-Step Skiff / 4×4 Scene Matrix`, `Quick Recall + Macros + Scale Vault`), **9 Faders** (`Master`, `T1..T4`, `Reverb`, `Delay`, `Scene Mix`, `BPM`), **9 Fader Buttons** (`Track Select`, `Mute`, `Compare A/B`), **3 Relative Encoder Banks** (`PARAM 8`, `MACROS 1–8`, `BROWSE` for 70-engine + Surge preset stepping), **Touch-to-Peek OLED previews (`Ch 15 0xBE`)**, and live **OLED (`0x20`/`0x21`)** engine/preset readouts.

### 3. Inherited Flagship Stack (`v2.50`+)
- **70 Selectable Engines** (`#53 SURGE v2` Dual-Scene w/ `.fxp`/`.wt` LRU cache, `#68 MOSAIC`, `#69 ATTRACTOR`, `#70 SPECTRA`, `#65 PULSAR`, `#66 SCANNED`, `#67 NEURAL`, `#56 VA PRO` Tri-VCO, `#61 VITALIS`, `#62 FAUNA`, `#63 USER DSP` Multi-ABI `.wasm`, `#64 NOISE PRO`, and `20-Band Vocoder`).
- **Universal `ULP2`/`ULB2` 21-Category Library:** `641` Base Surge XT Factory patches + `221` `.wt` embedded (`3.27 MiB`), expandable to `3,563` patches + `1,097` `.wt` + `200` Scala tunings (`29.04 MiB` Full Expansion Pack).

---

## Verified Build & Audit Matrix (`v2.60`)

- **Launchkey Core C Hooks (`tests/test_lk_mk4_core_hooks.c`):** **`49/49`** passed (`op 85 sub 0..4`, `op 117 action 4` modulation/restore, bit-identical idle audio).
- **Universal Browser & Surge v2 (`tests/test_ulp2_universal_browser.c`):** **`19/19`** passed.
- **All-70-Engine RMS Audit (`test_all64_rms_audit.c`):** `70` engines, **`2,143`** built-in presets, `grand_avg_rms = 0.1839`, **`0` silent**, **`0` NaN**, **`0` clip**, **`0` peak >= 0.90**.
- **All-Engines Melody & Polyphonic Stress Audit (`test_all_engines_melody_poly_audit.c`):** `70` engines / **`140`** heavy presets, `grand_avg_rms = 0.2320`, **`0` silent**, **`0` NaN**, **`0` clip**, **`0` clicks**, **`0` peak >= 0.90**.
- **Native DAW & ARM64 SBC SDK (`build/FrankenLucca-Unleashed-v2.60-native-daw-bundle.zip`):** **`11,112,753`** bytes (`VST3`, `CLAP`, `LV2`, `fl_daw_core.h`, `fl_mc_posix`).
