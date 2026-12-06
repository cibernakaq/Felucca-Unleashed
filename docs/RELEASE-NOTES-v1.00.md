# FrankenLucca Unleashed `v1.00` — Release Notes

**Release:** `v1.00` (`frankenlucca_unleashed-1.00.rfm1`, `NATIVE MC` Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`, native `VST3` / `CLAP` / `LV2` DAW builds, `tools/dsp2felucca.py`, and `felucca_unleashed-surge_data_pack.zip`)  
**Firmware `.rfm1` Size & SHA-256:** `4,445,361` bytes — `D2B43298AFDE0D0758B25EB41DA50418F9431B8293E608EC42809567C485BB7E`  
**Target Mobile Host:** **FrankenLucca Studio `v1.0.0+`** (`org.frankenlucca.studio`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v1.00`** marks the milestone V1.00 flagship release with **63 selectable synthesis engines (`64` total including retired `#1 DIGITAL`)**, **1,788 built-in browsable presets** (+ **611** Surge XT `.u1p` presets & **177** `.wt` wavetables), **50 Insert FX algorithms**, **`NATIVE MC`** multi-core ARM64 execution on Android (`libfm1core_frankenlucca.so`), the programmable **`#63 USER DSP`** engine + **Faust/Plugdata `.wasm` ABI (`tools/dsp2felucca.py`)**, a full suite of clean-room spectral, chaos, neural, and live performance DSP modules (`VITALIS` Dual-Warp & cubic smooth, `LORENZ`/`ROSSLER`/`PATH 2D` LFOs, `DRAW FLT` 16-band drawable EQ, `MB-SPLT`, `CONVL`, `NN-TUBE`, and `SCENE MATRIX 4×4`), and refreshed **`480×360`** dual-pane animated FX, ARP, `MENU`, and `NAME` interfaces.

See the **[User Manual](MANUAL.md)** and **[Sound Design Cookbook Hub](tutorials/cookbook/00_sound_design_cookbook_hub.md)** for full guides and recipes.

---

## What's New in `v1.00`

### 1. `#63 USER DSP` & Faust / Plugdata `.wasm` Pipeline (`eng_userdsp.c`, `tools/dsp2felucca.py`)
- **8 Built-In Micro-DSP Topologies (`32` Voices, `16` Presets):** `VA-FOLD`, `PM-BELL`, `SUPR-WT`, `PHAS-PD`, `FORMNT`, `ADD-TLT`, `RING-FM`, and `NOISRES` paired with a per-voice ZDF SVF, `tanh` drive stage, and tone tilt (zero heap allocations, zero libm calls).
- **Standalone `.wasm` Compiler & Validator (`tools/dsp2felucca.py`):** Compiles **Faust (`.dsp`)**, **Plugdata / Pure Data (`.pd` via `hvcc`)**, and **C (`.c`)** modules into standalone WebAssembly binaries exporting `fl_dsp_init(int sr)`, `fl_dsp_set_param(int idx, float v01)`, and `fl_dsp_process(inL, inR, outL, outR, nframes)`.
- **Bridge Control (`ED_CRV op 124`):** Synchronizes 8 live user parameters, bypass toggle, and 14-bit `prog_hash` across `#63 USER DSP` and Insert `#50 USER` (`IT_USER`).

### 2. Clean-Room Spectral, Chaos, EQ, Neural & Scene Suite (`ul_v100_serum2.{c,h}`, `fx_ins_ul.c`, `ul_vitalis_ui.c`)
- **`VITALIS` Dual-Warp & Cubic Smooth (`op 119`):** Adds secondary **`WARP B`** mode/amount, **`CUBIC`** smooth interpolation, and **`A>B` / `B>A`** warp chain ordering directly on the `480×360` `EDIT > VITALIS` touch panel.
- **`LORENZ` / `ROSSLER` Chaos & `PATH 2D` LFO (`op 120`):** Adds deterministic RK2 `LORENZ` and `ROSSLER` chaotic attractors plus a 16-node Catmull-Rom **`PATH 2D`** XY spline LFO (8 presets + touch node dragging) feeding new `SMAT 40` sources (`PATHX`, `PATHY`, `CHAOS`).
- **`DRAW FLT` 16-Band Drawable Peaking EQ (`op 121`):** Finger-paintable 16-band peaking EQ directly atop `EDIT > FILTER` (`[DRAW]` toggle) and `TWIN FLT`.
- **New Insert FX (`#47..#50`, `op 122`, `50` Total Algorithms):**
  - **`#47 CONVL`:** 8 compact 32-tap mathematical FIR impulse responses (`ROOM`, `HALL`, `SPRG`, `PLAT`, `CAB`, `BODY`, `THRT`, `METL`) with damping and level controls.
  - **`#48 MBSPLT`:** Linkwitz-Riley 4th-order (`LR4`) crossover (`LP/HP`, `M/S`, `SUB`) splitting `INSERT 1` across `INSERT 2/3` (with low-band bypass option).
  - **`#49 NNTUBE`:** 2-layer `tanh` MLP saturator (`TUBE`, `TAPE`, `TRNS`) with `DRIVE` and `BIAS` shaping.
  - **`#50 USER` (`IT_USER`):** Programmable parameter gain/morph bridge paired with `#63 USER DSP`.
- **`SCENE MATRIX 4×4` (`op 123`):** 4-track × 4-scene live clip & scene launcher with quantized triggers (`OFF`, `1/4`, `1BAR`, `2BAR`, `4BAR`) rendered on `SEQ` / `SONG` / `SEQ MIX` right-hand cards.

### 3. `NATIVE MC` Hybrid ARM64 Multi-Core (`daw/src/fl_android_native.c`)
- Upgrades Android native execution (`libfm1core_frankenlucca.so`) to **`NATIVE MC`**: a persistent lock-free/futex worker pool (up to 6 worker threads), ARM64 Big/Prime core pinning via `cpuinfo_max_freq`, and optional Android ADPF (`APerformanceHintSession`) tuning for sustained multi-core DSP headroom.

### 4. `480×360` Animated `FX`, `ARP`, `MENU` & `NAME` UI Polish
- Full `480×360` dual-pane rendering (`ul_view_full_panel_graph() == 1`) across all **19 `FAM_FX` pages** (`DLY 3` RE-201 Space Echo, `VOCODER`, `MI FX`, `MASTER`, etc.) and all **6 `FAM_ARP` pages** (`ARP 3` Oroshi & Ka-ta, `ARP PRO`, `ARP SEQ`, `ARP TAP`), plus full-canvas **`MENU`** and **`NAME`** QWERTY touch modals with zero lint errors (`ink=0, oob=0, ovl=0`).

---

## Core Capability Summary (`v1.00`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** (`23 ms` soft steal, DC clamp, `STEAL`/`ACTIVE`, `VOICE SPREAD`) / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `R-RBN`, `RND-R`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **63 selectable** (`64` total incl. retired `#1 DIGITAL`) across `15 + 7 + 15 + 10 + 13 + 3` + `ENG B` Dual-Engine |
| **Built-In Presets** | **1,788** browsable presets + **63/63 Universal `INIT`** (+ **611** Surge XT `.u1p` & **177** `.wt` in `data_pack/`) |
| **Insert FX / Twin Filter / Reverbs** | **50** Insert FX (`CONVL`, `MBSPLT`, `NNTUBE`, `USER`, etc.) / **19** Twin Filter modes + **`DRAW FLT`** 16-band EQ / **17** stereo Reverbs + `RE-201` Echo |
| **Modulation & Sequencing** | **40-slot `SMAT 40`** (`PATHX`, `PATHY`, `CHAOS`), `LORENZ`/`ROSSLER`/`PATH 2D`, `PERLIN`, `512`-step `Skiff` + `13` `Tessera` generators + **`SCENE MATRIX 4×4`** |
| **Runtime, DSP ABI & DAW** | **`NATIVE MC` ARM64 + `.rfm1` (`D2B43298...`)**, **`#63 USER DSP` + `dsp2felucca.py` `.wasm`**, **`ED_CRV 112–124`**, **`VST3` / `CLAP` / `LV2`** |

---

## Verification Suites

- **V1.00 DSP & UI Suites:** [`tests/test_v100_serum2_dsp.c`](../tests/test_v100_serum2_dsp.c), [`tests/test_v100_ui_480_fx_arp.c`](../tests/test_v100_ui_480_fx_arp.c)
- **DAW Plugin CTest Suite:** [`daw/tests/test_daw_plugins.c`](../daw/tests/test_daw_plugins.c) (`VST3`, `CLAP`, `LV2` dynamic load, audio RMS/NaN, macros, SysEx, 44.1/48 kHz)
- **`.rfm1` & Tooling Checks:** `cfw2rfm1` + `rfm1_check.py` + `rfm1_run.exe`, [`tools/dsp2felucca.py`](../tools/dsp2felucca.py) (`--demo-sine --verify`), and [`tools/check_versions.py`](../tools/check_versions.py)
