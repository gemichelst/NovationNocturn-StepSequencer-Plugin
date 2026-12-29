#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"

namespace nocturn
{

/**
 * 1:1 native JUCE port of src/components/SignalMonitor.tsx:
 * - Header with "Live Signal Monitor", event count pill, ALL / IN / OUT filter, Clear button
 * - Scrollable monospace log table with timestamp, direction badge, control name, raw packet, MIDI/OSC summary
 */
class SignalMonitorComponent : public juce::Component
{
public:
    explicit SignalMonitorComponent(NovationNocturnProcessor& proc);

    void refresh();
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    enum class Filter { All, In, Out };

    struct LogListComponent : public juce::Component
    {
        std::vector<SignalLogEntry> entries;
        bool midiMode = true;
        void paint(juce::Graphics& g) override;
    };

    NovationNocturnProcessor& proc_;
    Filter                    filter_ = Filter::All;
    juce::TextButton          allBtn_ { "ALL" };
    juce::TextButton          inBtn_  { "IN" };
    juce::TextButton          outBtn_ { "OUT" };
    juce::TextButton          clearBtn_ { "Clear" };
    juce::Viewport            viewport_;
    LogListComponent          logList_;
    int                       filteredCount_ = 0;
};

} // namespace nocturn
