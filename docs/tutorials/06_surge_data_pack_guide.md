# Tutorial 06 — Loading & Using the Surge XT Data Pack on FrankenLucca Studio (Android)

Starting in **`v0.33`** (with automatic bulk deduplication since **`v0.34`**, **Scala `.scl` microtunings in `v0.38+`**, **`/data/frankenlucca_unleashed/` storage migration in `v0.60`**, and **`.sfz` multi-sampling in `v0.70`**), **FrankenLucca Unleashed (`v0.70`)** ships with a complete external **`Surge Data Pack`** (`felucca_unleashed-surge_data_pack.zip` attached to Releases, or [`data_pack/`](../../data_pack/README.md) in this repository) containing:
- **611 compatible Surge XT Factory presets** organized into **`15` category `.u1p` (`ULB1`) banks** (`SX_BASSES`, `SX_BRASS`, `SX_CHORDS`, `SX_FX`, `SX_KEYS`, `SX_LEADS`, `SX_MPE`, `SX_PADS`, `SX_PERCUSSI`, `SX_PLUCKS`, `SX_POLYSYNT`, `SX_SEQUENCE`, `SX_SPLITS`, `SX_VOCODER`, `SX_WINDS`).
- **177 Surge XT `.wt` (`"vawt"`) multi-frame wavetables** compatible with `#49 DWAVE`.
- **4 starter Scala `.scl` + 2 `.kbm` microtunings** (`tunings/*.scl` + `432hz_a4.kbm`, `white_keys_7.kbm`) loaded automatically into `SCL > MICRO 61` (`K1` scale + `K4 KBM`).

> **Important Distinction:** **`120` curated Surge XT presets** (including the 92 audio-audited factory patches + `"SX ..."` showcases) are **already embedded** inside `frankenlucca_unleashed-0.70.rfm1` under **`#53 SURGE`**. Installing the Data Pack expands your **FrankenLucca Studio** shared storage with the **full 611-patch library + all 177 `.wt` wavetables**!

---

## 1. Where FrankenLucca Studio Maps `/data/` on Android

Under the **FrankenLucca Studio (`0.7.0+`, `org.frankenlucca.studio`, formerly Remote FM-1)** `fs1` virtual storage specification (`VIRTUAL-CARTS.md`), the shared Storage Access Framework (SAF) folder you pick on Android maps the core's `/data/` to `/data/frankenlucca_unleashed/` (and **automatically migrates** existing `/data/felucca_unleashed/` libraries from `v0.50` and earlier):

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

> **Legacy Upgrade Note:** If you previously installed presets, wavetables, tunings, or projects under `.../data/felucca_unleashed/`, FrankenLucca Studio `0.7.0+` preserves compatibility and migrates your `/data/felucca_unleashed/` files cleanly to `/data/frankenlucca_unleashed/`.

---

## 2. Step-by-Step Installation on Android

1. **Boot FrankenLucca Unleashed (`frankenlucca_unleashed-0.70.rfm1`) once inside FrankenLucca Studio (`0.7.0+` / `org.frankenlucca.studio` — [`RemoteFM1Android v0.7.0`](https://github.com/cibernakaq/RemoteFM1Android/releases/tag/v0.7.0)):**
   - Make sure you have granted FrankenLucca Studio your shared folder.
   - On first boot, FrankenLucca Unleashed **automatically creates** all 9 folders (`presets`, `wavetables`, `tunings`, `text`, `projects`, `patterns`, `songs`, `p600`, `samples`) inside `RemoteFM1/data/frankenlucca_unleashed/`.
2. **Extract `felucca_unleashed-surge_data_pack.zip`** from the latest Release onto your tablet, phone, or PC.
3. **Copy all files into your Android FrankenLucca Studio folders:**
   - Copy **`presets/*.u1p`** (`15` files) into:
     `RemoteFM1/data/frankenlucca_unleashed/presets/`
   - Copy **`wavetables/*.wt`** (up to `192` `.wt` files; all **`177`** fit at once in `v0.34+`!) into:
     `RemoteFM1/data/frankenlucca_unleashed/wavetables/`
   - Copy **`tunings/*.scl`** and **`tunings/*.kbm`** (`4` starter Scala tunings + `2` keyboard maps) into:
     `RemoteFM1/data/frankenlucca_unleashed/tunings/`

---

## 3. Automatic Bulk Loading & Strict Deduplication (`v0.34+`)

In **`v0.34+`** (with Scala `.scl` sync added in **`v0.38+`**), you do **not** need to load presets, wavetables, or tunings one by one:

1. **Auto-Sync at Startup & Folder Changes (`fs1_sync`):**
   - As soon as FrankenLucca Unleashed boots (or whenever FrankenLucca Studio detects newly copied files in `/data/frankenlucca_unleashed/`), a **non-blocking background task** automatically scans `/data/frankenlucca_unleashed/wavetables/`, `/data/frankenlucca_unleashed/presets/`, and `/data/frankenlucca_unleashed/tunings/`.
   - **Zero Duplicates Guaranteed:**
     - Every `.wt` file is checked by both **filename hash** and **waveform content hash** (`dwv_ext_import_dedup`) before importing into `#49 DWAVE` extended slots (`29..220`), so already-loaded wavetables are skipped cleanly without re-decoding or creating clones.
     - Every preset inside `.u1p` / `.u1p` (`ULB1`) banks is checked by **preset signature** (engine + normalized name + `E1..E8` + Filter2 + ADAA + Dual Engine `ENG B`) against both already-synced presets and the `120` presets built directly into `#53 SURGE`!
2. **Manual Rescan (`[SYNC ALL]`):**
   - If you add files while the app is open, go to **`SAVE > FILES`**, choose **`PRST`** or **`WTAB`**, highlight **`* [SYNC ALL]`** (or **`* [SYNC: N WT]`**), and trigger **`LOAD`**.
   - If no new files were added, Felucca reports **`ALREADY SYNCED`**; otherwise it imports only the newly discovered files (`SYNC+XXP +YYW`).

---

## 4. Browsing All Synced Presets & Wavetables

### Playing Any of the 611 Synced Presets (`SAVE > FILES > PRST`)
1. Open **`SAVE > FILES`**, turn **`K2` (`TYPE`)** to **`PRST`**.
2. Select Row **`* [ALL: N PRST]`** and press **`LOAD`** to open the entire unified preset library in RAM, **or** scroll down to open a specific bank file (e.g., `SX_LEADS.u1p`, `SX_BASSES.u1p`, `SX_PADS.u1p`).
3. Turn **`K1`** to scroll through the presets and press **`LOAD`** on any entry to apply its engine, `E1..E8`, envelope, FX sends, `Twin Filter`, `FolderADAA`, `ENG B`, and `INSERT 1..3` rack onto the current track.
4. Select **`< BACK`** at row `0` + **`LOAD`** to return to the file list.
5. You can also save your own sculpted track patches as standalone `80-byte` `ULP1` `.u1p` files with **`SAVE`**!

### Playing All 177 Synced `.wt` Wavetables (`#49 DWAVE`)
1. Select **`#49 DWAVE`** on any track (`SAVE > PRESETS` or holding `EDIT`).
2. Turn **`K1` (`TBL`)** on **`EDIT 1`** past the 26 factory tables (`0..25`) and 3 manual `USR1..USR3` slots (`26..28`): starting at **`29`**, all auto-synced Surge XT `.wt` wavetables appear with their real names (`B3WAVES`, `CHIME`, `CHOIR`, `VOX`, etc.) ready to sweep (`POS`), warp (`BEND`), and hard-sync (`SYNC`)!
