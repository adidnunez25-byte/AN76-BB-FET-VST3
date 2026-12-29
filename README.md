# AN-76 BB FET — Compresor VST3 / Standalone

Compresor FET estilo **1176** con diseño y flujo de doble etapa inspirado en **Waves BB Tubes**, creado para el flujo de producción de **Adid Núñez**.

## Características
- **Logo oficial ADID en rojo exacto (`#FF0000`)** integrado desde `Resources/adid-logo.png`.
- **Menú de tamaño de interfaz (Zoom):** `100%`, `125%`, `150%`, `175%` y `200%`.
- **Doble macro central (estilo BB Tubes):**
  - **INPUT (ámbar):** Drive hacia el umbral fijo del FET + saturación de **armónicos pares**.
  - **OUTPUT (rojo):** Ganancia de salida + mordida FET de **armónicos impares**.
- **Núcleo 1176 FET real:**
  - Ratios `4:1`, `8:1`, `12:1`, `20:1` y **`ALL`** (*All-Buttons-In*).
  - Attack `20–800 µs` y Release `50 ms – 1.1 s`.
  - Selector **`REV A · Blue`** / **`REV D · Black`**.
- **Controles de precisión:** `SENS`, `BASS RELIEF` (Sidechain HPF `OFF / 80 / 160 / 250 Hz`), `LOW / HIGH` (`PRE / POST`), `XFMR`, `MIX` paralelo y `ACTIVE / BYPASS`.
- **Medidor VU analógico** conmutable entre `IN`, `GR` y `OUT`.
- **7 Presets incluidos:** *Inicial*, *Acordeón (Presencia)*, *Voz Principal*, *Tambora / Bombo*, *Güira / Aire*, *Mix Bus (Glue)* y *All-Buttons Slam*.

## Cómo compilar

### Opción 1: GitHub Actions (recomendado, sin instalar compiladores)
1. Sube esta carpeta a un repositorio de GitHub (rama `main`).
2. Ve a la pestaña **Actions** → **Compilar AN-76 BB FET VST3**.
3. Descarga el ZIP listo para usar:
   - `AN-76-BB-FET-Windows-VST3.zip` (incluye `.vst3` + `.exe` Standalone)
   - `AN-76-BB-FET-macOS-VST3.zip` (Universal `arm64;x86_64`)

### Opción 2: Local con CMake (Windows / macOS)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target AN76BBFET_VST3 AN76BBFET_Standalone --parallel
```

## Instalación en tu DAW (Windows)
Copia `AN-76 BB FET.vst3` a:
```
C:\Program Files\Common Files\VST3\
```
Luego reescanea plugins en FL Studio, Ableton, Reaper, Studio One o Cubase.
