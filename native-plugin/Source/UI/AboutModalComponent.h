#pragma once

#include <JuceHeader.h>
#include <functional>

namespace nocturn
{

/**
 * 1:1 native JUCE port of src/components/AboutModal.tsx:
 * - Centered overlay opened by clicking NOCTURN.sequencer in the top bar
 * - Developer profile: gemichelst aka doerd (with avatar placeholder)
 * - Clickable cards for doerd.de, buntepanther.com, and GitHub repository
 * - Dismiss via X button, Close button, Esc key, or clicking the backdrop
 */
class AboutModalComponent : public juce::Component
{
public:
    AboutModalComponent();

    std::function<void()> onClose;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    juce::Rectangle<float> dialogRect_;
    juce::Rectangle<float> doerdCard_;
    juce::Rectangle<float> pantherCard_;
    juce::Rectangle<float> githubCard_;

    juce::TextButton closeIconBtn_ { "X" };
    juce::TextButton closeBtn_     { "Close" };
    juce::TextButton doerdBtn_;
    juce::TextButton pantherBtn_;
    juce::TextButton githubBtn_;
};

} // namespace nocturn
