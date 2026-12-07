# FrankenLucca Unleashed `v1.15` — Release Notes

**Release:** `v1.15` (`frankenlucca_unleashed-1.15.rfm1`, `NATIVE MC` Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`, Android-parity `web/emu/` live browser WebAssembly workstation `/demo/`, native `VST3` / `CLAP` / `LV2` DAW builds, `tools/dsp2felucca.py`, `demo_sine.wasm`, `felucca_unleashed-surge_data_pack.zip`, and `felucca_unleashed-soundfont_pack.zip`)  
**Firmware `.rfm1` Size & SHA-256:** `4,594,779` bytes · `a0c4533b617ded1f1ab2df96ddf78950dcc8c7f934b2554c3022de847e5a6d99`  
**Companion Data Pack 1 (Surge XT) Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Companion Data Pack 2 (SoundFont `CC0 1.0`) Size & SHA-256:** `6,296,075` bytes (`felucca_unleashed-soundfont_pack.zip`) · `8fe176e855cd961d6de24ff2689d306a8bd59365bfd3a1e7a26db48431bd5841`  
**User DSP Example Size & SHA-256:** `456` bytes (`demo_sine.wasm`) · `8d13e75c10eb9328dc24b617f36dc0120724452d52b63cdf67888b336af0add6`  
**Target Mobile Host:** **FrankenLucca Studio `v1.1.5+`** (`org.frankenlucca.studio`, `versionCode = 22`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v1.15`** delivers three flagship upgrades together with the new step-by-step **[Tutorial 11 — Ordered Installation & Setup Guide](tutorials/11_installation_setup_order_guide.md)**:

1. **64-Engine Frontier DSP Modernization (`test_dsp_aliasing_upgrade.c`: `58/58` + `64`-Engine RMS Audit):** Upgrades synthesis purity and analog warmth across the engine roster with C1 quadratic **`PolyBLAMP` `osc_tri` (`+15.2 dB` SFDR)**, interpolated **`sine_i()`** look-ups (`+31.3 dB` SFDR in `WHEEL`, `ADDTV`, `VOX PRO`, `VOX SING`), **4-point Cubic Hermite** interpolation (`+19.7 dB` SFDR in `VITALIS`, `GRNSM`, `GRIMM`, `ENSEMB`, `VECTOR`, `PHYS 2`, `FAUNA`, `ADPCM`), **Constant-Power `sin/cos` stereo panning** (`fx.c`), **`ADAA1`** antiderivative antialiasing (`+12.0 dB` SFDR in `VA PRO 1–7`, `BS-MONO`, `FRODHES`, `FAUNA`, `VITALIS`, `SURGE`, `P5 REV4`, `P600`, `MARE`, `HADES`, `NOISE PRO`, `USER DSP`), **5-band DFT mipmaps** (`FMX` / `HYPER8`), **PolyBLEP hard-sync & metallic drums**, selective **`2×` oversampling** (`BS-MONO`, `FRODHES`, `HYPER8`, `CZ`, `VITALIS` time-warps), and a **`PADsynth`** spectral mode (`VTL_SPCT_PADSNT`) in `#61 VITALIS`.
2. **16-Channel GM Backing Bus Keeping 4 Live Synth Tracks (`T1..T4`):** Adds [`ul_gm_bus.c/.h`](../firmware/src/unleashed/ul_gm_bus.c) (`32` dedicated Cubic-Hermite SoundFont voices sharing the `8 MiB` `ul_sfz_pool`) and multi-program `ul_gm_bank_t` (`ul_multisample.c`), auto-loading `/data/soundfonts/gm_default.sf2` with Data Pack 2 `.sf2` + built-in algorithmic fallback so full `5..16`-channel MIDI files play cleanly while keeping **`T1..T4`**, `.f11`/`.rfm1state`, DAW stems, and `ED_CRV` `100%` backward-compatible (`ED_CRV op 125 sub 3`, **`Hybrid 4 Synth + 12 GM Bus`** in **FrankenLucca Studio `1.1.5`**).
3. **Android-Parity Live Browser WebAssembly Workstation (`/demo/`):** Replaces the minimal hardware strip in [`web/emu/`](../web/emu/index.html) with a responsive **FrankenLucca Studio `WS`** console (`web_ws_state()`, `web_knob8()`, `web_ws_action()`, `web_smf_load()`, Web MIDI In/Out) featuring `T1..T4`, `< ENG >`, `8` live labeled `PARAM 8 / MACROS 1–8` knobs, `PB/MOD` wheels, `RibbonStrip`, switchable **`KEYS | 2ROW | PADS | SKIFF`** bay, `.mid` loader, and `Stellar Freak` / `Leviathan` / `Titanium` themes.

See **[Tutorial 11 — Ordered Installation Guide](tutorials/11_installation_setup_order_guide.md)**, **[Tutorial 10 — Bidirectional `.mid` Import & Export](tutorials/10_midi_file_import_export_guide.md)**, **[User Manual](MANUAL.md)**, **[Live Browser Workstation (`/demo/`)](https://cibernakaq.github.io/Felucca-Unleashed/demo/)**, and **[Online `#docs` Hub](https://cibernakaq.github.io/Felucca-Unleashed/#docs)**.

---

## Verification (`v1.15`)

- **C Host Test Suites (`28/28` Passed, `0` Failed):** Includes **`test_dsp_aliasing_upgrade.c` (`58/58` passed)**, **`test_midi_file_smf.c` (`62/62` passed incl. `16`-ch GM bus)**, **`test_sample_sf2_pro.c` (`46/46` passed)**, and **`test_all64_rms_audit.c` (`64` engines / `1,989` presets, `grand_avg_rms = 0.1650`, `0` silent engines, `0` NaN, `0` clipping)**.
- **Browser WebAssembly (`web/emu/`):** `build/emu/felucca.wasm` (`4,038,598` bytes, `v1.15`), `emu_test.mjs`: `emu: all ok` (`7.2%` real time), and headless Chrome CDP verification (`0` console/runtime errors, `web_demo_ws_studio.png`).
- **Native DAW Plugins (`daw/`):** `ctest --test-dir build/daw` -> `1/1 Passed` (`FrankenLucca.vst3` / `FrankenLucca.clap` / `frankenlucca.lv2`).
- **`.rfm1` Validation (`rfm1_check.py` / `rfm1_run.exe`):** `ok` (`85` exports, `4.9×` real time, `chord rms 0.1289`, `peak 0.261`).

---

## Core Capability Summary (`v1.15`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 synth voices** (`T1..T4` full synthesis + `32` dedicated GM Backing Bus voices in `ul_gm_bus`) / **4 parts** + **`16`-Ch GM MIDI Backing** |
| **Synthesis Engines** | **64 selectable** (`65` total incl. `#1 DIGITAL`) with **`PolyBLAMP` / `ADAA1` / `4-pt Hermite` / `5-band FMX+HYPER8 Mipmaps` / `2× OS` / `PADsynth`** + `ENG B` Dual-Engine |
| **Built-In & Pack Presets** | **1,989 audited preset slots** across `64` engines (`grand_avg_rms = 0.1650`, `0` silent/NaN/clip) + **611** Surge XT `.u1p` + **19 CC0 `.sf2` + 3 `.sfz`** + optional `/data/soundfonts/gm_default.sf2` + **177** `.wt` + **14** `.txt` + **4** `.scl` + **2** `.kbm` |
| **MIDI Files (`.mid`) & Bus** | **1 / 4 / 7–16 ch `.mid` Import & Export** (`Hybrid 4 Synth + 12 GM Bus`, `Smart 4-Track Fold`, `Long Song >512` -> `SONG Chain`, `/data/midi/`, `ED_CRV op 125 sub 0..3`) |
| **Browser & Mobile Host** | **Android-Parity Live Browser `/demo/` (`4,038,598 B` Wasm)** + **FrankenLucca Studio `1.1.5`** (`NATIVE MC` ARM64 + `.rfm1` + Launchkey MK4 RGB/OLED sync) |
| **Display Palettes & Themes** | **21** `UI_PALETTES` (`FREAK` default, `LEVIA`, `TITAN`, `SOFT SLATE`) + `FULL` / `SOFT` / `NIGHT` Display Tone |
| **Insert FX / Filters / Reverbs** | **Constant-Power `sin/cos` Pan**, **50** Insert FX (`CONVL`, `MBSPLT`, `NNTUBE`, `USER`), **19** Twin Filter modes + **`DRAW FLT`**, **17** stereo Reverbs + `RE-201` Echo |
| **Runtime, DSP ABI & DAW** | **`NATIVE MC` ARM64 + `.rfm1`**, **`#63 USER DSP` + `dsp2felucca.py` `.wasm`**, **`ED_CRV 106 / 112–125`**, **`VST3` / `CLAP` / `LV2`** |
