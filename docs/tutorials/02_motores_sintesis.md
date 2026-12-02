# Tutorial 02 — Guía Maestra de los 53 Motores de Síntesis

**Felucca Unleashed (`v0.33`)** incluye **53 motores seleccionables** (los 13 originales + `ADPCM` + 39 motores Unleashed, culminando en **`#53 SURGE`**) que comparten **32 voces dinámicas**, más un sistema **Dual-Engine (`ENG B`)** que permite combinar un segundo motor por voz encima de cualquiera de los 53 principales.

---

## 1. Las 6 Familias de Motores (`ENGINE_ORDER`)

Al navegar en `PRESETS` o manteniendo pulsado `EDIT`, los motores aparecen agrupados por carácter sonoro:

### Familia 1 — Analógicos Clásicos y Virtual-Analog
- **`ANALOG`:** Motor VA clásico rápido y nítido, ahora con página dedicada **`EDIT > FILTER`** con curva Bode gráfica en tiempo real (`LP` / `BP` / `HP`).
- **`P600` (`#48`, Guru-600):** Emulación completa del **Prophet-600** (dual VCO CEM3340, filtro Curtis 4 polos, Poly-Mod, 255 presets e importación `.syx`).
- **`P5 REV4` (`#32`, Saadet):** Emulación del **Prophet-5 Rev 4** con conmutador de filtro **`SSI` (Rev 1/2)** vs **`CURTIS` (Rev 3/4)**, sobremuestreo 2×, deriva térmica `VINTAGE` y auto-oscilación real.
- **`RODEO` (`#44`, Stallion):** Inspirado en **Oberheim OB-Xa / OB-8** (32 voces, Hard Sync, X-Mod lineal, filtro SVF 6 modos con auto-oscilación en `RES 124..127`).
- **`MARE` (`#45`, Stallion):** Inspirado en **Moog Matriarch** (4 VCO por voz, filtro doble escalera estéreo `SPACE`/`SPLT` y modo parafónico).
- **`SEM` (`#41`, Caravel):** Oberheim SEM de 2 osciladores y filtro variable continuo `LP ↔ NOTCH ↔ HP`.
- **`HADES` (`#42`, Caravel):** Bajo analógico estilo Dreadbox Hades con 2 sub-divisores, filtro de 3 polos (`18 dB/oct`), `BODY` en 120 Hz y overdrive interno.
- **`JUNO`, `PROPHET`, `CS80`, `SUPER`, `STRINGS`, `ENSEMB`, `ACID`:** Polifónicos y bajos ácidos (`Open303` / `KR-106`) calibrados para acordes densos o líneas de bajo con slide.

### Familia 2 — Híbridos Multi-Algoritmo, FM y Fase
- **`SURGE` (`#53` — *Nuevo en v0.30–v0.33*):** Sintetizador híbrido de **16 voces** con **6 arquitecturas** inspiradas en Surge XT (`CLAS` saw/pulse morph + unísono, `MODRN` PolyBLEP hard sync + sub, `WINDW` formantes con ventana, `ALIAS` digital metálico/quantizado, `FM3` de 3 operadores y `WTBL` morph espectral de 4 frames) + filtro Simper ZDF SVF y **120 presets integrados** (incluyendo 92 presets Surge XT Factory auditados). Además, desde **`SAVE > FILES > PRST`** puedes abrir los **15 bancos `SX_*.u1p` (611 presets Surge XT)** de `data_pack/`.
- **`FMX` (`#46`, Stallion):** Sintetizador FM/PM/Ring de **6 operadores** con **10 formas de onda** y **40 algoritmos** (supera la FM tradicional de 1 sola seno).
- **`HYBRID` (`#47`, Stallion):** **3 osciladores × 10 modos**, filtro dual (incluyendo escalera) y matriz interna de 16 rutas + 4 macros.
- **`FM6`:** FM de 6 operadores compatible DX7, con bancos **FuMi-1 japoneses** + **ZEN-1** + banco de usuario **DX7 VMEM de 32 slots** `.syx`.
- **`CZ`, `TONE`, `PHASE`, `TRIO`, `WHEEL`:** Distorsión de fase Casio, FM de 3 operadores y órgano drawbar.

### Familia 3 — Wavetables, Aditivos y Retro-Digitales
- **`DWAVE` (`#49`, DUELL):** **26 tablas armónicas band-limited** (`19 × 64` armónicos) + **`3` slots de usuario (`USR1..3`)** cargables desde `/data/wavetables/` (`.wt` formato nativo **`"vawt"` Surge XT `int16`/`float32`** o `.wav` — tienes **`177` `.wt`** listas en `data_pack/`), con `BEND`, `Hard SYNC` PolyBLEP y cuantizador por escalones `STEPS`.
- **`ADDTV` (`#33`, Quantum):** Sintetizador **aditivo de 8 parciales** a 32 voces con estiramiento inarmónico (`STRC`) y decaimiento independiente por parcial.
- **`WAVE`, `WSEQ`, `VECTOR`, `VPS`, `TERRAIN`, `SID`, `LOFI`:** Wavetable PPG, secuenciación de ondas, síntesis vectorial de 4 esquinas, Terrain y chip SID 6581/8580.

### Familia 4 — Modelado Físico y Quinteto Mutable Instruments
- **`PHYS 2` (`#51 WGUIDE` — *Nuevo en v0.27*):** Modelado físico avanzado en guía de ondas de 8 voces + **cuerpo resonador acústico y cuerdas simpáticas (`BODY` / `SYMP`)**, con 4 topologías reales:
  - `STRBOW`: Cuerda frotada continua stick-slip tipo Helmholtz (`SOLO CELO`, `VIOLN BOW`, `ERHU SILK` — sostiene mientras pulses la tecla).
  - `AIRJET`: Flauta/tubo de aire con borde no-lineal (`SHAKUHACH`, `CONCRT FL`, `BAMBOO PP`).
  - `PLUCK+`: Cuerda punteada rígida con filtro dispersivo *allpass* y peine de pastilla (`12-STRING`, `SITAR SYM`, `HARPSCHRD`).
  - `BARBEL`: Baqueta acoplada a banco modal de 4 modos inarmónicos (`MARIMBA W`, `GAMELAN 2`, `TUBL BELL`, `TIBET BWL`).
- **`PHYS` (`#9`):** Motor físico original (Modal, String, Membrane, Sympathetic) conservado al 100% + banco Stallion.
- **`PRISM` (`#35`):** Los **24 modelos oficiales de MI Plaits** (`VA`, `WAVE` 8×8, `FM6 A/B/C`, `SWARM`, `CHORD`, `SPECH`, etc.).
- **`MACRO` (`#38`):** Los **48 algoritmos de MI Braids** con 2× sobremuestreo.
- **`ELEM` (`#36`):** Síntesis modal **MI Elements** + voz *Ominous* polifónica.
- **`RINGS` (`#37`):** Los **6 modos del resonador MI Rings** + reverb integrada.
- **`BEADS` (`#39`):** Síntesis granular por wavetable oculta de **12 bancos × 4 calidades** (`4BIT` a `16BT`).
- **`PLAITS` (`#25`):** 4 modelos clásicos rápidos a 12 voces.

### Familia 5 — Vocales, Granulares, Samplers y Ruido
- **`VOX PRO` (`#52 FOF` — *Nuevo en v0.27*):** Motor vocal polifónico de 12 voces que combina **wavelets FOF** (*Fonction d'Onde Formantique*) síncronas al pitch + **banco de 5 formantes** + consonantes explosivas (`CONS`) + resonancia nasal (`NASAL`) + subarmónico gutural (`GROWL` estilo canto difónico Tuvano) en **7 tractos vocales**: `SOPRAN`, `ALTO`, `TENOR`, `BASS`, `CHILD`, `ROBOT`, `CYBRG`. Con **glide de diptongo (`GLIDE`)** automático al atacar cada nota!
- **`VOICE` (`#5`):** Motor de 3 formantes clásico conservado intacto + presets Stallion.
- **`GRNSM` (`#50 GrainSampler`):** Motor polifónico de 32 voces y **8 modos**: `SAMPLE`, `SCAN`, `CLOUD`, `HIT`, `FREEZE`, `SPLAT`, `STRTCH` (WSOLA sin cambiar afinación) y **`LIVEIN`** (sampling en tiempo real de la entrada `ain1`), usando bancos ROM + **`USR1..USR4`** cargados desde `/data/samples/*.wav`!
- **`SAMPLE`, `ADPCM`, `SLICE`, `GRAIN`, `STRETCH`, `DRONE`, `NOISE`:** Samplers multisegmento, time-stretcher FFT y redes acopladas de drones.

### Familia 6 — Percusión (`DRUM`, `DRUM-X`, `HEX`)
- **`DRUM` (`#10`):** 44 kits de 8 pistas GM (incluyendo 808/909/X0X), mezclador **`LANE MIX`** por instrumento y kit configurable **`KIT USR`**.
- **`DRUM-X` (`#34`):** 12 kits morfeables continuamente entre **Kit A ↔ Kit B**.
- **`HEX` (`#40`):** Percusión digital estilo Erica Synths LXR-02 con transitorios de click, SVF y saturación por canal.

---

## 2. Multiplicador de Poder: `Dual-Engine (ENG A + ENG B)`

En **`EDIT > DUAL ENG`**, activa `ENG B` (`VA`, `WTBL`, `FM2`, `PLCK`, `PRSM`, `SAWS`, `NOIS`) en *cualquier* pista y elige una de **5 topologías a 44.1 kHz**:
1. **`LYR`:** Suma balanceada clásica de dos motores por voz.
2. **`FLTFM`:** `ENG B` modula la frecuencia de corte del filtro a velocidad de audio.
3. **`XFM`:** Modulación de fase *Through-Zero* de `ENG A` modulada por `ENG B` sample a sample.
4. **`WRPS`:** Plegado / multiplicación en anillo diodo estilo `MI Warps`.
5. **`VLKY`:** Fundido dinámico por **Velocidad** o **Altura de nota** (`XMOD`).

> **Consejo:** Usa **`SAVE > PRST FIND`** y busca **`U L`** o **`S X`** para probar de golpe los **34 presets `"UL ..."` + 10 `"SX ..."` Showcase** (más los **120 presets de `#53 SURGE`**) que ya traen combinaciones listas de `ENG B`, `Twin Filter`, `FolderADAA`, `Tides2`, `MSEG` y `INSERT 1..3`.
