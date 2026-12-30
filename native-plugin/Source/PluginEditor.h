#pragma once

#include <JuceHeader.h>
#include <array>
#include "PluginProcessor.h"
#include "UI/NocturnLookAndFeel.h"
#include "UI/StepSequencerComponent.h"
#include "UI/NocturnHardwareComponent.h"
#include "UI/SignalMonitorComponent.h"
#include "UI/ConfigEditorComponent.h"
#include "UI/LaunchDaemonComponent.h"
#include "UI/HelpComponent.h"
#include "UI/AboutModalComponent.h"

namespace nocturn
{

/**
 * 1:1 native VST3/AU/Standalone Editor mirroring src/App.tsx:
 * - Three-zone sticky top bar: Brand | Sequencer/Controller/Config/Daemon nav | Connect MIDI / Port picker
 * - Dismissible MIDI notice bar
 * - Scrollable content viewport hosting the active tab + Live Signal Monitor
 * - Quiet version footer
 * - Spacebar play/stop shortcut
 */
class NovationNocturnEditor : public juce::AudioProcessorEditor,
                              public juce::DragAndDropContainer,
                              private juce::Timer
{
public:
    explicit NovationNocturnEditor(NovationNocturnProcessor&);
    ~NovationNocturnEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void selectTab(ActiveTab tab);
    void refreshHeader();
    void timerCallback() override;

    struct ScrollContent : public juce::Component
    {
        void paint(juce::Graphics&) override {}
    };

    NovationNocturnProcessor& proc_;
    NocturnLookAndFeel        lnf_;

    // Top bar
    juce::TextButton                brandBtn_ { "NOCTURN.sequencer" };
    std::array<juce::TextButton, 5> navBtns_;
    juce::TextButton                connectMidiBtn_ { "Connect MIDI" };
    juce::ComboBox                  midiPortCombo_;
    juce::TextButton                dismissNoticeBtn_ { "Dismiss" };

    // Scrollable main area
    juce::Viewport            viewport_;
    ScrollContent             content_;
    StepSequencerComponent    sequencerComp_;
    NocturnHardwareComponent  hardwareComp_;
    SignalMonitorComponent    signalMonitor_;
    ConfigEditorComponent     configComp_;
    LaunchDaemonComponent     daemonComp_;
    HelpComponent             helpComp_;
    AboutModalComponent       aboutModal_;
    juce::TooltipWindow       tooltipWindow_ { this, 300 };

    int lastTickCounter_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NovationNocturnEditor)
};

} // namespace nocturn
