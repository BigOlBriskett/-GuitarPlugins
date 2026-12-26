#!/usr/bin/env bash
set -e
echo "============================================"
echo "  Building Morton Rig (Standalone + VST3 + AU)"
echo "============================================"

if ! command -v git >/dev/null 2>&1; then
  echo "[ERROR] Git not found. Run: xcode-select --install"
  exit 1
fi
if ! command -v cmake >/dev/null 2>&1; then
  echo "[ERROR] CMake not found. Run: brew install cmake"
  exit 1
fi

cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --parallel

echo ""
echo "[SUCCESS] Build complete!"
echo "Standalone App: build/MortonRigVST3_artefacts/Release/Standalone/Morton Rig.app"
echo "VST3 Plugin:    ~/Library/Audio/Plug-Ins/VST3/Morton Rig.vst3"
echo "AU Plugin:      ~/Library/Audio/Plug-Ins/Components/Morton Rig.component"
