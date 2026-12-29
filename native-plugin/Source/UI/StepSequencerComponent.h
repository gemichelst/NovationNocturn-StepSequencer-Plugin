#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>
#include "../PluginProcessor.h"
#include "RotaryEncoderComponent.h"

namespace nocturn
{

/**
 * 1:1 native JUCE port of src/components/StepSequencerTab.tsx:
 * - Transport & Pattern Bar (Play/Stop, Step XX/YY w/ beat pulse, BPM, Swing, Host Sync, Preset, MIDI Config)
 * - Saved Patterns Bank (save, load, delete, JSON export/import)
 * - Main Hardware Surface:
 *     - Selected Sample + Speed Dial Attribute Header (Sync LEDs, Trigger Hit, Clear Lane)
 *     - Speed Dial 9-Attribute Bar (VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, DLY)
 *     - K1-K8 Sample Encoder Cards w/ lane hit flash, Mute, Load WAV/MP3/OGG, Revert
 *     - Speed Dial Column (lg encoder, SHIFT toggle, Tap/Hold button)
 *     - Length (16/32/64), Apply to All, Page 1-4 w/ active indicator, Copy -> Next, Follow On/Off
 *     - Hardware Nocturn 16-LED Mirror Strip (CC 112-127, comet trail, ripple pulse)
 *     - 16 Physical Step Buttons (4x4 beat groups) OR SHIFT overlay
 *     - Per-Step Velocity Lane (12-127 vertical drag bars)
 *     - Running Light / MIDI Out Ch / LED ON Val / Blink Gate / USB Pace / Test LED Sweep / Checkboxes
 *     - Crossfader Bar (Swing / Master / FX Return)
 * - Full 8-Lane Overview Matrix (Page 16 vs Full 32/64 Steps)
 * - Hardware MIDI Map Footer Reference
 */
class StepSequencerComponent : public juce::Component,
                               public juce::SettableTooltipClient
{
public:
    explicit StepSequencerComponent(NovationNocturnProcessor& proc);

    void refresh(bool forceLayout = false);
    int getPreferredHeight() const noexcept;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

private:
    void layoutSections();
    void updateVelocityAtPoint(juce::Point<int> pt);
    void handleStepClick(int localIdx);
    void handleMatrixClick(juce::Point<int> pt);
    void updatePulseAnimation();

    NovationNocturnProcessor& proc_;

    // Transport bar
    juce::TextButton playBtn_        { "Play" };
    juce::Slider     bpmSlider_;
    juce::Slider     swingSlider_;
    juce::ToggleButton hostSyncToggle_ { "DAW Sync" };
    juce::ComboBox   presetCombo_;
    juce::TextButton midiCfgBtn_     { "MIDI Config" };

    // Saved patterns bar
    juce::TextEditor patternNameEd_;
    juce::TextEditor projectTitleEd_;
    juce::TextButton savePatternBtn_ { "Save Pattern" };
    juce::TextButton exportPatBtn_   { "Export" };
    juce::TextButton importPatBtn_   { "Import" };
    std::vector<std::unique_ptr<juce::TextButton>> savedPatLoadBtns_;
    std::vector<std::unique_ptr<juce::TextButton>> savedPatDelBtns_;

    // Main surface header buttons
    juce::TextButton syncLedsBtn_    { "Sync LEDs" };
    juce::TextButton triggerBtn_     { "Trigger Hit" };
    juce::TextButton clearLaneBtn_   { "Clear Lane" };

    // 9-attribute bar (VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, DLY)
    std::array<juce::TextButton, 9> attrBtns_;

    // K1-K8 encoders + action buttons
    std::array<std::unique_ptr<RotaryEncoderComponent>, 8> trackKnobs_;
    std::array<juce::TextButton, 8> trackSelectBtns_;
    std::array<juce::TextButton, 8> trackMuteBtns_;
    std::array<juce::TextButton, 8> trackLoadBtns_;
    std::array<juce::TextButton, 8> trackRevertBtns_;

    // Speed Dial column
    std::unique_ptr<RotaryEncoderComponent> speedDial_;
    juce::TextButton shiftToggleBtn_ { "SHIFT · Steps & Pages" };
    juce::TextButton dialPushBtn_    { "Tap: Play · Hold: SHIFT" };

    // Length & Page controls
    std::array<juce::TextButton, 3> lenBtns_;
    juce::TextButton applyAllLenBtn_ { "Apply 16 to All" };
    std::array<juce::TextButton, 4> pageBtns_;
    juce::TextButton copyPageBtn_    { "Copy -> Next" };
    juce::TextButton followBtn_      { "Follow: On" };
    juce::TextButton toggleVelBtn_   { "Hide Velocity" };

    // 16 step pad hit-rects (painted directly for crisp GPU-like glows & pulses)
    std::array<juce::Rectangle<int>, 16> padRects_ {};
    std::array<juce::Rectangle<int>, 16> velRects_ {};
    juce::Rectangle<int> mirrorRect_;
    juce::Rectangle<int> matrixRect_;
    bool showVelocityLane_ = true;
    bool matrixFullView_ = false;
    int  draggingVelStep_ = -1;

    // Hardware MIDI / Running light controls
    juce::ComboBox     chaseModeCombo_;
    juce::ComboBox     midiChCombo_;
    juce::ComboBox     ledOnCombo_;
    juce::Slider       gateSlider_;
    juce::Slider       paceSlider_;
    juce::TextButton   testSweepBtn_     { "Test LED Sweep" };
    juce::ToggleButton autoSelectToggle_ { "Auto-select lane & reload Nocturn LEDs on K1-K8 turn" };
    juce::ToggleButton autoChToggle_     { "Auto-match incoming Nocturn MIDI channel (0-idx 13 -> Ch 14 / 0xBD)" };
    juce::ToggleButton beatRingToggle_   { "Pulse Speed Dial ring on beat (CC 80)" };

    // Crossfader
    std::array<juce::TextButton, 3> xfTargetBtns_;
    juce::Slider xfaderSlider_;

    // 8-lane matrix view switch
    juce::TextButton matrixPageBtn_ { "Page 1 (1-16)" };
    juce::TextButton matrixFullBtn_ { "Full 16 Steps" };

    // Animation state (BPM-synced pulse decay)
    int   lastAnimatedStep_ = -1;
    int64_t stepHitTimeMs_ = 0;
    float pulsePhase_ = 0.0f; // 1.0 -> 0.0

    std::unique_ptr<juce::FileChooser> fileChooser_;
    int    savedPatRowHeight_ = 0;
    int    totalPreferredH_ = 1180;
};

} // namespace nocturn
