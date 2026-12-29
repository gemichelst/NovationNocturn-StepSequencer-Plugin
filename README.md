# NOCTURN.sequencer

**Version:** `v1.9.0.1`  
**Platforms:** Web App (`React + TypeScript + Vite`) · Native Plugin (`VST3` / `Audio Unit (AU)` / `Standalone` via C++20 & JUCE 8.0.4)

**NOCTURN.sequencer** turns the classic **Novation Nocturn** USB MIDI controller (via the `autocrap` driver bridge) into a **16 / 32 / 64-step polymetric drum machine & sample sequencer**, complete with a virtual hardware controller, live MIDI/OSC signal monitor, JSON mapping editor, one-click **MASCHINE** & **BITWIG** DAW profiles, macOS LaunchDaemon generator, and interactive hardware help guide.

- **Full Technical & User Manual:** [`DOCUMENTATION.md`](./DOCUMENTATION.md)
- **Version History:** [`CHANGELOG.md`](./CHANGELOG.md)
- **Native Plugin Source & Build Scripts:** [`native-plugin/`](./native-plugin/)

---

## Screenshots

| | | |
| :---: | :---: | :---: |
| <a href="./screenshots/NOCTURNsequencer_MainView1.png"><img src="./screenshots/NOCTURNsequencer_MainView1.png" width="280" alt="Sequencer Main View 1" /></a><br /><sub>**Sequencer — Encoders & Steps**</sub> | <a href="./screenshots/NOCTURNsequencer_MainView2.png"><img src="./screenshots/NOCTURNsequencer_MainView2.png" width="280" alt="Sequencer Main View 2" /></a><br /><sub>**Sequencer — 8-Lane Matrix & Signal Monitor**</sub> | <a href="./screenshots/NOCTURNsequencer_ControllerView.png"><img src="./screenshots/NOCTURNsequencer_ControllerView.png" width="280" alt="Virtual Controller View" /></a><br /><sub>**Virtual Controller**</sub> |
| <a href="./screenshots/NOCTURNsequencer_ConfigView.png"><img src="./screenshots/NOCTURNsequencer_ConfigView.png" width="280" alt="Config & Mappings View" /></a><br /><sub>**Config & DAW Profiles**</sub> | <a href="./screenshots/NOCTURNsequencer_DaemonView.png"><img src="./screenshots/NOCTURNsequencer_DaemonView.png" width="280" alt="macOS LaunchDaemon Generator" /></a><br /><sub>**LaunchDaemon & Installer**</sub> | <a href="./screenshots/NOCTURNsequencer_HelpView.png"><img src="./screenshots/NOCTURNsequencer_HelpView.png" width="280" alt="Interactive Hardware Help" /></a><br /><sub>**Interactive Help Guide**</sub> |
| <a href="./screenshots/NOCTURNsequencer_About.png"><img src="./screenshots/NOCTURNsequencer_About.png" width="280" alt="About NOCTURN.sequencer" /></a><br /><sub>**About Overlay**</sub> | | |

---

## Versioning Policy

NOCTURN.sequencer uses a 4-part version displayed directly in the top bar next to the title (`NOCTURN.sequencer v1.9.0.1`):

```
MAJOR . MINOR . PATCH . BUILD
  1   .   9   .   0   .   1
```

| Segment | Meaning |
| --- | --- |
| **MAJOR** | Breaking protocol, state format, or major architectural overhaul |
| **MINOR** | New features (e.g., macOS Installer & release archives, Sample Pitch, DAW profiles, 64-step polymetry, JUCE plugin) |
| **PATCH** | Bug fixes, DSP/timing fixes, macOS/Windows/Linux build fixes |
| **BUILD** | Incremental hotfix, packaging, or documentation revision |

> Note: `package.json` uses the 3-part npm-compatible semver (`1.9.0`), while the UI, CMake project (`VERSION 1.9.0.1`), `NOCTURN_APP_VERSION`, exported source `.zip` (`NOCTURNsequencer_v1.9.0.1.zip`), macOS installer (`NOVATION.sequencer.v1.9.0.1_installer.zip`), and changelog use the full 4-part version (`1.9.0.1`).

---

## Highlights (`v1.9.0.1`)

- **Repository Screenshots Gallery**: Added 7 high-resolution UI screenshots under [`screenshots/`](./screenshots/) displayed as a clickable **3×3 thumbnail grid** directly in `README.md` (`MainView1`, `MainView2`, `ControllerView`, `ConfigView`, `DaemonView`, `HelpView`, `About`).
- **Full 1:1 Web App, Standalone & Plugin Parity**: Brought the native VST3 / AU / Standalone plugins into complete feature and UI parity with the web app (keeping DAW host sync & `MASCHINE`/`BITWIG` profiles native-only):
  - **About Overlay (`AboutModalComponent`)**: Clicking **`NOCTURN.sequencer`** in the top bar opens the developer modal featuring **gemichelst aka doerd**, **doerd.de**, **buntepanther.com**, and `github.com/gemichelst/NovationNocturnSequencer` with clickable browser links and `Esc`/backdrop dismiss.
  - **Native macOS Installer ZIP Export (`MacInstallerBuilder`)**: The **Daemon** tab in Standalone/VST3/AU offers **`Download macOS Installer (.zip)`** (`NOVATION.sequencer.v1.9.0.1_installer.zip` with Intel & Apple Silicon launchers) alongside **`Download Bundle (.zip)`**, plus a **`Fixed defaults`** badge, `launchd` `~` note, clickable **`macOS Installer Download Targets`** card (`https://tools.doerd.de/NOCTURNsequencer/...`), dismissible export status banner, and `Copy`/`Copied` feedback.
  - **Pitch Encoder Double-Click Reset**: Double-clicking `K1`–`K8` on **Sample Pitch (`PCH`)** resets cleanly to **`0 st` (`MIDI 64`)** instead of `-12 st` (`0`), matching the web app.
  - **Standalone Footer & Help Polish**: Footer accurately displays `(Standalone)` vs `(VST3 / AU)`, and **Help** shows custom loaded sample names in the `K1`–`K8` inspector plus the complete DAW list (`Bitwig Studio`, `Maschine`, `Studio One`, etc.).
- **Automated macOS Release Archives (`./dist-macos/`)**: `build_macos.sh` packages finished builds cleanly with `ditto` into:
  - `NOCTURNsequencer-STANDALONE_mac.zip` (`.app`)
  - `NOCTURNsequencer-VST3.zip` (`.vst3`)
  - `NOCTURNsequencer-AU.zip` (`.component`)
  - `NOVATION.sequencer.v1.9.0.1_installer.zip` (separated Apple Silicon & Intel installer)
- **Locked LaunchDaemon Defaults & Unified ZIP Bundle**: The **Daemon** tab displays read-only default paths (`~/NOCTURN.sequencer/...`, `~/Library/Audio/Plug-Ins/VST3`, `~/Library/Audio/Plug-Ins/Components`, `com.doerd.nocturnsequencer`) and provides unified ZIP exports (`NOCTURNsequencer-LaunchDaemon_v1.9.0.1.zip` & `NOVATION.sequencer.v1.9.0.1_installer.zip`).
- **Separated Intel & Apple Silicon macOS Installer (`NOVATION.sequencer.v1.9.0.1_installer.zip`)**: Includes `install_macos_apple_silicon.command` (`arm64`) and `install_macos_intel.command` (`x86_64`), customizable VST3/AU paths, wrapper/config/log setup, absolute-path `launchd` `.plist` generation, automatic downloads from `https://tools.doerd.de/NOCTURNsequencer/...`, quarantine removal, and Audio Unit cache refresh.
- **Dynamic ZIP Naming**: Exporting the native plugin source archive downloads **`NOCTURNsequencer_v1.9.0.1.zip`** matching the active app version.
- **Rebranded & Versioned UI**: Top bar displays **`NOCTURN.sequencer v1.9.0.1`** in both the web app and native VST3 / AU / Standalone plugin.
- **Per-Track Sample Pitch (`PCH`)**: Added **Sample Pitch (`-12` to `+12` semitones, default `0 st`)** on the Speed Dial right before `ATK / Attack`. Works seamlessly across all 8 built-in TR drum synth voices and custom loaded `WAV`/`AIFF`/`MP3`/`OGG`/`FLAC` samples.
- **DAW Profile Switcher (`MASCHINE` / `BITWIG`)**: Switch profiles in the native plugin **Config** tab to automatically configure MIDI channels, knob CCs, touch CCs, pad notes, Speed Dial, push button, and crossfader mappings for **NI Maschine** (`nocturn-maschine.json`) or **Bitwig Studio** (`nocturn-bitwig.json`).
- **Always-On DAW Host Sync (VST3 / AU)**: Tempo (including live and fractional BPM changes), Play/Stop, loops, and timeline seeks automatically follow your host DAW playhead with drift-free PPQ-locked swung 16ths.
- **Polymetric 16 / 32 / 64-Step Sequencer**: Independent loop length per lane (`K1`–`K8`), smart bar tiling on expansion, `Copy → Next` page duplication, per-step velocity (`12–127`), **Follow Playhead** auto-paging, and Saved Patterns with **Pattern Name + Project/Track Title**.
- **Interactive Hardware Help & Tooltips**: Dedicated **Help** tab in the native plugin with an interactive Novation Nocturn outline, hover/click inspector for every knob/button/slider, quick-reference cards, and dark-themed hover tooltips on every control.
- **Glowing Hardware/Software LEDs**: Live 16-LED hardware mirror strip, BPM-synced pulse animations, `Smooth Trail (Comet)` running light, overlap-safe restore timers, `K1`–`K8` hit flashes, and optional `CC 80` beat ring pulse.

---

## IMPORTANT: Disable Novation Nocturn in Your DAW's MIDI Settings

Before loading **NOCTURN.sequencer** as a VST3 or AU plugin in **Ableton Live, Logic Pro, Cubase, FL Studio, Bitwig Studio, Maschine, Studio One, or Reaper**:

1. Open your DAW's **MIDI / Control Surfaces Preferences**.
2. **DISABLE both MIDI Input and MIDI Output** for **Novation Nocturn / autocrap** (do **not** enable Track, Sync, or Remote for it).
3. Load **NOCTURN.sequencer** on a stereo instrument track and click **Connect MIDI** in the plugin top bar (or select the Nocturn port from the dropdown).

> **Why?** The plugin opens a direct bidirectional MIDI connection to the Novation Nocturn for live knob ring feedback, running-light step LEDs, and `SHIFT` overlays. If your DAW also enables the Nocturn in its MIDI preferences, the DAW locks the port and triggers a **controller / port conflict error**.

---

## Quick Start — Web App

### Prerequisites
- Node.js `18+` and `npm`
- Optional: Chromium-based browser (Chrome, Edge, Brave, Arc) for WebMIDI direct hardware I/O

### Install & Run
```bash
npm install
npm run dev
```
Open `http://localhost:3000`.

### Production Build & Type Check
```bash
npm run lint     # tsc --noEmit
npm run build    # outputs to dist/
npm run preview  # preview production bundle on port 3000
```

### Export Native Plugin Source Archive
Click **`VST3 / AU Source (.zip)`** in the web app footer to download `NOCTURNsequencer_v1.9.0.1.zip` containing the complete C++/JUCE 8 project, build scripts, installer templates, and documentation (`README.md`, `DOCUMENTATION.md`, `CHANGELOG.md`).

---

## Build & Install — Native Plugin (VST3 / AU / Standalone)

The native plugin lives in [`native-plugin/`](./native-plugin/) (or inside the exported `.zip`). CMake automatically downloads **JUCE 8.0.4** via `FetchContent`.

### macOS (Apple Silicon & Intel Universal — AU + VST3 + Standalone)

#### 1. Prerequisites
- macOS `11.0+` (Big Sur or newer)
- **Xcode** (recommended) or Xcode Command Line Tools:
  ```bash
  xcode-select --install
  # If full Xcode is installed, ensure it is selected:
  sudo xcode-select -s /Applications/Xcode.app/Contents/Developer
  ```
- **Homebrew** packages:
  ```bash
  brew install cmake pkg-config libusb
  ```
  > `libusb` enables optional direct USB Interrupt I/O (`0x1235:0x000A`). Note: if Homebrew's `libusb` is single-arch (`arm64` only) during a universal build, CMake automatically disables direct USB cleanly and uses MIDI/OSC drivers.

#### 2. Build
```bash
cd native-plugin
chmod +x build_macos.sh
./build_macos.sh
```

**Updating an existing build folder:** Copy the new source files over your existing `native-plugin/` folder while **keeping `build-macos/`** — `build_macos.sh` automatically reuses the cached `juceaide` binary for much faster rebuilds.

**Build environment overrides (optional):**
```bash
# Single-arch native build (also enables single-arch Homebrew libusb):
NOCTURN_BUILD_UNIVERSAL=OFF ./build_macos.sh

# Target newer macOS SDK (e.g. macOS 15):
MACOSX_DEPLOYMENT_TARGET=15.0 ./build_macos.sh

# Force a clean rebuild including juceaide:
CLEAN_BUILD=1 ./build_macos.sh
```

#### 3. Packaged Release Archives (`./dist-macos/`)
After compiling, `build_macos.sh` automatically packages all macOS artifacts using `ditto` (preserving symlinks, frameworks, and signatures) and prints SHA-256 checksums:

| Archive | Source Path | Download / Hosting URL |
| --- | --- | --- |
| `NOCTURNsequencer-STANDALONE_mac.zip` | `./build-macos/NovationNocturnAutocrap_artefacts/Release/Standalone/` | `https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-STANDALONE_mac.zip` |
| `NOCTURNsequencer-VST3.zip` | `./build-macos/NovationNocturnAutocrap_artefacts/Release/VST3/` | `https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-VST3.zip` |
| `NOCTURNsequencer-AU.zip` | `./build-macos/NovationNocturnAutocrap_artefacts/Release/AU/` | `https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-AU.zip` |
| `NOVATION.sequencer.v1.9.0.1_installer.zip` | `./installer/` (Apple Silicon + Intel) | Optional installer download |

#### 4. Automated macOS Installer (Apple Silicon & Intel)
Unzip `NOVATION.sequencer.v1.9.0.1_installer.zip` (also downloadable from the **Daemon** tab in the web app, Standalone app, and plugins) and launch the script matching your Mac:
- **Apple Silicon (`arm64`):** `./install_macos_apple_silicon.command`
- **Intel (`x86_64`):** `./install_macos_intel.command`

The installer lets you customize the VST3 & AU paths (defaults: `~/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components`), keeps Standalone in `/Applications`, creates `~/NOCTURN.sequencer/{bin,config}`, installs the wrapper script, `nocturn-*.json` configs, log files, and resolved `com.doerd.nocturnsequencer.plist` (expanding `~` to absolute paths for `launchd`), downloads & extracts all three archives cleanly, removes `com.apple.quarantine`, refreshes `AudioComponentRegistrar`, and offers to load the LaunchAgent.

#### 5. Local Installed Output Locations
CMake automatically installs the plugin bundles after compilation (`COPY_PLUGIN_AFTER_BUILD TRUE`):
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/NOCTURN.sequencer.vst3`
- **AU:** `~/Library/Audio/Plug-Ins/Components/NOCTURN.sequencer.component`
- **Standalone:** `build-macos/NovationNocturnAutocrap_artefacts/Release/Standalone/NOCTURN.sequencer.app`

#### 6. Refresh macOS Audio Unit Cache (if Logic Pro doesn't list it)
```bash
killall -9 AudioComponentRegistrar
```
Then restart Logic Pro and run **Plug-in Manager → Rescan**.

---

### Windows (VST3 + Standalone)

#### 1. Prerequisites
- **Visual Studio 2022** with *Desktop development with C++*
- **CMake 3.22+** (included with VS or from cmake.org)
- Optional: `libusb-1.0` via `vcpkg` (`vcpkg install libusb`)

#### 2. Build & Install
```powershell
cd native-plugin
.\build_windows.ps1
```

#### 3. Installed Output Locations
- **VST3:** `C:\Program Files\Common Files\VST3\NOCTURN.sequencer.vst3`
- **Standalone:** `build-win\NovationNocturnAutocrap_artefacts\Release\Standalone\NOCTURN.sequencer.exe`

---

### Linux (VST3 + Standalone)

#### 1. Prerequisites (Ubuntu / Debian)
```bash
sudo apt install build-essential cmake pkg-config \
  libasound2-dev libfreetype6-dev libx11-dev libxinerama-dev \
  libxrandr-dev libxcursor-dev libwebkit2gtk-4.1-dev libusb-1.0-0-dev
```

#### 2. Build & Install
```bash
cd native-plugin
chmod +x build_linux.sh
./build_linux.sh
```

#### 3. Installed Output Locations
- **VST3:** `~/.vst3/NOCTURN.sequencer.vst3`
- **Standalone:** `build-linux/NovationNocturnAutocrap_artefacts/Release/Standalone/NOCTURN.sequencer`

---

### Building with an Existing Local JUCE Checkout
```bash
cmake -S native-plugin -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
```

---

## Hardware MIDI Map (`nocturn-midi.json` Default)

| Control | Direction | CC / Sequence | Normal Mode | `SHIFT` Mode (Hold `CC 81`) |
| --- | --- | --- | --- | --- |
| `K1`–`K8` Encoders | In / Out (LED Ring) | `CC 64–71` | Edit active Speed Dial attribute for lane `K1`–`K8` | Same parameter editing |
| `K1`–`K8` Touch | In | `CC 95–102` | Select & audition sample lane, reload LEDs | Select & audition lane |
| `B1`–`B4` | In / Out (LED) | `CC 112–115` | Toggle steps 1–4 on active page | Jump to **Page 1–4** |
| `B8` | In / Out (LED) | `CC 119` | Toggle step 8 on active page | Toggle **Follow Playhead** |
| `B14`–`B16` | In / Out (LED) | `CC 125–127` | Toggle steps 14–16 on active page | Set lane length **16 / 32 / 64** |
| `speedDial` | In / Out (LED Ring) | `CC 74` / `CC 80` | Cycle 9 attributes (`VOL`, `PCH`, `ATK`, `DEC`, `SUS`, `REL`, `FLT`, `REV`, `DLY`) | Sweep lane length **16 / 32 / 64** |
| `speedDialButton` | In | `CC 81` | Quick tap `< 260 ms`: Play / Stop (Standalone) | Hold: Activate **SHIFT** |
| `xfader` | In | `[72, 73]` (8-bit) | Swing, Master Volume, or FX Return | — |
| `xfaderTouch` | In | `CC 83` | Crossfader touch signal | — |

### DAW Profiles (`Config` Tab)

| Profile | File | MIDI Channel(s) | Knobs `K1`–`K8` | Touch | Pads `B1`–`B16` | Speed Dial / Push | Crossfader |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **Default** | `nocturn-midi.json` | Ch 14 (`0xBD`, JSON `13`) | `CC 64–71` | `CC 95–102` | `CC 112–127` | `CC 74` (LED `80`) / `CC 81` | `[72, 73]` |
| **MASCHINE** | `nocturn-maschine.json` | Ch 1 (`0xB0`, JSON `0`) | `CC 14–21` | `CC 22–29` | `Note 36–51` (`C1–D#2`) | `CC 1` (LED `80`) / `CC 64` | `CC 7` |
| **BITWIG** | `nocturn-bitwig.json` | Ch 1 (`0xB0`) / Pads Ch 10 (`0xB9`) | `CC 20–27` | `CC 102–109` | `Note 36–51` (`C1–D#2`, Ch 10) | `CC 74` (LED `80`) / `CC 81` | `CC 11` |

---

## Troubleshooting

- **Controller / port conflict error in DAW:** Disable **Novation Nocturn / autocrap** in your DAW's MIDI Input & Output settings and connect inside the plugin header instead.
- **`juceaide` link error on macOS (`___cxa_init_primary_exception` / `std::exception_ptr`):** `build_macos.sh` automatically clears polluted `LDFLAGS`/`CPPFLAGS`/`CPATH`/`LIBRARY_PATH` env vars and pins AppleClang + SDK via `xcrun`. If it persists, verify `xcode-select -p` or run `MACOSX_DEPLOYMENT_TARGET=15.0 ./build_macos.sh`.
- **Single-arch Homebrew `libusb` warning on macOS universal build:** Expected when Homebrew installs `arm64`-only `libusb`. CMake automatically falls back to MIDI/OSC/Host drivers; run `NOCTURN_BUILD_UNIVERSAL=OFF ./build_macos.sh` if you specifically want direct USB on your host architecture.
- **Logic Pro doesn't show the new AU:** Run `killall -9 AudioComponentRegistrar` and rescan in Logic's Plug-in Manager.
- **Plugin renamed from `Novation Nocturn Autocrap`:** Internal plugin manufacturer/ID codes (`NvNa` / `Nctn`) and CMake target name are intentionally preserved so existing DAW sessions and cached `build-macos/` folders remain compatible.

---

## Original Credits

Originally imported from [`gemichelst/Novation-Nocturn-Tools`](https://github.com/gemichelst/Novation-Nocturn-Tools) and built upon [`ahihi/autocrap`](https://github.com/ahihi/autocrap) — thanks to both authors for the original `autocrap` driver and macOS tooling.
