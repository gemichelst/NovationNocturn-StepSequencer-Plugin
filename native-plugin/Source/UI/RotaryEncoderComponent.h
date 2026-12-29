#pragma once

#include <JuceHeader.h>
#include <functional>

namespace nocturn
{

/**
 * 1:1 native JUCE port of src/components/RotaryEncoder.tsx:
 * - 11-LED collar ring sweeping -135 deg to +135 deg
 * - Drag vertically (sensitivity 0.85), scroll wheel step (3, Shift=1), double-click to zero
 * - Amber or Cyan accent, touch indicator dot, optional modeLabel
 */
class RotaryEncoderComponent : public juce::Component,
                               public juce::SettableTooltipClient
{
public:
    enum class Size { Medium, Large };
    enum class Accent { Amber, Cyan };

    RotaryEncoderComponent(Size size = Size::Medium, Accent accent = Accent::Amber);

    void setValue(int v); // 0..127
    int getValue() const noexcept { return value_; }
    void setTouched(bool t);
    void setLabels(const juce::String& label,
                   const juce::String& sublabel = {},
                   const juce::String& modeLabel = {});
    void setAccent(Accent accent);
    void setHasTouch(bool hasTouch) noexcept { hasTouch_ = hasTouch; }
    void setDefaultValue(int defaultVal) noexcept { defaultValue_ = juce::jlimit(0, 127, defaultVal); }

    std::function<void(int nextValue, int delta)> onChange;
    std::function<void(bool touched)>             onTouchChange;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    static constexpr int kLedCount = 11;

    Size         size_;
    Accent       accent_;
    int          value_ = 0;
    int          defaultValue_ = 0;
    bool         touched_ = false;
    bool         dragging_ = false;
    bool         hasTouch_ = true;
    int          dragStartY_ = 0;
    int          dragStartVal_ = 0;
    int          lastSentVal_ = 0;
    juce::String label_;
    juce::String sublabel_;
    juce::String modeLabel_;
};

} // namespace nocturn
