#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <vector>
#include "../Drivers/NocturnProtocol.h"

namespace nocturn
{

enum class KnobAttribute
{
    Volume = 0,
    Pitch,
    Attack,
    Decay,
    Sustain,
    Release,
    Filter,
    Reverb,
    Delay,
    Count
};

struct KnobAttributeMeta
{
    KnobAttribute key;
    const char*   id;
    const char*   label;
    const char*   shortLabel;
    const char*   unit;
    const char*   description;
    juce::String  formatValue(int midiVal) const;
};

const std::array<KnobAttributeMeta, 9>& getKnobAttributes();

enum class SynthVoiceKind
{
    Kick = 0,
    Snare,
    ClosedHat,
    OpenHat,
    Clap,
    LowTom,
    Rim,
    FmPerc
};

enum class StepLength : int
{
    Steps16 = 16,
    Steps32 = 32,
    Steps64 = 64
};

inline StepLength dialValToStepLength(int val) noexcept
{
    if (val < 42) return StepLength::Steps16;
    if (val < 85) return StepLength::Steps32;
    return StepLength::Steps64;
}

inline int stepLengthToDialVal(StepLength len) noexcept
{
    switch (len)
    {
        case StepLength::Steps16: return 0;
        case StepLength::Steps32: return 64;
        case StepLength::Steps64: return 127;
    }
    return 0;
}

inline StepLength normalizeStepLength(int v) noexcept
{
    if (v == 64) return StepLength::Steps64;
    if (v == 32) return StepLength::Steps32;
    return StepLength::Steps16;
}

struct SampleParams
{
    // VOL, PCH (64 = 0 st), ATK, DEC, SUS, REL, FLT, REV, DLY
    std::array<int, 9> values { 112, 64, 0, 44, 0, 28, 118, 6, 0 };

    int get(KnobAttribute attr) const noexcept { return values[static_cast<size_t>(attr)]; }
    void set(KnobAttribute attr, int v) noexcept { values[static_cast<size_t>(attr)] = protocol::clampMidi7(v); }
};

struct SampleTrack
{
    int                              index = 0;
    juce::String                     name;
    SynthVoiceKind                   voiceKind = SynthVoiceKind::Kick;
    juce::String                     customSampleName;
    juce::String                     customSamplePath;
    bool                             muted = false;
    StepLength                       stepLength = StepLength::Steps16;
    std::array<bool, 64>             steps {};
    std::array<int, 64>              velocities {};
    SampleParams                     params;
    juce::Colour                     accentColour;

    int lengthInt() const noexcept { return static_cast<int>(stepLength); }
};

struct PatternPreset
{
    const char*                                 id;
    const char*                                 name;
    int                                         bpm;
    int                                         swing;
    std::array<std::array<bool, 16>, 8>         patterns;
};

struct SavedPattern
{
    juce::String id;
    juce::String name;
    juce::String projectTitle;
    juce::String savedAt;
    int          bpm = 124;
    int          swing = 12;

    struct TrackState
    {
        int                  index = 0;
        bool                 muted = false;
        StepLength           stepLength = StepLength::Steps16;
        std::array<bool, 64> steps {};
        std::array<int, 64>  velocities {};
        SampleParams         params;
    };

    std::array<TrackState, 8> tracks;
};

enum class LedChaseMode
{
    GlowTrail = 0, // Smooth Trail (Comet)
    PulseOn,       // Running Light (Pulse On)
    Invert,        // TR Invert
    OffOnly,       // Empty Steps Only
    Off
};

struct LedChaseSettings
{
    LedChaseMode mode                 = LedChaseMode::GlowTrail;
    int          gatePercent          = 65;   // 15..95
    bool         autoSelectOnKnobTurn = true;
    bool         syncOnEveryEvent     = true;
    int          midiOutChannel       = protocol::kDefaultChannelOneIdx; // 1..16
    bool         autoDetectChannel    = true;
    int          ledOnValue           = 127;  // 127 or 1
    int          paceMs               = 2;    // 0..8
    bool         beatRingPulse        = true; // CC 80 quarter-note pulse
};

enum class CrossfaderTarget
{
    Swing = 0,
    MasterVolume,
    FxMix
};

enum class PresetKey
{
    NocturnMidi = 0,
    NocturnOsc,
    NocturnOscRaw
};

enum class DawProfile
{
    Default = 0,
    Maschine,
    Bitwig
};

struct ExpandedControl
{
    juce::String     id;
    juce::String     name;
    juce::String     oscAddr;
    juce::String     logicType; // RelativeLogic | OnOffLogic | EightBitLogic
    juce::String     mode;      // Accumulate | Raw | Momentary | Toggle | EightBit
    int              ctrlInNum = -1;
    int              ctrlOutNum = -1;
    std::vector<int> ctrlInSequence;
    int              midiChannel = -1;
    juce::String     midiKind;
    int              midiNum = -1;
};

struct SignalLogEntry
{
    uint64_t     seq = 0;
    juce::String timestamp;
    bool         isInbound = true; // true = IN, false = OUT
    juce::String controlName;
    juce::String oscAddr;
    juce::String rawPacket;
    juce::String midiSummary;
    juce::String oscSummary;
    int          value = 0;
    juce::String endpoint;
};

struct PlistSettings
{
    juce::String userName       = "auto (current macOS user)";
    juce::String basePath       = "~/NOCTURN.sequencer";
    juce::String vst3Path       = "~/Library/Audio/Plug-Ins/VST3";
    juce::String auPath         = "~/Library/Audio/Plug-Ins/Components";
    juce::String standalonePath = "/Applications";
    juce::String binPath        = "~/NOCTURN.sequencer/bin/NOCTURN.sequencer";
    juce::String stdoutPath     = "~/NOCTURN.sequencer/NOCTURN.sequencer.log";
    juce::String stderrPath     = "~/NOCTURN.sequencer/NOCTURN.sequencer-error.log";
    juce::String label          = "com.doerd.nocturnsequencer";
    int          vendorId       = protocol::kVendorId;
    int          productId      = protocol::kProductId;
    juce::String configPath     = "~/NOCTURN.sequencer/config/nocturn-midi.json";
};

struct DaemonLogFile
{
    juce::String name;
    juce::String createdAt;
    int64_t      sizeBytes = 0;
};

// Shared conversion helpers (identical to src/audio/drumEngine.ts & src/data/sequencerPresets.ts)
inline double midiToSeconds(int val, double minMs, double maxMs) noexcept
{
    const double norm = static_cast<double>(protocol::clampMidi7(val)) / 127.0;
    return (minMs + norm * norm * (maxMs - minMs)) / 1000.0;
}

inline double midiToCutoffHz(int val) noexcept
{
    const double norm = static_cast<double>(protocol::clampMidi7(val)) / 127.0;
    return 80.0 * std::pow(18000.0 / 80.0, norm);
}

inline double midiToPitchSemitones(int val) noexcept
{
    const int c = protocol::clampMidi7(val);
    return (c <= 64) ? (static_cast<double>(c - 64) * 12.0 / 64.0)
                     : (static_cast<double>(c - 64) * 12.0 / 63.0);
}

inline double midiToPitchRatio(int val) noexcept
{
    return std::pow(2.0, midiToPitchSemitones(val) / 12.0);
}

inline juce::String formatHexByte(int n)
{
    return "0x" + juce::String::toHexString(n & 0xFF).toUpperCase().paddedLeft('0', 2);
}

inline juce::String formatHexWord(int n)
{
    return "0x" + juce::String::toHexString(n & 0xFFFF).toUpperCase().paddedLeft('0', 4);
}

} // namespace nocturn
