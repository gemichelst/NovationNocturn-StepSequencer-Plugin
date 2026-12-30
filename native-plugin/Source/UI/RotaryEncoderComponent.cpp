#include "RotaryEncoderComponent.h"
#include "Theme.h"
#include <cmath>

namespace nocturn
{

RotaryEncoderComponent::RotaryEncoderComponent(Size size, Accent accent)
    : size_(size), accent_(accent)
{
    setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
}

void RotaryEncoderComponent::setValue(int v)
{
    setValueFloat(static_cast<float>(juce::jlimit(0, 127, v)));
}

void RotaryEncoderComponent::setValueFloat(float v)
{
    const float clamped = juce::jlimit(0.0f, 127.0f, v);
    if (std::abs(value_ - clamped) > 0.005f)
    {
        value_ = clamped;
        repaint();
    }
}

void RotaryEncoderComponent::setTouched(bool t)
{
    if (touched_ != t)
    {
        touched_ = t;
        repaint();
    }
}

void RotaryEncoderComponent::setLabels(const juce::String& label,
                                       const juce::String& sublabel,
                                       const juce::String& modeLabel)
{
    if (label_ != label || sublabel_ != sublabel || modeLabel_ != modeLabel)
    {
        label_ = label;
        sublabel_ = sublabel;
        modeLabel_ = modeLabel;
        repaint();
    }
}

void RotaryEncoderComponent::setAccent(Accent accent)
{
    if (accent_ != accent)
    {
        accent_ = accent;
        repaint();
    }
}

void RotaryEncoderComponent::setRingMode(LedRingMode mode)
{
    if (ringMode_ != mode)
    {
        ringMode_ = mode;
        repaint();
    }
}

void RotaryEncoderComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const bool isLg = (size_ == Size::Large);
    const float dim = isLg ? 104.0f : 68.0f;
    const float cx = bounds.getCentreX();
    const float cy = isLg ? (dim * 0.5f + 4.0f) : (dim * 0.5f + 2.0f);
    const float ledRadius = isLg ? 43.0f : 28.0f;
    const float knobSize = isLg ? 64.0f : 40.0f;
    const float ledDotR = isLg ? 3.2f : 2.3f;

    const juce::Colour activeCol = (accent_ == Accent::Cyan) ? theme::kCyan400 : theme::kAmber500;
    const juce::Colour indCol    = (accent_ == Accent::Cyan) ? theme::kCyan300 : theme::kAmber400;

    // 11-LED Collar Ring (-135 to +135 deg) respecting LedRingMode
    const int centerIdx = kLedCount / 2; // 5
    const int dotIdx = juce::jlimit(0, kLedCount - 1, static_cast<int>(std::round((value_ / 127.0f) * (kLedCount - 1))));
    const int activeLeds = static_cast<int>(std::round((value_ / 127.0f) * kLedCount));

    for (int i = 0; i < kLedCount; ++i)
    {
        const float deg = -135.0f + (static_cast<float>(i) / static_cast<float>(kLedCount - 1)) * 270.0f - 90.0f;
        const float rad = juce::degreesToRadians(deg);
        const float lx = cx + ledRadius * std::cos(rad);
        const float ly = cy + ledRadius * std::sin(rad);

        bool isOn = false;
        if (ringMode_ == LedRingMode::CenterZero)
        {
            if (dotIdx == centerIdx) isOn = (i == centerIdx);
            else if (dotIdx > centerIdx) isOn = (i >= centerIdx && i <= dotIdx);
            else isOn = (i <= centerIdx && i >= dotIdx);
        }
        else if (ringMode_ == LedRingMode::SingleDot)
        {
            isOn = (i == dotIdx);
        }
        else
        {
            isOn = (i < activeLeds) || (value_ > 0.0f && i == 0);
        }

        g.setColour(isOn ? activeCol : theme::kZinc800);
        g.fillEllipse(lx - ledDotR, ly - ledDotR, ledDotR * 2.0f, ledDotR * 2.0f);
    }

    // Touch / Drag ring glow
    const juce::Rectangle<float> knobRect(cx - knobSize * 0.5f, cy - knobSize * 0.5f, knobSize, knobSize);
    if (touched_ || dragging_)
    {
        g.setColour(activeCol.withAlpha(0.65f));
        g.drawEllipse(knobRect.expanded(2.0f), 2.0f);
    }

    // Knob cap gradient (zinc-700 -> zinc-900)
    juce::ColourGradient grad(theme::kZinc700, cx, knobRect.getY(),
                              theme::kZinc900, cx, knobRect.getBottom(), false);
    g.setGradientFill(grad);
    g.fillEllipse(knobRect);
    g.setColour(theme::kZinc600.withAlpha(0.85f));
    g.drawEllipse(knobRect, 1.0f);

    // Rotated pointer indicator
    const float angleRad = juce::degreesToRadians(-135.0f + (value_ / 127.0f) * 270.0f);
    const float indW = isLg ? 5.0f : 3.5f;
    const float indH = isLg ? 12.0f : 8.5f;
    g.saveState();
    g.addTransform(juce::AffineTransform::rotation(angleRad, cx, cy));
    g.setColour(indCol);
    g.fillRoundedRectangle(cx - indW * 0.5f, knobRect.getY() + 4.5f, indW, indH, indW * 0.5f);
    g.restoreState();

    // Numeric value readout in center
    g.setColour(isLg ? theme::kZinc100 : theme::kZinc300);
    g.setFont(theme::monoFont(isLg ? 12.0f : 10.0f, isLg));
    g.drawText(juce::String(static_cast<int>(std::round(value_))), knobRect.toNearestInt(), juce::Justification::centred, false);

    // Labels underneath
    float textY = cy + dim * 0.5f + 2.0f;
    if (label_.isNotEmpty())
    {
        g.setFont(theme::uiFont(11.0f, true));
        g.setColour(theme::kZinc200);
        g.drawText(label_, 0, static_cast<int>(textY), getWidth(), 14, juce::Justification::centred, true);
        if (touched_)
        {
            const float tw = juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), label_);
            g.setColour(activeCol);
            g.fillEllipse(cx + tw * 0.5f + 4.0f, textY + 4.5f, 5.0f, 5.0f);
        }
        textY += 14.0f;
    }
    if (sublabel_.isNotEmpty())
    {
        g.setFont(theme::monoFont(9.5f));
        g.setColour(theme::kZinc500);
        g.drawText(sublabel_, 0, static_cast<int>(textY), getWidth(), 12, juce::Justification::centred, true);
        textY += 12.0f;
    }
    if (modeLabel_.isNotEmpty())
    {
        g.setFont(theme::monoFont(8.5f, true));
        g.setColour(theme::kZinc500);
        g.drawText(modeLabel_.toUpperCase(), 0, static_cast<int>(textY), getWidth(), 11, juce::Justification::centred, true);
    }
}

void RotaryEncoderComponent::mouseDown(const juce::MouseEvent& e)
{
    dragStartY_ = e.y;
    dragStartVal_ = value_;
    lastSentVal_ = value_;
    dragging_ = true;
    if (hasTouch_ && onTouchChange)
        onTouchChange(true);
    repaint();
}

void RotaryEncoderComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging_) return;
    const float sens = e.mods.isShiftDown() ? 0.085f : 0.85f; // 0.1x precision while holding SHIFT
    const float dy = static_cast<float>(dragStartY_ - e.y);
    const float next = juce::jlimit(0.0f, 127.0f, dragStartVal_ + dy * sens);
    if (std::abs(next - lastSentVal_) >= (e.mods.isShiftDown() ? 0.05f : 0.5f))
    {
        const float delta = next - lastSentVal_;
        lastSentVal_ = next;
        value_ = next;
        if (onFloatChange) onFloatChange(next, delta);
        else if (onChange) onChange(static_cast<int>(std::round(next)), static_cast<int>(std::round(delta)));
        repaint();
    }
}

void RotaryEncoderComponent::mouseUp(const juce::MouseEvent&)
{
    dragging_ = false;
    if (hasTouch_ && onTouchChange)
        onTouchChange(false);
    repaint();
}

void RotaryEncoderComponent::mouseDoubleClick(const juce::MouseEvent&)
{
    if (std::abs(value_ - defaultValue_) > 0.01f)
    {
        const float delta = defaultValue_ - value_;
        value_ = defaultValue_;
        if (onFloatChange) onFloatChange(defaultValue_, delta);
        else if (onChange) onChange(static_cast<int>(std::round(defaultValue_)), static_cast<int>(std::round(delta)));
        repaint();
    }
}

void RotaryEncoderComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const float step = e.mods.isShiftDown() ? 0.3f : 3.0f; // 0.1x fine wheel while holding SHIFT
    const float delta = wheel.deltaY >= 0.0f ? step : -step;
    const float next = juce::jlimit(0.0f, 127.0f, value_ + delta);
    if (std::abs(next - value_) > 0.005f)
    {
        value_ = next;
        if (onFloatChange) onFloatChange(next, delta);
        else if (onChange) onChange(static_cast<int>(std::round(next)), static_cast<int>(std::round(delta)));
        repaint();
    }
}

} // namespace nocturn

