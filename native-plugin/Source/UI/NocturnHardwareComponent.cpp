#include "NocturnHardwareComponent.h"
#include "Theme.h"

namespace nocturn
{

NocturnHardwareComponent::NocturnHardwareComponent(NovationNocturnProcessor& proc)
    : proc_(proc)
{
    feedbackBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc800);
    feedbackBtn_.setColour(juce::TextButton::textColourOffId, theme::kCyan300);
    feedbackBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc700);
    feedbackBtn_.onClick = [this]() { proc_.simulateVirtualFeedback(); refresh(); };
    addAndMakeVisible(feedbackBtn_);

    resetBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc900);
    resetBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    resetBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    resetBtn_.onClick = [this]() { proc_.resetVirtualSurface(); refresh(); };
    addAndMakeVisible(resetBtn_);

    for (int i = 0; i < 8; ++i)
    {
        knobs_[static_cast<size_t>(i)] = std::make_unique<RotaryEncoderComponent>(
            RotaryEncoderComponent::Size::Medium, RotaryEncoderComponent::Accent::Amber);
        knobs_[static_cast<size_t>(i)]->onChange = [this, i](int val, int delta)
        {
            proc_.setVirtualKnob(i, val, delta);
        };
        knobs_[static_cast<size_t>(i)]->onTouchChange = [this, i](bool t)
        {
            proc_.handleKnobTouch(i, t);
        };
        knobs_[static_cast<size_t>(i)]->setTooltip("Virtual K" + juce::String(i + 1) + " (CC " + juce::String(64 + i)
            + ", Touch CC " + juce::String(95 + i) + "): Drag up/down to send MIDI CC and log to Signal Monitor.");
        addAndMakeVisible(*knobs_[static_cast<size_t>(i)]);
    }

    for (int i = 0; i < 16; ++i)
    {
        auto& b = buttons_[static_cast<size_t>(i)];
        b.setButtonText("B" + juce::String(i + 1) + "\nCC " + juce::String(112 + i));
        b.setTooltip("Virtual Button B" + juce::String(i + 1) + " (CC " + juce::String(112 + i) + "): Click to send button press/toggle.");
        b.onClick = [this, i]()
        {
            proc_.setVirtualButton(i, true);
            refresh();
        };
        addAndMakeVisible(b);
    }

    xfaderSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    xfaderSlider_.setRange(0.0, 255.0, 1.0);
    xfaderSlider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    xfaderSlider_.onValueChange = [this]()
    {
        proc_.handleXfaderChange(static_cast<int>(xfaderSlider_.getValue()));
        repaint();
    };
    xfaderSlider_.setTooltip("Virtual Crossfader (8-bit seq [72, 73], range 0-255): sweeps the selected performance target.");
    addAndMakeVisible(xfaderSlider_);

    xfaderTouchBtn_.setTooltip("Crossfader Touch Sensor (CC 83): toggles touch state in the Signal Monitor.");
    xfaderTouchBtn_.onClick = [this]()
    {
        const bool next = !proc_.getVirtualXfaderTouched();
        proc_.handleXfaderTouch(next);
        refresh();
    };
    addAndMakeVisible(xfaderTouchBtn_);

    speedDial_ = std::make_unique<RotaryEncoderComponent>(
        RotaryEncoderComponent::Size::Large, RotaryEncoderComponent::Accent::Cyan);
    speedDial_->setTooltip("Virtual Speed Dial (CC 74 / LED CC 80): drag to send Speed Dial CC values.");
    speedDial_->onChange = [this](int val, int delta) { proc_.setVirtualSpeedDial(val, delta); };
    speedDial_->onTouchChange = [this](bool t) { proc_.setVirtualSpeedDialTouch(t); };
    addAndMakeVisible(*speedDial_);

    speedDialBtn_.setTooltip("Virtual Speed Dial Push (CC 81): toggles push button state.");
    speedDialBtn_.onClick = [this]()
    {
        const bool next = !proc_.getVirtualSpeedDialButton();
        proc_.setVirtualSpeedDialButton(next);
        refresh();
    };
    addAndMakeVisible(speedDialBtn_);

    refresh();
}

void NocturnHardwareComponent::refresh()
{
    const auto kv = proc_.getVirtualKnobs();
    const auto kt = proc_.getVirtualKnobTouches();
    const auto bs = proc_.getVirtualButtons();
    const auto& ctrls = proc_.getExpandedControls();

    for (int i = 0; i < 8; ++i)
    {
        const auto* c = NocturnMappingEngine::findControl(ctrls, "knob" + juce::String(i));
        const juce::String sub = (c && c->midiNum >= 0) ? ("CC " + juce::String(c->midiNum)) : ("IN " + juce::String(64 + i));
        const juce::String mode = (c && c->mode == "Raw") ? "RAW" : "";
        knobs_[static_cast<size_t>(i)]->setLabels("K" + juce::String(i + 1), sub, mode);
        knobs_[static_cast<size_t>(i)]->setValue(kv[static_cast<size_t>(i)]);
        knobs_[static_cast<size_t>(i)]->setTouched(kt[static_cast<size_t>(i)]);
    }

    for (int i = 0; i < 16; ++i)
    {
        const auto* c = NocturnMappingEngine::findControl(ctrls, "button" + juce::String(i));
        const int cc = (c && c->midiNum >= 0) ? c->midiNum : (112 + i);
        const bool on = bs[static_cast<size_t>(i)];
        auto& b = buttons_[static_cast<size_t>(i)];
        b.setButtonText("B" + juce::String(i + 1) + " · CC " + juce::String(cc));
        b.setColour(juce::TextButton::buttonColourId, on ? theme::kAmber500.withAlpha(0.22f) : theme::kZinc900);
        b.setColour(juce::ComboBox::outlineColourId, on ? theme::kAmber400 : theme::kZinc700);
        b.setColour(juce::TextButton::textColourOffId, on ? theme::kAmber200 : theme::kZinc400);
    }

    xfaderSlider_.setValue(proc_.getSequencer().getXfaderValue(), juce::dontSendNotification);
    const bool xft = proc_.getVirtualXfaderTouched();
    xfaderTouchBtn_.setColour(juce::TextButton::buttonColourId, xft ? theme::kCyan400.withAlpha(0.2f) : theme::kZinc900);
    xfaderTouchBtn_.setColour(juce::ComboBox::outlineColourId, xft ? theme::kCyan400 : theme::kZinc700);
    xfaderTouchBtn_.setColour(juce::TextButton::textColourOffId, xft ? theme::kCyan200 : theme::kZinc400);

    const auto* sd = NocturnMappingEngine::findControl(ctrls, "speedDial");
    const auto* sdTouch = NocturnMappingEngine::findControl(ctrls, "speedDialTouch");
    const juce::String sdSub = "IN " + juce::String(sd && sd->ctrlInNum >= 0 ? sd->ctrlInNum : 74) +
                               " · OUT " + juce::String(sd && sd->ctrlOutNum >= 0 ? sd->ctrlOutNum : 80);
    speedDial_->setLabels("speedDial", sdSub, sd ? sd->mode : "");
    speedDial_->setValue(proc_.getVirtualSpeedDial());
    speedDial_->setTouched(proc_.getVirtualSpeedDialTouched());
    speedDial_->setHasTouch(sdTouch != nullptr);

    const bool sdb = proc_.getVirtualSpeedDialButton();
    speedDialBtn_.setColour(juce::TextButton::buttonColourId, sdb ? theme::kCyan400.withAlpha(0.22f) : theme::kZinc900);
    speedDialBtn_.setColour(juce::ComboBox::outlineColourId, sdb ? theme::kCyan400 : theme::kZinc700);
    speedDialBtn_.setColour(juce::TextButton::textColourOffId, sdb ? theme::kCyan200 : theme::kZinc300);

    repaint();
}

void NocturnHardwareComponent::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    theme::drawCard(g, b, theme::kZinc900, theme::kZinc800, 16.0f);

    // Header LED + title
    theme::drawGlowCircle(g, { 28.0f, 30.0f }, 5.0f, theme::kAmber400, 0.55f);
    g.setColour(theme::kAmber400);
    g.fillEllipse(23.0f, 25.0f, 10.0f, 10.0f);

    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(14.0f, true));
    g.drawText("NOVATION NOCTURN", 42, 16, 170, 20, juce::Justification::centredLeft, false);

    // VID/PID chip
    const juce::Rectangle<float> chip(210.0f, 17.0f, 146.0f, 18.0f);
    g.setColour(theme::kZinc800);
    g.fillRoundedRectangle(chip, 4.0f);
    g.setColour(theme::kZinc700);
    g.drawRoundedRectangle(chip, 4.0f, 1.0f);
    g.setColour(theme::kZinc400);
    g.setFont(theme::monoFont(10.0f));
    g.drawText("VID 0x1235 · PID 0x000A", chip.toNearestInt(), juce::Justification::centred, false);

    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.5f));
    g.drawText("Drag encoders vertically, scroll to step, double-click to zero. Mode: " +
               juce::String(proc_.isMidiMode() ? "Midi" : "Osc"),
               42, 36, 480, 18, juce::Justification::centredLeft, false);

    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(62, 20.0f, b.getWidth() - 20.0f);

    // Left panel frames
    const float rightPanelW = 210.0f;
    const float leftW = b.getWidth() - 40.0f - rightPanelW - 18.0f;
    theme::drawCard(g, { 20.0f, 78.0f, leftW, 128.0f }, theme::kZinc950.withAlpha(0.7f), theme::kZinc800, 12.0f);
    theme::drawCard(g, { 20.0f, 336.0f, leftW, 74.0f }, theme::kZinc950.withAlpha(0.7f), theme::kZinc800, 12.0f);

    // Crossfader info
    const int xf = proc_.getSequencer().getXfaderValue();
    g.setColour(theme::kZinc200);
    g.setFont(theme::uiFont(12.0f, true));
    g.drawText("Crossfader", 36, 346, 80, 18, juce::Justification::centredLeft, false);
    g.setFont(theme::monoFont(10.5f));
    g.setColour(theme::kZinc500);
    g.drawText("seq [72, 73] · Cc 72", 112, 346, 160, 18, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc300);
    g.drawText("8-bit: " + juce::String(xf) + "/255   MSB " + juce::String(xf >> 1) +
               " · LSB " + juce::String((xf & 1) << 6),
               static_cast<int>(leftW - 310), 346, 210, 18, juce::Justification::centredRight, false);

    // Right Speed Dial panel
    const float rx = 20.0f + leftW + 18.0f;
    theme::drawCard(g, { rx, 78.0f, rightPanelW, 332.0f }, theme::kZinc950.withAlpha(0.75f), theme::kZinc800, 12.0f);
    g.setColour(theme::kCyan300);
    g.setFont(theme::monoFont(11.0f, true));
    g.drawText("SPEED DIAL", static_cast<int>(rx), 94, static_cast<int>(rightPanelW), 18, juce::Justification::centred, false);

    const bool hasTouch = NocturnMappingEngine::findControl(proc_.getExpandedControls(), "speedDialTouch") != nullptr;
    g.setColour(theme::kZinc500);
    g.setFont(theme::monoFont(9.5f));
    g.drawText(hasTouch ? "Touch enabled (CC 82)" : "Touch unmapped in OSC preset",
               static_cast<int>(rx + 8), 382, static_cast<int>(rightPanelW - 16), 16,
               juce::Justification::centred, true);
}

void NocturnHardwareComponent::resized()
{
    const int r = getWidth() - 20;
    resetBtn_.setBounds(r - 108, 16, 108, 30);
    feedbackBtn_.setBounds(r - 252, 16, 136, 30);

    const int rightPanelW = 210;
    const int leftW = getWidth() - 40 - rightPanelW - 18;
    const int kw = (leftW - 24) / 8;
    for (int i = 0; i < 8; ++i)
        knobs_[static_cast<size_t>(i)]->setBounds(32 + i * kw, 86, kw, 114);

    const int gap = 8;
    const int bw = (leftW - gap * 7) / 8;
    for (int i = 0; i < 8; ++i)
        buttons_[static_cast<size_t>(i)].setBounds(20 + i * (bw + gap), 222, bw, 46);
    for (int i = 0; i < 8; ++i)
        buttons_[static_cast<size_t>(i + 8)].setBounds(20 + i * (bw + gap), 276, bw, 46);

    xfaderTouchBtn_.setBounds(20 + leftW - 104, 344, 88, 22);
    xfaderSlider_.setBounds(36, 374, leftW - 32, 24);

    const int rx = 20 + leftW + 18;
    speedDial_->setBounds(rx + 20, 128, rightPanelW - 40, 178);
    speedDialBtn_.setBounds(rx + 18, 336, rightPanelW - 36, 36);
}

} // namespace nocturn
