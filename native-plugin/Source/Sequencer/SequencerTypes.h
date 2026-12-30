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
    // Bank 2 drum-shaping attributes
    Pan,
    Resonance,
    Drive,
    StartOffset,
    Count
};

constexpr int kNumKnobAttributes = static_cast<int>(KnobAttribute::Count); // 13

enum class KnobBank : int
{
    Bank1 = 1,
    Bank2 = 2
};

enum class LedRingMode : int
{
    MinMax = 0,
    CenterZero,
    SingleDot
};

enum class EncoderMode : int
{
    Raw = 0,       // Relative delta mode (zero value jumps, default)
    Accumulate     // Absolute 0..127 mode
};

enum class TransportBackend : int
{
    Auto = 0,
    DirectUsb,
    AutocrapMidi,
    Osc
};

enum class OutputRoute : int
{
    Main = 0,
    Aux,
    Both
};

struct KnobAttributeMeta
{
    KnobAttribute key;
    const char*   id;
    const char*   label;
    const char*   shortLabel;
    const char*   unit;
    const char*   description;
    KnobBank      bank;
    int           defaultValue;
    LedRingMode   ringMode;
    juce::String  formatValue(float midiVal) const;
};

const std::array<KnobAttributeMeta, kNumKnobAttributes>& getKnobAttributes();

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
    // Bank 1: VOL, PCH (64=0st), ATK, DEC, SUS, REL, FLT, REV, DLY
    // Bank 2: PAN (64=C), RES (24), DRV (0), STR (0)
    std::array<float, kNumKnobAttributes> values {
        112.0f, 64.0f, 0.0f, 44.0f, 0.0f, 28.0f, 118.0f, 6.0f, 0.0f,
        64.0f,  24.0f, 0.0f, 0.0f
    };

    int   get(KnobAttribute attr) const noexcept { return protocol::clampMidi7(static_cast<int>(std::round(values[static_cast<size_t>(attr)]))); }
    float getFloat(KnobAttribute attr) const noexcept { return juce::jlimit(0.0f, 127.0f, values[static_cast<size_t>(attr)]); }
    void  set(KnobAttribute attr, int v) noexcept { values[static_cast<size_t>(attr)] = static_cast<float>(protocol::clampMidi7(v)); }
    void  setFloat(KnobAttribute attr, float v) noexcept { values[static_cast<size_t>(attr)] = juce::jlimit(0.0f, 127.0f, v); }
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
    int                              midiNote = 36; // GM C1..G1 (36..43)
    OutputRoute                      outputRoute = OutputRoute::Main;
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
        int                  midiNote = 36;
        OutputRoute          outputRoute = OutputRoute::Main;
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
    LedChaseMode     mode                    = LedChaseMode::GlowTrail;
    int              gatePercent             = 65;   // 15..95
    bool             autoSelectOnKnobTurn    = true;
    bool             syncOnEveryEvent        = true;
    int              midiOutChannel          = protocol::kDefaultChannelOneIdx; // 1..16
    bool             autoDetectChannel       = true;
    int              ledOnValue              = 127;  // 127 or 1
    int              paceMs                  = 2;    // 0..8
    bool             beatRingPulse           = true; // CC 80 quarter-note pulse
    EncoderMode      encoderMode             = EncoderMode::Raw;
    TransportBackend transportBackend        = TransportBackend::Auto;
    bool             midiNoteOutEnabled      = true;
    bool             midiNotePerLaneChannels = false;
    int              midiNoteGlobalChannel   = 10;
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
inline double midiToSeconds(double val, double minMs, double maxMs) noexcept
{
    const double norm = juce::jlimit(0.0, 127.0, val) / 127.0;
    return (minMs + norm * norm * (maxMs - minMs)) / 1000.0;
}

inline double midiToCutoffHz(double val) noexcept
{
    const double norm = juce::jlimit(0.0, 127.0, val) / 127.0;
    return 80.0 * std::pow(18000.0 / 80.0, norm);
}

inline double midiToPitchSemitones(double val) noexcept
{
    const double c = juce::jlimit(0.0, 127.0, val);
    return (c <= 64.0) ? ((c - 64.0) * 12.0 / 64.0)
                       : ((c - 64.0) * 12.0 / 63.0);
}

inline double midiToPitchRatio(double val) noexcept
{
    return std::pow(2.0, midiToPitchSemitones(val) / 12.0);
}

inline double midiToPan(double val) noexcept
{
    const double c = juce::jlimit(0.0, 127.0, val);
    return (c <= 64.0) ? ((c - 64.0) / 64.0) : ((c - 64.0) / 63.0);
}

inline double midiToResonanceQ(double val) noexcept
{
    const double norm = juce::jlimit(0.0, 127.0, val) / 127.0;
    return 0.7 + norm * norm * 17.3; // Q 0.7 .. 18.0
}

inline double midiToStartOffset(double val) noexcept
{
    return (juce::jlimit(0.0, 127.0, val) / 127.0) * 0.90; // 0 .. 90%
}

inline juce::String formatMidiNoteName(int note)
{
    static const char* kNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int n = protocol::clampMidi7(note);
    const int octave = (n / 12) - 2; // 36 = C1
    return juce::String(kNames[n % 12]) + juce::String(octave) + " (" + juce::String(n) + ")";
}

inline int computeGcd(int a, int b) noexcept
{
    a = std::abs(a);
    b = std::abs(b);
    while (b != 0)
    {
        const int t = b;
        b = a % b;
        a = t;
    }
    return a > 0 ? a : 1;
}

inline int computeLcm(int a, int b) noexcept
{
    if (a <= 0 || b <= 0) return 16;
    return (a / computeGcd(a, b)) * b;
}

inline int computeTracksLoopSteps(const std::array<SampleTrack, 8>& tracks) noexcept
{
    int lcm = 16;
    for (const auto& t : tracks)
        lcm = computeLcm(lcm, std::max(1, t.lengthInt()));
    return juce::jlimit(16, 256, lcm);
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
