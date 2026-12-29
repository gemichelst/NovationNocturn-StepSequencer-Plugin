# Novation Nocturn Autocrap — Step Sequencer & MIDI Workbench

**Current Version:** `1.5.0`

Turn the classic **Novation Nocturn** USB MIDI controller (via the `autocrap` driver bridge) into a **16 / 32 / 64-step polymetric drum machine & sample sequencer**, alongside a virtual hardware debugger, JSON mapping editor, and macOS LaunchDaemon generator.

## Features (v1.5.0)

### Smooth Pulse Animations & Glowing Hardware/Software LEDs
- **GPU-Accelerated Pulse & Optical Glow**: Currently playing active steps trigger BPM-synced scale pulses, expanding halo rings, bright diffuser LED bars, glowing velocity bar caps, and high-contrast glowing playhead cells across both **Page** and **Full 32/64-Step** matrix views (with full `prefers-reduced-motion` support and zero audio stutter).
- **Per-Lane Hit Flash (`K1`–`K8`)**: Sample encoder cards flash crisply on every unmuted step hit so you can see the whole kit groove in real time, and the transport step counter pulses on quarter-note beats with an amber downbeat highlight.
- **16-LED Nocturn Hardware Mirror Strip**: Live indicator row directly above the 16 step pads mirroring the exact LED state sent over MIDI (`CC 112–127`, including `SHIFT` overlay, comet trail, and expanding active-step ripples).
- **`Smooth Trail (Comet)` Running Light Mode**: New default hardware chase mode that smoothly overlaps adjacent physical Nocturn LEDs as the playhead sweeps, with overlap-safe per-button restore timers so no LEDs ever stick or flicker.
- **Physical Speed Dial Beat Ring Pulse (`CC 80`)**: Optional lightweight 2-CC pulse per quarter note on the Nocturn's Speed Dial LED collar (with strong downbeat accent), automatically restoring the active attribute ring position.

### 16 / 32 / 64 Steps & Speed Dial `SHIFT` Mode
- **Per-Lane 16, 32, or 64 Steps (Polymetric!)**: Each of the 8 sample lanes (`K1`–`K8`) stores up to 64 steps and plays at its own independent length (`16`, `32`, or `64`), so you can pair a 16-step kick against a 32-step snare or 64-step percussion loop. Use **Apply to All** to resize every lane at once.
- **Smart Pattern Expansion & `Copy → Next`**: Expanding a lane from `16 → 32` or `32 → 64` automatically tiles the existing groove into the empty bars so playback stays seamless (existing notes in upper pages are never overwritten). Use **Copy → Next** to duplicate the visible 16-step page to the next page.
- **Hardware `SHIFT` via Speed Dial Push (`CC 81`)**:
  - **Quick tap `CC 81`** (< 260 ms): Play / Stop transport (`Spacebar` shortcut on keyboard).
  - **Hold `CC 81`** (or click **SHIFT** on screen): enters **SHIFT Mode**, temporarily flipping the Nocturn's 16 LEDs into a hardware menu:
    - **Rotate Speed Dial (`CC 74`)**: switches the active sample lane between **16**, **32**, and **64** steps (LED ring `CC 80` shows `0 / 64 / 127`).
    - **`B1`–`B4` (`CC 112–115`)**: jump directly to **Page 1 (`1–16`)**, **Page 2 (`17–32`)**, **Page 3 (`33–48`)**, or **Page 4 (`49–64`)**.
    - **`B8` (`CC 119`)**: toggle **Follow Playhead** on/off.
    - **`B14` / `B15` / `B16` (`CC 125–127`)**: direct one-press length select (**16 / 32 / 64** steps).
- **Auto-Follow Playhead on Real Nocturn LEDs**: With **Follow: On** (default), as playback crosses steps `16`, `32`, and `48`, both the on-screen buttons and the 16 physical Nocturn button LEDs automatically clear and load the next page while keeping the running light sweeping.
- **8-Lane Overview Matrix**: Toggle between the active **16-step Page** and the **Full 32/64-Step** view.

### Core Sequencer & Hardware Bridge
- **Fixed Hardware MIDI OUT & Auto-Channel Matching**: Defaults to **Channel 14 (`0xBD`)** to match Rust `autocrap`'s 0-indexed `"channel": 13`, auto-locks onto incoming Nocturn MIDI channel/port, and runs paced **clear-all (`0`) → light-active** LED sync (`USB Pace` `0–8 ms`, `LED ON Val` `127`/`1`).
- **Zero-Stutter Web Audio Lookahead Engine**: Schedules hits directly on `audioContext.currentTime` (`25 ms` lookahead loop), with lightweight SVG encoders, memoized UI components, and throttled Signal Monitor logging.
- **Auto-Select Sample Lane on Knob Turn (`K1`–`K8`)**: Turning any encoder (`K1`–`K8`) automatically switches to that sample lane and reloads its visible 16-step page onto the Nocturn LEDs.
- **Per-Step Velocity (`12–127`)**, **8 Loadable Sample Lanes** (built-in synth kit + custom `WAV`/`MP3`/`OGG`), **Speed Dial 8-Attribute Control** (*Volume, ADSR Attack, ADSR Decay, ADSR Sustain, ADSR Release, Filter Cutoff, FX Reverb, FX Delay*), and **Saved Patterns** (`localStorage` + JSON Export/Import, backward-compatible with v1.2/v1.3 patterns).

### Autocrap MIDI / OSC Workbench
- **Virtual Controller & Signal Monitor**: Inspect raw USB interrupt packets, MIDI CC hex bytes, and OSC addresses.
- **Config & Mappings Editor**: Original repository configs (`nocturn-midi.json`, `nocturn-osc.json`, `nocturn-osc-raw.json`), expanded mapping table, startup trace, and JSON download.
- **macOS LaunchDaemon Generator**: Customize and download `com.doerd.novationnocturn.plist` and the `novationNocturn` wrapper script, plus simulate the 10-file log rotation rule.

## Hardware MIDI Map (`nocturn-midi.json`)

| Control | Direction | CC / Sequence | Normal Function | `SHIFT` (Hold `CC 81`) |
| --- | --- | --- | --- | --- |
| `K1`–`K8` Encoders | In / Out (LED Ring) | `CC 64–71` | Edit active attribute, auto-select lane & load page LEDs | — |
| `K1`–`K8` Touch | In | `CC 95–102` | Select active sample lane & load page LEDs | — |
| `B1`–`B4` | In / Out (LED) | `CC 112–115` | Steps 1–4 of active page | Jump to **Page 1–4** |
| `B8` | In / Out (LED) | `CC 119` | Step 8 of active page | Toggle **Follow Playhead** |
| `B14`–`B16` | In / Out (LED) | `CC 125–127` | Steps 14–16 of active page | Set length **16 / 32 / 64** |
| `speedDial` | In / Out (LED Ring) | `CC 74` / `CC 80` | Cycle 8 knob attributes | Set length **16 / 32 / 64** |
| `speedDialButton` | In | `CC 81` | Quick tap: Play / Stop | Hold: Activate **SHIFT** |
| `xfader` | In | `[72, 73]` (8-bit) | Swing, Master Volume, or FX Return | — |

## Changelog

### `1.5.0` — 2026-12-29
- **Added**: BPM-synced GPU-composited **pulse animations & glowing LED indicators** for the active step pad, LED bar, expanding halo ring, velocity lane bar, 8-lane matrix playhead, transport beat counter, and `K1–K8` sample lane hit flash (respects `prefers-reduced-motion`).
- **Added**: Live **16-LED Nocturn Hardware Mirror Strip** above the step pads showing the exact MIDI OUT LED state (normal & `SHIFT` modes) with active ripple rings.
- **Added**: **`Smooth Trail (Comet)`** hardware running light mode (new default) with overlap-safe per-button LED restore timers, plus optional **Pulse Speed Dial ring on beat (`CC 80`)** for physical hardware feedback.
- **Updated**: Bumped version to `1.5.0`.

### `1.4.0` — 2026-12-29
- **Added**: Full **16 / 32 / 64-step polymetric support** per sample lane (`K1`–`K8`), **Apply to All** length button, smart bar tiling on expansion, and **Copy → Next** page duplication.
- **Added**: **Speed Dial `SHIFT` mode** — quick-tap `CC 81` for Play/Stop, hold `CC 81` (or click **SHIFT**) to rotate the Speed Dial (`CC 74`) between **16 / 32 / 64 steps**, jump pages with **`B1–B4`**, toggle **Follow Playhead** with **`B8`**, or directly select **16 / 32 / 64** with **`B14–B16`**, mirrored on the real Nocturn LEDs.
- **Added**: **Follow Playhead** auto-paging across Pages 1–4 (`1–16`, `17–32`, `33–48`, `49–64`) with paced hardware LED reloads, plus **Full 32/64 Steps** toggle in the 8-lane overview matrix.
- **Updated**: Saved Patterns store per-track `stepLength` and full 64-step buffers while staying backward-compatible with older 16-step saved patterns. Bumped version to `1.4.0`.

### `1.3.0` — 2026-12-29
- **Fixed**: Nocturn MIDI OUT LED feedback (`Ch 14 / 0xBD` matching Rust `autocrap` 0-indexed `"channel": 13`, auto-detect channel/port, paced clear-all → light-active LED sync).
- **Fixed**: Eliminated audio stuttering with a sample-accurate Web Audio lookahead scheduler, lightweight SVG encoders, memoized UI components, and throttled Signal Monitor logging.
- **Removed**: Per-step Accent mode and boost (clean per-step Velocity bars retained).

### `1.2.0` — 2026-12-29
- **Added**: Per-step velocity bars (`12–127`), `localStorage` **Saved Patterns** bank with JSON Export/Import, auto-select lane on `K1`–`K8` turn, and adjustable Running Light / Test LED Sweep controls.

### `1.1.0` — 2026-12-29
- **Added**: Standalone Web Audio **Novation Nocturn Step Sequencer** prototype using the `autocrap` MIDI protocol.

### `1.0.0` — 2026-12-29
- **Added**: Migrated legacy macOS `novationNocturnAutocrapOSX` repository into a React + TypeScript + Vite web application.

## Original Credits
Forked from https://github.com/ahihi/autocrap — thanks to [ahihi](https://github.com/ahihi) for the original `autocrap` driver.
