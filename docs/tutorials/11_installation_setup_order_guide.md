# Tutorial 11 — Ordered Installation, Hardware Specs & Setup Guide

Prev: [10 — Bidirectional Standard MIDI File (`.mid`) Import & Export](10_midi_file_import_export_guide.md) | [Manual Hub](../MANUAL.md) | Next: [12 — 20-Band Vocoder (`MIC`, `WAV/MP3/FLAC/OGG`, Inter-Track)](12_vocoder_wav_mp3_mic_sidechain_guide.md)

*Follow these hardware guidelines and five ordered steps to install **FrankenLucca Studio `2.2.1`** and **FrankenLucca Unleashed `v2.21`** cleanly on your Android tablet without missed sound packs or audio dropouts.*

---

## Verified Android Tablet Specifications

**FrankenLucca Studio** executes a 32-voice, 4-part `float32` native C/C++ synthesis engine (`2× HIIR` oversampling, `44.1 kHz` FDN8 reverb, `RTNeural`, `Signalsmith`, and `20-Band Vocoder`) directly on your tablet's `arm64-v8a` CPU.

| Tier | Minimum (Light Sketches) | Recommended (Full 32-Voice Workstation) |
| --- | --- | --- |
| **OS / ABI** | `Android 10` (`API 29`), `64-bit arm64-v8a` | `Android 13+` (`API 33+`, ADPF `PerformanceHint`), `arm64-v8a` |
| **Processor** | Octa-core `arm64` (mid-range 2.0 GHz+) | Snapdragon `8` series / flagship 8-core (e.g. ref tablet `OPD2514` `SM8850P`, `10–14%` load) |
| **RAM** | `4 GB` (`Shared` driver, `4–6` buffer bursts) | `8–12 GB+` (`Exclusive` AAudio MMAP, `2–3` buffer bursts) |
| **Controllers & I/O** | Touchscreen (`KEYS / PADS / SKIFF`) or BLE MIDI | 3+ oct USB-C OTG / BLE MIDI keyboard + wired headphones / audio interface |

> **Pre-Gig Tip:** Run **Settings › Diagnostics › Tablet Stress Benchmark** and enable **Live Concert Mode** in **Settings › MIDI & audio** to verify `0` xruns before performing live.

---

## Why the Installation Order Matters

1. **Install the Signed Release APK first** (**`FrankenLuccaStudio-2.2.1.apk`**) — it already embeds the native **`v2.21` `NATIVE MC`** core (`libfm1core_frankenlucca.so`), so no external `.rfm1` firmware download is needed.
2. **Mount your Data Folder second** — lets Virtual Cart `fs1` create all 10 `/data/` subdirectories cleanly on shared storage.
3. **Copy Data Pack 1 (Surge XT) & Data Pack 2 (SoundFont CC0) third and fourth** — drops `.u1p`, `.wt`, `.scl`, `.txt`, `.sf2`, and `.sfz` libraries into ready folders so **`FS1`** indexes everything immediately.

---

## Step 1 — Install `FrankenLuccaStudio-2.2.1.apk`

1. Download **`FrankenLuccaStudio-2.2.1.apk`** from [FrankenLucca Studio Releases](https://github.com/cibernakaq/FrankenLucca-Studio/releases).
2. Allow **Install unknown apps** for your browser/file manager if Android prompts.
3. **Samsung tablets:** Temporarily turn off **Settings › Security and privacy › Auto Blocker**, install the APK, then turn Auto Blocker back on.
4. Launch **FrankenLucca Studio**. **`NATIVE MC`** boots straight into a curated showcase preset across all **67** engines (`#65 PULSAR`, `#66 SCANNED`, `#67 NEURAL`, `#56 VA PRO`, `#61 VITALIS`, `#62 FAUNA`, `#64 NOISE PRO`, etc.).

> **Side-by-Side Safe:** `org.frankenlucca.studio` installs independently alongside upstream `com.quixotic7.remotefm1`.

---

## Step 2 — Mount Your Data Folder (`RemoteFM1/data/frankenlucca_unleashed/`)

1. Open the top sheet and tap **Settings › Your data › Folder for backups…** (or **Core › Data folder (RemoteFM1/)**).
2. Select or create a shared folder such as **`/Documents/felucca_unleashed/`**. The core initializes:
   ```text
   <Selected_Folder>/RemoteFM1/data/frankenlucca_unleashed/
     ├── presets/      <-- Data Pack 1: 15 SX_*.u1p banks (611 patches)
     ├── wavetables/   <-- Data Pack 1: 177 .wt files (#49 DWAVE)
     ├── tunings/      <-- Data Pack 1: 4 .scl + 2 .kbm microtunings
     ├── soundfonts/   <-- Data Pack 2: 19 CC0 .sf2 banks + optional gm_default.sf2
     ├── samples/      <-- Data Pack 2: .sfz + .wav banks + user .wav samples
     ├── vocoder/      <-- Optional .wav / .mp3 / .flac / .ogg modulator clips
     ├── text/         <-- Data Pack 1: 14 EN/ES singing lyric .txt files
     └── midi/  projects/  patterns/  songs/  p600/
   ```
3. *(DAW / Linux SBC Users)* Desktop (`VST3` / `CLAP` / `LV2`) and ARM64 SBC binaries ship inside **`FrankenLucca-Unleashed-v2.21-native-daw-bundle.zip`** on [FrankenLucca Releases](https://github.com/cibernakaq/FrankenLucca/releases).

---

## Step 3 — Copy Data Pack 1 & Data Pack 2

Extract both ZIPs from [FrankenLucca Releases](https://github.com/cibernakaq/FrankenLucca/releases) into `RemoteFM1/data/frankenlucca_unleashed/`:
- **`felucca_unleashed-surge_data_pack.zip`**: `presets/*.u1p` (`611` Surge XT patches), `wavetables/*.wt` (`177` tables), `text/*.txt` (`14` EN/ES lyrics), `tunings/*.scl` (`6` microtunings).
- **`felucca_unleashed-soundfont_pack.zip`**: `soundfonts/*.sf2` (`19` CC0 banks) and `samples/*` (`GrandPiano.sfz`, `ChamberStrings.sfz`, `Ocarina.sfz` + `.wav`).
- *(Optional `gm_default.sf2`)* Copy any preferred General MIDI `.sf2` bank into `/data/soundfonts/gm_default.sf2` to power multi-track **`4 Synth + GM Bus`** `.mid` imports.

---

## Step 4 — 60-Second Verification & Spanish Summary (`Resumen Rápido ES`)

1. **Audio, Mic & Concert Settings:** Open **Settings › MIDI & audio**, confirm **Audio driver (`Exclusive` default)** and test **Buffer bursts (`2` default)** or **Live Concert Mode**.
2. **Data Packs Rescan:** Press **`SAVE > FILES`**, set **`K2` (`TYPE`)** to **`PRST`**, and trigger **`* [SYNC ALL]`**; confirm **`#53 SURGE`** (`SX_*`) and **`#12 SAMPLE`** preset `12` (`CNCRT GRND`) sound cleanly.
3. **Vocoder Protection:** Try **`FX > VOCODER`** (`MOD = EXT`) safely even without a microphone—dry audio never mutes (`EXT(DRY)` passthrough fail-safe).

> **Resumen en Español:** Instala primero `FrankenLuccaStudio-2.2.1.apk` (Android `10+` `arm64-v8a`; recomendado `Android 13+`, `8–12 GB RAM`, CPU Snapdragon serie 8), monta tu carpeta en `/Documents/felucca_unleashed/`, copia los dos Data Packs (`surge_data_pack` y `soundfont_pack`), activa **Audio driver: Exclusive** (`2` bursts) o **Live Concert Mode** en **Settings › MIDI & audio**, y verifica todo con **Tablet Stress Benchmark**.

---

Prev: [10 — Bidirectional Standard MIDI File (`.mid`) Import & Export](10_midi_file_import_export_guide.md) | [Manual Hub](../MANUAL.md) | Next: [12 — 20-Band Vocoder (`MIC`, `WAV/MP3/FLAC/OGG`, Inter-Track)](12_vocoder_wav_mp3_mic_sidechain_guide.md)
