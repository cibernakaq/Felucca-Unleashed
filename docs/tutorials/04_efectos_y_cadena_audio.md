# Tutorial 04 — Cadena de Efectos (`FX`): Inserts 1→2→3, Reverbs, Delays y Master

Desde `v0.25`, al pulsar **`FX`** las páginas siguen exactamente el recorrido físico del audio, sin nombres repetidos ni saltos confusos:

```text
FX (Envíos) ─▶ SLICER ─▶ INSERT 1 ─▶ INSRT 1M ─▶ INSERT 2 ─▶ INSRT 2M ─▶ INSERT 3 ─▶ INSRT 3M ─▶ DLY ─▶ DLY 2 ─▶ DLY 3 ─▶ REVERB ─▶ CHORUS ─▶ MI FX ─▶ VOCODER ─▶ MASTER ─▶ MASTER 2 ─▶ AFTER
```

---

## 1. Cadena Serie de Triple Insert (`INSERT 1 → INSERT 2 → INSERT 3`)

Cada pista dispone de **3 procesadores de inserción en serie**, cada uno con mezcla húmeda/seca independiente (`INSRT 1M`, `INSRT 2M` con **filtro DJ bipolar**, e `INSRT 3M`) y **44 algoritmos disponibles**:

- **Saturación / Distorsión / Shapers:** `SOFT`, `HARD`, `FOLD`, `FUZZ`, `SFLD`, `RECT`, `HARM`, **`TDRV`** (Wavefolder overdrive Tessera), **`DSTR`** (Destroyer Bitcrush + Fold), **`VINYL`** (polvo, crackle y warp analógico), **`TAPE+` (`#42`)** (histéresis magnética asimétrica + flutter estilo Surge), y **`EXCIT` (`#44`)** (excitador armónico de aire multibanda).
- **Dinámica / EQ / Estéreo:** `COMP`, `LOCMP` (Low-end comp), `EQ3`, **`OTT`** (Compresor multibanda 3 bandas ascendente/descendente tipo Xfer), **`MAXM`** (Maximizador Lookahead), **`TWID`** (ensanchador all-pass estéreo), `WIDE`, `APAN` (Auto-Pan).
- **Modulación y Espectral (`Mutable Instruments` y Clásicos):**
  - `JUNO` (Chorus BBD modos `I`, `II`, `I+II`), **`PHAS8`** (Phaser estéreo de 8 etapas), **`ROTRY` (`#43`)** (cabina Leslie giratoria estéreo dual horn/drum), `PHAS6`, `FLANG`, `CHOR`, `FLUX`.
  - **`WARPS` (`#28`):** Cross-modulation 6× OS y Vocoder integrado.
  - **`FREQS` (`#29`):** Shifter de frecuencia Bode (desafinaciones metálicas/espaciales).
  - `FRMT` (Formantes), `COMB` / `SCRM` (Filtros resonantes y MS-20 Scream), `PITCH` / `PIT2` (Pitch shifter dual).

> **Tip profesional:** Prueba poner `JUNO` o `PHAS8` en `INSERT 1`, `WARPS` o `TDRV` en `INSERT 2`, y `OTT` o `MAXM` al final en `INSERT 3` para un sonido listo de disco dentro de una sola pista.

---

## 2. Envío de Delay Estéreo/Granular (`DLY → DLY 2 → DLY 3`)

- **`DLY`:** Tiempo libre en **`ms` (`35..780 ms`)** o sincronizado a divisiones musicales, feedback y color.
- **`DLY 2`:** Activa modo **`PING`** (Ping-Pong L/R), **`ANLG`** (saturación de cinta con *wow & flutter*), o **`A+PP`**, más pitch-shift en grano (`PITCH -12..+12`), `SPRAY` granular y apertura `WIDE`.
- **`DLY 3`:** Añade mutación **`EV`** (`RAND` u `OCT+` tipo shimmer-delay en las repeticiones).

---

## 3. Los 17 Motores de Reverb y Granular (`REVERB` + `MI FX`)

En **`FX > REVERB`** (con filtro paso alto **`LOCUT`** en `K4` para evitar barro en graves):
- **Clásicas y Algorítmicas:** `ROOM`, `SPRING`, `HALL`, `PLATE`, `FDN8`, `VTINY` (*Airwindows VerbTiny*).
- **Espaciales (`Quantum`):** **`SHIMR`** (octavas brillantes), **`RESO`** (resonador afinado por nota) y **`CLOUD`** (lavado granular estéreo).
- **Mutable Instruments `Clouds` (4 modos reales):**
  - **`CLD:GR`** (Granular), **`CLD:ST`** (Estirado WSOLA), **`CLD:LP`** (Delay en bucle), **`CLD:SP`** (*Spectral Madness* STFT de 4096 puntos).
- **Mutable Instruments `Beads` (4 medios físicos reales):**
  - **`BDS:DT`** (*Dirty Tape* con saturación y deriva), **`BDS:CT`** (*Clean Tape*), **`BDS:VN`** (*Vintage Digital*) y **`BDS:DG`** (Digital puro). Con `SIZE = 127` entra en modo Delay sincronizable.
- **Control dedicado (`FX > MI FX`):** Controla en directo **`PITCH (-24..+24 st)`**, **`DENS`**, **`POS`** y congela el búfer infinito con **`FREZ ON`** mientras tocas sobre una nube congelada!

---

## 4. Vocoder Polifónico de 20 Bandas (`FX > VOCODER`)

Convierte **cualquier pista polifónica** (`PROPHET`, `MARE`, `RODEO`, `ANALOG`, `DWAVE`) en portadora del vocoder `warps::Modulator`:
1. Selecciona **`MOD SRC`**: elige otra pista interna (por ejemplo una batería en `T4` o tu voz/sintetizador en `T2`, activando `MUTE MOD` si no quieres oírla en seco) o elige **`EXT`** (entrada de audio en vivo `ain1` de Remote FM-1!).
2. Ajusta **`FRMNT`** (`-50..+50`) para cambiar el género/tamaño vocal, **`REL`** y **`MIX`**.

---

## 5. Chorus Global, Punch-In y Master Bus (`CHORUS`, `MASTER`, `AFTER`)

- **`CHORUS`:** Incluye conmutador **`BBD` + `HISS`** analógico real para un ancho cálido estilo vintage.
- **`MASTER` / `MASTER 2`:**
  - **`COMP`:** `GLUE`, `PUNCH`, `PUMP`, `LIMIT`, `MAX`.
  - **`WARM` y `BMONO`:** Saturación armónica cálida y mono por debajo de graves para clubes.
  - **`DUCK` (`MASTER 2`):** Sidechain disparado internamente por los bombos de `DRUM` / `DRUM-X`, por nota MIDI de otro canal, o por pulso automático **`PUMP`**.
- **Atajos de directo:** Pulsa dos veces rápido **`PLAY`** para ejecutar **`STOP ALL`** (corte limpio de colas de FX en 25 ms). Mantén **`FX`** y pulsa teclas blancas `F3..G5` para lanzar efectos momentáneos (`FLANGER`, `PHASER`, `THROW`, `PF_GATE`, `PF_DUB`, `STUT 1/8`, `STUT 1/16`, `PITCH DIVE`, `VIBRATO`).
