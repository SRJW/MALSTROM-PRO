# KNOWN_LIMITATIONS.md
## Limitaciones Conocidas, Riesgos Técnicos y Estado Final

---

## 1. Diferencias Arquitectónicas Documentadas respecto a Reason Malström
- **Sin recursos propietarios de Reason Studios:** Todas las Graintables (16 tablas iniciales en 8 categorías), curvas de modulador y 25 presets de fábrica (`.gtpreset` JSON) son 100% originales.
- **Sin cables de Rack traseros (CV/Gate/Audio Input externos):** Al operar como instrumento VST3/AU/Standalone independiente, la modulación externa se realiza mediante automatización de parámetros VST3/AU y mensajes MIDI (`Velocity`, `Pitch Bend`, `Mod Wheel`, `All Notes Off`).
- **Curvas internas no publicadas:** Los rangos temporales ADSR (1 ms – 12 s), frecuencia de filtros (20 Hz – 20 kHz), tasas libres de LFO (0.05 – 35 Hz) y las 16 divisiones rítmicas de `Sync` (`8/1` a `1/32`) se implementan mediante curvas musicales calibradas y documentadas en `REFERENCE_SPECIFICATION.md`.

## 2. Riesgos Mitigados en DSP y UI
1. **Aliasing en `Shift` positivo y Shaper:** Mitigado mediante 10 niveles mipmap FFT por grain y oversampling 2x en modos no lineales del `WaveShaper` (`Sine`, `Saturate`, `Clip`).
2. **Clipping involuntario en polifonía densa con Shaper/Filtros resonantes:** Mitigado mediante `softLimit()` transparente por debajo de `0.85` y compresión suave estrictamente acotada a `[-1.0, +1.0]` en salida maestra (verificado en los 25 presets de fábrica).
3. **Zipper noise / clics en automatización:** Mitigado mediante `SmoothedValue` de 15 ms en parámetros continuos, snap de suavizadores en `reset()` por voz y crossfade cosenoidal en `Shift`.

## 3. Verificación Pendiente de Hosts DAW y Binarios Windows/macOS
- Este entorno VM corre sobre **Linux x86_64**, donde se han compilado y verificado la aplicación Standalone, el plugin `.vst3` (escaneo, instanciación, MIDI->Audio real) y todas las pruebas DSP/Presets/UI.
- **No se declara compatibilidad completa con Ableton Live, FL Studio ni macOS AU** hasta ejecutar las compilaciones nativas mediante [Scripts/package_windows.ps1](Scripts/package_windows.ps1) / [Scripts/package_macos.sh](Scripts/package_macos.sh) (o el workflow [build.yml](.github/workflows/build.yml)) y validar manualmente:
  - Carga VST3, tempo sync, automatización y guardado de proyecto en **Ableton Live** y **FL Studio** (Windows/macOS).
  - Validación Audio Unit `auval -v aumu GrMs Grnt` y ejecución Universal (`arm64` + `x86_64`) en **macOS**.
