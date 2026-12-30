#include "DrumEngine.h"
#include <cmath>
#include <algorithm>

namespace nocturn
{

static constexpr double kTwoPi = 6.28318530717958647692;

void DrumEngine::Biquad::setLowpass(double sr, double freqHz, double q) noexcept
{
    freqHz = juce::jlimit(20.0, sr * 0.45, freqHz);
    q = juce::jmax(0.1, q);
    const double w0 = kTwoPi * freqHz / sr;
    const double cosW0 = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = static_cast<float>(((1.0 - cosW0) * 0.5) / a0);
    b1 = static_cast<float>((1.0 - cosW0) / a0);
    b2 = b0;
    a1 = static_cast<float>((-2.0 * cosW0) / a0);
    a2 = static_cast<float>((1.0 - alpha) / a0);
}

void DrumEngine::Biquad::setHighpass(double sr, double freqHz, double q) noexcept
{
    freqHz = juce::jlimit(20.0, sr * 0.45, freqHz);
    q = juce::jmax(0.1, q);
    const double w0 = kTwoPi * freqHz / sr;
    const double cosW0 = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = static_cast<float>(((1.0 + cosW0) * 0.5) / a0);
    b1 = static_cast<float>(-(1.0 + cosW0) / a0);
    b2 = b0;
    a1 = static_cast<float>((-2.0 * cosW0) / a0);
    a2 = static_cast<float>((1.0 - alpha) / a0);
}

void DrumEngine::Biquad::setBandpass(double sr, double freqHz, double q) noexcept
{
    freqHz = juce::jlimit(20.0, sr * 0.45, freqHz);
    q = juce::jmax(0.1, q);
    const double w0 = kTwoPi * freqHz / sr;
    const double cosW0 = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = static_cast<float>(alpha / a0);
    b1 = 0.0f;
    b2 = -b0;
    a1 = static_cast<float>((-2.0 * cosW0) / a0);
    a2 = static_cast<float>((1.0 - alpha) / a0);
}

float DrumEngine::Voice::computeEnv(double tSec) const noexcept
{
    if (tSec < 0.0) return 0.0f;
    const double atk = std::max(0.0005, atkSec);
    const double dec = std::max(0.005, decSec);
    const double rel = std::max(0.005, relSec);

    if (tSec < atk)
        return static_cast<float>(volGain * (tSec / atk));
    if (tSec < atk + dec)
    {
        const double p = (tSec - atk) / dec;
        const double lvl = std::pow(std::max(0.0001, static_cast<double>(susLvl)), p);
        return static_cast<float>(volGain * lvl);
    }
    const double rT = tSec - (atk + dec);
    if (rT < rel)
    {
        const double startLvl = std::max(0.0001, static_cast<double>(susLvl));
        const double p = rT / rel;
        return static_cast<float>(volGain * startLvl * std::pow(0.0001 / startLvl, p));
    }
    return 0.0f;
}

DrumEngine::DrumEngine()
{
    formatManager_.registerBasicFormats();
}

void DrumEngine::prepare(double sampleRate, int maxBlockSize)
{
    sampleRate_ = sampleRate > 8000.0 ? sampleRate : 44100.0;
    const int safeBlock = std::max(64, maxBlockSize);

    dryBus_.setSize(2, safeBlock);
    revBus_.setSize(2, safeBlock);
    dlyBus_.setSize(2, safeBlock);

    // 1.5s deterministic white noise buffer
    noiseBuffer_.resize(static_cast<size_t>(sampleRate_ * 1.5));
    for (auto& s : noiseBuffer_)
        s = nextNoise();

    // 2.0s stereo delay line
    const size_t delayCap = static_cast<size_t>(sampleRate_ * 2.0) + 4;
    delayLineL_.assign(delayCap, 0.0f);
    delayLineR_.assign(delayCap, 0.0f);
    delayWritePos_ = 0;
    delayLpL_.setLowpass(sampleRate_, 3200.0, 0.707);
    delayLpR_.setLowpass(sampleRate_, 3200.0, 0.707);
    delayLpL_.reset();
    delayLpR_.reset();
    setBpm(bpm_);
    delayTime_ = delayTimeTarget_;

    // Procedural stereo impulse response matching src/audio/drumEngine.ts (1.7s, decay 2.4)
    const int irLen = static_cast<int>(sampleRate_ * 1.7);
    juce::AudioBuffer<float> ir(2, irLen);
    for (int ch = 0; ch < 2; ++ch)
    {
        float* d = ir.getWritePointer(ch);
        for (int i = 0; i < irLen; ++i)
        {
            const float env = std::pow(1.0f - static_cast<float>(i) / static_cast<float>(irLen), 2.4f);
            d[i] = nextNoise() * env * 0.35f;
        }
    }

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate_;
    spec.maximumBlockSize = static_cast<juce::uint32>(safeBlock);
    spec.numChannels = 2;

    reverb_.reset();
    reverb_.loadImpulseResponse(std::move(ir), sampleRate_,
                                juce::dsp::Convolution::Stereo::yes,
                                juce::dsp::Convolution::Trim::no,
                                juce::dsp::Convolution::Normalise::yes);
    reverb_.prepare(spec);

    // Master bus compressor matching Web Audio DynamicsCompressorNode
    compressor_.prepare(spec);
    compressor_.setThreshold(-10.0f);
    compressor_.setRatio(4.0f);
    compressor_.setAttack(4.0f);
    compressor_.setRelease(140.0f);

    reset();
    dspPrepared_ = true;
}

void DrumEngine::reset()
{
    for (auto& v : voices_)
        v.active = false;
    std::fill(delayLineL_.begin(), delayLineL_.end(), 0.0f);
    std::fill(delayLineR_.begin(), delayLineR_.end(), 0.0f);
    delayWritePos_ = 0;
    delayLpL_.reset();
    delayLpR_.reset();
    if (dspPrepared_)
    {
        reverb_.reset();
        compressor_.reset();
    }
}

void DrumEngine::setMasterVolume(float norm)
{
    masterGainTarget_ = juce::jlimit(0.0f, 1.2f, norm);
}

void DrumEngine::setFxReturn(float norm)
{
    fxReturnTarget_ = juce::jlimit(0.0f, 1.2f, norm * 1.1f);
}

void DrumEngine::setBpm(double bpm)
{
    bpm_ = std::max(40.0, bpm);
    // Dotted 8th note delay
    delayTimeTarget_ = std::min(1.8, (60.0 / bpm_) * 0.75);
}

bool DrumEngine::loadCustomSample(int trackIndex, const juce::File& file, juce::String& outName, juce::String& outError)
{
    if (trackIndex < 0 || trackIndex >= 8)
    {
        outError = "Invalid track index.";
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager_.createReaderFor(file));
    if (!reader)
    {
        outError = "Could not decode audio file \"" + file.getFileName() + "\". Please use WAV, AIFF, MP3, or OGG.";
        return false;
    }

    const int numSamples = static_cast<int>(std::min<int64_t>(reader->lengthInSamples, static_cast<int64_t>(sampleRate_ * 30.0)));
    const int numCh = std::min(2, static_cast<int>(reader->numChannels));
    auto sample = std::make_shared<CustomSampleBuffer>();
    sample->sampleRate = reader->sampleRate;
    sample->buffer.setSize(numCh, std::max(1, numSamples));
    reader->read(&sample->buffer, 0, numSamples, 0, true, numCh > 1);

    {
        const juce::SpinLock::ScopedLockType lock(sampleLock_);
        customSamples_[static_cast<size_t>(trackIndex)] = sample;
    }

    outName = file.getFileName();
    return true;
}

void DrumEngine::clearCustomSample(int trackIndex)
{
    if (trackIndex < 0 || trackIndex >= 8) return;
    const juce::SpinLock::ScopedLockType lock(sampleLock_);
    customSamples_[static_cast<size_t>(trackIndex)].reset();
}

void DrumEngine::trigger(const SampleTrack& track, int sampleOffset, int stepVelocity)
{
    const float vol     = track.params.getFloat(KnobAttribute::Volume);
    const float pitch   = track.params.getFloat(KnobAttribute::Pitch);
    const float attack  = track.params.getFloat(KnobAttribute::Attack);
    const float decay   = track.params.getFloat(KnobAttribute::Decay);
    const float sustain = track.params.getFloat(KnobAttribute::Sustain);
    const float release = track.params.getFloat(KnobAttribute::Release);
    const float filter  = track.params.getFloat(KnobAttribute::Filter);
    const float reverb  = track.params.getFloat(KnobAttribute::Reverb);
    const float delay   = track.params.getFloat(KnobAttribute::Delay);
    const float panVal  = track.params.getFloat(KnobAttribute::Pan);
    const float resVal  = track.params.getFloat(KnobAttribute::Resonance);
    const float drvVal  = track.params.getFloat(KnobAttribute::Drive);
    const float strVal  = track.params.getFloat(KnobAttribute::StartOffset);

    const float velNorm = juce::jlimit(0.08f, 1.0f, static_cast<float>(stepVelocity) / 127.0f);
    const float volGain = std::min(1.1f, (vol / 127.0f) * 0.9f * velNorm);
    if (volGain <= 0.001f) return;

    // Pick free voice or steal oldest voice
    Voice* slot = &voices_[0];
    for (auto& v : voices_)
    {
        if (!v.active)
        {
            slot = &v;
            break;
        }
        if (v.ageSamples > slot->ageSamples)
            slot = &v;
    }

    Voice& v = *slot;
    v.active = true;
    v.trackIndex = track.index;
    v.kind = track.voiceKind;
    v.outputRoute = track.outputRoute;
    v.delaySamples = std::max(0, sampleOffset);
    v.ageSamples = 0;

    v.atkSec = midiToSeconds(attack, 1.0, 500.0);
    v.decSec = midiToSeconds(decay, 15.0, 1500.0);
    v.susLvl = std::max(0.0001f, (sustain / 127.0f) * 0.85f);
    v.relSec = midiToSeconds(release, 15.0, 2000.0);
    v.volGain = volGain;

    // Equal-power stereo pan from midiToPan (-1..+1)
    const double pan = midiToPan(panVal);
    const double panAngle = (pan + 1.0) * 0.25 * 3.14159265358979323846;
    v.panL = static_cast<float>(std::cos(panAngle));
    v.panR = static_cast<float>(std::sin(panAngle));

    // Drive (0..63 soft-clip saturation) and lo-fi bitcrush / sample-rate reduction (64..127)
    if (drvVal <= 63.0f)
    {
        v.driveAmt = drvVal / 63.0f;
        v.crushAmt = 0.0f;
    }
    else
    {
        v.driveAmt = 1.0f;
        v.crushAmt = juce::jlimit(0.0f, 1.0f, (drvVal - 63.0f) / 64.0f);
    }
    v.crushHold = 0.0f;
    v.crushCounter = 0;

    v.reverbSend = (reverb / 127.0f) * 0.85f;
    v.delaySend = (delay / 127.0f) * 0.75f;
    v.pitchRatio = midiToPitchRatio(pitch);

    v.phase1 = v.phase2 = v.phase3 = 0.0;
    v.noisePos = 0;

    const double cutoff = midiToCutoffHz(filter);
    const double q = midiToResonanceQ(resVal);
    v.voiceLp.setLowpass(sampleRate_, cutoff, q);
    v.voiceLp.reset();
    v.auxHp.reset();
    v.auxBp.reset();

    const double pr = v.pitchRatio;
    const double maxFreq = sampleRate_ * 0.45;
    switch (v.kind)
    {
        case SynthVoiceKind::Snare:
            v.auxHp.setHighpass(sampleRate_, std::min(maxFreq, 950.0 * pr), 0.707);
            break;
        case SynthVoiceKind::ClosedHat:
            v.auxHp.setHighpass(sampleRate_, std::min(maxFreq, 7200.0 * pr), 0.707);
            v.auxBp.setBandpass(sampleRate_, std::min(maxFreq, 9800.0 * pr), 0.8);
            break;
        case SynthVoiceKind::OpenHat:
            v.auxHp.setHighpass(sampleRate_, std::min(maxFreq, 5600.0 * pr), 0.707);
            v.auxBp.setBandpass(sampleRate_, std::min(maxFreq, 9800.0 * pr), 0.8);
            break;
        case SynthVoiceKind::Clap:
            v.auxBp.setBandpass(sampleRate_, std::min(maxFreq, 1350.0 * pr), 1.1);
            break;
        case SynthVoiceKind::Rim:
            v.auxBp.setBandpass(sampleRate_, std::min(maxFreq, 1600.0 * pr), 2.6);
            break;
        case SynthVoiceKind::Kick:
        case SynthVoiceKind::LowTom:
        case SynthVoiceKind::FmPerc:
            break;
    }

    std::shared_ptr<const CustomSampleBuffer> custom;
    {
        const juce::SpinLock::ScopedTryLockType lock(sampleLock_);
        if (lock.isLocked() && track.index >= 0 && track.index < 8)
            custom = customSamples_[static_cast<size_t>(track.index)];
    }

    const double startPct = midiToStartOffset(strVal); // 0..0.90
    v.customSample = custom;
    v.sampleCursor = custom ? (startPct * static_cast<double>(std::max(1, custom->buffer.getNumSamples() - 1))) : 0.0;
    v.sampleStep = custom ? ((custom->sampleRate / sampleRate_) * pr) : 1.0;

    // For synth voices, apply start offset to initial transient age skip
    if (!custom && startPct > 0.001)
    {
        const double maxSynthSkip = std::min(0.18, (v.decSec + v.relSec) * 0.45);
        v.ageSamples = static_cast<int>(startPct * maxSynthSkip * sampleRate_);
    }

    double totalSec = v.atkSec + v.decSec + v.relSec + 0.05;
    if (custom)
    {
        const double customDur = (static_cast<double>(custom->buffer.getNumSamples()) * (1.0 - startPct)
                                  / std::max(1.0, custom->sampleRate))
                                 / std::max(0.25, pr);
        totalSec = std::max(totalSec, customDur + 0.05);
    }
    v.totalSamples = v.ageSamples + static_cast<int>(totalSec * sampleRate_);
}

void DrumEngine::process(juce::AudioBuffer<float>& outputBuffer, int numSamples)
{
    std::array<juce::AudioBuffer<float>*, 8> noAux {};
    processMultiOut(outputBuffer, noAux, nullptr, numSamples);
}

void DrumEngine::processMultiOut(juce::AudioBuffer<float>& mainBus,
                                 std::array<juce::AudioBuffer<float>*, 8> auxBuses,
                                 juce::AudioBuffer<float>* fxReturnBus,
                                 int numSamples)
{
    if (!dspPrepared_ || numSamples <= 0) return;

    if (dryBus_.getNumSamples() < numSamples)
    {
        dryBus_.setSize(2, numSamples, false, false, true);
        revBus_.setSize(2, numSamples, false, false, true);
        dlyBus_.setSize(2, numSamples, false, false, true);
    }

    dryBus_.clear(0, numSamples);
    revBus_.clear(0, numSamples);
    dlyBus_.clear(0, numSamples);

    float* dryL = dryBus_.getWritePointer(0);
    float* dryR = dryBus_.getWritePointer(1);
    float* revL = revBus_.getWritePointer(0);
    float* revR = revBus_.getWritePointer(1);
    float* dlyL = dlyBus_.getWritePointer(0);
    float* dlyR = dlyBus_.getWritePointer(1);

    const bool hasAnyAux = std::any_of(auxBuses.begin(), auxBuses.end(), [](const juce::AudioBuffer<float>* b) { return b != nullptr; });
    const float invSr = 1.0f / static_cast<float>(sampleRate_);
    const size_t noiseLen = noiseBuffer_.size();

    for (auto& v : voices_)
    {
        if (!v.active) continue;

        juce::AudioBuffer<float>* auxBuf = (v.trackIndex >= 0 && v.trackIndex < 8)
            ? auxBuses[static_cast<size_t>(v.trackIndex)]
            : nullptr;
        const bool routeToAux = (auxBuf != nullptr) && (v.outputRoute == OutputRoute::Aux || v.outputRoute == OutputRoute::Both);
        const bool routeToMain = !hasAnyAux || auxBuf == nullptr || (v.outputRoute == OutputRoute::Main || v.outputRoute == OutputRoute::Both);

        float* auxL = routeToAux && auxBuf->getNumChannels() >= 1 ? auxBuf->getWritePointer(0) : nullptr;
        float* auxR = routeToAux && auxBuf->getNumChannels() >= 2 ? auxBuf->getWritePointer(1) : auxL;

        // Precompute drive gain & bitcrush parameters for this voice
        const float driveGain = 1.0f + v.driveAmt * 5.0f;
        const float driveNorm = (v.driveAmt > 0.001f) ? (1.0f / std::tanh(driveGain)) : 1.0f;
        const int crushHoldSamples = (v.crushAmt > 0.001f) ? (1 + static_cast<int>(v.crushAmt * 22.0f)) : 1;
        const float crushLevels = (v.crushAmt > 0.001f) ? std::pow(2.0f, 12.0f - v.crushAmt * 9.0f) : 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            if (v.delaySamples > 0)
            {
                --v.delaySamples;
                continue;
            }

            if (v.ageSamples >= v.totalSamples)
            {
                v.active = false;
                break;
            }

            const double t = static_cast<double>(v.ageSamples) * invSr;
            const float env = v.computeEnv(t);
            float sampleL = 0.0f;

            if (v.customSample)
            {
                const auto& buf = v.customSample->buffer;
                const int idx0 = static_cast<int>(v.sampleCursor);
                if (idx0 >= 0 && idx0 < buf.getNumSamples() - 1)
                {
                    const float frac = static_cast<float>(v.sampleCursor - idx0);
                    const float* s0 = buf.getReadPointer(0);
                    const float* s1 = buf.getNumChannels() > 1 ? buf.getReadPointer(1) : s0;
                    const float l = s0[idx0] + (s0[idx0 + 1] - s0[idx0]) * frac;
                    const float r = s1[idx0] + (s1[idx0 + 1] - s1[idx0]) * frac;
                    sampleL = 0.5f * (l + r);
                    v.sampleCursor += v.sampleStep;
                }
            }
            else
            {
                const float n = noiseLen > 0 ? noiseBuffer_[static_cast<size_t>(v.noisePos++) % noiseLen] : 0.0f;
                const double pr = v.pitchRatio;

                switch (v.kind)
                {
                    case SynthVoiceKind::Kick:
                    {
                        const double pitchSpan = std::min(0.16, v.decSec * 0.6 + 0.04);
                        const double pRatio = std::min(1.0, t / pitchSpan);
                        const double freq = (160.0 * std::pow(42.0 / 160.0, pRatio)) * pr;
                        v.phase1 += freq * invSr;
                        const float sub = static_cast<float>(std::sin(kTwoPi * v.phase1)) * 1.1f;

                        // Beater click
                        float click = 0.0f;
                        if (t < 0.025)
                        {
                            const double cFreq = (420.0 * std::pow(90.0 / 420.0, std::min(1.0, t / 0.018))) * pr;
                            v.phase2 += cFreq * invSr;
                            const double tri = 2.0 * std::abs(2.0 * (v.phase2 - std::floor(v.phase2 + 0.5))) - 1.0;
                            click = static_cast<float>(tri) * 0.35f * static_cast<float>(std::pow(0.001, t / 0.025));
                        }
                        sampleL = sub + click;
                        break;
                    }
                    case SynthVoiceKind::Snare:
                    {
                        const float sn = v.auxHp.process(n) * 0.85f;
                        float body = 0.0f;
                        if (t < std::min(0.25, static_cast<double>(v.totalSamples) * invSr))
                        {
                            const double bFreq = (210.0 * std::pow(125.0 / 210.0, std::min(1.0, t / 0.09))) * pr;
                            v.phase1 += bFreq * invSr;
                            const double tri = 2.0 * std::abs(2.0 * (v.phase1 - std::floor(v.phase1 + 0.5))) - 1.0;
                            body = static_cast<float>(tri) * 0.55f * static_cast<float>(std::pow(0.001, t / 0.25));
                        }
                        sampleL = sn + body;
                        break;
                    }
                    case SynthVoiceKind::ClosedHat:
                    case SynthVoiceKind::OpenHat:
                    {
                        sampleL = v.auxBp.process(v.auxHp.process(n)) * 1.35f;
                        break;
                    }
                    case SynthVoiceKind::Clap:
                    {
                        const double offsets[4] = { 0.0, 0.011, 0.022, 0.034 };
                        float burstEnv = 0.0f;
                        for (int b = 0; b < 4; ++b)
                        {
                            const double dt = t - offsets[b];
                            if (dt < 0.0) continue;
                            const double dur = (b == 3) ? 0.24 : 0.028;
                            if (dt < dur)
                            {
                                const float g = dt < 0.002 ? static_cast<float>(dt / 0.002)
                                                           : static_cast<float>(std::pow(0.001, dt / dur));
                                burstEnv += 0.65f * g;
                            }
                        }
                        sampleL = v.auxBp.process(n) * burstEnv * 1.8f;
                        break;
                    }
                    case SynthVoiceKind::LowTom:
                    {
                        const double freq = (150.0 * std::pow(76.0 / 150.0, std::min(1.0, t / 0.22))) * pr;
                        v.phase1 += freq * invSr;
                        sampleL = static_cast<float>(std::sin(kTwoPi * v.phase1));
                        break;
                    }
                    case SynthVoiceKind::Rim:
                    {
                        if (t < 0.12)
                        {
                            v.phase1 += (480.0 * pr) * invSr;
                            const float sq = (v.phase1 - std::floor(v.phase1)) < 0.5 ? 1.0f : -1.0f;
                            sampleL = v.auxBp.process(sq) * 1.6f;
                        }
                        break;
                    }
                    case SynthVoiceKind::FmPerc:
                    {
                        const double cFreq = (340.0 * std::pow(220.0 / 340.0, std::min(1.0, t / 0.14))) * pr;
                        const double modAmt = (280.0 * std::pow(10.0 / 280.0, std::min(1.0, t / 0.16))) * pr;
                        v.phase2 += (610.0 * pr) * invSr;
                        const double modVal = std::sin(kTwoPi * v.phase2) * modAmt;
                        v.phase1 += (cFreq + modVal) * invSr;
                        sampleL = static_cast<float>(std::sin(kTwoPi * v.phase1));
                        break;
                    }
                }
            }

            // Analog soft-clip drive (0..63)
            if (v.driveAmt > 0.001f)
                sampleL = std::tanh(sampleL * driveGain) * driveNorm;

            // Lo-fi sample-rate reduction + bitcrush (64..127)
            if (v.crushAmt > 0.001f)
            {
                if (v.crushCounter <= 0)
                {
                    v.crushHold = std::round(sampleL * crushLevels) / crushLevels;
                    v.crushCounter = crushHoldSamples;
                }
                --v.crushCounter;
                sampleL = v.crushHold;
            }

            const float filtered = v.voiceLp.process(sampleL) * env;
            const float outL = filtered * v.panL;
            const float outR = filtered * v.panR;

            if (routeToMain)
            {
                dryL[i] += outL;
                dryR[i] += outR;
            }
            if (auxL != nullptr)
            {
                auxL[i] += outL;
                if (auxR != nullptr && auxR != auxL)
                    auxR[i] += outR;
            }

            if (v.reverbSend > 0.001f)
            {
                revL[i] += outL * v.reverbSend;
                revR[i] += outR * v.reverbSend;
            }
            if (v.delaySend > 0.001f)
            {
                dlyL[i] += outL * v.delaySend;
                dlyR[i] += outR * v.delaySend;
            }

            ++v.ageSamples;
        }
    }

    // Reverb send -> stereo convolution
    juce::AudioBuffer<float> revView(revBus_.getArrayOfWritePointers(), 2, numSamples);
    {
        juce::dsp::AudioBlock<float> revBlock(revView);
        juce::dsp::ProcessContextReplacing<float> revCtx(revBlock);
        reverb_.process(revCtx);
    }

    // Delay send -> dotted-8th feedback delay with 3200Hz LP in feedback path
    const int dlyLen = static_cast<int>(delayLineL_.size());
    float* fxOutL = (fxReturnBus != nullptr && fxReturnBus->getNumChannels() >= 1) ? fxReturnBus->getWritePointer(0) : nullptr;
    float* fxOutR = (fxReturnBus != nullptr && fxReturnBus->getNumChannels() >= 2) ? fxReturnBus->getWritePointer(1) : fxOutL;

    for (int i = 0; i < numSamples; ++i)
    {
        fxReturn_ += (fxReturnTarget_ - fxReturn_) * 0.0015f;
        delayTime_ += (delayTimeTarget_ - delayTime_) * 0.0005;

        const float readOffset = static_cast<float>(delayTime_ * sampleRate_);
        float readPos = static_cast<float>(delayWritePos_) - readOffset;
        while (readPos < 0.0f) readPos += static_cast<float>(dlyLen);
        const int idx0 = static_cast<int>(readPos) % dlyLen;
        const int idx1 = (idx0 + 1) % dlyLen;
        const float frac = readPos - std::floor(readPos);

        const size_t s0 = static_cast<size_t>(idx0);
        const size_t s1 = static_cast<size_t>(idx1);
        const size_t sw = static_cast<size_t>(delayWritePos_);

        const float tapL = delayLineL_[s0] + (delayLineL_[s1] - delayLineL_[s0]) * frac;
        const float tapR = delayLineR_[s0] + (delayLineR_[s1] - delayLineR_[s0]) * frac;
        const float fltL = delayLpL_.process(tapL);
        const float fltR = delayLpR_.process(tapR);

        delayLineL_[sw] = dlyL[i] * fxReturn_ + fltR * 0.38f;
        delayLineR_[sw] = dlyR[i] * fxReturn_ + fltL * 0.38f;
        delayWritePos_ = (delayWritePos_ + 1) % dlyLen;

        const float wetL = revL[i] * fxReturn_ + fltL;
        const float wetR = revR[i] * fxReturn_ + fltR;

        if (fxOutL != nullptr)
        {
            fxOutL[i] += wetL;
            if (fxOutR != nullptr && fxOutR != fxOutL)
                fxOutR[i] += wetR;
        }

        // Sum dry + reverb return + delay return into main stereo bus
        dryL[i] += wetL;
        dryR[i] += wetR;
    }

    // Master bus compressor
    juce::AudioBuffer<float> mixView(dryBus_.getArrayOfWritePointers(), 2, numSamples);
    {
        juce::dsp::AudioBlock<float> mixBlock(mixView);
        juce::dsp::ProcessContextReplacing<float> mixCtx(mixBlock);
        compressor_.process(mixCtx);
    }

    // Write to main output buffer with smooth master gain
    const int outCh = mainBus.getNumChannels();
    for (int i = 0; i < numSamples; ++i)
    {
        masterGain_ += (masterGainTarget_ - masterGain_) * 0.002f;
        const float l = dryL[i] * masterGain_;
        const float r = dryR[i] * masterGain_;
        if (outCh >= 1) mainBus.addSample(0, i, l);
        if (outCh >= 2) mainBus.addSample(1, i, r);
    }
}

bool DrumEngine::renderOfflineLoop(const std::array<SampleTrack, 8>& tracks,
                                   double bpm,
                                   int swingPct,
                                   int stemTrackIndex,
                                   double sampleRate,
                                   juce::AudioBuffer<float>& outLoop)
{
    const double sr = sampleRate > 8000.0 ? sampleRate : 44100.0;
    const double safeBpm = std::max(40.0, bpm);
    const double swingRatio = juce::jlimit(0, 65, swingPct) / 100.0;
    const int loopSteps = computeTracksLoopSteps(tracks);
    const double sixteenthSec = 60.0 / safeBpm / 4.0;
    const int passSamples = std::max(1, static_cast<int>(std::llround(loopSteps * sixteenthSec * sr)));

    constexpr int kBlockSize = 512;
    DrumEngine offline;
    offline.prepare(sr, kBlockSize);
    offline.setBpm(safeBpm);
    offline.setMasterVolume(masterGainTarget_);
    offline.setFxReturn(fxReturnTarget_);

    // Snapshot loaded custom samples so stems/masters include user WAVs
    {
        const juce::SpinLock::ScopedLockType lock(sampleLock_);
        offline.customSamples_ = customSamples_;
    }

    // Precompute step start sample positions for 2 full passes
    struct ScheduledHit { int64_t samplePos; int trackIndex; int velocity; };
    std::vector<ScheduledHit> schedule;
    schedule.reserve(static_cast<size_t>(loopSteps * 4));

    for (int pass = 0; pass < 2; ++pass)
    {
        const int64_t passOffset = static_cast<int64_t>(pass) * passSamples;
        for (int step = 0; step < loopSteps; ++step)
        {
            const bool isOdd = (step & 1) != 0;
            const int pairIdx = step / 2;
            const double stepBeats = static_cast<double>(pairIdx) * 0.5
                                   + (isOdd ? (0.25 * (1.0 + swingRatio * 0.5)) : 0.0);
            const int64_t pos = passOffset + static_cast<int64_t>(std::llround(stepBeats * (60.0 / safeBpm) * sr));

            for (int ti = 0; ti < 8; ++ti)
            {
                if (stemTrackIndex >= 0 && ti != stemTrackIndex)
                    continue;
                const auto& t = tracks[static_cast<size_t>(ti)];
                if (t.muted && stemTrackIndex < 0)
                    continue;
                const int localIdx = step % std::max(1, t.lengthInt());
                if (t.steps[static_cast<size_t>(localIdx)])
                    schedule.push_back({ pos, ti, t.velocities[static_cast<size_t>(localIdx)] });
            }
        }
    }

    std::sort(schedule.begin(), schedule.end(),
              [](const ScheduledHit& a, const ScheduledHit& b) { return a.samplePos < b.samplePos; });

    outLoop.setSize(2, passSamples);
    outLoop.clear();

    juce::AudioBuffer<float> block(2, kBlockSize);
    const int64_t totalSamples = static_cast<int64_t>(passSamples) * 2;
    size_t hitIdx = 0;

    for (int64_t cursor = 0; cursor < totalSamples; cursor += kBlockSize)
    {
        const int chunk = static_cast<int>(std::min<int64_t>(kBlockSize, totalSamples - cursor));
        block.clear(0, chunk);

        while (hitIdx < schedule.size() && schedule[hitIdx].samplePos < cursor + chunk)
        {
            const int offset = static_cast<int>(std::max<int64_t>(0, schedule[hitIdx].samplePos - cursor));
            offline.trigger(tracks[static_cast<size_t>(schedule[hitIdx].trackIndex)], offset, schedule[hitIdx].velocity);
            ++hitIdx;
        }

        offline.process(block, chunk);

        // Extract Pass 2 only for seamless loop-tail continuity
        if (cursor + chunk > passSamples)
        {
            const int64_t dstStart64 = std::max<int64_t>(0, cursor - passSamples);
            const int srcStart = static_cast<int>(std::max<int64_t>(0, static_cast<int64_t>(passSamples) - cursor));
            const int copyCount = chunk - srcStart;
            const int dstStart = static_cast<int>(dstStart64);
            if (copyCount > 0 && dstStart + copyCount <= passSamples)
            {
                outLoop.copyFrom(0, dstStart, block, 0, srcStart, copyCount);
                outLoop.copyFrom(1, dstStart, block, 1, srcStart, copyCount);
            }
        }
    }

    return true;
}

} // namespace nocturn

