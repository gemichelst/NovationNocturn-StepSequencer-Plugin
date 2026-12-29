import { MACOS_DOWNLOAD_URLS, PRESET_CONFIGS } from '../data/presets';
import type { PlistSettings } from '../types/autocrap';
import { generateLauncherScript, generatePlistXml } from './mappingEngine';

export interface ArchiveEntry {
  path: string;
  content: string;
  executable?: boolean;
}

function stripTildePrefix(path: string): string {
  return path.replace(/^~\/+/, '').replace(/^\/+/, '');
}

export function generateInstallerCoreScript(
  settings: PlistSettings,
  version: string
): string {
  const baseFolder = stripTildePrefix(settings.basePath);
  const defaultVst3Sub = stripTildePrefix(settings.vst3Path);
  const defaultAuSub = stripTildePrefix(settings.auPath);
  const label = settings.label;
  const binRel = stripTildePrefix(settings.binPath);
  const cfgRel = stripTildePrefix(settings.configPath);
  const outRel = stripTildePrefix(settings.stdoutPath);
  const errRel = stripTildePrefix(settings.stderrPath);

  return `#!/usr/bin/env bash
set -euo pipefail

# NOCTURN.sequencer v${version} — Shared macOS Installer Core
# Invoked by install_macos_apple_silicon.command (arm64) or install_macos_intel.command (x86_64)

TARGET_ARCH="\${1:-auto}"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PKG_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

STANDALONE_URL="${MACOS_DOWNLOAD_URLS.standalone}"
VST3_URL="${MACOS_DOWNLOAD_URLS.vst3}"
AU_URL="${MACOS_DOWNLOAD_URLS.au}"

STANDALONE_DEST="${settings.standalonePath}"
DAEMON_LABEL="${label}"

echo "============================================================"
echo "  NOCTURN.sequencer v${version} — macOS Setup"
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
  if [[ ! "\${_confirm_arch:-N}" =~ ^[Yy]$ ]]; then
    echo "Aborted."
    exit 1
  fi
  echo ""
fi

# Resolve real desktop user & home directory (works even if invoked via sudo)
if [[ -n "\${SUDO_USER:-}" && "\${SUDO_USER}" != "root" ]]; then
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
    printf '%s/%s' "$TARGET_HOME" "\${raw#~/}"
  else
    printf '%s' "$raw"
  fi
}

DEFAULT_BASE_DIR="$TARGET_HOME/${baseFolder}"
DEFAULT_VST3_DIR="$TARGET_HOME/${defaultVst3Sub}"
DEFAULT_AU_DIR="$TARGET_HOME/${defaultAuSub}"

echo "Press ENTER to keep each default path, or type a custom path."
echo ""
echo "Standalone App path (fixed): $STANDALONE_DEST"
echo "Support/Daemon path (fixed): $DEFAULT_BASE_DIR"
echo ""

read -r -p "VST3 plugin path [$DEFAULT_VST3_DIR]: " INPUT_VST3
read -r -p "AU plugin path   [$DEFAULT_AU_DIR]: " INPUT_AU

VST3_DEST="$(expand_home "\${INPUT_VST3:-$DEFAULT_VST3_DIR}")"
AU_DEST="$(expand_home "\${INPUT_AU:-$DEFAULT_AU_DIR}")"
BASE_DIR="$DEFAULT_BASE_DIR"
BIN_FILE="$TARGET_HOME/${binRel}"
BIN_DIR="$(dirname "$BIN_FILE")"
CFG_FILE="$TARGET_HOME/${cfgRel}"
CFG_DIR="$(dirname "$CFG_FILE")"
OUT_LOG="$TARGET_HOME/${outRel}"
ERR_LOG="$TARGET_HOME/${errRel}"
AGENTS_DIR="$TARGET_HOME/Library/LaunchAgents"
PLIST_AGENT_PATH="$AGENTS_DIR/\${DAEMON_LABEL}.plist"
PLIST_DAEMON_COPY="$BASE_DIR/\${DAEMON_LABEL}.plist"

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
if [[ "\${_proceed:-Y}" =~ ^[Nn]$ ]]; then
  echo "Installation cancelled."
  exit 0
fi

# 1. Create required directories
echo ""
echo "[1/5] Creating directories..."
mkdir -p "$BIN_DIR" "$CFG_DIR" "$(dirname "$OUT_LOG")" "$(dirname "$ERR_LOG")" "$AGENTS_DIR" "$VST3_DEST" "$AU_DEST"
if [[ ! -d "$STANDALONE_DEST" ]]; then
  mkdir -p "$STANDALONE_DEST"
fi

# 2. Install wrapper script, config files, and log files
echo "[2/5] Installing LaunchDaemon wrapper script and config files..."
if [[ -f "$PKG_ROOT/${binRel}" ]]; then
  cp -f "$PKG_ROOT/${binRel}" "$BIN_FILE"
  chmod +x "$BIN_FILE"
else
  echo "ERROR: Missing bundled wrapper script at $PKG_ROOT/${binRel}"
  exit 1
fi

for cfg_name in nocturn-midi.json nocturn-osc.json nocturn-osc-raw.json; do
  if [[ -f "$PKG_ROOT/${baseFolder}/config/$cfg_name" ]]; then
    cp -f "$PKG_ROOT/${baseFolder}/config/$cfg_name" "$CFG_DIR/$cfg_name"
  fi
done

touch "$OUT_LOG" "$ERR_LOG"

# Write resolved plist with absolute paths (launchd does NOT expand '~')
PLIST_TEMPLATE="$PKG_ROOT/LaunchDaemons/\${DAEMON_LABEL}.plist"
if [[ -f "$PLIST_TEMPLATE" ]]; then
  sed -e "s|__HOME__|$TARGET_HOME|g" -e "s|__USER__|$TARGET_USER|g" "$PLIST_TEMPLATE" > "$PLIST_DAEMON_COPY"
  cp -f "$PLIST_DAEMON_COPY" "$PLIST_AGENT_PATH"
fi

# Helper: download, verify, extract macOS bundle cleanly using ditto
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
  local stage_dir="$TMP_DIR/stage_\${label_name}"

  echo "  Downloading $label_name..."
  echo "    $url"
  curl -fSL --retry 3 --connect-timeout 15 --progress-bar "$url" -o "$zip_path"

  if ! unzip -tq "$zip_path" >/dev/null 2>&1; then
    echo "ERROR: Downloaded $zip_name is not a valid ZIP archive."
    exit 1
  fi

  mkdir -p "$stage_dir"
  ditto -x -k "$zip_path" "$stage_dir"

  # Remove macOS quarantine attribute so Gatekeeper does not block plugins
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

# 3. Download & install Standalone, VST3, AU
echo "[3/5] Downloading and installing Standalone App, VST3, and AU plugins..."
download_and_extract "Standalone" "$STANDALONE_URL" "$STANDALONE_DEST" "NOCTURNsequencer-STANDALONE_mac.zip" "*.app"
download_and_extract "VST3" "$VST3_URL" "$VST3_DEST" "NOCTURNsequencer-VST3.zip" "*.vst3"
download_and_extract "AU" "$AU_URL" "$AU_DEST" "NOCTURNsequencer-AU.zip" "*.component"

# 4. Refresh Audio Unit cache
echo "[4/5] Refreshing macOS Audio Unit registry..."
killall -9 AudioComponentRegistrar 2>/dev/null || true

# 5. Optional LaunchAgent activation + autocrap check
echo "[5/5] Final checks..."
if [[ ! -x "$BIN_DIR/autocrap/autocrap" && ! -x "$BIN_DIR/autocrap" && -z "$(command -v autocrap 2>/dev/null || true)" ]]; then
  echo ""
  echo "NOTE: The 'autocrap' hardware bridge binary was not found on this Mac yet."
  echo "      Install autocrap into '$BIN_DIR/autocrap/' (or /opt/homebrew/bin) to enable"
  echo "      automatic launch when the Novation Nocturn is plugged in."
fi

if [[ -f "$PLIST_AGENT_PATH" ]]; then
  echo ""
  read -r -p "Load LaunchAgent ($DAEMON_LABEL) into your user session now? [y/N]: " _load_agent
  if [[ "\${_load_agent:-N}" =~ ^[Yy]$ ]]; then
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
echo "  Installation Complete! (NOCTURN.sequencer v${version})"
echo "============================================================"
echo "  IMPORTANT: In your DAW (Ableton, Logic, Bitwig, Maschine,"
echo "  Cubase, Reaper), DISABLE Novation Nocturn / autocrap in"
echo "  MIDI Input & Output preferences so the plugin can open"
echo "  the hardware port directly without conflicts."
echo "============================================================"
`;
}

export function generateArchLauncher(arch: 'arm64' | 'x86_64', version: string): string {
  const label = arch === 'arm64' ? 'Apple Silicon (arm64)' : 'Intel (x86_64)';
  return `#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
echo "Launching NOCTURN.sequencer v${version} installer for ${label}..."
exec "$SCRIPT_DIR/scripts/install_core.sh" "${arch}"
`;
}

export function generateDaemonReadme(settings: PlistSettings, version: string): string {
  return `NOCTURN.sequencer v${version} — macOS LaunchDaemon Bundle
=========================================================

Folder structure inside this archive:
  NOCTURN.sequencer/
    bin/NOCTURN.sequencer                  (bash wrapper, executable +x)
    config/nocturn-midi.json               (default MIDI config)
    config/nocturn-osc.json                (OSC accumulate config)
    config/nocturn-osc-raw.json            (OSC raw config)
    NOCTURN.sequencer.log                  (stdout log)
    NOCTURN.sequencer-error.log            (stderr log)
  LaunchDaemons/
    ${settings.label}.plist                (plist template with __HOME__ / __USER__)

IMPORTANT macOS launchd note:
  launchd does NOT expand '~' inside .plist files.
  Before loading ${settings.label}.plist, replace:
    __HOME__  -> /Users/<your-mac-username>
    __USER__  -> <your-mac-username>

Recommended quick install (LaunchAgent — runs in your user session for CoreMIDI):
  cp -R NOCTURN.sequencer ~/
  chmod +x ~/NOCTURN.sequencer/bin/NOCTURN.sequencer
  mkdir -p ~/Library/LaunchAgents
  sed -e "s|__HOME__|$HOME|g" -e "s|__USER__|$(id -un)|g" \\
    LaunchDaemons/${settings.label}.plist \\
    > ~/Library/LaunchAgents/${settings.label}.plist
  launchctl bootstrap "gui/$(id -u)" ~/Library/LaunchAgents/${settings.label}.plist

Optional system-wide LaunchDaemon install (for IOKit USB attach matching):
  sudo cp ~/Library/LaunchAgents/${settings.label}.plist /Library/LaunchDaemons/${settings.label}.plist
  sudo chown root:wheel /Library/LaunchDaemons/${settings.label}.plist
  sudo chmod 644 /Library/LaunchDaemons/${settings.label}.plist
  sudo launchctl bootstrap system /Library/LaunchDaemons/${settings.label}.plist

Or use the automated macOS Installer archive (NOVATION.sequencer.v${version}_installer.zip)
which handles all paths, downloads, quarantine removal, and Audio Unit cache refresh.
`;
}

export function generateInstallerReadme(settings: PlistSettings, version: string): string {
  return `NOCTURN.sequencer v${version} — macOS Installer Archive
=======================================================

This archive includes separate macOS installers for Apple Silicon and Intel:

  - install_macos_apple_silicon.command   (M1 / M2 / M3 / M4 — arm64)
  - install_macos_intel.command           (Intel — x86_64)

How to run:
  1. Unzip NOVATION.sequencer.v${version}_installer.zip.
  2. Double-click the launcher matching your Mac (or run it in Terminal):
       Apple Silicon:  ./install_macos_apple_silicon.command
       Intel:          ./install_macos_intel.command
     (If macOS Gatekeeper asks, right-click -> Open, or run:
       xattr -dr com.apple.quarantine . )
  3. At the prompt, press ENTER to accept the default VST3 & AU paths or enter custom paths.

What the installer does:
  - Creates ~/NOCTURN.sequencer/bin and ~/NOCTURN.sequencer/config
  - Installs the executable wrapper script: ${settings.binPath}
  - Installs autocrap configs: nocturn-midi.json, nocturn-osc.json, nocturn-osc-raw.json
  - Creates log files: ${settings.stdoutPath} & ${settings.stderrPath}
  - Generates ${settings.label}.plist with resolved absolute paths (launchd does not expand '~')
  - Downloads and installs:
      Standalone -> ${settings.standalonePath}
        ${MACOS_DOWNLOAD_URLS.standalone}
      VST3       -> chosen path (default: ${settings.vst3Path})
        ${MACOS_DOWNLOAD_URLS.vst3}
      AU         -> chosen path (default: ${settings.auPath})
        ${MACOS_DOWNLOAD_URLS.au}
  - Clears com.apple.quarantine flags and refreshes macOS AudioComponentRegistrar
  - Optionally loads the LaunchAgent (${settings.label}) into your user session

IMPORTANT DAW SETUP:
  Disable Novation Nocturn / autocrap in your DAW's MIDI Input & Output preferences
  so the plugin can communicate directly with the hardware without port conflicts.
`;
}

export function buildLaunchDaemonEntries(
  settings: PlistSettings,
  version: string
): ArchiveEntry[] {
  const binRel = stripTildePrefix(settings.binPath);
  const baseRel = stripTildePrefix(settings.basePath);
  const outRel = stripTildePrefix(settings.stdoutPath);
  const errRel = stripTildePrefix(settings.stderrPath);
  const plistTemplate = generatePlistXml(settings, '__HOME__', '__USER__');
  const wrapperScript = generateLauncherScript(settings);

  return [
    {
      path: binRel,
      content: wrapperScript,
      executable: true,
    },
    {
      path: `${baseRel}/config/nocturn-midi.json`,
      content: JSON.stringify(PRESET_CONFIGS['nocturn-midi'].config, null, 2),
    },
    {
      path: `${baseRel}/config/nocturn-osc.json`,
      content: JSON.stringify(PRESET_CONFIGS['nocturn-osc'].config, null, 2),
    },
    {
      path: `${baseRel}/config/nocturn-osc-raw.json`,
      content: JSON.stringify(PRESET_CONFIGS['nocturn-osc-raw'].config, null, 2),
    },
    {
      path: outRel,
      content: '',
    },
    {
      path: errRel,
      content: '',
    },
    {
      path: `LaunchDaemons/${settings.label}.plist`,
      content: plistTemplate,
    },
    {
      path: 'README-DAEMON.txt',
      content: generateDaemonReadme(settings, version),
    },
  ];
}

export function buildMacInstallerEntries(
  settings: PlistSettings,
  version: string
): ArchiveEntry[] {
  return [
    ...buildLaunchDaemonEntries(settings, version),
    {
      path: 'scripts/install_core.sh',
      content: generateInstallerCoreScript(settings, version),
      executable: true,
    },
    {
      path: 'install_macos_apple_silicon.command',
      content: generateArchLauncher('arm64', version),
      executable: true,
    },
    {
      path: 'install_macos_intel.command',
      content: generateArchLauncher('x86_64', version),
      executable: true,
    },
    {
      path: 'INSTALL.md',
      content: generateInstallerReadme(settings, version),
    },
  ];
}
