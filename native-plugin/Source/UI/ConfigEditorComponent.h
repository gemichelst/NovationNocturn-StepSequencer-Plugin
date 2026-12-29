#pragma once

#include <JuceHeader.h>
#include <array>
#include "../PluginProcessor.h"

namespace nocturn
{

/**
 * 1:1 native JUCE port of src/components/ConfigEditorTab.tsx:
 * - DAW Profile Switcher (MASCHINE | BITWIG) configuring channel, notes & CCs
 * - 3 preset cards (nocturn-midi.json, nocturn-osc.json, nocturn-osc-raw.json)
 * - Sub-tabs: Expanded Mappings | JSON Config | Startup Trace
 * - Revert & Download JSON buttons
 */
class ConfigEditorComponent : public juce::Component
{
public:
    explicit ConfigEditorComponent(NovationNocturnProcessor& proc);

    void refresh();
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    enum class SubView { Mappings, Json, Trace };

    struct MappingsTable : public juce::Component
    {
        std::vector<ExpandedControl> controls;
        void paint(juce::Graphics& g) override;
    };

    NovationNocturnProcessor&        proc_;
    SubView                          subView_ = SubView::Mappings;
    std::array<juce::TextButton, 2>  dawProfileBtns_;
    std::array<juce::TextButton, 3>  presetBtns_;
    juce::TextButton                 tabMappings_ { "Expanded Mappings" };
    juce::TextButton                 tabJson_     { "JSON Config" };
    juce::TextButton                 tabTrace_    { "Startup Trace" };
    juce::TextButton                 revertBtn_   { "Revert" };
    juce::TextButton                 downloadBtn_ { "Download JSON" };

    juce::Viewport                   mappingsViewport_;
    MappingsTable                    mappingsTable_;
    juce::TextEditor                 jsonEditor_;
    juce::TextEditor                 traceViewer_;
    std::unique_ptr<juce::FileChooser> chooser_;
};

} // namespace nocturn
