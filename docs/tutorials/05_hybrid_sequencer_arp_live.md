# Tutorial 05 — Hybrid `Skiff + Tessera` Sequencer, Modern Arpeggiator & Live Performance

**FrankenLucca Unleashed** pairs **Skiff's deterministic step engine** with **Tessera's generative intelligence** in a two-layer live sequencer designed for both precision composition and real-time stage accompaniment.

![SEQ STEP Piano Roll](../images/fw_seq_step.png)

---

## 1. Hybrid Sequencer: `Skiff` Base + `Tessera` Generative Layer (`SEQ MIX`)

On **`480×360`**, `Skiff` serves as your rhythmic/melodic foundation (rendered with a dedicated `VEL / RATCHET / LOCK` lane on `STEP`, paired with **8 under-LCD knobs `KN1..K8` w/ live `op 113` telemetry**, direct **`T1..T4`** switching, **`LATCH`**, **`TAP`** tempo, **`Compare A/B`**, and **`RST` reset**), while `Tessera` layers on top through 4 blend modes in **`SEQ > SEQ MIX`** (between `SPICE` and `LIVE GEN`):

### Step 1: Build Your Base Track (`Skiff`)
- **`STEP` / `DETAIL`:** Edit up to **`512` steps** (`32` bars) per track, with **independent per-note ties**, step conditions (`1:4`, `FILL`, `CHANCE`), **ratchets `x1..x8`**, and micro-timing **`NUDGE` (`-32..+31`)**.
- **`NOTES` / `FEEL`:** Resize spans beyond 256 steps, add **`FLAM` (2 ms)**, record human micro-timing with **`REC FEEL`**, or set direction (`FWD`, `REV`, `PING`, `RAND`).
- **`TAKE` (`FREE TAKE`):** Play freely without a metronome — the phase-vector beat tracker computes BPM (`40..240`) and commits quantized steps preserving feel and ties.
- **`MOD LNS` & `SPICE`:** Draw `4 × 512`-step parameter lanes plus non-destructive **`SPICE` (`0..100%`)** variation that cleanly reverts when dialed back to `0`.

### Step 2: Layer Generative Composition on Top (`SEQ > SEQ MIX`)
Enable any generator in **`LIVE GEN`** (`EUCLID`, `TURING`, `MARKOV`, `ATLAS` Grids, `CHORD`, `ANSWER`) and switch back to **`SEQ MIX`**:
- **`K1 LAYER` (`OVR` | `FILL` | `HARM` | `ACMP`):**
  - **`OVR` (*Override*):** Classic Tessera takeover replacing steps.
  - **`FILL` (*Fill Rests*):** Keeps all your programmed `Skiff` hits, ties, and accents **untouched**, letting Tessera fill only the **rests**.
  - **`HARM` (*Harmony*):** Preserves your melody or bassline and adds a scale-locked **harmonic counterpoint voice** plus rest ornaments.
  - **`ACMP` (*Live Accompaniment*):** Preserves your base groove and **listens in real time to notes you play on your keyboard/MIDI**, transposing and re-harmonizing accompaniment around your live lead line.
- **`K2 KEYS<-` (`SELF` | `TRK1..4` | `ANY`):** Selects which track/keyboard input drives `ACMP` (for example, set `T2` bass/arp to follow `TRK1` while soloing live on `T1`).

### Step 3: Capture Ideas Back into Steps (`COMMIT` & `ADD>SQ`)
On **`SEQ MIX`**:
- **`K3 COMMIT`:** Choose **`OVR`** (overwrite N bars), **`ADD`** (*Merge — Recommended*, keeps `Skiff` steps intact and inserts new notes in rests/harmonies), or **`APPND`** (appends immediately after pattern end, growing `P_SLEN` up to `512` steps).
- **`K4 ADD>SQ`:** Turn **right (`>`)** to commit into the step sequencer, or turn **left (`<`)** to **`UNDO`** back to your previous pattern.

---

## 2. Modern Arpeggiator (`ARP` .. `ARP TAP`)

Every `ARP` page includes dedicated visualizers tailored to what you are editing (**Euclidean ring + `SV 1..8` Snapshots in `ARP PRO`**, **transposable step timeline in `ARP SEQ`**, and **animated tempo/swing pendulum + groove grid in `ARP TAP`**).

### `26` Arpeggiator Modes (`ARP > K1 MODE`), `STRUM`, `ROAM` & `8 Arp Snapshots`
Alongside classic modes (`OFF..CHORD`, `TURING`, `INCL`, `TRILL`, `OROSHI`), the modern arpeggiator provides **`26` total modes**:
- **`STRUM` (#25):** Velocity-sensitive chord strum controlled by Mod Wheel (`CC1`) / Aftertouch.
- **`ROAM` (`0..100%`):** Controlled octave & chord inversion wandering.
- **`8 Arp Snapshots` (`SV 1..8`):** Instant recall/save via `ARP PRO` touch strip or MIDI `CC89`/`CC90`.
- **`POLY` / `EUCLID` / `MARKOV` / `BROKEN` / `HOLLOW`:** Polyrhythmic 5-step accent cycles, Bjorklund Euclidean gates, weighted Markov chord transitions, broken-chord contours, and outer-interval hollow voicings.

### `SEQARP` (`24` in `ARP > MODE`) & `ARP SEQ`
- **`SEQARP` (`AM_SEQARP`):** Loops an entire pitch + velocity + ratchet pattern (`TRK SEQ`, Factory Pattern `0..31`, or User Preset sequence from `/data/frankenlucca_unleashed/presets/*.u1p`) and **live-transposes every step in real time** relative to the key pressed (`LOWEST`, `FIRST`, or `C4 FIXED` root), with **`SYNC`** (`KEY` / `CONT`), **`S.LOCK`** scale quantization, **`OFFSET` (`-16..+15`)**, and **`ENTROPY`** shuffle (toggle **`LATCH`** anytime from the workstation strip).

### `ARP PRO` & `ARP TAP`
- **`ARP PRO`:** Dial **`K1 RATCH%`**, **`K2 OCT+%`**, scale-locked **`K3 MUTAT%`**, and turn **`K4 ARP>SEQ`** right (`>`) to capture the last 16 live triggered steps directly into the `STEP` sequencer (or left `<` to undo / adjust Euclidean pulses).
- **`ARP TAP`:** Rhythmic **`TAP`** capture + **`DRIFT %`** (`step_drift` `E.Deviation` micro-timing humanization).

---

## 3. Live Stage Checklist

1. **Load sounds fast:** Type **`U L`** or **`S X`** in `SAVE > PRST FIND`, step engines with **`< ENG | ENGINE | ENG >`** + the **61-engine picker**, browse **120 presets** in **`#53 SURGE`**, open **`SAVE > FILES > PRST`** (`[ALL:... PRST]`) for all **611 Surge XT** presets, or load your **`USER`** bank.
2. **Route & switch effortlessly (`ROUTE_FOLW`):** Keep MIDI Channel 1 following your active track (`T1..T4`), build splits or layers in **`HOME > PARTS`**, and toggle layers cleanly on/off with **`PARTS 2`**.
3. **Perform live:** Lock your groove on `SEQ > STEP`, set an **`ACMP` / `HARM`** companion track on `T2`/`T3`, solo live on `T1`, and drop instant transitions with **`HOLD = FX`**, **`4×4 RGB Pads`**, or **`MI FX` `FREZ`**!
