# FrankenLucca Unleashed `v2.50` Release Notes

**Release date:** 2026-12-08  
**Paired host:** [FrankenLucca Studio `2.5.0`](https://github.com/cibernakaq/FrankenLucca-Studio) (`versionCode = 31`, `NATIVE MC` `float32`)  
**Browser Demo:** [FrankenLucca WebAssembly Studio (`/demo/`)](https://cibernakaq.github.io/FrankenLucca/demo/)

---

## Highlights in `v2.50`

### 1. Universal `ULP2` / `ULB2` Preset & Bank Engine (Zero Legacy `.rfm1` Limits Across All 70 Engines)
- **Structured TLV Preset Architecture (`firmware/src/unleashed/ul_preset_v2.h`):** Introduces `ULP2` (single patch) and `ULB2` (multi-preset bank) containers breaking the legacy 12-character uppercase and 11-category caps across every synthesis engine (`0..69`):
  - **`META` (`79 B`):** Full up to 31-char mixed-case patch name, author name, and **21 rich categories** (`CAT2_NONE=0`..`CAT2_ORGAN=20`: `Bass`, `Lead`, `Pad`, `Brass`, `Keys`, `Pluck`, `Poly`, `Seq`, `Arp`, `FX`, `Perc`, `Bell`, `String`, `Choir`, `Wind`, `Drone`, `Chiptune`, `Texture`, `Vocal`, `Organ`) mapped bidirectionally to legacy `CAT_*` indices.
  - **`WTBL` (`30 B/entry`):** Normalized wavetable binding references (`name` + `FNV-1a` content hash).
  - **`SMAT` (`6 B/entry`):** 40-slot modulation matrix routes (`src`, `dst`, `depth`).
  - **`MODQ` (`14 B`):** Extended modulation & performance metadata.
  - **`SX2P` (`122 B`):** Native dual-scene (`Scene A + Scene B`) configuration payload for `#53 SURGE v2`.
- **Expanded Virtual Cart `fs1` Capacity (`firmware/src/unleashed/fs1_ul.c`):** Raises library storage to **`FS1_MAX_FILES = 1024`**, **`FS1_MAX_BANK = 512`**, and **`FS1_MAX_LIB = 4096`** backed by a `1 MiB` `.pool` blob cache (`lib_blob_pool`) so large third-party preset packs remain resident in memory without truncating patches or resetting `.u2p` metadata.
- **Unified Hardware Browser & Search (`firmware/src/ui*.c`):** Unifies internal ROM presets (`UP_SLOTS`) with `fs1.lib_recs[]` across an **`8,192`-slot** `.pool` browser cache (`BR_MAX_CACHE`), `22` category filter modes (`ALL`, `FAV`, `INIT` + 19 `CAT2_*`), and `PRST FIND` matching mixed-case full names, authors, and tags while preserving live track sound names (`trk_ext_lib`).

### 2. Reimplemented `#53 SURGE v2` (Pure C `float32` Option A with Deep Surge XT Parity)
- **Full Dual-Scene Architecture (`eng_surge.c`, `ul_surge2_state.h`):** Supports **`Single`**, **`Dual`**, and **`KeySplit` / `ChSplit`** (`split_key`) modes running **Scene A + Scene B** simultaneously with **3 oscillators per scene**, continuous **`11`-filter topology** (`LP12/24`, `BP12/24`, `HP12/24`, `NOTCH`, `COMB`, `S&H`, `VINTAGE`, etc.) with **`8` filter routing topologies** (`Serial 1..3`, `Dual 1..2`, `Stereo`, `Ring`, `Wide`), and **`6` waveshaper modes** (`Soft`, `Hard`, `Asym`, `Sin`, `Digital`, `Wavefold`) under 2× ADAA antialiasing.
- **All `12` Surge Oscillator Modes (`SG2_CLAS`..`SG2_AUDIOIN`):** Includes Classic, Modern/Saw+PW, **Wavetable (`SG2_WT` streaming directly from the 64-slot `.pool` LRU `.wt` cache in `ul_wt_cache.h`)**, Window, Sine, FM2, FM3, String (Karplus-Strong physical waveguide), Twist, Alias, S&H Noise, and **Audio Input (`SG2_AUDIOIN` fed via `ul_voc_ext_buf`)**.
- **Surge FX & Modulation Bridge:** Maps Surge insert FX chains (`Delay`, `Chorus`, `Juno Chorus`, `Phaser 8`, `Rotary`, `Tape 2`, `OTT`, `EQ3`, `Distortion`) directly into per-track `INS1..INS3` slots plus `SMAT 40` matrix slots for deep `.fxp` preset fidelity.
- **Shared `.wt` Cache in `#49 DWAVE` (`eng_dwave.c`):** Streams Surge `"vawt"` (`int16` & `float32`) and PCM/float32 `.wav` multi-frame wavetables through one unified `.pool` LRU cache.
- **SysEx Studio Bridge (`ED_CRV ops 83 & 84` in `editor_crv.c`):** 7-bit SysEx-safe chunked transfer up to `192 KiB` (`op 83`) for `ULP2`/`ULP1` apply, `WT_LOAD_BIND`, `WT_CACHE_PUT`, and hash bind, plus live Scene A/B inspector and setter (`op 84`).

### 3. Complete Surge XT Ecosystem: Base Pack (`3.27 MiB`) + Full Expansion Pack (`29.04 MiB`)
- **Base Data Pack (`felucca_unleashed-surge_data_pack.zip`, `3,430,671` bytes):** All **`641/641`** official Surge XT Factory `.fxp` patches (`0` skipped) across `17` `ULB2` `.u2p` banks + **`221`** normalized `"vawt"` `.wt` wavetables + `factory_catalog.json` (`70` engines / `2,081` internal presets) + `surge_catalog.json` (`641`) + `6` Scala microtunings + `14` EN/ES lyric scripts. **Embedded inside FrankenLucca Studio `2.5.0` APK** for instant zero-config first boot!
- **Optional Full Expansion Pack (`felucca_unleashed-surge_full_expansion_pack.zip`, `30,448,371` bytes / `29.04 MiB`):** Every Surge XT Factory + Third-Party `.fxp` patch (**`3,563/3,563` patches**, `0` skipped) across `33` `ULB2` `.u2p` banks, all **`1,097` `.wt` wavetables**, **`200` Scala tunings**, and `surge_full_catalog.json` — downloadable in 1 tap from the Android Preset Browser or installable manually from Releases!

---

## Verified Build & Audit Matrix (`v2.50`)

- **All-70-Engine RMS Audit (`test_all64_rms_audit.c`):** `70` engines, **`2,143`** built-in presets, `grand_avg_rms = 0.1839`, **`0` silent**, **`0` NaN**, **`0` clip**, **`0` peak >= 0.90**.
- **All-Engines Melody & Polyphonic Stress Audit (`test_all_engines_melody_poly_audit.c`):** `70` engines / **`140`** heavy presets, `grand_avg_rms = 0.2320`, **`0` silent**, **`0` NaN**, **`0` clip**, **`0` clicks**, **`0` peak >= 0.90**.
- **Universal Browser & Surge v2 Verification (`test_ulp2_universal_browser.c` & `test_surge_v2_fxp_parity.c`):** **`19/19`** + **`89/89`** assertions passed.
- **Native DAW & ARM64 SBC SDK (`build/FrankenLucca-Unleashed-v2.50-native-daw-bundle.zip`):** `11,094,961` bytes (`VST3`, `CLAP`, `LV2`, `fl_daw_core.h`, `fl_mc_posix`), `test_daw_core_mc.exe` `0` failures.
- **WebAssembly Studio (`/demo/`):** `build/emu/felucca.wasm` (`5,439,973` bytes), `emu_test.mjs`: `emu: all ok`.
