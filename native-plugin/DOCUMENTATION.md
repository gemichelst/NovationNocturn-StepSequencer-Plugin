# NOCTURN.sequencer — Full Technical & User Documentation

**Version:** `v1.9.0.1`  
**Targets:** Web Application (`React 18 + TypeScript + Vite`) · Native Plugin (`VST3` / `AU` / `Standalone`, C++20 + JUCE 8.0.4)  
**Hardware:** Novation Nocturn USB MIDI Controller (`VID 0x1235` / `PID 0x000A`, via `autocrap`)

---

## Table of Contents

1. [Architecture Overview](#1-architecture-overview)
2. [Directory Structure](#2-directory-structure)
3. [Getting Started & DAW Setup](#3-getting-started--daw-setup)
4. [Step Sequencer & Transport](#4-step-sequencer--transport)
5. [Speed Dial 9-Attribute Control & Sample Pitch](#5-speed-dial-9-attribute-control--sample-pitch)
6. [SHIFT Mode & Polymetric 16/32/64-Step Workflow](#6-shift-mode--polymetric-163264-step-workflow)
7. [Audio DSP Engine & Custom Samples](#7-audio-dsp-engine--custom-samples)
8. [Saved Pattern Bank & State Persistence](#8-saved-pattern-bank--state-persistence)
9. [Hardware MIDI Map & LED Feedback Engine](#9-hardware-midi-map--led-feedback-engine)
10. [Config Editor & DAW Profiles (MASCHINE / BITWIG)](#10-config-editor--daw-profiles-maschine--bitwig)
11. [Virtual Controller & Live Signal Monitor](#11-virtual-controller--live-signal-monitor)
12. [macOS LaunchDaemon & `autocrap` Integration](#12-macos-launchdaemon--autocrap-integration)
13. [Interactive Help & Hover Tooltips](#13-interactive-help--hover-tooltips)
14. [Building from Source & Troubleshooting](#14-building-from-source--troubleshooting)
15. [Versioning Policy](#15-versioning-policy)

---

## 1. Architecture Overview

NOCTURN.sequencer exists in two synchronized implementations sharing identical visual design, MIDI protocol constants, DSP topology, and JSON configuration formats:

- **Web App (`/src/`)**: React 18 + TypeScript + Tailwind CSS running on Vite. Uses **WebMIDI** for direct hardware control, **Web Audio API** for sample-accurate drum synthesis (`25 ms` lookahead scheduler), and `localStorage` for saved patterns and LED chase settings. Includes a zero-dependency client-side ZIP exporter (`src/utils/zipBuilder.ts`) that packages the entire `/native-plugin/` tree.
- **Native Plugin (`/native-plugin/`)**: C++20 / JUCE 8.0.4 audio instrument plugin exporting **VST3**, **Audio Unit (AU)** (macOS), and **Standalone**. Uses lock-free `juce::AbstractFifo` queues between the audio thread and message/UI thread, `juce::AudioProcessorValueTreeState` for DAW parameter automation, and sample-accurate host PPQ transport sync.

### Plugin Identifiers (Backwards Compatible)
| Property | Value |
| --- | --- |
| Product Name | `NOCTURN.sequencer` |
| Version | `1.9.0.1` |
| Company / Author | `NOCTURN.sequencer` |
| Bundle ID | `com.doerd.novationnocturn.plugin` |
| Manufacturer Code | `NvNa` |
| Plugin Code | `Nctn` |
| AU Type | `kAudioUnitType_MusicDevice` (Instrument) |
| VST3 Categories | `Instrument`, `Drum`, `Synth` |
| Internal CMake Target | `NovationNocturnAutocrap` (preserved for cached `build-macos/` compatibility) |

---

## 2. Directory Structure

```text
/
├── README.md                       # Quick start, build/install, MIDI map overview
├── DOCUMENTATION.md                # Full technical & user manual (this file)
├── CHANGELOG.md                    # Complete version history (1.0.0.0 → 1.9.0.1)
├── screenshots/                    # 7 UI screenshots displayed as 3x3 grid in README.md
├── package.json                    # Web app manifest (semver 1.9.0)
├── index.html                      # HTML entry (title: NOCTURN.sequencer)
├── src/
│   ├── App.tsx                     # Top bar, About modal, 5 tabs, WebMIDI bridge, state (v1.9.0.1)
│   ├── audio/drumEngine.ts         # Web Audio TR synth, Sample Pitch & FX bus
│   ├── components/                 # StepSequencer, NocturnHardware, ConfigEditor, LaunchDaemon, HelpTab, AboutModal, SignalMonitor, RotaryEncoder
│   ├── data/                       # presets.ts (incl. MACOS_DOWNLOAD_URLS), sequencerPresets.ts
│   ├── types/                      # autocrap.ts, sequencer.ts
│   └── utils/                      # mappingEngine.ts, macInstaller.ts, zipBuilder.ts (Unix perms)
└── native-plugin/
    ├── CMakeLists.txt              # JUCE 8.0.4 FetchContent, libusb check, plugin config
    ├── build_macos.sh              # Universal macOS build + ditto archive packaging (dist-macos/)
    ├── build_windows.ps1           # Windows VS 2022 build script
    ├── build_linux.sh              # Linux build script
    ├── installer/                  # Apple Silicon + Intel macOS installer, wrapper, configs, plist template
    ├── README.md                   # Plugin build/install README (bundled in ZIP)
    ├── DOCUMENTATION.md            # Synced manual (bundled in ZIP)
    ├── CHANGELOG.md                # Synced changelog (bundled in ZIP)
    └── Source/
        ├── PluginProcessor.{h,cpp} # APVTS, host sync, FIFOs, MIDI routing, state JSON
        ├── PluginEditor.{h,cpp}    # Top bar (NOCTURN.sequencer v1.9.0.1), About overlay, 5 tabs, footer
        ├── Drivers/                # NocturnProtocol.h, NocturnMappingEngine, NocturnDriverBridge, MacInstallerBuilder
        ├── Sequencer/              # SequencerTypes.h, PatternPresets.h, SequencerEngine
        ├── DSP/                    # DrumEngine (8 TR voices, custom samples, pitch, FX)
        └── UI/                     # Theme, LookAndFeel, RotaryEncoder, StepSequencer, Hardware, Monitor, Config, Daemon, Help, AboutModal
```

---

## 3. Getting Started & DAW Setup

### Critical Requirement: Disable Nocturn in Your DAW's MIDI Settings

When using **NOCTURN.sequencer** inside a DAW (**Ableton Live, Logic Pro, Cubase, FL Studio, Bitwig Studio, Maschine, Studio One, or Reaper**):

1. Open your DAW's **MIDI / Control Surfaces Preferences**.
2. **Disable both MIDI Input and MIDI Output** for **Novation Nocturn** and **autocrap** (uncheck Track, Sync, Remote, and Control Surface assignments).
3. Insert **NOCTURN.sequencer** as a stereo **Instrument** plugin.
4. Click **Connect MIDI** in the top right of the plugin header (or pick the Nocturn port from the dropdown).

If the DAW also opens the Nocturn MIDI port, macOS/Windows will lock or contend on the bidirectional connection, causing a **controller / port conflict error** or broken LED updates.

---

## 4. Step Sequencer & Transport

### VST3 / AU Host Sync (Always Enabled)
In VST3 and AU plugin builds, DAW host sync is **always active**:
- **Tempo (BPM)**: Automatically mirrors your host DAW tempo — including fractional BPMs and live tempo automation curves. The manual BPM slider is replaced with a live amber **`BPM · HOST`** readout.
- **Play / Stop**: Controlled directly by your host DAW transport. Pressing Spacebar inside the plugin reminds you that transport is host-owned.
- **Position Lock (PPQ)**: On every audio buffer, the sequencer computes exact swung 16th-note beat boundaries from the host's PPQ position. Looping, seeking, and jumping to any bar in the timeline instantly realigns all 8 polymetric lanes cleanly without drift.
- **Stop-Edge LED Cleanup**: Stopping the host DAW automatically clears running-light overrides and restores clean Nocturn step LEDs.

### Standalone Mode
In the Standalone app (and web app), internal BPM (`60–200 BPM`) and Play/Stop (`Spacebar` or quick-tap `CC 81`) are available directly.

### Crossfader Targets
The physical crossfader (`[72, 73]` 8-bit sequence in default mode, `CC 7` in MASCHINE, `CC 11` in BITWIG) can be assigned to:
- **Swing (`0–65%`)** — applies classic offbeat 16th delay.
- **Master Volume (`0–120%`)** — smoothed output gain.
- **FX Mix / Return (`0–120%`)** — master send return for stereo reverb and dotted-8th delay.

### Velocity Lane
Each step stores an independent velocity (`12–127`, default `96`, accented downbeats `114` in starter presets). Click or drag vertically inside the Velocity Lane bars below the 16 pads.

### 8-Lane Overview Matrix
- **Page View (`1–16`)**: Displays the active 16-step page across all 8 lanes (`K1`–`K8`).
- **Full View (`16 / 32 / 64`)**: Displays every step across the longest active lane with live playhead glow. Click any lane label to select & audition it, or click any cell to toggle that step.

---

## 5. Speed Dial 9-Attribute Control & Sample Pitch

Turning the large center **Speed Dial (`CC 74`, LED ring `CC 80`)** selects which parameter the 8 encoders (`K1`–`K8`) edit across all 8 sample lanes. **Sample Pitch (`PCH`)** sits directly before **Attack (`ATK`)**:

| Index | Code | Label | Range | Default | Description |
| --- | --- | --- | --- | --- | --- |
| `1` | `VOL` | Volume | `0% – 100%` | per-track (`76–112`) | Sample output level before master bus |
| `2` | `PCH` | Sample Pitch | `-12 st .. 0 st .. +12 st` | `64` (`0 st`) | Transposes sample pitch up/down by up to one octave |
| `3` | `ATK` | ADSR Attack | `1 ms – 500 ms` | `0` (`1 ms`) | Envelope rise time from trigger to peak |
| `4` | `DEC` | ADSR Decay | `15 ms – 1500 ms` | per-track | Time from peak down to sustain level |
| `5` | `SUS` | ADSR Sustain | `0% – 100%` | per-track | Held envelope level after decay |
| `6` | `REL` | ADSR Release | `15 ms – 2000 ms` | per-track | Tail fade-out after envelope hold |
| `7` | `FLT` | Filter Cutoff | `80 Hz – 18.0 kHz` | per-track | Per-voice low-pass filter cutoff (`Q=2.0` below MIDI 110) |
| `8` | `REV` | FX Reverb | `0% – 100%` | per-track | Send amount to stereo convolution reverb |
| `9` | `DLY` | FX Delay | `0% – 100%` | per-track | Send amount to tempo-synced dotted-8th delay |

### Pitch Mapping Formula
```text
semitones = (midi <= 64) ? (midi - 64) * 12 / 64 : (midi - 64) * 12 / 63
pitchRatio = 2 ^ (semitones / 12)
```
- `MIDI 0` → `-12 st` (`0.5×` speed / frequency)
- `MIDI 64` → `0 st` (`1.0×` unity pitch, default)
- `MIDI 127` → `+12 st` (`2.0×` speed / frequency)

For **custom loaded samples**, playback cursor step is multiplied by `pitchRatio` and voice duration scales by `1 / max(0.25, pitchRatio)` so pitched-down samples ring out completely without early truncation. For **built-in synth drums**, all oscillator, FM modulator, and tuned high-pass/band-pass filter frequencies scale by `pitchRatio` (safely clamped below `0.45 × sampleRate`).

Speed Dial LED ring position maps linearly: `round((attrIdx / 8.0) * 127.0)`.

---

## 6. SHIFT Mode & Polymetric 16/32/64-Step Workflow

Each of the 8 sample lanes (`K1`–`K8`) holds a full 64-step buffer and runs at its own independent length (`16`, `32`, or `64` steps), enabling polymetric patterns (e.g., 16-step kick + 32-step snare + 64-step percussion).

- **Smart Expansion**: Increasing a lane from `16 → 32` or `32 → 64` automatically tiles existing steps and velocities into empty upper bars. Existing upper-page notes are never overwritten.
- **Apply to All**: Resizes all 8 lanes to the same length (`16`, `32`, or `64`) in one click.
- **Copy → Next**: Duplicates the active 16-step page onto the next page (wraps around).
- **Follow Playhead**: Automatically flips both the UI and physical Nocturn LEDs to follow the playing page across steps `1–64`.

### Hardware `SHIFT` Overlay (Hold `CC 81` or click `SHIFT`)
While holding the Speed Dial push button (`CC 81`):
- **Rotate Speed Dial (`CC 74`)**: Sweeps active lane length between `16`, `32`, and `64` steps (LED ring `CC 80` shows `0 / 64 / 127`).
- **`B1`–`B4` (`CC 112–115`)**: Jump directly to Page 1 (`1–16`), Page 2 (`17–32`), Page 3 (`33–48`), or Page 4 (`49–64`).
- **`B8` (`CC 119`)**: Toggle **Follow Playhead** on/off.
- **`B14` / `B15` / `B16` (`CC 125–127`)**: Set active lane length directly to `16` / `32` / `64` steps.
- **Quick Tap `CC 81` (`< 260 ms`)**: Play / Stop in Standalone mode.

---

## 7. Audio DSP Engine & Custom Samples

Signal path inside `DrumEngine` (native C++) and `drumEngine.ts` (Web Audio):

1. **8 Built-In TR Drum Synth Voices** (32-voice polyphony with oldest-voice stealing in native plugin):
   - `K1` **Kick** — Sine sub sweep (`160 → 42 Hz`) + triangle beater click (`420 → 90 Hz`)
   - `K2` **Snare** — High-passed white noise (`950 Hz`) + triangle body sweep (`210 → 125 Hz`)
   - `K3` **Closed Hat** — High-passed (`7200 Hz`) + band-passed (`9800 Hz`) noise
   - `K4` **Open Hat** — High-passed (`5600 Hz`) + band-passed (`9800 Hz`) noise
   - `K5` **Clap** — 4-burst envelope into band-passed noise (`1350 Hz`)
   - `K6` **Low Tom** — Sine pitch sweep (`150 → 76 Hz`)
   - `K7` **Rimshot** — Square pulse (`480 Hz`) into narrow band-pass (`1600 Hz`, `Q=2.6`)
   - `K8` **FM Perc** — Carrier (`340 → 220 Hz`) modulated by `610 Hz` sine
2. **Custom Sample Playback**: Click **`WAV`** on any lane card to load `WAV`, `AIFF`, `MP3`, `OGG`, or `FLAC` (up to 30 s per slot in native plugin). Click the revert icon to switch back to the built-in synth voice.
3. **Per-Voice Processing**: Biquad low-pass filter (`80 Hz – 18 kHz`) + ADSR amplitude envelope scaled by step velocity.
4. **Stereo FX Send Buses**:
   - **Reverb**: Procedural stereo convolution impulse response (`1.7 s`, decay exponent `2.4`).
   - **Delay**: Tempo-synced dotted-8th stereo ping-pong feedback delay (`0.38` feedback, `3200 Hz` feedback low-pass).
5. **Master Bus Compressor**: `-10 dB` threshold, `4:1` ratio, `4 ms` attack, `140 ms` release, followed by smoothed master gain.

---

## 8. Saved Pattern Bank & State Persistence

- **Saving**: Enter a **Pattern Name** and an optional **Project / Track Title** (e.g., `"Midnight Dub"`), then click **Save Pattern**. Saved chips show `Pattern Name · Project Title  BPM`.
- **Storage**:
  - **Native Plugin**: Saved inside your DAW project state (`getStateInformation` / `setStateInformation`), including active tracks, saved patterns, DAW profile, JSON config, and LED chase preferences.
  - **Web App**: Saved in browser `localStorage` (`nocturn_saved_patterns_v1`).
- **JSON Export / Import**: Export your pattern bank as JSON and import it elsewhere.
- **Backward Compatibility**: Older saved patterns missing `projectTitle` default to `""`, missing `pitch` defaults to `64` (`0 st`), and 16-step patterns automatically expand to 64 steps using smart bar tiling.

---

## 9. Hardware MIDI Map & LED Feedback Engine

### Default `autocrap` Protocol (`nocturn-midi.json`)
- **MIDI Channel:** Ch 14 (`0xBD`, represented as 0-indexed `"channel": 13` in Rust `autocrap` JSON).
- **Clear-All → Light-Active Sync**: Prevents ghost LEDs when switching lanes or pages.
- **USB Pace (`0–8 ms`)**: Optional pacing between outgoing LED CC messages so older USB controllers never drop packets.
- **LED ON Value (`127` or `1`)**: Some Nocturn firmware/bridge setups respond better to `127`, others to `1`.
- **Running Light Modes**:
  - `Smooth Trail (Comet)` *(default)*: Overlapping trail with overlap-safe per-button restore timers.
  - `Running Light (Pulse On)`: Flashes active playhead button ON.
  - `TR Invert`: Inverts LED state on the active playhead step.
  - `Empty Steps Only`: Only pulses steps that are currently OFF.
  - `Off`: Static pattern LEDs only.
- **Beat Ring Pulse (`CC 80`)**: Optional quarter-note pulse on the Speed Dial LED ring with downbeat accent, restoring the active attribute LED immediately afterwards.
- **Test LED Sweep**: Runs an `80 ms`/step sequential sweep across `B1`–`B16` to verify bidirectional MIDI communication.

---

## 10. Config Editor & DAW Profiles (`MASCHINE` / `BITWIG`)

Open the **Config** tab to switch DAW profiles, edit raw JSON mappings, inspect expanded controls, view the simulated `autocrap` startup trace, revert changes, or download the active `.json` file.

> **Channel Convention**: Rust `autocrap` JSON stores `"channel"` as **0-indexed** (`0` = Ch 1 / `0xB0`, `9` = Ch 10 / `0xB9`, `13` = Ch 14 / `0xBD`). The Expanded Mappings table and Live Signal Monitor display **1-indexed** channels (`Ch 1`, `Ch 10`, `Ch 14`).

### `MASCHINE` Profile (`nocturn-maschine.json`)
Clicking **`MASCHINE`** configures MIDI for Native Instruments Maschine MIDI Mode & Macro Learn:
- Virtual port: `autocrap-maschine`
- Channel: **Ch 1** (JSON `0`, status `0xB0`), `autoDetectChannel` disabled to lock cleanly to Ch 1
- Knobs `K1`–`K8`: `CC 14–21` (LED ring out `ctrl_out_num`: `64–71`)
- Knob Touch: `CC 22–29`
- Pads `B1`–`B16`: **Notes `36–51` (`C1–D#2`)** (Momentary)
- Speed Dial: `CC 1` (LED ring `80`), Push Button: `CC 64`
- Crossfader: `CC 7` (Touch `CC 83`)

### `BITWIG` Profile (`nocturn-bitwig.json`)
Clicking **`BITWIG`** configures MIDI for Bitwig Studio Remote Controls & Drum Machine:
- Virtual port: `autocrap-bitwig`
- Knobs `K1`–`K8`: **Ch 1** (JSON `0`, `0xB0`), `CC 20–27` (LED ring out `ctrl_out_num`: `64–71`)
- Knob Touch: **Ch 1**, `CC 102–109`
- Pads `B1`–`B16`: **Ch 10** (JSON `9`, `0xB9`), **Notes `36–51` (`C1–D#2`)** (Momentary)
- Speed Dial: **Ch 1**, `CC 74` (LED ring `80`), Push Button: `CC 81`
- Crossfader: **Ch 1**, `CC 11` (Expression, Touch `CC 83`)

Clicking any of the 3 default preset cards (`MIDI (Virtual)`, `OSC (Accumulate)`, `OSC (Raw)`) switches back to the standard `autocrap` presets (`nocturn-midi.json`, `nocturn-osc.json`, `nocturn-osc-raw.json`).

In **Config → JSON Config**, edits are parsed live; syntax errors appear in a rose alert banner without crashing or overwriting the last valid runtime mapping.

---

## 11. Virtual Controller & Live Signal Monitor

- **Controller Tab**: Full interactive hardware mock matching the physical Novation Nocturn (`K1`–`K8`, touch toggles, `B1`–`B16`, Speed Dial, Push `CC 81`, Crossfader). Includes **Reset Surface** and **Simulate Feedback**.
- **Live Signal Monitor**: Displayed below the Sequencer and Controller views, throttled to ~10 Hz to stay lightweight during playback. Logs inbound (`IN`) and outbound (`OUT`) events with timestamp, control name, raw USB packet / endpoint (`EP 0x81` / `EP 0x02`), MIDI hex bytes (`[0xBD 0x40 0x70]`), and OSC destination (`127.0.0.1:9901`).

---

## 12. macOS LaunchDaemon, Packaging & Installer

The **Daemon** tab displays **locked (read-only)** default macOS paths matching the installer layout:

| Field | Locked Default |
| --- | --- |
| Default Path | `~/NOCTURN.sequencer` |
| Default VST3 Path | `~/Library/Audio/Plug-Ins/VST3` |
| Default AU Path | `~/Library/Audio/Plug-Ins/Components` |
| Standalone Path | `/Applications` |
| LaunchDaemon Label | `com.doerd.nocturnsequencer` |
| Wrapper Script Path (`Program`) | `~/NOCTURN.sequencer/bin/NOCTURN.sequencer` |
| Autocrap Config Path | `~/NOCTURN.sequencer/config/nocturn-midi.json` |
| `StandardOutPath` | `~/NOCTURN.sequencer/NOCTURN.sequencer.log` |
| `StandardErrorPath` | `~/NOCTURN.sequencer/NOCTURN.sequencer-error.log` |

- **Unified LaunchDaemon Bundle (`NOCTURNsequencer-LaunchDaemon_v1.9.0.1.zip`)**: Replaces the old separate `.plist` and script downloads with one ZIP archive containing the exact folder structure (`NOCTURN.sequencer/bin/NOCTURN.sequencer`, `config/nocturn-*.json`, log files, `LaunchDaemons/com.doerd.nocturnsequencer.plist`, and `README-DAEMON.txt`), preserving Unix `+x` executable permissions when built in the browser. Available in both the web app and native plugins via `MacInstallerBuilder`.
- **macOS Installer Archive (`NOVATION.sequencer.v1.9.0.1_installer.zip`)**: Ships separate launchers for **Apple Silicon** (`install_macos_apple_silicon.command`) and **Intel** (`install_macos_intel.command`) backed by `scripts/install_core.sh`. It lets users override VST3/AU paths, installs the wrapper/configs/logs, resolves `__HOME__` and `__USER__` placeholders into absolute paths (because `launchd` does not expand `~`), downloads and extracts the 3 built archives from `https://tools.doerd.de/NOCTURNsequencer/`, clears `com.apple.quarantine`, refreshes `AudioComponentRegistrar`, checks for `autocrap`, and offers to load the LaunchAgent. Downloadable from both the web app and native plugins via `MacInstallerBuilder`.
- **Release Packaging (`./dist-macos/`)**: Running `native-plugin/build_macos.sh` builds Universal AU + VST3 + Standalone bundles and packages them via `ditto -c -k --sequesterRsrc --keepParent` into `NOCTURNsequencer-STANDALONE_mac.zip`, `NOCTURNsequencer-VST3.zip`, `NOCTURNsequencer-AU.zip`, and `NOVATION.sequencer.v1.9.0.1_installer.zip`, printing SHA-256 checksums.
- **Wrapper Script Safety**: Sets `ThrottleInterval = 10` in the plist, searches standard macOS paths (`$binDir/autocrap/`, `/opt/homebrew/bin`, `/usr/local/bin`, `PATH`), logs descriptive errors instead of crash-looping if `autocrap` is missing, and rotates `NOCTURN.sequencer-20*.log` when `>= 10` log files exist.

---

## 13. Interactive Help & Hover Tooltips

The native plugin includes:
- A dedicated **Help** tab featuring:
  - Prominent DAW MIDI conflict warning banner
  - Interactive vector outline diagram of the **Novation Nocturn** (hover or click `K1`–`K8`, `B1`–`B16`, Speed Dial, Push `CC 81`, or Crossfader)
  - Live inspector panel showing MIDI channel/CC, Normal use, `SHIFT` use, and tips
  - Quick-reference cards for **9 Speed Dial Attributes**, **`SHIFT` Overlay**, and **DAW & Hardware Setup**
- A dark zinc/amber **`TooltipWindow`** (`300 ms` delay) providing live hover descriptions across buttons, knobs, sliders, step pads, velocity bars, the LED mirror strip, and overview matrix cells.

---

## 14. Building from Source & Troubleshooting

See [`README.md`](./README.md) for step-by-step **macOS**, **Windows**, and **Linux** build commands.

### Common Build Issues
| Issue | Cause | Fix |
| --- | --- | --- |
| `juceaide` fails on macOS with `___cxa_init_primary_exception` or `std::exception_ptr` | Shell `LDFLAGS`/`CPPFLAGS`/`CPATH` pointing at Homebrew GCC/LLVM headers | Run `./build_macos.sh` (it unsets polluted env vars and pins AppleClang via `xcrun`). If needed, run `MACOSX_DEPLOYMENT_TARGET=15.0 ./build_macos.sh`. |
| `libusb-1.0 only has [arm64], missing [x86_64]` | Single-arch Homebrew `libusb` during universal build | Safe to ignore — CMake builds cleanly with MIDI/OSC/Host drivers. Set `NOCTURN_BUILD_UNIVERSAL=OFF` for a host-arch build with direct USB. |
| Logic Pro doesn't show the new AU | Cached Audio Unit registry | Run `killall -9 AudioComponentRegistrar` and rescan in Plug-in Manager. |
| Slow rebuilds after updating source files | Deleting `build-macos/` forces re-downloading JUCE and rebuilding `juceaide` | Keep `build-macos/` when updating source files; only use `CLEAN_BUILD=1` if you change compilers or SDKs. |
| Controller / MIDI port error in DAW | DAW also opened Nocturn MIDI I/O | Disable **Novation Nocturn / autocrap** in DAW MIDI Input & Output settings. |

---

## 15. Versioning Policy

NOCTURN.sequencer uses `MAJOR.MINOR.PATCH.BUILD` (currently **`1.9.0.1`**):
- **`MAJOR`**: Breaking protocol, state schema, or architecture changes.
- **`MINOR`**: Feature releases (macOS Installer & release archives, Sample Pitch, DAW profiles, polymetric 64-step mode, native plugin).
- **`PATCH`**: Bug fixes, DSP/clock accuracy improvements, build/platform fixes.
- **`BUILD`**: Hotfixes, packaging updates, or documentation revisions.

Always keep these files in sync on each release:
1. `src/App.tsx` (`APP_VERSION`)
2. `package.json` (`version`, 3-part semver)
3. `native-plugin/CMakeLists.txt` (`project(... VERSION ...)` and `NOCTURN_APP_VERSION`)
4. `src/utils/zipBuilder.ts` (ZIP download filenames)
5. `native-plugin/build_macos.sh`, `build_windows.ps1`, `build_linux.sh` (`APP_VERSION` / banner text)
6. `README.md`, `DOCUMENTATION.md`, `CHANGELOG.md` (and their mirrors in `native-plugin/`)
