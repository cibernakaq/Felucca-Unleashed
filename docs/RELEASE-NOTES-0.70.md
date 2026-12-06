# FrankenLucca Unleashed `v0.70` — Release Notes

**Release:** `v0.70` (`frankenlucca_unleashed-0.70.rfm1` + native `VST3` / `CLAP` / `LV2` DAW builds)  
**Target Mobile Host:** **FrankenLucca Studio `v0.7.0+`** (`org.frankenlucca.studio`, [`RemoteFM1Android v0.7.0`](https://github.com/cibernakaq/RemoteFM1Android/releases/tag/v0.7.0))  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v0.70`** expands the open-source workstation to **57 selectable synthesis engines (`58` total)**, **8 `VA PRO` WDF/TPT filter topologies**, **1,679 built-in browsable presets** (+ 611 external Surge XT factory presets), clean-room **`.sfz` multi-sampling**, bidirectional **`ED_CRV` `113–115`** workstation telemetry / `Compare A/B` / bulk `SMAT 40` protocol, and **clean-room native `VST3`, `CLAP`, and `LV2` DAW plugins**.

---

## What's New in `v0.70`

### 1. Engine `#57 SEEDS` — 4-Seed Waypoint Morph Synthesizer
- **Architecture ([`firmware/src/unleashed/lote19/eng_seeds.c`](../firmware/src/unleashed/lote19/eng_seeds.c)):** Clean-room, zero-heap 16-voice polyphonic synthesizer (`ENGI_SEEDS = 57u`) that scans 4 sub-oscillator "seeds" (`S0..S3`) across 4 topological waypoints (`A -> B -> C -> D`) via **`MORPH`** (`K1`).
- **4 Modulation Topologies (`TOPO`, `K2`):**
  - `ADD`: Harmonic partial additive blend.
  - `RM`: Ring-modulated seed pairs (`S0*S1`, `S2*S3`) with fundamental anchor.
  - `FM`: 4-seed phase/exponential FM cascade (`S3 -> S2 -> S1 -> S0`).
  - `HYBRD`: Coupled ring modulation + FM + phase-sync hybrid matrix.
- **Additional Voice Controls (`EDIT 1/2`):** **`SCATTR`** (`K3`, per-seed pitch/ratio scatter), **`DUST`** (`K4`, deterministic micro-impulse & noise sparkle resonator), **`TONE`** (`K5`, key-tracked ZDF state-variable filter), **`RES`** (`K6`, nonlinear-damped resonance), **`FEEDB`** (`K7`, DC-blocked cross-seed feedback), and **`WAVE`** (`K8`: `SINE`, `TRI`, `SSAW`, `HARM`).
- **Presets & Parity:** Ships with **24 diverse presets** (`PAD`, `LEAD`, `PLUCK`, `KEYS`, `FX`, `BASS`) + Universal **`INIT` (`57/57`)**, verified by [`tests/test_seeds_unit.c`](../tests/test_seeds_unit.c).

### 2. `#55 HYPER8` Per-Operator `DAHDSR`, Env Loop & Staircase Quantize
- **Per-Operator `DAHDSR` ([`ul_hyper8_state.h`](../firmware/src/unleashed/lote12/ul_hyper8_state.h), [`eng_hyper8.c`](../firmware/src/unleashed/lote12/eng_hyper8.c)):**
  - **`DELAY` (`0..127` → `0..2 s`):** Pre-attack silence gate before the operator attack ramps up (with clean note-off handling during delay).
  - **`HOLD` (`0..127` → `0..2 s`):** Peak-level hold plateau before decay begins.
  - **`ENV LOOP` (`OFF` / `STAGE` / `FULL`):** `STAGE` loops `D -> A`; `FULL` loops `A..D` (including `Delay` + `Hold`) continuously while the gate is held.
  - **`ENV QUANT` (`0..15`):** `0 = OFF` or `1..15` discrete amplitude staircase quantization steps.
- **UI & Parity:** Accessible inside `GR_H8_TMPL` Banks `3/4` (`H8 OP DAHDSR`) and `4/4` (`ALL 8 OPS DAHDSR`); legacy ADSR patches (`delay=0, hold=0, loop=0, quant=0`) remain bit-identical ([`tests/test_hyper8_dahdsr.c`](../tests/test_hyper8_dahdsr.c)).

### 3. `#56 VA PRO` Filter #8 — `ST-MRPH` Continuous 2p/4p TPT SVF
- **Continuous Multimode Morph ([`ul_vapro_wdf.h`](../firmware/src/unleashed/lote18/ul_vapro_wdf.h), [`eng_vapro.c`](../firmware/src/unleashed/lote18/eng_vapro.c)):** Adds **`#7 ST-MRPH`** (`VP_FLT_STATE_MRPH`, bringing `VP_FLT_N` to **`8`** filter models), a clean-room 2-pole / 4-pole trapezoidal (TPT) state-variable filter morphing continuously across **`LP -> BP -> HP -> NOTCH`** via `wdf_bias` & `ftype` ([`tests/test_vapro_unit.c`](../tests/test_vapro_unit.c)).

### 4. `#50 GRNSM` Clean-Room `.sfz` Multi-Sampling (`SFZ1`)
- **Clean-Room SFZ Parser & PCM Pool ([`ul_multisample.h`](../firmware/src/unleashed/lote06/ul_multisample.h), [`ul_multisample.c`](../firmware/src/unleashed/lote06/ul_multisample.c), [`eng_grnsm.c`](../firmware/src/unleashed/lote06/eng_grnsm.c)):**
  - Parses `<control> default_path=`, `<global>`, `<group>`, `<region>`, `sample=`, `lokey=`, `hikey=`, `pitch_keycenter=`, `lovel=`, `hivel=`, `loop_mode=` (`no_loop`, `loop_continuous`, `loop_sustain`, `one_shot`), `loop_start=`, `loop_end=`, `offset=`, `tune=` (cents), and `key=`.
  - Supports up to **32 key/velocity zones (`UL_SFZ_MAX_ZONES = 32`)** backed by a **`4 MiB` `.pool` PCM buffer** (`UL_SFZ_POOL_SAMPLES = 2,097,152` on host/RFM1/DAW/WASM; `64 KiB` safe fallback on embedded flash).
  - Loading any `.sfz` file from `/data/frankenlucca_unleashed/samples/` in **`SAVE > FILES > SAMP`** asynchronously streams WAV zones and selects **`SFZ1`** (`#12`, `GRN_SRC_N = 13`) in `#50 GRNSM` ([`tests/test_lote3_sfz_smat.c`](../tests/test_lote3_sfz_smat.c)).

### 5. Workstation Protocol Extensions (`ED_CRV ops 113–115`)
- **`op 113` — Bidirectional Active 8-Slot Telemetry ([`editor_crv.c`](../firmware/src/unleashed/caravel/editor_crv.c)):** Streams active track, engine, `ARP LATCH`, `Compare A/B` state, and the **8 active knob values + 6-char labels** (`ul_ws_telem_t`, 61-byte payload / 67-byte 7-bit SysEx framing) with arm/query/disarm modes and automatic dirty-hash push (`ed_crv_telem_poll()`).
- **`op 114` — `Compare A/B` Per-Track Snapshot & Glitch-Free Toggle:** Stores an independent `.pool`-backed `A` snapshot per track (`p[]`, `eng_req`, `preset`, `duell`, `h8`, `vapro`, `fm6`, `lfo2`, `crv_filt`) with save (`mode 1`), glitch-free swap (`mode 2` with `panic_req` on engine change), and discard (`mode 3`), verified by [`tests/test_lote1_telemetry_compare.c`](../tests/test_lote1_telemetry_compare.c).
- **`op 115` — `SMAT 40` Bulk Read/Write/Clear/Meta:** Exposes `READ_RANGE` (`sub 0`), `WRITE_SLOT` (`sub 1`), `CLEAR_TRK` (`sub 2`), and `META_INFO` (`sub 3`) across all 40 Super-Matrix slots (`UL_SMAT_SLOTS = 40`) in 7-bit SysEx framing ([`tests/test_lote3_sfz_smat.c`](../tests/test_lote3_sfz_smat.c)).

### 6. Cross-Platform Native DAW Plugins (`VST3` + `CLAP` + `LV2`, `daw/`)
- **Zero-SDK Clean-Room Plugin Targets ([`daw/README.md`](../daw/README.md), [`daw/CMakeLists.txt`](../daw/CMakeLists.txt)):**
  - **`FrankenLucca.vst3`** (`GPL-3.0-only` COM ABI)
  - **`FrankenLucca.clap`** (`MIT` ABI + `GPL-3.0-only` core)
  - **`frankenlucca.lv2`** (`ISC` ABI + `GPL-3.0-only` core)
- **Supported Systems:** **Windows 11 (`x86_64-win`)** and **Linux (`x86_64-linux` & `aarch64-linux` Raspberry Pi 5)**.
- **Capabilities ([`daw/include/fl_daw_core.h`](../daw/include/fl_daw_core.h)):**
  - Native 44.1 kHz C/C++ DSP engine (`fl_daw_core` + `mi_dsp`, zero Emscripten dependency) with automatic linear resampling for non-44.1 kHz DAW project rates (e.g., `48 kHz`, `96 kHz`).
  - Full MIDI Note On/Off, Polyphonic Aftertouch, Pitch Bend, 12 automatable host parameters (`MACRO0..MACRO7` / `CC 56..63`, `TRACK`, `ENGINE`, `MASTER`, `BPM`), full `ED_CRV` SysEx routing (`ops 112–115`), `.f11` project & `.u1p` preset serialization, and `240×180` / `480×360` RGB565 framebuffer rendering.
- **Build & Test:**
  ```sh
  cmake -S daw -B build/daw
  cmake --build build/daw
  ctest --test-dir build/daw --output-on-failure
  ```
  Validated dynamically via [`daw/tests/test_daw_plugins.c`](../daw/tests/test_daw_plugins.c).

---

## Core Capability Summary (`v0.70`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **57 selectable** (`58` total incl. retired `#1 DIGITAL`) + `ENG B` Dual-Engine |
| **Built-In Presets** | **1,679** browsable presets + **57/57 Universal `INIT`** (+ **611** Surge XT `.u1p` in `data_pack/`) |
| **VA PRO Filter Models** | **8** (`WDF-LAD`, `DIODE`, `K35-SK`, `OB-OTA`, `WDF-LP12`, `COMB`, `FORMNT`, `ST-MRPH`) |
| **Twin Filter / Insert FX** | **19** Twin Filter modes (`8P-48`, `VOWEL`, `V.LPG`, etc.) / **46** Insert FX across `INSERT 1..3` |
| **Sequencer & Arp** | **512** steps (`Skiff` + `13` `Tessera` generators), **26** ARP modes, **1,024** motion events |
| **Modulation** | **40-slot Super-Matrix (`SMAT 40`)**, `H8` per-op `DAHDSR`, `KOMPLEX`, `Tides2`, `MSEG`, `64-Step LFO`, `WAYPNTS`, `TAPE MOT` |
| **UI & Control** | Native **`480×360`** `fb1`, **`touch1`**, **`ED_CRV 112–115`**, **`VST3` / `CLAP` / `LV2`** |
