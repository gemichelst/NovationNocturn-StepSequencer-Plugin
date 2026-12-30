#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

APP_VERSION="1.0.0"
BUILD_DIR="build-macos"
BUILD_TYPE="${BUILD_TYPE:-Release}"
DEPLOY_TARGET="${MACOSX_DEPLOYMENT_TARGET:-11.0}"
UNIVERSAL="${NOCTURN_BUILD_UNIVERSAL:-ON}"
DIST_DIR="dist-macos"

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

echo "=== Building NOCTURN.sequencer v${APP_VERSION} (AU + VST3 + Standalone) ==="
echo "Compiler: $APPLE_CXX"
echo "SDK:      $APPLE_SDK"
echo "Target:   macOS $DEPLOY_TARGET (universal: $UNIVERSAL)"
echo "USB:      Built-in macOS IOKit direct USB driver enabled (zero-daemon, arm64 + x86_64)"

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

# ---------------------------------------------------------------------------
# Package built artifacts into release ZIP archives under ./dist-macos/
# ---------------------------------------------------------------------------
echo ""
echo "=== Packaging Release Archives -> ./$DIST_DIR/ ==="
rm -rf "$DIST_DIR"
mkdir -p "$DIST_DIR"

ARTEFACTS_DIR="$BUILD_DIR/NovationNocturnAutocrap_artefacts/$BUILD_TYPE"

package_bundle() {
  local label="$1"
  local src_dir="$2"
  local pattern="$3"
  local out_zip="$DIST_DIR/$4"

  if [[ ! -d "$src_dir" ]]; then
    echo "ERROR: Expected build directory not found: $src_dir"
    exit 1
  fi

  local bundle_path
  bundle_path="$(find "$src_dir" -maxdepth 1 -name "$pattern" | head -n 1 || true)"
  if [[ -z "$bundle_path" ]]; then
    echo "ERROR: No '$pattern' bundle found inside $src_dir"
    exit 1
  fi

  # ditto preserves symlinks, frameworks, executable bits, and signatures cleanly.
  ditto -c -k --sequesterRsrc --keepParent "$bundle_path" "$out_zip"
  echo "  [$label] $(basename "$bundle_path") -> $out_zip ($(du -h "$out_zip" | cut -f1 | tr -d ' '))"
}

package_bundle "Standalone" "$ARTEFACTS_DIR/Standalone" "*.app"       "NOCTURNsequencer-STANDALONE_mac.zip"
package_bundle "VST3"       "$ARTEFACTS_DIR/VST3"       "*.vst3"      "NOCTURNsequencer-VST3.zip"
package_bundle "AU"         "$ARTEFACTS_DIR/AU"         "*.component" "NOCTURNsequencer-AU.zip"

# Also package the separated Intel + Apple Silicon macOS Installer archive
if [[ -d "installer" ]]; then
  INSTALLER_ZIP="$DIST_DIR/NOVATION.sequencer.v${APP_VERSION}_installer.zip"
  chmod +x installer/install_macos_apple_silicon.command \
           installer/install_macos_intel.command \
           installer/scripts/install_core.sh \
           installer/NOCTURN.sequencer/bin/NOCTURN.sequencer 2>/dev/null || true
  (cd installer && zip -r -y "../$INSTALLER_ZIP" . -x "*.DS_Store" "*__MACOSX*") >/dev/null
  echo "  [Installer] Apple Silicon + Intel -> $INSTALLER_ZIP ($(du -h "$INSTALLER_ZIP" | cut -f1 | tr -d ' '))"
fi

echo ""
echo "=== SHA-256 Checksums ==="
(cd "$DIST_DIR" && shasum -a 256 *.zip)

echo ""
echo "=== Build & Packaging Complete ==="
echo "Local plugin installs:"
echo "  VST3:       ~/Library/Audio/Plug-Ins/VST3/NOCTURN.sequencer.vst3"
echo "  AU:         ~/Library/Audio/Plug-Ins/Components/NOCTURN.sequencer.component"
echo "  Standalone: $ARTEFACTS_DIR/Standalone/NOCTURN.sequencer.app"
echo ""
echo "Upload archives from ./$DIST_DIR/ to https://tools.doerd.de/NOCTURNsequencer/:"
echo "  - NOCTURNsequencer-STANDALONE_mac.zip"
echo "  - NOCTURNsequencer-VST3.zip"
echo "  - NOCTURNsequencer-AU.zip"
echo "  - NOVATION.sequencer.v${APP_VERSION}_installer.zip"
echo ""
echo "Tip: If Logic Pro or Ableton does not show the AU right away, run:"
echo "  killall -9 AudioComponentRegistrar"
