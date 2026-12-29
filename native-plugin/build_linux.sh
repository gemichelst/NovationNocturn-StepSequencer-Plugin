#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

BUILD_DIR="build-linux"
BUILD_TYPE="${BUILD_TYPE:-Release}"

echo "=== Building Novation Nocturn Autocrap (VST3 + Standalone) ==="
echo "Prerequisites (Ubuntu/Debian):"
echo "  sudo apt install build-essential cmake pkg-config libasound2-dev libfreetype6-dev libx11-dev libxinerama-dev libxrandr-dev libxcursor-dev libwebkit2gtk-4.1-dev libusb-1.0-0-dev"

cmake -S . -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DNOCTURN_ENABLE_LIBUSB=ON

cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" -j"$(nproc)"

echo ""
echo "=== Build Complete ==="
echo "VST3:       ~/.vst3/Novation Nocturn Autocrap.vst3"
echo "Standalone: $BUILD_DIR/NovationNocturnAutocrap_artefacts/$BUILD_TYPE/Standalone/Novation Nocturn Autocrap"
