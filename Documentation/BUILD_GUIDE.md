# BUILD_GUIDE.md
## Guía de Compilación Multiplataforma — Graintable Synthesizer

---

## 1. Dependencias Necesarias

- **CMake:** `>= 3.22`
- **Compilador C++20:**
  - **Windows:** Visual Studio 2022 (MSVC v143, x64) o ClangCL.
  - **macOS:** Xcode 15+ (Apple Clang, soporte Universal Binary `arm64;x86_64`).
  - **Linux (desarrollo/pruebas):** GCC 12+ o Clang 16+.
- **Framework:** **JUCE 8.0.9** (descargado automáticamente vía CMake `FetchContent` desde GitHub o apuntado localmente con `-DFETCHCONTENT_SOURCE_DIR_JUCE=/ruta/a/JUCE`). El VST3 SDK viene incluido en JUCE 8.
- **Dependencias adicionales en Linux:** `libasound2-dev`, `libfreetype-dev`, `libfontconfig1-dev`, `libx11-dev`, `libxcomposite-dev`, `libxcursor-dev`, `libxext-dev`, `libxinerama-dev`, `libxrandr-dev`, `libglu1-mesa-dev`, `mesa-common-dev`.

---

## 2. Compilación y Empaquetado en Windows (x64 — VST3 + Standalone + Tests)

```powershell
# Empaquetado automático completo (configura, compila Release, ejecuta ctest y genera Dist\):
powershell -ExecutionPolicy Bypass -File Scripts\package_windows.ps1
```

O manualmente desde Developer PowerShell for VS 2022:
```powershell
cmake -S . -B Builds/Windows -G "Visual Studio 17 2022" -A x64
cmake --build Builds/Windows --config Release --parallel
ctest --test-dir Builds/Windows -C Release --output-on-failure
```

Artefactos generados:
- `Builds/Windows/GraintableSynth_artefacts/Release/VST3/Graintable Synthesizer.vst3`
- `Builds/Windows/GraintableSynth_artefacts/Release/Standalone/Graintable Synthesizer.exe`

Instalación en Windows para Ableton Live / FL Studio:
- Copiar `Graintable Synthesizer.vst3` a `C:\Program Files\Common Files\VST3\`.

---

## 3. Compilación y Empaquetado en macOS (Universal `arm64` + `x86_64` — VST3 + AU + Standalone + Tests)

```bash
# Empaquetado automático completo (Universal arm64+x86_64, ctest y paquete en Dist/):
./Scripts/package_macos.sh
```

O manualmente:
```bash
cmake -S . -B Builds/macOS -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build Builds/macOS --config Release --parallel
ctest --test-dir Builds/macOS -C Release --output-on-failure
```

Artefactos generados:
- `Builds/macOS/GraintableSynth_artefacts/Release/VST3/Graintable Synthesizer.vst3`
- `Builds/macOS/GraintableSynth_artefacts/Release/AU/Graintable Synthesizer.component`
- `Builds/macOS/GraintableSynth_artefacts/Release/Standalone/Graintable Synthesizer.app`

Validación Audio Unit en macOS:
```bash
auval -v aumu GrMs Grnt
```

---

## 4. Compilación en Linux (Entorno de Desarrollo y Verificación DSP/VST3)

```bash
cmake -S . -B Builds/Linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build Builds/Linux --parallel
ctest --test-dir Builds/Linux --output-on-failure
```
