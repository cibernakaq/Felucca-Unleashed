# Tutorial 05 — Hybrid `Skiff + Tessera` Sequencer, Modern Arpeggiator & Live Performance

Since `v0.26`, **FrankenLucca Unleashed** (`v0.70` on **FrankenLucca Studio `0.7.0+`**, `org.frankenlucca.studio`, and native **VST3 / CLAP / LV2** DAW builds) pairs **Skiff's deterministic step engine** with **Tessera's generative intelligence** in a clear two-layer architecture designed for both precision composition and live accompaniment on stage.

---

## 1. Hybrid Sequencer: `Skiff` Base + `Tessera` Generative Layer (`SEQ MIX`)

In **FrankenLucca Unleashed (`v0.70`)**, `Skiff` is always your solid rhythmic/melodic foundation (now rendered with a dedicated `VEL / RATCHET` lane on `STEP` in native **`480×360`** widescreen mode, paired with **8 under-LCD knobs `KN1..K8` w/ live `op 113` telemetry**, direct **`T1..T4`** part switching, **`LATCH`**, **`TAP`** tempo, and **`Compare A/B`** via `ED_CRV ops 112–115`), while `Tessera` layers on top through 4 selectable blend modes in **`SEQ > SEQ MIX`** (located right between `SPICE` and `LIVE GEN`):

### Step 1: Build Your Base Track (`Skiff`)
- **`STEP` / `DETAIL`:** Edit up to **`512` steps** (`32` bars) per track, with **independent per-note ties**, step conditions (`1:4`, `FILL`, `CHANCE`), **ratchets `x1..x8`**, and micro-timing **`NUDGE` (`-32..+31`)**.
- **`NOTES` / `FEEL`:** Resize spans beyond 256 steps, add **`FLAM` (2 ms)**, record human micro-timing with **`REC FEEL`**, or set direction (`FWD`, `REV`, `PING`, `RAND`).
- **`TAKE` (`FREE TAKE`):** Play freely without a metronome — Felucca computes your BPM via phase vectors and commits aligned steps preserving feel and ties.
- **`MOD LNS` & `SPICE`:** Draw `4 × 512`-step parameter lanes plus non-destructive **`SPICE` (`0..100%`)** variation that cleanly reverts when dialed back to `0`.

### Step 2: Layer Generative Composition on Top (`SEQ > SEQ MIX`)
Enable any generator in **`LIVE GEN`** (`EUCLID`, `TURING`, `MARKOV`, `ATLAS` Grids, `CHORD`, `ANSWER`) and switch back to **`SEQ MIX`**:
- **`K1 LAYER` (`OVR` | `FILL` | `HARM` | `ACMP`):**
  - **`OVR` (*Override*):** Classic Tessera takeover replacing steps.
  - **`FILL` (*Fill Rests*):** Keeps all your programmed `Skiff` hits, ties, and accents **untouched**, letting Tessera intelligently fill only the **rests**!
  - **`HARM` (*Harmony*):** Preserves your melody or bassline and adds a scale-locked **harmonic counterpoint voice** plus subtle rest ornaments.
  - **`ACMP` (*Live Accompaniment*):** Flagship **live performance** mode — preserves your base groove and **listens in real time to notes you play on your keyboard/MIDI**, transposing and re-harmonizing accompaniment around your live lead line!
- **`K2 KEYS<-` (`SELF` | `TRK1..4` | `ANY`):** Selects which track/keyboard input drives `ACMP` (for example, set Track 2's bass/arp to follow `TRK1` while soloing live on Track 1!).

### Step 3: Capture Great Ideas Back into Steps (`COMMIT` & `ADD>SQ`)
On **`SEQ MIX`**:
- **`K3 COMMIT`:**
  - **`OVR`:** Overwrites N bars with the current generated pattern.
  - **`ADD` (*Merge — Recommended*):** Keeps your `Skiff` steps and micro-timing intact, inserting only newly generated notes in rests or adding harmonies onto existing chords.
  - **`APPND` (*Append*):** Appends the generated phrase immediately *after* your current pattern end, automatically growing `P_SLEN` up to `512` steps!
- **`K4 ADD>SQ`:** Turn **right (`>`)** to commit immediately into the step sequencer, or turn **left (`<`)** to **`UNDO`** right back to your previous pattern.

---

## 2. Modern Arpeggiator (`ARP` & `ARP PRO`)

Every `ARP` page includes dedicated visualizers tailored to what you are editing (**Euclidean ring + `SV 1..8` Snapshots in `ARP PRO`**, **transposable step timeline in `ARP SEQ`**, and **animated tempo/swing pendulum + groove grid in `ARP TAP`**).

### `26` Arpeggiator Modes (`ARP > K1 MODE`), `STRUM`, `ROAM` & `8 Arp Snapshots` (`v0.26–v0.50`)
Joining the existing `25` modes (`OFF..CHORD`, `TURING`, `INCL`, `TRILL`, `OROSHI`, `POLY`, `EUCLID`, `MARKOV`, `BROKEN`, `HOLLOW`, `SEQARP`), **`STRUM` (#25)** (`AM_STRUM` velocity strum via Mod Wheel `CC1`/Aftertouch) completes **`26` total modes**:
- **`ROAM` (`0..100%`):** Controlled octave & chord inversion wandering (Launchkey MK4 v2.0 parity).
- **`8 Arp Snapshots` (`SV 1..8`):** Instant recall/save via `ARP PRO` touch strip or MIDI `CC89`/`CC90`.
- **`19 POLY`:** Polyrhythmic 5-step accent & jump cycle decoupling groove length from chord size.
- **`20 EUCLID`:** *Bjorklund* Euclidean gate — advances notes only on Euclidean triggers for natural syncopation.
- **`21 MARKOV`:** Musical weighted transition matrix across held chord tones (`45%` smooth step, third/outer leaps) that stays organic across long phrases.
- **`22 BROKEN`:** Classic/modern broken-chord contour interleaving thirds and fifths (`0-2-1-3-2-4-3-1`).
- **`23 HOLLOW`:** Pedal/extreme-voice emphasis skipping middle voicings for wide spacious textures.

### `SEQARP` (`24` in `ARP > MODE`) & `ARP SEQ` (*Lote L1* — Transposable Sequence Arpeggiator)
- **`SEQARP` (`AM_SEQARP`):** Loops an entire pitch + velocity + ratchet pattern (`TRK SEQ`, Factory Pattern `0..31`, or User Preset sequence from `/data/frankenlucca_unleashed/presets/*.u1p`) and **live-transposes every step in real time** relative to the key pressed on the keyboard (`LOWEST`, `FIRST`, or `C4 FIXED` root reference), with optional **`SYNC`** (`KEY` / `CONT`), **`S.LOCK`** scale quantization, **`OFFSET` (`-16..+15`)**, and **`ENTROPY`** probabilistic groove humanization on `ARP PRO` (toggle **`LATCH`** anytime from the `ED_CRV 112` workstation strip).
- **`ARP SEQ` (`ARP` Page 5):** Direct 4-knob control over `SRC` (`TRK SEQ` / Factory / User Preset), `ROOT`, `SYNC`/`S.LOCK`, and `STEP OFFSET`.

### `ARP PRO` (`ARP` Page 4): Controlled Variation & `ARP -> SEQ` Capture
- **`K1 RATCH%` (`0..100%`):** Dynamic micro-ratchet probability (`x2` / `x3`).
- **`K2 OCT+%` (`0..100%`):** Expressive octave-jump probability (`±1` octave).
- **`K3 MUTAT%` (`0..100%`):** Non-destructive *Dice / Mutate* passing notes locked cleanly to your track's **Scale (`SCL`)** (plus **Entropy** shuffle & probability modes).
- **`K4 ARP>SEQ`:**
  - Turn **right (`>`)** after improvising a great arpeggio groove: **captures the last 16 live triggered steps directly into the track's `STEP` sequencer** (complete with notes, velocities, and ratchets!).
  - Turn **left (`<`)**: undoes the capture instantly or adjusts Euclidean pulses (`E1..E16`) overlaid across any arp mode.

### `ARP TAP` (`ARP` Page 6 — *Lote L6*): Live Rhythm Tap & Micro-Timing `DRIFT %`
- **Rhythmic `TAP` Capture:** Tap to lock arpeggiator timing / division feel directly to your live groove, displayed alongside the bottom clock telemetry bar in native **`480×360`** widescreen view.
- **`DRIFT %` (`step_drift`):** Adds musical `E.Deviation` micro-timing humanization so mechanical arps breathe like a live performer.

---

## 3. Live Stage Checklist

1. Load sounds fast: type **`U L`** or **`S X`** in `SAVE > PRST FIND`, step engines with **`< ENG | ENGINE | ENG >`** + the **57-engine picker**, browse **120 presets** in **`#53 SURGE`**, open **`SAVE > FILES > PRST`** (`[ALL:... PRST]`) for all **611 Surge XT** presets, or load your **`USER`** bank.
2. Switch parts instantly with **`T1..T4`**, lock rhythms with **`TAP`** tempo and **`LATCH`**, build splits or multi-track layers in **`HOME > PARTS`**, and silently toggle layers on/off with **`PARTS 2`**.
3. Lock your groove on `SEQ > STEP`, set an **`ACMP` / `HARM`** companion track on Track 2/3, solo live on Track 1, and drop instant punch-in transitions with **`FX` Hold** or **`MI FX` `FREZ`**!
