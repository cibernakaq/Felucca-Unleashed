# Tutorial 11 — Ordered Installation & Setup Guide

Prev: [10 — Bidirectional Standard MIDI File (`.mid`) Import & Export](10_midi_file_import_export_guide.md) | [Manual Hub](../MANUAL.md) | Next: —

*Follow these five steps in exact order to set up **FrankenLucca Studio `2.0.0`** and **FrankenLucca Unleashed `v2.00`** on Android cleanly on the first pass.*

---

## Why the Order Matters

Installing in sequence avoids permission prompts, missing-directory errors, and unindexed sound packs:
1. **APK first** installs **FrankenLucca Studio `2.0.0`**, which directly embeds the **`v2.00` `NATIVE MC`** ARM64 `float32` engine (`libfm1core_frankenlucca.so` — no external `.rfm1` file needed).
2. **Mounting the Data Folder second** lets the core initialize all 10 Virtual Cart `/data/` folders cleanly on storage.
3. **Data Pack 1 & Data Pack 2 third and fourth** drop `.u1p`, `.wt`, `.scl`, `.txt`, `.sf2`, and `.sfz` libraries straight into initialized paths so `fs1_sync` indexes everything on first scan.

---

## Step 1 — Install `FrankenLuccaStudio-<ver>.apk` (`Android 10+`, `arm64-v8a`)

1. Download **`FrankenLuccaStudio-<ver>.apk`** from the [FrankenLucca Studio Releases](https://github.com/cibernakaq/RemoteFM1Android/releases) page.
2. When prompted, allow your browser or file manager under **Settings › Apps › Special app access › Install unknown apps**.
3. **Samsung devices:** Temporarily turn off **Auto Blocker** (**Settings › Security and privacy › Auto Blocker**), install the APK, then turn Auto Blocker back on.
4. Launch **FrankenLucca Studio**. The bundled **`NATIVE MC`** multi-core ARM64 core boots immediately with all 64 synthesis engines ready.

> **Side-by-Side Safe:** FrankenLucca Studio uses `org.frankenlucca.studio`, so it installs cleanly alongside upstream RemoteFM1 without overwriting anything.

---

## Step 2 — Mount Your Data Folder (`RemoteFM1/data/frankenlucca_unleashed/`)

1. Pull down the top sheet handle and open **Controls / Settings › Your data › Folder for backups…** (or **Core › Data folder (RemoteFM1/) › Pick your data folder (RemoteFM1/)…**).
2. Create or select a shared folder such as **`/Documents/felucca_unleashed/`**. FrankenLucca Studio initializes **`RemoteFM1/data/frankenlucca_unleashed/`** with its 10 Virtual Cart subdirectories:
   ```text
   <Selected_Folder>/RemoteFM1/data/frankenlucca_unleashed/
     ├── presets/      <-- Data Pack 1: 15 SX_*.u1p banks + user patches
     ├── wavetables/   <-- Data Pack 1: 177 .wt files (#49 DWAVE)
     ├── tunings/      <-- Data Pack 1: 4 .scl + 2 .kbm tunings
     ├── soundfonts/   <-- Data Pack 2: 19 CC0 .sf2 banks + optional gm_default.sf2
     ├── samples/      <-- Data Pack 2: 3 .sfz + .wav banks + user .wav samples
     ├── text/         <-- Data Pack 1: 14 EN/ES .txt lyrics (#54 VOX SING)
     ├── midi/         <-- Standard MIDI Files (.mid / .midi)
     └── projects/  patterns/  songs/  p600/
   ```
3. *(Optional DAW / 2027+ SBC Users)* Desktop (`VST3` / `CLAP` / `LV2`) and Linux `aarch64` SBC builds live in **`FrankenLucca-Unleashed-v<ver>-native-daw-bundle.zip`** on [Felucca-Unleashed Releases](https://github.com/cibernakaq/Felucca-Unleashed/releases).

---

## Step 3 — Install Data Pack 1: Surge XT (`felucca_unleashed-surge_data_pack.zip`)

Extract `felucca_unleashed-surge_data_pack.zip` and copy its folders into `RemoteFM1/data/frankenlucca_unleashed/` (also mirrored under `/sdcard/Documents/felucca_unleashed/`):

| Archive Folder | Target `/data/` Directory | Contents Unlocked |
| --- | --- | --- |
| `presets/*.u1p` | `/data/presets/` | **15** Surge XT banks (**611** presets) |
| `wavetables/*.wt` | `/data/wavetables/` | **177** multi-frame `.wt` wavetables (`#49 DWAVE`) |
| `text/*.txt` | `/data/text/` | **14** bilingual EN/ES singing lyric presets (`#54 VOX SING`) |
| `tunings/*.scl`, `*.kbm` | `/data/tunings/` | **4** Scala `.scl` + **2** `.kbm` microtunings (`SCL > MICRO 61`) |

---

## Step 4 — Install Data Pack 2: SoundFont `CC0 1.0` (`felucca_unleashed-soundfont_pack.zip`) + Optional `gm_default.sf2`

1. Extract `felucca_unleashed-soundfont_pack.zip` and copy:
   - **`soundfonts/*.sf2`** (`19` CC0 SoundFont 2.04 banks) → **`/data/soundfonts/`**
   - **`samples/*`** (`GrandPiano.sfz`, `ChamberStrings.sfz`, `Ocarina.sfz` + `.wav` audio) → **`/data/samples/`**
2. *(Optional — Rich Custom 16-Channel GM Backing Bus)* If you import multi-track `.mid` songs using **`4 Synth + GM Bus`** (`Hybrid 4 Synth + 12 GM Bus`), place your preferred full General MIDI SoundFont named **`gm_default.sf2`** inside **`/data/soundfonts/`**. When `gm_default.sf2` is absent, the 16-channel GM Backing Bus automatically pairs Data Pack 2 `.sf2` banks with built-in CC0 fallbacks.

---

## Step 5 — 60-Second Verification Checklist

Run through these four quick checks before your first session:

1. **Audio & MIDI Controller:** Open **MIDI & audio**, confirm **Audio output** is active, and verify your USB or Bluetooth MIDI keyboard under **Connected Controller Profile** (plus **Launchkey MK4 LEDs & OLED** if using a Launchkey MK4).
2. **`#53 SURGE` & Data Pack 1:** Press **`SAVE > FILES`**, set **`K2` (`TYPE`)** to **`PRST`**, and load **`* [SYNC ALL]`** (or **`* [ALL: N PRST]`**) to confirm Surge XT banks and `.wt` wavetables (`#49 DWAVE` slots `>= 29`) are indexed.
3. **`#12 SAMPLE` (`SAMPLE PRO`) & Data Pack 2:** Select **`#12 SAMPLE`** and pick preset **`12` (`CNCRT GRND`)** — confirm the SoundFont auto-loads cleanly from `/data/soundfonts/`.
4. **`#61 VITALIS` & `.mid` Import:** Switch to **`#61 VITALIS`** to verify wavetable morphing, then open **Controls › MIDI Files (.mid)** and load any `.mid` song using **`Smart 4-Track`** or **`4 Synth + GM Bus`**.

---

## Troubleshooting Quick Fixes

| Symptom | Cause & Fix |
| --- | --- |
| **APK blocked on Samsung tablet** | Temporarily turn off **Settings › Security and privacy › Auto Blocker**, install `FrankenLuccaStudio-<ver>.apk`, then re-enable Auto Blocker. |
| **`NO /data FOLDER` in `SAVE > FILES`** | Mount your shared folder in **Settings › Your data › Folder for backups…** (or **Firmware › Data folder (RemoteFM1/)**). |
| **New `.u1p` / `.wt` files not visible** | Open **`SAVE > FILES > PRST`**, highlight **`* [SYNC ALL]`**, and press **`LOAD`** to trigger an immediate rescan. |
| **Multi-track `.mid` uses fallback tones** | Copy Data Pack 2 `.sf2` banks—and optionally **`gm_default.sf2`**—into `/data/soundfonts/`, then re-import with **`4 Synth + GM Bus`**. |

---

Prev: [10 — Bidirectional Standard MIDI File (`.mid`) Import & Export](10_midi_file_import_export_guide.md) | [Manual Hub](../MANUAL.md) | Next: —
