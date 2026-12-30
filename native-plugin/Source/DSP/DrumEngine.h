#pragma once

#include <JuceHeader.h>
#include <array>
#include <memory>
#include <vector>
#include "../Sequencer/SequencerTypes.h"

namespace nocturn
{

/**
 * Sample-accurate C++ DSP port of src/audio/drumEngine.ts:
 * - 8 built-in TR drum synth voices (kick, snare, closedHat, openHat, clap, lowTom, rim, fmPerc)
 * - Per-track custom sample playback (WAV, AIFF, MP3, OGG, FLAC via juce::AudioFormatManager)
 * - Per-voice 1-pole/SVF lowpass filter (80Hz..18kHz, Q=2.0 when <110 else 0.7) + ADSR amp envelope
 * - Stereo reverb (1.7s IR decay 2.4), dotted-8th feedback delay (fb 0.38, LP 3200Hz), bus compressor (-10dB, 4:1)
 */
class DrumEngine
{
public:
    DrumEngine();

    void prepare(double sampleRate, int maxBlockSize);
    void reset();

    void setMasterVolume(float norm);   // 0..1.2
    void setFxReturn(float norm);       // 0..1.2
    void setBpm(double bpm);

    bool loadCustomSample(int trackIndex, const juce::File& file, juce::String& outName, juce::String& outError);
    void clearCustomSample(int trackIndex);

    // Call from audio thread with sample offset inside current block
    void trigger(const SampleTrack& track, int sampleOffset, int stepVelocity = 100);

    // Render stereo output buffer (adds/writes into buffer)
    void process(juce::AudioBuffer<float>& outputBuffer, int numSamples);

    // Multi-output rendering: Main stereo (0-1), optional 8 stereo aux buses (trackIdx*2 + 2..3), optional FX return stereo (18..19)
    void processMultiOut(juce::AudioBuffer<float>& mainBus,
                         std::array<juce::AudioBuffer<float>*, 8> auxBuses,
                         juce::AudioBuffer<float>* fxReturnBus,
                         int numSamples);

    // Render 2 full passes offline (warms up reverb/delay in pass 1, extracts pass 2 seamless loop)
    bool renderOfflineLoop(const std::array<SampleTrack, 8>& tracks,
                           double bpm,
                           int swingPct,
                           int stemTrackIndex, // -1 = Master mix, 0..7 = individual stem
                           double sampleRate,
                           juce::AudioBuffer<float>& outLoop);

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept { z1 = z2 = 0.0f; }
        void setLowpass(double sr, double freqHz, double q) noexcept;
        void setHighpass(double sr, double freqHz, double q) noexcept;
        void setBandpass(double sr, double freqHz, double q) noexcept;

        inline float process(float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    struct CustomSampleBuffer
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 44100.0;
    };

    struct Voice
    {
        bool           active = false;
        int            trackIndex = 0;
        SynthVoiceKind kind = SynthVoiceKind::Kick;
        int            delaySamples = 0;
        int            ageSamples = 0;
        int            totalSamples = 0;

        float  volGain = 0.8f;
        float  panL = 0.7071f;
        float  panR = 0.7071f;
        float  driveAmt = 0.0f;    // 0..1 soft-clip saturation (MIDI 0..63)
        float  crushAmt = 0.0f;    // 0..1 bitcrush / s&h (MIDI 64..127)
        float  crushHold = 0.0f;
        int    crushCounter = 0;
        float  reverbSend = 0.0f;
        float  delaySend = 0.0f;
        double atkSec = 0.001;
        double decSec = 0.1;
        float  susLvl = 0.0001f;
        double relSec = 0.1;
        double pitchRatio = 1.0;
        OutputRoute outputRoute = OutputRoute::Main;

        double phase1 = 0.0;
        double phase2 = 0.0;
        double phase3 = 0.0;
        int    noisePos = 0;

        Biquad voiceLp;
        Biquad auxHp;
        Biquad auxBp;

        std::shared_ptr<const CustomSampleBuffer> customSample;
        double sampleCursor = 0.0;
        double sampleStep   = 1.0;

        float computeEnv(double tSec) const noexcept;
    };

    static constexpr int kMaxVoices = 32;

    double sampleRate_ = 44100.0;
    std::array<Voice, kMaxVoices> voices_ {};
    std::vector<float> noiseBuffer_;
    uint32_t rngState_ = 0x1235000Au;

    std::array<std::shared_ptr<const CustomSampleBuffer>, 8> customSamples_ {};
    juce::SpinLock sampleLock_;

    juce::AudioFormatManager formatManager_;

    // Send & master bus
    juce::AudioBuffer<float> dryBus_;
    juce::AudioBuffer<float> revBus_;
    juce::AudioBuffer<float> dlyBus_;

    float masterGainTarget_ = 0.85f;
    float masterGain_       = 0.85f;
    float fxReturnTarget_   = 0.72f;
    float fxReturn_         = 0.72f;

    double bpm_             = 124.0;
    double delayTimeTarget_ = 0.36;
    double delayTime_       = 0.36;

    // Delay line (up to 2.0s)
    std::vector<float> delayLineL_;
    std::vector<float> delayLineR_;
    int delayWritePos_ = 0;
    Biquad delayLpL_, delayLpR_;

    // Reverb (JUCE Convolution with procedural stereo IR matching 1.7s / 2.4 decay)
    juce::dsp::Convolution reverb_;
    juce::dsp::Compressor<float> compressor_;
    bool dspPrepared_ = false;

    inline float nextNoise() noexcept
    {
        // Fast xorshift32 PRNG (RT-safe)
        uint32_t x = rngState_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rngState_ = x;
        return static_cast<float>(static_cast<int32_t>(x)) * (1.0f / 2147483648.0f);
    }
};

} // namespace nocturn
