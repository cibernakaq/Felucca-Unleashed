# Tutorial 04 — Effects Chain (`FX`): Triple Inserts 1→2→3, Reverbs, Delays & Master Bus

Pressing **`FX`** in **FrankenLucca Unleashed (`v0.70`)** (on **FrankenLucca Studio `0.7.0+`**, `org.frankenlucca.studio`, and native **VST3 / CLAP / LV2** DAW plugins) steps strictly down the physical audio path with no repeated labels or awkward jumps (with enlarged curves, **`128`-pt `FFT SPEC`**, `#46 ORBIT360` spatial panner, **`SLICER` `USER` 16-bar draw**, soft-knee Chorus/Delay/`BBD` headroom & `voice_steal_fade`/`xf_snap` anti-click protection, and 4-track peak mixer docks in native **`480×360`** widescreen mode):

```text
FX (Sends) ─▶ SLICER ─▶ INSERT 1 ─▶ INSRT 1M ─▶ INSERT 2 ─▶ INSRT 2M ─▶ INSERT 3 ─▶ INSRT 3M ─▶ DLY ─▶ DLY 2 ─▶ DLY 3 ─▶ REVERB ─▶ CHORUS ─▶ MI FX ─▶ VOCODER ─▶ MASTER ─▶ MASTER 2 ─▶ AFTER
```

---

## 1. Triple Serial Insert Rack (`INSERT 1 → INSERT 2 → INSERT 3`)

Each track has **3 serial insert processors**, each with independent Wet/Dry `MIX` (`INSRT 1M`, `INSRT 2M` with bipolar DJ `FILT`, and `INSRT 3M`) and **46 studio/creative algorithms** (including **`#46 ORBIT360`** psychoacoustic binaural ITD/ILD panner):

- **Saturation / Distortion / Tape / Exciter:** `SOFT`, `HARD`, `FOLD`, `FUZZ`, `SFLD`, `RECT`, `HARM`, **`TDRV`** (Tessera wavefolder overdrive), **`DSTR`** (Destroyer bitcrush + fold), **`VINYL`** (dust, crackle & analog pitch warp), **`TAPE+` (`#42`)** (Surge-inspired magnetic hysteresis, asymmetric bias & flutter), and **`EXCIT` (`#44`)** (split-band harmonic air exciter).
- **Dynamics / EQ / Stereo Width:** `COMP`, `LOCMP` (low-end punch compressor), **`SCMP` (`#45` — *Lote L6*)** (Sidechain Duck/Pump Compressor driven by `CLK` beat pump, `TRK 1..4` live peak, or `SUM`, also modulatable via `SM_DST_SCMP`), `EQ3`, **`OTT`** (Xfer-style 3-band upward/downward multiband comp), **`MAXM`** (lookahead brickwall maximizer), **`TWID`** (all-pass stereo widener), `WIDE`, and `APAN` (stereo Auto-Pan).
- **Modulation, Spectral & Filters (`Mutable Instruments` & Classics):**
  - `JUNO` (Juno-106 BBD stereo chorus `I`, `II`, `I+II`), **`PHAS8`** (8-stage stereo phaser), **`ROTRY` (`#43`)** (dual-rotor stereo Leslie horn & drum crossover), `PHAS6`, `FLANG`, `CHOR`, `FLUX`.
  - **`WARPS` (`#28`):** 6×-oversampled Warps cross-modulation & 20-band vocoder.
  - **`FREQS` (`#29`):** Quadrature stereo Bode Frequency Shifter.
  - `FRMT` (vowel formant bank), `COMB` / `SCRM` (resonant comb & MS-20 Scream), `PITCH` / `PIT2` (dual pitch shifter).

> **Pro Tip:** Chain `JUNO` or `ROTRY` in `INSERT 1`, `TAPE+` or `WARPS` in `INSERT 2`, and `OTT` or `MAXM` in `INSERT 3` for mix-ready stereo production directly inside a single track.

---

## 2. Stereo & Granular Delay (`DLY → DLY 2 → DLY 3`)

- **`DLY`:** Supports both tempo-synced note divisions and free millisecond timing (**`35..780 ms`**).
- **`DLY 2`:** Adds **`PING`** (L/R ping-pong), **`ANLG`** (analog tape wow/flutter saturation), **`A+PP`**, grain **`PITCH (-12..+12 st)`**, granular **`SPRAY`**, and stereo **`WIDE`**.
- **`DLY 3`:** Adds feedback pitch mutation **`EV`** (`RAND` / `OCT+` shimmer repeats).

---

## 3. 17 Stereo Send Reverbs & Granular Clouds (`REVERB` + `MI FX`)

In **`FX > REVERB`** (with built-in **`LOCUT`** filter on `K4` to keep low frequencies clean):
- **Classic & Algorithmic:** `ROOM`, `SPRING`, `HALL`, `PLATE`, `FDN8`, `VTINY` (*Airwindows VerbTiny*).
- **Spatial (`Quantum GammaWave`):** **`SHIMR`** (octave shimmer hall), **`RESO`** (scale-tracked chord comb resonator), and **`CLOUD`** (12-grain stereo wash + `FREEZE`).
- **Mutable Instruments `Clouds` (4 modes):** **`CLD:GR`** (Granular), **`CLD:ST`** (WSOLA Stretch), **`CLD:LP`** (Looping Delay), **`CLD:SP`** (*Spectral Madness* 4096-pt STFT Phase Vocoder).
- **Mutable Instruments `Beads` (4 media models):** **`BDS:DT`** (*Dirty Tape*), **`BDS:CT`** (*Clean Tape*), **`BDS:VN`** (*Vintage Digital*), and **`BDS:DG`** (pure Digital; set `SIZE = 127` for tempo-synced Delay mode).
- **Dedicated Live Control (`FX > MI FX`):** Shape **`PITCH (-24..+24 st)`**, **`DENS`**, **`POS`**, and toggle **`FREZ ON`** to freeze any sound into an infinite pad!

---

## 4. 20-Band Polyphonic Vocoder (`FX > VOCODER`)

Turn *any* polyphonic track (`PROPHET`, `MARE`, `RODEO`, `SURGE`, `DWAVE`) into a live vocoder carrier using `warps::Modulator`:
1. Select **`MOD SRC`**: route another internal track (e.g. a `DRUM` break or vocal/synth line on `T2` with `MUTE MOD` enabled) or choose **`EXT`** to vocode live host audio input (**`ain1`** on FrankenLucca Studio!).
2. Sculpt vocal character with **`FRMNT (-50..+50)`**, band decay **`REL`**, and wet **`MIX`**.

---

## 5. BBD Chorus, Punch-In FX & Master Bus (`CHORUS`, `MASTER`, `AFTER`)

- **`CHORUS`:** Includes **`BBD`** emulation + subtle **`HISS`** switch for vintage stereo width, protected with `v0.60` `soft_knee` saturation across Chorus/Delay/`BBD` buffers.
- **`MASTER` / `MASTER 2`:**
  - **`COMP`:** `GLUE`, `PUNCH`, `PUMP`, `LIMIT`, `MAX`.
  - **`WARM` & `BMONO`:** Master harmonic analog warmth and mono bass summation for club translation.
  - **`DUCK` (`MASTER 2`):** Sidechain ducking triggered by `DRUM`/`DRUM-X`/`HEX` kicks, any MIDI track/channel/note, or automatic beat **`PUMP`**.
- **Live Performance Shortcuts:** Double-tap **`PLAY`** to trigger **`STOP ALL`** (smooth 25 ms tail flush). Hold **`FX`** and tap white keys `F3..G5` for momentary performance FX (`FLANGER`, `PHASER`, `THROW`, `PF_GATE`, `PF_DUB`, `STUT 1/8`, `STUT 1/16`, `PITCH DIVE`, `VIBRATO`).
