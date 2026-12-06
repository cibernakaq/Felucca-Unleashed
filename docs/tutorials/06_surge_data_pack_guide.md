# Tutorial 06 — Loading & Using the Surge XT Data Pack on FrankenLucca Studio (Android)

Prev: [05 — Hybrid Sequencer & Arp](05_hybrid_sequencer_arp_live.md) | [Manual Hub](../MANUAL.md) | Next: [07 — Flagship Sound Design](07_spectral_wavetables_physical_dark_engines.md)

**FrankenLucca Unleashed** ships with a complete external **`Surge Data Pack`** (`felucca_unleashed-surge_data_pack.zip` attached to Releases, or [`data_pack/`](../../data_pack/README.md) in this repository) containing:
- **611 compatible Surge XT Factory presets** organized into **`15` category `.u1p` (`ULB1`) banks** (`SX_BASSES`, `SX_BRASS`, `SX_CHORDS`, `SX_FX`, `SX_KEYS`, `SX_LEADS`, `SX_MPE`, `SX_PADS`, `SX_PERCUSSI`, `SX_PLUCKS`, `SX_POLYSYNT`, `SX_SEQUENCE`, `SX_SPLITS`, `SX_VOCODER`, `SX_WINDS`).
- **177 Surge XT `.wt` (`"vawt"`) multi-frame wavetables** compatible with `#49 DWAVE`.
- **4 starter Scala `.scl` + 2 `.kbm` microtunings** (`tunings/*.scl` + `432hz_a4.kbm`, `white_keys_7.kbm`) loaded automatically into `SCL > MICRO 61` (`K1` scale + `K4 KBM`).

> **Important Distinction:** **`120` curated Surge XT presets** are **already embedded** inside the firmware under **`#53 SURGE`**. Installing the Data Pack expands your **FrankenLucca Studio** shared storage with the **full 611-patch library + all 177 `.wt` wavetables**!

---

## 1. Where FrankenLucca Studio Maps `/data/` on Android (`fs1` Virtual Cart)

Under **FrankenLucca Studio** (`org.frankenlucca.studio`) `fs1` virtual storage, the Storage Access Framework (SAF) folder you pick on Android maps `/data/` to `RemoteFM1/data/frankenlucca_unleashed/` (and migrates legacy `/data/felucca_unleashed/` libraries):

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
2. **Extract `felucca_unleashed-surge_data_pack.zip`** onto your tablet, phone, or PC.
3. **Copy all files into your FrankenLucca Studio folders:**
   - Copy **`presets/*.u1p`** (`15` files) into `RemoteFM1/data/frankenlucca_unleashed/presets/`
   - Copy **`wavetables/*.wt`** (`177` files; up to `192` extended `.wt` slots fit in RAM) into `RemoteFM1/data/frankenlucca_unleashed/wavetables/`
   - Copy **`tunings/*.scl`** and **`tunings/*.kbm`** (`4` starter Scala tunings + `2` keyboard maps) into `RemoteFM1/data/frankenlucca_unleashed/tunings/`

---

## 3. Automatic Bulk Loading & Strict Deduplication (`fs1_sync`)

1. **Auto-Sync at Startup & Folder Changes:** As soon as FrankenLucca Unleashed boots (or detects new files in `/data/frankenlucca_unleashed/`), a **non-blocking background task** scans `wavetables/`, `presets/`, and `tunings/`.
2. **Zero Duplicates Guaranteed:**
   - Every `.wt` file is verified by **filename hash** and **waveform content hash** (`dwv_ext_import_dedup`) before loading into `#49 DWAVE` extended slots (`29..220`).
   - Every `.u1p` (`ULB1`) preset is checked by **preset signature** against both already-synced presets and the `120` presets built into `#53 SURGE`.
3. **Manual Rescan (`[SYNC ALL]`):** Go to **`SAVE > FILES`**, choose **`PRST`** or **`WTAB`**, highlight **`* [SYNC ALL]`**, and trigger **`LOAD`** (`ALREADY SYNCED` confirms everything is up to date).

---

## 4. Browsing All 611 Presets & 177 `.wt` Wavetables

### Playing Any of the 611 Synced Presets (`SAVE > FILES > PRST`)
1. Open **`SAVE > FILES`**, turn **`K2` (`TYPE`)** to **`PRST`**, and select **`* [ALL: N PRST]`** + **`LOAD`** (or pick a single `SX_*.u1p` bank).
2. Scroll with **`K1`** and press **`LOAD`** to apply engine, `E1..E8`, envelope, FX sends, `Twin Filter`, `FolderADAA`, `ENG B`, and `INSERT 1..3`. Save custom patches as `ULP1` `.u1p` files with **`SAVE`**.

### Playing All 177 Synced `.wt` Wavetables (`#49 DWAVE`)
1. Select **`#49 DWAVE`** on any track (`SAVE > PRESETS` or `< ENG | ENGINE | ENG >`).
2. Turn **`K1` (`TBL`)** on **`EDIT 1`** past the 26 factory tables (`0..25`) and 3 `USR1..USR3` slots (`26..28`): starting at **`29`**, all **177** synced `.wt` wavetables appear ready to sweep (`POS`), warp (`BEND`), and hard-sync (`SYNC`)!

> **Quick Check:** Open `SAVE > FILES > PRST` (`[ALL: N PRST]`), `EDIT 1 > TBL` on `#49 DWAVE` (`>= 29`), and `SCL > MICRO 61` to confirm all presets, wavetables, and tunings loaded cleanly.

---

Prev: [05 — Hybrid Sequencer & Arp](05_hybrid_sequencer_arp_live.md) | [Manual Hub](../MANUAL.md) | Next: [07 — Flagship Sound Design](07_spectral_wavetables_physical_dark_engines.md)
