# FrankenLucca Unleashed `v0.80` — Release Notes

**Release:** `v0.80` (`frankenlucca_unleashed-0.80.rfm1`, Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`, and native `VST3` / `CLAP` / `LV2` DAW builds)  
**Target Mobile Host:** **FrankenLucca Studio `v0.8.0+`** (`org.frankenlucca.studio`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v0.80`** expands the open-source workstation to **61 selectable synthesis engines (`62` total)** across 6 balanced families (`15 + 7 + 15 + 9 + 12 + 3`), **1,807 built-in browsable presets** (+ **611** external Surge XT `.u1p` presets and **177** `.wt` wavetables), **Hybrid Native ARM64 Multi-Core (`libfm1core_frankenlucca.so`) + `.rfm1`** execution on Android, **`480×360` `FX > FX` vertical 24-segment LED faders + `FX SIGNAL CHAIN` block diagram**, **`480×360` `HOLD = FX` dual-pane Punch-In FX pads**, **`ROUTE_FOLW`** default MIDI tracking, **1-tap Preset Reset (`[ENV] + [HOME]` / `ED_CRV op 116`)**, **`op 117` `4×4` FX Pad sync**, **OrganVave B3** upgrades on `#7 WHEEL`, **Guru-600 1.5** upgrades on `#48 P600`, and **Space Echo `RE-201`** multi-head delay curves on `FX > DLY 3`.

---

## What's New in `v0.80`

### 1. Four New Clean-Room Synthesis Engines (`#58`–`#61`)

- **`#58 FRODHES` (`eng_frodhes.c` — 16 Voices, 24 Presets):**
  - Clean-room physical-modeling Electric Piano & Tuned Mallet synthesizer (`MK1 TINE`, `DYNO`, `WURLI`, `VIBES`, `MARIMBA`) inspired by `leonardoMirabal/frodhes`.
  - Features a velocity-dependent Hertzian felt/brass hammer exciter, asymmetric 4-mode complex-phasor modal resonator, magnetic/electrostatic pickup nonlinearity + bark, key-tracked ZDF tone filter, and stereo suitcase tremolo/autopan (`tests/test_lote5_cfw_engines.c`).
- **`#59 BS-MONO` (`eng_bs2.c` — 8 Voices, 24 Presets):**
  - Clean-room Mono/Paraphonic Bass & Acid synthesizer inspired by `imijes/bass-something-2` and `Guizmoh/K-WASUB`.
  - Pairs dual PolyBLEP/PolyBLAMP DCOs (`Tri/Saw/Pulse/PWM`, detune, intervals, hard sync) with a dedicated **`K-WASUB`** sub-oscillator (`OFF`, `-1`/`-2` oct `SIN`/`TRI`/`PLS`/`SAW`), audio-rate Filter FM (`DCO2 -> Ladder`), switchable **12/24 dB OTA & Diode ladder filters** + analog overdrive, tempo-synced `LFO GRD` wobble (`1/1..1/32`, triplet/dotted), and **`kwasub_voice_guard()`** anti-stuck-note protection on mid-note voice-mode/transpose switches (`tests/test_lote1_v080_route_reset.c`, `tests/test_lote5_cfw_engines.c`).
- **`#60 GRIMM` (`eng_grimm.c` — 12 Voices, 24 Presets):**
  - Clean-room Dark Ambient, Dungeon Synth & Deathdream engine (`ABYSS`, `CRYPT`, `DREAM`, `CHOIR`) inspired by `GRiMMBIENT/grimm`.
  - Combines twin detuned dark oscillators + sub-octave shadow + thermal drift, a **3-band spectral ghost-choir formant bank** (`OO -> OH -> AH -> AE -> EE`), tape hiss & vinyl dust generator, slow wow/flutter tape saturator, and a **4-line cavernous Hadamard FDN stereo tail** (`tests/test_lote5_cfw_engines.c`).
- **`#61 VITALIS` (`eng_vitalis.c` — 16 Voices, 24 Presets + `EDIT > VITALIS`):**
  - Clean-room Spectral Warping Wavetable Synthesizer inspired by Matt Tytel's Vital (zero code copied; all DSP, IFFT, tables, and warps written from first principles).
  - Features **8 harmonic wavetable banks × 8 frames × 64 harmonics**, real-time **256-point Real IFFT**, **8 Spectral Morphs** (`NONE`, `VOCODE`, `FORMNT`, `HARM`, `INHARM`, `SMEAR`, `PHASE`, `SHEPRD`), **7 Time-Domain Wave Warps** (`NONE`, `SYNC`, `FM_SLF`, `BEND`, `SQUEEZ`, `PWM`, `QUANT`), `1..8` unison with spectral spread, key-tracked ZDF SVF, and dedicated **`EDIT > VITALIS` (`GR_VITALIS`)** live 32-bin harmonic spectrum + 64-pt warped waveform canvas (`tests/test_vitalis_unit.c`).

### 2. Classic Engine & Effects Upgrades (`OrganVave B3`, `Guru-600 1.5`, `RE-201`)

- **`#7 WHEEL` — OrganVave B3 (`ul_wheel_b3.c`, `ul_guru_b3_ext.h`):** Adds **32 authentic 9-drawbar B3 registrations**, `3 dB`-per-step Q15 drawbar gain scaling, staggered multi-contact key-click transient, **9-stage Scanner Chorus/Vibrato (`V1..V3`, `C1..C3`)**, and **dual-rotor Leslie Horn/Drum crossover + stereo Doppler/AM simulation**.
- **`#48 P600` — Guru-600 1.5 (`eng_p600.c`, `ul_guru_b3_ext.h`):** Adds secondary **`PM D2`** Poly-Mod destinations (`OFF`, `RES`, `OSC B`, `NOISE`, `RES+B`, `ALL`) and a **`12 dB / 24 dB`** zero-delay ladder slope switch (`SLOPE` on `EXTRAS 2`).
- **`FX > DLY 3` — Space Echo `RE-201` Multi-Head Tape Curve (`dly_qg.c`, `fx.c`, `ul_guru_b3_ext.h`):** Adds physical 3-head tap ratios (`1.00 : 1.94 : 2.91`), 12 head/spring mode combinations (`H1..ALL`), normalized tap weights, asymmetric tape hysteresis saturation, and dual-rate flutter.

### 3. `480×360` `FX > FX` Vertical LED Faders, `HOLD = FX` & Signal-Flow Polish

- **`FX > FX` (`GR_FX`, `ui_graph.c`):** Upgrades the `480×360` FX overview to **4 tall 24-segment vertical backlit LED faders** (`DIST`, `CHOR`, `DLY`, `REV`) with calibrated ticks and `touch1` drag on the left pane, paired with a live **`FX SIGNAL CHAIN`** block diagram (`OSC -> INS1 -> INS2 -> INS3 -> SL/VC -> CHOR -> DLY -> REV -> AFTER -> MST`, `STAGES: n/8`, `DUCK GAIN`, `PFX`, `LIM`) on the right pane (`tests/test_lote2_fx_ui_480.c`).
- **`HOLD = FX` (`layer_fx_wide`, `ui_layer.c`) & `ED_CRV op 117`:** Full `480×360` dual-pane Punch-In FX performance layer (`4×4` touchable pads + `HOLD`/`LATCH` on the left; `T1..T4` `MUTE`/`SOLO`, live send bars, `ALL FX OFF`, and intensity bar on the right), synchronized with FrankenLucca Studio's **`4×4 RGB Pads`** via **`ED_CRV op 117`**.
- **Signal-Flow `PAGES[]` Tightening & Zero `"INIT"` Boot Rule:** Ensures strict left-to-right signal-flow ordering across `EDIT` / `ENV` / `LFO` / `FX`, enforces `first_showcase_preset()` so clean boot and engine switches never land on `"INIT"` (`CAT_INIT` / `PRESET_INIT_SLOT` reserved for explicit recall).

### 4. `ROUTE_FOLW`, 1-Tap Preset Reset (`[ENV] + [HOME]` / `op 116`) & Studio Host Integration

- **`ROUTE_FOLW` Default MIDI Routing (`seq.c`, `params.c`):** MIDI Channel 1 follows whichever active track (`T1..T4` / `song.sel`) or `PARTS` layer/split is selected, while Channels 2–4 address `T2..T4` individually (`tests/test_lote1_v080_route_reset.c`).
- **1-Tap Preset Reset (`ul_reset_apply`, `ui.c`, `editor_crv.c`):** Hardware **`[ENV] + [HOME]`** resets the current page (`mode 0`), while host **`RST`** / SysEx **`ED_CRV op 116`** supports active page (`mode 0`), active family (`mode 1`), full track reset (`mode 2`), and readiness probe (`mode 3`), all wrapped in `UNDO_SOUND`.
- **Hybrid Native ARM64 Multi-Core & Workstation Host (`FrankenLucca Studio v0.8.0+`):** Adds Hybrid Native ARM64 Multi-Core (`libfm1core_frankenlucca.so`) alongside `.rfm1`, `WS | CTRL` faceplate modes, `KEYS | 2ROW | PADS | SKIFF` playing surfaces, `4×4 RGB Pads`, 8 plug-and-play MIDI controller profiles (incl. **Arturia MiniLab 37** and **Novation Launchkey MK4**), and built-in **Tablet Stress Benchmark**.

---

## Core Capability Summary (`v0.80`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `R-RBN`, `RND-R`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **61 selectable** (`62` total incl. retired `#1 DIGITAL`) + `ENG B` Dual-Engine |
| **Built-In Presets** | **1,807** browsable presets + **61/61 Universal `INIT`** (+ **611** Surge XT `.u1p` in `data_pack/`) |
| **VA PRO Filter Models** | **8** (`WDF-LAD`, `DIODE`, `K35-SK`, `OB-OTA`, `WDF-LP12`, `COMB`, `FORMNT`, `ST-MRPH`) |
| **Twin Filter / Insert FX** | **19** Twin Filter modes (`8P-48`, `VOWEL`, `V.LPG`, etc.) / **46** Insert FX across `INSERT 1..3` |
| **Reverbs / Delay** | **17** stereo Reverbs (`SHIMR`, `RESO`, `CLOUD`, `Clouds`, `Beads`) + `RE-201` Multi-Head Space Echo |
| **Sequencer & Arp** | **512** steps (`Skiff` + `13` `Tessera` generators), **26** ARP modes, **1,024** motion events |
| **Modulation** | **40-slot Super-Matrix (`SMAT 40`)**, `H8` per-op `DAHDSR`, `KOMPLEX`, `Tides2`, `MSEG`, `64-Step LFO`, `WAYPNTS`, `TAPE MOT` |
| **Runtime, UI & Control** | **Hybrid Native ARM64 + `.rfm1`**, **`480×360`** `fb1` + `touch1`, **`ED_CRV 112–117`**, **`ROUTE_FOLW`**, **`VST3` / `CLAP` / `LV2`** |
