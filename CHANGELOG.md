# Changelog

All notable changes to **NOCTURN.sequencer** are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project uses 4-part versioning (`MAJOR.MINOR.PATCH.BUILD`).

---

## [`1.9.0.1`] — 2026-12-29

### Added
- **Repository Screenshots Gallery (`./screenshots/`)**: Added 7 high-resolution UI screenshots (`NOCTURNsequencer_MainView1.png`, `NOCTURNsequencer_MainView2.png`, `NOCTURNsequencer_ControllerView.png`, `NOCTURNsequencer_ConfigView.png`, `NOCTURNsequencer_DaemonView.png`, `NOCTURNsequencer_HelpView.png`, `NOCTURNsequencer_About.png`) and displayed them as a clickable **3×3 thumbnail grid** in `README.md`.

---

## [`1.9.0.0`] — 2026-12-29

### Added
- **Native About Overlay (`AboutModalComponent`)**: Clicking **`NOCTURN.sequencer`** in the native Standalone / VST3 / AU top bar now opens the developer overlay matching the web app (`gemichelst aka doerd`, clickable `doerd.de`, `buntepanther.com`, and `github.com/gemichelst/NovationNocturnSequencer` links, `Esc`/backdrop dismiss, vector external-link arrows).
- **Native macOS Installer ZIP Builder (`MacInstallerBuilder`)**: Added full C++ port of `src/utils/macInstaller.ts` (`NOCTURNsequencer-LaunchDaemon_v1.9.0.0.zip` and `NOVATION.sequencer.v1.9.0.0_installer.zip` with Intel `x86_64` and Apple Silicon `arm64` launchers).
- **Daemon Tab 1:1 Parity (Native Plugin & Standalone)**: Added **`Download macOS Installer (.zip)`** button alongside **`Download Bundle (.zip)`**, **`Fixed defaults`** lock badge, `launchd` `~` expansion note, clickable **`macOS Installer Download Targets`** card (`https://tools.doerd.de/NOCTURNsequencer/...`), archive filename captions, dismissible export status banner, exact archive code-preview headers, and `Copy` → `Copied` feedback.

### Fixed
- **Pitch Encoder Double-Click Reset (Native Plugin & Standalone)**: Added `RotaryEncoderComponent::setDefaultValue(int)` so double-clicking `K1`–`K8` on **Sample Pitch (`PCH`)** resets to **`0 st` (`MIDI 64`)** instead of `-12 st` (`0`), matching the web app.
- **Standalone Footer Label**: `PluginEditor` now displays **`(Standalone)`** when running as a standalone app and **`(VST3 / AU)`** inside a DAW host.
- **Help Tab Details**: Updated `HelpComponent` to show custom loaded sample names in the `K1`–`K8` inspector and list `Bitwig Studio, Maschine, Studio One,` alongside the other DAWs in the MIDI warning card.
- **Daemon Tab Height & Resize**: Switched `PluginEditor` Daemon tab height to `LaunchDaemonComponent::getPreferredHeight()` and triggered parent editor resize when the export status banner opens/closes so no controls ever clip.

---

## [`1.8.0.0`] — 2026-12-29

### Added
- **Automated macOS Release Archive Packaging (`./dist-macos/`)**: Updated `native-plugin/build_macos.sh` to package compiled Release bundles using `ditto -c -k --sequesterRsrc --keepParent` (preserving symlinks, frameworks, executable bits, and signatures) and print SHA-256 checksums:
  - `NOCTURNsequencer-STANDALONE_mac.zip` (from `Release/Standalone/`)
  - `NOCTURNsequencer-VST3.zip` (from `Release/VST3/`)
  - `NOCTURNsequencer-AU.zip` (from `Release/AU/`)
  - `NOVATION.sequencer.v1.8.0.0_installer.zip` (from `./installer/`)
- **Locked LaunchDaemon Defaults (Web App & Native Plugin)**: Set non-editable read-only default fields in the **Daemon** tab:
  - Default Path: `~/NOCTURN.sequencer`
  - Default VST3 Path: `~/Library/Audio/Plug-Ins/VST3`
  - Default AU Path: `~/Library/Audio/Plug-Ins/Components`
  - Standalone Path: `/Applications`
  - LaunchDaemon Label: `com.doerd.nocturnsequencer`
  - Wrapper Script Path (`Program`): `~/NOCTURN.sequencer/bin/NOCTURN.sequencer`
  - Autocrap Config Path: `~/NOCTURN.sequencer/config/nocturn-midi.json`
  - `StandardOutPath`: `~/NOCTURN.sequencer/NOCTURN.sequencer.log`
  - `StandardErrorPath`: `~/NOCTURN.sequencer/NOCTURN.sequencer-error.log`
- **Unified LaunchDaemon Bundle Download (`.zip`)**: Replaced the two separate `.plist` and wrapper script download buttons with a single **`Download Bundle (.zip)`** button (`NOCTURNsequencer-LaunchDaemon_v1.8.0.0.zip`) containing the exact folder structure, wrapper script, JSON configs, log files, `.plist` template, and `README-DAEMON.txt`. Implemented via `zipBuilder.ts` (preserving Unix `0755` executable bits) in the web app and `juce::ZipFile::Builder` in the native plugin.
- **Separated Intel & Apple Silicon macOS Installer (`NOVATION.sequencer.v1.8.0.0_installer.zip`)**: Added `src/utils/macInstaller.ts` and `native-plugin/installer/` featuring `install_macos_apple_silicon.command` (`arm64`), `install_macos_intel.command` (`x86_64`), and shared `scripts/install_core.sh`. Allows customizing VST3 and AU install paths, installs wrapper/configs/logs, downloads and extracts Standalone/VST3/AU from `https://tools.doerd.de/NOCTURNsequencer/...` using `ditto -x -k`, strips `com.apple.quarantine`, refreshes `AudioComponentRegistrar`, checks for `autocrap`, and offers to load the LaunchAgent.

### Fixed
- **macOS `launchd` Tilde Expansion & Crash-Loop Prevention**: `generatePlistXml` now outputs `__HOME__` / `__USER__` placeholders resolved to absolute paths by the installer (because `launchd` does not expand `~` in `.plist` files) and sets `ThrottleInterval = 10`.
- **Wrapper Script Hardening**: `NOCTURN.sequencer` expands `~` to `$HOME`, creates log directories, rotates `NOCTURN.sequencer-20*.log` at `>= 10` files, searches standard macOS paths for `autocrap` (`$binDir/autocrap/`, `/opt/homebrew/bin`, `/usr/local/bin`, `PATH`), and logs clean errors if `autocrap` or the config file is missing.
- **Native Plugin Preset/DAW Profile Overwrite**: Stopped `PluginProcessor::selectConfigPreset` and `selectDawProfile` from overwriting the locked `plistSettings_.configPath` with legacy `/path/to/bin/autocrap/config/...` paths.
- **Browser ZIP Executable Permissions & Extensionless Files**: Updated `zipBuilder.ts` to write Unix external file attributes (`0o100755` for `.sh`, `.command`, and `NOCTURN.sequencer`) and explicitly bundle the extensionless `native-plugin/installer/NOCTURN.sequencer/bin/NOCTURN.sequencer` script.

---

## [`1.7.0.0`] — 2026-12-29

### Added
- **Web App Non-DAW Feature Parity**:
  - **Sample Pitch (`PCH`)**: Added the 9th Speed Dial attribute (`-12 st` to `+12 st`, default `MIDI 64` / `0 st`) before `ATK / Attack` across web types, presets, `drumEngine.ts` (custom `AudioBuffer` via `playbackRate` with duration compensation + all 8 TR synth voices with Nyquist clamping), Speed Dial controls, and backward-compatible pattern loading/import. Double-clicking the Pitch encoder resets it to `0 st` (`64`).
  - **Project / Track Title on Saved Patterns**: Added an optional `Project / track title...` field beside `Pattern name...` when saving patterns locally; displayed on saved pattern chips and hover tooltips (backward-compatible with older `localStorage` and imported JSON banks).
  - **Interactive `Help` Tab**: Added a 5th **Help** tab in the web app featuring an interactive SVG Novation Nocturn outline (`K1–K8`, `B1–B16`, `Speed Dial`, `Push CC 81`, `Crossfader`) with hover/click inspector, 9 Speed Dial attribute card, `SHIFT` overlay card, and WebMIDI/hardware quick-start checklist.
  - **Hover Tooltips**: Added descriptive hover tooltips across top-bar navigation, transport, saved patterns, attribute selector, `K1–K8` / Speed Dial encoders, step pads, and Virtual Controller controls.
- **Developer About Overlay**: Clicking **`NOCTURN.sequencer`** in the top bar now opens an About modal showcasing **gemichelst aka doerd**, **doerd.de**, **buntepanther.com**, and the project repository (`https://github.com/gemichelst/NovationNocturnSequencer`).
- **Dynamic Versioned ZIP Filename**: Updated the bottom-right plugin source export to dynamically name the archive **`NOCTURNsequencer_v1.7.0.0.zip`**.

---

## [`1.6.0.0`] — 2026-12-29

### Added
- **Project Rebrand & Top-Bar Versioning**: Renamed the application, plugin display name, window title, and build artifact names to **`NOCTURN.sequencer`** and displayed **`v1.6.0.0`** directly after the title in the top bar (both web app and native VST3/AU/Standalone plugin).
- **Sample Pitch (`PCH`) Before `ATK / Attack`**: Added a 9th Speed Dial attribute (`-12 st` to `+12 st`, defaulting to `MIDI 64` / `0 st`) between `VOL` and `ATK`. Applies real-time transposition to custom loaded samples (with duration compensation when pitching down so tails are never cut short) and to all 8 built-in TR synth voices and tuned filters (clamped below Nyquist).
- **DAW Profile Switcher (`MASCHINE` / `BITWIG`)**: Added one-click **`MASCHINE`** and **`BITWIG`** buttons at the top of the **Config** tab that load full `autocrap` JSON configs (`nocturn-maschine.json`, `nocturn-bitwig.json`), configure MIDI channels, knob/touch CCs, pad notes (`C1–D#2` / `36–51`), Speed Dial, push button, and crossfader mappings, persist in plugin state, route remapped CCs directly in the processor, and update exported JSON filenames.
- **Full Documentation Suite**: Added detailed [`README.md`](./README.md) with macOS/Windows/Linux build & install instructions, comprehensive [`DOCUMENTATION.md`](./DOCUMENTATION.md), and standalone [`CHANGELOG.md`](./CHANGELOG.md), all mirrored inside `native-plugin/` and bundled in the exported source `.zip`.

### Fixed
- **0-Indexed MIDI Channel Display & Routing**: Fixed `Config` Expanded Mappings table, Live Signal Monitor inbound logging, and Virtual Controller feedback so JSON `"channel": 0` displays and sends **Ch 1** (instead of falling back) and `"channel": 9` / `13` display **Ch 10** / **Ch 14**.
- **Top-Bar Overlap Guard (Native Plugin)**: Added width-safe nav layout in `PluginEditor.cpp` so the brand title, version badge, and 5 nav tabs never overlap even at the minimum `960px` window width.
- **Versioned Export Archive**: Renamed downloaded plugin ZIP archive to `nocturn-sequencer-v1.6.0.0-vst3-au.zip`.

### Compatibility Notes
- Internal CMake target (`NovationNocturnAutocrap`), bundle ID (`com.doerd.novationnocturn.plugin`), and plugin ID codes (`NvNa` / `Nctn`) are preserved so existing DAW sessions and cached `build-macos/` folders remain compatible.
- Older saved patterns missing `pitch` automatically default to `64` (`0 st`).

---

## [`1.5.0.0`] — 2026-12-29

### Added
- **Always-On DAW Host Sync (VST3 / AU)**: Host tempo (including fractional & automated BPM), Play/Stop, timeline seeks, and loop wraps automatically drive the sample-accurate PPQ-locked sequencer in VST3/AU mode (manual BPM slider and sync toggle hidden in DAW mode; Standalone retains internal controls).
- **Project / Track Title on Saved Patterns**: Added a `Project / Track Title` field beside `Pattern Name` when saving patterns, displayed on saved chips and tooltips (backward-compatible with older saved patterns).
- **Interactive `Help` Tab & Hover Tooltips**: Added a 5th **Help** tab in the native plugin with an interactive Novation Nocturn vector outline, hover/click inspector, quick-reference cards, dark zinc/amber `TooltipWindow` across all controls, and a prominent warning to **disable Novation Nocturn in DAW MIDI settings**.
- **Glowing Hardware/Software LEDs & Pulse Animations**: Added BPM-synced step pulse, expanding halo rings, velocity bar caps, `K1`–`K8` hit flashes, 16-LED hardware mirror strip, **`Smooth Trail (Comet)`** running light mode (new default) with overlap-safe restore timers, and optional **`CC 80` beat ring pulse**.

### Fixed
- **macOS AppleClang 17 / `juceaide` Build Fixes**: Moved macOS deployment target and universal architecture config before `project()` in `CMakeLists.txt`, sanitized polluted compiler/linker shell env vars and pinned AppleClang/SDK via `xcrun` in `build_macos.sh`, cached `juceaide` across rebuilds, and added `lipo -archs` validation for single-arch Homebrew `libusb`.
- **JUCE 8 API & Warning Cleanup**: Fixed 5-arg `loadImpulseResponse` overload, replaced deprecated `getStringWidthFloat` with `juce::GlyphArrangement::getStringWidth`, added explicit enum cases and signed/unsigned casts, and switched host playhead `Optional<double>` access to JUCE 8-safe `if (auto ...)` checks.

---

## [`1.4.0.0`] — 2026-12-29

### Added
- **Native VST3 / AU / Standalone Plugin (`/native-plugin/`)**: Complete C++20 / JUCE 8.0.4 port featuring `DrumEngine` DSP, custom sample loader (`WAV`/`AIFF`/`MP3`/`OGG`/`FLAC`), `NocturnDriverBridge` (OS MIDI, OSC UDP, optional `libusb-1.0`), `NocturnMappingEngine`, `LaunchDaemon` generator, `SignalMonitor`, and 1:1 dark zinc/amber UI.
- **Zero-Dependency ZIP Exporter**: Added **`VST3 / AU Source (.zip)`** button in the web app footer bundling `/native-plugin/` via `import.meta.glob`.
- **Polymetric 16 / 32 / 64-Step Sequencer**: Independent length per lane (`K1`–`K8`), smart bar tiling on expansion, **Apply to All**, **`Copy → Next`**, **Follow Playhead** auto-paging, and **Full 32/64 Steps** matrix view.
- **Speed Dial `SHIFT` Mode (`CC 81`)**: Quick tap (`< 260 ms`) for Play/Stop; hold to rotate Speed Dial between `16 / 32 / 64`, jump pages with `B1`–`B4`, toggle Follow with `B8`, or set length directly with `B14`–`B16`.

---

## [`1.3.0.0`] — 2026-12-29

### Fixed
- **Bidirectional Nocturn LED Feedback**: Defaulted MIDI OUT to **Channel 14 (`0xBD`)** to match Rust `autocrap`'s 0-indexed `"channel": 13`, added auto-detect channel/port locking, and implemented paced clear-all (`0`) → light-active LED sync (`USB Pace 0–8 ms`, `LED ON Val 127 / 1`).
- **Audio Timing & UI Performance**: Eliminated stuttering with a sample-accurate Web Audio lookahead scheduler (`25 ms`), lightweight SVG rotary encoders, memoized components, and throttled Signal Monitor rendering.

### Removed
- Removed per-step Accent toggle/boost in favor of cleaner per-step Velocity bars.

---

## [`1.2.0.0`] — 2026-12-29

### Added
- Per-step velocity lane (`12–127`), `localStorage` Saved Patterns bank with JSON Export/Import, auto-select sample lane on `K1`–`K8` turn, Running Light mode selector, and **Test LED Sweep**.

---

## [`1.1.0.0`] — 2026-12-29

### Added
- Standalone Web Audio **Novation Nocturn Step Sequencer** powered by the `autocrap` MIDI protocol with 8 TR drum voices, custom sample loading, Speed Dial 8-attribute editing, and swing crossfader.

---

## [`1.0.0.0`] — 2026-12-29

### Added
- Initial migration of the `gemichelst/Novation-Nocturn-Tools` (`novationNocturnAutocrapOSX`) repository into an interactive React + TypeScript + Vite web controller, MIDI/OSC mapping editor, and macOS LaunchDaemon generator.
