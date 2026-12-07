# Tutorial 04 — Effects Chain (`FX`): Triple Inserts 1→2→3, Dual-BBD, Reverbs & Master Limiter

Prev: [03 — Sound Sculpting](03_sound_sculpting_filters_mod.md) | [Manual Hub](../MANUAL.md) | Next: [05 — Hybrid Sequencer & Arp](05_hybrid_sequencer_arp_live.md)

Pressing **`FX`** steps strictly down the physical audio signal path across native **`480×360`** widescreen views, opening directly onto vertical 24-segment LED faders and a live **`FX SIGNAL CHAIN`** diagram:

```text
FX (Sends) ─▶ INSERT 1 ─▶ INSRT 1M ─▶ INSERT 2 ─▶ INSRT 2M ─▶ INSERT 3 ─▶ INSRT 3M ─▶ VOCODER ─▶ SLICER ─▶ CHORUS ─▶ MI FX ─▶ DLY 1..3 ─▶ REVERB ─▶ AFTER ─▶ MASTER 1..2 ─▶ FFT SPEC
```

![FX Vertical LED Faders & Signal Chain](../images/fw_fx.png)

---

## 1. `FX > FX` LED Faders & `HOLD = FX` Live Performance (`op 117`)

- **Left Pane (`DIST`, `CHOR`, `DLY`, `REV`):** Four 24-segment backlit LED faders with calibrated `0/25/50/75/100%` ticks, glowing thumb caps, and direct vertical `touch1` dragging.
- **Right Pane (`FX SIGNAL CHAIN`):** Live block diagram showing active insert names, stage count (`STAGES: n/8`), `DUCK GAIN %`, Punch-In FX (`PFX`), and limiter status (`LIM`).
- **`HOLD = FX` (`480×360` Performance Layer):** Hold (or double-tap) **`FX`** to open 16 touchable `4×4` **Punch-In FX** pads (`F3 REPEAT 1/8`, `G3 1/16`, `A3 1/32`, `B3 REVERSE`, `C4 LPF`, `D4 HPF`, `E4 TAPE STOP`, `F4 FREEZE`, `G4 OCT UP`, `A4 OCT DN`, `B4 FLANGER`, `C5 PHASER`, `D5 REV THROW`, `E5 ECHO THROW`, `F5 VIBRATO`, `G5 PITCH DIVE`) with **`HOLD`/`LATCH`**, `T1..T4` `MUTE`/`SOLO`, and **`ALL FX OFF`**. Mirrors Studio's **`4×4 RGB Pads`** (`op 117`).

![HOLD=FX 4x4 Punch-In FX & Track Sends](../images/fw_hold_fx.png)

---

## 2. Triple Serial Insert Rack (`INSERT 1 → 2 → 3`, `46` Algorithms)

Each track runs **3 serial insert processors**, each with independent Wet/Dry `MIX` (`INSRT 1M` adds a bipolar DJ `FILT`):
- **Saturation, Tape & Exciter:** `SOFT`, `HARD`, `FOLD`, `FUZZ`, `SFLD`, `RECT`, `HARM`, `TDRV` (Tessera wavefolder), `DSTR` (bitcrush + fold), `VINYL`, **`#42 TAPE+`** (magnetic hysteresis + flutter), and **`#44 EXCIT`** (split-band air exciter).
- **Dynamics, EQ & Spatial:** `COMP`, `LOCMP`, **`#45 SCMP`** (sidechain pump/duck driven by `CLK`, `TRK 1..4`, or `SUM`), `EQ3`, **`OTT`** (3-band multiband comp), **`MAXM`** (brickwall maximizer), `TWID`, `WIDE`, `APAN`, and **`#46 ORBIT360`** (psychoacoustic binaural ITD/ILD 3D panner).
- **Modulation, Spectral & Filters:** **`JUNO` (Dual-BBD `I`, `II`, `I+II`)**, `PHAS8`, **`#43 ROTRY`** (dual-rotor Leslie), `PHAS6`, `FLANG`, `CHOR`, `FLUX`, **`#28 WARPS`** (6×-OS cross-mod/vocoder), **`#29 FREQS`** (quadrature Bode frequency shifter), `FRMT`, `COMB`, `SCRM`, `PITCH`, `PIT2`, `DELAY`.

---

## 3. `#26 JUNO` Dual-BBD Stereo Chorus Path (`I / II / I+II`)

For classic 1980s analog ensemble width, **FrankenLucca Unleashed** implements the **Dual-BBD (`MN3009` style) stereo chorus path** both inside **`#26 JUNO`** (switchable in `Sound Lab > JN-80` as **`OFF` | `I` | `II` | `I+II`**) and across the rack/send chorus stages (`FX > CHORUS`):
- **Mode `I`:** Slow, wide stereo shimmer tailored for warm electric pianos, basses, and poly brass.
- **Mode `II`:** Faster, deeper chorus for animated synth leads and arpeggios.
- **Mode `I+II`:** Combines both BBD delay lines in counter-phase stereo modulation for rich, enveloping pads without smearing transient punch.

---

## 4. `RE-201` Space Echo (`DLY 1..3`) & `17` Stereo Send Reverbs (`REVERB` + `MI FX`)

- **`DLY` / `DLY 2`:** Tempo-synced or `35..780 ms` stereo delay (`DLY`) plus ping-pong (`PING`), analog flutter (`ANLG`), `A+PP`, grain `PITCH (-12..+12 st)`, `SPRAY`, and `WIDE` (`DLY 2`).
- **`DLY 3` (`RE-201` Space Echo + `EV`):** Physical 3-head spacing ratios (**`1.00 : 1.94 : 2.91`**), **12 head/spring modes** (`H1..ALL`), normalized weights (`1.00 / 0.88 / 0.76`), asymmetric tape hysteresis saturation, and dual-rate flutter.
- **`17` Reverbs + `MI FX`:** `ROOM`, `SPRING`, `HALL`, `PLATE`, `FDN8`, `VTINY`, `SHIMR`, `RESO`, `CLOUD`, **4 `MI Clouds`** modes (`CLD:GR`, `CLD:ST`, `CLD:LP`, `CLD:SP` Spectral Madness), and **4 `MI Beads`** media models (`BDS:DT`, `BDS:CT`, `BDS:VN`, `BDS:DG`), with **`LOCUT`** (`K4`) and live **`FX > MI FX`** (`PITCH`, `DENS`, `POS`, `FREZ`).

---

## 5. 20-Band Float32 Vocoder (`WAV`/`MP3`/`FLAC`/`OGG` + Live Mic), Slicer & Limiter

![20-Band Float32 Vocoder & Modulator Deck](../images/fx_vocod_480.png)

- **20-Band Float32 Vocoder (`FX > VOCODER` & Sidechain):** Modulate *any* synth/sampler carrier track (`MUTE` removes raw carrier for 100% pure robotic speech) using three flexible modulator paths:
  1. **Internal Synth Tracks (`TRK 1..4`):** Cross-vocode one synth part by another cleanly with float32 `w3_vocoder_f32` filtering and live 20-band `MOD vs CARRIER` spectral telemetry.
  2. **Audio File Deck (`FILE` / `VOC_FILE` + `AUD FILE`):** Load **`WAV`**, **`MP3`**, **`FLAC`**, or **`OGG`** recordings directly from Android SAF (`AUD FILE` rail button), Web `/demo/` drag-and-drop, or `/data/vocoder/` with automatic 44.1 kHz stereo-to-mono decoding, **`LOOP`** playback, and **`G-`/`G+`** trim.
  3. **Live Mic / DAW Sidechain (`EXT` / `VOC MIC`):** Switch on **`VOC MIC`** (`ain1` stereo audio input on Android/Web `/demo/`) or route external vocal/drum stems directly into the optional stereo **Sidechain Input** bus of the **`VST3` / `CLAP` / `LV2`** DAW plugins.
- **Slicer (`FX > SLICER`):** 16-step `GATE` / `STUT` rhythmic slicer across 17 patterns including touch-drawable **`USER #17`**.
- **`MASTER` / `MASTER 2` / `AFTER` / `FFT SPEC`:** Shape mix glue with `COMP` (`GLUE`..`MAX`), `WARM`, `BMONO`, kick/beat `DUCK`, 10–60 s `AFTER` FDN, and `128`-pt `FFT SPEC`.
- **Peak-Hold `-2 dBFS` Master Limiter:** The final output stage applies **peak-hold envelope limiting with progressive C1 soft saturation starting at `-2 dBFS`**, catching hot transients across dense 4-track layers cleanly with zero digital clipping. Double-tap **`PLAY`** anytime for **`STOP ALL`** (25 ms tail flush).

> **Try this right now (Mix-Ready Insert Stack):** Chain **`TAPE+`** (`INS 1`) → **`JUNO` (`I+II`)** or **`ORBIT360`** (`INS 2`) → **`OTT`** (`INS 3`), send to `DLY 3` (`H123`), and let the **`-2 dBFS` Peak-Hold Master Limiter** keep your peaks controlled.

---

Prev: [03 — Sound Sculpting](03_sound_sculpting_filters_mod.md) | [Manual Hub](../MANUAL.md) | Next: [05 — Hybrid Sequencer & Arp](05_hybrid_sequencer_arp_live.md)
