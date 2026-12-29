# Novation Nocturn Autocrap — Native VST3 / AU / Standalone Plugin

**Version:** `1.5.0`  
**Framework:** C++20 · JUCE 8.0.4 · CMake 3.22+  
**Formats:** `VST3` (macOS, Windows, Linux) · `Audio Unit (AU)` (macOS) · `Standalone`

A complete 1:1 native port of the **Novation Nocturn Autocrap** web application, including the hardware driver bridge, JSON mapping engine, LaunchDaemon generator, 8-track TR drum DSP engine, sample loader, polymetric 16/32/64-step sequencer, and pixel-faithful dark zinc/amber UI.

---

## What's Included

| Module | Files | Description |
| --- | --- | --- |
| **Build Config** | `CMakeLists.txt`, `build_macos.sh`, `build_windows.ps1`, `build_linux.sh` | Fetches JUCE 8 automatically via CMake FetchContent, detects optional `libusb-1.0`, builds Universal macOS (`arm64;x86_64`) AU + VST3 + Standalone. |
| **Hardware Drivers** | `Source/Drivers/NocturnProtocol.h`, `NocturnDriverBridge.{h,cpp}` | Host DAW MIDI I/O, direct OS MIDI (`autocrap`/`Nocturn` port auto-detection, Ch 14 / `0xBD`, paced clear-all → light-active LED queue), OSC UDP (`127.0.0.1:9900/9901/9902`), and optional direct `libusb-1.0` USB Interrupt driver (`0x1235:0x000A`, EP `0x81` / `0x02`). |
| **Mapping Engine** | `Source/Drivers/NocturnMappingEngine.{h,cpp}` | Full port of `presets.ts` & `mappingEngine.ts`: `nocturn-midi.json`, `nocturn-osc.json`, `nocturn-osc-raw.json`, `Range`/`Single` expansion, startup trace, `com.doerd.novationnocturn.plist`, and `novationNocturn` bash wrapper (10-file log rotation). |
| **DSP Drum Engine** | `Source/DSP/DrumEngine.{h,cpp}` | Sample-accurate port of `drumEngine.ts`: 8 TR synth voices (`kick`, `snare`, `closedHat`, `openHat`, `clap`, `lowTom`, `rim`, `fmPerc`), custom WAV/AIFF/MP3/OGG/FLAC playback, per-voice lowpass (80Hz–18kHz) + ADSR, stereo convolution reverb (`1.7s`, decay `2.4`), dotted-8th feedback delay (`3200Hz` LP), bus compressor (`-10dB`, `4:1`). |
| **Step Sequencer** | `Source/Sequencer/SequencerTypes.h`, `PatternPresets.h`, `SequencerEngine.{h,cpp}` | Polymetric `16/32/64`-step lanes, smart bar tiling, `Copy → Next`, swing, Speed Dial `SHIFT` mode (`CC 81`), Follow Playhead, 5 starter presets, Saved Pattern Bank (with Pattern Name + Project/Track Title) JSON export/import, and DAW state save/restore. |
| **Plugin Processor** | `Source/PluginProcessor.{h,cpp}` | `AudioProcessorValueTreeState`, **always-on** DAW host sync (live tempo, PPQ-locked playhead, start/stop, loop/seek re-sync), lock-free FIFOs, overlap-safe LED restore timers, and `CC 80` beat ring pulse. |
| **1:1 Native UI** | `Source/PluginEditor.{h,cpp}`, `Source/UI/*` | Identical zinc-950/900/800 + amber-400/cyan-400/emerald-400/rose-500 theme, 11-LED collar rotary encoders, 16-LED hardware mirror strip, BPM-synced pulse/glow step pads, velocity lane, 8-lane matrix, Live Signal Monitor, Virtual Controller, Config Editor, LaunchDaemon Generator, interactive **Help** hardware outline diagram, and hover tooltips on all controls. |

---

## Build Instructions

### macOS (AU + VST3 + Standalone — Apple Silicon & Intel Universal)
```bash
# Optional: enable direct USB Interrupt driver (VID 0x1235 / PID 0x000A)
brew install cmake pkg-config libusb

chmod +x build_macos.sh
./build_macos.sh
```
Built plugins are automatically copied to:
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/Novation Nocturn Autocrap.vst3`
- **AU:** `~/Library/Audio/Plug-Ins/Components/Novation Nocturn Autocrap.component`

If Logic Pro doesn't list the AU immediately:
```bash
killall -9 AudioComponentRegistrar
```

If `juceaide` fails to link on AppleClang 17 with `___cxa_init_primary_exception` or `std::exception_ptr::__from_native_exception_pointer`:
- `build_macos.sh` automatically clears stale `LDFLAGS`/`CPPFLAGS`/`CPATH`/`LIBRARY_PATH` environment variables and pins AppleClang + the matching SDK via `xcrun`.
- If the error persists, verify your active Xcode path (`sudo xcode-select -s /Applications/Xcode.app/Contents/Developer`) or build targeting macOS 15+:
```bash
MACOSX_DEPLOYMENT_TARGET=15.0 ./build_macos.sh
```

### Windows (VST3 + Standalone)
Install Visual Studio 2022 (Desktop development with C++) and CMake 3.22+, then run:
```powershell
.\build_windows.ps1
```

### Linux (VST3 + Standalone)
```bash
sudo apt install build-essential cmake pkg-config libasound2-dev libfreetype6-dev libx11-dev libxinerama-dev libxrandr-dev libxcursor-dev libwebkit2gtk-4.1-dev libusb-1.0-0-dev
chmod +x build_linux.sh
./build_linux.sh
```

### Using an existing local JUCE checkout
```bash
cmake -S . -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
```

---

## IMPORTANT: Disable Novation Nocturn in Your DAW's MIDI Settings

Before loading this plugin in **Ableton Live, Logic Pro, Cubase, FL Studio, Bitwig, Studio One, or Reaper**:

1. Open your DAW's **MIDI / Control Surfaces Preferences**.
2. **DISABLE both MIDI Input and MIDI Output** for **Novation Nocturn / autocrap** (do **not** enable Track, Sync, or Remote for it).
3. Load **Novation Nocturn Autocrap** on a stereo instrument track and select the Nocturn port inside the plugin header (or click **Connect MIDI**).

> **Why?** The plugin opens a direct bidirectional MIDI connection to the Nocturn hardware for real-time knob feedback, running-light step LEDs, and `SHIFT` overlays. If your DAW also enables the Nocturn in its MIDI settings, the DAW claims the MIDI connection and causes a **controller / port conflict error**.

**Host Tempo & Transport:** In VST3/AU mode, DAW sync is **always enabled**—BPM (including live tempo changes and fractional tempos), Start/Stop, loops, and seeks automatically follow your host playhead. In **Standalone** mode, internal tempo and Play/Stop are available directly.

---

## Hardware MIDI Map (`nocturn-midi.json`)
- **Channel:** Ch 14 (`0xBD`, matching Rust `autocrap` 0-indexed `"channel": 13`)
- **`K1`–`K8` Encoders:** `CC 64–71` (LED ring out: `CC 64–71`)
- **`K1`–`K8` Touch:** `CC 95–102`
- **Steps `B1`–`B16`:** `CC 112–127` (LED out: `CC 112–127`)
- **Speed Dial:** `CC 74` (LED ring out: `CC 80`)
- **Speed Dial Push:** `CC 81` (Tap `<260ms`: Play/Stop · Hold: `SHIFT`)
- **`SHIFT` Overlay:** `B1–B4` Pages 1–4 · `B8` Follow Playhead · `B14–B16` Length `16 / 32 / 64` · Speed Dial `16 / 32 / 64`
- **Crossfader:** 8-bit sequence `[72, 73]` (Touch: `CC 83`)
