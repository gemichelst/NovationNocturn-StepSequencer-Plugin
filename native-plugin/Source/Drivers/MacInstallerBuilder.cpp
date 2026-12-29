#include "MacInstallerBuilder.h"
#include "NocturnMappingEngine.h"

namespace nocturn
{

namespace
{
void addZipTextEntry(juce::ZipFile::Builder& builder,
                     const juce::String& entryPath,
                     const juce::String& content)
{
    auto* stream = new juce::MemoryInputStream(content.toRawUTF8(),
                                               static_cast<size_t>(content.getNumBytesAsUTF8()),
                                               true);
    builder.addEntry(stream, 9, entryPath, juce::Time::getCurrentTime());
}

void appendDaemonEntries(juce::ZipFile::Builder& builder,
                         const PlistSettings& settings,
                         const juce::String& version,
                         int& count)
{
    const juce::String baseRel = MacInstallerBuilder::stripTildePrefix(settings.basePath);
    const juce::String binRel  = MacInstallerBuilder::stripTildePrefix(settings.binPath);
    const juce::String outRel  = MacInstallerBuilder::stripTildePrefix(settings.stdoutPath);
    const juce::String errRel  = MacInstallerBuilder::stripTildePrefix(settings.stderrPath);

    addZipTextEntry(builder, binRel, NocturnMappingEngine::generateLauncherScript(settings)); ++count;
    addZipTextEntry(builder, baseRel + "/config/nocturn-midi.json",
                    NocturnMappingEngine::getPresetJson(PresetKey::NocturnMidi)); ++count;
    addZipTextEntry(builder, baseRel + "/config/nocturn-osc.json",
                    NocturnMappingEngine::getPresetJson(PresetKey::NocturnOsc)); ++count;
    addZipTextEntry(builder, baseRel + "/config/nocturn-osc-raw.json",
                    NocturnMappingEngine::getPresetJson(PresetKey::NocturnOscRaw)); ++count;
    addZipTextEntry(builder, outRel, ""); ++count;
    addZipTextEntry(builder, errRel, ""); ++count;
    addZipTextEntry(builder, "LaunchDaemons/" + settings.label + ".plist",
                    NocturnMappingEngine::generatePlistXml(settings, "__HOME__", "__USER__")); ++count;
    addZipTextEntry(builder, "README-DAEMON.txt",
                    MacInstallerBuilder::generateDaemonReadme(settings, version)); ++count;
}
} // namespace

juce::String MacInstallerBuilder::stripTildePrefix(const juce::String& path)
{
    juce::String out = path;
    while (out.startsWith("~/"))
        out = out.substring(2);
    while (out.startsWith("/"))
        out = out.substring(1);
    return out;
}

juce::String MacInstallerBuilder::generateInstallerCoreScript(const PlistSettings& settings,
                                                              const juce::String& version)
{
    const juce::String baseFolder     = stripTildePrefix(settings.basePath);
    const juce::String defaultVst3Sub = stripTildePrefix(settings.vst3Path);
    const juce::String defaultAuSub   = stripTildePrefix(settings.auPath);
    const juce::String label          = settings.label;
    const juce::String binRel         = stripTildePrefix(settings.binPath);
    const juce::String cfgRel         = stripTildePrefix(settings.configPath);
    const juce::String outRel         = stripTildePrefix(settings.stdoutPath);
    const juce::String errRel         = stripTildePrefix(settings.stderrPath);

    juce::String s;
    s << "#!/usr/bin/env bash\n"
      << "set -euo pipefail\n\n"
      << "# NOCTURN.sequencer v" << version << " -- Shared macOS Installer Core\n"
      << "# Invoked by install_macos_apple_silicon.command (arm64) or install_macos_intel.command (x86_64)\n\n"
      << "TARGET_ARCH=\"${1:-auto}\"\n"
      << "SCRIPT_DIR=\"$(cd \"$(dirname \"$0\")\" && pwd)\"\n"
      << "PKG_ROOT=\"$(cd \"$SCRIPT_DIR/..\" && pwd)\"\n\n"
      << "STANDALONE_URL=\"" << kStandaloneDownloadUrl << "\"\n"
      << "VST3_URL=\"" << kVst3DownloadUrl << "\"\n"
      << "AU_URL=\"" << kAuDownloadUrl << "\"\n\n"
      << "STANDALONE_DEST=\"" << settings.standalonePath << "\"\n"
      << "DAEMON_LABEL=\"" << label << "\"\n\n"
      << "echo \"============================================================\"\n"
      << "echo \"  NOCTURN.sequencer v" << version << " -- macOS Setup\"\n"
      << "if [[ \"$TARGET_ARCH\" == \"arm64\" ]]; then\n"
      << "  echo \"  Target Architecture: Apple Silicon (arm64)\"\n"
      << "elif [[ \"$TARGET_ARCH\" == \"x86_64\" ]]; then\n"
      << "  echo \"  Target Architecture: Intel (x86_64)\"\n"
      << "else\n"
      << "  echo \"  Target Architecture: Auto-detect\"\n"
      << "fi\n"
      << "echo \"============================================================\"\n"
      << "echo \"\"\n\n"
      << "if [[ \"$(uname -s)\" != \"Darwin\" ]]; then\n"
      << "  echo \"ERROR: This installer is intended for macOS only.\"\n"
      << "  exit 1\n"
      << "fi\n\n"
      << "HOST_ARCH=\"$(uname -m)\"\n"
      << "if [[ \"$TARGET_ARCH\" != \"auto\" && \"$HOST_ARCH\" != \"$TARGET_ARCH\" ]]; then\n"
      << "  echo \"WARNING: This launcher targets '$TARGET_ARCH', but this Mac reports '$HOST_ARCH'.\"\n"
      << "  if [[ \"$HOST_ARCH\" == \"arm64\" && \"$TARGET_ARCH\" == \"x86_64\" ]]; then\n"
      << "    echo \"         On Apple Silicon Macs, please use install_macos_apple_silicon.command instead.\"\n"
      << "  elif [[ \"$HOST_ARCH\" == \"x86_64\" && \"$TARGET_ARCH\" == \"arm64\" ]]; then\n"
      << "    echo \"         On Intel Macs, please use install_macos_intel.command instead.\"\n"
      << "  fi\n"
      << "  read -r -p \"Continue anyway? [y/N]: \" _confirm_arch\n"
      << "  if [[ ! \"${_confirm_arch:-N}\" =~ ^[Yy]$ ]]; then\n"
      << "    echo \"Aborted.\"\n"
      << "    exit 1\n"
      << "  fi\n"
      << "  echo \"\"\n"
      << "fi\n\n"
      << "# Resolve real desktop user & home directory (works even if invoked via sudo)\n"
      << "if [[ -n \"${SUDO_USER:-}\" && \"${SUDO_USER}\" != \"root\" ]]; then\n"
      << "  TARGET_USER=\"$SUDO_USER\"\n"
      << "  TARGET_HOME=\"$(eval echo \"~$SUDO_USER\")\"\n"
      << "else\n"
      << "  TARGET_USER=\"$(id -un)\"\n"
      << "  TARGET_HOME=\"$HOME\"\n"
      << "fi\n\n"
      << "expand_home() {\n"
      << "  local raw=\"$1\"\n"
      << "  if [[ \"$raw\" == \"~\" ]]; then\n"
      << "    printf '%s' \"$TARGET_HOME\"\n"
      << "  elif [[ \"$raw\" == ~/* ]]; then\n"
      << "    printf '%s/%s' \"$TARGET_HOME\" \"${raw#~/}\"\n"
      << "  else\n"
      << "    printf '%s' \"$raw\"\n"
      << "  fi\n"
      << "}\n\n"
      << "DEFAULT_BASE_DIR=\"$TARGET_HOME/" << baseFolder << "\"\n"
      << "DEFAULT_VST3_DIR=\"$TARGET_HOME/" << defaultVst3Sub << "\"\n"
      << "DEFAULT_AU_DIR=\"$TARGET_HOME/" << defaultAuSub << "\"\n\n"
      << "echo \"Press ENTER to keep each default path, or type a custom path.\"\n"
      << "echo \"\"\n"
      << "echo \"Standalone App path (fixed): $STANDALONE_DEST\"\n"
      << "echo \"Support/Daemon path (fixed): $DEFAULT_BASE_DIR\"\n"
      << "echo \"\"\n\n"
      << "read -r -p \"VST3 plugin path [$DEFAULT_VST3_DIR]: \" INPUT_VST3\n"
      << "read -r -p \"AU plugin path   [$DEFAULT_AU_DIR]: \" INPUT_AU\n\n"
      << "VST3_DEST=\"$(expand_home \"${INPUT_VST3:-$DEFAULT_VST3_DIR}\")\"\n"
      << "AU_DEST=\"$(expand_home \"${INPUT_AU:-$DEFAULT_AU_DIR}\")\"\n"
      << "BASE_DIR=\"$DEFAULT_BASE_DIR\"\n"
      << "BIN_FILE=\"$TARGET_HOME/" << binRel << "\"\n"
      << "BIN_DIR=\"$(dirname \"$BIN_FILE\")\"\n"
      << "CFG_FILE=\"$TARGET_HOME/" << cfgRel << "\"\n"
      << "CFG_DIR=\"$(dirname \"$CFG_FILE\")\"\n"
      << "OUT_LOG=\"$TARGET_HOME/" << outRel << "\"\n"
      << "ERR_LOG=\"$TARGET_HOME/" << errRel << "\"\n"
      << "AGENTS_DIR=\"$TARGET_HOME/Library/LaunchAgents\"\n"
      << "PLIST_AGENT_PATH=\"$AGENTS_DIR/${DAEMON_LABEL}.plist\"\n"
      << "PLIST_DAEMON_COPY=\"$BASE_DIR/${DAEMON_LABEL}.plist\"\n\n"
      << "echo \"\"\n"
      << "echo \"Summary:\"\n"
      << "echo \"  User:       $TARGET_USER ($TARGET_HOME)\"\n"
      << "echo \"  Base dir:   $BASE_DIR\"\n"
      << "echo \"  Wrapper:    $BIN_FILE\"\n"
      << "echo \"  Config:     $CFG_FILE\"\n"
      << "echo \"  Logs:       $OUT_LOG\"\n"
      << "echo \"              $ERR_LOG\"\n"
      << "echo \"  Standalone: $STANDALONE_DEST\"\n"
      << "echo \"  VST3:       $VST3_DEST\"\n"
      << "echo \"  AU:         $AU_DEST\"\n"
      << "echo \"\"\n"
      << "read -r -p \"Proceed with installation? [Y/n]: \" _proceed\n"
      << "if [[ \"${_proceed:-Y}\" =~ ^[Nn]$ ]]; then\n"
      << "  echo \"Installation cancelled.\"\n"
      << "  exit 0\n"
      << "fi\n\n"
      << "# 1. Create required directories\n"
      << "echo \"\"\n"
      << "echo \"[1/5] Creating directories...\"\n"
      << "mkdir -p \"$BIN_DIR\" \"$CFG_DIR\" \"$(dirname \"$OUT_LOG\")\" \"$(dirname \"$ERR_LOG\")\" \"$AGENTS_DIR\" \"$VST3_DEST\" \"$AU_DEST\"\n"
      << "if [[ ! -d \"$STANDALONE_DEST\" ]]; then\n"
      << "  mkdir -p \"$STANDALONE_DEST\"\n"
      << "fi\n\n"
      << "# 2. Install wrapper script, config files, and log files\n"
      << "echo \"[2/5] Installing LaunchDaemon wrapper script and config files...\"\n"
      << "if [[ -f \"$PKG_ROOT/" << binRel << "\" ]]; then\n"
      << "  cp -f \"$PKG_ROOT/" << binRel << "\" \"$BIN_FILE\"\n"
      << "  chmod +x \"$BIN_FILE\"\n"
      << "else\n"
      << "  echo \"ERROR: Missing bundled wrapper script at $PKG_ROOT/" << binRel << "\"\n"
      << "  exit 1\n"
      << "fi\n\n"
      << "for cfg_name in nocturn-midi.json nocturn-osc.json nocturn-osc-raw.json; do\n"
      << "  if [[ -f \"$PKG_ROOT/" << baseFolder << "/config/$cfg_name\" ]]; then\n"
      << "    cp -f \"$PKG_ROOT/" << baseFolder << "/config/$cfg_name\" \"$CFG_DIR/$cfg_name\"\n"
      << "  fi\n"
      << "done\n\n"
      << "touch \"$OUT_LOG\" \"$ERR_LOG\"\n\n"
      << "# Write resolved plist with absolute paths (launchd does NOT expand '~')\n"
      << "PLIST_TEMPLATE=\"$PKG_ROOT/LaunchDaemons/${DAEMON_LABEL}.plist\"\n"
      << "if [[ -f \"$PLIST_TEMPLATE\" ]]; then\n"
      << "  sed -e \"s|__HOME__|$TARGET_HOME|g\" -e \"s|__USER__|$TARGET_USER|g\" \"$PLIST_TEMPLATE\" > \"$PLIST_DAEMON_COPY\"\n"
      << "  cp -f \"$PLIST_DAEMON_COPY\" \"$PLIST_AGENT_PATH\"\n"
      << "fi\n\n"
      << "# Helper: download, verify, extract macOS bundle cleanly using ditto\n"
      << "TMP_DIR=\"$(mktemp -d -t nocturn_seq_install.XXXXXX)\"\n"
      << "cleanup() {\n"
      << "  rm -rf \"$TMP_DIR\"\n"
      << "}\n"
      << "trap cleanup EXIT\n\n"
      << "download_and_extract() {\n"
      << "  local label_name=\"$1\"\n"
      << "  local url=\"$2\"\n"
      << "  local dest_dir=\"$3\"\n"
      << "  local zip_name=\"$4\"\n"
      << "  local ext_pattern=\"$5\"\n"
      << "  local zip_path=\"$TMP_DIR/$zip_name\"\n"
      << "  local stage_dir=\"$TMP_DIR/stage_${label_name}\"\n\n"
      << "  echo \"  Downloading $label_name...\"\n"
      << "  echo \"    $url\"\n"
      << "  curl -fSL --retry 3 --connect-timeout 15 --progress-bar \"$url\" -o \"$zip_path\"\n\n"
      << "  if ! unzip -tq \"$zip_path\" >/dev/null 2>&1; then\n"
      << "    echo \"ERROR: Downloaded $zip_name is not a valid ZIP archive.\"\n"
      << "    exit 1\n"
      << "  fi\n\n"
      << "  mkdir -p \"$stage_dir\"\n"
      << "  ditto -x -k \"$zip_path\" \"$stage_dir\"\n\n"
      << "  # Remove macOS quarantine attribute so Gatekeeper does not block plugins\n"
      << "  xattr -dr com.apple.quarantine \"$stage_dir\" 2>/dev/null || true\n\n"
      << "  local found_bundle\n"
      << "  found_bundle=\"$(find \"$stage_dir\" -maxdepth 3 -name \"$ext_pattern\" -not -path \"*__MACOSX/*\" | head -n 1 || true)\"\n"
      << "  if [[ -z \"$found_bundle\" ]]; then\n"
      << "    echo \"ERROR: Could not find '$ext_pattern' inside $zip_name.\"\n"
      << "    exit 1\n"
      << "  fi\n\n"
      << "  local bundle_name\n"
      << "  bundle_name=\"$(basename \"$found_bundle\")\"\n"
      << "  local target_bundle=\"$dest_dir/$bundle_name\"\n\n"
      << "  if [[ -e \"$target_bundle\" ]]; then\n"
      << "    echo \"    Replacing existing $target_bundle...\"\n"
      << "    if [[ -w \"$dest_dir\" ]]; then\n"
      << "      rm -rf \"$target_bundle\"\n"
      << "    else\n"
      << "      sudo rm -rf \"$target_bundle\"\n"
      << "    fi\n"
      << "  fi\n\n"
      << "  if [[ -w \"$dest_dir\" ]]; then\n"
      << "    ditto \"$found_bundle\" \"$target_bundle\"\n"
      << "    xattr -dr com.apple.quarantine \"$target_bundle\" 2>/dev/null || true\n"
      << "  else\n"
      << "    echo \"    (Administrator permission required to write into $dest_dir)\"\n"
      << "    sudo ditto \"$found_bundle\" \"$target_bundle\"\n"
      << "    sudo xattr -dr com.apple.quarantine \"$target_bundle\" 2>/dev/null || true\n"
      << "  fi\n\n"
      << "  echo \"    Installed: $target_bundle\"\n"
      << "}\n\n"
      << "# 3. Download & install Standalone, VST3, AU\n"
      << "echo \"[3/5] Downloading and installing Standalone App, VST3, and AU plugins...\"\n"
      << "download_and_extract \"Standalone\" \"$STANDALONE_URL\" \"$STANDALONE_DEST\" \"NOCTURNsequencer-STANDALONE_mac.zip\" \"*.app\"\n"
      << "download_and_extract \"VST3\" \"$VST3_URL\" \"$VST3_DEST\" \"NOCTURNsequencer-VST3.zip\" \"*.vst3\"\n"
      << "download_and_extract \"AU\" \"$AU_URL\" \"$AU_DEST\" \"NOCTURNsequencer-AU.zip\" \"*.component\"\n\n"
      << "# 4. Refresh Audio Unit cache\n"
      << "echo \"[4/5] Refreshing macOS Audio Unit registry...\"\n"
      << "killall -9 AudioComponentRegistrar 2>/dev/null || true\n\n"
      << "# 5. Optional LaunchAgent activation + autocrap check\n"
      << "echo \"[5/5] Final checks...\"\n"
      << "if [[ ! -x \"$BIN_DIR/autocrap/autocrap\" && ! -x \"$BIN_DIR/autocrap\" && -z \"$(command -v autocrap 2>/dev/null || true)\" ]]; then\n"
      << "  echo \"\"\n"
      << "  echo \"NOTE: The 'autocrap' hardware bridge binary was not found on this Mac yet.\"\n"
      << "  echo \"      Install autocrap into '$BIN_DIR/autocrap/' (or /opt/homebrew/bin) to enable\"\n"
      << "  echo \"      automatic launch when the Novation Nocturn is plugged in.\"\n"
      << "fi\n\n"
      << "if [[ -f \"$PLIST_AGENT_PATH\" ]]; then\n"
      << "  echo \"\"\n"
      << "  read -r -p \"Load LaunchAgent ($DAEMON_LABEL) into your user session now? [y/N]: \" _load_agent\n"
      << "  if [[ \"${_load_agent:-N}\" =~ ^[Yy]$ ]]; then\n"
      << "    USER_UID=\"$(id -u \"$TARGET_USER\")\"\n"
      << "    launchctl bootout \"gui/$USER_UID\" \"$PLIST_AGENT_PATH\" 2>/dev/null || true\n"
      << "    if launchctl bootstrap \"gui/$USER_UID\" \"$PLIST_AGENT_PATH\" 2>/dev/null; then\n"
      << "      echo \"  LaunchAgent loaded: $PLIST_AGENT_PATH\"\n"
      << "    else\n"
      << "      echo \"  WARNING: Could not load LaunchAgent automatically. Run manually:\"\n"
      << "      echo \"    launchctl bootstrap gui/$USER_UID '$PLIST_AGENT_PATH'\"\n"
      << "    fi\n"
      << "  else\n"
      << "    echo \"  Skipped loading. A LaunchDaemon copy is also saved at:\"\n"
      << "    echo \"    $PLIST_DAEMON_COPY\"\n"
      << "  fi\n"
      << "fi\n\n"
      << "echo \"\"\n"
      << "echo \"============================================================\"\n"
      << "echo \"  Installation Complete! (NOCTURN.sequencer v" << version << ")\"\n"
      << "echo \"============================================================\"\n"
      << "echo \"  IMPORTANT: In your DAW (Ableton, Logic, Bitwig, Maschine,\"\n"
      << "echo \"  Cubase, Reaper), DISABLE Novation Nocturn / autocrap in\"\n"
      << "echo \"  MIDI Input & Output preferences so the plugin can open\"\n"
      << "echo \"  the hardware port directly without conflicts.\"\n"
      << "echo \"============================================================\"\n";
    return s;
}

juce::String MacInstallerBuilder::generateArchLauncher(const juce::String& arch,
                                                       const juce::String& version)
{
    const juce::String archLabel = (arch == "arm64") ? "Apple Silicon (arm64)" : "Intel (x86_64)";
    juce::String s;
    s << "#!/usr/bin/env bash\n"
      << "set -euo pipefail\n"
      << "SCRIPT_DIR=\"$(cd \"$(dirname \"$0\")\" && pwd)\"\n"
      << "echo \"Launching NOCTURN.sequencer v" << version << " installer for " << archLabel << "...\"\n"
      << "exec \"$SCRIPT_DIR/scripts/install_core.sh\" \"" << arch << "\"\n";
    return s;
}

juce::String MacInstallerBuilder::generateDaemonReadme(const PlistSettings& settings,
                                                       const juce::String& version)
{
    juce::String s;
    s << "NOCTURN.sequencer v" << version << " -- macOS LaunchDaemon Bundle\n"
      << "=========================================================\n\n"
      << "Folder structure inside this archive:\n"
      << "  NOCTURN.sequencer/\n"
      << "    bin/NOCTURN.sequencer                  (bash wrapper, executable +x)\n"
      << "    config/nocturn-midi.json               (default MIDI config)\n"
      << "    config/nocturn-osc.json                (OSC accumulate config)\n"
      << "    config/nocturn-osc-raw.json            (OSC raw config)\n"
      << "    NOCTURN.sequencer.log                  (stdout log)\n"
      << "    NOCTURN.sequencer-error.log            (stderr log)\n"
      << "  LaunchDaemons/\n"
      << "    " << settings.label << ".plist                (plist template with __HOME__ / __USER__)\n\n"
      << "IMPORTANT macOS launchd note:\n"
      << "  launchd does NOT expand '~' inside .plist files.\n"
      << "  Before loading " << settings.label << ".plist, replace:\n"
      << "    __HOME__  -> /Users/<your-mac-username>\n"
      << "    __USER__  -> <your-mac-username>\n\n"
      << "Recommended quick install (LaunchAgent -- runs in your user session for CoreMIDI):\n"
      << "  cp -R NOCTURN.sequencer ~/\n"
      << "  chmod +x ~/NOCTURN.sequencer/bin/NOCTURN.sequencer\n"
      << "  mkdir -p ~/Library/LaunchAgents\n"
      << "  sed -e \"s|__HOME__|$HOME|g\" -e \"s|__USER__|$(id -un)|g\" \\\n"
      << "    LaunchDaemons/" << settings.label << ".plist \\\n"
      << "    > ~/Library/LaunchAgents/" << settings.label << ".plist\n"
      << "  launchctl bootstrap \"gui/$(id -u)\" ~/Library/LaunchAgents/" << settings.label << ".plist\n\n"
      << "Optional system-wide LaunchDaemon install (for IOKit USB attach matching):\n"
      << "  sudo cp ~/Library/LaunchAgents/" << settings.label << ".plist /Library/LaunchDaemons/" << settings.label << ".plist\n"
      << "  sudo chown root:wheel /Library/LaunchDaemons/" << settings.label << ".plist\n"
      << "  sudo chmod 644 /Library/LaunchDaemons/" << settings.label << ".plist\n"
      << "  sudo launchctl bootstrap system /Library/LaunchDaemons/" << settings.label << ".plist\n\n"
      << "Or use the automated macOS Installer archive (NOVATION.sequencer.v" << version << "_installer.zip)\n"
      << "which handles all paths, downloads, quarantine removal, and Audio Unit cache refresh.\n";
    return s;
}

juce::String MacInstallerBuilder::generateInstallerReadme(const PlistSettings& settings,
                                                          const juce::String& version)
{
    juce::String s;
    s << "NOCTURN.sequencer v" << version << " -- macOS Installer Archive\n"
      << "=======================================================\n\n"
      << "This archive includes separate macOS installers for Apple Silicon and Intel:\n\n"
      << "  - install_macos_apple_silicon.command   (M1 / M2 / M3 / M4 -- arm64)\n"
      << "  - install_macos_intel.command           (Intel -- x86_64)\n\n"
      << "How to run:\n"
      << "  1. Unzip NOVATION.sequencer.v" << version << "_installer.zip.\n"
      << "  2. Double-click the launcher matching your Mac (or run it in Terminal):\n"
      << "       Apple Silicon:  ./install_macos_apple_silicon.command\n"
      << "       Intel:          ./install_macos_intel.command\n"
      << "     (If macOS Gatekeeper asks, right-click -> Open, or run:\n"
      << "       xattr -dr com.apple.quarantine . )\n"
      << "  3. At the prompt, press ENTER to accept the default VST3 & AU paths or enter custom paths.\n\n"
      << "What the installer does:\n"
      << "  - Creates ~/NOCTURN.sequencer/bin and ~/NOCTURN.sequencer/config\n"
      << "  - Installs the executable wrapper script: " << settings.binPath << "\n"
      << "  - Installs autocrap configs: nocturn-midi.json, nocturn-osc.json, nocturn-osc-raw.json\n"
      << "  - Creates log files: " << settings.stdoutPath << " & " << settings.stderrPath << "\n"
      << "  - Generates " << settings.label << ".plist with resolved absolute paths (launchd does not expand '~')\n"
      << "  - Downloads and installs:\n"
      << "      Standalone -> " << settings.standalonePath << "\n"
      << "        " << kStandaloneDownloadUrl << "\n"
      << "      VST3       -> chosen path (default: " << settings.vst3Path << ")\n"
      << "        " << kVst3DownloadUrl << "\n"
      << "      AU         -> chosen path (default: " << settings.auPath << ")\n"
      << "        " << kAuDownloadUrl << "\n"
      << "  - Clears com.apple.quarantine flags and refreshes macOS AudioComponentRegistrar\n"
      << "  - Optionally loads the LaunchAgent (" << settings.label << ") into your user session\n\n"
      << "IMPORTANT DAW SETUP:\n"
      << "  Disable Novation Nocturn / autocrap in your DAW's MIDI Input & Output preferences\n"
      << "  so the plugin can communicate directly with the hardware without port conflicts.\n";
    return s;
}

bool MacInstallerBuilder::writeLaunchDaemonZip(const juce::File& targetZip,
                                               const PlistSettings& settings,
                                               const juce::String& version,
                                               int& outEntryCount)
{
    outEntryCount = 0;
    juce::ZipFile::Builder builder;
    appendDaemonEntries(builder, settings, version, outEntryCount);

    if (targetZip.existsAsFile())
        targetZip.deleteFile();
    juce::FileOutputStream fos(targetZip);
    if (!fos.openedOk())
        return false;
    return builder.writeToStream(fos, nullptr);
}

bool MacInstallerBuilder::writeMacInstallerZip(const juce::File& targetZip,
                                               const PlistSettings& settings,
                                               const juce::String& version,
                                               int& outEntryCount)
{
    outEntryCount = 0;
    juce::ZipFile::Builder builder;
    appendDaemonEntries(builder, settings, version, outEntryCount);

    addZipTextEntry(builder, "scripts/install_core.sh",
                    generateInstallerCoreScript(settings, version)); ++outEntryCount;
    addZipTextEntry(builder, "install_macos_apple_silicon.command",
                    generateArchLauncher("arm64", version)); ++outEntryCount;
    addZipTextEntry(builder, "install_macos_intel.command",
                    generateArchLauncher("x86_64", version)); ++outEntryCount;
    addZipTextEntry(builder, "INSTALL.md",
                    generateInstallerReadme(settings, version)); ++outEntryCount;

    if (targetZip.existsAsFile())
        targetZip.deleteFile();
    juce::FileOutputStream fos(targetZip);
    if (!fos.openedOk())
        return false;
    return builder.writeToStream(fos, nullptr);
}

} // namespace nocturn
