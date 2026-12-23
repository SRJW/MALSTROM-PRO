# TEST_REPORT.md
## Informe de Verificación Integral — Fases 1 a 6

**Fecha:** 2026-12-23  
**Entorno verificado:** Linux x86_64 (Ubuntu 24.04, GCC 13.3.0, CMake 3.28.3, JUCE 8.0.9, VST 3.7.12)  
**Estado:** Compilación Release limpia sin warnings propios + **100% de pruebas automatizadas aprobadas (`2/2` suites CTest)**.

---

## 1. Artefactos Compilados y Verificados Localmente
- `Builds/Linux/GraintableSynth_artefacts/Release/VST3/Graintable Synthesizer.vst3/Contents/x86_64-linux/Graintable Synthesizer.so`
- `Builds/Linux/GraintableSynth_artefacts/Release/Standalone/Graintable Synthesizer`
- `Builds/Linux/GraintableDSPTests`
- `Builds/Linux/GraintablePluginTests`
- `Resources/FactoryPresets/*.gtpreset` (25 presets originales en JSON)

---

## 2. Resultados de `ctest --test-dir Builds/Linux --output-on-failure`

### 2.1 `GraintableDSPTests` (5.40 s — 100% PASS)
- **Motor Graintable (Fases 1–2):**
  - 16 Graintables originales verificadas en las 8 categorías (`Analog`, `Digital`, `Metallic`, `Organic`, `Vocal-like`, `Noise`, `Textures`, `Experimental`), con 10 niveles mipmap por grain sin valores `NaN`/`Inf`.
  - Pitch fundamental exacto (A3 = 220 Hz, A4 = 440 Hz) invariante bajo `Motion` y `Shift` (`+0.65`, `-0.55`).
  - Mapeo completo de `Index` (0–127), avance continuo con `Motion`, escalado armónico de `Shift` (`0.0197` -> `0.1300` -> `0.3057`) sin clics, *voice stealing* y modo `Legato` híbrido.
- **Módulos de Procesamiento (Fase 3):**
  - `Modulator`: sincronización exacta a PPQ/BPM del host y parada limpia en modo `One Shot`.
  - `MultiModeFilter`: `LP12`, `BP12`, `Comb+` vs `Comb-` (corte de graves en `Comb-` y estabilidad ante alta amplitud y resonancia `0.99`), y `AM`.
  - `WaveShaper`: comportamiento espectral diferenciado y acotado en los 5 modos (`Sine`, `Saturate`, `Clip`, `Quant`, `Noise`).
  - `VoiceRouter`: bypass, paralelo `Osc A` a ambos filtros y serie `Filter B -> Shaper/Filter A`.

### 2.2 `GraintablePluginTests` (31.98 s — 100% PASS)
- **Matriz multi-sample-rate y multi-buffer:** `44100 / 48000 / 88200 / 96000 Hz` × `32 / 64 / 256 / 1024 samples` con automatización de `Index`, `Motion` y `Shift`.
- **Cadena completa + Cambio de Tempo:** `Mod A/B` + cambio dinámico de tempo (`110 -> 165 BPM`), CC1 Mod Wheel, `Shaper` + filtros en serie y persistencia de estado XML.
- **Parámetros y Presets (Fase 5):**
  - Todos los identificadores de parámetros VST3 son únicos (`>= 70` parámetros registrados).
  - Todos los **25 presets de fábrica** (`Init` + 24 presets originales) renderizan audio audible, finito y estrictamente acotado en `[-1.0, +1.0]` sin clipping involuntario.
  - Round-trip JSON `.gtpreset` verificado preservando metadatos y valores exactos.
- **Interfaz Gráfica y Carga VST3 Real (Fases 4 y 6):**
  - Instanciación y renderizado de `GraintableSynthEditor` (no en blanco) y escalado proporcional (`885×488` a `1534×845`).
  - Escaneo, instanciación y procesamiento MIDI->Audio real del binario compilado `Graintable Synthesizer.vst3` mediante `juce::VST3PluginFormat`.

---

## 3. Verificaciones Pendientes Fuera del Entorno Linux Actual
- Compilación nativa en Windows (`Scripts/package_windows.ps1` o CI `build-windows`) y pruebas reales en **Ableton Live** y **FL Studio**.
- Compilación nativa en macOS (`Scripts/package_macos.sh` o CI `build-macos`), validación `auval -v aumu GrMs Grnt` del componente **AU** y pruebas en DAW sobre macOS (Intel + Apple Silicon).
