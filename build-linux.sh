#!/usr/bin/env bash
set -e
echo "============================================"
echo "  Building Morton Rig (Standalone + VST3)"
echo "============================================"
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel

echo ""
echo "[SUCCESS] Build complete!"
echo "Standalone App: build/MortonRigVST3_artefacts/Release/Standalone/Morton Rig"
echo "VST3 Plugin:    ~/.vst3/Morton Rig.vst3"
