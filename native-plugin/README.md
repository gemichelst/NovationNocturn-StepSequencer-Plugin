# NOCTURN.sequencer — Native VST3 / AU / Standalone Plugin

**Version:** `v1.0.0`  
**Framework:** C++20 | JUCE 8.0.4 | CMake 3.22+  
**Formats:** `VST3` (macOS, Windows, Linux) | `Audio Unit (AU)` (macOS) | `Standalone`

A complete 1:1 native plugin port of **NOCTURN.sequencer**, turning the **Novation Nocturn** USB MIDI controller into a polymetric 16/32/64-step drum machine & sample sequencer featuring a **built-in zero-daemon macOS IOKit USB driver**, **raw relative encoders + `0.1×` fine-tune**, **Bank 1 & Bank 2 Speed Dial attributes (13 total)**, **hold-step velocity editing**, **Multi-Out audio buses (`Main` + `K1–K8` + `FX Return`)**, **Live MIDI Out**, **drag-and-drop SMF Format 0 MIDI & 2-pass WAV stem exports**, one-click **MASCHINE** & **BITWIG** DAW profiles, always-on host sync, interactive Help diagram, hover tooltips, live signal monitor, and LaunchDaemon generator.

- **Full Technical & User Manual:** [`DOCUMENTATION.md`](./DOCUMENTATION.md)
- **Version History:** [`CHANGELOG.md`](./CHANGELOG.md)

---

## Module Overview

| Module | Files | Description |
| --- | --- | --- |
| **Build Config** | `CMakeLists.txt`, `build_macos.sh`, `build_windows.ps1`, `build_linux.sh`, `installer/` | Fetches JUCE 8.0.4 via `FetchContent`, links macOS `-framework IOKit -framework CoreFoundation` for universal zero-daemon USB, builds `arm64;x86_64` AU + VST3 + Standalone, and packages `dist-macos/*.zip` + Intel/Apple Silicon installer. |
| **Hardware Drivers** | `Source/Drivers/NocturnProtocol.h`, `NocturnDriverBridge.{h,cpp}` | Built-in macOS **IOKit (`IOUSBLib.h`)** direct USB interrupt driver (`0x1235:0x000A`, native LED ring modes `MinMax`/`CenterZero`/`SingleDot`), `libusb-1.0` fallback, direct OS MIDI (`autocrap`/`Nocturn`), and OSC UDP (`127.0.0.1:9900/9901/9902`). |
| **Mapping Engine** | `Source/Drivers/NocturnMappingEngine.{h,cpp}`, `MacInstallerBuilder.{h,cpp}` | `nocturn-midi.json`, `nocturn-osc.json`, `nocturn-osc-raw.json`, one-click **MASCHINE** & **BITWIG** DAW profiles, `Range`/`Single` expansion, startup trace, `com.doerd.nocturnsequencer.plist` template, and native LaunchDaemon / macOS Installer ZIP builders. |
| **DSP Drum Engine** | `Source/DSP/DrumEngine.{h,cpp}` | 8 TR synth voices + custom `WAV`/`AIFF`/`MP3`/`OGG`/`FLAC` playback, 13 Bank 1/2 parameters (`VOL`, `PCH`, `ATK`, `DEC`, `SUS`, `REL`, `FLT`, `REV`, `DLY`, `PAN`, `RES`, `DRV` soft-clip/bitcrush, `STR` start offset), `processMultiOut()` routing (`Main`/`Aux`/`Both`), stereo convolution reverb, dotted-8th delay, bus compressor, and 2-pass offline loop renderer. |
| **Step Sequencer & Export** | `Source/Sequencer/SequencerTypes.h`, `PatternPresets.h`, `SequencerEngine.{h,cpp}`, `ExportGenerator.{h,cpp}` | Polymetric `16/32/64`-step lanes, smart bar tiling, LCM loop calculation, `Copy → Next`, swing, Bank 1/2 + `SHIFT` mode (`CC 81`), Follow Playhead, Saved Patterns with **Project / Track Title**, SMF Format 0 `.mid` builder, and 2-pass 16-bit stereo `.wav` renderer. |
| **Plugin Processor** | `Source/PluginProcessor.{h,cpp}` | JUCE 8 Multi-Out `BusesProperties` (`Main` + `K1–K8` + `FX Return`), 13-attr `APVTS`, auto-started IOKit USB, **raw relative decoding**, `SHIFT` `0.1×` fine-tune, double-tap `CC 81` bank toggle, hold-step velocity edit, Live MIDI Note Out (`Ch 1–8` or global `Ch 10`), and always-on DAW host sync. |
| **1:1 Native UI** | `Source/PluginEditor.{h,cpp}`, `Source/UI/*` | Top bar **`NOCTURN.sequencer v1.0.0`**, `DragAndDropContainer` for `DRAG MIDI` / `DRAG WAV`, About overlay, 5 tabs, Bank 1/2 selector, `CenterZero`/`MinMax`/`SingleDot` rotary encoders, lane MIDI Note & Output Bus controls, `RAW/ACC` & `Transport` selectors, clean ASCII rendering, and dark tooltips. |

---

## Build & Install Instructions

### macOS (AU + VST3 + Standalone — Apple Silicon & Intel Universal)

```bash
brew install cmake pkg-config
chmod +x build_macos.sh
./build_macos.sh
```
*(No `libusb` required on macOS — the built-in **IOKit** direct USB driver builds universally for both `arm64` and `x86_64`.)*

**Packaged release archives (`./dist-macos/`):**
- `NOCTURNsequencer-STANDALONE_mac.zip` (`.app`)
- `NOCTURNsequencer-VST3.zip` (`.vst3`)
- `NOCTURNsequencer-AU.zip` (`.component`)
- `NOVATION.sequencer.v1.0.0_installer.zip` (separated Apple Silicon + Intel installer)

**Installed outputs (auto-copied):**
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/NOCTURN.sequencer.vst3`
- **AU:** `~/Library/Audio/Plug-Ins/Components/NOCTURN.sequencer.component`
- **Standalone:** `build-macos/NovationNocturnAutocrap_artefacts/Release/Standalone/NOCTURN.sequencer.app`

Refresh Audio Unit cache if needed:
```bash
killall -9 AudioComponentRegistrar
```

### Windows (VST3 + Standalone)
```powershell
.\build_windows.ps1
```

### Linux (VST3 + Standalone)
```bash
sudo apt install build-essential cmake pkg-config \
  libasound2-dev libfreetype6-dev libx11-dev libxinerama-dev \
  libxrandr-dev libxcursor-dev libwebkit2gtk-4.1-dev libusb-1.0-0-dev

chmod +x build_linux.sh
./build_linux.sh
```

---

## Hardware Connection & DAW MIDI Setup

- **macOS Zero-Daemon USB (`IOKit`):** Connects directly to `VID 0x1235 / PID 0x000A` automatically — zero external daemon required.
- **Optional `autocrap` MIDI Bridge:** If using `autocrap MIDI` instead, **disable Novation Nocturn / autocrap** in your DAW's MIDI Input & Output preferences to prevent port contention.

See [`DOCUMENTATION.md`](./DOCUMENTATION.md) for full details and troubleshooting, and [`CHANGELOG.md`](./CHANGELOG.md) for version history.
