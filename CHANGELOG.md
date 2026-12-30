# Changelog

All notable changes to **NOCTURN.sequencer** are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project uses standard semantic versioning (`MAJOR.MINOR.PATCH`). Pre-1.0 releases have been cleanly renumbered from legacy 4-part tags (`1.0.0.0`–`1.9.0.1`) to `0.0.0`–`0.9.1` ahead of the official **`1.0.0`** release.

---

## [`1.0.0`] — 2026-12-30

### Added
- **Raw Relative Encoder Mode, `0.1×` Fine-Tune & Native LED Ring Modes**:
  - Switched default encoder handling to **Raw relative delta mode** (`RAW`, toggleable to `ACC` 0–127) so `NOCTURN.sequencer` remains the sole source of truth with zero value jumps when flipping Speed Dial attributes, banks, scenes, or presets.
  - Added **`SHIFT` + Turn / Drag / Wheel (`0.1×` precision fine-tune)** with internal float storage across all 13 attributes for micro-pitch cents, subtle filter cutoff sweeps, and fine stereo panning.
  - Added native LED ring modes in both the UI and direct USB hardware output: **`CenterZero`** (`PCH`, `PAN`), **`MinMax`** (`VOL`, `FLT`, `ATK`, `DEC`, `SUS`, `REL`, `REV`, `DLY`, `RES`, `DRV`, `STR`), and **`SingleDot`** (stepped Speed Dial selector).
- **Bank 2 Speed Dial Attributes (`PAN`, `RES`, `DRV`, `STR`)**:
  - Extended the Speed Dial with a toggleable **Bank 2** (via UI Bank 1/2 toggle buttons, **double-tap `CC 81` (`< 350 ms`)**, or **`SHIFT + B5`**):
    - **`PAN` (Stereo Pan):** `-100% L` to `+100% R` per voice (default center `64` / `C`, `CenterZero` LED ring).
    - **`RES` (Filter Resonance):** Variable low-pass resonance (`Q 0.7–18.0`, default `24`).
    - **`DRV` (Drive / Bitcrush):** Soft-clipping analog saturation (`0–63`) blending smoothly into lo-fi sample-rate / bit-depth crush (`64–127`, default `0`).
    - **`STR` (Sample Start Offset):** Scrubs sample start time (`0–90%`, default `0`) for breakbeat chopping and transient shaping.
- **Direct Hardware Velocity Editing (Hold Step + Turn)**:
  - Hold any step button **`B1–B16`** (physical hardware or UI pad) and turn the **Speed Dial** (or lane encoder) to dial that step's exact velocity (`12–127`). The Speed Dial 11-LED ring (`CC 80`) mirrors the live step velocity while held and snaps back on release.
- **Built-In Zero-Daemon Native macOS IOKit USB Driver**:
  - Implemented an internal macOS **IOKit (`IOUSBLib.h`)** direct USB interrupt driver inside `NocturnDriverBridge` (`-framework IOKit -framework CoreFoundation`, universal `arm64` + `x86_64`, zero Homebrew `libusb` dependency).
  - Connects directly to **`VID 0x1235 / PID 0x000A`** out of the box with zero external daemon, zero CoreMIDI port contention, and native LED ring mode control.
  - Added selectable **`TransportBackend`** selector (`Auto`, `Direct USB (IOKit)`, `autocrap MIDI`, `OSC Bridge`) while keeping `libusb-1.0` and `autocrap` MIDI/OSC as fallbacks.
- **Multi-Output Audio Bus Routing (Native Plugin)**:
  - Configured JUCE 8 `BusesProperties` with **Main Stereo** + **8 individual Aux stereo buses (`K1 Out`–`K8 Out`)** + **`FX Return` stereo bus**.
  - Added per-lane **`OutputRoute`** selector (`Main` / `Aux` / `Both`), persisted in saved patterns and DAW project state.
- **Live MIDI Out + Drag-and-Drop MIDI & 2-Pass Loop-Optimized WAV Stems**:
  - Added per-lane editable **MIDI Note** (`C1–G1` / `36–43` default, selectable across `24–84`) and toggleable **Per-Lane MIDI Channels (`Ch 1–8` vs global `Ch 10`)**.
  - Added **`DRAG MIDI`** (web download + native DAW drag-and-drop / save dialog) generating a consolidated single-track **SMF Format 0 `.mid`** clip at 480 PPQ with polymetric **LCM loop length**, swing, velocities, and channels.
  - Added **`DRAG WAV`** (web `OfflineAudioContext` + native C++ offline renderer) performing a **2-pass seamless loop render** (pass 1 warms reverb/delay tails, pass 2 captures the clean loop) for **Master Mix** or individual **`K1–K8` stems** as 16-bit stereo WAV.
- **Full Help, UI & Versioning Sync**:
  - Updated the interactive **Help** tab in both Web App and native plugins with Bank 2, `SHIFT + B5`, double-tap `CC 81`, hold-step velocity editing, `SHIFT` `0.1×` fine-tune, zero-daemon IOKit USB, Multi-Out routing, and Drag-and-Drop export guides.
  - Reset legacy pre-1.0 4-part history to semantic `0.x.x` tags (`0.0.0`–`0.9.1`) and synced **`v1.0.0`** across Web App, `package.json`, native CMake/C++, build scripts, installer scripts, and documentation.

### Fixed
- **macOS UI Encoding (Mojibake Cleanup)**: Replaced raw non-ASCII UTF-8 middle-dot (`·`) and em-dash (`—`) string literals inside JUCE C++ UI and mapping source files with clean ASCII (`|` and `-`) to eliminate `Â·` / `â€"` garbling on macOS builds.
- **Pitch / Pan Encoder Double-Click Reset**: Both `PCH` and `PAN` now reset cleanly to center (`MIDI 64`) on double-click and render with `CenterZero` boost/cut LED rings.

---

## [`0.9.1`] — 2026-12-29 *(formerly `1.9.0.1`)*

### Added
- **Repository Screenshots Gallery (`./screenshots/`)**: Added 7 high-resolution UI screenshots (`NOCTURNsequencer_MainView1.png`, `NOCTURNsequencer_MainView2.png`, `NOCTURNsequencer_ControllerView.png`, `NOCTURNsequencer_ConfigView.png`, `NOCTURNsequencer_DaemonView.png`, `NOCTURNsequencer_HelpView.png`, `NOCTURNsequencer_About.png`) and displayed them as a clickable **3×3 thumbnail grid** in `README.md`.

---

## [`0.9.0`] — 2026-12-29 *(formerly `1.9.0.0`)*

### Added
- **Native About Overlay (`AboutModalComponent`)**: Clicking **`NOCTURN.sequencer`** in the native Standalone / VST3 / AU top bar opens the developer overlay matching the web app (`gemichelst aka doerd`, clickable `doerd.de`, `buntepanther.com`, and `github.com/gemichelst/NovationNocturnSequencer` links, `Esc`/backdrop dismiss, vector external-link arrows).
- **Native macOS Installer ZIP Builder (`MacInstallerBuilder`)**: Added full C++ port of `src/utils/macInstaller.ts` (`NOCTURNsequencer-LaunchDaemon_v0.9.0.zip` and `NOVATION.sequencer.v0.9.0_installer.zip` with Intel `x86_64` and Apple Silicon `arm64` launchers).
- **Daemon Tab 1:1 Parity (Native Plugin & Standalone)**: Added **`Download macOS Installer (.zip)`** button alongside **`Download Bundle (.zip)`**, **`Fixed defaults`** lock badge, `launchd` `~` expansion note, clickable **`macOS Installer Download Targets`** card (`https://tools.doerd.de/NOCTURNsequencer/...`), archive filename captions, dismissible export status banner, exact archive code-preview headers, and `Copy` → `Copied` feedback.

### Fixed
- **Pitch Encoder Double-Click Reset (Native Plugin & Standalone)**: Added `RotaryEncoderComponent::setDefaultValue(int)` so double-clicking `K1`–`K8` on **Sample Pitch (`PCH`)** resets to **`0 st` (`MIDI 64`)** instead of `-12 st` (`0`), matching the web app.
- **Standalone Footer Label**: `PluginEditor` displays **`(Standalone)`** when running as a standalone app and **`(VST3 / AU)`** inside a DAW host.
- **Help Tab Details**: Updated `HelpComponent` to show custom loaded sample names in the `K1`–`K8` inspector and list `Bitwig Studio, Maschine, Studio One,` alongside the other DAWs in the MIDI warning card.
- **Daemon Tab Height & Resize**: Switched `PluginEditor` Daemon tab height to `LaunchDaemonComponent::getPreferredHeight()` and triggered parent editor resize when the export status banner opens/closes.

---

## [`0.8.0`] — 2026-12-29 *(formerly `1.8.0.0`)*

### Added
- **Automated macOS Release Archive Packaging (`./dist-macos/`)**: Updated `native-plugin/build_macos.sh` to package compiled Release bundles using `ditto -c -k --sequesterRsrc --keepParent` and print SHA-256 checksums (`NOCTURNsequencer-STANDALONE_mac.zip`, `NOCTURNsequencer-VST3.zip`, `NOCTURNsequencer-AU.zip`, and `NOVATION.sequencer.v<ver>_installer.zip`).
- **Locked LaunchDaemon Defaults (Web App & Native Plugin)**: Set non-editable read-only default fields in the **Daemon** tab (`~/NOCTURN.sequencer/...`, `~/Library/Audio/Plug-Ins/VST3`, `~/Library/Audio/Plug-Ins/Components`, `/Applications`, `com.doerd.nocturnsequencer`).
- **Unified LaunchDaemon Bundle Download (`.zip`)**: Replaced separate `.plist` and wrapper script download buttons with a single **`Download Bundle (.zip)`** button preserving Unix `0755` executable bits.
- **Separated Intel & Apple Silicon macOS Installer**: Added `src/utils/macInstaller.ts` and `native-plugin/installer/` featuring `install_macos_apple_silicon.command` (`arm64`), `install_macos_intel.command` (`x86_64`), and shared `scripts/install_core.sh`.

### Fixed
- **macOS `launchd` Tilde Expansion & Crash-Loop Prevention**: `generatePlistXml` outputs `__HOME__` / `__USER__` placeholders resolved to absolute paths by the installer and sets `ThrottleInterval = 10`.
- **Wrapper Script Hardening**: `NOCTURN.sequencer` expands `~` to `$HOME`, creates log directories, rotates `NOCTURN.sequencer-20*.log` at `>= 10` files, and searches standard macOS paths for `autocrap`.
- **Native Plugin Preset/DAW Profile Overwrite**: Stopped `selectConfigPreset` and `selectDawProfile` from overwriting the locked `plistSettings_.configPath`.
- **Browser ZIP Executable Permissions & Extensionless Files**: Updated `zipBuilder.ts` to write Unix external file attributes (`0o100755`) and explicitly bundle the extensionless wrapper script.

---

## [`0.7.0`] — 2026-12-29 *(formerly `1.7.0.0`)*

### Added
- **Web App Non-DAW Feature Parity**: Added Sample Pitch (`PCH`), optional Project / Track Title on saved patterns, interactive **Help** tab with SVG Nocturn diagram, and hover tooltips across all controls.
- **Developer About Overlay**: Clicking **`NOCTURN.sequencer`** in the top bar opens the About modal for **gemichelst aka doerd**, **doerd.de**, **buntepanther.com**, and GitHub.
- **Dynamic Versioned ZIP Filename**: Source export dynamically names the archive `NOCTURNsequencer_v<version>.zip`.

---

## [`0.6.0`] — 2026-12-29 *(formerly `1.6.0.0`)*

### Added
- **Project Rebrand & Top-Bar Versioning**: Renamed the application, plugin display name, window title, and build artifact names to **`NOCTURN.sequencer`**.
- **Sample Pitch (`PCH`) Before `ATK / Attack`**: Added `-12 st` to `+12 st` transposition (default `MIDI 64` / `0 st`) across all 8 built-in TR synth voices and custom loaded samples.
- **DAW Profile Switcher (`MASCHINE` / `BITWIG`)**: Added one-click profile buttons in the native plugin **Config** tab loading `nocturn-maschine.json` and `nocturn-bitwig.json`.
- **Full Documentation Suite**: Added `README.md`, `DOCUMENTATION.md`, and `CHANGELOG.md` (mirrored inside `native-plugin/`).

### Fixed
- **0-Indexed MIDI Channel Display & Routing**: Fixed Expanded Mappings table, Live Signal Monitor, and Virtual Controller feedback so JSON `"channel": 0` displays **Ch 1** and `9` / `13` display **Ch 10** / **Ch 14**.
- **Top-Bar Overlap Guard (Native Plugin)**: Width-safe nav layout in `PluginEditor.cpp`.

### Compatibility Notes
- Internal CMake target (`NovationNocturnAutocrap`), bundle ID (`com.doerd.novationnocturn.plugin`), and plugin ID codes (`NvNa` / `Nctn`) are preserved.

---

## [`0.5.0`] — 2026-12-29 *(formerly `1.5.0.0`)*

### Added
- **Always-On DAW Host Sync (VST3 / AU)**: Live/fractional BPM, Play/Stop, timeline seeks, and loop wraps automatically drive the sample-accurate PPQ-locked sequencer.
- **Project / Track Title on Saved Patterns**: Added optional `Project / Track Title` field beside `Pattern Name`.
- **Interactive `Help` Tab & Hover Tooltips**: Added the 5th **Help** tab in the native plugin with vector Nocturn outline and dark `TooltipWindow`.
- **Glowing Hardware/Software LEDs & Pulse Animations**: BPM-synced step pulse, halo rings, velocity bar caps, `K1–K8` hit flashes, 16-LED mirror strip, `Smooth Trail (Comet)` mode, and optional `CC 80` beat ring pulse.

### Fixed
- **macOS AppleClang 17 / `juceaide` Build Fixes**: Sanitized env vars, pinned AppleClang/SDK via `xcrun`, cached `juceaide`, and added `lipo -archs` validation.
- **JUCE 8 API & Warning Cleanup**: Updated `loadImpulseResponse`, `GlyphArrangement::getStringWidth`, enum cases, and `Optional<double>` host playhead checks.

---

## [`0.4.0`] — 2026-12-29 *(formerly `1.4.0.0`)*

### Added
- **Native VST3 / AU / Standalone Plugin (`/native-plugin/`)**: Complete C++20 / JUCE 8.0.4 port featuring `DrumEngine` DSP, custom sample loader, `NocturnDriverBridge`, `NocturnMappingEngine`, `LaunchDaemon` generator, `SignalMonitor`, and 1:1 dark zinc/amber UI.
- **Zero-Dependency ZIP Exporter**: Added **`VST3 / AU Source (.zip)`** button in the web app footer bundling `/native-plugin/`.
- **Polymetric 16 / 32 / 64-Step Sequencer**: Independent length per lane (`K1–K8`), smart bar tiling, **Apply to All**, **`Copy → Next`**, **Follow Playhead**, and full matrix view.
- **Speed Dial `SHIFT` Mode (`CC 81`)**: Quick tap Play/Stop; hold to sweep length (`16/32/64`), jump pages (`B1–B4`), toggle Follow (`B8`), or set length (`B14–B16`).

---

## [`0.3.0`] — 2026-12-29 *(formerly `1.3.0.0`)*

### Fixed
- **Bidirectional Nocturn LED Feedback**: Defaulted MIDI OUT to **Ch 14 (`0xBD`)**, added auto-detect channel/port locking, and paced clear-all → light-active LED sync.
- **Audio Timing & UI Performance**: Sample-accurate Web Audio lookahead scheduler (`25 ms`), lightweight SVG encoders, memoized components, and throttled Signal Monitor.

### Removed
- Removed per-step Accent toggle/boost in favor of per-step Velocity bars.

---

## [`0.2.0`] — 2026-12-29 *(formerly `1.2.0.0`)*

### Added
- Per-step velocity lane (`12–127`), `localStorage` Saved Patterns bank with JSON Export/Import, auto-select lane on `K1–K8` turn, Running Light mode selector, and **Test LED Sweep**.

---

## [`0.1.0`] — 2026-12-29 *(formerly `1.1.0.0`)*

### Added
- Standalone Web Audio **Novation Nocturn Step Sequencer** powered by the `autocrap` MIDI protocol with 8 TR drum voices, custom sample loading, Speed Dial 8-attribute editing, and swing crossfader.

---

## [`0.0.0`] — 2026-12-29 *(formerly `1.0.0.0`)*

### Added
- Initial migration of the `gemichelst/Novation-Nocturn-Tools` (`novationNocturnAutocrapOSX`) repository into an interactive React + TypeScript + Vite web controller, MIDI/OSC mapping editor, and macOS LaunchDaemon generator.
