NOCTURN.sequencer v1.0.0 — macOS Installer Archive
=======================================================

This archive includes separate macOS installers for Apple Silicon and Intel:

  - install_macos_apple_silicon.command   (M1 / M2 / M3 / M4 — arm64)
  - install_macos_intel.command           (Intel — x86_64)

How to run:
  1. Unzip NOVATION.sequencer.v1.0.0_installer.zip.
  2. Double-click the launcher matching your Mac (or run it in Terminal):
       Apple Silicon:  ./install_macos_apple_silicon.command
       Intel:          ./install_macos_intel.command
     (If macOS Gatekeeper asks, right-click -> Open, or run:
       xattr -dr com.apple.quarantine . )
  3. At the prompt, press ENTER to accept the default VST3 & AU paths or enter custom paths.

What the installer does:
  - Creates ~/NOCTURN.sequencer/bin and ~/NOCTURN.sequencer/config
  - Installs the executable wrapper script: ~/NOCTURN.sequencer/bin/NOCTURN.sequencer
  - Installs autocrap configs: nocturn-midi.json, nocturn-osc.json, nocturn-osc-raw.json
  - Creates log files: ~/NOCTURN.sequencer/NOCTURN.sequencer.log & ~/NOCTURN.sequencer/NOCTURN.sequencer-error.log
  - Generates com.doerd.nocturnsequencer.plist with resolved absolute paths (launchd does not expand '~')
  - Downloads and installs:
      Standalone -> /Applications
        https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-STANDALONE_mac.zip
      VST3       -> chosen path (default: ~/Library/Audio/Plug-Ins/VST3)
        https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-VST3.zip
      AU         -> chosen path (default: ~/Library/Audio/Plug-Ins/Components)
        https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-AU.zip
  - Clears com.apple.quarantine flags and refreshes macOS AudioComponentRegistrar
  - Optionally loads the LaunchAgent (com.doerd.nocturnsequencer) into your user session

USB & DAW SETUP:
  On macOS, NOCTURN.sequencer v1.0.0 includes a built-in zero-daemon IOKit direct USB
  driver (VID 0x1235 / PID 0x000A). If using the optional autocrap MIDI bridge instead,
  disable Novation Nocturn / autocrap in your DAW's MIDI Input & Output preferences.
