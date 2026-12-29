#include "NocturnLookAndFeel.h"
#include "Theme.h"

namespace nocturn
{

NocturnLookAndFeel::NocturnLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, theme::kZinc950);
    setColour(juce::Label::textColourId, theme::kZinc100);
    setColour(juce::TextEditor::backgroundColourId, theme::kZinc950);
    setColour(juce::TextEditor::outlineColourId, theme::kZinc700);
    setColour(juce::TextEditor::focusedOutlineColourId, theme::kAmber400);
    setColour(juce::TextEditor::textColourId, theme::kZinc100);
    setColour(juce::ComboBox::backgroundColourId, theme::kZinc950);
    setColour(juce::ComboBox::outlineColourId, theme::kZinc700);
    setColour(juce::ComboBox::textColourId, theme::kZinc200);
    setColour(juce::ComboBox::arrowColourId, theme::kZinc400);
    setColour(juce::PopupMenu::backgroundColourId, theme::kZinc900);
    setColour(juce::PopupMenu::textColourId, theme::kZinc100);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, theme::kZinc800);
    setColour(juce::PopupMenu::highlightedTextColourId, theme::kAmber300);
    setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    setColour(juce::TextButton::buttonOnColourId, theme::kAmber500);
    setColour(juce::TextButton::textColourOffId, theme::kZinc200);
    setColour(juce::TextButton::textColourOnId, theme::kZinc950);
    setColour(juce::Slider::thumbColourId, theme::kAmber400);
    setColour(juce::Slider::trackColourId, theme::kAmber400);
    setColour(juce::Slider::backgroundColourId, theme::kZinc800);
    setColour(juce::ToggleButton::textColourId, theme::kZinc300);
    setColour(juce::ToggleButton::tickColourId, theme::kAmber400);
}

void NocturnLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& bg,
                                              bool highlighted,
                                              bool down)
{
    const auto b = button.getLocalBounds().toFloat().reduced(0.5f);
    juce::Colour fill = bg;
    if (down) fill = fill.darker(0.15f);
    else if (highlighted) fill = fill.brighter(0.1f);

    g.setColour(fill);
    g.fillRoundedRectangle(b, 8.0f);

    const auto border = button.findColour(juce::ComboBox::outlineColourId);
    g.setColour(border.isTransparent() ? theme::kZinc800 : border);
    g.drawRoundedRectangle(b, 8.0f, 1.0f);
}

void NocturnLookAndFeel::drawButtonText(juce::Graphics& g,
                                        juce::TextButton& button,
                                        bool,
                                        bool)
{
    g.setFont(theme::uiFont(12.0f, true));
    g.setColour(button.findColour(button.getToggleState()
                                      ? juce::TextButton::textColourOnId
                                      : juce::TextButton::textColourOffId)
                      .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.4f));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 2),
                     juce::Justification::centred, 1);
}

void NocturnLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos, float, float,
                                          const juce::Slider::SliderStyle,
                                          juce::Slider& slider)
{
    const float trackH = 6.0f;
    const float trackY = static_cast<float>(y) + (static_cast<float>(height) - trackH) * 0.5f;
    const juce::Rectangle<float> track(static_cast<float>(x), trackY, static_cast<float>(width), trackH);

    g.setColour(theme::kZinc800);
    g.fillRoundedRectangle(track, 3.0f);

    const float fillW = juce::jlimit(0.0f, static_cast<float>(width), sliderPos - static_cast<float>(x));
    g.setColour(theme::kAmber400);
    g.fillRoundedRectangle(track.withWidth(fillW), 3.0f);

    const float thumbR = slider.isMouseOverOrDragging() ? 7.5f : 6.5f;
    g.setColour(theme::kAmber400);
    g.fillEllipse(sliderPos - thumbR, trackY + trackH * 0.5f - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    g.setColour(theme::kZinc950);
    g.drawEllipse(sliderPos - thumbR, trackY + trackH * 0.5f - thumbR, thumbR * 2.0f, thumbR * 2.0f, 1.2f);
}

void NocturnLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                      int, int, int, int, juce::ComboBox& box)
{
    const juce::Rectangle<float> b(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(b, 8.0f);
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(b, 8.0f, 1.0f);

    juce::Path arrow;
    const float cx = static_cast<float>(width) - 14.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    arrow.addTriangle(cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour(theme::kZinc400);
    g.fillPath(arrow);
}

void NocturnLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn, bool, bool)
{
    const float boxSize = 14.0f;
    const float y = (static_cast<float>(btn.getHeight()) - boxSize) * 0.5f;
    const juce::Rectangle<float> box(2.0f, y, boxSize, boxSize);

    g.setColour(btn.getToggleState() ? theme::kAmber400 : theme::kZinc950);
    g.fillRoundedRectangle(box, 3.0f);
    g.setColour(btn.getToggleState() ? theme::kAmber300 : theme::kZinc600);
    g.drawRoundedRectangle(box, 3.0f, 1.0f);

    if (btn.getToggleState())
    {
        juce::Path tick;
        tick.startNewSubPath(box.getX() + 3.0f, box.getCentreY());
        tick.lineTo(box.getX() + 6.0f, box.getBottom() - 3.0f);
        tick.lineTo(box.getRight() - 2.5f, box.getY() + 3.0f);
        g.setColour(theme::kZinc950);
        g.strokePath(tick, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    g.setColour(theme::kZinc300);
    g.setFont(theme::uiFont(11.5f));
    g.drawText(btn.getButtonText(),
               22, 0, btn.getWidth() - 24, btn.getHeight(),
               juce::Justification::centredLeft, true);
}

void NocturnLookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&,
                                       int x, int y, int width, int height,
                                       bool isVertical, int thumbStart, int thumbSize,
                                       bool isMouseOver, bool isMouseDown)
{
    g.setColour(theme::kZinc950);
    g.fillRect(x, y, width, height);
    g.setColour((isMouseOver || isMouseDown) ? theme::kZinc600 : theme::kZinc800);
    if (isVertical)
        g.fillRoundedRectangle(static_cast<float>(x + 1), static_cast<float>(thumbStart), static_cast<float>(width - 2), static_cast<float>(thumbSize), 4.0f);
    else
        g.fillRoundedRectangle(static_cast<float>(thumbStart), static_cast<float>(y + 1), static_cast<float>(thumbSize), static_cast<float>(height - 2), 4.0f);
}

juce::Rectangle<int> NocturnLookAndFeel::getTooltipBounds(const juce::String& tipText,
                                                          juce::Point<int> screenPos,
                                                          juce::Rectangle<int> parentArea)
{
    juce::AttributedString s;
    s.setJustification(juce::Justification::left);
    s.append(tipText, theme::uiFont(11.5f), theme::kZinc100);

    juce::TextLayout tl;
    tl.createLayoutWithBalancedLineLengths(s, 360.0f);

    const int w = static_cast<int>(tl.getWidth()) + 20;
    const int h = static_cast<int>(tl.getHeight()) + 14;

    return juce::Rectangle<int>(screenPos.x, screenPos.y + 20, w, h)
        .constrainedWithin(parentArea.reduced(6));
}

void NocturnLookAndFeel::drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height)
{
    const juce::Rectangle<float> r(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    g.setColour(theme::kZinc950.withAlpha(0.97f));
    g.fillRoundedRectangle(r, 8.0f);
    g.setColour(theme::kAmber400.withAlpha(0.65f));
    g.drawRoundedRectangle(r, 8.0f, 1.1f);

    juce::AttributedString s;
    s.setJustification(juce::Justification::left);
    s.append(text, theme::uiFont(11.5f), theme::kZinc100);

    juce::TextLayout tl;
    tl.createLayoutWithBalancedLineLengths(s, static_cast<float>(std::max(120, width - 20)));
    tl.draw(g, juce::Rectangle<float>(10.0f, 7.0f, static_cast<float>(width - 20), static_cast<float>(height - 14)));
}

} // namespace nocturn
