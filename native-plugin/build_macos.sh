#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

BUILD_DIR="build-macos"
BUILD_TYPE="${BUILD_TYPE:-Release}"
DEPLOY_TARGET="${MACOSX_DEPLOYMENT_TARGET:-11.0}"
UNIVERSAL="${NOCTURN_BUILD_UNIVERSAL:-ON}"

# Clear shell compiler/linker overrides (e.g. old Homebrew gcc/llvm/qt/iconv
# flags in ~/.zshrc or ~/.bash_profile) that cause libc++ header/ABI mismatches
# when building juceaide with AppleClang. Keep PKG_CONFIG_PATH for libusb.
unset CC CXX CFLAGS CXXFLAGS CPPFLAGS LDFLAGS \
      CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH OBJC_INCLUDE_PATH \
      LIBRARY_PATH SDKROOT MACOSX_DEPLOYMENT_TARGET \
      CMAKE_PREFIX_PATH CMAKE_INCLUDE_PATH CMAKE_LIBRARY_PATH

APPLE_CC="$(xcrun --find clang)"
APPLE_CXX="$(xcrun --find clang++)"
APPLE_SDK="$(xcrun --show-sdk-path)"

echo "=== Building Novation Nocturn Autocrap (AU + VST3 + Standalone) ==="
echo "Compiler: $APPLE_CXX"
echo "SDK:      $APPLE_SDK"
echo "Target:   macOS $DEPLOY_TARGET (universal: $UNIVERSAL)"
echo "Tip: install libusb for optional direct USB I/O: brew install libusb pkg-config"

# Only clear stale CMake/juceaide state if juceaide hasn't been built yet (or CLEAN_BUILD=1).
JUCEAIDE_BIN_1="$BUILD_DIR/_deps/juce-build/tools/extras/Build/juceaide/juceaide_artefacts/Debug/juceaide"
JUCEAIDE_BIN_2="$BUILD_DIR/_deps/juce-build/extras/Build/juceaide/juceaide_artefacts/Debug/juceaide"
if [[ "${CLEAN_BUILD:-0}" == "1" || ( ! -x "$JUCEAIDE_BIN_1" && ! -x "$JUCEAIDE_BIN_2" ) ]]; then
  rm -rf "$BUILD_DIR/CMakeCache.txt" \
         "$BUILD_DIR/CMakeFiles" \
         "$BUILD_DIR/tools" \
         "$BUILD_DIR/_deps/juce-build"
fi

cmake -S . -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DCMAKE_C_COMPILER="$APPLE_CC" \
  -DCMAKE_CXX_COMPILER="$APPLE_CXX" \
  -DCMAKE_OSX_SYSROOT="$APPLE_SDK" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$DEPLOY_TARGET" \
  -DNOCTURN_BUILD_UNIVERSAL="$UNIVERSAL" \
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
