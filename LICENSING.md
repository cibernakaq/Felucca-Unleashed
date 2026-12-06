# Felucca licensing

Felucca is free software, licensed under the GNU General Public License, version 3 only
(`GPL-3.0-only`, full text in `LICENSE`). That covers the code and its own assets. A few
bundled or ported parts keep their own licences; they are listed below, and their licence
texts are in `LICENSES/`.

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments

## What is GPL-3.0-only

Every file in this tree that carries an `SPDX-License-Identifier: GPL-3.0-only` header:

- the firmware: `firmware/` (app, update loader, `firmware/hal/`; not `firmware/engines/`, MIT, nor `firmware/bsp/`, MPL-2.0: below)
- the native DAW plugin core and wrappers: `daw/` (`daw/include/clap_abi.h` MIT and `daw/include/lv2_abi.h` ISC; linked `FrankenLucca.vst3`, `FrankenLucca.clap`, and `frankenlucca.lv2` binaries are `GPL-3.0-only` as a whole)
- the build script and tools: `build.sh`, `tools/` (not `tools/gen_waves.py`, the Hügelton Sample Pack: CC0 1.0, below)
- the web pages (installer, editor, the browser emulator `web/emu/`) and their tests: `web/` (not the Fukiai and DotGothic16 fonts, below)
- the host tests: `tests/`

Four source files are ports and keep the licence of their originals:
`firmware/src/phys_dsp.c` (DaisySP, MIT), `firmware/src/phys_symp.c` (Rings, MIT),
`firmware/src/fm6_core.c` (msfa, Apache-2.0) and `firmware/src/adpcm_dsp.c` (snes_spc, LGPL-2.1-or-later; built only
with `FELUCCA_ADPCM=1`, not by default). The firmware built with them is GPL-3.0-only as a whole.

Six engines and the code they share are under the MIT licence, not the GPL. They are
Hügelton Instruments' own work and live in their own repository, Felucca-Engines
(<https://github.com/hugelton/Felucca-Engines>), included here as the git submodule
`firmware/engines/`: the ANALOG, LOFI, TRIO, WHEEL, NOISE and PHASE engines (`eng_analog.c`,
`eng_lofi.c`, `eng_trio.c`, `eng_wheel.c`, `eng_noise.c`, `eng_phase.c`), the engine interface
(`felucca_engine.h`), the shared DSP helpers (`dsp.c`) and the generator of their tables
(`SPDX-License-Identifier: MIT`, `firmware/engines/LICENSE`, also
`LICENSES/MIT-Felucca-Engines.txt`). The firmware built with them is GPL-3.0-only as a whole.
Felucca's complete source includes that submodule: clone with `--recurse-submodules`, and
give it along with the rest when you share the source. Each release also offers
`felucca-X.Y.Z-source.tar.gz`, the whole source with the submodule's files in it (GitHub's
own source archives leave the submodule empty).

The hardware layer (the chip: clock, interrupts, guards, flash, USB, the update entry, the second core, the boot
entry and libc; and the FM-1's board code: keys, LEDs, audio, display, ADC) is felucca-bsp
(<https://github.com/hugelton/felucca-bsp>), included as the git submodule `firmware/bsp/`, under the Mozilla
Public License 2.0 (`SPDX-License-Identifier: MPL-2.0`, `firmware/bsp/LICENSE`, also
`LICENSES/MPL-2.0-felucca-bsp.txt`; its authors and origins in `firmware/bsp/NOTICE`). Felucca builds
`firmware/bsp/chip/` and `firmware/bsp/boards/fm1/` with its own code; `firmware/hal/fm1_uart.h` (GPL-3.0-only) is
Felucca's own and is used instead of the BSP's. AFTERTOUCH's key readings, `firmware/src/keytouch.{c,h}`, are
MPL-2.0 too: a port of charlesvestal's fm1-base (<https://github.com/charlesvestal/fm1-base>, `lib/sense.c`,
`lib/touch.c`, MPL-2.0). The firmware built with them is GPL-3.0-only as a whole; the MPL files stay MPL-2.0, and
their source is part of Felucca's complete source as the engines' is.

You may use, study, change and share Felucca under the GPL. If you distribute Felucca, or
firmware derived from it, you must also give your recipients its complete corresponding
source under the same licence. That includes devices that ship with modified Felucca inside.

## Hügelton Instruments' own work

All by Hügelton Instruments (Leo Kuroshita), in this tree:

| What | Licence | Where |
| --- | --- | --- |
| Felucca: firmware, tools, web pages, tests | GPL-3.0-only | `LICENSE` |
| The DRUM voices and kit | GPL-3.0-only | `firmware/src/drum_voice.c`, `firmware/src/eng_drum.c` |
| The Hügelton Sample Pack: Felucca's drum sounds, made by `tools/gen_waves.py`, from which the SLICE engine's BREAK is built; the script and the sounds it makes | CC0 1.0 (<https://creativecommons.org/publicdomain/zero/1.0/>) | `tools/gen_waves.py` |
| The controls picture | GPL-3.0-only | `docs/controls.jpg` |
| The Fukiai icon font (<https://github.com/hugelton/Fukiai>): the firmware's icons (rasterised at build time by `tools/gen_aa_icons.py`) and the web editor's | MIT | `web/fukiai.ttf`, `LICENSES/MIT-Fukiai.txt`, `web/FUKIAI-LICENSE.txt` |
| The ANALOG, LOFI, TRIO, WHEEL, NOISE and PHASE engines, the engine interface and the shared DSP helpers: Felucca-Engines (<https://github.com/hugelton/Felucca-Engines>) | MIT | `firmware/engines/`, `LICENSES/MIT-Felucca-Engines.txt` |

## Third-party material

| What | Licence | Where |
| --- | --- | --- |
| Inter Tight font by The Inter Project Authors: the UI text, rasterised into the firmware at build time (`tools/gen_aa_font.py`; the generated tables are not offered as a font, and the font declares no Reserved Font Name) | SIL OFL 1.1 | `assets/fonts/InterTight[wght].ttf`, `LICENSES/OFL-InterTight.txt` (also `assets/fonts/OFL.txt`) |
| Instrument samples (Versilian Studios VSCO-2 Community Edition, VCSL): the SAMPLE sets, also the SLICE engine's PIANO (the PIANO set's middle C) | CC0 1.0 | `assets/samples-cc0/`, provenance in `ATTRIBUTION.txt` there |
| DaisySP by Electrosmith, Corp and Emilie Gillet (<https://github.com/electro-smith/DaisySP>): the PHYS engine's modal and string models and the resonator, ported to fixed point | MIT | `firmware/src/phys_dsp.c`, `LICENSES/MIT-DaisySP.txt` |
| Rings by Emilie Gillet (<https://github.com/pichenettes/eurorack>): the PHYS engine's sympathetic strings, ported to fixed point | MIT | `firmware/src/phys_symp.c`, `LICENSES/MIT-Rings.txt` |
| snes_spc 0.9.0 by Shay Green (<http://www.slack.net/~ant/>): the ADPCM engine's DSP (BRR decoding, Gaussian interpolation, ADSR and GAIN envelopes, noise, echo and FIR), ported to C one voice at a time by ugotworms; `tools/gen_adpcm.py`'s BRR decoder follows its `decode_brr`. Built only with `FELUCCA_ADPCM=1` (off by default) | LGPL-2.1-or-later | `firmware/src/adpcm_dsp.c`, `LICENSES/LGPL-2.1-snes_spc.txt` |
| msfa by Google Inc. and Pascal Gauthier, from Dexed (<https://github.com/asb2m10/dexed>): the FM6 engine's synthesis, ported to integer C (Dexed itself is GPL-3.0; only msfa is used; the FM6 factory patches are Felucca's own) | Apache-2.0 | `firmware/src/fm6_core.c`, `LICENSES/Apache-2.0-msfa.txt` |
| klattsch by Tony Gies (<https://github.com/tgies/klattsch>): design reference for the VOICE engine; no code copied. Formant data from Klatt (1980) / Hillenbrand et al. (1995) | MIT (klattsch) | credit only |
| X0X by charlesvestal (<https://github.com/charlesvestal/fm1-x0x>), a Felucca fork: the design of the browser emulator (the worklet, the device clock driven by its audio, the exports); its files credit it in their headers | GPL-3.0 | `web/emu/` |
| The second core: Melodee's by keremimo (<https://github.com/keremimo/melodee>), in felucca-bsp under MPL-2.0 by agreement, with charlesvestal's start and API (X0X, <https://github.com/charlesvestal/fm1-x0x>) | MPL-2.0 | `firmware/bsp/chip/fm1_cpu1.{h,S}`, `firmware/bsp/NOTICE` |
| P5 REV4 engine (`ENGI_P5`): Prophet-5 Rev 4 DSP, Rev-4 wire patch codec, deep-edit UI, and Editor command 95 ported from Saadet by Kerem Kilic / Ellic Studio (<https://github.com/keremimo/saadet>). The MPL-2.0 files stay MPL-2.0; Felucca Unleashed's 32 original presets (`p5_presets.h`) and calibrated fp32 tables (`p5_tables_saadet.h`) are GPL-3.0-only. Sequential's proprietary `prophet5-v1.03.syx` factory bank is not included or redistributed | MPL-2.0 | `firmware/src/unleashed/p5_saadet/{p5_patch.h,eng_p5_saadet.c,ui_p5.c,editor_p5.c}`, `LICENSES/MPL-2.0-felucca-bsp.txt` |
| Quantum GammaWave DSP ports (`ADDTV` #33, `DRUM-X` #34, `SHIMR`/`RESO`/`CLOUD` spatial reverbs, `FX > DLY 2` ping-pong/analog/grain stereo delay, 6 track inserts `HRTH`/`FLUX`/`COMB`/`SCRM`/`NTCH`/`APAN`, and 9 live MIDI Punch-In FX): ported from Quantum GammaWave (<https://github.com/Guillel51/Quantum-GammaWave>) by Guillermo Lauria, Pocket GammaWave / GW-1 by Frederic Valente (`@fvalente`), and JIANT FM, built on Felucca by Leo Kuroshita | GPL-3.0-only | `firmware/src/unleashed/qg/`, `firmware/src/unleashed/fx_ins_ul.c`, `LICENSE` |
| Mutable Instruments synthesis & granular/mod FX DSP (`PRISM` #35 — 24 Plaits models, `ELEM` #36 — Elements physical exciters & Ominous Voice, `RINGS` #37 — 6 official Rings modes, `MACRO` #38 — 48 Braids shapes, `BEADS` #39 — Beads 12-bank Wavetable Granular Synth; Clouds 4-mode `CLD:GR..SP`, Beads 4-media `BDS:DT..DG`, Warps `WARPS`/`FREQS` inserts): Émilie Gillet's open-source Eurorack C++ code and `stmlib` (<https://github.com/pichenettes/eurorack>, MIT), together with fixed-point DSP ports and C/C++ bridge architecture adapted from KARMA (<https://github.com/eatyourgreensstudio-dotcom/karma-fm1>) by Ariel Muchnik (GPL-3.0-only). Not affiliated with or endorsed by Mutable Instruments | MIT / GPL-3.0-only | `firmware/src/unleashed/mi/` (`plaits/`, `elements/`, `rings/`, `braids/`, `beads/`, `clouds/`, `warps/`, `stmlib/`, `prism_dsp.c`, `strike_dsp.c`, `bow_dsp.c` MIT; `mi_synth.cc`, `mi_fx.cc`, `fx_mi.c`, `ui_mi.c`, `editor_mi.c`, `eng_*_mi.c` GPL-3.0-only), `LICENSES/MIT-Rings.txt` |
| `HEX` digital drum synth (`#40 HEX`, 8-lane LXR voice architecture) & Generative Sequencers (`SEQ > GEN` / `GEN 2`: `GRIDS`, `MARBL`, `TB3PO`, `HARM`): LXR drum synthesis DSP and transient/waveform tables derived from Erica Synths LXR-02 open-source firmware (<https://github.com/erica-synths/LXR-02>) adapted via KARMA by Ariel Muchnik (`GPL-3.0-only`, non-affiliation notice in `LICENSES/LXR-NOTICE.md` — not affiliated with or endorsed by Erica Synths); Grids 5×5 topographic drum map by Émilie Gillet (GPL-3.0-or-later) and Marbles Deja Vu stochastic concept (MIT); TB-3PO acid pattern generator after Charles Vestal / `djphazer` (GPL-3.0); Multi-Track Harmony composer after JIANT FM by Juan Ignacio Antonucci (GPL-3.0-only) | GPL-3.0-only / MIT | `firmware/src/unleashed/gen/` (`lxr_dsp.c`, `lxr_waves.h`, `lxr_transients.h`, `eng_hex.c`, `grids_maps.h`, `seq_gen.c`, `ui_gen.c`, `editor_gen.c`), `LICENSES/LXR-NOTICE.md`, `LICENSE` |
| Caravel 1.2.2 synthesis, space, modulation & live performance ports (`#41 SEM` Oberheim SEM SVF, `#42 HADES` 2-sub 3-pole bass synth, `#43 ENSEMB` String/Choir/Dark + 6-tap stereo ensemble, `#19 DRONE` CELL modes & 11 presets, `AFTERBURNER` 10–60 s post-reverb 32-bit FDN, bipolar per-track DJ filter, `ARP TURING`, per-track `LATCH`, independent per-track `LFO 2` + `LFO2`/`S&H2`/`SLEW2`, live `CHORD EXT` detector, and retrospective MIDI `CAPTURE` looper): ported from Caravel (<https://github.com/bonszaimusic/caravel>) by `bonszaimusic` | GPL-3.0-only | `firmware/src/unleashed/caravel/`, `firmware/src/unleashed/eng_drone.c`, `LICENSE` |
| Stallion 1.1 synthesis engines, DSP inserts, modulation & level-matched preset banks (`#44 RODEO` Oberheim OB-Xa/OB-8 after OberVave by `zvenson`, `#45 MARE` Moog Matriarch 4-VCO stereo dual-ladder paraphonic, `#46 FMX` 6-op multi-wave PM/FM/RING, `#47 HYBRID` 3-osc + 2-filter + 16-slot matrix + 4 macros; +369 level-matched presets across 14 engines; `PITCH`/`PIT2` pitch shifters after TripDeck by `anonymousacademe`, `PHAS6` 6-stage phaser after CS-1 by `twochannels`, `DELAY` short track delay, `LOCMP` after Airwindows Pop3 by Chris Johnson [MIT], LFO `CHAO`, ms Delay times, `ARP INCL`, `ALLOC POLY2`, Ratchet `x8`): ported from Stallion (<https://github.com/EberonLtd/stallion-fm1>) by Eberon Limited (John Gorman), building on Clipper & SLOOP by 3dSam (`isod89`) | GPL-3.0-only / MIT | `firmware/src/unleashed/stallion/`, `firmware/src/unleashed/fx_ins_ul.c`, `LICENSE` |
| Guru-600 synthesis engine, DSP, workflow & 3D visualizer ports (`#48 P600` Prophet-600 engine + 255 presets + Sequential/GliGli/Guru-600 SysEx codecs, dual serial inserts, `EFFECTS` toggle, universal `MORPH` & `MUTATE`, `CHORD MEM`, `MIDI KNOBS` + GliGli CCs, `ENV` shortcuts, and 11-mode Q16 3D audio visualizer): ported from Guru-600 (`v1.4.2`, <https://github.com/MarcGoudy/guru-600>) by Marc Massé (`MarcGoudy`) | GPL-3.0-only | `firmware/src/unleashed/p600/`, `firmware/src/unleashed/ui_graph3d.c`, `firmware/src/{fx.c,midi_control.c,chord.c,ui.c,ui_input.c,upreset.c}`, `LICENSE` |
| DUELL synthesis engine, universal voice chain, mix FX & morph/macro ports (`#49 DWAVE` harmonic wavetable engine + `.wt`/`.wav` user slots, Universal Per-Voice `SUB OSC` / `TWIN FILTER` / `CYCLE` env / `DRIFT` / `PATCH TRIM`, `#35 VINYL`, `BBD CHORUS`, `ANALOG WARMTH`, `BASS MONO`, `REVERB LOW CUT`, Delay `RAND`/`OCT+`, MIDI/`PUMP` `DUCK`, `STOP ALL` FX flush, 5 Universal Macros, Smart `MORPH`/`ROLL CHAINED`/`MD_MRPH`, and `PARTS` `XFADE`/`DUEL`): ported from DUELL (`v1.5.1`, <https://github.com/oscillr/DUELL>) by OSCILL/R | GPL-3.0-only | `firmware/src/unleashed/{duell_chain.c,duell_fx.c,duell_perf.c,duell_ui.c,eng_dwave.c}`, `firmware/src/{fx.c,voice.c,mod.c,ui.c}`, `LICENSE` |
| FuMi-1 Japanese voice bank, microtonal temperaments & performance articulation ports (21 Japanese/shigin `ENG_FM6` Pack 6 patches w/ original Aminet/Tim Conrardy/Tim Garrett & FuMi-1 acoustic attributions — zero Yamaha ROM data; `IN`/`YO`/`MINYO` scales; `SUIKO`/`KOTO`/`USER` temperaments + `DEPTH`/`A4`; `Yoin`/`Hikiiro`/`Atooshi`/`Oshide`/Hermite S-curve sprung bend; `ARP` `TRILL` & `OROSHI` accelerando): ported from FuMi-1 (`v1.1.1`, <https://github.com/cartesive/fumi-1>) by `cartesive` | GPL-3.0-only | `firmware/src/unleashed/{eng_fm6_pk_fumi.h,fumi_suite.c,fumi_ui.c,fm6_packs.h}`, `firmware/src/{params.c,seq.c,voice.c,menu_items.c}`, `LICENSE` |
| Skiff deep sequencer, multicolor UI, themes, FREE TAKE, LANE MIX, ENV 2, THROW & SONG SND (`v2.7.2`, <https://github.com/illuminus5/skiff>) by `illuminus5` | GPL-3.0-only | `firmware/src/unleashed/{skiff_state.h,skiff_runtime.c,skiff_ui.c,skiff_theme_widgets.c}`, `tools/gen_ui_palettes.py`, `firmware/src/{seq,song_chain,perform,voice,eng_drum,fx,project,ui_draw,ui_graph,ui_tools,ui_layer,mod,params,core}.{c,h}`, `LICENSE` |
| Tessera generative suite (13 live algorithmic sequencers, `STEP EVOLVE`/`ACC`/`SEED`/`TWEAK`/`LOGIC`, Modular `CORDS` w/ J. C. Sprott jerk `TIDE 1..3` & async `SWARM 1..8` + `BUS A/B` + `MOD SCOPE`, Long-Form `FORM`/`CHAIN`/`ENTRIES`/`ENERGY`/`PIECE`, 15-style `GENERATE` after Thomas Bradley's Lemonade Sandwich rolls, `LANDSCPE`, 61 microtonal tables, `TWID`/`TDRV` inserts, `2NDS`/`4THS`/`5THS` chords, `HIRA`/`IWATO`/`KUMOI`/`RYUKYU` scales, and 9 original `ZEN-1` FM6 patches by `aceyprime` + 32-voice DX7 `.syx` user bank): ported from Tessera (`v3.7.x`, <https://github.com/Rastapopolix/tessera>) by Theo Dainis (`Rastapopolix` / `melodee-tess`) | GPL-3.0-only | `firmware/src/unleashed/tessera/{ts_scales.h,eng_fm6_pk_zen.h,ts_state.h,ts_gen.c,ts_cords.c,ts_longform.c,ts_ui.c}`, `firmware/src/{fm6_packs.h,fx_ins_ul.c,chord.c,seq.c,fx.c,mod.c,voice.c,project.c,params.c,editor_crv.c}`, `LICENSE` |
| Lote 01 24-Slot Super-Matrix, Per-Voice MPE / Poly-AT / `CC74` & `OPQuencer` `CV-P/R` / `TX CH` (MPE concepts after [`mvave-fm1-mpe`](https://github.com/monch1962/mvave-fm1-mpe) by `monch1962`; `TX CH` & quantized pitch chance after [`OPQuencer`](https://github.com/andrixb/OPQuencer) by `andrixb`) | GPL-3.0-only | `firmware/src/unleashed/lote01/{ul_smat_state.h,ul_smat.c,ul_smat_ui.c}`, `firmware/src/{core.h,mod.c,voice.c,midi_control.c,fx.c,seq.c,params.c,project.c}`, `LICENSE` |
| Lote 02 Audio-Rate Filter FM, `Tides2` `PolySlopeGenerator` ([`pichenettes/eurorack`](https://github.com/pichenettes/eurorack), MIT), `OBXD`/`K35`/`DiodeLadder` ZDF & `FolderADAA` ([`sst-filters`](https://github.com/surge-synthesizer/sst-filters) & [`sst-waveshapers`](https://github.com/surge-synthesizer/sst-waveshapers), GPL-3.0-or-later), and `ZLowpass2` ([Airwindows](https://github.com/airwindows/airwindows), MIT) | GPL-3.0-only / MIT | `firmware/src/unleashed/lote02/{ul_ar_state.h,ul_zdf_dsp.c,ul_zdf_ui.c}`, `firmware/src/unleashed/duell_chain.c`, `firmware/src/{voice.c,params.c,project.c}`, `LICENSES/MIT-Rings.txt`, `LICENSE` |
| Lote 03 Custom 16-Node `LFO Shaper`, Loopable 8-Point `MSEG`, `4 × 512`-Step Mod Lanes & `Spice & Dice` | GPL-3.0-only | `firmware/src/unleashed/lote03/{ul_modseq_state.h,ul_modseq.c,ul_spice.c,ul_modseq_ui.c}`, `firmware/src/{core.h,voice.c,seq.c,params.c,ui_graph.c,project.c}`, `firmware/src/unleashed/{duell_ui.c,caravel/lfo2_crv.c,caravel/editor_crv.c,lote01/ul_smat*}`, `LICENSE` |
| Lote 04 True Dual-Engine Per-Voice Architecture (`ENG B` `VA`/`WTBL`/`FM2`/`PLCK`/`PRSM`/`SAWS`/`NOIS` + `Warps` MIT XMOD kernels) | GPL-3.0-only / MIT | `firmware/src/unleashed/lote04/{ul_dual_state.h,ul_dual_dsp.c,ul_dual_ui.c}`, `firmware/src/{core.h,voice.c,params.c,ui_graph.c,project.c}`, `firmware/src/unleashed/{duell_ui.c,duell_chain.c,caravel/editor_crv.c,lote01/ul_smat*}`, `LICENSES/MIT-Rings.txt`, `LICENSE` |
| Lote 05 `XYZ Touch Matrix` (`CC 85..88`) & Inter-Track/`ain1` `20-Band Vocoder` ([`eurorack/warps`](https://github.com/pichenettes/eurorack), MIT) | GPL-3.0-only / MIT | `firmware/src/unleashed/lote05/{ul_perf5_state.h,ul_perf5.c,ul_perf5_ui.c}`, `firmware/src/unleashed/mi/mi_fx.{h,cc}`, `firmware/src/{core.h,fx.c,midi_control.c,params.c,ui_graph.c,project.c}`, `firmware/src/unleashed/{duell_ui.c,caravel/editor_crv.c,lote01/ul_smat*}`, `LICENSES/MIT-Rings.txt`, `LICENSE` |
| Surge XT Integration Suite (`S1–S5`, `v0.29–v0.33`): `#53 SURGE` engine + `92`-preset curated factory pack (`ul_surge_pack.h`), `CWARP`/`RWARP`/`TRIPL` & `FolderADAA` (`sst-filters`/`sst-waveshapers`), `TAPE+`/`ROTRY`/`EXCIT` inserts, `/data/presets/*.u1p` (`ULP1`/`ULB1` `611`-preset Surge XT Factory bank library) & `177` `.wt` wavetables (`data_pack/`), adapted from [Surge XT](https://github.com/surge-synthesizer/surge) by the Surge Synth Team | GPL-3.0-only | `firmware/src/unleashed/lote11/{eng_surge.c,ul_surge_pack.h}`, `firmware/src/unleashed/fs1_ul.c`, `data_pack/`, `LICENSE` |
| Wave 3 Modulation, Spatial FX & MI Pro Suite (`MOD 40`, `KOMPLEX` LFO 3/4 + Flavour, `NOTE LOCK` 0..127 MIDI locks, `FFT SPEC` 128-pt radix-2 analyzer, `#46 ORB360` 360-degree spatial orbit panner, `SLICER USER #17`, and `PLAITS+` / `BRAIDS+` Deep Design): Felucca Unleashed `GPL-3.0-only` code paired with Mutable Instruments `plaits/`, `braids/`, and `stmlib/` DSP ([`pichenettes/eurorack`](https://github.com/pichenettes/eurorack), MIT) | GPL-3.0-only / MIT | `firmware/src/unleashed/lote17/{ul_modpro_state.h,ul_modpro.c,ul_modpro_ui.c,ul_wave3_fx.h,ul_wave3_fx.c}`, `firmware/src/unleashed/mi/{ui_mi_pro.c,editor_mi.c,mi_synth.cc,plaits/,braids/,stmlib/}`, `LICENSES/MIT-Rings.txt`, `LICENSE` |
| Wave 4 Synthesis & Performance Suite (`#56 VA PRO` / `VA PRO+` WDF analog filter models inspired by Surge Synth Team [`sst-filters`](https://github.com/surge-synthesizer/sst-filters) GPL-3.0-or-later; `#29 WAVE` / `WAVE+` open-source Surge XT GPL-3.0 wavetables + procedural harmonic tables — **no proprietary PPG ROM data is included or redistributed**; `WAYPNTS` morphing waypoints; `#55 HYPER8` / `H8 MACRO` macro template rigs; calibrated `VOICE`, `VOX SING`, and `SLICE` presets; and Wave 1–4 `ul_help` overlay) | GPL-3.0-only | `firmware/src/unleashed/{eng_wave.c,lote12/eng_hyper8.c,lote12/eng_voxsing.c,lote16/ul_help.*}`, `firmware/src/{eng_formant.c,eng_slice.c}`, `LICENSE` |
| `#57 SEEDS`, `#50 GRNSM` `SFZ1` multi-sampling (clean-room parser inspired by SFZ / TinySoundFont zone concepts), and native `VST3` / `CLAP` / `LV2` DAW plugins (`daw/`): clean-room zero-SDK ABI wrappers (`clap_abi.h` MIT, `lv2_abi.h` ISC, `vst3_abi.h` GPL-3.0-only) + `fl_daw_core` | GPL-3.0-only / MIT / ISC | `firmware/src/unleashed/lote19/eng_seeds.c`, `firmware/src/unleashed/lote06/ul_multisample.{c,h}`, `daw/`, `LICENSE` |
| Clean-Room Engine & DSP Suite (`#58 FRODHES` inspired by `leonardoMirabal/frodhes`, `#59 BS-MONO` inspired by `imijes/bass-something-2` [MPL-2.0] & `Guizmoh/K-WASUB`, `#60 GRIMM` inspired by `GRiMMBIENT/grimm`, `#61 VITALIS` clean-room 256-pt IFFT spectral wavetable inspired by Matt Tytel's `Vital` [GPLv3 — zero code copied], OrganVave B3 `#7 WHEEL` upgrades, Guru-600 1.5 `#48 P600` `PM D2` & 12/24 dB slope, and Space Echo `RE-201` tap curve) | GPL-3.0-only | `firmware/src/unleashed/lote20/{eng_frodhes.c,eng_bs2.c,eng_grimm.c,eng_vitalis.c,ul_wheel_b3.c,ul_guru_b3_ext.h}`, `LICENSE` |
| The parts' split across the two cores, its measurements and hardening after Jangada by zednaked (<https://github.com/zednaked/jangada>); credited in its files | GPL-3.0 | `firmware/src/fx.c`, `tests/c1_host.h`, `tests/dualcore_test.c` |
| DotGothic16 font by The DotGothic16 Project Authors (<https://github.com/fontworks-fonts/DotGothic16>): the browser emulator's knob labels, served with its page (cut to printable ASCII; the font declares no Reserved Font Name) | SIL OFL 1.1 | `web/emu/fonts/DotGothic16-subset.woff`, `LICENSES/OFL-DotGothic16.txt` (also `web/emu/fonts/OFL.txt`) |
| JieLi AC79 SDK by JieLi Technology: three of its files go into every `.fwsc` package (below); none are in this tree | Apache-2.0 | `LICENSES/Apache-2.0.txt` |

On the device, HOME held > ABOUT opens the information screen; turning PRESETS scrolls on into
CREDITS, a short list of these authors, licences and source URLs.

## JieLi SDK files in the packages (Apache-2.0)

A `.fwsc` package made by `tools/build.py` (with `tools/fm1pkg_make.py`; this is the package the
web installer installs) holds three unmodified files from the JieLi AC79 SDK
(<https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK>, `cpu/wl82/tools/`). They are read from your SDK
checkout at build time (see BUILDING.md); no SDK files are in this tree.

| File in the package | What it is |
| --- | --- |
| `uboot.boot` | the first-stage boot loader (SPL) |
| `cfg_tool.bin` | the chip configuration block |
| `eq_cfg_hw.bin` | the default hardware EQ table |

They are licensed under the Apache License, Version 2.0 (`LICENSES/Apache-2.0.txt`), not under
the GPL, and their copyright stays with JieLi Technology. The SDK has no NOTICE file. Apache-2.0
files may be distributed together with GPL-3.0 code; Felucca itself stays GPL-3.0-only.

Every distribution of a package carries the licence texts with it: the release folder
(`tools/build.py --release`) and the site (`web/make_site.py`, next to the package in
`firmware/` and linked from the installer page).

## No vendor material

No M-VAVE material is part of Felucca. The firmware links no vendor code and contains no vendor
data, and the packages hold only Felucca and the three SDK files above. The installer's
"Return to official firmware" holds only the official V15 and V16 files' sizes and SHA-256: you select
the official firmware file you downloaded yourself, and it is checked and installed in your browser,
never uploaded or redistributed.

## Contributions

Contributions are welcome under GPL-3.0-only. Changes to the six engines and the code they
share (`firmware/engines/`) go to the Felucca-Engines repository, under the MIT licence.

## Trademarks

"Felucca" and "Hügelton Instruments" are names of Hügelton Instruments.

"M-VAVE" and "FM-1" are trademarks of their respective owners. Felucca is independent
firmware that runs on FM-1 hardware. It is not affiliated with, endorsed by or supported
by those owners.

## Radio

Felucca never enables the Bluetooth / Wi-Fi radio of the hardware.
