# Tutorial 04 — Effects Chain (`FX`): Triple Inserts 1→2→3, Reverbs, `RE-201` Echo & Master Bus

Pressing **`FX`** in **FrankenLucca Unleashed** steps strictly down the physical audio path across native **`480×360`** widescreen views, opening directly onto vertical 24-segment LED faders and a live **`FX SIGNAL CHAIN`** block diagram:

```text
FX (Sends) ─▶ INSERT 1 ─▶ INSRT 1M ─▶ INSERT 2 ─▶ INSRT 2M ─▶ INSERT 3 ─▶ INSRT 3M ─▶ VOCODER ─▶ SLICER ─▶ CHORUS ─▶ MI FX ─▶ DLY ─▶ DLY 2 ─▶ DLY 3 ─▶ REVERB ─▶ AFTER ─▶ MASTER ─▶ MASTER 2 ─▶ FFT SPEC
```

![FX Vertical LED Faders & Signal Chain](../images/fw_fx.png)

---

## 1. `FX > FX` Vertical LED Faders & `FX SIGNAL CHAIN` Diagram

On **`480×360`**, the `FX` overview page (`FX 1/19`) pairs tactile metering with clear signal-flow telemetry:
- **Left Pane (`DIST`, `CHOR`, `DLY`, `REV`):** 4 tall 24-segment vertical backlit LED faders with calibrated `0/25/50/75/100%` ticks, glowing thumb caps, and direct `touch1` vertical dragging.
- **Right Pane (`FX SIGNAL CHAIN`):** Live block diagram (`OSC ─▶ INS1 ─▶ INS2 ─▶ INS3 ─▶ SL/VC ─▶ CHOR ─▶ DLY ─▶ REV ─▶ AFTER ─▶ MST`) showing active insert names, stage count (`STAGES: n/8`), `DUCK GAIN %`, Punch-In FX state (`PFX`), and limiter status (`LIM`).

---

## 2. `HOLD = FX` (`480×360` Punch-In FX & `TRACKS & SENDS`)

![HOLD=FX 4x4 Punch-In FX & Track Sends](../images/fw_hold_fx.png)

Hold **`FX`** (or double-tap **`FX`** to lock) to open the full `480×360` live performance layer:
- **Left Pane (`PUNCH-IN FX`):** 16 touchable `4×4` pads (`F3 REPEAT 1/8`, `G3 REPEAT 1/16`, `A3 REPEAT 1/32`, `B3 REVERSE`, `C4 LPF`, `D4 HPF`, `E4 TAPE STOP`, `F4 FREEZE`, `G4 OCT UP`, `A4 OCT DN`, `B4 FLANGER`, `C5 PHASER`, `D5 REV THROW`, `E5 ECHO THROW`, `F5 VIBRATO`, `G5 PITCH DIVE`) plus **`HOLD` / `LATCH`** toggle. Also controllable from FrankenLucca Studio's **`4×4 RGB Pads`** via `ED_CRV op 117`.
- **Right Pane (`TRACKS & SENDS`):** `T1..T4` strips with instant **`MUTE`** / **`SOLO`**, engine tag, live `D`/`C`/`E`/`R` send bars, **`ALL FX OFF`** panic button, and active effect intensity bar.

---

## 3. Triple Serial Insert Rack (`INSERT 1 → INSERT 2 → INSERT 3`)

Each track routes through **3 serial insert processors**, each with independent Wet/Dry `MIX` (`INSRT 1M` with bipolar DJ `FILT`, `INSRT 2M`, and `INSRT 3M`) and **46 studio/creative algorithms** (including **`#46 ORBIT360`** psychoacoustic binaural ITD/ILD panner):

- **Saturation / Distortion / Tape / Exciter:** `SOFT`, `HARD`, `FOLD`, `FUZZ`, `SFLD`, `RECT`, `HARM`, **`TDRV`** (Tessera wavefolder overdrive), **`DSTR`** (Destroyer bitcrush + fold), **`VINYL`** (dust, crackle & analog pitch warp), **`TAPE+` (`#42`)** (magnetic hysteresis, asymmetric bias & flutter), and **`EXCIT` (`#44`)** (split-band harmonic air exciter).
- **Dynamics / EQ / Stereo Width:** `COMP`, `LOCMP` (low-end punch compressor), **`SCMP` (`#45`)** (Sidechain Duck/Pump Compressor driven by `CLK` beat pump, `TRK 1..4` live peak, or `SUM`, modulatable via `SM_DST_SCMP`), `EQ3`, **`OTT`** (3-band upward/downward multiband comp), **`MAXM`** (lookahead brickwall maximizer), **`TWID`** (all-pass stereo widener), `WIDE`, and `APAN` (stereo Auto-Pan).
- **Modulation, Spectral & Filters (`Mutable Instruments` & Classics):**
  - `JUNO` (Juno-106 BBD stereo chorus `I`, `II`, `I+II`), **`PHAS8`** (8-stage stereo phaser), **`ROTRY` (`#43`)** (dual-rotor stereo Leslie horn & drum crossover), `PHAS6`, `FLANG`, `CHOR`, `FLUX`.
  - **`WARPS` (`#28`):** 6×-oversampled Warps cross-modulation & 20-band vocoder.
  - **`FREQS` (`#29`):** Quadrature stereo Bode Frequency Shifter.
  - `FRMT` (vowel formant bank), `COMB` / `SCRM` (resonant comb & MS-20 Scream), `PITCH` / `PIT2` (dual pitch shifter), and `DELAY`.

> **Pro Tip:** Chain `JUNO` or `ROTRY` in `INSERT 1`, `TAPE+` or `WARPS` in `INSERT 2`, and `OTT` or `MAXM` in `INSERT 3` for mix-ready stereo production directly inside a single track.

---

## 4. Stereo, Granular & `RE-201` Space Echo Delay (`DLY → DLY 2 → DLY 3`)

- **`DLY`:** Supports tempo-synced note divisions and free millisecond timing (**`35..780 ms`**).
- **`DLY 2`:** Adds **`PING`** (L/R ping-pong), **`ANLG`** (analog tape wow/flutter saturation), **`A+PP`**, grain **`PITCH (-12..+12 st)`**, granular **`SPRAY`**, and stereo **`WIDE`**.
- **`DLY 3` (`RE-201` Space Echo + `EV`):** Features the **Space Echo `RE-201` Multi-Head Tape Curve** with physical 3-head spacing ratios (**`1.00 : 1.94 : 2.91`**), **12 selectable head/spring combinations** (`H1`, `H2`, `H3`, `H1+2`, `H2+3`, `H1+3`, `H123`, `H1+R`, `H2+R`, `H3+R`, `H12R`, `ALL`), normalized head gain weights (`1.00`, `0.88`, `0.76`), asymmetric tape hysteresis saturation, and dual-rate flutter, alongside `EV` (`RAND` / `OCT+` shimmer repeats).

---

## 5. 17 Stereo Send Reverbs & Granular Clouds (`REVERB` + `MI FX`)

In **`FX > REVERB`** (with built-in **`LOCUT`** filter on `K4` to keep low frequencies clean):
- **Classic & Algorithmic:** `ROOM`, `SPRING`, `HALL`, `PLATE`, `FDN8`, `VTINY` (*Airwindows VerbTiny*).
- **Spatial (`Quantum GammaWave`):** **`SHIMR`** (octave shimmer hall), **`RESO`** (scale-tracked chord comb resonator), and **`CLOUD`** (12-grain stereo wash + `FREEZE`).
- **Mutable Instruments `Clouds` (4 modes):** **`CLD:GR`** (Granular), **`CLD:ST`** (WSOLA Stretch), **`CLD:LP`** (Looping Delay), **`CLD:SP`** (*Spectral Madness* 4096-pt STFT phase-vocoder).
- **Mutable Instruments `Beads` (4 media models):** **`BDS:DT`** (*Dirty Tape*), **`BDS:CT`** (*Clean Tape*), **`BDS:VN`** (*Vintage Digital*), and **`BDS:DG`** (pure Digital; set `SIZE = 127` for tempo-synced Delay mode).
- **Dedicated Live Control (`FX > MI FX`):** Shape **`PITCH (-24..+24 st)`**, **`DENS`**, **`POS`**, and toggle **`FREZ ON`** to freeze any sound into an infinite pad!

---

## 6. 20-Band Vocoder, Slicer, BBD Chorus, Master Bus & `FFT SPEC`

- **20-Band Polyphonic Vocoder (`FX > VOCODER`):** Route any internal track (`TRK 1..4`, optionally with `MUTE MOD`) or live host audio input (**`ain1`**) to modulate any polyphonic carrier track (`FRMNT`, `REL`, `MIX`).
- **Slicer (`FX > SLICER`):** 16-step `GATE` / `STUT` slicer across 17 patterns including touch-drawable **`USER #17`**.
- **BBD Chorus (`FX > CHORUS`):** Analog `BBD` emulation + optional `HISS` with soft-knee headroom protection.
- **`MASTER` / `MASTER 2` / `AFTER` / `FFT SPEC`:** `COMP` (`GLUE`, `PUNCH`, `PUMP`, `LIMIT`, `MAX`), `WARM` & `BMONO`, `DUCK` sidechain triggered by `DRUM`/`DRUM-X`/`HEX` kicks or beat `PUMP`, `AFTER` 10–60 s post-reverb Afterburner FDN, and `FFT SPEC` (`128`-pt real-time spectrum analyzer). Double-tap **`PLAY`** anytime for **`STOP ALL`** (smooth 25 ms tail flush).
