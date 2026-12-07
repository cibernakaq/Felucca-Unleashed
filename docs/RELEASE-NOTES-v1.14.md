# FrankenLucca Unleashed `v1.14` — Release Notes

**Release:** `v1.14` (`frankenlucca_unleashed-1.14.rfm1`, `NATIVE MC` Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`, `web/emu/` live browser WebAssembly workstation, native `VST3` / `CLAP` / `LV2` DAW builds, `tools/dsp2felucca.py`, `demo_sine.wasm`, `felucca_unleashed-surge_data_pack.zip`, and `felucca_unleashed-soundfont_pack.zip`)  
**Firmware `.rfm1` Size & SHA-256:** `4,540,348` bytes · `57b803cfb5b40339160ab2ffce3218e7b4f21f81591ec85cb0e5659cfc8f1c76`  
**Companion Data Pack 1 (Surge XT) Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Companion Data Pack 2 (SoundFont `CC0 1.0`) Size & SHA-256:** `6,296,075` bytes (`felucca_unleashed-soundfont_pack.zip`) · `8fe176e855cd961d6de24ff2689d306a8bd59365bfd3a1e7a26db48431bd5841`  
**User DSP Example Size & SHA-256:** `456` bytes (`demo_sine.wasm`) · `8d13e75c10eb9328dc24b617f36dc0120724452d52b63cdf67888b336af0add6`  
**Target Mobile Host:** **FrankenLucca Studio `v1.1.4+`** (`org.frankenlucca.studio`, `versionCode = 21`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v1.14`** introduces **Bidirectional Standard MIDI File (`.mid`) Import & Export** (`ul_midi_file.c/.h`, `FS1_KIND_MIDI /data/midi/`, `SAVE > FILES > MIDI`, and `ED_CRV op 125`), allowing `1`-track, `4`-track, and `7+`-track Type 0/1 `.mid` songs to import cleanly onto the 4-part workstation (`Smart 4-Track Fold`, `<= 4` voices/step chord thinning, Channel 10 → `#10 DRUM`, GM Program → Felucca engine mapping, and `>512`-step `SONG Chain` segmentation) and export Patterns (`[EXP TYPE1.MID]`) or full `SONG Chain`s (`[EXP SONG.MID]`) back to `.mid` with BPM, swing/nudge, and ratchets intact. Paired with **FrankenLucca Studio `1.1.4`**, players gain an interactive **`MIDI Files (.mid)`** planner, `ACTION_VIEW` `.mid`/`.midi` opening from Android file managers, SAF export, and Share sheet integration.

See the **[User Manual](MANUAL.md)**, **[Tutorial 10 — Bidirectional Standard MIDI File (`.mid`) Import & Export](tutorials/10_midi_file_import_export_guide.md)**, **[Live `480×360` WebAssembly Browser Workstation (`/demo/`)](https://cibernakaq.github.io/Felucca-Unleashed/demo/)**, and **[Online `#docs` Hub](https://cibernakaq.github.io/Felucca-Unleashed/#docs)** for complete guides.

---

## What's New in `v1.14`

### 1. Native Standard MIDI File (`.mid`) Parser, Smart 4-Track Importer & Exporter (`ul_midi_file.c`)
- **Zero-Allocation SMF Type 0 & Type 1 Parser:** Parses `.mid` / `.midi` headers, running status, tempo meta-events (`40..240` BPM), time signatures, program changes, and track/channel metadata inside static `.pool` working memory (`UL_SMF_MAX_TRK = 16`, `UL_SMF_MAX_EV = 4096`).
- **Smart Mapping Across `1`, `4`, and `7+` Tracks:**
  - **`1` Track:** Drops directly onto the active or target `T1..T4` track.
  - **`2–4` Tracks (`UL_SMF_STRAT_EXACT4` / `AUTO`):** Maps tracks `1..4` directly `1:1` into `T1..T4` while routing Channel 10 percussion to `#10 DRUM`.
  - **`7+` Tracks (`UL_SMF_STRAT_AUTO` / `MERGE_ROLE`):** Folds up to 16 virtual tracks by musical role (`Bass → T1`, `Chords → T2`, `Lead → T3`, `Drums → T4`), applies polyphony thinning (`<= 4` voices/step preserving root + top voice), maps GM programs to matched Felucca engines (`assign_engines`), and splits arrangements exceeding `512` steps into sequential pattern slots + `SONG Chain` (`split_long`).
- **Bidirectional Type 0 & Type 1 `.mid` Export:** Exports either the active Pattern (`scope = 0`) or full `SONG Chain` (`scope = 1`) at `480` PPQN with tempo, program hints, swing/nudge micro-timing, and `SF_RATCH` sub-step triggers (`UL_SMF_MAX_OUT_EV = 8192`).

### 2. Virtual Cart `FS1_KIND_MIDI` (`/data/midi/`) & `SAVE > FILES > MIDI`
- **10th Virtual Cart Category (`FS1_KIND_MIDI = 9` in `fs1_ul.c`):** Automatically initializes `/data/midi/` and recognizes `.mid` / `.midi` files in **`SAVE > FILES > MIDI`**.
- **LCD Import & Export Actions:** Selecting any `.mid` file runs `ul_smf_import` directly; selecting **`[EXP TYPE1.MID]`** exports the active Pattern (`MIDI_XX.mid`), selecting **`[EXP SONG.MID]`** exports the full `SONG Chain` (`SONG_XX.mid`), and pressing **`SAVE`** writes a named `.mid` file into `/data/midi/`.

### 3. `ED_CRV op 125` Chunked SysEx Bridge & Android `MIDI Files (.mid)` Studio
- **`ED_CRV op 125` (`cmd 99`):** Provides chunked 7-bit SysEx upload (`sub 0`, `128 KiB` `ul_smf_rx_buf`) with `strat`, `assign_engines`, `target_trk`, `quant_div`, `split_long`, and `clear_unused` parameters, plus chunked Pattern / `SONG Chain` `.mid` export (`sub 1`, `ul_smf_tx_buf` with CRC-32 verification).
- **Paired Studio `1.1.4` Workflow:** **FrankenLucca Studio `1.1.4`** (`versionCode = 21`) adds the **`MIDI Files (.mid)`** planner (`Smart 4-Track`, `Multi-Map`, `Merge Roles`, `Long Song (>512)`), live `Resulting T1–T4 Preview`, `ACTION_VIEW` `.mid`/`.midi` intent handling, and SAF/Share/`/data/midi/` export.

---

## Verification (`v1.14`)

- **C Host Test Suites (`27/27` Passed):** Full 27-suite verification including **`test_midi_file_smf.c` (`44/44` passed)** and **`test_all64_rms_audit.c` (`64` engines / `1,989` presets, `grand_avg_rms = 0.2058`, `0` silent engines, `0` NaN, `0` clipping)**.
- **Browser WebAssembly (`web/emu/`):** `build/emu/felucca.wasm` (`3,997,385` bytes), `emu_test.mjs`: `emu: all ok`.
- **Native DAW Plugins (`daw/`):** `ctest` `1/1 Passed` (`FrankenLucca.vst3` / `FrankenLucca.clap` / `frankenlucca.lv2`).

---

## Core Capability Summary (`v1.14`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** (`23 ms` soft steal, DC clamp, `STEAL`/`ACTIVE`, `VOICE SPREAD`) / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `R-RBN`, `RND-R`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **64 selectable** (`65` total incl. `#1 DIGITAL`) across `15 + 7 + 15 + 10 + 14 + 3` + `ENG B` Dual-Engine |
| **Built-In & Pack Presets** | **1,989 audited preset slots** across `64` engines (`grand_avg_rms = 0.2058`, `0` silent/NaN/clip) + **611** Surge XT `.u1p` + **19 CC0 `.sf2` + 3 `.sfz`** SoundFont banks + **177** `.wt` + **14** EN/ES `text/*.txt` + **4** `.scl` + **2** `.kbm` |
| **MIDI Files (`.mid`) & Virtual Cart** | **Bidirectional Type 0/1 `.mid` Import & Export** (`1/4/7+` tracks, `Smart 4-Track Fold`, `Long Song >512` -> `SONG Chain`, `SAVE > FILES > MIDI` `/data/midi/`, `ED_CRV op 125`) |
| **Browser & Mobile Host** | **Live `480×360` Wasm Demo (`/demo/`)** + **FrankenLucca Studio `1.1.4`** (`NATIVE MC` ARM64 + `.rfm1` + `MIDI Files (.mid)` + Launchkey MK4 RGB/OLED sync) |
| **Display Palettes & Themes** | **21** `UI_PALETTES` (`FREAK` default, `LEVIA`, `TITAN`, `SOFT SLATE`) + `FULL` / `SOFT` / `NIGHT` Display Tone |
| **Insert FX / Twin Filter / Reverbs** | **50** Insert FX (`CONVL`, `MBSPLT`, `NNTUBE`, `USER`, etc.) / **19** Twin Filter modes + **`DRAW FLT`** 16-band EQ / **17** stereo Reverbs + `RE-201` Echo |
| **Modulation & Sequencing** | **40-slot `SMAT 40`** (`PATHX`, `PATHY`, `CHAOS`), `LORENZ`/`ROSSLER`/`PATH 2D`, `PERLIN`, `512`-step `Skiff` + `13` `Tessera` generators + **`SCENE MATRIX 4×4`** |
| **Runtime, DSP ABI & DAW** | **`NATIVE MC` ARM64 + `.rfm1`**, **`#63 USER DSP` + `dsp2felucca.py` `.wasm`**, **`ED_CRV 106 / 112–125`**, **`VST3` / `CLAP` / `LV2`** |
