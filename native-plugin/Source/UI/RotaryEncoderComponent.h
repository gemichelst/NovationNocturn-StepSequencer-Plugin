#pragma once

#include <JuceHeader.h>
#include <functional>

#include "../Sequencer/SequencerTypes.h"

namespace nocturn
{

/**
 * 1:1 native JUCE port of src/components/RotaryEncoder.tsx:
 * - 11-LED collar ring sweeping -135 deg to +135 deg
 * - Native ring styles: MinMax, CenterZero (boost/cut for PCH/PAN), SingleDot (stepped Speed Dial)
 * - Drag vertically (sensitivity 0.85, SHIFT = 0.1x fine-tune), scroll wheel step (3, SHIFT = 0.1x)
 * - Double-click resets to default value
 */
class RotaryEncoderComponent : public juce::Component,
                               public juce::SettableTooltipClient
{
public:
    enum class Size { Medium, Large };
    enum class Accent { Amber, Cyan };

    RotaryEncoderComponent(Size size = Size::Medium, Accent accent = Accent::Amber);

    void  setValue(int v); // 0..127
    void  setValueFloat(float v); // 0.0..127.0
    int   getValue() const noexcept { return static_cast<int>(std::round(value_)); }
    float getValueFloat() const noexcept { return value_; }
    void  setTouched(bool t);
    void  setLabels(const juce::String& label,
                    const juce::String& sublabel = {},
                    const juce::String& modeLabel = {});
    void  setAccent(Accent accent);
    void  setRingMode(LedRingMode mode);
    void  setHasTouch(bool hasTouch) noexcept { hasTouch_ = hasTouch; }
    void  setDefaultValue(int defaultVal) noexcept { defaultValue_ = static_cast<float>(juce::jlimit(0, 127, defaultVal)); }

    std::function<void(int nextValue, int delta)>      onChange;
    std::function<void(float nextValue, float delta)>  onFloatChange;
    std::function<void(bool touched)>                  onTouchChange;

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
    LedRingMode  ringMode_ = LedRingMode::MinMax;
    float        value_ = 0.0f;
    float        defaultValue_ = 0.0f;
    bool         touched_ = false;
    bool         dragging_ = false;
    bool         hasTouch_ = true;
    int          dragStartY_ = 0;
    float        dragStartVal_ = 0.0f;
    float        lastSentVal_ = 0.0f;
    juce::String label_;
    juce::String sublabel_;
    juce::String modeLabel_;
};

} // namespace nocturn

