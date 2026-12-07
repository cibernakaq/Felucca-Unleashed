# Tutorial 12 — 20-Band Vocoder (`MIC`, `WAV/MP3/FLAC/OGG` & Sidechain)

Prev: [11 — Ordered Installation, Hardware Specs & Setup Guide](11_installation_setup_order_guide.md) | [Manual Hub](../MANUAL.md) | Next: —

*Turn any synthesizer voice on `T1..T4` into a singing synth, talking robot choir, or rhythmic texture modulated by your **tablet microphone (`EXT`)**, an **audio file (`FILE`: `.wav`, `.mp3`, `.flac`, `.ogg`)**, or another **internal track (`TRK1..TRK4`)**.*

---

## How a Vocoder Works in FrankenLucca

A vocoder splits two signals into **20 resonant filter bands**:
- **Carrier (the synthesizer you play):** Your active track (`T1..T4`) playing chords, saws, strings, or `#56 VA PRO` / `#61 VITALIS` / `#67 NEURAL` patches. *Play or hold notes on the keyboard so the Carrier has pitch and harmonics!*
- **Modulator (the rhythm / speech shaper):** Its volume envelope per band shapes the Carrier's 20 bands in real time. Pick one of three sources on **`FX > VOCODER`**:
  1. **`EXT` (Live Microphone / Interface / DAW Sidechain):** Tablet built-in mic (`Oboe`), USB audio interface, browser `Mic In`, or DAW external sidechain.
  2. **`FILE` (Audio Deck — `WAV / MP3 / FLAC / OGG`):** Built-in memory-only multi-format deck (`~45s` @ `44.1 kHz`, auto-resampled from any sample rate).
  3. **`TRK1..TRK4` (Inter-Track Internal Vocoder):** Modulate one synth track using drums, vocals (`#54 VOX SING`), or `#57 SEEDS` running on another track!

![20-Band Vocoder Interface](../images/fx_vocod_480.png)

---

## Step 1 — Sculpting Controls on `FX > VOCODER`

Navigate via **`FX`** → turn **`SELECT`** to **`VOCODER`** (`GR_VOCOD`):

| Control | Range | Role |
| --- | --- | --- |
| **`K1` (`MOD`)** | `OFF`, `TRK1..4`, `EXT`, `FILE` | Selects the modulator source (`OFF` bypasses cleanly) |
| **`K2` (`MIX`)** | `0..100%` | Dry synth vs wet 20-band vocoded balance (`75–100%` classic robot/choir) |
| **`K3` (`FRMNT`)** | `-50..+50` | Shifts all 20 filter center frequencies darker (`-`) or brighter (`+`) |
| **`K4` (`REL`)** | `0..100` | Band follower release (`15–35` crisp syllables, `65–90` lush vocal pads) |
| **`LCD` Touch Bar** | `MIC`, `FILE`, `LP`, `MUTE`, `-GAIN+` | Direct 1-tap toggle for Mic, File play/rewind, Loop, Modulator Mute, & Gain |

---

## Step 2 — Using a Tablet Microphone (`VOC_EXT`)

1. Pick a harmonic-rich Carrier patch first (for example `#56 VA PRO` -> Saw chord or `#67 NEURAL`).
2. Start **`VOC MIC`** using **any** of three ways—they stay synchronized bidirectionally:
   - Tap **`VOC MIC`** on the Studio OLED right flank rail, **or**
   - Open **`FX > VOCODER`** and tap **`MIC`** (or dial **`K1` `MOD` → `EXT`**) on the LCD (Android prompts `RECORD_AUDIO` automatically on first use), **or**
   - Toggle **Settings › MIDI & audio › Microphone (Vocoder input) › Enable Vocoder microphone**.
3. Hold a 3-note chord and speak cleanly into your tablet mic—you'll see live cyan **`MOD:ACC`** and orange **`CAR:THM`** spectrum bars dance together.
4. **Weak mic or feedback?** Open **Settings › MIDI & audio › Microphone (Vocoder input)**:
   - Switch **Input preset** between **`Mic`** (calibrated tablet MEMS default), **`Voice`** (close-talk speech AGC), and **`Unproc`** (flat external USB audio interfaces).
   - Raise **Input preamp gain (`0.5×..8.0×`)** while watching the live **Mic level** bar.
5. **Anti-Silence Fail-Safe:** If mic permission is denied or input isn't streaming yet, the LCD shows `EXT(DRY)` and passes your dry synth untouched instead of silencing your track.

---

## Step 3 — Vocoding with `WAV`, `MP3`, `FLAC`, or `OGG` Files (`VOC_FILE`)

1. Tap **`AUD FILE`** on the OLED right flank rail (or **Controls › Vocoder Modulator (AUD FILE)**, or drag-and-drop any audio file in `/demo/`).
2. Choose any `.wav`, `.mp3`, `.flac`, or `.ogg` loop or vocal stem via Android's document picker.
3. FrankenLucca automatically converts stereo/mono + any sample rate to `44.1 kHz`, switches `MOD` to **`FILE`**, enables `LOOP` + `AUTO TRIG` (rewinds on each note-on), and displays progress along the top scrub bar.
4. Drag the **`FILE`** progress bar on the LCD to scrub start positions, tap **`LP`** to toggle one-shot vs loop, or adjust **`- GAIN +`** (`-50..+50` modulator trim).

---

## Step 4 — Internal Inter-Track & Drum-Driven Vocoding (`TRK1..TRK4`)

1. Put a punchy rhythm or choir on **Track 2 (`T2`)** (e.g., `#10 DRUM` or `#54 VOX SING` singing Spanish/English lyrics).
2. Switch to **Track 1 (`T1`)**, load a rich supersaw or pad (`#0 ANALOG` or `#56 VA PRO`), open **`FX > VOCODER`**, and set **`MOD = TRK2`**, **`MIX = 100%`**.
3. Tap **`MUTE`** (`MUTE:ON`) on the LCD bottom pill if you want `T2`'s raw drum/voice track removed from the main mix while still rhythmically carving `T1`!

---

Prev: [11 — Ordered Installation, Hardware Specs & Setup Guide](11_installation_setup_order_guide.md) | [Manual Hub](../MANUAL.md) | Next: —
