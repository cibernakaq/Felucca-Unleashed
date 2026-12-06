# Tutorial 06 — Loading & Using the Surge XT Data Pack on FrankenLucca Studio (Android)

**FrankenLucca Unleashed** ships with a complete external **`Surge Data Pack`** (`felucca_unleashed-surge_data_pack.zip` attached to Releases, or [`data_pack/`](../../data_pack/README.md) in this repository) containing:
- **611 compatible Surge XT Factory presets** organized into **`15` category `.u1p` (`ULB1`) banks** (`SX_BASSES`, `SX_BRASS`, `SX_CHORDS`, `SX_FX`, `SX_KEYS`, `SX_LEADS`, `SX_MPE`, `SX_PADS`, `SX_PERCUSSI`, `SX_PLUCKS`, `SX_POLYSYNT`, `SX_SEQUENCE`, `SX_SPLITS`, `SX_VOCODER`, `SX_WINDS`).
- **177 Surge XT `.wt` (`"vawt"`) multi-frame wavetables** compatible with `#49 DWAVE`.
- **4 starter Scala `.scl` + 2 `.kbm` microtunings** (`tunings/*.scl` + `432hz_a4.kbm`, `white_keys_7.kbm`) loaded automatically into `SCL > MICRO 61` (`K1` scale + `K4 KBM`).

> **Important Distinction:** **`120` curated Surge XT presets** (including 92 audio-audited factory patches + `"SX ..."` showcases) are **already embedded** inside the firmware under **`#53 SURGE`**. Installing the Data Pack expands your **FrankenLucca Studio** shared storage with the **full 611-patch library + all 177 `.wt` wavetables**!

---

## 1. Where FrankenLucca Studio Maps `/data/` on Android (`fs1` Virtual Cart)

Under **FrankenLucca Studio** (`org.frankenlucca.studio`) `fs1` virtual storage, the Storage Access Framework (SAF) folder you pick on Android maps `/data/` to `RemoteFM1/data/frankenlucca_unleashed/` (and automatically migrates legacy `/data/felucca_unleashed/` libraries):

```text
<Your_Selected_Android_Folder>/RemoteFM1/data/frankenlucca_unleashed/
  ├── presets/      <-- Copy all 15 SX_*.u1p banks here
  ├── wavetables/   <-- Copy all 177 .wt files here
  ├── tunings/      <-- Copy the 4 starter Scala .scl + 2 .kbm tunings here
  ├── text/         <-- User .txt singing phrases for #54 VOX SING
  ├── projects/     <-- Saved .f11 projects
  ├── patterns/     <-- Saved .fpt patterns
  ├── songs/        <-- Saved .fsg song chains
  ├── p600/         <-- Prophet-600 .syx patches
  └── samples/      <-- User .wav samples & .sfz instruments for #50 GRNSM (USR1..USR4 / SFZ1)
```

---

## 2. Step-by-Step Installation on Android

1. **Boot FrankenLucca Unleashed once inside FrankenLucca Studio (`org.frankenlucca.studio`):**
   - Grant FrankenLucca Studio access to your shared folder (`Documents/felucca_unleashed` or your chosen SAF root).
   - On first boot, FrankenLucca Unleashed **automatically creates** all 9 directories (`presets`, `wavetables`, `tunings`, `text`, `projects`, `patterns`, `songs`, `p600`, `samples`) inside `RemoteFM1/data/frankenlucca_unleashed/`.
2. **Extract `felucca_unleashed-surge_data_pack.zip`** from the Release onto your tablet, phone, or PC.
3. **Copy all files into your FrankenLucca Studio folders:**
   - Copy **`presets/*.u1p`** (`15` files) into `RemoteFM1/data/frankenlucca_unleashed/presets/`
   - Copy **`wavetables/*.wt`** (`177` files; up to `192` extended `.wt` slots fit in RAM) into `RemoteFM1/data/frankenlucca_unleashed/wavetables/`
   - Copy **`tunings/*.scl`** and **`tunings/*.kbm`** (`4` starter Scala tunings + `2` keyboard maps) into `RemoteFM1/data/frankenlucca_unleashed/tunings/`

---

## 3. Automatic Bulk Loading & Strict Deduplication

You do **not** need to load presets, wavetables, or tunings one by one:

1. **Auto-Sync at Startup & Folder Changes (`fs1_sync`):**
   - As soon as FrankenLucca Unleashed boots (or whenever FrankenLucca Studio detects newly copied files in `/data/frankenlucca_unleashed/`), a **non-blocking background task** automatically scans `/data/frankenlucca_unleashed/wavetables/`, `/data/frankenlucca_unleashed/presets/`, and `/data/frankenlucca_unleashed/tunings/`.
   - **Zero Duplicates Guaranteed:**
     - Every `.wt` file is checked by both **filename hash** and **waveform content hash** (`dwv_ext_import_dedup`) before importing into `#49 DWAVE` extended slots (`29..220`), so already-loaded wavetables are skipped cleanly without re-decoding or creating clones.
     - Every preset inside `.u1p` (`ULB1`) banks is checked by **preset signature** (engine + normalized name + `E1..E8` + Filter2 + ADAA + Dual Engine `ENG B`) against both already-synced presets and the `120` presets built directly into `#53 SURGE`.
2. **Manual Rescan (`[SYNC ALL]`):**
   - If you add files while the app is open, go to **`SAVE > FILES`**, choose **`PRST`** or **`WTAB`**, highlight **`* [SYNC ALL]`** (or **`* [SYNC: N WT]`**), and trigger **`LOAD`**.
   - If no new files were added, the firmware reports **`ALREADY SYNCED`**; otherwise it imports only newly discovered files (`SYNC+XXP +YYW`).

---

## 4. Browsing All Synced Presets & Wavetables

### Playing Any of the 611 Synced Presets (`SAVE > FILES > PRST`)
1. Open **`SAVE > FILES`**, turn **`K2` (`TYPE`)** to **`PRST`**.
2. Select Row **`* [ALL: N PRST]`** and press **`LOAD`** to open the entire unified preset library in RAM, **or** scroll down to open a specific bank file (`SX_LEADS.u1p`, `SX_BASSES.u1p`, `SX_PADS.u1p`, etc.).
3. Turn **`K1`** to scroll through presets and press **`LOAD`** on any entry to apply its engine, `E1..E8`, envelope, FX sends, `Twin Filter`, `FolderADAA`, `ENG B`, and `INSERT 1..3` rack onto the active track.
4. Select **`< BACK`** at row `0` + **`LOAD`** to return to the file list. You can also save your own patches as standalone `80-byte` `ULP1` `.u1p` files with **`SAVE`**.

### Playing All 177 Synced `.wt` Wavetables (`#49 DWAVE`)
1. Select **`#49 DWAVE`** on any track (`SAVE > PRESETS` or `HOLD + EDIT`).
2. Turn **`K1` (`TBL`)** on **`EDIT 1`** past the 26 factory tables (`0..25`) and 3 manual `USR1..USR3` slots (`26..28`): starting at **`29`**, all auto-synced Surge XT `.wt` wavetables appear with their real names (`B3WAVES`, `CHIME`, `CHOIR`, `VOX`, etc.) ready to sweep (`POS`), warp (`BEND`), and hard-sync (`SYNC`)!
