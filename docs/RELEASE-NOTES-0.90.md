# FrankenLucca Unleashed `v0.90` — Release Notes

**Release:** `v0.90` (`frankenlucca_unleashed-0.90.rfm1`, Hybrid Native ARM64 Multi-Core `NATIVE 2C` `libfm1core_frankenlucca.so`, native `VST3` / `CLAP` / `LV2` DAW builds, and `felucca_unleashed-surge_data_pack.zip`)  
**Target Mobile Host:** **FrankenLucca Studio `v0.9.0+`** (`org.frankenlucca.studio`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v0.90`** expands the open-source workstation to **62 selectable synthesis engines (`63` total including retired `#1 DIGITAL`)** across 6 balanced families (`15 + 7 + 15 + 10 + 12 + 3 = 62`) and **1,772 built-in browsable presets** (+ **611** external Surge XT `.u1p` presets and **177** `.wt` wavetables). Major additions include the **`#62 FAUNA`** bioacoustic physical-modeling synthesizer, the **`480×360` visual `#61 VITALIS` `Wave Lines` / `Harmonic Editor` / `Audio → WT` suite** with audio-rate **`FM_OSC` / `RM_OSC`** warps, **`#26 JUNO`** Dual-BBD stereo chorus & VCA/VCF/LFO upgrades, **`23 ms` soft voice steal + per-voice DC clamp**, **`VOICE ALLOC` (`STEAL`/`ACTIVE`)**, **`VOICE SPREAD`**, **`PERLIN` LFO**, a **`peak-hold -2 dBFS` C1 soft-saturation limiter**, **`Bank Select + Program Change (30 ms debounce)`**, **`14-bit NRPN`**, **`TAKEOVER` (`JOIN`/`JUMP`)**, **`MANUAL`** & **`Quick Recall 1–4`**, **`GLOBAL > AUTOSAVE`**, **`SOFT SLATE`** + **`MENU > DISPLAY > TONE`**, and unified **`ED_CRV op 118`** powering **FrankenLucca Studio `v0.9.0+` `Sound Lab`** and **`NATIVE 2C`**.

---

## What's New in `v0.90`

### 1. New Synthesis Engine `#62 FAUNA` (`eng_fauna.c` — 16 Voices, 16 Presets + `INIT`)
- **Clean-Room Bioacoustic Physical Modeling:** Inspired by Mindlin & Laje avian syrinx dynamical ODEs (`birdsongs`, Hopf / Bogdanov-Takens), Faust `physmodels.lib` vocal tract & acoustic horn models, and Andy Farnell procedural bioacoustics (zero commercial samples, zero copied code).
- **8 Expressive Species Models (`FNA_SP_*`):** `SONGBIRD`, `CICADA`, `CRICKET`, `TREEFROG`, `BULLFROG`, `WOLF HWL`, `GROWL`, and `CETACEAN`.
- **Dual Play Modes (`TUNED` / `BIO-CALL`):** Play chromatically across the keyboard (`TUNED`) or trigger organic natural phrase contours (`BIO-CALL`) shaped by a `48`-sample tracheal waveguide (`FAUNA_TRACHEA_MAX`), dual vocal-tract ZDF formant resonators (`F1`, `F2`), aspiration turbulence, and `16` curated showcase presets (`+ INIT`).

### 2. `#61 VITALIS` `480×360` Visual Editor (`ul_vitalis_ui.c`) & Audio-Rate `FM_OSC` / `RM_OSC` (`eng_vitalis.c`)
- **Interactive `EDIT > VITALIS` (`480×360`):**
  - **Left Top:** Live `32`-bin post-morph harmonic spectrum monitor.
  - **Left Bottom (`Wave Lines`):** Draggable `256`-point waveform canvas for painting custom single-cycle curves directly into `USR1..USR4`.
  - **Right Top (`Harmonic Editor`):** Draggable `32`/`64`-bar (`32B` / `64B`) harmonic partial editor with real-time 256-pt IFFT resynthesis.
  - **Right Bottom:** Bank selector (`BLT` / `USR1..USR4`), frame stepper (`F1..F8`), `32B`/`64B` toggle, and **`AUD->WT`** sample-to-wavetable import.
- **Audio-Rate Oscillator Warps (`N_VTL_WARP`):** Adds **`FM_OSC`** and **`RM_OSC`** alongside `SYNC`, `FM_SLF`, `BEND`, `SQUEEZ`, `PWM`, and `QUANT`, plus `Blend`, `Pitch Splice`, and `Vocode` **`Audio → WT`** modes (`ul_vitalis_import_pcm_wt`).

### 3. `#26 JUNO`, Voice Engine (`voice.c`), Output Limiter (`fx.c`) & MIDI/Stage Workflow (`midi_control.c`, `params.c`, `menu_items.c`)
- **`#26 JUNO` Upgrades (`eng_juno.c`, `fx.c`):**
  - Adds **VCA Mode (`ENV` / `GATE`)**, **VCF Envelope Polarity (`+` / `INV`)**, and per-voice **`LFO Delay`** ramp (`0..127`).
  - Integrates a **Dual-BBD Stereo Chorus (`OFF`, `I`, `II`, `I+II`)** feeding mid/side stereo into `fx.c` (`juno_side[]` + `ul_side_mix_lr`).
  - Adds calibrated **exact Hz self-oscillation** seeding and `100%` keytrack calibration.
- **Voice Allocation & Modulation (`voice.c`, `params.c`, `menu_items.c`):**
  - **`23 ms` (`1024`-sample) soft voice steal** crossfade (`voice_steal_fade`) paired with per-voice DC clamping for click-free polyphonic voice reuse.
  - **`VOICE ALLOC` (`STEAL` / `ACTIVE`):** Switchable in `MENU > CONTROL` (and via `ED_CRV op 118`).
  - **`VOICE SPREAD` (`0..100%`):** Per-voice stereo panorama spread (`P_SPRD`) controlled from `Sound Lab` / `VOICE PRO`.
  - **`PERLIN` LFO Waveform:** Adds continuous smoothstep gradient noise (`lfo_perlin_wave`) to track LFOs.
- **Peak-Hold `-2 dBFS` Output Limiter (`fx.c`):**
  - Peak-hold envelope limiter (`UL_LIM_HOLD = 256` samples / ~5.8 ms hold) feeding a C1-continuous soft saturation curve (`ul_soft_sat_2db`) starting at **`-2 dBFS`** (`UL_LIM_T = 26028`) — 100% transparent below `-2 dBFS` with zero hard clipping on hot multi-track chords.
- **MIDI & Stage Snapshot Workflow (`midi_control.c`, `params.c`, `menu_items.c`):**
  - **`Bank Select + Program Change (30 ms Debounce)`:** Handles `CC 0` (Bank MSB) / `CC 32` (Bank LSB) + `0xC0` Program Change with a `30 ms` debounce timer (`MIDI_PC_DEBOUNCE_MS`).
  - **`14-bit NRPN`:** Full bidirectional `14-bit NRPN` (`CC 99/98/6/38`) cleanly decoupled from `RPN`.
  - **`TAKEOVER` (`JUMP` / `JOIN`):** Switchable pot/fader catch mode in `MENU > CONTROL` with live directional catch guidance.
  - **`MANUAL` & `Quick Recall 1–4`:** Snap the active track to your live physical/UI knob deck (`param_manual_snapshot`) and store/recall 4 instant performance snapshots.
  - **`GLOBAL > AUTOSAVE` (`MENU > SYSTEM > AUTOSAVE`):** Dedicated toggle for automatic project state persistence.

### 4. Visual Comfort: `SOFT SLATE` & `MENU > DISPLAY > TONE` (`gfx.c`, `ui_palettes.h`)
- **`SOFT SLATE` Palette (`UI_SLATE_INDEX = 17`):** Low-glare slate blue/neutral palette tuned for dark studios and long sessions.
- **`MENU > DISPLAY > TONE` (`FULL` / `SOFT` / `NIGHT`):** Real-time RGB565 luma/saturation scaler (`gfx_tone_rgb565`: `FULL` identity, `SOFT` ~84% default, `NIGHT` ~70%) preserving neutral gray and monochrome invariants.

### 5. Workstation Protocol `ED_CRV op 118`, Android `Sound Lab`, `NATIVE 2C` & DAW Updates
- **`ED_CRV op 118` (`0x76` in `editor_crv.c`):**
  - `subop 0`: Full `v0.90` telemetry (`28` payload bytes including `VOICE ALLOC`, `TAKEOVER`, `VOICE SPREAD`, `TONE`, `JUNO` state, `PARAM 8` modulation deltas, `JOIN` catch directions, and `VITALIS` bank/mod state).
  - `subop 1`: Trigger `MANUAL` live-knob snapshot.
  - `subop 2`: `Quick Recall 1–4` save / load / query mask.
  - `subop 3`: Live config setter (`keys 0..10` for `VOICE ALLOC`, `TAKEOVER`, `VOICE SPREAD`, `TONE`, `JUNO` VCA/VCF/Chorus/LFO Delay, and `VITALIS` user bank / `FM_OSC` / `RM_OSC`).
  - `subop 4`: `VITALIS Wave Lines` 14-bit `16`-sample chunk upload (`256` samples/frame across `USR1..USR4` × `F1..F8`).
  - `subop 5`: `VITALIS Harmonic Bars` `16`-bar chunk upload (`64` harmonics/frame).
  - `subop 6`: `VITALIS Audio → WT` conversion from loaded user samples or streamed 14-bit PCM chunks (`Blend`, `Pitch Splice`, `Vocode`).
- **FrankenLucca Studio `v0.9.0+` (`RemoteFM1Android`):** Pairs `op 118` with the new **`Sound Lab`** drawer, **`VITALIS` Wavetable Studio**, and **`NATIVE 2C`** Hybrid ARM64 Multi-Core DSP (`libfm1core_frankenlucca.so`).
- **DAW Plugins (`daw/`):** Routes `ED_CRV 112–118` and matches the `v0.90` core (`62` selectable engines / `1,772` built-in presets).

---

## Core Capability Summary (`v0.90`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** (`23 ms` soft steal, DC clamp, `STEAL`/`ACTIVE`, `VOICE SPREAD`) / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `R-RBN`, `RND-R`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **62 selectable** (`63` total incl. retired `#1 DIGITAL`) across `15 + 7 + 15 + 10 + 12 + 3` + `ENG B` Dual-Engine |
| **Built-In Presets** | **1,772** browsable presets + **62/62 Universal `INIT`** (+ **611** Surge XT `.u1p` & **177** `.wt` in `data_pack/`) |
| **VA PRO Filter Models** | **8** (`WDF-LAD`, `DIODE`, `K35-SK`, `OB-OTA`, `WDF-LP12`, `COMB`, `FORMNT`, `ST-MRPH`) |
| **Twin Filter / Insert FX** | **19** Twin Filter modes (`8P-48`, `VOWEL`, `V.LPG`, etc.) / **46** Insert FX across `INSERT 1..3` |
| **Reverbs / Delay / Limiter** | **17** stereo Reverbs + `RE-201` Multi-Head Space Echo + **Peak-hold `-2 dBFS` C1 soft-saturation limiter** |
| **Sequencer & Arp** | **512** steps (`Skiff` + `13` `Tessera` generators), **26** ARP modes, **1,024** motion events |
| **Modulation** | **40-slot Super-Matrix (`SMAT 40`)**, `PERLIN` LFO, `H8` per-op `DAHDSR`, `KOMPLEX`, `Tides2`, `MSEG`, `64-Step LFO`, `WAYPNTS`, `TAPE MOT` |
| **Runtime, UI & Control** | **`NATIVE 2C` Hybrid ARM64 + `.rfm1`**, **`480×360`** (`SOFT SLATE` + `TONE`), **`Sound Lab`**, **`ED_CRV 112–118`**, **`14-bit NRPN`**, **`Bank Select + PC 30ms`**, **`VST3` / `CLAP` / `LV2`** |

---

## Verification Suites

- **Firmware `v0.90` Host Integration Suite:** [`tests/test_v090_fauna_op118.c`](../tests/test_v090_fauna_op118.c) covers `#62 FAUNA` engine wiring + 16 preset audio audits, `#26 JUNO` Dual-BBD stereo side routing, `480×360` `EDIT > VITALIS` UI rendering/touch (`Wave Lines`, `Harmonic Editor`, `AUD->WT`), and all `ED_CRV op 118` `subops 0..6`.
- **Companion Host & DAW Suites:** [`tests/test_vitalis_unit.c`](../tests/test_vitalis_unit.c), [`tests/test_lote5_cfw_engines.c`](../tests/test_lote5_cfw_engines.c), [`tests/test_lote1_v080_route_reset.c`](../tests/test_lote1_v080_route_reset.c), [`tests/test_lote2_fx_ui_480.c`](../tests/test_lote2_fx_ui_480.c), [`daw/tests/`](../daw/tests/), and [`tools/check_versions.py`](../tools/check_versions.py).
