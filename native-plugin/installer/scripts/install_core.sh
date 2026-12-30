#!/usr/bin/env bash
set -euo pipefail

# NOCTURN.sequencer v1.0.0 — Shared macOS Installer Core
# Invoked by install_macos_apple_silicon.command (arm64) or install_macos_intel.command (x86_64)

TARGET_ARCH="${1:-auto}"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PKG_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

STANDALONE_URL="https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-STANDALONE_mac.zip"
VST3_URL="https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-VST3.zip"
AU_URL="https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-AU.zip"

STANDALONE_DEST="/Applications"
DAEMON_LABEL="com.doerd.nocturnsequencer"

echo "============================================================"
echo "  NOCTURN.sequencer v1.0.0 — macOS Setup"
if [[ "$TARGET_ARCH" == "arm64" ]]; then
  echo "  Target Architecture: Apple Silicon (arm64)"
elif [[ "$TARGET_ARCH" == "x86_64" ]]; then
  echo "  Target Architecture: Intel (x86_64)"
else
  echo "  Target Architecture: Auto-detect"
fi
echo "============================================================"
echo ""

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "ERROR: This installer is intended for macOS only."
  exit 1
fi

HOST_ARCH="$(uname -m)"
if [[ "$TARGET_ARCH" != "auto" && "$HOST_ARCH" != "$TARGET_ARCH" ]]; then
  echo "WARNING: This launcher targets '$TARGET_ARCH', but this Mac reports '$HOST_ARCH'."
  if [[ "$HOST_ARCH" == "arm64" && "$TARGET_ARCH" == "x86_64" ]]; then
    echo "         On Apple Silicon Macs, please use install_macos_apple_silicon.command instead."
  elif [[ "$HOST_ARCH" == "x86_64" && "$TARGET_ARCH" == "arm64" ]]; then
    echo "         On Intel Macs, please use install_macos_intel.command instead."
  fi
  read -r -p "Continue anyway? [y/N]: " _confirm_arch
  if [[ ! "${_confirm_arch:-N}" =~ ^[Yy]$ ]]; then
    echo "Aborted."
    exit 1
  fi
  echo ""
fi

# Resolve real desktop user & home directory (works even if invoked via sudo)
if [[ -n "${SUDO_USER:-}" && "${SUDO_USER}" != "root" ]]; then
  TARGET_USER="$SUDO_USER"
  TARGET_HOME="$(eval echo "~$SUDO_USER")"
else
  TARGET_USER="$(id -un)"
  TARGET_HOME="$HOME"
fi

expand_home() {
  local raw="$1"
  if [[ "$raw" == "~" ]]; then
    printf '%s' "$TARGET_HOME"
  elif [[ "$raw" == ~/* ]]; then
    printf '%s/%s' "$TARGET_HOME" "${raw#~/}"
  else
    printf '%s' "$raw"
  fi
}

DEFAULT_BASE_DIR="$TARGET_HOME/NOCTURN.sequencer"
DEFAULT_VST3_DIR="$TARGET_HOME/Library/Audio/Plug-Ins/VST3"
DEFAULT_AU_DIR="$TARGET_HOME/Library/Audio/Plug-Ins/Components"

echo "Press ENTER to keep each default path, or type a custom path."
echo ""
echo "Standalone App path (fixed): $STANDALONE_DEST"
echo "Support/Daemon path (fixed): $DEFAULT_BASE_DIR"
echo ""

read -r -p "VST3 plugin path [$DEFAULT_VST3_DIR]: " INPUT_VST3
read -r -p "AU plugin path   [$DEFAULT_AU_DIR]: " INPUT_AU

VST3_DEST="$(expand_home "${INPUT_VST3:-$DEFAULT_VST3_DIR}")"
AU_DEST="$(expand_home "${INPUT_AU:-$DEFAULT_AU_DIR}")"
BASE_DIR="$DEFAULT_BASE_DIR"
BIN_FILE="$TARGET_HOME/NOCTURN.sequencer/bin/NOCTURN.sequencer"
BIN_DIR="$(dirname "$BIN_FILE")"
CFG_FILE="$TARGET_HOME/NOCTURN.sequencer/config/nocturn-midi.json"
CFG_DIR="$(dirname "$CFG_FILE")"
OUT_LOG="$TARGET_HOME/NOCTURN.sequencer/NOCTURN.sequencer.log"
ERR_LOG="$TARGET_HOME/NOCTURN.sequencer/NOCTURN.sequencer-error.log"
AGENTS_DIR="$TARGET_HOME/Library/LaunchAgents"
PLIST_AGENT_PATH="$AGENTS_DIR/${DAEMON_LABEL}.plist"
PLIST_DAEMON_COPY="$BASE_DIR/${DAEMON_LABEL}.plist"

echo ""
echo "Summary:"
echo "  User:       $TARGET_USER ($TARGET_HOME)"
echo "  Base dir:   $BASE_DIR"
echo "  Wrapper:    $BIN_FILE"
echo "  Config:     $CFG_FILE"
echo "  Logs:       $OUT_LOG"
echo "              $ERR_LOG"
echo "  Standalone: $STANDALONE_DEST"
echo "  VST3:       $VST3_DEST"
echo "  AU:         $AU_DEST"
echo ""
read -r -p "Proceed with installation? [Y/n]: " _proceed
if [[ "${_proceed:-Y}" =~ ^[Nn]$ ]]; then
  echo "Installation cancelled."
  exit 0
fi

echo ""
echo "[1/5] Creating directories..."
mkdir -p "$BIN_DIR" "$CFG_DIR" "$(dirname "$OUT_LOG")" "$(dirname "$ERR_LOG")" "$AGENTS_DIR" "$VST3_DEST" "$AU_DEST"
if [[ ! -d "$STANDALONE_DEST" ]]; then
  mkdir -p "$STANDALONE_DEST"
fi

echo "[2/5] Installing LaunchDaemon wrapper script and config files..."
if [[ -f "$PKG_ROOT/NOCTURN.sequencer/bin/NOCTURN.sequencer" ]]; then
  cp -f "$PKG_ROOT/NOCTURN.sequencer/bin/NOCTURN.sequencer" "$BIN_FILE"
  chmod +x "$BIN_FILE"
else
  echo "ERROR: Missing bundled wrapper script at $PKG_ROOT/NOCTURN.sequencer/bin/NOCTURN.sequencer"
  exit 1
fi

for cfg_name in nocturn-midi.json nocturn-osc.json nocturn-osc-raw.json; do
  if [[ -f "$PKG_ROOT/NOCTURN.sequencer/config/$cfg_name" ]]; then
    cp -f "$PKG_ROOT/NOCTURN.sequencer/config/$cfg_name" "$CFG_DIR/$cfg_name"
  fi
done

touch "$OUT_LOG" "$ERR_LOG"

PLIST_TEMPLATE="$PKG_ROOT/LaunchDaemons/${DAEMON_LABEL}.plist"
if [[ -f "$PLIST_TEMPLATE" ]]; then
  sed -e "s|__HOME__|$TARGET_HOME|g" -e "s|__USER__|$TARGET_USER|g" "$PLIST_TEMPLATE" > "$PLIST_DAEMON_COPY"
  cp -f "$PLIST_DAEMON_COPY" "$PLIST_AGENT_PATH"
fi

TMP_DIR="$(mktemp -d -t nocturn_seq_install.XXXXXX)"
cleanup() {
  rm -rf "$TMP_DIR"
}
trap cleanup EXIT

download_and_extract() {
  local label_name="$1"
  local url="$2"
  local dest_dir="$3"
  local zip_name="$4"
  local ext_pattern="$5"
  local zip_path="$TMP_DIR/$zip_name"
  local stage_dir="$TMP_DIR/stage_${label_name}"

  echo "  Downloading $label_name..."
  echo "    $url"
  curl -fSL --retry 3 --connect-timeout 15 --progress-bar "$url" -o "$zip_path"

  if ! unzip -tq "$zip_path" >/dev/null 2>&1; then
    echo "ERROR: Downloaded $zip_name is not a valid ZIP archive."
    exit 1
  fi

  mkdir -p "$stage_dir"
  ditto -x -k "$zip_path" "$stage_dir"
  xattr -dr com.apple.quarantine "$stage_dir" 2>/dev/null || true

  local found_bundle
  found_bundle="$(find "$stage_dir" -maxdepth 3 -name "$ext_pattern" -not -path "*__MACOSX/*" | head -n 1 || true)"
  if [[ -z "$found_bundle" ]]; then
    echo "ERROR: Could not find '$ext_pattern' inside $zip_name."
    exit 1
  fi

  local bundle_name
  bundle_name="$(basename "$found_bundle")"
  local target_bundle="$dest_dir/$bundle_name"

  if [[ -e "$target_bundle" ]]; then
    echo "    Replacing existing $target_bundle..."
    if [[ -w "$dest_dir" ]]; then
      rm -rf "$target_bundle"
    else
      sudo rm -rf "$target_bundle"
    fi
  fi

  if [[ -w "$dest_dir" ]]; then
    ditto "$found_bundle" "$target_bundle"
    xattr -dr com.apple.quarantine "$target_bundle" 2>/dev/null || true
  else
    echo "    (Administrator permission required to write into $dest_dir)"
    sudo ditto "$found_bundle" "$target_bundle"
    sudo xattr -dr com.apple.quarantine "$target_bundle" 2>/dev/null || true
  fi

  echo "    Installed: $target_bundle"
}

echo "[3/5] Downloading and installing Standalone App, VST3, and AU plugins..."
download_and_extract "Standalone" "$STANDALONE_URL" "$STANDALONE_DEST" "NOCTURNsequencer-STANDALONE_mac.zip" "*.app"
download_and_extract "VST3" "$VST3_URL" "$VST3_DEST" "NOCTURNsequencer-VST3.zip" "*.vst3"
download_and_extract "AU" "$AU_URL" "$AU_DEST" "NOCTURNsequencer-AU.zip" "*.component"

echo "[4/5] Refreshing macOS Audio Unit registry..."
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo "[5/5] Final checks..."
if [[ ! -x "$BIN_DIR/autocrap/autocrap" && ! -x "$BIN_DIR/autocrap" && -z "$(command -v autocrap 2>/dev/null || true)" ]]; then
  echo ""
  echo "NOTE: Optional 'autocrap' bridge binary was not found on this Mac."
  echo "      On macOS, NOCTURN.sequencer v1.0.0 includes a built-in zero-daemon IOKit"
  echo "      USB driver for VID 0x1235 / PID 0x000A, so autocrap is only needed if you"
  echo "      prefer the legacy CoreMIDI / OSC bridge."
fi

if [[ -f "$PLIST_AGENT_PATH" ]]; then
  echo ""
  read -r -p "Load LaunchAgent ($DAEMON_LABEL) into your user session now? [y/N]: " _load_agent
  if [[ "${_load_agent:-N}" =~ ^[Yy]$ ]]; then
    USER_UID="$(id -u "$TARGET_USER")"
    launchctl bootout "gui/$USER_UID" "$PLIST_AGENT_PATH" 2>/dev/null || true
    if launchctl bootstrap "gui/$USER_UID" "$PLIST_AGENT_PATH" 2>/dev/null; then
      echo "  LaunchAgent loaded: $PLIST_AGENT_PATH"
    else
      echo "  WARNING: Could not load LaunchAgent automatically. Run manually:"
      echo "    launchctl bootstrap gui/$USER_UID '$PLIST_AGENT_PATH'"
    fi
  else
    echo "  Skipped loading. A LaunchDaemon copy is also saved at:"
    echo "    $PLIST_DAEMON_COPY"
  fi
fi

echo ""
echo "============================================================"
echo "  Installation Complete! (NOCTURN.sequencer v1.0.0)"
echo "============================================================"
echo "  USB: Built-in zero-daemon macOS IOKit driver connects"
echo "  directly to Novation Nocturn (VID 0x1235 / PID 0x000A)."
echo "  If using the optional autocrap MIDI bridge instead, keep"
echo "  Nocturn/autocrap DISABLED in your DAW MIDI preferences."
echo "============================================================"
