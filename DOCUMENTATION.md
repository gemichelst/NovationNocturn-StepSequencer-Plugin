# NOCTURN.sequencer — Full Technical & User Documentation

**Version:** `v1.0.0`  
**Targets:** Web Application (`React 18 + TypeScript + Vite`) | Native Plugin (`VST3` / `AU` / `Standalone`, C++20 + JUCE 8.0.4)  
**Hardware:** Novation Nocturn USB MIDI Controller (`VID 0x1235` / `PID 0x000A`, built-in macOS IOKit USB / optional `libusb-1.0` & `autocrap`)

---

## Table of Contents

1. [Architecture Overview](#1-architecture-overview)
2. [Directory Structure](#2-directory-structure)
3. [Hardware Connection & DAW Setup](#3-hardware-connection--daw-setup)
4. [Step Sequencer, Transport & Multi-Out Routing](#4-step-sequencer-transport--multi-out-routing)
5. [Speed Dial Bank 1 & Bank 2 Attributes (13 Controls)](#5-speed-dial-bank-1--bank-2-attributes-13-controls)
6. [Raw Relative Mode, Fine-Tune, Hold-Step Velocity & LED Rings](#6-raw-relative-mode-fine-tune-hold-step-velocity--led-rings)
7. [SHIFT Mode & Polymetric 16/32/64-Step Workflow](#7-shift-mode--polymetric-163264-step-workflow)
8. [Audio DSP Engine & Custom Samples](#8-audio-dsp-engine--custom-samples)
9. [Live MIDI Out, Drag-and-Drop MIDI & 2-Pass WAV Export](#9-live-midi-out-drag-and-drop-midi--2-pass-wav-export)
10. [Saved Pattern Bank & State Persistence](#10-saved-pattern-bank--state-persistence)
11. [Config Editor & DAW Profiles (MASCHINE / BITWIG)](#11-config-editor--daw-profiles-maschine--bitwig)
12. [Built-In macOS IOKit USB Driver & LaunchDaemon Tooling](#12-built-in-macos-iokit-usb-driver--launchdaemon-tooling)
13. [Interactive Help & Hover Tooltips](#13-interactive-help--hover-tooltips)
14. [Building from Source & Troubleshooting](#14-building-from-source--troubleshooting)
15. [Versioning Policy](#15-versioning-policy)

---

## 1. Architecture Overview

NOCTURN.sequencer ships as two synchronized implementations sharing identical visual design, MIDI protocol constants, DSP topology, and JSON configuration formats:

- **Web App (`/src/`)**: React 18 + TypeScript + Tailwind CSS on Vite. Uses **WebMIDI** for direct hardware control & Live MIDI Note Out, **Web Audio API** for sample-accurate drum synthesis (`25 ms` lookahead scheduler) and 2-pass `OfflineAudioContext` WAV stem rendering, zero-dep SMF Format 0 `.mid` export, and `localStorage` persistence.
- **Native Plugin (`/native-plugin/`)**: C++20 / JUCE 8.0.4 audio instrument exporting **VST3**, **Audio Unit (AU)** (macOS), and **Standalone**. Features a built-in zero-daemon **macOS IOKit (`IOUSBLib.h`)** USB interrupt driver, JUCE 8 **Multi-Out** `BusesProperties` (`Main` + `K1–K8` + `FX Return`), lock-free `juce::AbstractFifo` queues, 13-attribute `APVTS`, `DragAndDropContainer` MIDI/WAV export, and sample-accurate host PPQ sync.

### Plugin Identifiers (Backwards Compatible)
| Property | Value |
| --- | --- |
| Product Name | `NOCTURN.sequencer` |
| Version | `1.0.0` |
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
├── README.md                       # Quick start, screenshots grid, build/install, MIDI map
├── DOCUMENTATION.md                # Full technical & user manual (this file)
├── CHANGELOG.md                    # Complete version history (0.0.0 → 1.0.0)
├── screenshots/                    # 7 UI screenshots displayed as 3x3 grid in README.md
├── package.json                    # Web app manifest (version 1.0.0)
├── index.html                      # HTML entry (title: NOCTURN.sequencer)
├── src/
│   ├── App.tsx                     # Top bar (v1.0.0), About modal, 5 tabs, WebMIDI bridge
│   ├── audio/drumEngine.ts         # Web Audio TR synth, Bank 1/2 DSP, offline render graph
│   ├── components/                 # StepSequencer, NocturnHardware, ConfigEditor, LaunchDaemon, HelpTab, AboutModal, SignalMonitor, RotaryEncoder
│   ├── data/                       # presets.ts, sequencerPresets.ts (13 attrs, LCM helpers)
│   ├── types/                      # autocrap.ts, sequencer.ts
│   └── utils/                      # mappingEngine.ts, macInstaller.ts, zipBuilder.ts, midiExport.ts, wavExport.ts
└── native-plugin/
    ├── CMakeLists.txt              # JUCE 8.0.4 FetchContent, IOKit on APPLE, VERSION 1.0.0
    ├── build_macos.sh              # Universal macOS build + ditto archive packaging (dist-macos/)
    ├── build_windows.ps1           # Windows VS 2022 build script
    ├── build_linux.sh              # Linux build script
    ├── installer/                  # Apple Silicon + Intel macOS installer, wrapper, configs, plist template
    ├── README.md                   # Synced native plugin README
    ├── DOCUMENTATION.md            # Synced manual
    ├── CHANGELOG.md                # Synced changelog
    └── Source/
        ├── PluginProcessor.{h,cpp} # Multi-Out buses, 13-attr APVTS, IOKit auto-start, Live MIDI Out, exports
        ├── PluginEditor.{h,cpp}    # Top bar (NOCTURN.sequencer v1.0.0), DragAndDropContainer, 5 tabs
        ├── Drivers/                # NocturnProtocol.h, NocturnMappingEngine, NocturnDriverBridge (IOKit/libusb/MIDI/OSC), MacInstallerBuilder
        ├── Sequencer/              # SequencerTypes.h, PatternPresets.h, SequencerEngine, ExportGenerator (MIDI + 2-pass WAV)
        ├── DSP/                    # DrumEngine (8 TR voices, Bank 1/2 DSP, processMultiOut, renderOfflineLoop)
        └── UI/                     # Theme, LookAndFeel, RotaryEncoder (ring modes & 0.1x), StepSequencer, Hardware, Monitor, Config, Daemon, Help, AboutModal
```

---

## 3. Hardware Connection & DAW Setup

- **macOS Zero-Daemon Native USB (`IOKit`, default on macOS):** `NocturnDriverBridge` connects directly to `VID 0x1235 / PID 0x000A` via macOS `IOUSBLib.h` without needing `autocrap`, Homebrew `libusb`, or CoreMIDI ports. Full hardware LED ring modes (`MinMax`, `CenterZero`, `SingleDot`) are driven directly over USB interrupt OUT.
- **Selectable `TransportBackend`:** Choose between **`Auto (IOKit -> MIDI)`**, **`Direct USB (IOKit)`**, **`autocrap MIDI`**, and **`OSC Bridge`** directly inside the Sequencer UI.
- **If using `autocrap MIDI` / WebMIDI:** **Disable both MIDI Input and MIDI Output** for **Novation Nocturn / autocrap** in your DAW preferences (**Ableton Live, Logic Pro, Cubase, FL Studio, Bitwig Studio, Maschine, Studio One, or Reaper**) to avoid port lock errors.

---

## 4. Step Sequencer, Transport & Multi-Out Routing

- **VST3 / AU Host Sync (Always On):** Mirrors live/fractional host BPM, Play/Stop, timeline seeks, and loop wraps with sample-accurate PPQ-locked swung 16ths.
- **Standalone / Web App:** Internal BPM (`60–200`), Play/Stop (`Spacebar` or quick-tap `CC 81`).
- **Multi-Output Audio Buses (Native Plugin):**
  - **Main Stereo Output** (summed mix + FX return)
  - **8 Aux Stereo Outputs (`K1 Out`–`K8 Out`)** — individual drum channels
  - **`FX Return` Stereo Output** — isolated stereo reverb & delay return
  - Each lane `K1–K8` has a selectable **`Out Bus`**: **`Main`**, **`Aux`**, or **`Both`** (saved inside patterns and DAW state).
- **8-Lane Overview Matrix:** Shows active `Max` and polymetric **`LCM Loop`** step counts, plus route badges (`M` / `A` / `B`).

---

## 5. Speed Dial Bank 1 & Bank 2 Attributes (13 Controls)

Toggle between **Bank 1** and **Bank 2** using the UI buttons, **double-tap `CC 81` (`< 350 ms`)**, or **`SHIFT + B5`**.

### Bank 1 (Primary — 9 Attributes)
| Code | Label | Range | Default | LED Ring Mode |
| --- | --- | --- | --- | --- |
| `VOL` | Volume | `0% – 100%` | per-track | `MinMax` |
| `PCH` | Sample Pitch | `-12 st .. 0 st .. +12 st` | `64` (`0 st`) | **`CenterZero`** |
| `ATK` | ADSR Attack | `1 ms – 500 ms` | `0` (`1 ms`) | `MinMax` |
| `DEC` | ADSR Decay | `15 ms – 1500 ms` | per-track | `MinMax` |
| `SUS` | ADSR Sustain | `0% – 100%` | per-track | `MinMax` |
| `REL` | ADSR Release | `15 ms – 2000 ms` | per-track | `MinMax` |
| `FLT` | Filter Cutoff | `80 Hz – 18.0 kHz` | per-track | `MinMax` |
| `REV` | FX Reverb | `0% – 100%` | per-track | `MinMax` |
| `DLY` | FX Delay | `0% – 100%` | per-track | `MinMax` |

### Bank 2 (Drum Shaping — 4 Attributes)
| Code | Label | Range | Default | LED Ring Mode |
| --- | --- | --- | --- | --- |
| `PAN` | Stereo Pan | `L100 .. C .. R100` | `64` (`C`) | **`CenterZero`** |
| `RES` | Filter Resonance | `Q 0.7 – Q 18.0` | `24` | `MinMax` |
| `DRV` | Drive / Bitcrush | `0–63` soft-clip sat / `64–127` lo-fi crush | `0` (`Clean`) | `MinMax` |
| `STR` | Sample Start Offset | `0% – 90%` | `0%` | `MinMax` |

---

## 6. Raw Relative Mode, Fine-Tune, Hold-Step Velocity & LED Rings

- **`RAW` Relative Encoder Mode *(default)*:** Interprets relative encoder deltas so switching Speed Dial attributes, banks, or patterns never causes parameter jumps. Toggleable to `ACC` (absolute `0–127`) in Sequencer.
- **`SHIFT` `0.1×` Fine-Tune:** Hold **`SHIFT`** while turning `K1–K8` (or dragging/scrolling UI encoders) for `0.1×` precision. Fractional float values (`0.0–127.0`) are preserved internally and serialized in patterns/DAW state.
- **Direct Hold-Step Velocity Editing:** Hold any step button **`B1–B16`** (physical or UI pad) and turn the **Speed Dial** (or lane encoder) to dial that step's exact velocity (`12–127`). The Speed Dial 11-LED ring (`CC 80`) switches to `MinMax` to mirror live velocity while held, then snaps back on release.
- **Native LED Ring Modes:**
  - `CenterZero` (`PCH`, `PAN`): symmetric boost/cut from center dot.
  - `MinMax` (all continuous levels/envelopes/FX/filters/drive/start/velocity): bar fill from left to right.
  - `SingleDot` (Speed Dial attribute/length selector): single stepped position indicator.

---

## 7. SHIFT Mode & Polymetric 16/32/64-Step Workflow

- Each lane holds 64 steps with independent length (`16`, `32`, or `64`).
- Smart expansion tiles lower bars into empty upper bars without overwriting notes.
- **`SHIFT` Overlay (Hold `CC 81`):**
  - `B1–B4`: Jump to Pages `1–4`
  - **`B5`**: Toggle **Bank 1 ↔ Bank 2**
  - `B8`: Toggle **Follow Playhead**
  - `B14 / B15 / B16` or Speed Dial: Set lane length `16 / 32 / 64`
  - `K1–K8`: `0.1×` precision fine-tune
- **Double-tap `CC 81` (`< 350 ms`)**: Toggle **Bank 1 ↔ Bank 2**.
- **Quick-tap `CC 81`**: Play / Stop in Standalone mode.

---

## 8. Audio DSP Engine & Custom Samples

- **8 Built-In TR Drum Voices:** Kick, Snare, Closed Hat, Open Hat, Clap, Low Tom, Rimshot, FM Perc (all pitch-transposed via `PCH`).
- **Custom Samples:** `WAV`/`AIFF`/`MP3`/`OGG`/`FLAC` per lane, with `STR` sample start offset (`0–90%`) and duration-compensated pitch shifting.
- **Per-Voice Chain:** Start offset → Pitch → Variable-Q Low-Pass Filter (`FLT` + `RES`) → Drive / Bitcrush (`DRV`, soft-clip `tanh` saturation `0–63` blending into sample-rate/bit-depth crush `64–127`) → ADSR envelope → Stereo Pan (`PAN`) → Send to Reverb/Delay.
- **Master & Aux Buses:** Procedural stereo convolution reverb (`1.7 s`), tempo-synced dotted-8th stereo delay (`3200 Hz` LP), bus compressor (`-10 dB`, `4:1`), and smoothed master gain.

---

## 9. Live MIDI Out, Drag-and-Drop MIDI & 2-Pass WAV Export

- **Live MIDI Note Out:** Editable per-lane MIDI Note (`24–84`, default GM `C1–G1` / `36–43`). Toggle **MIDI Note Out** on/off and choose **Per-Lane Channels (`Ch 1–8`)** or **Global GM Channel (`Ch 10`)**.
- **Drag-and-Drop / Save MIDI (`DRAG MIDI`):** Generates a consolidated single-track **SMF Format 0 `.mid`** clip at `480 PPQ` spanning the full polymetric **LCM loop length**, preserving swing, velocities, note numbers, and channels.
- **Drag-and-Drop / Save WAV (`DRAG WAV`):** Renders a **2-pass loop-optimized 16-bit stereo `.wav`** for **Master Mix** or any individual **`K1–K8` stem**. Pass 1 warms reverb/delay buffers so tails wrap seamlessly into the start of pass 2.

---

## 10. Saved Pattern Bank & State Persistence

- Saves all 8 tracks, lengths, velocities, all 13 float Bank 1/2 parameters, `midiNote`, `outputRoute`, BPM, swing, pattern name, and optional **Project / Track Title**.
- Fully backward-compatible with older JSON banks (missing `pitch`/`pan` default to `64`, `resonance` to `24`, `drive`/`startOffset` to `0`, `midiNote` to `36 + idx`, `outputRoute` to `Main`).

---

## 11. Config Editor & DAW Profiles (`MASCHINE` / `BITWIG`)

- **`MASCHINE` (`nocturn-maschine.json`)**: Ch 1 (`0xB0`), Knobs `CC 14–21`, Touch `CC 22–29`, Pads `Note 36–51`, Dial `CC 1`, Push `CC 64`, Xfader `CC 7`.
- **`BITWIG` (`nocturn-bitwig.json`)**: Ch 1 Remote Knobs `CC 20–27`, Touch `CC 102–109`, Ch 10 Pads `Note 36–51`, Dial `CC 74`, Push `CC 81`, Xfader `CC 11`.
- Standard `autocrap` presets (`nocturn-midi.json`, `nocturn-osc.json`, `nocturn-osc-raw.json`) remain one click away.

---

## 12. Built-In macOS IOKit USB Driver & LaunchDaemon Tooling

- On macOS, **IOKit** eliminates the need for an external daemon in day-to-day use.
- The **Daemon** tab retains locked default paths (`~/NOCTURN.sequencer`, `~/Library/Audio/Plug-Ins/VST3`, `~/Library/Audio/Plug-Ins/Components`, `/Applications`, `com.doerd.nocturnsequencer`) and exports both **`NOCTURNsequencer-LaunchDaemon_v1.0.0.zip`** and **`NOVATION.sequencer.v1.0.0_installer.zip`** (Intel + Apple Silicon) for optional `autocrap` bridge workflows and automated macOS installation.

---

## 13. Interactive Help & Hover Tooltips

The **Help** tab in both Web App and native plugins includes the interactive Novation Nocturn vector outline, hover/click inspector, all 13 Bank 1 & Bank 2 attributes, `SHIFT` / double-tap / hold-step / `0.1×` fine-tune quick-reference cards, and zero-daemon IOKit USB + Multi-Out + Export checklist.

---

## 14. Building from Source & Troubleshooting

See [`README.md`](./README.md) for macOS, Windows, and Linux build commands.

- **UI encoding on macOS:** All JUCE C++ UI/mapping string literals use clean ASCII (`|` / `-`) to prevent UTF-8 mojibake.
- **Logic Pro AU cache:** Run `killall -9 AudioComponentRegistrar` and rescan in Plug-in Manager.
- **Optional `autocrap` port conflict:** Disable Novation Nocturn / autocrap in DAW MIDI preferences whenever using the MIDI bridge instead of direct IOKit USB.

---

## 15. Versioning Policy

NOCTURN.sequencer uses standard 3-part semantic versioning (`MAJOR.MINOR.PATCH`, currently **`1.0.0`**). Pre-1.0 versions (`1.0.0.0`–`1.9.0.1`) were retroactively mapped to `0.0.0`–`0.9.1`.

Files to keep in sync on each release:
1. `src/App.tsx` (`APP_VERSION`)
2. `package.json` (`version`)
3. `native-plugin/CMakeLists.txt` (`project(... VERSION ...)` and `NOCTURN_APP_VERSION`)
4. `native-plugin/Source/UI/{AboutModalComponent,LaunchDaemonComponent}.cpp` fallback constants
5. `native-plugin/build_macos.sh`, `build_windows.ps1`, `build_linux.sh`, and `native-plugin/installer/*`
6. `README.md`, `DOCUMENTATION.md`, `CHANGELOG.md` (and their mirrors in `native-plugin/`)
