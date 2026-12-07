# FrankenLucca Unleashed `v2.00` — Release Notes

**Release:** `v2.00` (**Native Bundle Edition**: `FrankenLucca-Unleashed-v2.00-native-daw-bundle.zip`, `NATIVE MC` ARM64 `float32` `libfm1core_frankenlucca.so` inside FrankenLucca Studio `2.0.0`, Turbo Browser WebAssembly `/demo/`, POSIX ARM64 SBC 2027+ `platform/` + `CMakePresets.json`, `tools/dsp2felucca.py`, `demo_sine.wasm`, `felucca_unleashed-surge_data_pack.zip`, and `felucca_unleashed-soundfont_pack.zip`)  
**Native DAW & SBC Bundle Size & SHA-256:** `9,415,063` bytes (`FrankenLucca-Unleashed-v2.00-native-daw-bundle.zip`) · `9509953d6cbec0d141cef033f1bdb3c546b409e380632050faab3a7c173eb1b5`  
**Companion Data Pack 1 (Surge XT) Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Companion Data Pack 2 (SoundFont `CC0 1.0`) Size & SHA-256:** `6,296,075` bytes (`felucca_unleashed-soundfont_pack.zip`) · `8fe176e855cd961d6de24ff2689d306a8bd59365bfd3a1e7a26db48431bd5841`  
**User DSP Example Size & SHA-256:** `456` bytes (`demo_sine.wasm`) · `8d13e75c10eb9328dc24b617f36dc0120724452d52b63cdf67888b336af0add6`  
**Target Mobile Host:** **FrankenLucca Studio `2.0.0`** (`org.frankenlucca.studio`, `versionCode = 23`, pure native `arm64-v8a` `float32`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5 `2027+`)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v2.00`** transitions the entire ecosystem off external `.rfm1` firmware cartridges to a pure **Native Bundle + Turbo `/demo/`** architecture while delivering **Wave 2 Frontier DSP** upgrades across all `64` synthesis engines:

1. **Wave 2 Frontier DSP Across All 64 Engines (`test_all64_rms_audit.c` `1,989` Slots, `grand_avg_rms = 0.1714`):**
   - **HIIR 2× Polyphase IIR Oversampling & `ADAA2`:** Extends 2nd-order antiderivative antialiasing and polyphase 2× oversampling across VA, waveshaping, FM/phase, and unison engines.
   - **8-Tap Windowed Sinc (`blackman`) & Free Stereo M/S Bridge:** Upgrades wavetable/sample/delay interpolation and brings true stereo Mid/Side width across spatial/pad engines.
   - **44.1 kHz Native Drums (`DRUM-X` + `PolyBLEP`), `44.1 kHz` Reverbs (`FDN8` / `PLATE` / `CLOUD` + Velvet Noise):** Eliminates sub-rate drum/reverb artifacts for studio-grade punch and spatial decay.
   - **Fant `LF` Glottal Source & 3-Stage Abel-Valimaki Dispersion:** Enhances `#52 VOX PRO` / `#54 VOX SING` vocal realism and `#51 PHYS 2` / `#58 FRODHES` / `#62 FAUNA` physical string/vessel brightness.
2. **Native `float32` ABI (`fm1core_audio_f32`), Multi-Core DAW & 2027+ ARM64 SBC Foundation (`platform/`):**
   - End-to-end `float32` audio rendering across [`daw/src/fl_android_native.c`](../daw/src/fl_android_native.c) and [`daw/src/fl_daw_core.c`](../daw/src/fl_daw_core.c) (`MC_WORKERS` + `Lagrange4` + lazy `fb_dirty`).
   - Reusable POSIX multi-core worker pool, AArch64 cross-toolchain, `CMakePresets.json` (`sbc-arm64-release`), and [`docs/SBC-ARM64-PORT-2027.md`](SBC-ARM64-PORT-2027.md) preparing standalone Raspberry Pi 5 / ARM64 SBC hardware ports for 2027+.
3. **Turbo `480×360` WebAssembly Workstation `/demo/` (`build/emu/felucca.wasm`, `4,475,041` bytes):**
   - Compiled with `-O3 -msimd128 -fno-math-errno`, expanded to `128 MiB` heap (`INITIAL_MEMORY=134217728`), decoupled audio/UI threads (`web_render_audio` / `web_ui_step`) with `Lagrange4` sample-rate adaptation (`5.2%` real-time CPU load), live **Mic / Line-In monitoring (`#micInBtn`)**, and **Drag-and-Drop / File Loading** (`.mid`, `.sf2`, `.wav`, `.wt`).
4. **`.rfm1` Retirement (`#63 USER DSP` Preserved):**
   - External `.rfm1` firmware cartridges are retired across `FrankenLucca Studio 2.0.0` and `Felucca Unleashed v2.00` releases. `wasm3` remains dedicated cleanly to `#63 USER DSP` user audio scripts (`demo_sine.wasm` + `tools/dsp2felucca.py`).

See **[Tutorial 11 — Ordered Installation Guide](tutorials/11_installation_setup_order_guide.md)**, **[User Manual](MANUAL.md)**, **[2027+ ARM64 SBC Port Guide](SBC-ARM64-PORT-2027.md)**, and **[Live Browser Workstation (`/demo/`)](https://cibernakaq.github.io/Felucca-Unleashed/demo/)**.

---

## Verification (`v2.00`)

- **All 26 Host C Suites + 64-Engine RMS Audit (`0` Failures):** Includes **`test_all64_rms_audit.c`** (`64` engines / `1,989` presets, `grand_avg_rms = 0.1714`, `max_pk = 0.7947`, `0` silent, `0` NaN, `0` clipping), **`test_dsp_aliasing_upgrade.c` (`58/58` passed)**, **`test_lote5_5a_unit.c` (`137/137`)**, **`test_tape_motion_unit.c` (`36/36`)**, and **`test_lote22_noisepro.c` (`48/48`)**.
- **Native DAW & Platform (`daw/` & `platform/`):** `ctest --test-dir build/daw` -> `2/2 Passed` (`test_daw_plugins`, `test_daw_core_mc`); `ctest --test-dir build/platform` -> `1/1 Passed`.
- **Browser WebAssembly (`web/emu/`):** `emu_test.mjs` -> `48/48` checks (`51.5 ms` = `5.2%` real time), plus headless Chrome CDP verification (`0` console/runtime/network errors, `172,800` live OLED pixels, [`docs/images/web_demo_ws_studio.png`](images/web_demo_ws_studio.png)).
