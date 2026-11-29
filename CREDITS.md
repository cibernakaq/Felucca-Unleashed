# Credits

Felucca is Leo Kuroshita's ([@kurogedelic](https://github.com/kurogedelic), [Hügelton Instruments](https://hugelton.com)). It uses and
thanks the work below; each keeps its own licence (see [LICENSE](LICENSE), [LICENSING.md](LICENSING.md) and [LICENSES/](LICENSES/)).

- **[Hügelton Instruments](https://hugelton.com)** (Leo Kuroshita, [@kurogedelic](https://github.com/kurogedelic)):
  Felucca itself; the DRUM voices and kits; the Hügelton Sample
  Pack (the drum samples, CC0 1.0); the [Fukiai](https://github.com/hugelton/Fukiai) icon
  font ([MIT](LICENSES/MIT-Fukiai.txt)); the ANALOG, LOFI, TRIO, WHEEL, NOISE and PHASE engines
  ([Felucca-Engines](https://github.com/hugelton/Felucca-Engines), [MIT](LICENSES/MIT-Felucca-Engines.txt))
- Fonts: [Inter Tight](https://github.com/rsms/inter-tight) by The Inter Project Authors, [SIL OFL 1.1](LICENSES/OFL-InterTight.txt);
  the browser emulator's labels: [DotGothic16](https://github.com/fontworks-fonts/DotGothic16) by The DotGothic16 Project Authors, [SIL OFL 1.1](LICENSES/OFL-DotGothic16.txt)
- Samples: [Versilian Studios](https://versilian-studios.com/) [VSCO-2 Community Edition](https://github.com/sgossner/VSCO-2-CE) and [VCSL](https://github.com/sgossner/VCSL), CC0 1.0: the SAMPLE sets, also SLICE's PIANO and PIANO HD ([attribution](assets/samples-cc0/ATTRIBUTION.txt))
- VOICE engine: after [klattsch](https://github.com/tgies/klattsch) by Tony Gies (MIT); formant data from Klatt (1980) and Hillenbrand et al. (1995)
- PHYS engine: models ported from [DaisySP](https://github.com/electro-smith/DaisySP) by Electrosmith and Emilie Gillet ([MIT](LICENSES/MIT-DaisySP.txt)) and from Emilie Gillet's [eurorack](https://github.com/pichenettes/eurorack) code ([MIT](LICENSES/MIT-Rings.txt))
- FM6 engine: msfa from [Dexed](https://github.com/asb2m10/dexed) by Google Inc. and Pascal Gauthier ([Apache-2.0](LICENSES/Apache-2.0-msfa.txt))
- ADPCM engine (kept in the tree, off by default: `FELUCCA_ADPCM=1`): its DSP from snes_spc by Shay Green ([LGPL-2.1-or-later](LICENSES/LGPL-2.1-snes_spc.txt)), ported by [ugotworms](https://github.com/ugotworms) (#172)
- Hardware layer: [felucca-bsp](https://github.com/hugelton/felucca-bsp) ([MPL-2.0](LICENSES/MPL-2.0-felucca-bsp.txt)), maintained by
  [charlesvestal](https://github.com/charlesvestal) and [keremimo](https://github.com/keremimo); its authors in `firmware/bsp/NOTICE`
- Second core: [Melodee](https://github.com/keremimo/melodee)'s by [keremimo](https://github.com/keremimo), with the start and API of
  [X0X](https://github.com/charlesvestal/fm1-x0x) by [charlesvestal](https://github.com/charlesvestal) (in felucca-bsp); the parts' split,
  measurements and hardening after [Jangada](https://github.com/zednaked/jangada) by [zednaked](https://github.com/zednaked) (GPL-3.0)
- P5 REV4 engine (`ENGI_P5`): Prophet-5 Rev 4 DSP (SSI Rev 1/2 & Curtis Rev 3/4 filters, VINTAGE drift, Poly-Mod, Rev-4 SysEx codec, and deep-edit pages) ported from [Saadet](https://github.com/keremimo/saadet) by Kerem Kilic / Ellic Studio ([keremimo](https://github.com/keremimo), [MPL-2.0](LICENSES/MPL-2.0-felucca-bsp.txt)); shipped with 32 original Felucca Unleashed presets (no Sequential proprietary `.syx` redistributed)
- Quantum GammaWave DSP ports (`ADDTV` #33, `DRUM-X` #34, `SHIMR`/`RESO`/`CLOUD` reverbs, `FX > DLY 2` ping-pong/analog/grain stereo delay, 6 inserts `HRTH`/`FLUX`/`COMB`/`SCRM`/`NTCH`/`APAN`, and 9 live MIDI Punch-In FX): ported from [Quantum GammaWave](https://github.com/Guillel51/Quantum-GammaWave) by Guillermo Lauria (`@Guillel51`), Pocket GammaWave / GW-1 by Frederic Valente (`@fvalente`), and JIANT FM ([GPL-3.0-only](LICENSE))
- Mutable Instruments synthesis & granular/mod FX (`PRISM` #35 — 24 Plaits models, `ELEM` #36 — Elements exciters + Ominous Voice, `RINGS` #37 — 6 official Rings modes, `MACRO` #38 — 48 Braids shapes, `BEADS` #39 — Beads hidden 12-bank Wavetable Granular Synth; `CLD:GR..SP` Clouds 4-mode incl. Spectral Madness; `BDS:DT..DG` Beads 4-media processor; `WARPS` 6×-OS Xmod + 20-Band Vocoder & `FREQS` Bode Frequency Shifter): Émilie Gillet's open-source Eurorack DSP & `stmlib` ([pichenettes/eurorack](https://github.com/pichenettes/eurorack), [MIT](LICENSES/MIT-Rings.txt)), with fixed-point DSP ports & C/C++ integration adapted from [KARMA](https://github.com/eatyourgreensstudio-dotcom/karma-fm1) by Ariel Muchnik ([GPL-3.0-only](LICENSE))
- `HEX` digital drum synth (`#40 HEX`) & Generative Sequencers (`SEQ > GEN` / `GEN 2`: `GRIDS`, `MARBL`, `TB3PO`, `HARM`): LXR drum synthesis DSP and transient/waveform tables derived from the open-source [Erica Synths LXR-02](https://github.com/erica-synths/LXR-02) firmware (adapted via [KARMA](https://github.com/eatyourgreensstudio-dotcom/karma-fm1) by Ariel Muchnik; see [LICENSES/LXR-NOTICE.md](LICENSES/LXR-NOTICE.md) — independent project, not affiliated with or endorsed by Erica Synths); Grids 5×5 topographic drum maps by Émilie Gillet (GPL-3.0-or-later) & Marbles Deja Vu concept (MIT); TB-3PO acid generator after Charles Vestal / `djphazer` (GPL-3.0); Multi-Track Harmony composer after JIANT FM by Juan Ignacio Antonucci ([GPL-3.0-only](LICENSE))
- Caravel 1.2.2 synthesis, space, modulation & live performance ports (`SEM` #41, `HADES` #42, `ENSEMB` #43 with 6-tap stereo ensemble, `DRONE` CELL modes & 11 presets, `AFTERBURNER` 10–60 s post-reverb FDN, bipolar track DJ filter, `ARP TURING`, per-track `LATCH`, independent per-track `LFO 2` + `LFO2`/`S&H2`/`SLEW2`, live `CHORD EXT` cross-track chord-extension follower, and retrospective MIDI `CAPTURE` looper): ported from [Caravel](https://github.com/bonszaimusic/caravel) by [bonszaimusic](https://github.com/bonszaimusic) ([GPL-3.0-only](LICENSE))
- Stallion 1.1 synthesis engines, DSP inserts, modulation & level-matched preset banks (`#44 RODEO` Oberheim OB-Xa/OB-8 after OberVave by `zvenson`, `#45 MARE` Moog Matriarch 4-VCO stereo dual-ladder paraphonic, `#46 FMX` 6-op multi-wave PM/FM/RING, `#47 HYBRID` 3-osc + 2-filter + 16-slot matrix + 4 macros; **+369 level-matched factory presets** across 14 engines; `PITCH`/`PIT2` pitch shifters after TripDeck by `anonymousacademe`, `PHAS6` 6-stage phaser after CS-1 by `twochannels`, `DELAY` short track delay, `LOCMP` after Airwindows Pop3 by Chris Johnson [MIT], LFO `CHAO`, ms Delay times, `ARP INCL`, `ALLOC POLY2`, and Ratchet `x8`): ported from [Stallion](https://github.com/EberonLtd/stallion-fm1) by Eberon Limited (John Gorman), building on [Clipper](https://github.com/isod89/clipper-fm1) & [SLOOP](https://github.com/isod89/sloop-fm1) by 3dSam (`isod89`) ([GPL-3.0-only](LICENSE))
- AFTERTOUCH's key pressure: after [fm1-base](https://github.com/charlesvestal/fm1-base) by [charlesvestal](https://github.com/charlesvestal) ([MPL-2.0](LICENSES/MPL-2.0-felucca-bsp.txt); `firmware/src/keytouch.{c,h}`)
- Browser emulator: after [X0X](https://github.com/charlesvestal/fm1-x0x) by [charlesvestal](https://github.com/charlesvestal) (GPL-3.0), a Felucca fork whose browser build showed the way
- Package format and boot files: [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) ([Apache-2.0](LICENSES/Apache-2.0.txt); three of its files are in every package, none in this tree)
- Contributions: [keremimo](https://github.com/keremimo) (white-key scales, #2), [ChanceTheMaker](https://github.com/ChanceTheMaker)
  (TRS MIDI, bend, sustain and clock, palettes, favourites, editor display settings: #8, #10, #11, #12),
  [andreahaku](https://github.com/andreahaku) (sample recording and trim, #29; SLICE manual slices and tests, #27, #22),
  [spinkham](https://github.com/spinkham) (the boot fix for 0.9 projects, #111; the emulator's MIDI knobs, #182),
  [ugai](https://github.com/ugai) (the Try page's horizontal knob drag, #240),
  [zednaked](https://github.com/zednaked) (ratchets, #100),
  [jasonpersinger](https://github.com/jasonpersinger) (the ROOM reverb click fix, #121),
  [renebohne](https://github.com/renebohne) (MIDI Program Change, #179),
  [gospodindilly-ops](https://github.com/gospodindilly-ops) (the second core, #247),
  [bonszaimusic](https://www.youtube.com/@bonszaimusic) / [fgunited](https://github.com/fgunited)
  (external MIDI-clock sequencer and ARP phase drift fix, #269; TRS MIDI clock timestamping under CC load, #258;
  STEP REC during playback, #256)
