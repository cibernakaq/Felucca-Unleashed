# FrankenLucca Unleashed `v1.12` — Release Notes

**Release:** `v1.12` (`frankenlucca_unleashed-1.12.rfm1`, `NATIVE MC` Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`, `web/emu/` live browser WebAssembly workstation, native `VST3` / `CLAP` / `LV2` DAW builds, `tools/dsp2felucca.py`, and `felucca_unleashed-surge_data_pack.zip`)  
**Firmware `.rfm1` Size & SHA-256:** `4,486,414` bytes · `a45a951d0f89cb342f4fd37b83a4621dabc1d56934283967140a1582ae55b1af`  
**Companion Data Pack Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Target Mobile Host:** **FrankenLucca Studio `v1.1.2+`** (`org.frankenlucca.studio`, `versionCode = 19`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v1.12`** launches the **[Live `480×360` WebAssembly Browser Workstation Demo (`/demo/`)](https://cibernakaq.github.io/Felucca-Unleashed/demo/)**, completes a comprehensive **All-64-Engine (`1,929`-Preset) RMS Loudness & Headroom Audit**, pairs with **FrankenLucca Studio `1.1.2`** for **Novation Launchkey 49 MK4 bidirectional DAW RGB & OLED feedback**, and introduces the transparent **[Open-Source Sustainability & 4 Funding Modes (`#support`)](https://cibernakaq.github.io/Felucca-Unleashed/#support)** hub.

See the **[User Manual](MANUAL.md)**, **[Sound Design Cookbook Hub (`64` Engines)](tutorials/cookbook/00_sound_design_cookbook_hub.md)**, and **[Online `#docs` Hub](https://cibernakaq.github.io/Felucca-Unleashed/#docs)** for complete guides and recipes.

---

## What's New in `v1.12`

### 1. Live `480×360` WebAssembly Workstation Demo (`/demo/`)
- **Try in Any Browser (`web/emu/`):** Built with Emscripten (`-DFELUCCA_UNLEASHED=1 -msimd128`), **[`https://cibernakaq.github.io/Felucca-Unleashed/demo/`](https://cibernakaq.github.io/Felucca-Unleashed/demo/)** runs the exact C/C++ firmware engine directly inside WebAudio + WebAssembly.
- **Full `touch1` Canvas & Quick Engine Buttons:** Interact directly on the `480×360` screen (`touch1` pointer events) and audition flagship engines in one click via quick buttons for **`#56 VA PRO`**, **`#61 VITALIS`**, **`#62 FAUNA`**, and **`#64 NOISE PRO`**.
- **Real-Time Efficiency:** Benchmarks at **`~6.3%` real-time CPU load** on PC while maintaining interactive visual scope, Bode curve, and parameter response.

### 2. All-64-Engine (`1,929`-Preset) RMS Balance Audit (`tests/test_all64_rms_audit.c`)
- **Full-Catalog Headroom Calibration:** Audited all **64 selectable engines** (`NENG_SHOWN`) and **1,929 built-in presets** through the full `mix_block()` DSP path (`mi_dsp.lib` linked).
- **Normalized Engines & Grand Average:** Calibrated **`#21 TERRAIN`** (`0.2472` avg RMS) and **`#60 GRIMM`** (`0.1866` avg RMS) into the target pocket, achieving a **`0.2073` grand average RMS** across all `64` engines with **`0` silent engines**, **`0` NaNs**, and **`0` clipping**.

### 3. Paired Novation Launchkey 49 MK4 Bidirectional DAW Feedback
- Paired with **FrankenLucca Studio `1.1.2`**, **Novation Launchkey MK4** controllers (`0x14` regular MK4 & `0x13` Mini MK4) receive bidirectional DAW port feedback:
  - DAW Mode handshake (`9F 0C 7F` / `9F 0C 00`) on the dedicated DAW port while leaving keys, pitch, and mod untouched.
  - 7-bit RGB pad SysEx (`F0 00 20 29 02 <modelId> 01 43 <padId> <R> <G> <B> F7`) synced to the active Theme (`Stellar Freak`, `Leviathan Teal`, `Titanium MK2`, etc.), active Track (`T1..T4`), and Surface Mode (`SCALE` / `DRUM` / `SMPL` / `FX` / `ARP` / `WP`).
  - OLED Display SysEx (`0x20` stationary Engine/Preset/Page + `0x21` temporary Macro/Encoder readouts), toggleable via **`Launchkey MK4 LEDs & OLED`** in **MIDI & audio**.

### 4. Open-Source Sustainability & 4 Funding Modes (`site/#support`)
- **100% `GPL-3.0-only` Core:** Every synthesis engine, MIDI controller profile, `Sound Lab` panel, and DAW plugin stays free and open source with zero paywalls or subscriptions.
- **4 Transparent Sustainability Modes:**
  1. **Direct Patronage:** [GitHub Sponsors](https://github.com/sponsors/cibernakaq) (active verified channel).
  2. **Community Feature Bounties:** Transparent roadmap goals in [GitHub Discussions](https://github.com/cibernakaq/Felucca-Unleashed/discussions).
  3. **Optional Studio Sound Packs:** Curated artist presets & packs while keeping 100% of core code `GPL-3.0-only`.
  4. **Corporate / Hardware Sponsorship:** Bronze, Silver & Gold partner tiers (`Ko-fi` and `Polar.sh` remain gated until creator accounts are verified).

---

## Core Capability Summary (`v1.12`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** (`23 ms` soft steal, DC clamp, `STEAL`/`ACTIVE`, `VOICE SPREAD`) / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `R-RBN`, `RND-R`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **64 selectable** (`65` total incl. retired `#1 DIGITAL`) across `15 + 7 + 15 + 10 + 14 + 3` + `ENG B` Dual-Engine |
| **Built-In & Pack Presets** | **1,929** browsable built-in presets (**`0.2073` grand avg RMS**, `0` silent/NaN/clip) + **64/64 Universal `INIT`** (+ **611** Surge XT `.u1p`, **177** `.wt`, **14** EN/ES `text/*.txt`, **4** `.scl` + **2** `.kbm`) |
| **Browser & Mobile Host** | **Live `480×360` Wasm Demo (`/demo/`, `~6.3%` PC)** + **FrankenLucca Studio `1.1.2`** (`NATIVE MC` ARM64 + `.rfm1` + Launchkey MK4 RGB/OLED DAW sync) |
| **Display Palettes & Themes** | **21** `UI_PALETTES` (`FREAK` default, `LEVIA`, `TITAN`, `SOFT SLATE`, etc.) + `FULL` / `SOFT` / `NIGHT` Display Tone |
| **Insert FX / Twin Filter / Reverbs** | **50** Insert FX (`CONVL`, `MBSPLT`, `NNTUBE`, `USER`, etc.) / **19** Twin Filter modes + **`DRAW FLT`** 16-band EQ / **17** stereo Reverbs + `RE-201` Echo |
| **Modulation & Sequencing** | **40-slot `SMAT 40`** (`PATHX`, `PATHY`, `CHAOS`), `LORENZ`/`ROSSLER`/`PATH 2D`, `PERLIN`, `512`-step `Skiff` + `13` `Tessera` generators + **`SCENE MATRIX 4×4`** |
| **Runtime, DSP ABI & DAW** | **`NATIVE MC` ARM64 + `.rfm1`**, **`#63 USER DSP` + `dsp2felucca.py` `.wasm`**, **`ED_CRV 106 / 112–124`**, **`VST3` / `CLAP` / `LV2`** |
