#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/Builds/macOS"
DIST_DIR="${ROOT_DIR}/Dist/GraintableSynth-macOS-Universal"

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0

cmake --build "${BUILD_DIR}" --config Release --parallel
ctest --test-dir "${BUILD_DIR}" -C Release --output-on-failure

rm -rf "${DIST_DIR}"
mkdir -p "${DIST_DIR}"

cp -R "${BUILD_DIR}/GraintableSynth_artefacts/Release/VST3/Graintable Synthesizer.vst3" "${DIST_DIR}/"
cp -R "${BUILD_DIR}/GraintableSynth_artefacts/Release/AU/Graintable Synthesizer.component" "${DIST_DIR}/"
cp -R "${BUILD_DIR}/GraintableSynth_artefacts/Release/Standalone/Graintable Synthesizer.app" "${DIST_DIR}/"
cp -R "${ROOT_DIR}/Resources/FactoryPresets" "${DIST_DIR}/FactoryPresets"

echo "macOS Universal package created at: ${DIST_DIR}"
echo "To install:"
echo "  cp -R \"${DIST_DIR}/Graintable Synthesizer.vst3\" ~/Library/Audio/Plug-Ins/VST3/"
echo "  cp -R \"${DIST_DIR}/Graintable Synthesizer.component\" ~/Library/Audio/Plug-Ins/Components/"
echo "  auval -v aumu GrMs Grnt"
