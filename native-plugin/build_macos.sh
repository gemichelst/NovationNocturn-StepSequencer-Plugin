#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

BUILD_DIR="build-macos"
BUILD_TYPE="${BUILD_TYPE:-Release}"

echo "=== Building Novation Nocturn Autocrap (AU + VST3 + Standalone) ==="
echo "Tip: install libusb for optional direct USB I/O: brew install libusb pkg-config"

cmake -S . -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DNOCTURN_BUILD_UNIVERSAL=ON \
  -DNOCTURN_ENABLE_LIBUSB=ON

cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" -j"$(sysctl -n hw.ncpu)"

echo ""
echo "=== Build Complete ==="
echo "VST3:       ~/Library/Audio/Plug-Ins/VST3/Novation Nocturn Autocrap.vst3"
echo "AU:         ~/Library/Audio/Plug-Ins/Components/Novation Nocturn Autocrap.component"
echo "Standalone: $BUILD_DIR/NovationNocturnAutocrap_artefacts/$BUILD_TYPE/Standalone/Novation Nocturn Autocrap.app"
echo ""
echo "Tip: If Logic Pro or Ableton does not show the AU right away, run:"
echo "  killall -9 AudioComponentRegistrar"
