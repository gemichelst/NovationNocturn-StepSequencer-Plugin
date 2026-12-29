#pragma once

#include <JuceHeader.h>
#include <array>
#include "../PluginProcessor.h"

namespace nocturn
{

/**
 * Interactive Help & Hardware Guide tab:
 * - Prominent DAW MIDI Settings conflict warning (must disable Nocturn in DAW MIDI prefs)
 * - Vector outline diagram of the physical Novation Nocturn (K1-K8, Speed Dial, B1-B16, Crossfader)
 * - Hover/click interactive inspector showing MIDI CC, normal function, SHIFT overlay, and usage tips
 * - Quick reference cards for the 8 Speed Dial attributes, SHIFT overlay, and host sync setup
 */
class HelpComponent : public juce::Component
{
public:
    explicit HelpComponent(NovationNocturnProcessor& proc);

    int getPreferredHeight() const noexcept { return 980; }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

private:
    enum class HotspotKind { None = -1, Knob, Button, SpeedDial, SpeedDialBtn, Crossfader };

    struct Hotspot
    {
        HotspotKind kind = HotspotKind::None;
        int index = 0; // 0..7 for knob, 0..15 for button
        juce::Rectangle<float> bounds;
        juce::String title;
        juce::String midiInfo;
        juce::String normalUse;
        juce::String shiftUse;
        juce::String tip;
    };

    void rebuildHotspots();
    int hitTestHotspot(juce::Point<float> pt) const;

    NovationNocturnProcessor& proc_;
    std::vector<Hotspot> hotspots_;
    int hoveredIdx_ = -1;
    int pinnedIdx_ = 0; // Default to K1 so inspector is populated immediately

    juce::Rectangle<float> warnCard_;
    juce::Rectangle<float> diagramCard_;
    juce::Rectangle<float> chassisRect_;
    juce::Rectangle<float> inspectorCard_;
};

} // namespace nocturn
