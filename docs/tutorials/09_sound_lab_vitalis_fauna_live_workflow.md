# Tutorial 09 — Sound Lab, Custom Wavetables & Live Set Workflow

Prev: [08 — Workstation, Pads & Benchmark](08_workstation_controllers_pads_reset_benchmark.md) | [Manual Hub](../MANUAL.md) | Next: [10 — MIDI File Import & Export](10_midi_file_import_export_guide.md)

*From Night-Room Studio Setup to Live Set:* this hands-on walkthrough combines **FrankenLucca Studio's `Sound Lab` (`LAB`)**, custom **`#61 VITALIS`** wavetables, **`#62 FAUNA`**, **`#26 JUNO`** Dual-BBD layering, and glitch-free performance tools into a complete 10-minute music-making workflow.

---

## Step 1: Night-Room Studio Calibration (`Dark Slate` + `Display Tone`)

![Sound Lab JN-80 and Voice Controls](../images/tablet_sound_lab.png)

1. Confirm the green **`NATIVE MC`** badge at the top-left of **FrankenLucca Studio** so multi-core DSP headroom is ready for 4-track layering.
2. In Studio Settings, choose **`Dark Slate`** (or **`Warm Graphite` / `Nocturne Ash`**) for a low-eye-strain chassis.
3. Tap **`LAB`** (top-left) to open **`Sound Lab`**, then dial in your dark-room defaults under **`JN-80 / VOICE`**:
   - **LCD Tone:** Select **`Soft`** (or **`Night`** for dim stages) to match **`MENU > DISPLAY > TONE`** (`SOFT SLATE`).
   - **Takeover:** Switch from `JUMP` to **`JOIN`** so physical and touchscreen knobs never snap abruptly when changing tracks or scenes.
   - **Voice Alloc & Spread:** Select **`ACTIVE`** (or `STEAL`) and set **`Voice Spread`** around `35%` for wide stereo polyphony.

---

## Step 2: Paint Custom Wavetables in `Sound Lab` (`VITALIS WT`)

![Sound Lab VITALIS WT Editor](../images/tablet_vitalis_wt.png)
![Engine #61 VITALIS](../images/fw_vitalis.png)

1. Select **`T1`**, switch engine to **`#61 VITALIS`** (`< ENG | ENGINE | ENG >`), and open **`Sound Lab` → `VITALIS WT`**.
2. Set **`Edit Target`** to **`USR1`** and select frame **`F1`**.
3. **Sculpt Frame `F1`:** Use **`Wave Lines`** to draw an expressive asymmetric waveform directly with your finger, then tap **`Harmonics`** to balance overtones (`32/64` bars).
4. **Morph & Cross-Modulate:** Switch to **`F2`** and either draw a glassy contour or import an audio snippet via **`Audio → WT`** (`Blend`, `Pitch Splice`, or `Vocode`). Enable **`FM / RM Osc` (`FM` or `RM`)** and adjust **`Osc Mod Amt`** for crisp audio-rate shimmer.
5. Close `Sound Lab` and watch your custom wavetable animate on **`EDIT > VITALIS`** (`480×360`) as you sweep `FRAME`!

---

## Step 3: Layer `#62 FAUNA` + `#26 JUNO` Dual-BBD in `PARTS`

![Engine #62 FAUNA](../images/fw_fauna.png)

1. **Track `T2` (`#62 FAUNA`):**
   - Tap **`T2`**, select **`#62 FAUNA`**, and pick **`SONGBIRD`** (`DAWN WREN`) or **`CETACEAN`**.
   - Choose **`PLAY = TUNED`** so melodies track your keyboard chromatically (or flip to **`BIO-CALL`** for organic natural phrases between chords).
2. **Track `T3` (`#26 JUNO` Dual-BBD):**
   - Tap **`T3`**, select **`#26 JUNO`**, and open **`Sound Lab` → `JN-80 / VOICE`**.
   - Set **`Juno VCA = ENV`**, enable **`Juno Chorus = I+II`** (Dual-BBD stereo ensemble), and dial **`LFO Delay`** to ~40%.
3. **Stack in `HOME > PARTS`:**
   - Tap **`HOME`** → **`SELECT`** to `PARTS` and select **`LAYER` (`1+2+3`)** or **`SPLIT`** (`JUNO` bass left hand / `VITALIS + FAUNA` right hand).
   - Let the master **`-2 dBFS` Peak-Hold Limiter** glue all three tracks cleanly with zero digital clipping.

---

## Step 4: Glitch-Free Live Performance (`Q1–Q4`, `MANUAL`, `JOIN` & `Compare A/B`)

| Stage Action | Control | Why It Matters Live |
| --- | --- | --- |
| **Store & Recall 4 Scenes** | **`Q1–Q4`** in `Sound Lab` (long-press/`SAVE` to store) | Switch instant snapshots (`Q1` dry `VITALIS` → `Q2` `JUNO I+II` → `Q3` `FAUNA BIO-CALL` → `Q4` full drop). |
| **Jump-Free Knob Rides** | **`PARAM 8`** rings + **`JOIN`** catch arrows | See LFO/Envelope deltas at a glance and catch stored values smoothly without cutoff jumps. |
| **Snap Physical Panel** | **`MANUAL`** in `Sound Lab` | Immediately sync all 8 live panel knobs onto the active track (`param_manual_snapshot`). |
| **Risk-Free Filter/FX Drops** | **`CMP` (`Compare A/B`)** + **`RST`** / **`UNDO`** | Lock slot `A`, experiment boldly in `B` or `HOLD = FX`, and snap back cleanly on the downbeat. |

> **Try this right now (Live Drop Drill):**
> 1. Store your clean layered mix into **`Q1`** and a brighter `VITALIS` + `HOLD = FX` drop into **`Q2`**.
> 2. Tap **`CMP`** to lock slot `A`, push cutoff and `REVERB` throws in slot `B`, then tap **`CMP`** on beat 1 for an instant, glitch-free transition — or tap **`MANUAL`** to take full live hardware control!

---

Prev: [08 — Workstation, Pads & Benchmark](08_workstation_controllers_pads_reset_benchmark.md) | [Manual Hub](../MANUAL.md) | Next: [10 — MIDI File Import & Export](10_midi_file_import_export_guide.md)
