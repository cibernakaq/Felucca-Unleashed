# Sound Design Cookbook — Vol 1B: VA Bass, Acid & Supers (`7` Engines)

Prev: [Vol 1A — VA Polysynths](01a_va_polysynths_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 2 — FM, PD & Organ](02_fm_pd_organ_cookbook.md)

Seven punchy, growling, and cinematic VA engines built for sub weight, 303 squelch, expressive dual-channel brass, and unison walls (`SEM`, `HADES`, `CS80`, `ACID`, `BS-MONO`, `SUPER`, `TRIO`).

| Engine | Poly | Signature Character | Deep Highlights |
| --- | --- | --- | --- |
| **`#41 SEM`** | 32 | Caravel Oberheim SEM dual-BLEP osc | Continuous `STATE` (`LP ↔ Notch ↔ HP`) SVF, `VINT` |
| **`#42 HADES`** | 32 | Caravel Dreadbox Hades + `-1/-2` divider subs | 3-pole 18 dB/oct LP + `120 Hz` `BODY` shelf + `DRV` |
| **`#18 CS80`** | 16 | Dual-channel CS-80 series `HPF` + `LPF` | `II FT` (`16'..2'`) + `RING` mod, 14 presets |
| **`#28 ACID`** | 1 | Monophonic TB-303 diode ladder bassline | `ACC`, `DRV`, `SLD` + `TB3PO` generator |
| **`#59 BS-MONO`** | 8 | Dual PolyBLEP DCO + **`K-WASUB`** + `FLT FM` | 12/24 dB OTA/Diode overdrive + tempo `LFO GRD` |
| **`#20 SUPER`** | 32 | 7-saw JP-style superwave stack | `SDTN`, `DRFT`, `SUB`, `FTYP` (`LP12`/`LP24`/`BP`/`HP`) |
| **`#6 TRIO`** | 32 | Triple-oscillator unison chord & lead | 16 waves (`SYNC3`, `RING3`) + `INT2`/`INT3` intervals |

---

## 1. `#41 SEM` — Oberheim State-Variable Synth (32v)
**`EDIT 1:`** `OSC1`, `OSC2`, `DTN`, `MIX` | **`EDIT 2:`** `CUT`, `RES`, `STATE`, `VINT`

- 🌱 **Simple (Liquid Notch Pad):** Load **`NOTCH PAD`**; sweep `STATE` smoothly between `LP` and `Notch` while keeping `DTN = 12 ct` and `VINT = 32%`.
- 🎛️ **Moderate (Expressive Horn Lead):** Load **`SEM BRASS`**; map `LFO` (`PERLIN`) → `STATE` and `ENV 2 → CUT`, add `INSERT 1: JUNO (I)` + `DLY 2 (A+PP)` + `HALL`.
- 🚀 **Complex (K35 + Audio-Rate Tides):** Load **`UL SM SHP`**; enable `TIDES 2 = AUDI` (`AUDIO FM`), engage `FolderADAA: FOLD`, add `INSERT 2: OTT`, and animate via `MOD 40: MSEG → E7`.

## 2. `#42 HADES` — Dual-Sub Bass Monster (32v)
**`EDIT 1:`** `WAVE`, `PW`, `SUB1`, `SUB2` | **`EDIT 2:`** `CUT`, `RES`, `DRV`, `BODY`

- 🌱 **Simple (Subterranean Weight):** Load **`DEEP SUB`**; blend `SUB1 = 80%`, `SUB2 = 45%`, and dial `BODY` (`120 Hz` shelf) to taste for clean chest punch.
- 🎛️ **Moderate (Driven Acid Pluck):** Load **`RESO BASS`**; raise `DRV` to `64%`, set short `ENV DEC = 38`, insert `INSERT 1: TDRV` + `INSERT 2: SCMP` (`CLK` duck), keep `REV` dry.
- 🚀 **Complex (Dual-Filter FilterFM Bass):** Load **`UL SUBAD`**; pair `ENG B: SAWS` (`FLTFM`, `XMOD 54%`), set `TWIN FLT: K35` + `AUDIO FM: OSC`, and sequence slides in `SEQ > STEP`.

## 3. `#18 CS80` — Dual-Channel Expressive Poly (16v)
**`EDIT 1:`** `I`, `II`, `II FT`, `MIX` | **`EDIT 2:`** `HPF`, `LPF`, `RES`, `RING`

- 🌱 **Simple (Vangelis Brass Swell):** Load **`CS BRASS`** (or **`CS BLADE`**); balance `HPF` vs `LPF`, set `II FT = 8'`, and hold lush minor-9th chords.
- 🎛️ **Moderate (Aftertouch Sci-Fi Ring):** Load **`CS BLADE`**; route `AFTT → LPF` and `MODW → RING`, send heavy `REV` into `CLD:SP` or `FDN8` reverb with `LOCUT`.
- 🚀 **Complex (MSEG Blade Cathedral):** Load **`UL MSEG CS`**; shape the 8-node loopable `MSEG` → `CUT2` (`TWIN FLT: OBX24`), add `INSERT 1: WARPS` + `ORBIT360`, and engage `AFTER`.

## 4. `#28 ACID` — Monophonic 303 Diode Bassline (1v)
**`EDIT 1:`** `CUT`, `RESO`, `ENV`, `DEC` | **`EDIT 2:`** `ACC`, `WAVE`, `DRV`, `SLD`

- 🌱 **Simple (Classic 303 Squelch):** Load **`ACID LINE`**; set `WAVE = SAW`, raise `RESO = 84%` and `ENV = 76%`, then play staccato + legato notes to trigger `SLD`.
- 🎛️ **Moderate (Overdriven Warehouse Rave):** Load **`ACID RAGE`**; switch `WAVE = SQR R`, push `DRV = 72%` and `ACC = 90%`, insert `TAPE+` → `SCMP`, and send to `DLY (1/8D)`.
- 🚀 **Complex (TB-3PO Generative Acid):** Open `SEQ > GEN` (`TB3PO`), lock `NOTE LOCK` accents per pitch class, route `TWIN FLT: DIODE` (`PARA`), and automate `CUT` on `TAPE MOT`.

## 5. `#59 BS-MONO` — Dual DCO + `K-WASUB` (8v)
**`EDIT 1:`** `WAVE`, `DET/O2`, `SUB`, `FLT FM` | **`EDIT 2:`** `CUT`, `RES`, `ACID/OD`, `LFO GRD`

- 🌱 **Simple (Neuro Reese Bass):** Load **`REESE 98`**; pick `SUB = -1 SIN`, nudge `DET/O2 = +14`, and add subtle `FLT FM` (`18%`) for gritty movement.
- 🎛️ **Moderate (Tempo-Locked Wobble):** Load **`WOB 1/8`**; sweep `LFO GRD` (`1/8` → `1/16` / triplets) with `ACID/OD = 54%`, insert `OTT` + `MAXM`, and add `MASTER: BMONO`.
- 🚀 **Complex (Paraphonic Acid Stack):** Load **`RAVE 303`**; switch `VOICE = POLY` (8v paraphonic), layer `ENG B: FM2` (`XFM`), map `MOD 40: VEL → E4 (FLT FM)`, and trigger `HOLD = FX` `REPEAT 1/16`.

## 6. `#20 SUPER` — 7-Saw Superwave Stack (32v)
**`EDIT 1:`** `SUPR`, `SDTN`, `MIX`, `DRFT` | **`EDIT 2:`** `SUB`, `CUT`, `RES`, `FTYP`

- 🌱 **Simple (Wide Anthem Supersaw):** Load **`SUPER LEAD`**; max `SUPR = 6`, set `SDTN = 38%`, `DRFT = 18%`, and `FTYP = LP24`.
- 🎛️ **Moderate (Sidechained Trance Pad):** Load **`SUPER PAD`**; add `SUB = 48%`, insert `INSERT 1: JUNO (I+II)` + `INSERT 2: SCMP` (`CLK`), and send to `DLY 2 (PING)` + `SHIMR`.
- 🚀 **Complex (XFM Dual-Engine Hoover):** Load **`UL XFM SP`**; pair `ENG B: FM2` (`XFM`), add `INSERT 2: APAN` + `INSERT 3: OTT`, and sweep 4 corners on `WAYPNTS`.

## 7. `#6 TRIO` — 3-Oscillator Unison Chord / Lead (32v)
**`EDIT 1:`** `WAVE`, `INT2`, `INT3`, `DTN` | **`EDIT 2:`** `MODE`, `CUT`, `RES`, `PW`

- 🌱 **Simple (Instant Minor Chord Stab):** Load **`FAT BASS`**; set `WAVE = SAW3`, `INT2 = +3 st`, `INT3 = +7 st`, and `DTN = 10 ct` for single-finger house stabs.
- 🎛️ **Moderate (Sync Lead with Vibrato):** Load **`SYNC LEAD`**; pick `WAVE = SYNC3`, route `LFO` (`LFO DELAY TIME = 30%`) → `PITCH` and `ENV 2 → PW`, add `DLY (1/8)` + `PLATE`.
- 🚀 **Complex (Ring-Bell Poly Arp):** Load **`RING BELL`**; choose `WAVE = RING3` + `MODE = BP`, layer `ENG B: PLCK` (`LYR`), and drive `ARP: EUCLID` into `DLY 3 (RE-201 H12R)` + `CLD:GR`.

---

## Quick Bass, Acid & Super Pairings

| Target Vibe | Layer / Sequence Setup | Key `MOD 40` / `FX` Trick |
| --- | --- | --- |
| **Club Sub + Wide Top** | `T1: #42 HADES` (`DEEP SUB`) + `T2: #20 SUPER` | Enable `MASTER > BMONO` + `INSERT: SCMP` on `T2` |
| **Acid Techno Duel** | `T1: #28 ACID` + `T2: #59 BS-MONO` (`WOB 1/8`) | Lock `NOTE LOCK` slides on `T1`; punch `HOLD = FX` `LPF` |
| **Cinematic Brass Choir** | `T1: #18 CS80` (`CS BLADE`) + `T2: #41 SEM` | Route `AFTT` → `LPF` (`T1`) and `STATE` (`T2`) into `FDN8` |

> **Try this:** On **`#59 BS-MONO`**, turn `LFO GRD` across `1/8` → `16T` → `1/32` while recording knob motion in **`SAVE > TAPE MOT`** (`2 BAR`) for instant neuro basslines!

---

Prev: [Vol 1A — VA Polysynths](01a_va_polysynths_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 2 — FM, PD & Organ](02_fm_pd_organ_cookbook.md)
