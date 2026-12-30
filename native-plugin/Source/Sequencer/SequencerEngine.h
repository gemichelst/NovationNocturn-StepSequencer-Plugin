#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <vector>
#include "SequencerTypes.h"
#include "PatternPresets.h"

namespace nocturn
{

/**
 * Sample-accurate polymetric 16/32/64-step sequencer engine.
 * Owns tracks, transport, swing, SHIFT mode, active page, follow-playhead,
 * pattern presets, saved patterns bank, and LED chase settings.
 */
class SequencerEngine
{
public:
    SequencerEngine();

    // Thread-safe snapshots for UI rendering
    std::array<SampleTrack, 8> getTracksSnapshot() const;
    SampleTrack getTrackSnapshot(int index) const;
    int getSelectedSample() const noexcept { return selectedSample_.load(); }
    int getSelectedAttrIndex() const noexcept { return selectedAttrIndex_.load(); }
    KnobBank getActiveBank() const noexcept { return activeBank_.load(); }
    int getActivePage() const noexcept { return activePage_.load(); }
    bool isFollowPlayhead() const noexcept { return followPlayhead_.load(); }
    bool isShiftActive() const noexcept { return shiftActive_.load(); }
    bool isPlaying() const noexcept { return isPlaying_.load(); }
    bool isEffectivePlaying() const noexcept { return effectivePlaying_.load(); }
    bool isHostSyncActive() const noexcept { return hostSyncActive_.load(); }
    int getCurrentStep() const noexcept { return currentStep_.load(); }
    int getBpm() const noexcept { return bpm_.load(); }
    double getEffectiveBpm() const noexcept { return effectiveBpm_.load(); }
    int getSwing() const noexcept { return swing_.load(); }
    int getXfaderValue() const noexcept { return xfaderValue_.load(); }
    CrossfaderTarget getXfaderTarget() const noexcept { return xfaderTarget_.load(); }
    LedChaseSettings getChaseSettings() const;
    juce::String getPatternPresetId() const;

    // Transport / Mutators
    void setPlaying(bool play);
    void togglePlay();
    void setBpm(int bpm);
    void setSwing(int swing);
    void setXfaderTarget(CrossfaderTarget target);
    void setXfaderValue(int val);
    void setSelectedSample(int index);
    void setSelectedAttrIndex(int index);
    void setActiveBank(KnobBank bank);
    void toggleBank();
    void setActivePage(int page);
    void setFollowPlayhead(bool follow);
    void toggleFollowPlayhead();
    void setShiftActive(bool active);
    void toggleShift();
    void setChaseSettings(const LedChaseSettings& s);

    void toggleStep(int trackIndex, int globalStepIdx);
    void setStep(int trackIndex, int globalStepIdx, bool on);
    void setStepVelocity(int trackIndex, int globalStepIdx, int vel);
    void setKnobParam(int trackIndex, KnobAttribute attr, int value);
    void setKnobParamFloat(int trackIndex, KnobAttribute attr, float value);
    void setTrackMidiNote(int trackIndex, int midiNote);
    void setTrackOutputRoute(int trackIndex, OutputRoute route);
    void toggleMute(int trackIndex);
    void setMuted(int trackIndex, bool muted);
    void clearTrack(int trackIndex);
    void setTrackLength(int trackIndex, StepLength len);
    void setAllTracksLength(StepLength len);
    void copyPageToNext(int trackIndex, int fromPage);
    void setTrackCustomSample(int trackIndex, const juce::String& name, const juce::String& path);
    void clearTrackCustomSample(int trackIndex);

    // Presets & Saved Pattern Bank
    void loadPatternPreset(const juce::String& presetId);
    std::vector<SavedPattern> getSavedPatterns() const;
    void saveCurrentPattern(const juce::String& name, const juce::String& projectTitle = {});
    bool loadSavedPattern(const juce::String& id);
    void deleteSavedPattern(const juce::String& id);
    int importPatternsFromJson(const juce::String& jsonText);
    juce::String exportPatternsToJson() const;

    // DAW state serialization
    juce::var toStateVar() const;
    void fromStateVar(const juce::var& v);

    // Audio-thread tick: advances clock by numSamples, calls onStep(track, sampleOffset, velocity)
    struct StepHit
    {
        int trackIndex = 0;
        int sampleOffset = 0;
        int velocity = 96;
    };

    struct VisualStepEvent
    {
        int    globalStep = 0;
        double stepDurSec = 0.125;
    };

    void advanceClock(double sampleRate,
                      int numSamples,
                      bool hasHostPlayHead,
                      bool hostPlaying,
                      bool hasHostBpm,
                      double hostBpm,
                      bool hasHostPpq,
                      double hostPpq,
                      bool syncToHost,
                      std::vector<StepHit>& outHits,
                      std::vector<VisualStepEvent>& outVisualEvents);

private:
    void applyLengthExpansion(SampleTrack& t, StepLength nextLength);

    mutable juce::CriticalSection lock_;
    std::array<SampleTrack, 8> tracks_;
    std::vector<SavedPattern>  savedPatterns_;
    LedChaseSettings           chaseSettings_;
    juce::String               patternPresetId_ = "house";

    std::atomic<int>              selectedSample_    { 0 };
    std::atomic<int>              selectedAttrIndex_ { 0 };
    std::atomic<KnobBank>         activeBank_        { KnobBank::Bank1 };
    std::atomic<int>              activePage_        { 0 };
    std::atomic<bool>             followPlayhead_    { true };
    std::atomic<bool>             shiftActive_       { false };
    std::atomic<bool>             isPlaying_         { false };
    std::atomic<bool>             effectivePlaying_  { false };
    std::atomic<bool>             hostSyncActive_    { false };
    std::atomic<int>              currentStep_       { -1 };
    std::atomic<int>              bpm_               { 124 };
    std::atomic<double>           effectiveBpm_      { 124.0 };
    std::atomic<int>              swing_             { 12 };
    std::atomic<int>              xfaderValue_       { 48 };
    std::atomic<CrossfaderTarget> xfaderTarget_      { CrossfaderTarget::Swing };

    // Audio-thread clock state
    double  sampleAccum_     = 0.0;
    int     nextGlobalStep_  = 0;
    bool    wasPlaying_      = false;
    bool    wasHostPpq_      = false;
    int64_t nextPpqStep_     = 0;
    double  expectedNextPpq_ = 0.0;
};

} // namespace nocturn
