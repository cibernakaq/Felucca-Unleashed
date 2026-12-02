# Tutorial 05 — Secuenciador Híbrido `Skiff + Tessera`, Arpegiador Moderno y Directo

Desde **`v0.26`**, la sección **`SEQ`** y la sección **`ARP`** siguen un diseño de dos capas pensado tanto para composición precisa por pasos como para improvisación y acompañamiento en vivo en el escenario.

---

## 1. Secuenciador Híbrido: Base `Skiff` + Capa Generativa `Tessera` (`SEQ MIX`)

En Felucca Unleashed **el secuenciador step de `Skiff` es siempre la base** y **`Tessera` trabaja encima** en 4 modos configurables desde **`SEQ > SEQ MIX`** (justo entre `SPICE` y `LIVE GEN`):

### Paso 1: Construye tu Base Rítmica o Melódica (`Skiff`)
- **`STEP` / `DETAIL`:** Graba o edita hasta **`512` pasos** (`32` compases) por pista, con **ligaduras (*ties*) independientes por nota**, condiciones (`1:4`, `FILL`, probabilidad `CHANCE`), **ratchets `x1..x8`** y micro-desplazamiento **`NUDGE` 1/64 (`-32..+31`)**.
- **`NOTES` / `FEEL`:** Cambia la longitud por encima de 256 pasos, añade **flam (`2 ms`)**, captura interpretación humana con **`REC FEEL`**, o cambia dirección (`FWD`, `REV`, `PING`, `RAND`).
- **`TAKE` (`FREE TAKE`):** Toca libremente sin metrónomo; Felucca calcula el BPM por vector de fase y cuantiza tu toma conservando feel y ties.
- **`MOD LNS` y `SPICE`:** Añade `4` carriles continuos de automatización de 512 pasos y mutación no destructiva (`SPICE 0..100%`, revertible a 0 al instante).

### Paso 2: Añade la Capa Generativa encima (`SEQ > SEQ MIX`)
Activa un motor en **`LIVE GEN`** (por ejemplo `EUCLID`, `TURING`, `MARKOV`, `ATLAS` Grids, `CHORD`, `ANSWER`) y vuelve a **`SEQ MIX`** para decidir cómo convive con tus pasos de Skiff:
- **`K1 LAYER` (`OVR` | `FILL` | `HARM` | `ACMP`):**
  - **`OVR` (*Override*):** Modo tradicional; Tessera reemplaza los pasos de la pista.
  - **`FILL` (*Fill Rests*):** Mantiene **intactos** todos tus pasos, acentos y ligaduras de Skiff, ¡y deja que Tessera rellene automáticamente solo los **silencios**!
  - **`HARM` (*Harmony*):** Conserva tu melodía o bajo en Skiff y añade una **segunda voz armónica** generada y cuantizada a la escala de tu pista sobre tus notas (además de adornar silencios).
  - **`ACMP` (*Live Accompaniment*):** Modo estrella para **directo**: mantiene tu patrón base **y escucha en tiempo real las notas que tocas en el teclado/MIDI**, transponiendo y armonizando el acompañamiento generativo alrededor de tu melodía principal.
- **`K2 KEYS<-` (`SELF` | `TRK1..4` | `ANY`):** Elige qué pista de teclado escucha `ACMP` (por ejemplo, pon **`TRK1`** o **`ANY`** en tu pista 2 de bajo/arpegio para que siga el solo que estás tocando en vivo en la pista 1!).

### Paso 3: Si logras una idea ganadora, fíjala al Step (`COMMIT` & `ADD>SQ`)
En **`SEQ MIX`**:
- **`K3 COMMIT`:**
  - **`OVR`:** Sobrescribe N compases con el fraseo generado.
  - **`ADD` (*Merge — Recomendado*):** Conserva tus pasos y micro-timings de `Skiff`, e **inserta** únicamente las notas nuevas generadas en los silencios o añade sus armonías a los acordes existentes.
  - **`APPND` (*Append*):** Añade la nueva frase generada **a continuación** del final actual de tu patrón (`P_SLEN` crece automáticamente hasta `512` pasos).
- **`K4 ADD>SQ`:** Gira **a la derecha (`>`)** para volcar la secuencia al step al instante, o gira **a la izquierda (`<`)** para **Deshacer (`UNDO`)** y volver a tu patrón previo!

---

## 2. Arpegiador Moderno (`ARP` y `ARP PRO`)

Ahora todas las páginas de `ARP` muestran un **visualizador en tiempo real de los 16 últimos pasos disparados**, notas retenidas y puntos de ratchet.

### 5 Nuevos Modos Modernos (`ARP > K1 MODE`)
Además de los `19` modos existentes (incluidos `CHORD`, `TURING`, `INCL`, `TRILL`, `OROSHI`):
- **`19 POLY`:** Arpegio polirrítmico con patrón de acentos y saltos cada 5 pasos desacoplado de la longitud del acorde.
- **`20 EUCLID`:** Puerta Euclidiana *Bjorklund* (avanza notas únicamente en golpes euclidianos, creando síncopas automáticas en silencios).
- **`21 MARKOV`:** Transiciones probabilísticas musicales entre las notas pulsadas (45% paso vecino, saltos de tercera/extremos) que nunca suenan mecánicas.
- **`22 BROKEN`:** Contorno de acorde roto clásico/moderno intercalando terceras y quintas (`0-2-1-3-2-4-3-1`).
- **`23 HOLLOW`:** Énfasis en las voces extremas del acorde saltando el centro (`HBH` / pedal exterior).

### `ARP PRO` (`ARP` → página 4): Aleatoriedad Controlada + Captura `ARP -> SEQ`
- **`K1 RATCH%` (`0..100%`):** Probabilidad de micro-redobles (`x2` o `x3`) dentro del paso actual del arpegiador.
- **`K2 OCT+%` (`0..100%`):** Probabilidad de salto de octava (`+1` / `-1` octava) espontáneo al vuelo.
- **`K3 MUTAT%` (`0..100%`):** *Dice / Mutate* no destructivo: inyecta notas de paso armónicas cuantizadas exactamente a la **Escala (`SCL`)** de la pista.
- **`K4 ARP>SEQ`:**
  - Gira **a la derecha (`>`)** tras improvisar un arpegio que te guste: **captura los últimos 16 pasos reales del arpegiador directamente en el secuenciador `STEP` de la pista** (conservando notas, velocidades y ratchets!).
  - Gira **a la izquierda (`<`)**: deshace la captura si prefieres probar otra toma, o ajusta pulsos Euclidianos (`E1..E16`) superpuestos sobre cualquier modo.

---

## 3. Flujo Rápido de Concierto (Checklist en Vivo)

1. Carga tus sonidos (prueba los presets **`UL`** y **`SX`** en `SAVE > PRST FIND`, explora los **120 presets de `#53 SURGE`**, carga bancos Surge XT `SX_*.u1p` en **`SAVE > FILES > PRST`**, o abre tu propio banco en `SAVE > USER`).
2. Configura capas o splits en **`HOME > PARTS`** (o silencia pistas sin gasto con **`PARTS 2`**).
3. Prepara una base rítmica en **`SEQ > STEP`** (p. ej. pista 4 `DRUM`/`DRUM-X`/`HEX`), pon un acompañamiento vivo **`HARM` / `ACMP`** en pista 2/3, y toca tu melodía principal en pista 1 mientras lanzas cortes con **`FX` hold** o freezes en **`MI FX`** (`FREZ`).
