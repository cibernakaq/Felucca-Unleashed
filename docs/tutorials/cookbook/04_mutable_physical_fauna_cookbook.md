# Sound Design Cookbook — Volume 4: Mutable Instruments, Physical, Scanned & Bioacoustic (`11` Engines)

Prev: [Vol 3B — Vector, Strings & Chip](03b_vector_strings_chip_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 5A — Samples, Granular & Slicer](05a_samples_granular_slicer_cookbook.md)

Sculpt living strings, vactrol plucks, suitcase electric pianos, 64-node scanned membranes, and breathing wildlife across Family 4 (`MI/PHY`: `#35`, `#38`, `#36`, `#37`, `#39`, `#25`, `#9`, `#51`, `#58`, `#62`, `#66`).

| Engine | Poly | Signature Models / Modes | Deep Pages & Highlights |
| --- | --- | --- | --- |
| **`#35 PLAITS` (`PRISM`)** | 8–12 | 24 models (`FOLD`, `CHORD`, `6OP A..C`, `MODAL`, `SPECH`, `HIHAT`) | `EDIT > PLAITS+` (`GATE`/`TRIG`/`LEGAT`), LPG |
| **`#38 BRAIDS` (`MACRO`)** | 12 | 48 shapes (`CSAW`, `VOSM`, `WTFM`, `PLUK`, `BELL`, `WTx4`) | `EDIT > BRAIDS+` (`STRK+`/`META`, post-SVF) |
| **`#36 ELEM` / `#37 RINGS`** | 8 / 4 | Exciters + `OMIN`; `MODAL`/`SYMP`/`STRNG`/`FM`/`SYMPQ`/`STRRV` | Integrated resonators & Dattorro tail |
| **`#39 BEADS` / `#25 PL:LIT`** | 8 / 12 | 12 banks × 4 bit depths (`4BIT..16BT`); 4 fast Plaits models | Granular wavetable & fixed-point LPG |
| **`#9 PHYS` / `#51 PHYS 2`** | 6 / 8 | `MODAL`/`STRNG`/`MEMB`/`SYMP`; `STRBOW`/`AIRJET`/`PLUCK+`/`BARBEL` | Acoustic `BODY` + sympathetic strings |
| **`#58 FRODHES` / `#62 FAUNA`** | 16 / 16 | `MK1 TINE`..`MARIMBA`; **16 species** (`SONGBIRD`..`BEE BUZZ`, `TUNED`/`BIO-CALL`) | Hertzian hammer, suitcase tremolo, syrinx ODE |
| **`#66 SCANNED`** | 16 | `RING`, `SHEET`, `PIPE`, `BAR`, `DRUM` (64-node membrane) | Touch-to-pluck `480×360`, `ADAA2` drive |

---

## 1. `#35 PLAITS` (`PRISM`) — `MODL`, `HARM`, `TIMB`, `MRPH` / `AUX`, `ENV`, `LPG`, `SUB`
- **🌱 Simple (Fold Lead):** Load `FOLD LEAD` (`MODL = FOLD`). Sweep `TIMB` (`48`→`90`) for West-Coast wavefolding bite while keeping `LPG` around `35` for snappy organic decay.
- **🎛️ Moderate & Expressive (Vactrol Chord Pad):** Pick `MODL = CHORD` (`CHORD SOLIN`), open `EDIT > PLAITS+` (`TRIG = GATE`), and route `LFO` (`PERLIN`) to `E2` (`HARM`) + `E4` (`MRPH`) in `MOD 40` (`SMAT 40`) so triads invert and shimmer softly.
- **🚀 Complex & Fascinating (6-Op Spectral Harp):** Select `MODL = 6OP A` or `TERRN`, layer `EDIT > DUAL ENG` (`ENG B = PLCK`, `LYR`), add `TWIN FLT` (`COMB`, `SERI`), and send into `REVERB = SHIMR` with `ARP = STRUM` for cascading polyphonic chimes.

---

## 2. `#38 BRAIDS` (`MACRO`) — `SHAP`, `TIMB`, `COLR`, `ENV` / `CUT`, `RES`, `DRV`, `SUB`
- **🌱 Simple (Triple Saw Stack):** Start on `TRIPLE SAW` (`SHAP = 3SAW`). Tune `TIMB` and `COLR` to fifths/octaves, then thicken the low end with `SUB` (`24`).
- **🎛️ Moderate & Expressive (VOSIM Choir Lead):** Choose `SHAP = VOSM` (`VOSIM VOX`), open `EDIT > BRAIDS+` (`FLT = BP`), and map `ENV 2` to `E2` (`TIMB`) and `AT` to `E3` (`COLR`) for singing formant swells under key pressure.
- **🚀 Complex & Fascinating (Waveterrain Metal):** Switch to `SHAP = WTFM`, turn on `DUAL ENG` (`ENG B = FM2`, `XFM` cross-PM), modulate `E1` (`SHAP`) via `LFO STEP` (`STEP` curve in `MOD 40`), and polish with `INSERT 1 = TAPE+` → `REVERB = CLOUD`.

---

## 3. `#36 ELEM` — `MODL`, `STRC`, `BRIT`, `DAMP` / `POS`, `ACC`, `BOW`, `EXC`
- **🌱 Simple (Bouncing Marbles):** Load `MARBLES` (`MODL = BOUNC`). Sweep `STRC` (inharmonicity) and `DAMP` to morph from glassy wooden bars to resonant steel plates.
- **🎛️ Moderate & Expressive (Bowed Cello Glass):** Pick `MODL = BOW`, lower `ACC` (`60`), and raise `BOW` (`105`). Assign `LFO` (`PERLIN`, slow `RATE` + `FADE`) to `E5` (`POS`) so the virtual bow drifts naturally across the resonator.
- **🚀 Complex & Fascinating (Ominous FM Bell):** Switch to `MODL = OMIN` (`RATO`, `FM`, `FDBK`, `DTUN`, `BRIT`, `SHAP`, `SPAC`), layer `ENG B = SAWS` (`VLKY` velocity crossfade), route through `TWIN FLT = V.LPG`, and bloom in `DLY 3` (`RE-201` `H1+R`) + `AFTER`.

---

## 4. `#37 RINGS` — `MODL`, `STRC`, `BRIT`, `DAMP` / `POS`, `POLY`, `ODD`, `GAIN`
- **🌱 Simple (Modal Marimba):** Load `MARIMBA 64` (`MODL = MODAL`, `POLY = 2`). Nudge `BRIT` (`64`) and `POS` (`24`) for warm woody mallet focus.
- **🎛️ Moderate & Expressive (Sympathetic Strings):** Choose `MODL = SYMPQ` (`ODD` at `72`). Feed `ENV 2` into `E2` (`STRC`) and `MODW` into `E4` (`DAMP`) via `MOD 40` so held chords ring like an Eastern zither.
- **🚀 Complex & Fascinating (String-Reverb Swarm):** Select `MODL = STRRV`, set `POLY = 4`, engage `ARP = BROKEN` with `ARP PRO` (`RATCH%` `25%`), and chain `INSERT 1 = ORBIT360` + `REVERB = CLD:SP` (`MI FX` `FREZ` on pads).

---

## 5. `#39 BEADS` — `BANK`, `WAVE`, `GRN`, `DENS` / `SIZE`, `QUAL`, `CUT`, `VERB`
- **🌱 Simple (Silky Wavetable Cloud):** Load `SILK PAD` (`BANK = B02`, `QUAL = 16BT`). Sweep `WAVE` and `SIZE` (`82`) for lush stereo shimmer with `VERB` (`58`).
- **🎛️ Moderate & Expressive (Bit-Crushed Tape Grains):** Drop `QUAL` to `4BIT` or `7BIT`, raise `DENS` (`96`), and assign `MSEG` (looping) to `E2` (`WAVE`) and `LFO 2` (`CHAO`) to `E3` (`GRN`) for living cassette-loop textures.
- **🚀 Complex & Fascinating (Resonant Granular Arp):** Run `ARP = EUCLID` into `BEADS`, pair `ENG B = WTBL` (`FLTFM` into `TWIN FLT = OBX24`), modulate `E5` (`SIZE`) with `ALT` + `VEL` (`VCA` in `MOD 40`), and glue with `INSERT 1 = OTT`.

---

## 6. `#25 PL:LIT` — `MODEL`, `HARM`, `TIMB`, `MORPH` / `AUX`, `TONE`, `LPG`, `VEL`
- **🌱 Simple (Serge Wavefolder Bell):** Load `SERGE BELL` (`MODEL = WAVSH`). Dial `HARM` (`96`), `MORPH` (`64`), and `LPG` (`60`) for crisp Buchla-style percussive chimes.
- **🎛️ Moderate & Expressive (Additive Organ Swell):** Pick `MODEL = ADDTV` (`ADD ORGAN`), map `VEL` to `E8` (`VEL`) and `CYCLE` to `E3` (`TIMB`), then warm the midrange with `INSERT 1 = JUNO` (`I+II`).
- **🚀 Complex & Fascinating (Particle Dust Texture):** Select `MODEL = PRTCL`, open `TWIN FLT = COMB` (`PARA`) driven by `AUDIO FM` (`NOISE`), trigger `ARP = MARKOV` (`ARP PRO` `MUTAT%`), and stretch into `REVERB = BDS:DT`.

---

## 7. `#9 PHYS` — `MODEL`, `STRC`, `BRIT`, `DAMP` / `POS`, `ACC`, `BOW`, `EXC`
- **🌱 Simple (Acoustic Nylon Pluck):** Load `PLUCK` (`MODEL = STRNG`). Adjust `POS` (`40`) near the bridge for twang or toward `64` for mellow round plucking.
- **🎛️ Moderate & Expressive (Pitch-Bending Tabla):** Select `MODEL = MEMB` (where `EDIT` swaps to `HARM` and `BEND`). Map `VEL` to `E7` (`BEND`) and `ENV 2` to `E3` (`BRIT`) for expressive skin pitch-drops.
- **🚀 Complex & Fascinating (Sympathetic Bowed Drone):** Choose `MODEL = SYMP` (`CHRD = 5TH`, `SYMP = 65`, `BUZZ = 28`), stack `ENG B = NOIS` (`WRPS` ring mod), add `VOICE PRO` `SPRD = 80%`, and float inside `REVERB = RESO`.

---

## 8. `#51 PHYS 2` — `MODEL`, `EXCT`, `DISP`, `POS` / `DAMP`, `TIMB`, `BODY`, `SYMP`
- **🌱 Simple (Concert Flute):** Load `CONCRT FL` (`MODEL = AIRJET`). Shape `EXCT` (`84`) and `POS` (`40`) for airy breath attack without overblowing.
- **🎛️ Moderate & Expressive (Expressive Erhu):** Load `ERHU SILK` (`MODEL = STRBOW`). Route `AT` to `E2` (`EXCT`) and `LFO` (`PERLIN`, delayed via `FADE`) to `PITCH` for soulful vibrato swells.
- **🚀 Complex & Fascinating (12-String Sympathetic Harp):** Pick `PLUCK+` (`12-STRING`, `SYMP = 72`, `BODY = 78`), enable `ARP = OROSHI` (`ARP 3`), filter with `TWIN FLT = K35`, and wash with `DLY 3` (`RE-201` `H12R`).

---

## 9. `#58 FRODHES` — `MODEL`, `HARD`, `BELL`, `DECAY` / `TRM RT`, `TRM DP`, `TONE`, `DRIVE`

![Engine #58 FRODHES](../../images/fw_frodhes.png)

- **🌱 Simple (Warm Suitcase Keys):** Load `SUITCASE` (`MODEL = MK1 TINE`). Balance `HARD` (`62`) vs `BELL` (`58`), then set `TRM RT` (`42`) and `TRM DP` (`48`) for instant stereo autopan.
- **🎛️ Moderate & Expressive (Barky Wurli Soul):** Switch to `MODEL = WURLI` (`HARD = 88`, `DRIVE = 68`). Map `VEL` to `E2` (`HARD`) and `E8` (`DRIVE`) in `MOD 40` (`EXP` curve) so soft chords stay glassy while hard stabs bark.
- **🚀 Complex & Fascinating (Marimba Poly-Shimmer):** Pick `MODEL = MARIMBA`, layer `ENG B = PRSM` (`LYR`, `-12` st / `+12` st shimmer), add `INSERT 1 = TAPE+` → `INSERT 2 = JUNO` (`I`), and send into `REVERB = CLOUD`.

---

## 10. `#62 FAUNA` — `SPECIES`, `PLAY`, `EXCIT`, `TENSION` / `TRACHEA`, `RATE`, `SPREAD`, `DAMP`

![Engine #62 FAUNA](../../images/fw_fauna.png)

- **🌱 Simple (Dawn Songbird, Ayaymama & Owl Hoot):** Load `DAWN WREN` (`SONGBIRD`, `BIO-CALL`) for syrinx chirps, `AYAYMAMA` for haunting descending Hopf whistles, or `OWL HOOT` (`HOOT OCARN`) for tuned breathy resonators.
- **🎛️ Moderate & Expressive (Swarming Cicada & Barn Owl Chorus):** Select `CICADA` (`TUNED`, `SPREAD = 84`) or `BARN OWL` (`LECHUZA`), raise `TRACHEA` (`66`), and map `TIDES 2` (`LOOP`) to `E4` (`TENSION`) and `E6` (`RATE`) for breathing rhythmic pulses.
- **🚀 Complex & Fascinating (Deep Cetacean & Lion Roar Cathedral):** Pick `CETACEAN` or `LION ROAR` (`BIO-CALL`), add `ENG B = SAWS` (`FLTFM` into `TWIN FLT = 8P-48`), detune `VOICE PRO` (`WIDE2`), and submerge in `DLY 3` (`H123`) + `REVERB = SHIMR` + `AFTER`.

---

## 11. `#66 SCANNED` — `TOPO`, `STIFF`, `DAMP`, `EXCITE` / `SCAN-RT`, `CENTER`, `SPREAD`, `BODY`

![Engine #66 SCANNED](../../images/fw_scanned.png)

- **🌱 Simple (Elastic Ring):** Load `ELASTIC BA...` (`TOPO = RING`), sweep `SCAN-RT` slowly, and pluck directly on the `480×360` membrane canvas (`TOUCH TO PLUCK`).
- **🎛️ Moderate & Expressive (Damped Sheet Marimba):** Switch `TOPO = SHEET` or `BAR`, dial `DAMP` (`38`) + `BODY` (`64`), and map velocity to `E4` (`EXCITE`) for tactile wooden strikes.
- **🚀 Complex & Fascinating (Coupled 2D Drum Head):** Select `TOPO = DRUM`, push `STIFF` (`72`), pair `ENG B = PLCK` (`WRPS`), and send through `INSERT 1 = ORBIT360` + `REVERB = PLATE`.

---

## 12. Acoustic Layering Cheat Sheet (`PARTS` + `WAYPNTS`)
- **Organic Electro-Acoustic Stack (`LAYER 1+2`):** Pair `FRODHES` (`SUITCASE`) on `T1` with `RINGS` (`SYMPQ`) on `T2` so key chords excite sympathetic strings underneath your tines.
- **Living Soundscape (`XFADE` / `SPLIT`):** Split `FAUNA` (`CETACEAN` low) below `C4` with `PLAITS` (`CHORD SOLIN`) above `C4`, then morph `WAYPNTS` corners between intimate room and `CLOUD` space.

---

Prev: [Vol 3B — Vector, Strings & Chip](03b_vector_strings_chip_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 5A — Samples, Granular & Slicer](05a_samples_granular_slicer_cookbook.md)
