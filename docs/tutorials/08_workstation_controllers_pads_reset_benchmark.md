# Tutorial 08 — Workstation Surfaces, MIDI Controllers, 4×4 RGB Pads, 1-Tap Reset & Tablet Benchmark

**FrankenLucca Unleashed + FrankenLucca Studio** turns a capable **Android tablet** and an affordable **3+ octave USB MIDI controller** into a flagship-class hardware/software workstation — delivering 61 synthesis engines, 32 shared voices, and deep hands-on control at a fraction of boutique hardware cost.

---

## 1. The "Accessible Flagship" Rig Setup

1. **Android Tablet Host (`FrankenLucca Studio`, `org.frankenlucca.studio`):**
   - Select **Hybrid Native ARM64 Multi-Core (`libfm1core_frankenlucca.so`)** for maximum multi-core voice/FX throughput on `arm64-v8a` tablets, or load any portable **`.rfm1`** WebAssembly core.
   - Attach your shared SAF folder so `/data/frankenlucca_unleashed/` (`fs1`) persists presets, `.u1p` banks, `.wt` wavetables, `.sfz` instruments, `.scl`/`.kbm` tunings, and `.f11` projects.
2. **USB-C MIDI Controller (`ROUTE_FOLW`):**
   - Connect any USB-MIDI keyboard or pad controller over USB-C OTG / hub.
   - FrankenLucca Unleashed defaults to **`MENU > MIDI > MIDI IN = FOLW` (`ROUTE_FOLW`)**: **MIDI Channel 1** automatically plays whichever active track (`T1..T4`) or `PARTS` layer/split is selected on screen, while Channels `2..4` address `T2..T4` individually.

---

## 2. Workstation Faceplate (`WS | CTRL`) & 4 Playing Surfaces (`KEYS | 2ROW | PADS | SKIFF`)

![4-Track Mixer](../images/fw_mixer.png)

### Faceplate Modes (`WS | CTRL`)
- **`WS` (Workstation Mode):** Displays the full **`480×360`** dual-pane UI alongside **8 under-LCD rotary knobs (`KN1..K8`)** driven by live `ED_CRV op 113` parameter labels/values (or **Macros 1–8**), `< ENG | ENGINE | ENG >` + 61-engine picker, `T1..T4` selectors, `LATCH`, `TAP`, `MUTATE`, `UNDO`, `Compare A/B`, `RST` reset, `HELP`, and `PANIC` (`CC 123`).
- **`CTRL` (Controller Mode):** Expands tactile faders, pads, and performance surfaces when using an external display or focusing on live touch performance.

### 4 Playing Surfaces (`KEYS | 2ROW | PADS | SKIFF`)
Switch playing surfaces directly on the top bar while keeping `<= 40%` height so the `480×360` synth viewport remains clear:
1. **`KEYS`:** Responsive single-row synthesizer keybed paired with the thick, draggable **`RibbonStrip`** (Pitch Bend, Mod Wheel, and assignable expression).
2. **`2ROW`:** Dual-row 8-octave (`C0..C8`) keybed (`8..28` keys/row zoom) for two-handed piano/pad chords (`FRODHES`, `VITALIS`, `VA PRO`) and `PARTS` keyboard splits.
3. **`PADS` (`4×4 RGB Pads`):** 16 velocity-sensitive RGB pads operating in either **Scale/Drum Note mode** or **Punch-In FX Pad mode**.
4. **`SKIFF`:** Hardware-style 27-key FM-1/Skiff faceplate with tactile step keys, octave buttons, and direct family shortcuts.

---

## 3. `4×4 RGB Pads` & `HOLD = FX` Live Performance (`op 117`)

![HOLD=FX 4x4 Punch-In FX & Track Sends](../images/fw_hold_fx.png)

Both **`HOLD = FX`** on the `480×360` canvas and the **`4×4 RGB Pads`** surface map directly to the **16 Punch-In FX** (`ED_CRV op 117`):
- **Row 1 (`F3..B3`):** `REPEAT 1/8`, `REPEAT 1/16`, `REPEAT 1/32`, `REVERSE`
- **Row 2 (`C4..F4`):** `LPF`, `HPF`, `TAPE STOP`, `FREEZE`
- **Row 3 (`G4..C5`):** `OCT UP`, `OCT DN`, `FLANGER`, `PHASER`
- **Row 4 (`D5..G5`):** `REV THROW`, `ECHO THROW`, `VIBRATO`, `PITCH DIVE`
- **Hold vs. Latch:** Tap **`HOLD` / `LATCH`** to toggle momentary hold vs. latched performance FX, mute/solo `T1..T4` on the right pane, or hit **`ALL FX OFF`** for an immediate clean drop back into the dry mix.

---

## 4. 8 Plug-and-Play External MIDI Controller Profiles

FrankenLucca Studio automatically recognizes and maps knobs, faders, transport buttons (`PLAY`, `STOP`, `REC`, `TAP`), track switches, and RGB pads for **8 controller profiles**:

| Profile | Typical Controller | Auto-Mapped Controls |
| --- | --- | --- |
| **1. Novation Launchkey MK4** | Launchkey 25 / 37 / 49 / 61 MK4 | 8 encoders (`KN1..K8` / Macros), transport, `T1..T4`, DAW/Pad modes, Arp controls |
| **2. Arturia MiniLab 37** | MiniLab 3 / MiniLab 37 | 8 rotary encoders (`KN1..K8`), 4 faders (`T1..T4` levels or FX sends), pitch/mod strips, 8/16 pads |
| **3. Arturia KeyLab Essential** | KeyLab Essential 49 / 61 / 88 MK3 | 9 faders/encoders, transport, track/part selection, chord/arp controls |
| **4. Akai MPK** | MPK Mini / MPK249 / MPK261 | 8 Q-Link knobs (`KN1..K8`), MPC drum pads (`DRUM`/`DRUM-X`/`HEX`), transport |
| **5. M-Audio Oxygen Pro** | Oxygen Pro 25 / 49 / 61 | 8 knobs, 9 faders, 16 RGB pads, transport & bank switching |
| **6. Nektar Impact** | Impact LX+ / GX | 8 pots (`KN1..K8`), 9 faders, transport & preset step |
| **7. Novation Launchpad X** | Launchpad X / Mini MK3 | `8×8` / `4×4` RGB scale & Punch-In FX grid, `T1..T4` mute/solo |
| **8. Generic MIDI** | Any class-compliant 3+ octave MIDI keyboard | `ROUTE_FOLW` Ch 1 → Active Track, `CC 56..63` Macros, `CC 71/74` Filter, `CC 64/66` Pedals |

---

## 5. 1-Tap Factory / Preset Reset (`[ENV] + [HOME]`, `RST` & `op 116`)

Experiment freely without ever losing your starting patch:
- **Automatic Baseline Capture (`ul_preset_base_t`):** Every preset load, engine switch, or user preset load captures the clean baseline of that track (`p[]`, engine, `duell`, `h8`, `vapro`, `fm6`, `lfo2`, `crv_filt`, chorus/reverb globals).
- **Hardware Combo (`[ENV] + [HOME]`):** Resets the active page's parameters cleanly back to the loaded preset's baseline (`PAGE RESET`).
- **Host `RST` Button & SysEx `ED_CRV op 116`:**
  - `mode 0`: Resets only the currently viewed page.
  - `mode 1`: Resets all visible pages in the current button family (`EDIT`, `ENV`, `LFO`, `FX`, etc.).
  - `mode 2`: Resets the entire track back to its captured preset baseline.
- **1-Step Safety Undo:** Every reset is wrapped in `UNDO_SOUND` — hold **`SAVE`** (or tap **`UNDO`** on the workstation bar) to restore your pre-reset tweaks immediately.

---

## 6. Tablet Stress Benchmark

Before a live set or studio session, run the built-in **Tablet Stress Benchmark** inside FrankenLucca Studio Settings:
- Exercises heavy multi-track 32-voice polyphony (`VITALIS` unison + `FRODHES` + `BS-MONO` + `GRIMM` + triple `INSERT 1..3` + stereo `REVERB`/`AFTER`), reports sustained CPU headroom, audio callback timing, and confirms zero buffer underruns on your tablet's SoC.
- Pair with `HOME > PARTS 2` (`PART ON/OFF`) to keep unused tracks at `0%` CPU whenever running ultra-dense sound design patches.
