# Tutorial 03 — Esculpido Sonoro: Filtros ZDF, Envolventes, LFOs y Super-Matriz

En **Felucca Unleashed** todas las pistas comparten una arquitectura de modulación unificada y un flujo ordenado de edición (**Señal → Filtro → Envolventes → LFOs → Matriz**).

---

## 1. Filtros: Del Motor al `Twin Filter` ZDF/Z-Plane

### Filtro del Motor (`EDIT > FILTER`)
Si usas `ANALOG` (o los parámetros propios `CUT`/`RES` de motores como `RODEO`, `MARE`, `P5 REV4`, `JUNO`, `P600`, `DWAVE` o `GRNSM`), **`EDIT > FILTER`** muestra una **curva Bode interactiva en vivo** (`LP`, `BP`, `HP`) donde ves en pantalla la inclinación, frecuencia de corte y pico de resonancia.

### Filtro Gemelo Universal (`EDIT > TWIN FLT` y `TWIN 2/2`)
Funciona **en todas las pistas de los 53 motores**, colocado por voz justo antes de la salida:
- **16 Tipos (`TYPE`):** `OFF`, `LP`, `BP`, `HP`, `NOTCH`, `LADDR` (Moog 4 polos), `COMB`, **`OBX12`**, **`OBX24`** (Oberheim ZDF con saturación Newton-Raphson), **`K35`** (MS-20 agresivo), **`DIODE`** (TB-303/EMS), **`ZPLAN`** (Airwindows 4 etapas), **`COMBB`** (Comb bipolar), y los modos no lineales de Surge XT (**`CWARP`**, **`RWARP`** y **`TRIPL`** de 3 polos).
- **Enrutamiento (`TWIN 2/2`):** En **`SERI`** (serie: oscurece y da filo tras el filtro principal) o **`PARA`** (paralelo: suma o mezcla `BLEND` dos caracteres distintos). **`LINK ON`** enlaza el movimiento del cutoff principal con `CUT2`.

### Saturación ADAA (6 Formas), Ring Mod y Filter FM (`EDIT > AUDIO FM`)
- **`FM SRC` (`OFF`, `OSC`, `SUB`, `TIDES`, `NOISE`) & `FM AMT` (`-100..+100%`):** Modula la frecuencia de corte del `Twin Filter` a **44.1 kHz** hasta `±48` semitonos para timbres metálicos, vocales o campanas ácidas.
- **`FOLD` (`FolderADAA` — pulsa `GLO + K3` para elegir curva):** **6 moldeadores antiderivativos (ADAA)** sin aliasing (`FOLD`, `ASYM`, `SIN`, `WEST`, `CHEB`, `SOFT`) para engordar ondas simples sin aliasing digital.

---

## 2. Envolventes en Orden Lógico (`ENV`)

Pulsa **`ENV`** para avanzar paso a paso por todas las envolventes:
1. **`ENV`:** Envolvente principal `ATK / DEC / SUS / REL` con área sombreada en gráfico.
2. **`ENV DEST`:** Envíos rápidos a `PITCH`, `CUTOFF`, `SHAPE` y `ESYNC`.
3. **`CYCLE` / `CYCLE 2`:** Envolvente cíclica universal (`LOOP` o `ONCE`, `RISE`, `FALL`, `CURVE` cuadrática).
4. **`ENV 2`:** Envolvente de modulación secundaria (`MS_ENV2`).
5. **`TIDES 2` (`ENV > TIDES 2`):** Generador de pendiente Mutable Instruments con modos `AD`, `AR`, `LOOP` y **`AUDIO`** (oscilador `1V/oct` de 20 Hz a 10 kHz sincronizable al teclado!).
6. **`MSEG` (`ENV > MSEG`):** Envolvente multipunto editable de **8 nodos** con bucle **`OFF` / `ONE` / `LOOP` / `PING`** y curvatura independiente por segmento (ideal para pads evolutivos y ritmos modulados sin depender del secuenciador).

---

## 3. LFOs, Shaper de 16 Nodos y Super-Matriz (`LFO`)

Pulsa **`LFO`** para recorrer en orden:
1. **`LFO` → `LFO 2` → `LFO DEST` → `LFO 2A` / `LFO 2B`:** Dos LFO completos por pista con formas clásicas más **`CHAO`** (caos no repetitivo) y **`SHAP`** (curva personalizada).
2. **`SHAPER` (`LFO > SHAPER`):** Editor visual de **16 nodos** (`RAMP` lineal, `STEP` escalonado tipo Sample&Hold rítmico, `SMTH` coseno suave) usable tanto en `LFO 1` como en `LFO 2`.
3. **`CORDS` y `TIDE SWM` (`Tessera`):** `16` cables modulares por pista con **3 atractores de caos Sprott (`TIDE 1..3`)**, bandada asíncrona de 8 osciladores (`SWARM 1..8`) y `MOD SCOPE` de 112 columnas en vivo.
4. **`MOD 24` y `MOD ADV` (Super-Matriz de 24 ranuras):**
   - **Más de 45 fuentes (`SM_SRC_*`):** LFO 1/2, ENV 1/2, `CYCLE`, `MSEG`, `ML1..ML4`, `TIDE 1..3`, `SWARM 1..8`, **`ENVF`** (seguidor de envolvente de audio en vivo), **`ALT`** (polaridad alternada `-1/+1` por cada nota tocada), Macros `MAC 1..5`, `PAD X/Y/Z`, Velocidad, Keytrack, Aftertouch normal, **Poly-Aftertouch (`0xA0`)** y **Slide MPE (`CC74`)**.
   - **Curvas y Polaridad (`MOD ADV`):** Escoge curva **`LIN` / `EXP` / `LOG` / `S-CRV` / `STEP`** y polaridad **`BI` / `UNI` / `ABS` / `GATE`**, ¡e incluso modula la intensidad **`M1..M24 AMT`** de otra ranura en modo `ADD` o `VCA`!

---

## 4. Macros Universales y `XYZ Touch Matrix` (`SAVE > MACROS` / `XYZ PAD`)

- **5 Macros (`TIMBR`, `ENV`, `FILTR`, `CHAR`, `MOTN`):** Transforman cualquier motor coherente y musicalmente al instante desde `SAVE > MACROS` o MIDI `CC 56..60`.
- **`XYZ PAD` (`CC 85..88`):** Superficie táctil X/Y/Z en directo con **`HOLD`** para congelar texturas y hasta 3 rutas directas en `XYZ MAP` (además de entrar directo a la Super-Matriz como `PADX`, `PADY`, `PADZ`).
