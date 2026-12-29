#pragma once

#include <JuceHeader.h>
#include <array>
#include "../PluginProcessor.h"
#include "RotaryEncoderComponent.h"

namespace nocturn
{

/**
 * 1:1 native JUCE port of src/components/NocturnHardware.tsx:
 * Virtual controller surface with 8 rotary encoders, 16 buttons, 8-bit crossfader,
 * Speed Dial with push & touch, Test LED Feedback, and Reset Surface.
 */
class NocturnHardwareComponent : public juce::Component
{
public:
    explicit NocturnHardwareComponent(NovationNocturnProcessor& proc);

    void refresh();
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    NovationNocturnProcessor& proc_;
    juce::TextButton          feedbackBtn_ { "Test LED Feedback" };
    juce::TextButton          resetBtn_    { "Reset Surface" };

    std::array<std::unique_ptr<RotaryEncoderComponent>, 8> knobs_;
    std::array<juce::TextButton, 16>                       buttons_;
    juce::Slider                                           xfaderSlider_;
    juce::TextButton                                       xfaderTouchBtn_ { "Touch CC 83" };

    std::unique_ptr<RotaryEncoderComponent> speedDial_;
    juce::TextButton                        speedDialBtn_ { "Push Button (CC 81)" };
};

} // namespace nocturn
