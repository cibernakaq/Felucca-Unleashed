# Tutorial 10 — Bidirectional Standard MIDI File (`.mid`) Import & Export

Prev: [09 — Sound Lab, Vitalis & Fauna Live Workflow](09_sound_lab_vitalis_fauna_live_workflow.md) | [Manual Hub](../MANUAL.md) | Next: —

*Bring any DAW arrangement, GM backing track, or multi-track sketch straight onto the 4-part workstation — and export your Patterns and `SONG Chain`s right back out as clean Standard MIDI Files.*

---

## 1. Opening `.mid` Files in FrankenLucca Studio

You can open any Type 0 or Type 1 `.mid` / `.midi` file in three ways:
1. **Controls Sheet:** Pull down the top handle and tap **MIDI Files (.mid)**.
2. **MIDI & Audio Sheet:** Open **MIDI & audio › MIDI Files (.mid)** and tap **`Open .mid File…`**.
3. **Any Android File Manager (`ACTION_VIEW`):** Tap a `.mid` or `.midi` file in Files, Downloads, Drive, or a messaging app and open it directly with **FrankenLucca Studio** — the **MIDI Files (.mid)** planner opens automatically with the file analyzed and ready.

---

## 2. How `1`, `4`, and `7+`-Track `.mid` Files Map to `T1..T4`

Felucca's sequencer runs **4 timbral tracks (`T1..T4`)**, up to **`512` steps** per pattern slot, **`4` voices per step**, and an **8-lane `#10 DRUM`** mapper on MIDI Channel 10. When you load a `.mid` file, **MIDI Files (.mid)** analyzes every channel's note density, pitch range, polyphony, and GM program, then lets you choose from **4 mapping strategies**:

| Source Complexity | Strategy (`Mapping Strategy`) | How It Maps onto `T1..T4` |
| --- | --- | --- |
| **1 Track** | `Quick 1-Tap Import` (`Auto` / `T1..T4`) | Drops straight into your active track (`Auto`) or a chosen `T1..T4` slot with `1:1` notes and timing. |
| **2–4 Tracks** | **`Smart 4-Track`** *(default)* | Maps tracks `1..4` cleanly `1:1` into `T1..T4`, routing Channel 10 percussion to `#10 DRUM`. |
| **7+ Tracks (Full Song)** | **`Smart 4-Track`** / **`Merge Roles`** / **`Multi-Map`** | Folds `7..16` channels by musical role (**Bass → `T1`**, **Chords/Pad → `T2`**, **Lead/Arp → `T3`**, **Drums → `T4`**), thinning chords over `4` voices/step to preserve root + top melody, or lets you assign every source manually (`T1..T4` / `Off`) in **Track & Role Mapping**. |
| **Over 512 Steps** | **`Long Song (>512)`** | Automatically splits arrangements longer than `512` steps across pattern slots and builds a sequential **`SONG Chain`** so nothing is truncated. |

---

## 3. Sound Assignment, Quantization & Live Preview

Before tapping **`Import Now`** or **`Import into Firmware`**, dial in three controls and verify the **`Resulting T1–T4 Preview`** strip at the bottom:

- **`Assign GM → Synth Engines` (`ON` vs `OFF`):**
  - **`ON` *(default)*:** Maps General MIDI program numbers to matched Felucca engines (e.g., synth basses to `#59 BS-MONO` / `#28 ACID`, electric pianos to `#58 FRODHES`, acoustic instruments to `#12 SAMPLE`, organs to `#7 WHEEL`, Ch 10 to `#10 DRUM`).
  - **`OFF` (`Keep track sound`):** Imports only the MIDI notes, velocities, ties, and tempo while preserving your existing `T1..T4` patches.
- **`Clear unused tracks`:** Clears unmapped `T1..T4` slots on import (`ON`), or leaves existing tracks intact (`OFF`) when layering a 1-track lead over an active beat.
- **`Step Quantize` (`Auto`, `1/16`, `1/8`, `1/4`):** Picks the best step division automatically or locks incoming events to your preferred grid (`Resulting T1–T4 Preview` reports kept notes, `>4v cap` thinning, and `chain slots`).

---

## 4. Exporting Patterns & `SONG Chain`s Back to `.mid`

### From Android (`MIDI Files (.mid)` via `ED_CRV op 125`)
1. Under **Export from Firmware**, choose **`Type 1 (4 Tracks + Tempo)`** *(separate tracks + tempo track)* or **`Type 0 (Single Track)`**.
2. Tap **`Export Pattern (.mid)`** for the active 4-track pattern, or **`Export Song Chain`** to render the full `SONG Chain` arrangement with preserved BPM, swing/nudge micro-timing, and ratchets.
3. From the exported file card (showing byte size, track count, bars, and CRC-32), tap:
   - **`Save .mid File…`** to save anywhere on Android via SAF,
   - **`Share .mid…`** to send directly to a DAW, Drive, or collaborator, or
   - **`Save to Firmware /data/midi/`** to store it in the Virtual Cart.

### Directly on the Firmware LCD (`SAVE > FILES > MIDI`)
1. Press **`SAVE`** and turn **`SELECT`** to **`FILES`**, then pick the **`MIDI`** category (`/data/midi/`).
2. Highlight any `.mid` file and press **`LOAD`** to import directly using `Smart 4-Track` + GM mapping + long-song chain splitting.
3. Highlight **`[EXP TYPE1.MID]`** (`LOAD`) to export the active Pattern (`MIDI_XX.mid`), **`[EXP SONG.MID]`** (`LOAD`) to export the full `SONG Chain` (`SONG_XX.mid`), or press **`SAVE`** to write a named `.mid` file straight to `/data/midi/`.

---

> **Try this right now (2-Minute Round-Trip Drill):**
> 1. Open **Controls › MIDI Files (.mid)** and load a multi-track `.mid` song.
> 2. Switch between **`Smart 4-Track`** and **`Merge Roles`**, check **`Resulting T1–T4 Preview`**, and tap **`Import into Firmware`**.
> 3. Tweak `T1..T4` patches or add a `Skiff` / `Tessera` layer, then tap **`Export Pattern (.mid)`** → **`Share .mid…`** to bounce the updated arrangement straight into your desktop DAW!

---

Prev: [09 — Sound Lab, Vitalis & Fauna Live Workflow](09_sound_lab_vitalis_fauna_live_workflow.md) | [Manual Hub](../MANUAL.md) | Next: —
