# Tutorial 01 — Primeros Pasos, Controles Generales y Navegación Rápida

Bienvenido a **Felucca Unleashed (`v0.33`)**, una estación de síntesis polifónica de **32 voces**, **4 pistas multitímbricas** y **53 motores** diseñada exclusivamente para **Remote FM-1 (`v0.3.0+`)** en Android.

---

## 1. Filosofía del Flujo de Trabajo

Desde `v0.25`, todo el panel está organizado siguiendo el **flujo natural de la señal de audio** y una navegación ultrarrápida con una sola mano:

1. **Perilla `SELECT` (por defecto):** Gira entre páginas dentro del grupo actual sin alterar el tempo por accidente.
2. **`GLO` + `SELECT`:** Mantén pulsado **`GLO`** y gira **`SELECT`** para cambiar el **BPM** al vuelo desde *cualquier* página. (También puedes ajustar el BPM directo en `HOME → CLOCK` con `K1`).
3. **Barra inferior de color:** Cada familia de botones (`ENV`, `LFO`, `FX`, `SCL`, `EDIT`, `SAVE`, `ARP`, `SEQ`, `HOME`) muestra una barra de color temática encima del pie de pantalla para ubicarte de inmediato.

---

## 2. Anatomía del Panel y Botones de Familia

| Botón / Grupo | Función Principal | Atajo manteniendo pulsado (`HOLD`) |
| --- | --- | --- |
| **`HOME`** | `HOME` → `MIXER` → `CLOCK` → `PARTS` → `PARTS 2` | `MENU` del sistema (Audio, MIDI, Pantalla, Info) |
| **`EDIT`** | Parámetros del motor (`EDIT 1/2`), `FILTER`, `VOICE`, `DUAL ENG` | Selector rápido de motores (`SAVE > PRESETS` por familia) |
| **`ENV`** | Envolvente `ENV` → `ENV DEST` → `CYCLE` → `ENV 2` → `TIDES 2` → `MSEG` | Atajos `ENV + PRESETS` (×10) / `ENV + KNOB` (reset) |
| **`LFO`** | `LFO` → `LFO 2` → `LFO DEST` → `MOD` → `MOD 24` → `SHAPER` → `CORDS` | LFO momentáneo en vivo |
| **`FX`** | Cadena en orden: `FX` → `SLICER` → `INSERT` → `INSRT 1M` → `INSERT 2..3` → `DLY` → `REVERB` → `CHORUS` → `MASTER` | Capa de interpretación **FX Punch-In** en teclas blancas + Mute en negras |
| **`SCL`** | `SCL` → `CHORD` (`LATCH`/`MEM`) → `TUNING` → `MICRO` → `STRUM` → `FOLLOW` | Transposición / raíz rápida en teclado |
| **`SAVE`** | `USER` → `PRESETS` → `PRST FIND` → `PHRASES` → `PROJECT` → `FILES` (7 carpetas incl. `WTAB`/`SAMP`/`PRST`) → `MORPH` → `MACROS` → `XYZ PAD` | `Undo` (deshacer última carga/edición) |
| **`ARP`** | `ARP` → `ARP 2` → `ARP 3` (`OROSHI`) → **`ARP PRO`** | Ajuste rápido del arpegiador |
| **`SEQ`** | Base **`Skiff`** (`STEP`, `DETAIL`, `NOTES`, `FEEL`, `TAKE`, `AUTOMATION`, `MOD LNS`, `SPICE`) → **`SEQ MIX`** → **`Tessera`** (`LIVE GEN`, `EVOLVE`, `TWEAK`, `LOGIC`) | Longitud, swing y gate rápidos |

---

## 3. Buscador Avanzado de Presets (`SAVE > PRESETS`, `PRST FIND` y `FILES > PRST`)

Con **más de 1,500 presets integrados** (+ **611** presets Surge XT cargables desde `/data/presets/`), buscar sonidos por nombre u orden alfabético es inmediato:

### Paso A: Explorar por Motor o Categoría (`SAVE > PRESETS`)
- `K1`: Recorre presets filtrados.
- `K2`: Cambia de motor de síntesis.
- `K3`: Marca o desmarca **Favorito (`FAV`)**.
- `K4`: Cambia el filtro de lista (`ALL`, `FAV`, `BASS`, `LEAD`, `PAD`, `PLUCK`, `KEYS`, `DRUM`, `FX`, `INIT`, etc.).
- Pulsando **`OCT+`** en `PRESETS` o `PRST FIND`: Activa o desactiva el **Orden Alfabético (`SORT: A-Z` / `DEFAULT`)** sin perder la reproducción en vivo al desplazar `K1`.

### Paso B: Buscar por hasta 4 letras (`PRST FIND`)
1. Pulsa `SAVE` dos veces (o gira `SELECT` +1 desde `PRESETS`) para abrir **`PRST FIND`**.
2. Gira **`K1` (`CH 1`)**, **`K2` (`CH 2`)**, **`K3` (`CH 3`)**, **`K4` (`CH 4`)** para elegir letras o dígitos (`A-Z`, `0-9`, espacio/comodín).
   - Por ejemplo: escribe **`B E L L`** para listar campanas en segundos, **`U L`** (`K1=U`, `K2=L`) para ver los **34 presets Showcase `"UL ..."`**, o **`S X`** para listar los showcases de **Surge XT** al instante!
3. Pulsa **`PRESETS`** para volver a audicionar la lista ya filtrada con `K1`.
4. Pulsa **`OCT-`** dentro de `PRST FIND` para limpiar el filtro de búsqueda en un toque.
5. Para explorar la **librería externa completa de 611 presets Surge XT (`SX_*.u1p`)**, abre **`SAVE > FILES`**, gira `K2 TYPE` hasta **`PRST`**, elige un banco (`SX_LEADS.u1p`, `SX_PADS.u1p`, etc.) y pulsa **`LOAD`** para navegar todos sus presets en memoria (elige `< BACK` + `LOAD` para volver al índice de bancos).

---

## 4. Multitímbrico de 4 Pistas (`PARTS` y `PARTS 2`)

Pulsa `HOME` hasta llegar a **`PARTS`**:
- **`MONO`:** Tocas solo la pista seleccionada (`ALGO` / `TRK` o `MIXER`).
- **`LAYER`:** Apila 2, 3 o las 4 pistas a la vez (`1+2`, `123`, `ALL`, etc.) con crossfade por velocidad (`XFADE`) opcional en `MACROS 2`.
- **`SPLIT`:** Divide el teclado en zona `LOW` y `HI` alrededor del punto **`SPLIT`** (`C1..C7`).
- **`PARTS 2`:** Enciende o apaga (`PART ON/OFF`) cada pista sin perder tu mezcla ni gastar CPU; una pista apagada aparece atenuada pero conserva su configuración.

---

## 5. Curvas Perceptuales (`MENU > AUDIO > CURVE`)

Por defecto viene activo **`PRO`**: los potenciómetros de `LEVEL`, `DIST`, envíos de `FX`, resonancia `RES` y envolventes `ADSR` responden con escalado musical logarítmico/cuadrático (evitando saltos bruscos abajo y aplastamiento arriba). Si cargas un proyecto antiguo y quieres la respuesta matemática original, cambia a **`STOCK`**.
