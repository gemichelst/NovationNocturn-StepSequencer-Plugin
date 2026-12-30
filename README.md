# NOCTURN.sequencer

**Version:** `v1.0.0`  
**Platforms:** Web App (`React + TypeScript + Vite`) | Native Plugin (`VST3` / `Audio Unit (AU)` / `Standalone` via C++20 & JUCE 8.0.4)

**NOCTURN.sequencer** turns the classic **Novation Nocturn** USB MIDI controller into a **16 / 32 / 64-step polymetric drum machine & sample sequencer** with a **built-in zero-daemon macOS IOKit USB driver**, **raw relative encoders + `0.1×` fine-tune**, **Bank 1 & Bank 2 Speed Dial attributes (13 total)**, **hold-step velocity editing**, **Multi-Out audio bus routing**, **Live MIDI Out**, **drag-and-drop SMF Format 0 MIDI & 2-pass loop-optimized WAV stem export**, virtual controller, live signal monitor, one-click **MASCHINE** & **BITWIG** DAW profiles, macOS LaunchDaemon generator, and interactive hardware help guide.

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

NOCTURN.sequencer uses standard 3-part semantic versioning (`MAJOR.MINOR.PATCH`) displayed in the top bar next to the title (`NOCTURN.sequencer v1.0.0`):

```
MAJOR . MINOR . PATCH
  1   .   0   .   0
```

Pre-1.0 releases have been cleanly renumbered from legacy 4-part tags (`1.0.0.0`–`1.9.0.1`) to `0.0.0`–`0.9.1` in [`CHANGELOG.md`](./CHANGELOG.md).

---

## What's New in `v1.0.0`

- **Raw Relative Encoder Mode, `0.1×` Fine-Tune & Native LED Ring Modes**: Defaults to **Raw relative delta mode** (`RAW`, toggleable to `ACC`) so switching Speed Dial attributes, banks, or patterns never jumps values. Hold **`SHIFT`** while turning `K1`–`K8` (or dragging/scrolling UI encoders) for **`0.1×` precision** (internal float precision). Native hardware & UI ring styles: **`CenterZero`** (`PCH`, `PAN`), **`MinMax`** (level/filter/envelope/FX), and **`SingleDot`** (Speed Dial selector).
- **Bank 2 Speed Dial Attributes (`PAN`, `RES`, `DRV`, `STR`)**: Toggle between **Bank 1** (`VOL`, `PCH`, `ATK`, `DEC`, `SUS`, `REL`, `FLT`, `REV`, `DLY`) and **Bank 2** (**`PAN`** stereo pan, **`RES`** filter resonance `Q 0.7–18.0`, **`DRV`** soft-clip saturation `0–63` → lo-fi bitcrush `64–127`, **`STR`** sample start offset `0–90%`) via UI toggle buttons, **double-tap `CC 81` (`< 350 ms`)**, or **`SHIFT + B5`**.
- **Direct Hardware Velocity Editing (Hold Step + Turn)**: Hold any step button **`B1`–`B16`** (physical or UI pad) and turn the **Speed Dial** (or encoder) to edit that step's exact velocity (`12–127`). The Speed Dial 11-LED ring mirrors the velocity while held and snaps back on release.
- **Built-In Zero-Daemon Native macOS IOKit USB Driver**: `NocturnDriverBridge` includes a native macOS **IOKit (`IOUSBLib.h`)** direct USB interrupt driver (`-framework IOKit -framework CoreFoundation`, universal `arm64` + `x86_64`, zero Homebrew `libusb` required). Talks directly to `VID 0x1235 / PID 0x000A` out of the box with selectable `TransportBackend` (`Auto`, `Direct USB (IOKit)`, `autocrap MIDI`, `OSC Bridge`).
- **Multi-Output Audio Bus Routing (Native Plugin)**: JUCE 8 `BusesProperties` exposes **Main Stereo** + **`K1 Out`–`K8 Out`** aux stereo buses + **`FX Return`** stereo bus, with per-lane **`Main` / `Aux` / `Both`** routing.
- **Live MIDI Out + Drag-and-Drop MIDI & 2-Pass Loop-Optimized WAV Stems**:
  - Editable per-lane **MIDI Note** (`C1–G1` / `36–43` default) and toggleable **Per-Lane MIDI Channels (`Ch 1–8` vs global `Ch 10`)**.
  - **`DRAG MIDI`**: Consolidated single-track **SMF Format 0 `.mid`** clip (480 PPQ, polymetric LCM loop length, swing, velocities, channels).
  - **`DRAG WAV`**: **2-pass seamless loop-optimized 16-bit stereo WAV** (warms reverb/delay in pass 1, extracts clean loop in pass 2) for **Master Mix** or individual **`K1`–`K8`** stems.
- **Native UI Encoding Fix**: Replaced raw non-ASCII UTF-8 literals (`·`, `—`) in JUCE C++ UI/mapping files with clean ASCII (`|`, `-`) to prevent garbled characters on macOS.
- **Complete Changelog & Core Features Retained**: Always-on DAW host sync (native), `MASCHINE`/`BITWIG` profiles (native), Saved Patterns with Project/Track Title, polymetric 16/32/64-step sequencer, About overlay, interactive Help diagram, dark tooltips, and LaunchDaemon / macOS Installer ZIP builders.

---

## Hardware Connection & DAW MIDI Setup

- **macOS Zero-Daemon USB (Recommended in `v1.0.0`):** The native VST3 / AU / Standalone plugin automatically connects to **Novation Nocturn (`VID 0x1235 / PID 0x000A`)** via the built-in **IOKit** direct USB driver — no `autocrap` daemon required and no CoreMIDI port contention.
- **Optional `autocrap` MIDI Bridge:** If you choose the **autocrap MIDI** transport backend instead (or use WebMIDI), **disable both MIDI Input and MIDI Output** for **Novation Nocturn / autocrap** in your DAW's MIDI preferences (**Ableton Live, Logic Pro, Cubase, FL Studio, Bitwig Studio, Maschine, Studio One, Reaper**). Otherwise, the DAW locks the port and triggers a controller error.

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
Click **`VST3 / AU Source (.zip)`** in the web app footer to download `NOCTURNsequencer_v1.0.0.zip` containing the complete C++/JUCE 8 project, build scripts, installer templates, and documentation (`README.md`, `DOCUMENTATION.md`, `CHANGELOG.md`).

---

## Build & Install — Native Plugin (VST3 / AU / Standalone)

The native plugin lives in [`native-plugin/`](./native-plugin/) (or inside the exported `.zip`). CMake automatically downloads **JUCE 8.0.4** via `FetchContent`.

### macOS (Apple Silicon & Intel Universal — AU + VST3 + Standalone)

#### 1. Prerequisites
- macOS `11.0+` (Big Sur or newer)
- **Xcode** (recommended) or Xcode Command Line Tools (`xcode-select --install`)
- **Homebrew** packages: `brew install cmake pkg-config` (optional: `libusb` only for legacy libusb fallback — built-in **IOKit** requires zero external libraries and supports universal `arm64` + `x86_64` out of the box)

#### 2. Build
```bash
cd native-plugin
chmod +x build_macos.sh
./build_macos.sh
```

**Updating an existing build folder:** Copy the new source files over your existing `native-plugin/` folder while **keeping `build-macos/`** — `build_macos.sh` automatically reuses the cached `juceaide` binary for much faster rebuilds.

**Build environment overrides (optional):**
```bash
NOCTURN_BUILD_UNIVERSAL=OFF ./build_macos.sh   # Single-arch native build
MACOSX_DEPLOYMENT_TARGET=15.0 ./build_macos.sh # Target newer macOS SDK
CLEAN_BUILD=1 ./build_macos.sh                 # Force full clean rebuild incl. juceaide
```

#### 3. Packaged Release Archives (`./dist-macos/`)
| Archive | Source Path | Download / Hosting URL |
| --- | --- | --- |
| `NOCTURNsequencer-STANDALONE_mac.zip` | `./build-macos/NovationNocturnAutocrap_artefacts/Release/Standalone/` | `https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-STANDALONE_mac.zip` |
| `NOCTURNsequencer-VST3.zip` | `./build-macos/NovationNocturnAutocrap_artefacts/Release/VST3/` | `https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-VST3.zip` |
| `NOCTURNsequencer-AU.zip` | `./build-macos/NovationNocturnAutocrap_artefacts/Release/AU/` | `https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-AU.zip` |
| `NOVATION.sequencer.v1.0.0_installer.zip` | `./installer/` (Apple Silicon + Intel) | Optional installer download |

#### 4. Automated macOS Installer (Apple Silicon & Intel)
Unzip `NOVATION.sequencer.v1.0.0_installer.zip` (also downloadable from the **Daemon** tab) and launch the script matching your Mac:
- **Apple Silicon (`arm64`):** `./install_macos_apple_silicon.command`
- **Intel (`x86_64`):** `./install_macos_intel.command`

#### 5. Local Installed Output Locations
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/NOCTURN.sequencer.vst3`
- **AU:** `~/Library/Audio/Plug-Ins/Components/NOCTURN.sequencer.component`
- **Standalone:** `build-macos/NovationNocturnAutocrap_artefacts/Release/Standalone/NOCTURN.sequencer.app`

If Logic Pro doesn't list the AU immediately:
```bash
killall -9 AudioComponentRegistrar
```

---

### Windows (VST3 + Standalone)
Install **Visual Studio 2022** (*Desktop development with C++*) and **CMake 3.22+**, then run:
```powershell
cd native-plugin
.\build_windows.ps1
```
- **VST3:** `C:\Program Files\Common Files\VST3\NOCTURN.sequencer.vst3`
- **Standalone:** `build-win\NovationNocturnAutocrap_artefacts\Release\Standalone\NOCTURN.sequencer.exe`

---

### Linux (VST3 + Standalone)
```bash
sudo apt install build-essential cmake pkg-config \
  libasound2-dev libfreetype6-dev libx11-dev libxinerama-dev \
  libxrandr-dev libxcursor-dev libwebkit2gtk-4.1-dev libusb-1.0-0-dev

cd native-plugin
chmod +x build_linux.sh
./build_linux.sh
```
- **VST3:** `~/.vst3/NOCTURN.sequencer.vst3`
- **Standalone:** `build-linux/NovationNocturnAutocrap_artefacts/Release/Standalone/NOCTURN.sequencer`

---

## Hardware MIDI Map (`v1.0.0`)

| Control | Direction | CC / Sequence | Normal Mode | `SHIFT` / Hold Mode |
| --- | --- | --- | --- | --- |
| `K1`–`K8` Encoders | In / Out (LED Ring) | `CC 64–71` | Edit active attribute (`RAW` relative default; `CenterZero` for `PCH`/`PAN`) | **Hold `SHIFT`:** `0.1×` fine-tune |
| `K1`–`K8` Touch | In | `CC 95–102` | Select & audition sample lane, reload LEDs | Select & audition lane |
| `B1`–`B4` | In / Out (LED) | `CC 112–115` | Toggle steps 1–4; **hold + turn dial = velocity (12–127)** | **`SHIFT + B1–B4`:** Jump to Page 1–4 |
| `B5` | In / Out (LED) | `CC 116` | Toggle step 5; hold + turn dial = velocity | **`SHIFT + B5`:** Toggle **Bank 1 ↔ Bank 2** |
| `B8` | In / Out (LED) | `CC 119` | Toggle step 8; hold + turn dial = velocity | **`SHIFT + B8`:** Toggle **Follow Playhead** |
| `B14`–`B16` | In / Out (LED) | `CC 125–127` | Toggle steps 14–16; hold + turn dial = velocity | **`SHIFT + B14–B16`:** Set length **16 / 32 / 64** |
| `speedDial` | In / Out (LED Ring) | `CC 74` / `CC 80` | Cycle active Bank attrs (`SingleDot` ring) | Hold `SHIFT`: length; **Hold step**: velocity (`MinMax` ring) |
| `speedDialButton` | In | `CC 81` | Tap: Play/Stop (Standalone) | **Double-tap (`<350 ms`):** Bank 1↔2 · **Hold:** `SHIFT` |
| `xfader` | In | `[72, 73]` (8-bit) | Swing, Master Volume, or FX Return | — |
| `xfaderTouch` | In | `CC 83` | Crossfader touch signal | — |

### Speed Dial Attributes (13 Total)
- **Bank 1 (9):** `VOL` | `PCH` *(Center-Zero, default `0 st`)* | `ATK` | `DEC` | `SUS` | `REL` | `FLT` | `REV` | `DLY`
- **Bank 2 (4):** `PAN` *(Center-Zero, default `C`)* | `RES` *(`Q 0.7–18.0`)* | `DRV` *(`0–63` sat / `64–127` bitcrush)* | `STR` *(`0–90%` start offset)*

### DAW Profiles (`Config` Tab — Native Plugin)
| Profile | File | MIDI Channel(s) | Knobs `K1`–`K8` | Touch | Pads `B1`–`B16` | Speed Dial / Push | Crossfader |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **Default** | `nocturn-midi.json` | Ch 14 (`0xBD`, JSON `13`) | `CC 64–71` | `CC 95–102` | `CC 112–127` | `CC 74` (LED `80`) / `CC 81` | `[72, 73]` |
| **MASCHINE** | `nocturn-maschine.json` | Ch 1 (`0xB0`, JSON `0`) | `CC 14–21` | `CC 22–29` | `Note 36–51` (`C1–D#2`) | `CC 1` (LED `80`) / `CC 64` | `CC 7` |
| **BITWIG** | `nocturn-bitwig.json` | Ch 1 (`0xB0`) / Pads Ch 10 (`0xB9`) | `CC 20–27` | `CC 102–109` | `Note 36–51` (`C1–D#2`, Ch 10) | `CC 74` (LED `80`) / `CC 81` | `CC 11` |

---

## Recent Changelog Summary

See full details in [`CHANGELOG.md`](./CHANGELOG.md).

- **`v1.0.0` (2026-12-30):** Raw relative encoders, `SHIFT` `0.1×` fine-tune, native LED ring modes, Bank 2 (`PAN`, `RES`, `DRV`, `STR`), hold-step velocity editing, built-in zero-daemon macOS IOKit USB driver, Multi-Out audio bus routing (`Main` + `K1–K8` + `FX Return`), Live MIDI Out, drag-and-drop SMF Format 0 MIDI & 2-pass WAV stem exports, ASCII UI cleanup, and version reset (`0.0.0`–`0.9.1` → `1.0.0`).
- **`v0.9.1` (2026-12-29):** Added 7 UI screenshots in a 3×3 `README.md` grid.
- **`v0.9.0` (2026-12-29):** Full 1:1 native plugin parity (`AboutModalComponent`, `MacInstallerBuilder`, Pitch reset to `0 st`, Daemon tab parity).
- **`v0.8.0` (2026-12-29):** Automated macOS release archives (`dist-macos/`), locked LaunchDaemon defaults, unified ZIP bundle, and Apple Silicon / Intel installer.
- **`v0.0.0`–`v0.7.0`:** Initial Web App, TR drum synth, polymetric 16/32/64-step sequencer, native JUCE 8 VST3/AU/Standalone plugin, always-on DAW host sync, Sample Pitch, `MASCHINE`/`BITWIG` profiles, and interactive Help guide.

---

## Original Credits

Originally imported from [`gemichelst/Novation-Nocturn-Tools`](https://github.com/gemichelst/Novation-Nocturn-Tools) and built upon [`ahihi/autocrap`](https://github.com/ahihi/autocrap) — thanks to both authors for the original `autocrap` driver and macOS tooling.
