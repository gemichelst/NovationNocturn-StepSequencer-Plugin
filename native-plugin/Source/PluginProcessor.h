#pragma once

#include <JuceHeader.h>
#include <array>
#include <deque>
#include <functional>
#include <vector>
#include "Drivers/NocturnProtocol.h"
#include "Drivers/NocturnMappingEngine.h"
#include "Drivers/NocturnDriverBridge.h"
#include "Sequencer/SequencerEngine.h"
#include "DSP/DrumEngine.h"

namespace nocturn
{

enum class ActiveTab { Sequencer = 0, Controller, Config, Daemon, Help };

class NovationNocturnProcessor : public juce::AudioProcessor,
                                 private juce::Timer
{
public:
    NovationNocturnProcessor();
    ~NovationNocturnProcessor() override;

    // juce::AudioProcessor
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "NOCTURN.sequencer"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Public subsystem accessors
    SequencerEngine& getSequencer() noexcept { return sequencer_; }
    const SequencerEngine& getSequencer() const noexcept { return sequencer_; }
    DrumEngine& getDrumEngine() noexcept { return drumEngine_; }
    NocturnDriverBridge& getDriverBridge() noexcept { return driverBridge_; }
    juce::AudioProcessorValueTreeState& getApvts() noexcept { return apvts_; }

    // Hardware & Sequencer actions (matching src/App.tsx)
    void syncHardwareLeds(bool logSummary = false, int pageOverride = -1, int shiftOverride = -1);
    void testLedSweep();
    int getSweepStep() const noexcept { return sweepStep_.load(); }
    void auditionSample(int trackIndex);
    void handleLoadCustomSample(int trackIndex, const juce::File& file);
    void handleResetCustomSample(int trackIndex);

    void handleKnobParamChange(int trackIndex, KnobAttribute attr, int value, int delta);
    void handleKnobParamFloatChange(int trackIndex, KnobAttribute attr, float value, float delta);
    void handleKnobTouch(int trackIndex, bool touched);
    void handleStepToggle(int trackIndex, int globalStepIdx);
    void handleStepHoldStart(int globalStepIdx);
    void handleStepHoldEnd(int globalStepIdx);
    int  getHeldStep() const noexcept { return heldStep_.load(); }
    void handleSpeedDialSequencerChange(int nextVal, int delta);
    void handleSequencerSpeedDialButton(bool pressed);
    void handleSelectAttrIndex(int idx);
    void handleSelectBank(KnobBank bank);
    void handleToggleBank();
    void handleSelectSample(int idx, bool triggerSound = false);
    void handleSelectPage(int page);
    void handleSetTrackLength(int trackIndex, StepLength len);
    void handleSetAllTracksLength(StepLength len);
    void handleSetTrackMidiNote(int trackIndex, int midiNote);
    void handleSetTrackOutputRoute(int trackIndex, OutputRoute route);
    void handleCopyPageToNext(int trackIndex, int fromPage);
    void handleToggleFollowPlayhead();
    void handleToggleShift();
    void handleClearTrack(int trackIndex);
    void handleXfaderChange(int value);
    void handleXfaderTouch(bool touched);
    void handleSelectPatternPreset(const juce::String& presetId);
    void handleSavePattern(const juce::String& name, const juce::String& projectTitle = {});
    void handleLoadSavedPattern(const juce::String& id);

    // Drag-and-drop & file export helpers (SMF Format 0 MIDI + 2-pass loop-optimized WAV)
    juce::File exportMidiToTempFile();
    juce::File exportWavToTempFile(int stemTrackIndex);
    bool saveMidiClipToFile(const juce::File& target);
    bool saveWavStemToFile(int stemTrackIndex, const juce::File& target);

    // Virtual Controller tab state & handlers
    ActiveTab getActiveTab() const noexcept { return activeTab_.load(); }
    void setActiveTab(ActiveTab tab) { activeTab_.store(tab); }
    void setVirtualKnob(int idx, int val, int delta);
    void setVirtualButton(int idx, bool pressed);
    void setVirtualSpeedDial(int val, int delta);
    void setVirtualSpeedDialTouch(bool touched);
    void setVirtualSpeedDialButton(bool pressed);
    void resetVirtualSurface();
    void simulateVirtualFeedback();
    std::array<int, 8> getVirtualKnobs() const { return virtualKnobs_; }
    std::array<bool, 8> getVirtualKnobTouches() const { return virtualKnobTouches_; }
    std::array<bool, 16> getVirtualButtons() const { return virtualButtons_; }
    int getVirtualSpeedDial() const noexcept { return virtualSpeedDial_; }
    bool getVirtualSpeedDialTouched() const noexcept { return virtualSpeedDialTouched_; }
    bool getVirtualSpeedDialButton() const noexcept { return virtualSpeedDialButton_; }
    bool getVirtualXfaderTouched() const noexcept { return virtualXfaderTouched_; }

    // Config & Mappings tab
    PresetKey getPresetKey() const noexcept { return presetKey_; }
    DawProfile getDawProfile() const noexcept { return dawProfile_; }
    const juce::var& getConfigVar() const noexcept { return configVar_; }
    const juce::String& getConfigJson() const noexcept { return configJson_; }
    const juce::String& getConfigError() const noexcept { return configError_; }
    const std::vector<ExpandedControl>& getExpandedControls() const noexcept { return expandedControls_; }
    bool isMidiMode() const;
    void selectConfigPreset(PresetKey key);
    void selectDawProfile(DawProfile profile);
    void updateConfigJson(const juce::String& rawJson);

    // Daemon tab
    PlistSettings& getPlistSettings() noexcept { return plistSettings_; }
    const PlistSettings& getPlistSettings() const noexcept { return plistSettings_; }

    // Live Signal Monitor & Notice bar
    std::vector<SignalLogEntry> getLogsSnapshot() const;
    void clearLogs();
    juce::String getDetectedMidiInfo() const;
    juce::String getMidiNotice() const;
    void setMidiNotice(const juce::String& msg);
    void clearMidiNotice();
    void connectPreferredMidi();
    void applyTransportBackend(TransportBackend backend);
    bool isStandalone() const noexcept { return wrapperType == wrapperType_Standalone; }
    bool isSyncToHost() const noexcept { return !isStandalone(); }
    void setSyncToHost(bool sync);
    void handleTogglePlayRequest();

    // Callbacks triggered by incoming MIDI (host or device)
    void processIncomingMidiCc(int channelOneBased, int ccNum, int value, const juce::String& sourceName);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    int computeSpeedDialLedPos() const;
    void pushLog(bool isInbound,
                 const ExpandedControl* ctrl,
                 const juce::String& fallbackName,
                 int value,
                 int rawDelta = 0,
                 int overrideCcNum = -1,
                 int channelOverride = -1);
    void sendAndLogMidiOut(int ccNum, int value, const juce::String& label, const ExpandedControl* ctrl = nullptr);
    void sendMidiCcBoth(int channelOneBased, int ccNum, int value);
    void timerCallback() override;

    juce::AudioProcessorValueTreeState apvts_;
    SequencerEngine     sequencer_;
    DrumEngine          drumEngine_;
    NocturnDriverBridge driverBridge_;

    // Host MIDI out FIFO (audio thread drains into MidiBuffer)
    juce::AbstractFifo   hostMidiFifo_ { 256 };
    std::array<juce::MidiMessage, 256> hostMidiBuf_ {};

    // Visual step event queue (audio thread -> message thread)
    juce::AbstractFifo   visualFifo_ { 64 };
    std::array<SequencerEngine::VisualStepEvent, 64> visualBuf_ {};

    // Incoming host MIDI CC FIFO (audio thread -> message thread)
    struct IncomingCcMsg { int ch; int cc; int val; };
    juce::AbstractFifo   inMidiFifo_ { 128 };
    std::array<IncomingCcMsg, 128> inMidiBuf_ {};

    // Audio-thread pending live MIDI Note Offs
    struct PendingNoteOff { int64_t remainingSamples; int channel; int note; };
    std::vector<PendingNoteOff> pendingNoteOffs_;

    // Reusable audio-thread scratch vectors (pre-reserved in prepareToPlay)
    std::vector<SequencerEngine::StepHit>         scratchHits_;
    std::vector<SequencerEngine::VisualStepEvent> scratchVisuals_;

    // Overlap-safe per-button & speed-dial LED restore timestamps (ms)
    std::array<int64_t, 16> gateRestoreDeadlineMs_ {};
    int64_t                 dialRestoreDeadlineMs_ = 0;

    // LED Sweep state
    std::atomic<int> sweepStep_ { -1 };
    int64_t          nextSweepStepMs_ = 0;

    // Speed Dial SHIFT tap/hold & double-tap Bank toggle tracking
    int64_t          shiftPressTimeMs_  = 0;
    int64_t          lastSpeedTapMs_    = 0;
    bool             shiftActionUsed_   = false;
    std::atomic<int> heldStep_          { -1 };
    int              xfaderCoarse_      = 0;

    // Virtual Controller state
    std::array<int, 8>   virtualKnobs_       { 24, 48, 64, 90, 110, 52, 76, 32 };
    std::array<bool, 8>  virtualKnobTouches_ {};
    std::array<bool, 16> virtualButtons_     { true, false, false, true, false, false, false, false, true, false, false, false, false, false, false, false };
    int                  virtualSpeedDial_        = 64;
    bool                 virtualSpeedDialTouched_ = false;
    bool                 virtualSpeedDialButton_  = false;
    bool                 virtualXfaderTouched_    = false;

    // Config & Mapping state
    PresetKey                    presetKey_ = PresetKey::NocturnMidi;
    DawProfile                   dawProfile_ = DawProfile::Default;
    juce::var                    configVar_;
    juce::String                 configJson_;
    juce::String                 configError_;
    std::vector<ExpandedControl> expandedControls_;
    PlistSettings                plistSettings_;

    // Active tab & notices
    std::atomic<ActiveTab> activeTab_  { ActiveTab::Sequencer };
    std::atomic<bool>      syncToHost_ { true };
    bool                   wasEffectivePlaying_ = false;
    mutable juce::CriticalSection logLock_;
    std::deque<SignalLogEntry>    logs_;
    uint64_t                      logSeq_ = 0;
    static constexpr size_t       kMaxLogs = 48;

    mutable juce::CriticalSection noticeLock_;
    juce::String detectedMidiInfo_;
    juce::String midiNotice_;

    double currentSampleRate_ = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NovationNocturnProcessor)
};

} // namespace nocturn
