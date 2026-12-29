# NOCTURN.sequencer — Native VST3 / AU / Standalone Plugin

**Version:** `v1.9.0.0`  
**Framework:** C++20 · JUCE 8.0.4 · CMake 3.22+  
**Formats:** `VST3` (macOS, Windows, Linux) · `Audio Unit (AU)` (macOS) · `Standalone`

A complete 1:1 native plugin port of **NOCTURN.sequencer**, turning the **Novation Nocturn** USB MIDI controller into a polymetric 16/32/64-step drum machine & sample sequencer with Sample Pitch, one-click **MASCHINE** & **BITWIG** DAW profiles, always-on host sync, interactive Help diagram, hover tooltips, live signal monitor, and LaunchDaemon generator.

- **Full Technical & User Manual:** [`DOCUMENTATION.md`](./DOCUMENTATION.md)
- **Version History:** [`CHANGELOG.md`](./CHANGELOG.md)

---

## Module Overview

| Module | Files | Description |
| --- | --- | --- |
| **Build Config** | `CMakeLists.txt`, `build_macos.sh`, `build_windows.ps1`, `build_linux.sh`, `installer/` | Fetches JUCE 8.0.4 via `FetchContent`, checks `libusb-1.0` arch compatibility (`lipo -archs`), builds Universal macOS (`arm64;x86_64`) AU + VST3 + Standalone, and packages `dist-macos/*.zip` archives + Intel/Apple Silicon installer. |
| **Hardware Drivers** | `Source/Drivers/NocturnProtocol.h`, `NocturnDriverBridge.{h,cpp}` | Host DAW MIDI I/O, direct OS MIDI (`autocrap`/`Nocturn` port auto-detection, paced clear-all → light-active LED queue), OSC UDP (`127.0.0.1:9900/9901/9902`), and optional `libusb-1.0` USB Interrupt driver (`0x1235:0x000A`, EP `0x81`/`0x02`). |
| **Mapping Engine** | `Source/Drivers/NocturnMappingEngine.{h,cpp}`, `MacInstallerBuilder.{h,cpp}` | `nocturn-midi.json`, `nocturn-osc.json`, `nocturn-osc-raw.json`, one-click **MASCHINE** (`nocturn-maschine.json`) & **BITWIG** (`nocturn-bitwig.json`) DAW profiles, `Range`/`Single` expansion, startup trace, `com.doerd.nocturnsequencer.plist` template, `NOCTURN.sequencer` wrapper script, and native LaunchDaemon / macOS Installer ZIP builders. |
| **DSP Drum Engine** | `Source/DSP/DrumEngine.{h,cpp}` | 8 TR synth voices (`kick`, `snare`, `closedHat`, `openHat`, `clap`, `lowTom`, `rim`, `fmPerc`), custom `WAV`/`AIFF`/`MP3`/`OGG`/`FLAC` playback, per-track **Sample Pitch (`-12..0..+12 st`, default `0 st`)**, low-pass filter (`80Hz–18kHz`), ADSR, stereo convolution reverb (`1.7s`), dotted-8th delay (`3200Hz` LP), bus compressor (`-10dB`, `4:1`). |
| **Step Sequencer** | `Source/Sequencer/SequencerTypes.h`, `PatternPresets.h`, `SequencerEngine.{h,cpp}` | Polymetric `16/32/64`-step lanes, smart bar tiling, `Copy → Next`, swing, Speed Dial `SHIFT` mode (`CC 81`), Follow Playhead, 5 starter presets, Saved Patterns (with **Project / Track Title**), JSON export/import, and DAW state save/restore. |
| **Plugin Processor** | `Source/PluginProcessor.{h,cpp}` | `APVTS` automation, **always-on** DAW host sync (live/fractional BPM, PPQ-locked playhead, start/stop, loop/seek re-sync), remapped DAW profile CC routing, lock-free FIFOs, overlap-safe LED restore timers, and `CC 80` beat ring pulse. |
| **1:1 Native UI** | `Source/PluginEditor.{h,cpp}`, `Source/UI/*` | Top bar **`NOCTURN.sequencer v1.9.0.0`**, clickable **About** overlay (`AboutModalComponent`), 5 tabs (`Sequencer`, `Controller`, `Config`, `Daemon`, `Help`), locked LaunchDaemon defaults + LaunchDaemon & macOS Installer ZIP exports + download target links, 11-LED encoders (Pitch resets to `0 st`), 16-LED hardware mirror strip, BPM-synced pulse pads, velocity lane, 8-lane matrix, Signal Monitor, DAW profile switcher, interactive Help outline, dark hover tooltips, and accurate `(Standalone)` / `(VST3 / AU)` footer. |

---

## Build & Install Instructions

### macOS (AU + VST3 + Standalone — Apple Silicon & Intel Universal)

```bash
# Install prerequisites (libusb enables optional direct USB Interrupt I/O)
brew install cmake pkg-config libusb

chmod +x build_macos.sh
./build_macos.sh
```

**Updating from an older version:** Copy the new source files over your existing folder while **keeping `build-macos/`** — `build_macos.sh` automatically reuses the cached `juceaide` binary.

**Optional environment overrides:**
```bash
NOCTURN_BUILD_UNIVERSAL=OFF ./build_macos.sh   # Native host-arch build (enables single-arch Homebrew libusb)
MACOSX_DEPLOYMENT_TARGET=15.0 ./build_macos.sh # Target macOS 15+ SDK
CLEAN_BUILD=1 ./build_macos.sh                 # Force full clean rebuild including juceaide
```

**Packaged release archives (`./dist-macos/`):**
- `NOCTURNsequencer-STANDALONE_mac.zip` (`.app`)
- `NOCTURNsequencer-VST3.zip` (`.vst3`)
- `NOCTURNsequencer-AU.zip` (`.component`)
- `NOVATION.sequencer.v1.9.0.0_installer.zip` (separated Apple Silicon + Intel installer)

**Installed outputs (auto-copied):**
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
.\build_windows.ps1
```
**Installed outputs:**
- **VST3:** `C:\Program Files\Common Files\VST3\NOCTURN.sequencer.vst3`
- **Standalone:** `build-win\NovationNocturnAutocrap_artefacts\Release\Standalone\NOCTURN.sequencer.exe`

---

### Linux (VST3 + Standalone)

```bash
sudo apt install build-essential cmake pkg-config \
  libasound2-dev libfreetype6-dev libx11-dev libxinerama-dev \
  libxrandr-dev libxcursor-dev libwebkit2gtk-4.1-dev libusb-1.0-0-dev

chmod +x build_linux.sh
./build_linux.sh
```
**Installed outputs:**
- **VST3:** `~/.vst3/NOCTURN.sequencer.vst3`
- **Standalone:** `build-linux/NovationNocturnAutocrap_artefacts/Release/Standalone/NOCTURN.sequencer`

---

### Using an Existing Local JUCE Checkout
```bash
cmake -S . -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
```

---

## IMPORTANT: Disable Novation Nocturn in Your DAW's MIDI Settings

Before loading **NOCTURN.sequencer** in **Ableton Live, Logic Pro, Cubase, FL Studio, Bitwig Studio, Maschine, Studio One, or Reaper**:

1. Open your DAW's **MIDI / Control Surfaces Preferences**.
2. **DISABLE both MIDI Input and MIDI Output** for **Novation Nocturn / autocrap** (do **not** enable Track, Sync, or Remote for it).
3. Load **NOCTURN.sequencer** on a stereo instrument track and click **Connect MIDI** inside the plugin header (or select your Nocturn port from the dropdown).

> **Why?** The plugin opens a direct bidirectional MIDI connection to the Nocturn hardware for real-time knob feedback, running-light step LEDs, and `SHIFT` overlays. If your DAW also enables the Nocturn in its MIDI settings, the DAW claims the connection and triggers a **controller / port conflict error**.

---

## Hardware MIDI Map & DAW Profiles

- **Default (`nocturn-midi.json`):** Ch 14 (`0xBD`, JSON `13`) · `K1–K8` `CC 64–71` · Touch `CC 95–102` · Pads `B1–B16` `CC 112–127` · Speed Dial `CC 74` (LED `80`) · Push `CC 81` · Crossfader `[72, 73]` (Touch `CC 83`)
- **Speed Dial Attributes (9):** `VOL` · **`PCH` (`-12..0..+12 st`, default `0 st`)** · `ATK` · `DEC` · `SUS` · `REL` · `FLT` · `REV` · `DLY`
- **`SHIFT` Overlay (Hold `CC 81`):** `B1–B4` Pages 1–4 · `B8` Follow Playhead · `B14–B16` Length `16 / 32 / 64` · Speed Dial `16 / 32 / 64`
- **`MASCHINE` (`nocturn-maschine.json`):** Ch 1 (`0xB0`) · Knobs `CC 14–21` · Touch `CC 22–29` · Pads `Note 36–51` (`C1–D#2`) · Speed Dial `CC 1` · Push `CC 64` · Crossfader `CC 7`
- **`BITWIG` (`nocturn-bitwig.json`):** Ch 1 Remote Knobs `CC 20–27` · Touch `CC 102–109` · Ch 10 Drum Machine Pads `Note 36–51` (`C1–D#2`) · Speed Dial `CC 74` · Push `CC 81` · Crossfader `CC 11`

See [`DOCUMENTATION.md`](./DOCUMENTATION.md) for full details and troubleshooting, and [`CHANGELOG.md`](./CHANGELOG.md) for version history.
