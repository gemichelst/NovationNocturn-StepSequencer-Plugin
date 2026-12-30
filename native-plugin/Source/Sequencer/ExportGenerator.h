#pragma once

#include <JuceHeader.h>
#include <array>
#include "SequencerTypes.h"
#include "../DSP/DrumEngine.h"

namespace nocturn
{

/**
 * Generates DAW drag-and-drop SMF Format 0 MIDI clips and 2-pass loop-optimized
 * 16-bit stereo WAV stems (master mix or individual K1-K8 lane).
 */
class ExportGenerator
{
public:
    static bool buildMidiClip(const std::array<SampleTrack, 8>& tracks,
                              double bpm,
                              int swingPct,
                              int globalChannelOneIdx,
                              bool perLaneChannels,
                              const juce::File& outFile);

    static bool renderLoopOptimizedWav(DrumEngine& engine,
                                       const std::array<SampleTrack, 8>& tracks,
                                       double bpm,
                                       int swingPct,
                                       int stemTrackIndex, // -1 = Master, 0..7 = K1..K8
                                       double sampleRate,
                                       const juce::File& outFile);
};

} // namespace nocturn
