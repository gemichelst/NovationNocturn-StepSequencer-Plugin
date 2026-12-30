#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Sequencer/ExportGenerator.h"

namespace nocturn
{

static juce::AudioProcessor::BusesProperties makeBusProperties()
{
    auto props = juce::AudioProcessor::BusesProperties()
        .withOutput("Output", juce::AudioChannelSet::stereo(), true);
    for (int i = 0; i < 8; ++i)
        props = props.withOutput("K" + juce::String(i + 1) + " Out", juce::AudioChannelSet::stereo(), false);
    props = props.withOutput("FX Return", juce::AudioChannelSet::stereo(), false);
    return props;
}

juce::AudioProcessorValueTreeState::ParameterLayout NovationNocturnProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("bpm", 1), "BPM", 60, 200, 124));
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("swing", 1), "Swing", 0, 65, 12));
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("xfader", 1), "Crossfader", 0, 255, 48));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("masterVol", 1), "Master Volume", 0.0f, 1.2f, 0.85f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("fxReturn", 1), "FX Return", 0.0f, 1.2f, 0.72f));

    const auto& attrs = getKnobAttributes();
    const auto initTracks = createInitialTracks();
    for (int t = 0; t < 8; ++t)
    {
        for (int a = 0; a < kNumKnobAttributes; ++a)
        {
            const juce::String id = "t" + juce::String(t) + "_" + attrs[static_cast<size_t>(a)].id;
            const juce::String name = "K" + juce::String(t + 1) + " " + attrs[static_cast<size_t>(a)].label;
            params.push_back(std::make_unique<juce::AudioParameterInt>(
                juce::ParameterID(id, 1), name, 0, 127,
                static_cast<int>(std::round(initTracks[static_cast<size_t>(t)].params.values[static_cast<size_t>(a)]))));
        }
    }

    return { params.begin(), params.end() };
}

NovationNocturnProcessor::NovationNocturnProcessor()
    : AudioProcessor(makeBusProperties()),
      apvts_(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    scratchHits_.reserve(16);
    scratchVisuals_.reserve(16);
    pendingNoteOffs_.reserve(64);

    selectConfigPreset(PresetKey::NocturnMidi);

    driverBridge_.setMidiCcCallback([this](int ch, int cc, int val, const juce::String& src)
    {
        processIncomingMidiCc(ch, cc, val, src);
    });

    const auto backend = sequencer_.getChaseSettings().transportBackend;
    if (backend == TransportBackend::Auto || backend == TransportBackend::DirectUsb)
        driverBridge_.startDirectUsb();

    startTimer(12);
}

NovationNocturnProcessor::~NovationNocturnProcessor()
{
    stopTimer();
}

void NovationNocturnProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate_ = sampleRate;
    drumEngine_.prepare(sampleRate, samplesPerBlock);
    drumEngine_.setBpm(sequencer_.getBpm());
    drumEngine_.setMasterVolume(*apvts_.getRawParameterValue("masterVol"));
    drumEngine_.setFxReturn(*apvts_.getRawParameterValue("fxReturn"));
}

void NovationNocturnProcessor::releaseResources()
{
    drumEngine_.reset();
}

bool NovationNocturnProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    for (int i = 1; i < layouts.outputBuses.size(); ++i)
    {
        const auto& set = layouts.outputBuses.getReference(i);
        if (!set.isDisabled() && set != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

void NovationNocturnProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int numSamples = buffer.getNumSamples();

    // 1. Collect incoming DAW/host MIDI CC messages for message-thread dispatch
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isController())
        {
            const auto scope = inMidiFifo_.write(1);
            if (scope.blockSize1 > 0)
                inMidiBuf_[static_cast<size_t>(scope.startIndex1)] = {
                    msg.getChannel(), msg.getControllerNumber(), msg.getControllerValue()
                };
        }
    }
    midiMessages.clear();

    // 2. Host transport & tempo sync (standard VST3/AU behavior; ON by default in DAWs)
    bool hasHostPlayHead = false;
    bool hostPlaying = false;
    bool hasHostBpm = false;
    double hostBpm = static_cast<double>(sequencer_.getBpm());
    bool hasHostPpq = false;
    double hostPpq = 0.0;

    if (wrapperType != wrapperType_Standalone)
    {
        if (auto* ph = getPlayHead())
        {
            if (auto pos = ph->getPosition())
            {
                hasHostPlayHead = true;
                hostPlaying = pos->getIsPlaying();
                if (auto b = pos->getBpm())
                {
                    if (*b > 20.0)
                    {
                        hostBpm = *b;
                        hasHostBpm = true;
                    }
                }
                if (auto p = pos->getPpqPosition())
                {
                    hostPpq = *p;
                    hasHostPpq = true;
                }
            }
        }
    }

    const bool isDawPlugin = (wrapperType != wrapperType_Standalone);
    const bool alwaysSyncToHost = isDawPlugin;

    // 3. Advance sample-accurate polymetric sequencer clock (always PPQ-locked in VST3/AU hosts)
    sequencer_.advanceClock(currentSampleRate_,
                            numSamples,
                            hasHostPlayHead,
                            hostPlaying,
                            hasHostBpm,
                            hostBpm,
                            hasHostPpq,
                            hostPpq,
                            alwaysSyncToHost,
                            scratchHits_,
                            scratchVisuals_);

    drumEngine_.setBpm(sequencer_.getEffectiveBpm());

    // Emit due pending live MIDI Note Offs
    for (size_t i = 0; i < pendingNoteOffs_.size();)
    {
        auto& pno = pendingNoteOffs_[i];
        if (pno.remainingSamples < numSamples)
        {
            const int off = static_cast<int>(std::max<int64_t>(0, pno.remainingSamples));
            midiMessages.addEvent(juce::MidiMessage::noteOff(pno.channel, pno.note, static_cast<juce::uint8>(0)), off);
            pno = pendingNoteOffs_.back();
            pendingNoteOffs_.pop_back();
        }
        else
        {
            pno.remainingSamples -= numSamples;
            ++i;
        }
    }

    const auto tracks = sequencer_.getTracksSnapshot();
    const auto chase = sequencer_.getChaseSettings();
    const int64_t noteLenSamples = std::max<int64_t>(1, static_cast<int64_t>(currentSampleRate_ * 0.1));

    for (const auto& hit : scratchHits_)
    {
        const auto& trk = tracks[static_cast<size_t>(hit.trackIndex)];
        drumEngine_.trigger(trk, hit.sampleOffset, hit.velocity);

        if (chase.midiNoteOutEnabled)
        {
            const int ch = chase.midiNotePerLaneChannels ? (hit.trackIndex + 1) : protocol::clampChannel(chase.midiNoteGlobalChannel);
            const int note = protocol::clampMidi7(trk.midiNote);
            const int vel = juce::jlimit(1, 127, hit.velocity);
            const int off = juce::jlimit(0, std::max(0, numSamples - 1), hit.sampleOffset);
            midiMessages.addEvent(juce::MidiMessage::noteOn(ch, note, static_cast<juce::uint8>(vel)), off);
            if (pendingNoteOffs_.size() < 64)
                pendingNoteOffs_.push_back({ static_cast<int64_t>(off) + noteLenSamples, ch, note });
        }
    }

    for (const auto& ev : scratchVisuals_)
    {
        const auto scope = visualFifo_.write(1);
        if (scope.blockSize1 > 0)
            visualBuf_[static_cast<size_t>(scope.startIndex1)] = ev;
    }

    // 4. Render multi-output audio DSP (Main Stereo + optional K1..K8 aux buses + optional FX Return)
    juce::AudioBuffer<float> mainBuf = getBusBuffer(buffer, false, 0);
    std::array<juce::AudioBuffer<float>, 8> auxStorage;
    std::array<juce::AudioBuffer<float>*, 8> auxPtrs {};
    const int totalOutBuses = getBusCount(false);
    for (int i = 0; i < 8; ++i)
    {
        const int busIdx = 1 + i;
        if (busIdx < totalOutBuses)
        {
            if (auto* bus = getBus(false, busIdx); bus != nullptr && bus->isEnabled())
            {
                auxStorage[static_cast<size_t>(i)] = getBusBuffer(buffer, false, busIdx);
                if (auxStorage[static_cast<size_t>(i)].getNumChannels() > 0)
                    auxPtrs[static_cast<size_t>(i)] = &auxStorage[static_cast<size_t>(i)];
            }
        }
    }
    juce::AudioBuffer<float> fxStorage;
    juce::AudioBuffer<float>* fxPtr = nullptr;
    if (9 < totalOutBuses)
    {
        if (auto* bus = getBus(false, 9); bus != nullptr && bus->isEnabled())
        {
            fxStorage = getBusBuffer(buffer, false, 9);
            if (fxStorage.getNumChannels() > 0)
                fxPtr = &fxStorage;
        }
    }
    drumEngine_.processMultiOut(mainBuf, auxPtrs, fxPtr, numSamples);

    // 5. Emit queued host MIDI OUT LED feedback messages
    const int avail = hostMidiFifo_.getNumReady();
    if (avail > 0)
    {
        const auto scope = hostMidiFifo_.read(avail);
        for (int i = 0; i < scope.blockSize1; ++i)
            midiMessages.addEvent(hostMidiBuf_[static_cast<size_t>(scope.startIndex1 + i)], 0);
        for (int i = 0; i < scope.blockSize2; ++i)
            midiMessages.addEvent(hostMidiBuf_[static_cast<size_t>(scope.startIndex2 + i)], 0);
    }
}

void NovationNocturnProcessor::sendMidiCcBoth(int channelOneBased, int ccNum, int value)
{
    const int ch = protocol::clampChannel(channelOneBased);
    const int cc = protocol::clampMidi7(ccNum);
    const int val = protocol::clampMidi7(value);

    // 1. Direct connected MIDI / USB port
    driverBridge_.sendMidiCcNow(ch, cc, val);

    // 2. Host DAW MIDI output buffer
    const auto scope = hostMidiFifo_.write(1);
    if (scope.blockSize1 > 0)
        hostMidiBuf_[static_cast<size_t>(scope.startIndex1)] = juce::MidiMessage::controllerEvent(ch, cc, val);
}

void NovationNocturnProcessor::pushLog(bool isInbound,
                                       const ExpandedControl* ctrl,
                                       const juce::String& fallbackName,
                                       int value,
                                       int rawDelta,
                                       int overrideCcNum,
                                       int channelOverride)
{
    const auto chase = sequencer_.getChaseSettings();
    const juce::String name = ctrl ? ctrl->name : fallbackName;
    const juce::String oscAddr = ctrl ? ctrl->oscAddr : ("/" + fallbackName);
    const int inEp = NocturnMappingEngine::getInEndpoint(configVar_);
    const int outEp = NocturnMappingEngine::getOutEndpoint(configVar_);
    const juce::String ep = isInbound ? ("EP " + formatHexByte(128 + inEp))
                                      : ("EP " + formatHexByte(outEp));

    const int ch = (channelOverride > 0)
        ? channelOverride
        : (!isInbound ? chase.midiOutChannel : (ctrl && ctrl->midiChannel >= 0 ? (ctrl->midiChannel + 1) : chase.midiOutChannel));

    const int midiNum = (overrideCcNum >= 0) ? overrideCcNum
                      : (ctrl && ctrl->midiNum >= 0 ? ctrl->midiNum
                      : (ctrl && ctrl->ctrlInNum >= 0 ? ctrl->ctrlInNum : 0));

    const int ccVal = (ctrl && ctrl->logicType == "EightBitLogic")
        ? (value >> 1)
        : protocol::clampMidi7(value);

    const uint8_t status = protocol::midiCcStatus(ch);
    const int rawVal = (ctrl && ctrl->mode == "Raw" && rawDelta != 0) ? rawDelta : value;

    juce::String rawPacket;
    if (ctrl && !ctrl->ctrlInSequence.empty())
    {
        juce::StringArray seq;
        for (int s : ctrl->ctrlInSequence) seq.add(juce::String(s));
        rawPacket = ep + " seq[" + seq.joinIntoString(",") + "] = " + juce::String(value);
    }
    else
    {
        const int numDisplay = isInbound
            ? (ctrl && ctrl->ctrlInNum >= 0 ? ctrl->ctrlInNum : midiNum)
            : (overrideCcNum >= 0 ? overrideCcNum : (ctrl && ctrl->ctrlOutNum >= 0 ? ctrl->ctrlOutNum : midiNum));
        rawPacket = ep + " #" + juce::String(numDisplay) + " = " + juce::String(rawVal);
    }

    const juce::String kind = ctrl ? ctrl->midiKind : "Cc";
    const juce::String midiSummary = "Ch " + juce::String(ch) + " " + kind + " #" + juce::String(midiNum) +
                                     " = " + juce::String(ccVal) + " [" + formatHexByte(status) + " " +
                                     formatHexByte(midiNum) + " " + formatHexByte(ccVal) + "]";

    const juce::String oscOut = NocturnMappingEngine::getOscOutAddr(configVar_);
    const juce::String oscSummary = (ctrl && ctrl->logicType == "EightBitLogic")
        ? (oscAddr + " " + juce::String(value) + " (norm " + juce::String(value / 255.0, 3) + ") -> " + oscOut)
        : (oscAddr + " " + juce::String(rawVal) + " -> " + oscOut);

    const auto now = juce::Time::getCurrentTime();
    const juce::String ts = now.formatted("%H:%M:%S") + "." + juce::String(now.getMilliseconds()).paddedLeft('0', 3);

    SignalLogEntry entry;
    entry.seq = ++logSeq_;
    entry.timestamp = ts;
    entry.isInbound = isInbound;
    entry.controlName = name;
    entry.oscAddr = oscAddr;
    entry.rawPacket = rawPacket;
    entry.midiSummary = midiSummary;
    entry.oscSummary = oscSummary;
    entry.value = rawVal;
    entry.endpoint = ep;

    const juce::ScopedLock sl(logLock_);
    logs_.push_front(std::move(entry));
    if (logs_.size() > kMaxLogs)
        logs_.pop_back();
}

void NovationNocturnProcessor::sendAndLogMidiOut(int ccNum, int value, const juce::String& label, const ExpandedControl* ctrl)
{
    const int clamped = protocol::clampMidi7(value);
    const int ch = sequencer_.getChaseSettings().midiOutChannel;
    sendMidiCcBoth(ch, ccNum, clamped);
    pushLog(false, ctrl, label, clamped, 0, ccNum, ch);
}

int NovationNocturnProcessor::computeSpeedDialLedPos() const
{
    const int attrIdx = sequencer_.getSelectedAttrIndex();
    const auto bank = sequencer_.getActiveBank();
    const auto indices = getAttributeIndicesForBank(bank);
    if (indices.size() <= 1) return 0;
    int pos = 0;
    for (size_t i = 0; i < indices.size(); ++i)
    {
        if (indices[i] == attrIdx) { pos = static_cast<int>(i); break; }
    }
    return static_cast<int>(std::round((static_cast<double>(pos) / static_cast<double>(indices.size() - 1)) * 127.0));
}

void NovationNocturnProcessor::syncHardwareLeds(bool logSummary, int pageOverride, int shiftOverride)
{
    const auto tracks = sequencer_.getTracksSnapshot();
    const int sampleIdx = sequencer_.getSelectedSample();
    const int attrIdx = sequencer_.getSelectedAttrIndex();
    const auto& track = tracks[static_cast<size_t>(sampleIdx)];
    const auto& attr = getKnobAttributes()[static_cast<size_t>(attrIdx)];
    const auto chase = sequencer_.getChaseSettings();

    const int maxPage = std::max(0, track.lengthInt() / 16 - 1);
    const int page = pageOverride >= 0 ? juce::jlimit(0, maxPage, pageOverride) : juce::jlimit(0, maxPage, sequencer_.getActivePage());
    const bool isShift = shiftOverride >= 0 ? (shiftOverride != 0) : sequencer_.isShiftActive();
    const int pageOffset = page * 16;

    // Drive native Nocturn USB LED ring modes (center-zero for PCH/PAN, min-max otherwise, single dot for Speed Dial)
    for (int k = 0; k < 8; ++k)
        driverBridge_.sendRingMode(static_cast<uint8_t>(protocol::kKnobOutBase + k), attr.ringMode);
    driverBridge_.sendRingMode(static_cast<uint8_t>(protocol::kSpeedDialOut),
                               heldStep_.load() >= 0 ? LedRingMode::MinMax : LedRingMode::SingleDot);

    driverBridge_.clearLedQueue();

    std::vector<std::pair<int, int>> msgs;
    msgs.reserve(32);

    // Clear all 16 button LEDs first
    for (int s = 0; s < 16; ++s)
        msgs.emplace_back(protocol::kButtonOutBase + s, 0);

    if (isShift)
    {
        msgs.emplace_back(protocol::kButtonOutBase + page, chase.ledOnValue);
        if (sequencer_.getActiveBank() == KnobBank::Bank2)
            msgs.emplace_back(protocol::kButtonOutBase + protocol::kBankToggleBtn, chase.ledOnValue);
        if (sequencer_.isFollowPlayhead())
            msgs.emplace_back(protocol::kButtonOutBase + 7, chase.ledOnValue);
        const int lenBtn = track.stepLength == StepLength::Steps16 ? 13
                         : (track.stepLength == StepLength::Steps32 ? 14 : 15);
        msgs.emplace_back(protocol::kButtonOutBase + lenBtn, chase.ledOnValue);
        msgs.emplace_back(protocol::kSpeedDialOut, stepLengthToDialVal(track.stepLength));
    }
    else
    {
        for (int s = 0; s < 16; ++s)
        {
            if (track.steps[static_cast<size_t>(pageOffset + s)])
                msgs.emplace_back(protocol::kButtonOutBase + s, chase.ledOnValue);
        }
        const int held = heldStep_.load();
        if (held >= 0 && held < 64)
            msgs.emplace_back(protocol::kSpeedDialOut, track.velocities[static_cast<size_t>(held)]);
        else
            msgs.emplace_back(protocol::kSpeedDialOut, computeSpeedDialLedPos());
    }

    for (int k = 0; k < 8; ++k)
        msgs.emplace_back(protocol::kKnobOutBase + k, tracks[static_cast<size_t>(k)].params.get(attr.key));

    driverBridge_.enqueuePacedMidiCc(msgs, chase.midiOutChannel, chase.paceMs);
    // Also mirror immediately to host MIDI out buffer
    if (chase.paceMs <= 0)
    {
        for (const auto& [cc, val] : msgs)
        {
            const auto scope = hostMidiFifo_.write(1);
            if (scope.blockSize1 > 0)
                hostMidiBuf_[static_cast<size_t>(scope.startIndex1)] = juce::MidiMessage::controllerEvent(chase.midiOutChannel, cc, val);
        }
    }

    if (logSummary)
    {
        const juce::String portName = driverBridge_.getConnectedOutputName();
        const juce::String label = isShift
            ? ("SHIFT LEDs K" + juce::String(sampleIdx + 1) + " (P" + juce::String(page + 1) + " | " + juce::String(track.lengthInt()) + "st -> " + portName + ")")
            : ("Clear+Sync K" + juce::String(sampleIdx + 1) + " P" + juce::String(page + 1) + " [" + juce::String(pageOffset + 1) + "-" + juce::String(pageOffset + 16) + "] -> " + portName);
        pushLog(false, nullptr, label, track.lengthInt(), 0, protocol::kButtonOutBase, chase.midiOutChannel);
    }
}

void NovationNocturnProcessor::testLedSweep()
{
    driverBridge_.clearLedQueue();
    const auto chase = sequencer_.getChaseSettings();
    for (int s = 0; s < 16; ++s)
        sendMidiCcBoth(chase.midiOutChannel, protocol::kButtonOutBase + s, 0);
    sweepStep_.store(0);
    nextSweepStepMs_ = juce::Time::currentTimeMillis() + 20;
}

void NovationNocturnProcessor::timerCallback()
{
    const int64_t nowMs = juce::Time::currentTimeMillis();

    // Detect transport stop edge (including DAW host stop) to restore clean Nocturn LEDs
    const bool nowEffectivePlaying = sequencer_.isEffectivePlaying();
    if (wasEffectivePlaying_ && !nowEffectivePlaying)
    {
        gateRestoreDeadlineMs_.fill(0);
        dialRestoreDeadlineMs_ = 0;
        syncHardwareLeds(false);
    }
    wasEffectivePlaying_ = nowEffectivePlaying;

    // 1. Drain incoming host MIDI CC events
    int inReady = inMidiFifo_.getNumReady();
    if (inReady > 0)
    {
        const auto scope = inMidiFifo_.read(inReady);
        for (int i = 0; i < scope.blockSize1; ++i)
        {
            const auto& m = inMidiBuf_[static_cast<size_t>(scope.startIndex1 + i)];
            processIncomingMidiCc(m.ch, m.cc, m.val, "Host MIDI");
        }
        for (int i = 0; i < scope.blockSize2; ++i)
        {
            const auto& m = inMidiBuf_[static_cast<size_t>(scope.startIndex2 + i)];
            processIncomingMidiCc(m.ch, m.cc, m.val, "Host MIDI");
        }
    }

    // 2. Drain visual step events -> auto-follow playhead + hardware running light + CC 80 beat pulse
    int vReady = visualFifo_.getNumReady();
    if (vReady > 0)
    {
        const auto scope = visualFifo_.read(vReady);
        auto handleEvent = [&](const SequencerEngine::VisualStepEvent& ev)
        {
            if (sequencer_.isShiftActive()) return;
            const auto track = sequencer_.getTrackSnapshot(sequencer_.getSelectedSample());
            const int trackStep = ev.globalStep % track.lengthInt();
            const int playingPage = trackStep / 16;

            if (sequencer_.isFollowPlayhead() && playingPage != sequencer_.getActivePage())
            {
                sequencer_.setActivePage(playingPage);
                syncHardwareLeds(false, playingPage, 0);
            }

            const auto chase = sequencer_.getChaseSettings();
            const int viewOffset = sequencer_.getActivePage() * 16;
            const bool isVisible = (trackStep >= viewOffset && trackStep < viewOffset + 16);

            if (isVisible && chase.mode != LedChaseMode::Off)
            {
                const int localBtn = trackStep - viewOffset;
                const bool isCurrentOn = track.steps[static_cast<size_t>(trackStep)];
                const bool shouldBlink = (chase.mode == LedChaseMode::GlowTrail) ||
                                         (chase.mode == LedChaseMode::Invert) ||
                                         (chase.mode == LedChaseMode::PulseOn) ||
                                         (chase.mode == LedChaseMode::OffOnly && !isCurrentOn);
                if (shouldBlink)
                {
                    const int blinkVal = (chase.mode == LedChaseMode::PulseOn || chase.mode == LedChaseMode::GlowTrail)
                        ? chase.ledOnValue
                        : (isCurrentOn ? 0 : chase.ledOnValue);
                    sendMidiCcBoth(chase.midiOutChannel, protocol::kButtonOutBase + localBtn, blinkVal);

                    const double trailBoost = (chase.mode == LedChaseMode::GlowTrail) ? 1.55 : 1.0;
                    const double gateMs = juce::jlimit(24.0, 620.0, ev.stepDurSec * 1000.0 * (chase.gatePercent / 100.0) * trailBoost);
                    gateRestoreDeadlineMs_[static_cast<size_t>(localBtn)] = nowMs + static_cast<int64_t>(gateMs);
                }
            }

            if (chase.beatRingPulse && (ev.globalStep % 4 == 0) && heldStep_.load() < 0)
            {
                const bool isDownbeat = (ev.globalStep % 16 == 0);
                const int baseDialLed = computeSpeedDialLedPos();
                const int pulseTarget = isDownbeat
                    ? (baseDialLed > 96 ? 0 : 127)
                    : (baseDialLed > 82 ? std::max(0, baseDialLed - 44) : std::min(127, baseDialLed + 44));
                sendMidiCcBoth(chase.midiOutChannel, protocol::kSpeedDialOut, pulseTarget);
                const double holdMs = juce::jlimit(48.0, 240.0, ev.stepDurSec * 1000.0 * 0.72);
                dialRestoreDeadlineMs_ = nowMs + static_cast<int64_t>(holdMs);
            }
        };

        for (int i = 0; i < scope.blockSize1; ++i) handleEvent(visualBuf_[static_cast<size_t>(scope.startIndex1 + i)]);
        for (int i = 0; i < scope.blockSize2; ++i) handleEvent(visualBuf_[static_cast<size_t>(scope.startIndex2 + i)]);
    }

    // 3. Process overlap-safe LED gate restore timers
    if (!sequencer_.isShiftActive())
    {
        const auto chase = sequencer_.getChaseSettings();
        const auto track = sequencer_.getTrackSnapshot(sequencer_.getSelectedSample());
        const int pageOffset = sequencer_.getActivePage() * 16;

        for (int s = 0; s < 16; ++s)
        {
            auto& dl = gateRestoreDeadlineMs_[static_cast<size_t>(s)];
            if (dl > 0 && nowMs >= dl)
            {
                dl = 0;
                const bool on = track.steps[static_cast<size_t>(pageOffset + s)];
                sendMidiCcBoth(chase.midiOutChannel, protocol::kButtonOutBase + s, on ? chase.ledOnValue : 0);
            }
        }
        if (dialRestoreDeadlineMs_ > 0 && nowMs >= dialRestoreDeadlineMs_)
        {
            dialRestoreDeadlineMs_ = 0;
            const int held = heldStep_.load();
            const int baseDialLed = (held >= 0 && held < 64)
                ? track.velocities[static_cast<size_t>(held)]
                : computeSpeedDialLedPos();
            sendMidiCcBoth(chase.midiOutChannel, protocol::kSpeedDialOut, baseDialLed);
        }
    }

    // 4. Advance Test LED Sweep (80ms per LED)
    const int sw = sweepStep_.load();
    if (sw >= 0 && nowMs >= nextSweepStepMs_)
    {
        const auto chase = sequencer_.getChaseSettings();
        if (sw > 0)
            sendMidiCcBoth(chase.midiOutChannel, protocol::kButtonOutBase + (sw - 1), 0);

        if (sw >= 16)
        {
            sweepStep_.store(-1);
            syncHardwareLeds(true);
        }
        else
        {
            sendAndLogMidiOut(protocol::kButtonOutBase + sw,
                              chase.ledOnValue,
                              "LED sweep step " + juce::String(sw + 1),
                              NocturnMappingEngine::findControl(expandedControls_, "button" + juce::String(sw)));
            sweepStep_.store(sw + 1);
            nextSweepStepMs_ = nowMs + 80;
        }
    }
}

void NovationNocturnProcessor::auditionSample(int trackIndex)
{
    drumEngine_.trigger(sequencer_.getTrackSnapshot(trackIndex), 0, 108);
}

void NovationNocturnProcessor::handleLoadCustomSample(int trackIndex, const juce::File& file)
{
    juce::String name, err;
    if (drumEngine_.loadCustomSample(trackIndex, file, name, err))
    {
        sequencer_.setTrackCustomSample(trackIndex, name, file.getFullPathName());
        setMidiNotice("Loaded custom sample \"" + name + "\" into K" + juce::String(trackIndex + 1) + ".");
    }
    else
    {
        setMidiNotice(err);
    }
}

void NovationNocturnProcessor::handleResetCustomSample(int trackIndex)
{
    drumEngine_.clearCustomSample(trackIndex);
    sequencer_.clearTrackCustomSample(trackIndex);
}

void NovationNocturnProcessor::handleKnobParamChange(int trackIndex, KnobAttribute attr, int value, int delta)
{
    handleKnobParamFloatChange(trackIndex, attr, static_cast<float>(protocol::clampMidi7(value)), static_cast<float>(delta));
}

void NovationNocturnProcessor::handleKnobParamFloatChange(int trackIndex, KnobAttribute attr, float value, float delta)
{
    const float clamped = juce::jlimit(0.0f, 127.0f, value);
    const int rounded = protocol::clampMidi7(static_cast<int>(std::round(clamped)));

    // Hold step + turn encoder edits that step's velocity directly
    const int held = heldStep_.load();
    if (held >= 0 && held < 64)
    {
        const int vel = juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity, rounded);
        sequencer_.setStepVelocity(sequencer_.getSelectedSample(), held, vel);
        const auto chase = sequencer_.getChaseSettings();
        sendMidiCcBoth(chase.midiOutChannel, protocol::kSpeedDialOut, vel);
        pushLog(true, nullptr, "Hold Step " + juce::String(held + 1) + " Vel", vel, static_cast<int>(std::round(delta)));
        return;
    }

    sequencer_.setKnobParamFloat(trackIndex, attr, clamped);

    const auto& attrs = getKnobAttributes();
    const juce::String paramId = "t" + juce::String(trackIndex) + "_" + attrs[static_cast<size_t>(attr)].id;
    if (auto* p = apvts_.getParameter(paramId))
        p->setValueNotifyingHost(clamped / 127.0f);

    const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "knob" + juce::String(trackIndex));
    const auto chase = sequencer_.getChaseSettings();
    driverBridge_.sendRingMode(static_cast<uint8_t>(protocol::kKnobOutBase + trackIndex), attrs[static_cast<size_t>(attr)].ringMode);
    sendMidiCcBoth(chase.midiOutChannel, protocol::kKnobOutBase + trackIndex, rounded);
    pushLog(true, ctrl, "knob" + juce::String(trackIndex), rounded, static_cast<int>(std::round(delta)));
    pushLog(false, ctrl, "knob" + juce::String(trackIndex) + " LED", rounded, 0,
            protocol::kKnobOutBase + trackIndex, chase.midiOutChannel);

    if (chase.autoSelectOnKnobTurn && sequencer_.getSelectedSample() != trackIndex)
    {
        sequencer_.setSelectedSample(trackIndex);
        syncHardwareLeds(true);
    }
}

void NovationNocturnProcessor::handleKnobTouch(int trackIndex, bool touched)
{
    if (trackIndex >= 0 && trackIndex < 8)
        virtualKnobTouches_[static_cast<size_t>(trackIndex)] = touched;
    const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "knob" + juce::String(trackIndex) + "Touch");
    if (!ctrl)
        ctrl = NocturnMappingEngine::findControl(expandedControls_, "knobTouch" + juce::String(trackIndex));
    pushLog(true, ctrl, ctrl ? ctrl->name : ("knob" + juce::String(trackIndex) + "Touch"), touched ? 127 : 0);
}

void NovationNocturnProcessor::handleStepToggle(int trackIndex, int globalStepIdx)
{
    sequencer_.toggleStep(trackIndex, globalStepIdx);
    const auto track = sequencer_.getTrackSnapshot(trackIndex);
    const bool isOn = globalStepIdx >= 0 && globalStepIdx < 64 && track.steps[static_cast<size_t>(globalStepIdx)];
    const auto chase = sequencer_.getChaseSettings();
    const int ledVal = isOn ? chase.ledOnValue : 0;
    const int localBtn = globalStepIdx % 16;
    const int pageOfStep = globalStepIdx / 16;
    const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "button" + juce::String(localBtn));
    pushLog(true, ctrl, "step" + juce::String(globalStepIdx + 1), ledVal, 0, protocol::kButtonInBase + localBtn);

    if (trackIndex == sequencer_.getSelectedSample() &&
        pageOfStep == sequencer_.getActivePage() &&
        !sequencer_.isShiftActive())
    {
        sendAndLogMidiOut(protocol::kButtonOutBase + localBtn, ledVal,
                          "step" + juce::String(globalStepIdx + 1) + " LED", ctrl);
    }
}

void NovationNocturnProcessor::handleStepHoldStart(int globalStepIdx)
{
    if (globalStepIdx < 0 || globalStepIdx >= 64) return;
    heldStep_.store(globalStepIdx);
    const auto trk = sequencer_.getTrackSnapshot(sequencer_.getSelectedSample());
    const int vel = trk.velocities[static_cast<size_t>(globalStepIdx)];
    driverBridge_.sendRingMode(static_cast<uint8_t>(protocol::kSpeedDialOut), LedRingMode::MinMax);
    sendMidiCcBoth(sequencer_.getChaseSettings().midiOutChannel, protocol::kSpeedDialOut, vel);
}

void NovationNocturnProcessor::handleStepHoldEnd(int globalStepIdx)
{
    if (heldStep_.load() == globalStepIdx || globalStepIdx < 0)
    {
        heldStep_.store(-1);
        driverBridge_.sendRingMode(static_cast<uint8_t>(protocol::kSpeedDialOut), LedRingMode::SingleDot);
        sendMidiCcBoth(sequencer_.getChaseSettings().midiOutChannel, protocol::kSpeedDialOut, computeSpeedDialLedPos());
    }
}

void NovationNocturnProcessor::handleSpeedDialSequencerChange(int nextVal, int delta)
{
    virtualSpeedDial_ = protocol::clampMidi7(nextVal);
    const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "speedDial");

    // Hold step + turn Speed Dial directly sets that step's exact velocity (12-127)
    const int held = heldStep_.load();
    if (held >= 0 && held < 64)
    {
        const int vel = juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity, virtualSpeedDial_);
        sequencer_.setStepVelocity(sequencer_.getSelectedSample(), held, vel);
        sendAndLogMidiOut(protocol::kSpeedDialOut, vel, "Step " + juce::String(held + 1) + " Vel LED", ctrl);
        return;
    }

    if (sequencer_.isShiftActive())
    {
        const auto nextLen = dialValToStepLength(virtualSpeedDial_);
        const int sel = sequencer_.getSelectedSample();
        if (nextLen != sequencer_.getTrackSnapshot(sel).stepLength)
            handleSetTrackLength(sel, nextLen);
        return;
    }

    const auto indices = getAttributeIndicesForBank(sequencer_.getActiveBank());
    if (indices.empty()) return;
    const int pos = juce::jlimit(0, static_cast<int>(indices.size()) - 1,
                                 static_cast<int>(std::round((virtualSpeedDial_ / 127.0) * static_cast<double>(indices.size() - 1))));
    const int nextIdx = indices[static_cast<size_t>(pos)];
    pushLog(true, ctrl, "speedDial", virtualSpeedDial_, delta);
    const int dialLed = static_cast<int>(std::round((static_cast<double>(pos) / static_cast<double>(std::max<size_t>(1, indices.size() - 1))) * 127.0));
    sendAndLogMidiOut(protocol::kSpeedDialOut, dialLed, "speedDial LED", ctrl);

    if (nextIdx != sequencer_.getSelectedAttrIndex())
    {
        sequencer_.setSelectedAttrIndex(nextIdx);
        syncHardwareLeds(true);
    }
}

void NovationNocturnProcessor::handleSequencerSpeedDialButton(bool pressed)
{
    virtualSpeedDialButton_ = pressed;
    const int64_t nowMs = juce::Time::currentTimeMillis();
    if (pressed)
    {
        shiftPressTimeMs_ = nowMs;
        shiftActionUsed_ = false;
        sequencer_.setShiftActive(true);
        syncHardwareLeds(true, -1, 1);
    }
    else
    {
        const int64_t heldMs = nowMs - shiftPressTimeMs_;
        const bool used = shiftActionUsed_;
        sequencer_.setShiftActive(false);
        if (heldMs < protocol::kShiftTapMaxMs && !used)
        {
            if (lastSpeedTapMs_ > 0 && (nowMs - lastSpeedTapMs_) < protocol::kDoubleTapBankMs)
            {
                lastSpeedTapMs_ = 0;
                handleToggleBank();
            }
            else
            {
                lastSpeedTapMs_ = nowMs;
                handleTogglePlayRequest();
            }
        }
        syncHardwareLeds(false, -1, 0);
    }
    pushLog(true, NocturnMappingEngine::findControl(expandedControls_, "speedDialButton"),
            "speedDialButton", pressed ? 127 : 0);
}

void NovationNocturnProcessor::handleSelectAttrIndex(int idx)
{
    sequencer_.setSelectedAttrIndex(idx);
    if (sequencer_.isShiftActive())
        sequencer_.setShiftActive(false);
    sendAndLogMidiOut(protocol::kSpeedDialOut, computeSpeedDialLedPos(), "speedDial LED",
                      NocturnMappingEngine::findControl(expandedControls_, "speedDial"));
    syncHardwareLeds(true, -1, 0);
}

void NovationNocturnProcessor::handleSelectBank(KnobBank bank)
{
    sequencer_.setActiveBank(bank);
    syncHardwareLeds(true);
    setMidiNotice(bank == KnobBank::Bank2
                  ? "Switched to Bank 2 (PAN, RES, DRV, STR)."
                  : "Switched to Bank 1 (VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, DLY).");
}

void NovationNocturnProcessor::handleToggleBank()
{
    sequencer_.toggleBank();
    const auto bank = sequencer_.getActiveBank();
    syncHardwareLeds(true);
    setMidiNotice(bank == KnobBank::Bank2
                  ? "Bank 2 active (PAN, RES, DRV, STR)."
                  : "Bank 1 active (VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, DLY).");
}

void NovationNocturnProcessor::handleSelectSample(int idx, bool triggerSound)
{
    sequencer_.setSelectedSample(idx);
    syncHardwareLeds(true);
    if (triggerSound)
        auditionSample(idx);
}

void NovationNocturnProcessor::handleSelectPage(int page)
{
    sequencer_.setActivePage(page);
    syncHardwareLeds(true, sequencer_.getActivePage());
}

void NovationNocturnProcessor::handleSetTrackLength(int trackIndex, StepLength len)
{
    sequencer_.setTrackLength(trackIndex, len);
    sendAndLogMidiOut(protocol::kSpeedDialOut, stepLengthToDialVal(len),
                      "K" + juce::String(trackIndex + 1) + " len " + juce::String(static_cast<int>(len)),
                      NocturnMappingEngine::findControl(expandedControls_, "speedDial"));
    syncHardwareLeds(true);
}

void NovationNocturnProcessor::handleSetAllTracksLength(StepLength len)
{
    sequencer_.setAllTracksLength(len);
    syncHardwareLeds(true);
    setMidiNotice("Set all 8 sample lanes to " + juce::String(static_cast<int>(len)) + " steps.");
}

void NovationNocturnProcessor::handleSetTrackMidiNote(int trackIndex, int midiNote)
{
    sequencer_.setTrackMidiNote(trackIndex, midiNote);
}

void NovationNocturnProcessor::handleSetTrackOutputRoute(int trackIndex, OutputRoute route)
{
    sequencer_.setTrackOutputRoute(trackIndex, route);
}

void NovationNocturnProcessor::handleCopyPageToNext(int trackIndex, int fromPage)
{
    sequencer_.copyPageToNext(trackIndex, fromPage);
    syncHardwareLeds(true, sequencer_.getActivePage());
}

void NovationNocturnProcessor::handleToggleFollowPlayhead()
{
    sequencer_.toggleFollowPlayhead();
    if (sequencer_.isShiftActive())
        syncHardwareLeds(false);
}

void NovationNocturnProcessor::handleToggleShift()
{
    sequencer_.toggleShift();
    syncHardwareLeds(true);
}

void NovationNocturnProcessor::handleClearTrack(int trackIndex)
{
    sequencer_.clearTrack(trackIndex);
    if (trackIndex == sequencer_.getSelectedSample())
        syncHardwareLeds(true);
}

juce::File NovationNocturnProcessor::exportMidiToTempFile()
{
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("NOCTURNsequencer_Exports");
    dir.createDirectory();
    const auto target = dir.getChildFile("NOCTURN_Pattern_" + juce::String(juce::Time::currentTimeMillis()) + ".mid");
    if (saveMidiClipToFile(target))
        return target;
    return {};
}

juce::File NovationNocturnProcessor::exportWavToTempFile(int stemTrackIndex)
{
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("NOCTURNsequencer_Exports");
    dir.createDirectory();
    const juce::String stemLabel = stemTrackIndex >= 0 ? ("K" + juce::String(stemTrackIndex + 1)) : "Master";
    const auto target = dir.getChildFile("NOCTURN_" + stemLabel + "_" + juce::String(juce::Time::currentTimeMillis()) + ".wav");
    if (saveWavStemToFile(stemTrackIndex, target))
        return target;
    return {};
}

bool NovationNocturnProcessor::saveMidiClipToFile(const juce::File& target)
{
    const auto chase = sequencer_.getChaseSettings();
    const bool ok = ExportGenerator::buildMidiClip(
        sequencer_.getTracksSnapshot(),
        sequencer_.getEffectiveBpm(),
        sequencer_.getSwing(),
        chase.midiNoteGlobalChannel,
        chase.midiNotePerLaneChannels,
        target);
    if (ok)
        setMidiNotice("Exported SMF Format 0 MIDI clip: " + target.getFileName());
    return ok;
}

bool NovationNocturnProcessor::saveWavStemToFile(int stemTrackIndex, const juce::File& target)
{
    const bool ok = ExportGenerator::renderLoopOptimizedWav(
        drumEngine_,
        sequencer_.getTracksSnapshot(),
        sequencer_.getEffectiveBpm(),
        sequencer_.getSwing(),
        stemTrackIndex,
        currentSampleRate_ > 8000.0 ? currentSampleRate_ : 44100.0,
        target);
    if (ok)
        setMidiNotice("Exported 2-pass loop WAV: " + target.getFileName());
    return ok;
}

void NovationNocturnProcessor::handleXfaderChange(int value)
{
    const int clamped = protocol::clampMidi8(value);
    sequencer_.setXfaderValue(clamped);
    const auto target = sequencer_.getXfaderTarget();
    if (target == CrossfaderTarget::Swing)
        sequencer_.setSwing(static_cast<int>(std::round((clamped / 255.0) * 65.0)));
    else if (target == CrossfaderTarget::MasterVolume)
        drumEngine_.setMasterVolume(clamped / 255.0f);
    else
        drumEngine_.setFxReturn(clamped / 255.0f);
    pushLog(true, NocturnMappingEngine::findControl(expandedControls_, "xfader"), "xfader", clamped);
}

void NovationNocturnProcessor::handleXfaderTouch(bool touched)
{
    virtualXfaderTouched_ = touched;
    pushLog(true, NocturnMappingEngine::findControl(expandedControls_, "xfaderTouch"),
            "xfaderTouch", touched ? 127 : 0);
}

void NovationNocturnProcessor::handleSelectPatternPreset(const juce::String& presetId)
{
    sequencer_.loadPatternPreset(presetId);
    syncHardwareLeds(true);
}

void NovationNocturnProcessor::handleSavePattern(const juce::String& name, const juce::String& projectTitle)
{
    sequencer_.saveCurrentPattern(name, projectTitle);
    const juce::String pName = name.trim().isNotEmpty() ? name.trim() : juce::String("Pattern");
    const juce::String proj = projectTitle.trim();
    setMidiNotice("Saved pattern \"" + pName + "\"" + (proj.isNotEmpty() ? (" (" + proj + ")") : juce::String{}) + " in plugin state.");
}

void NovationNocturnProcessor::handleLoadSavedPattern(const juce::String& id)
{
    if (sequencer_.loadSavedPattern(id))
    {
        syncHardwareLeds(true);
        setMidiNotice("Loaded saved pattern.");
    }
}

void NovationNocturnProcessor::processIncomingMidiCc(int channelOneBased, int ccNum, int value, const juce::String&)
{
    {
        const juce::ScopedLock sl(noticeLock_);
        detectedMidiInfo_ = "Ch " + juce::String(channelOneBased) + " (" +
                            formatHexByte(protocol::midiCcStatus(channelOneBased)) +
                            ") | CC " + juce::String(ccNum) + " = " + juce::String(value);
    }

    auto chase = sequencer_.getChaseSettings();
    if (chase.autoDetectChannel && chase.midiOutChannel != channelOneBased)
    {
        chase.midiOutChannel = channelOneBased;
        sequencer_.setChaseSettings(chase);
    }

    // Allow remapped DAW profile CC numbers (e.g. MASCHINE CC 14-21 / BITWIG CC 20-27) to drive controls directly
    int effectiveCc = ccNum;
    if (dawProfile_ != DawProfile::Default)
    {
        for (const auto& ctrl : expandedControls_)
        {
            if (ctrl.midiKind == "Cc" && ctrl.midiNum == ccNum && ctrl.ctrlInNum >= 0)
            {
                effectiveCc = ctrl.ctrlInNum;
                break;
            }
        }
    }

    auto decodeRawDelta = [](int v) -> int
    {
        // Two's complement 7-bit (1..63 = +1..+63, 65..127 = -63..-1)
        if (v == 0 || v == 64) return 0;
        return (v < 64) ? v : (v - 128);
    };

    // 1. K1-K8 Encoders (CC 64..71 or active DAW profile CC range)
    if (effectiveCc >= protocol::kKnobInBase && effectiveCc < protocol::kKnobInBase + 8)
    {
        const int idx = effectiveCc - protocol::kKnobInBase;
        const auto attr = static_cast<KnobAttribute>(sequencer_.getSelectedAttrIndex());
        const float fineScale = sequencer_.isShiftActive() ? 0.1f : 1.0f;

        // Hold step + turn K1-K8 sets that step's velocity directly
        const int held = heldStep_.load();
        if (held >= 0 && held < 64)
        {
            const auto trk = sequencer_.getTrackSnapshot(sequencer_.getSelectedSample());
            const int curVel = trk.velocities[static_cast<size_t>(held)];
            const int nextVel = (chase.encoderMode == EncoderMode::Raw)
                ? juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity, curVel + decodeRawDelta(value))
                : juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity, value);
            sequencer_.setStepVelocity(sequencer_.getSelectedSample(), held, nextVel);
            sendAndLogMidiOut(protocol::kSpeedDialOut, nextVel, "Hold Step " + juce::String(held + 1) + " Vel", nullptr);
            return;
        }

        float nextVal = static_cast<float>(value);
        int rawDelta = 0;
        if (chase.encoderMode == EncoderMode::Raw)
        {
            rawDelta = decodeRawDelta(value);
            const float cur = sequencer_.getTrackSnapshot(idx).params.getFloat(attr);
            nextVal = juce::jlimit(0.0f, 127.0f, cur + static_cast<float>(rawDelta) * fineScale);
        }

        sequencer_.setKnobParamFloat(idx, attr, nextVal);
        const int ledVal = protocol::clampMidi7(static_cast<int>(std::round(nextVal)));
        const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "knob" + juce::String(idx));
        pushLog(true, ctrl, "knob" + juce::String(idx), ledVal, rawDelta, ccNum, channelOneBased);
        driverBridge_.sendRingMode(static_cast<uint8_t>(protocol::kKnobOutBase + idx),
                                   getKnobAttributes()[static_cast<size_t>(attr)].ringMode);
        sendAndLogMidiOut(protocol::kKnobOutBase + idx, ledVal, "knob" + juce::String(idx) + " LED", ctrl);
        if (chase.autoSelectOnKnobTurn && sequencer_.getSelectedSample() != idx)
        {
            sequencer_.setSelectedSample(idx);
            syncHardwareLeds(true);
        }
        return;
    }

    // 2. K1-K8 Touch sensors (CC 95..102 or active DAW profile CC range)
    if (effectiveCc >= protocol::kKnobTouchBase && effectiveCc < protocol::kKnobTouchBase + 8)
    {
        const int idx = effectiveCc - protocol::kKnobTouchBase;
        if (value >= 64 && sequencer_.getSelectedSample() != idx)
        {
            sequencer_.setSelectedSample(idx);
            syncHardwareLeds(true);
            if (!sequencer_.isEffectivePlaying()) auditionSample(idx);
        }
        pushLog(true, NocturnMappingEngine::findControl(expandedControls_, "knob" + juce::String(idx) + "Touch"),
                "knob" + juce::String(idx) + "Touch", value, 0, ccNum, channelOneBased);
        return;
    }

    // 3. 16 Buttons B1-B16 (CC 112..127)
    if (effectiveCc >= protocol::kButtonInBase && effectiveCc < protocol::kButtonInBase + 16)
    {
        const int localBtn = effectiveCc - protocol::kButtonInBase;
        const bool isPress = (value >= 64);

        if (sequencer_.isShiftActive())
        {
            if (!isPress) return;
            shiftActionUsed_ = true;
            if (localBtn < 4) handleSelectPage(localBtn);
            else if (localBtn == protocol::kBankToggleBtn) handleToggleBank(); // SHIFT + B5
            else if (localBtn == 7) handleToggleFollowPlayhead();
            else if (localBtn == 13) handleSetTrackLength(sequencer_.getSelectedSample(), StepLength::Steps16);
            else if (localBtn == 14) handleSetTrackLength(sequencer_.getSelectedSample(), StepLength::Steps32);
            else if (localBtn == 15) handleSetTrackLength(sequencer_.getSelectedSample(), StepLength::Steps64);
            pushLog(true, NocturnMappingEngine::findControl(expandedControls_, "button" + juce::String(localBtn)),
                    "SHIFT+B" + juce::String(localBtn + 1), value, 0, ccNum, channelOneBased);
            return;
        }

        const int activeSample = sequencer_.getSelectedSample();
        const int globalIdx = sequencer_.getActivePage() * 16 + localBtn;

        if (!isPress)
        {
            handleStepHoldEnd(globalIdx);
            return;
        }

        handleStepHoldStart(globalIdx);
        sequencer_.toggleStep(activeSample, globalIdx);
        const bool isOn = sequencer_.getTrackSnapshot(activeSample).steps[static_cast<size_t>(globalIdx)];
        const int nextLed = isOn ? chase.ledOnValue : 0;
        const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "button" + juce::String(localBtn));
        pushLog(true, ctrl, "step" + juce::String(globalIdx + 1), value, 0, ccNum, channelOneBased);
        sendAndLogMidiOut(protocol::kButtonOutBase + localBtn, nextLed,
                          "step" + juce::String(globalIdx + 1) + " LED", ctrl);
        return;
    }

    // 4. Speed Dial Encoder (CC 74 or active DAW profile CC)
    if (effectiveCc == protocol::kSpeedDialIn)
    {
        const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "speedDial");
        const int rawDelta = (chase.encoderMode == EncoderMode::Raw) ? decodeRawDelta(value) : 0;

        // Direct hardware velocity edit while any step button is held
        const int held = heldStep_.load();
        if (held >= 0 && held < 64)
        {
            const auto trk = sequencer_.getTrackSnapshot(sequencer_.getSelectedSample());
            const int curVel = trk.velocities[static_cast<size_t>(held)];
            const int nextVel = (chase.encoderMode == EncoderMode::Raw)
                ? juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity, curVel + rawDelta)
                : juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity, value);
            sequencer_.setStepVelocity(sequencer_.getSelectedSample(), held, nextVel);
            pushLog(true, ctrl, "Step " + juce::String(held + 1) + " Vel", nextVel, rawDelta, ccNum, channelOneBased);
            sendAndLogMidiOut(protocol::kSpeedDialOut, nextVel, "speedDial Vel LED", ctrl);
            return;
        }

        virtualSpeedDial_ = (chase.encoderMode == EncoderMode::Raw)
            ? protocol::clampMidi7(virtualSpeedDial_ + rawDelta)
            : value;

        if (sequencer_.isShiftActive())
        {
            shiftActionUsed_ = true;
            const auto nextLen = dialValToStepLength(virtualSpeedDial_);
            if (nextLen != sequencer_.getTrackSnapshot(sequencer_.getSelectedSample()).stepLength)
                handleSetTrackLength(sequencer_.getSelectedSample(), nextLen);
            pushLog(true, ctrl, "SHIFT speedDial (" + juce::String(static_cast<int>(nextLen)) + "st)", virtualSpeedDial_, rawDelta, ccNum, channelOneBased);
            return;
        }

        const auto indices = getAttributeIndicesForBank(sequencer_.getActiveBank());
        if (indices.empty()) return;
        const int count = static_cast<int>(indices.size());
        const int pos = (chase.encoderMode == EncoderMode::Raw)
            ? juce::jlimit(0, count - 1, [&]() {
                int curPos = 0;
                for (int i = 0; i < count; ++i)
                    if (indices[static_cast<size_t>(i)] == sequencer_.getSelectedAttrIndex()) { curPos = i; break; }
                return curPos + (rawDelta > 0 ? 1 : (rawDelta < 0 ? -1 : 0));
            }())
            : juce::jlimit(0, count - 1, static_cast<int>(std::floor((value / 128.0) * count)));

        const int attrIdx = indices[static_cast<size_t>(pos)];
        const bool changed = attrIdx != sequencer_.getSelectedAttrIndex();
        sequencer_.setSelectedAttrIndex(attrIdx);
        pushLog(true, ctrl, "speedDial", virtualSpeedDial_, rawDelta, ccNum, channelOneBased);
        sendAndLogMidiOut(protocol::kSpeedDialOut, computeSpeedDialLedPos(), "speedDial LED", ctrl);
        if (changed) syncHardwareLeds(true);
        return;
    }

    // 5. Speed Dial Push Button (CC 81 or active DAW profile CC) - Quick tap: Play/Stop | Double-tap: Bank 1/2 | Hold: SHIFT
    if (effectiveCc == protocol::kSpeedDialButtonIn)
    {
        handleSequencerSpeedDialButton(value >= 64);
        return;
    }

    // 6. Crossfader 8-bit sequence [72, 73] (or active DAW profile crossfader CC)
    if (dawProfile_ != DawProfile::Default)
    {
        if (const auto* xfCtrl = NocturnMappingEngine::findControl(expandedControls_, "xfader"))
        {
            if (xfCtrl->midiKind == "Cc" && xfCtrl->midiNum == ccNum)
            {
                handleXfaderChange(value * 2);
                return;
            }
        }
    }
    if (ccNum == protocol::kXfaderCoarseIn)
    {
        xfaderCoarse_ = value;
        handleXfaderChange(value * 2);
        return;
    }
    if (ccNum == protocol::kXfaderFineIn)
    {
        handleXfaderChange(std::min(255, xfaderCoarse_ * 2 + (value >= 64 ? 1 : 0)));
    }
}

void NovationNocturnProcessor::setVirtualKnob(int idx, int val, int delta)
{
    if (idx < 0 || idx >= 8) return;
    virtualKnobs_[static_cast<size_t>(idx)] = protocol::clampMidi7(val);
    const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "knob" + juce::String(idx));
    pushLog(true, ctrl, "knob" + juce::String(idx), val, delta);
    if (activeTab_.load() == ActiveTab::Controller && ctrl && ctrl->midiNum >= 0)
        sendMidiCcBoth(ctrl->midiChannel >= 0 ? (ctrl->midiChannel + 1) : sequencer_.getChaseSettings().midiOutChannel,
                       ctrl->midiNum, val);
}

void NovationNocturnProcessor::setVirtualButton(int idx, bool pressed)
{
    if (idx < 0 || idx >= 16) return;
    const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "button" + juce::String(idx));
    if (ctrl && ctrl->mode == "Raw")
    {
        virtualButtons_[static_cast<size_t>(idx)] = pressed;
        pushLog(true, ctrl, "button" + juce::String(idx), pressed ? 127 : 0);
        return;
    }
    if (!pressed) return;
    const bool next = !virtualButtons_[static_cast<size_t>(idx)];
    virtualButtons_[static_cast<size_t>(idx)] = next;
    pushLog(true, ctrl, "button" + juce::String(idx), next ? 127 : 0);
}

void NovationNocturnProcessor::setVirtualSpeedDial(int val, int delta)
{
    virtualSpeedDial_ = protocol::clampMidi7(val);
    pushLog(true, NocturnMappingEngine::findControl(expandedControls_, "speedDial"), "speedDial", val, delta);
}

void NovationNocturnProcessor::setVirtualSpeedDialTouch(bool touched)
{
    virtualSpeedDialTouched_ = touched;
    if (const auto* ctrl = NocturnMappingEngine::findControl(expandedControls_, "speedDialTouch"))
        pushLog(true, ctrl, "speedDialTouch", touched ? 127 : 0);
}

void NovationNocturnProcessor::setVirtualSpeedDialButton(bool pressed)
{
    virtualSpeedDialButton_ = pressed;
    pushLog(true, NocturnMappingEngine::findControl(expandedControls_, "speedDialButton"), "speedDialButton", pressed ? 127 : 0);
}

void NovationNocturnProcessor::resetVirtualSurface()
{
    virtualKnobs_.fill(0);
    virtualButtons_.fill(false);
    virtualSpeedDial_ = 0;
    sequencer_.setXfaderValue(0);
}

void NovationNocturnProcessor::simulateVirtualFeedback()
{
    juce::Random rng;
    for (int i = 0; i < 8; ++i) virtualKnobs_[static_cast<size_t>(i)] = rng.nextInt(128);
    for (int i = 0; i < 16; ++i) virtualButtons_[static_cast<size_t>(i)] = rng.nextFloat() > 0.55f;
    virtualSpeedDial_ = rng.nextInt(128);
    pushLog(false, NocturnMappingEngine::findControl(expandedControls_, "knob0"), "knob0", virtualKnobs_[0]);
    pushLog(false, NocturnMappingEngine::findControl(expandedControls_, "button0"), "button0", virtualButtons_[0] ? 127 : 0);
    pushLog(false, NocturnMappingEngine::findControl(expandedControls_, "speedDial"), "speedDial", virtualSpeedDial_);
}

bool NovationNocturnProcessor::isMidiMode() const
{
    return NocturnMappingEngine::isMidiInterface(configVar_);
}

void NovationNocturnProcessor::selectConfigPreset(PresetKey key)
{
    presetKey_ = key;
    dawProfile_ = DawProfile::Default;
    configJson_ = NocturnMappingEngine::getPresetJson(key);
    juce::var parsed;
    std::vector<ExpandedControl> ctrls;
    juce::String err;
    if (NocturnMappingEngine::parseConfig(configJson_, parsed, ctrls, err))
    {
        configVar_ = parsed;
        expandedControls_ = std::move(ctrls);
        configError_.clear();
    }
    (void)NocturnMappingEngine::getPresetMeta(key);
}

void NovationNocturnProcessor::selectDawProfile(DawProfile profile)
{
    if (profile == DawProfile::Default)
    {
        selectConfigPreset(PresetKey::NocturnMidi);
        return;
    }

    dawProfile_ = profile;
    presetKey_ = PresetKey::NocturnMidi;
    configJson_ = NocturnMappingEngine::getDawProfileJson(profile);

    juce::var parsed;
    std::vector<ExpandedControl> ctrls;
    juce::String err;
    if (NocturnMappingEngine::parseConfig(configJson_, parsed, ctrls, err))
    {
        configVar_ = parsed;
        expandedControls_ = std::move(ctrls);
        configError_.clear();
    }

    const auto meta = NocturnMappingEngine::getDawProfileMeta(profile);

    auto chase = sequencer_.getChaseSettings();
    chase.midiOutChannel = meta.defaultChannelOneIdx;
    chase.autoDetectChannel = false;
    sequencer_.setChaseSettings(chase);

    syncHardwareLeds(true);
    setMidiNotice("Loaded " + juce::String(meta.label) + " DAW profile (" + meta.filename + "): " + meta.summary);
}

void NovationNocturnProcessor::updateConfigJson(const juce::String& rawJson)
{
    configJson_ = rawJson;
    juce::var parsed;
    std::vector<ExpandedControl> ctrls;
    juce::String err;
    if (NocturnMappingEngine::parseConfig(rawJson, parsed, ctrls, err))
    {
        configVar_ = parsed;
        expandedControls_ = std::move(ctrls);
        configError_.clear();
    }
    else
    {
        configError_ = err;
    }
}

std::vector<SignalLogEntry> NovationNocturnProcessor::getLogsSnapshot() const
{
    const juce::ScopedLock sl(logLock_);
    return { logs_.begin(), logs_.end() };
}

void NovationNocturnProcessor::clearLogs()
{
    const juce::ScopedLock sl(logLock_);
    logs_.clear();
}

juce::String NovationNocturnProcessor::getDetectedMidiInfo() const
{
    const juce::ScopedLock sl(noticeLock_);
    return detectedMidiInfo_;
}

juce::String NovationNocturnProcessor::getMidiNotice() const
{
    const juce::ScopedLock sl(noticeLock_);
    return midiNotice_;
}

void NovationNocturnProcessor::setMidiNotice(const juce::String& msg)
{
    const juce::ScopedLock sl(noticeLock_);
    midiNotice_ = msg;
}

void NovationNocturnProcessor::clearMidiNotice()
{
    const juce::ScopedLock sl(noticeLock_);
    midiNotice_.clear();
}

void NovationNocturnProcessor::connectPreferredMidi()
{
    juce::String msg;
    const bool ok = driverBridge_.openPreferredPorts(msg);
    if (ok)
    {
        clearMidiNotice();
        syncHardwareLeds(true);
    }
    else
    {
        setMidiNotice(msg);
    }
}

void NovationNocturnProcessor::applyTransportBackend(TransportBackend backend)
{
    auto chase = sequencer_.getChaseSettings();
    chase.transportBackend = backend;
    sequencer_.setChaseSettings(chase);
    driverBridge_.setTransportBackend(backend);

    if (backend == TransportBackend::Auto || backend == TransportBackend::DirectUsb)
    {
        if (driverBridge_.startDirectUsb())
        {
            setMidiNotice("Direct USB connected: " + driverBridge_.getActiveTransportName());
            syncHardwareLeds(true);
        }
        else if (backend == TransportBackend::DirectUsb)
        {
            setMidiNotice("Nocturn USB device (VID 0x1235 / PID 0x000A) not found yet. Plug in hardware or choose Auto/MIDI.");
        }
    }
    else
    {
        driverBridge_.stopDirectUsb();
        if (backend == TransportBackend::Osc)
            driverBridge_.connectOsc(protocol::kOscHostIp, protocol::kOscOutPort, protocol::kOscInPort);
        else
            connectPreferredMidi();
    }
}

void NovationNocturnProcessor::setSyncToHost(bool sync)
{
    const bool effective = isStandalone() ? false : true;
    syncToHost_.store(effective || sync);
    if (!effective)
        clearMidiNotice();
}

void NovationNocturnProcessor::handleTogglePlayRequest()
{
    if (!isStandalone() || sequencer_.isHostSyncActive())
    {
        setMidiNotice("Always synced to DAW host transport - press Play/Stop in your DAW.");
        return;
    }
    sequencer_.togglePlay();
}

void NovationNocturnProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto* root = new juce::DynamicObject();
    root->setProperty("version", NOCTURN_APP_VERSION);
    root->setProperty("sequencer", sequencer_.toStateVar());
    root->setProperty("presetKey", static_cast<int>(presetKey_));
    root->setProperty("dawProfile", static_cast<int>(dawProfile_));
    root->setProperty("configJson", configJson_);
    root->setProperty("syncToHost", syncToHost_.load());

    const juce::String json = juce::JSON::toString(juce::var(root), false);
    juce::MemoryOutputStream stream(destData, false);
    stream.writeString(json);
}

void NovationNocturnProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    const juce::String json = stream.readString();
    const auto parsed = juce::JSON::parse(json);
    auto* root = parsed.getDynamicObject();
    if (!root) return;

    if (root->hasProperty("sequencer"))
        sequencer_.fromStateVar(root->getProperty("sequencer"));
    if (root->hasProperty("presetKey"))
        presetKey_ = static_cast<PresetKey>(juce::jlimit(0, 2, static_cast<int>(root->getProperty("presetKey"))));
    if (root->hasProperty("dawProfile"))
        dawProfile_ = static_cast<DawProfile>(juce::jlimit(0, 2, static_cast<int>(root->getProperty("dawProfile"))));
    if (root->hasProperty("configJson"))
        updateConfigJson(root->getProperty("configJson").toString());
    if (root->hasProperty("syncToHost"))
        syncToHost_.store(isStandalone() ? false : true);
    else
        syncToHost_.store(!isStandalone());
}

juce::AudioProcessorEditor* NovationNocturnProcessor::createEditor()
{
    return new NovationNocturnEditor(*this);
}

} // namespace nocturn

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new nocturn::NovationNocturnProcessor();
}
