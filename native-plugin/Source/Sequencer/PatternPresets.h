#pragma once

#include "SequencerTypes.h"
#include <cmath>

namespace nocturn
{

inline juce::String KnobAttributeMeta::formatValue(float midiVal) const
{
    const double clamped = juce::jlimit(0.0, 127.0, static_cast<double>(midiVal));
    const double norm = clamped / 127.0;
    switch (key)
    {
        case KnobAttribute::Volume:
        case KnobAttribute::Sustain:
        case KnobAttribute::Reverb:
        case KnobAttribute::Delay:
            return juce::String(static_cast<int>(std::round(norm * 100.0))) + "%";
        case KnobAttribute::Pitch:
        {
            if (std::abs(clamped - 64.0) < 0.05)
                return "0 st";
            const double st = midiToPitchSemitones(clamped);
            const double rounded = std::round(st);
            const juce::String sign = st > 0.0 ? "+" : "";
            if (std::abs(st - rounded) < 0.05)
                return sign + juce::String(static_cast<int>(rounded)) + " st";
            return sign + juce::String(st, 1) + " st";
        }
        case KnobAttribute::Attack:
            return juce::String(static_cast<int>(std::round(1.0 + norm * norm * 499.0))) + "ms";
        case KnobAttribute::Decay:
            return juce::String(static_cast<int>(std::round(15.0 + norm * norm * 1485.0))) + "ms";
        case KnobAttribute::Release:
            return juce::String(static_cast<int>(std::round(15.0 + norm * norm * 1985.0))) + "ms";
        case KnobAttribute::Filter:
        {
            const double hz = midiToCutoffHz(clamped);
            if (hz >= 1000.0)
                return juce::String(hz / 1000.0, 1) + "kHz";
            return juce::String(static_cast<int>(std::round(hz))) + "Hz";
        }
        case KnobAttribute::Pan:
        {
            if (std::abs(clamped - 64.0) < 0.5)
                return "C";
            const int pct = static_cast<int>(std::round(std::abs(midiToPan(clamped)) * 100.0));
            return (clamped < 64.0 ? "L" : "R") + juce::String(pct);
        }
        case KnobAttribute::Resonance:
            return "Q " + juce::String(midiToResonanceQ(clamped), 1);
        case KnobAttribute::Drive:
        {
            if (clamped < 1.0) return "Clean";
            if (clamped <= 63.0)
                return "Sat " + juce::String(static_cast<int>(std::round((clamped / 63.0) * 100.0))) + "%";
            return "Crsh " + juce::String(static_cast<int>(std::round(((clamped - 63.0) / 64.0) * 100.0))) + "%";
        }
        case KnobAttribute::StartOffset:
            return juce::String(static_cast<int>(std::round(midiToStartOffset(clamped) * 100.0))) + "%";
        case KnobAttribute::Count:
            break;
    }
    return {};
}

inline const std::array<KnobAttributeMeta, kNumKnobAttributes>& getKnobAttributes()
{
    static const std::array<KnobAttributeMeta, kNumKnobAttributes> kAttrs {{
        // Bank 1 (9 attributes)
        { KnobAttribute::Volume,      "volume",      "Volume",        "VOL", "%",  "Sample output level before master bus.",                      KnobBank::Bank1, 112, LedRingMode::MinMax },
        { KnobAttribute::Pitch,       "pitch",       "Sample Pitch",  "PCH", "st", "Transpose sample pitch (-12 to +12 semitones).",              KnobBank::Bank1,  64, LedRingMode::CenterZero },
        { KnobAttribute::Attack,      "attack",      "ADSR Attack",   "ATK", "ms", "Envelope rise time from trigger to peak.",                    KnobBank::Bank1,   0, LedRingMode::MinMax },
        { KnobAttribute::Decay,       "decay",       "ADSR Decay",    "DEC", "ms", "Time from peak down to sustain level.",                       KnobBank::Bank1,  44, LedRingMode::MinMax },
        { KnobAttribute::Sustain,     "sustain",     "ADSR Sustain",  "SUS", "%",  "Held envelope level after decay.",                            KnobBank::Bank1,   0, LedRingMode::MinMax },
        { KnobAttribute::Release,     "release",     "ADSR Release",  "REL", "ms", "Tail fade-out after envelope hold.",                          KnobBank::Bank1,  28, LedRingMode::MinMax },
        { KnobAttribute::Filter,      "filter",      "Filter Cutoff", "FLT", "Hz", "Low-pass filter cutoff frequency.",                           KnobBank::Bank1, 118, LedRingMode::MinMax },
        { KnobAttribute::Reverb,      "reverb",      "FX Reverb",     "REV", "%",  "Send amount to stereo studio reverb.",                        KnobBank::Bank1,   6, LedRingMode::MinMax },
        { KnobAttribute::Delay,       "delay",       "FX Delay",      "DLY", "%",  "Send amount to tempo-synced delay.",                          KnobBank::Bank1,   0, LedRingMode::MinMax },
        // Bank 2 (4 drum-shaping attributes)
        { KnobAttribute::Pan,         "pan",         "Stereo Pan",    "PAN", "",   "Stereo placement from 100% L to 100% R (center default).",      KnobBank::Bank2,  64, LedRingMode::CenterZero },
        { KnobAttribute::Resonance,   "resonance",   "Filter Res",    "RES", "Q",  "Low-pass filter resonance (Q 0.7 to 18.0).",                  KnobBank::Bank2,  24, LedRingMode::MinMax },
        { KnobAttribute::Drive,       "drive",       "Drive / Crush", "DRV", "%",  "Soft-clip saturation (0-63) into lo-fi bitcrush (64-127).",   KnobBank::Bank2,   0, LedRingMode::MinMax },
        { KnobAttribute::StartOffset, "startOffset", "Sample Start",  "STR", "%",  "Sample start offset (0-90%) for transient shaping & chops.",  KnobBank::Bank2,   0, LedRingMode::MinMax },
    }};
    return kAttrs;
}

inline std::vector<int> getAttributeIndicesForBank(KnobBank bank)
{
    std::vector<int> indices;
    const auto& attrs = getKnobAttributes();
    for (int i = 0; i < kNumKnobAttributes; ++i)
    {
        if (attrs[static_cast<size_t>(i)].bank == bank)
            indices.push_back(i);
    }
    return indices;
}

inline std::array<bool, 16> strToPattern(const char* str) noexcept
{
    std::array<bool, 16> out {};
    size_t idx = 0;
    for (const char* p = str; *p != '\0' && idx < 16; ++p)
    {
        if (*p == ' ' || *p == '\t') continue;
        out[idx++] = (*p == 'x' || *p == 'X' || *p == '1');
    }
    return out;
}

inline const std::array<PatternPreset, 5>& getPatternPresets()
{
    static const std::array<PatternPreset, 5> kPresets {{
        {
            "house", "House 4/4", 124, 12,
            {{
                strToPattern("x... x... x... x..."),
                strToPattern(".... x... .... x..."),
                strToPattern("..x. ..x. ..x. ..x."),
                strToPattern(".... ..x. .... ..x."),
                strToPattern(".... x... .... x..x"),
                strToPattern("...x ..x. .... .x.."),
                strToPattern("..x. .... .x.. ...."),
                strToPattern("x... ...x ..x. ...."),
            }}
        },
        {
            "boombap", "Boom-Bap", 92, 32,
            {{
                strToPattern("x... ..x. ..x. ...."),
                strToPattern(".... x... .... x..."),
                strToPattern("x.x. x.x. x.x. x.xx"),
                strToPattern(".... .... ..x. ...."),
                strToPattern(".... x... .... x..."),
                strToPattern(".... .... ...x ..x."),
                strToPattern("..x. .... .x.. ...."),
                strToPattern("x... .... .... ...."),
            }}
        },
        {
            "electro", "Electro 808", 128, 8,
            {{
                strToPattern("x..x ..x. .... x..."),
                strToPattern(".... x... .... x..."),
                strToPattern("xxxx xxxx xxxx xxxx"),
                strToPattern("..x. .... ..x. ...x"),
                strToPattern(".... x... ..x. x..x"),
                strToPattern(".x.. .... .x.. ...."),
                strToPattern("x... .x.. ..x. ...."),
                strToPattern("..x. ...x .x.. .x.."),
            }}
        },
        {
            "techno", "Minimal Techno", 132, 5,
            {{
                strToPattern("x... x... x... x..."),
                strToPattern(".... .... .... ...."),
                strToPattern("..x. ..x. ..x. ..x."),
                strToPattern("..x. ..x. ..x. .xx."),
                strToPattern(".... x... .... x..."),
                strToPattern("...x .... ..x. ...."),
                strToPattern("x..x ..x. .x.. ...x"),
                strToPattern(".x.. ...x .x.. ..x."),
            }}
        },
        {
            "empty", "Empty Pattern", 120, 0,
            {{
                strToPattern(".... .... .... ...."),
                strToPattern(".... .... .... ...."),
                strToPattern(".... .... .... ...."),
                strToPattern(".... .... .... ...."),
                strToPattern(".... .... .... ...."),
                strToPattern(".... .... .... ...."),
                strToPattern(".... .... .... ...."),
                strToPattern(".... .... .... ...."),
            }}
        }
    }};
    return kPresets;
}

inline std::array<bool, 64> expandTo64Steps(const bool* src, size_t srcLen, bool tileWhenExpanding = true) noexcept
{
    std::array<bool, 64> out {};
    const size_t len = srcLen > 0 ? srcLen : 1;
    for (size_t i = 0; i < 64; ++i)
    {
        if (i < srcLen)
            out[i] = src[i];
        else if (tileWhenExpanding && src != nullptr)
            out[i] = src[i % len];
        else
            out[i] = false;
    }
    return out;
}

inline std::array<int, 64> expandTo64Velocities(const int* src, size_t srcLen, const std::array<bool, 64>& steps64) noexcept
{
    std::array<int, 64> out {};
    for (size_t i = 0; i < 64; ++i)
    {
        if (src != nullptr && srcLen > 0)
        {
            const int raw = i < srcLen ? src[i] : src[i % srcLen];
            out[i] = juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity, raw);
        }
        else
        {
            out[i] = (steps64[i] && (i % 4 == 0)) ? 114 : protocol::kDefaultVelocity;
        }
    }
    return out;
}

inline std::array<SampleTrack, 8> createInitialTracks()
{
    const auto& house = getPatternPresets()[0].patterns;

    auto makeTrack = [&](int idx,
                         const char* name,
                         SynthVoiceKind kind,
                         uint32_t accentArgb,
                         const std::array<bool, 16>& base,
                         std::array<float, kNumKnobAttributes> p) -> SampleTrack
    {
        SampleTrack t;
        t.index = idx;
        t.name = name;
        t.voiceKind = kind;
        t.muted = false;
        t.stepLength = StepLength::Steps16;
        t.steps = expandTo64Steps(base.data(), 16, true);
        std::array<int, 16> vels {};
        for (size_t i = 0; i < 16; ++i)
            vels[i] = base[i] ? ((i % 4 == 0) ? 114 : 94) : protocol::kDefaultVelocity;
        t.velocities = expandTo64Velocities(vels.data(), 16, t.steps);
        t.params.values = p;
        t.midiNote = 36 + idx; // GM C1..G1
        t.outputRoute = OutputRoute::Main;
        t.accentColour = juce::Colour(accentArgb);
        return t;
    };

    return {{
        makeTrack(0, "Kick",       SynthVoiceKind::Kick,      0xFFF59E0B, house[0], { 112, 64, 0, 44,  0, 28, 118,  6,  0, 64, 24, 0, 0 }),
        makeTrack(1, "Snare",      SynthVoiceKind::Snare,     0xFFFB923C, house[1], {  96, 64, 0, 38,  0, 24, 108, 24,  8, 64, 24, 0, 0 }),
        makeTrack(2, "Closed Hat", SynthVoiceKind::ClosedHat, 0xFFFACC15, house[2], {  82, 64, 0, 18,  0, 12, 122, 14, 18, 64, 24, 0, 0 }),
        makeTrack(3, "Open Hat",   SynthVoiceKind::OpenHat,   0xFFEAB308, house[3], {  78, 64, 0, 58, 10, 42, 120, 22, 24, 64, 24, 0, 0 }),
        makeTrack(4, "Clap",       SynthVoiceKind::Clap,      0xFFF97316, house[4], {  90, 64, 2, 40,  0, 30, 104, 34, 14, 64, 24, 0, 0 }),
        makeTrack(5, "Low Tom",    SynthVoiceKind::LowTom,    0xFFFB7185, house[5], {  88, 64, 0, 52,  0, 36,  86, 20, 12, 64, 24, 0, 0 }),
        makeTrack(6, "Rimshot",    SynthVoiceKind::Rim,       0xFF38BDF8, house[6], {  84, 64, 0, 22,  0, 14, 112, 28, 32, 64, 24, 0, 0 }),
        makeTrack(7, "FM Perc",    SynthVoiceKind::FmPerc,    0xFF34D399, house[7], {  76, 64, 0, 34,  6, 26, 100, 36, 42, 64, 24, 0, 0 }),
    }};
}

} // namespace nocturn
