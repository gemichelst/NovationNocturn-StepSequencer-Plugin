#include "ExportGenerator.h"
#include <algorithm>
#include <cmath>

namespace nocturn
{

bool ExportGenerator::buildMidiClip(const std::array<SampleTrack, 8>& tracks,
                                    double bpm,
                                    int swingPct,
                                    int globalChannelOneIdx,
                                    bool perLaneChannels,
                                    const juce::File& outFile)
{
    constexpr int kPpq = 480;
    const double safeBpm = juce::jlimit(20.0, 400.0, bpm);
    const double swingRatio = juce::jlimit(0, 65, swingPct) / 100.0;
    const int loopSteps = computeTracksLoopSteps(tracks);
    const int sixteenthTicks = kPpq / 4; // 120 ticks
    const int noteLenTicks = 96;         // crisp drum gate

    juce::MidiMessageSequence seq;
    seq.addEvent(juce::MidiMessage::tempoMetaEvent(static_cast<int>(std::llround(60000000.0 / safeBpm))), 0.0);
    seq.addEvent(juce::MidiMessage::textMetaEvent(0x03, "NOCTURN.sequencer Pattern"), 0.0);

    for (int step = 0; step < loopSteps; ++step)
    {
        const bool isOdd = (step & 1) != 0;
        const int pairIdx = step / 2;
        const double startTicks = static_cast<double>(pairIdx) * (sixteenthTicks * 2)
                                + (isOdd ? (sixteenthTicks * (1.0 + swingRatio * 0.5)) : 0.0);

        for (int ti = 0; ti < 8; ++ti)
        {
            const auto& t = tracks[static_cast<size_t>(ti)];
            if (t.muted) continue;
            const int localIdx = step % std::max(1, t.lengthInt());
            if (!t.steps[static_cast<size_t>(localIdx)]) continue;

            const int ch = perLaneChannels ? (ti + 1) : protocol::clampChannel(globalChannelOneIdx);
            const int note = protocol::clampMidi7(t.midiNote);
            const int vel = juce::jlimit(1, 127, t.velocities[static_cast<size_t>(localIdx)]);

            seq.addEvent(juce::MidiMessage::noteOn(ch, note, static_cast<juce::uint8>(vel)), startTicks);
            seq.addEvent(juce::MidiMessage::noteOff(ch, note, static_cast<juce::uint8>(0)), startTicks + noteLenTicks);
        }
    }

    const double loopEndTick = static_cast<double>(loopSteps * sixteenthTicks);
    seq.addEvent(juce::MidiMessage::endOfTrack(), loopEndTick);
    seq.updateMatchedPairs();
    seq.sort();

    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(kPpq);
    midiFile.addTrack(seq);

    if (outFile.existsAsFile())
        outFile.deleteFile();
    outFile.getParentDirectory().createDirectory();

    juce::FileOutputStream stream(outFile);
    if (!stream.openedOk())
        return false;

    return midiFile.writeTo(stream, 0); // SMF Format 0
}

bool ExportGenerator::renderLoopOptimizedWav(DrumEngine& engine,
                                             const std::array<SampleTrack, 8>& tracks,
                                             double bpm,
                                             int swingPct,
                                             int stemTrackIndex,
                                             double sampleRate,
                                             const juce::File& outFile)
{
    const double sr = sampleRate > 8000.0 ? sampleRate : 44100.0;
    juce::AudioBuffer<float> loopBuf;
    if (!engine.renderOfflineLoop(tracks, bpm, swingPct, stemTrackIndex, sr, loopBuf))
        return false;

    if (outFile.existsAsFile())
        outFile.deleteFile();
    outFile.getParentDirectory().createDirectory();

    std::unique_ptr<juce::FileOutputStream> stream(outFile.createOutputStream());
    if (!stream || !stream->openedOk())
        return false;

    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wavFormat.createWriterFor(stream.get(), sr, 2, 16, {}, 0));
    if (!writer)
        return false;

    stream.release(); // writer owns the stream now
    return writer->writeFromAudioSampleBuffer(loopBuf, 0, loopBuf.getNumSamples());
}

} // namespace nocturn
