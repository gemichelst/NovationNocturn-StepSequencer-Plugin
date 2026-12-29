#include "AboutModalComponent.h"
#include "Theme.h"

#ifndef NOCTURN_APP_VERSION
#define NOCTURN_APP_VERSION "1.9.0.1"
#endif

namespace nocturn
{

AboutModalComponent::AboutModalComponent()
{
    setWantsKeyboardFocus(true);

    closeIconBtn_.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    closeIconBtn_.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    closeIconBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc400);
    closeIconBtn_.setTooltip("Close (Esc)");
    closeIconBtn_.onClick = [this]() { if (onClose) onClose(); };
    addAndMakeVisible(closeIconBtn_);

    closeBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc800);
    closeBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc700);
    closeBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc200);
    closeBtn_.setTooltip("Close About overlay");
    closeBtn_.onClick = [this]() { if (onClose) onClose(); };
    addAndMakeVisible(closeBtn_);

    auto setupLinkOverlay = [this](juce::TextButton& btn, const char* url, const char* tip)
    {
        btn.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        btn.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        btn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        btn.setTooltip(tip);
        btn.onClick = [url]() { juce::URL(url).launchInDefaultBrowser(); };
        addAndMakeVisible(btn);
    };

    setupLinkOverlay(doerdBtn_,   "https://doerd.de",
                     "Open https://doerd.de in your browser");
    setupLinkOverlay(pantherBtn_, "https://buntepanther.com",
                     "Open https://buntepanther.com in your browser");
    setupLinkOverlay(githubBtn_,  "https://github.com/gemichelst/NovationNocturnSequencer",
                     "Open https://github.com/gemichelst/NovationNocturnSequencer in your browser");
}

void AboutModalComponent::mouseDown(const juce::MouseEvent& e)
{
    if (!dialogRect_.contains(e.position))
    {
        if (onClose) onClose();
    }
}

bool AboutModalComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        if (onClose) onClose();
        return true;
    }
    return false;
}

void AboutModalComponent::resized()
{
    const float dw = std::min(512.0f, static_cast<float>(getWidth()) - 32.0f);
    const float dh = 418.0f;
    dialogRect_ = { (static_cast<float>(getWidth()) - dw) * 0.5f,
                    (static_cast<float>(getHeight()) - dh) * 0.5f,
                    dw, dh };

    closeIconBtn_.setBounds(static_cast<int>(dialogRect_.getRight() - 44.0f),
                            static_cast<int>(dialogRect_.getY() + 14.0f),
                            30, 28);

    const float padX = 24.0f;
    const float cardW = dw - padX * 2.0f;
    const float cardH = 56.0f;
    const float gap = 10.0f;
    float cy = dialogRect_.getY() + 162.0f;

    doerdCard_   = { dialogRect_.getX() + padX, cy, cardW, cardH }; cy += cardH + gap;
    pantherCard_ = { dialogRect_.getX() + padX, cy, cardW, cardH }; cy += cardH + gap;
    githubCard_  = { dialogRect_.getX() + padX, cy, cardW, cardH };

    doerdBtn_.setBounds(doerdCard_.toNearestInt());
    pantherBtn_.setBounds(pantherCard_.toNearestInt());
    githubBtn_.setBounds(githubCard_.toNearestInt());

    closeBtn_.setBounds(static_cast<int>(dialogRect_.getRight() - 24.0f - 68.0f),
                        static_cast<int>(dialogRect_.getBottom() - 44.0f),
                        68, 28);
}

void AboutModalComponent::paint(juce::Graphics& g)
{
    // Dimmed backdrop
    g.fillAll(juce::Colours::black.withAlpha(0.75f));

    // Dialog container
    theme::drawGlowRect(g, dialogRect_, theme::kZinc500, 16.0f, 8.0f, 0.14f);
    theme::drawCard(g, dialogRect_, theme::kZinc900, theme::kZinc700, 16.0f);

    const float x = dialogRect_.getX();
    const float y = dialogRect_.getY();
    const float w = dialogRect_.getWidth();

    // Header
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(17.0f, true));
    g.drawText("NOCTURN.sequencer", static_cast<int>(x + 24), static_cast<int>(y + 14), 190, 28,
               juce::Justification::centredLeft, false);
    g.setColour(theme::kAmber300);
    g.setFont(theme::monoFont(11.5f, true));
    g.drawText("v" NOCTURN_APP_VERSION, static_cast<int>(x + 200), static_cast<int>(y + 16), 90, 26,
               juce::Justification::centredLeft, false);

    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(static_cast<int>(y + 56), x, x + w);

    // Developer avatar placeholder (matching AboutModal.tsx)
    const juce::Rectangle<float> avatar(x + 24.0f, y + 76.0f, 64.0f, 64.0f);
    theme::drawCard(g, avatar, theme::kZinc950, theme::kAmber400.withAlpha(0.55f), 14.0f);
    g.setColour(theme::kAmber300);
    g.fillEllipse(avatar.getCentreX() - 9.0f, avatar.getY() + 14.0f, 18.0f, 18.0f);
    juce::Path shoulders;
    shoulders.addCentredArc(avatar.getCentreX(), avatar.getY() + 48.0f, 15.0f, 11.0f, 0.0f,
                            -juce::MathConstants<float>::halfPi * 1.15f,
                            juce::MathConstants<float>::halfPi * 1.15f, true);
    g.strokePath(shoulders, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(theme::kZinc500);
    g.setFont(theme::monoFont(9.0f));
    g.drawText("doerd", avatar.toNearestInt().withTrimmedTop(45), juce::Justification::centred, false);

    // Developer bio
    const int bioX = static_cast<int>(x + 104);
    const int bioW = static_cast<int>(w - 128);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(15.5f, true));
    g.drawText("gemichelst aka doerd", bioX, static_cast<int>(y + 78), bioW, 22,
               juce::Justification::centredLeft, false);

    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.5f));
    g.drawFittedText(
        "Developer & creator of NOCTURN.sequencer — hardware step sequencer, MIDI/OSC mapping workbench, and LaunchDaemon tooling for the Novation Nocturn.",
        bioX, static_cast<int>(y + 102), bioW, 42, juce::Justification::topLeft, 3);

    // Link Card helper
    auto drawLinkCard = [&](const juce::Rectangle<float>& r,
                            const juce::String& title,
                            const juce::String& subtitle,
                            juce::Colour borderCol,
                            int logoKind)
    {
        const bool hover = (logoKind == 0 && doerdBtn_.isMouseOver())
                        || (logoKind == 1 && pantherBtn_.isMouseOver())
                        || (logoKind == 2 && githubBtn_.isMouseOver());
        theme::drawCard(g, r, hover ? theme::kZinc800.withAlpha(0.8f) : theme::kZinc950,
                        hover ? borderCol : theme::kZinc800, 10.0f);

        const juce::Rectangle<float> logo(r.getX() + 14.0f, r.getCentreY() - 18.0f, 36.0f, 36.0f);
        theme::drawCard(g, logo, theme::kZinc900, logoKind == 2 ? theme::kZinc700 : borderCol.withAlpha(0.85f), 8.0f);

        if (logoKind == 0)
        {
            // doerd.de SVG placeholder mark
            g.setColour(theme::kAmber300);
            juce::Path d;
            d.addArc(logo.getX() + 10.0f, logo.getY() + 10.0f, 16.0f, 16.0f,
                     juce::MathConstants<float>::pi, juce::MathConstants<float>::twoPi, true);
            g.strokePath(d, juce::PathStrokeType(2.0f));
            g.fillEllipse(logo.getX() + 22.0f, logo.getCentreY() - 2.0f, 4.4f, 4.4f);
        }
        else if (logoKind == 1)
        {
            // buntepanther.com SVG placeholder mark
            g.setColour(theme::kCyan300);
            juce::Path p;
            p.startNewSubPath(logo.getX() + 9.0f, logo.getY() + 24.0f);
            p.lineTo(logo.getX() + 13.0f, logo.getY() + 11.0f);
            p.lineTo(logo.getX() + 18.0f, logo.getY() + 17.0f);
            p.lineTo(logo.getX() + 23.0f, logo.getY() + 11.0f);
            p.lineTo(logo.getX() + 27.0f, logo.getY() + 24.0f);
            p.closeSubPath();
            g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(theme::kAmber400);
            g.fillEllipse(logo.getX() + 14.0f, logo.getY() + 19.0f, 2.8f, 2.8f);
            g.setColour(theme::kRose400);
            g.fillEllipse(logo.getX() + 19.5f, logo.getY() + 19.0f, 2.8f, 2.8f);
        }
        else
        {
            // GitHub badge mark
            g.setColour(theme::kZinc200);
            g.setFont(theme::monoFont(11.0f, true));
            g.drawText("GH", logo.toNearestInt(), juce::Justification::centred, false);
        }

        const int tx = static_cast<int>(logo.getRight() + 14.0f);
        const int tw = static_cast<int>(r.getWidth() - 102.0f);
        g.setColour(hover ? borderCol : theme::kZinc100);
        g.setFont(theme::uiFont(13.5f, true));
        g.drawText(title, tx, static_cast<int>(r.getY() + 10.0f), tw, 18,
                   juce::Justification::centredLeft, true);

        g.setColour(theme::kZinc500);
        g.setFont(theme::monoFont(10.5f));
        g.drawText(subtitle, tx, static_cast<int>(r.getY() + 29.0f), tw, 16,
                   juce::Justification::centredLeft, true);

        g.setColour(hover ? borderCol : theme::kZinc500);
        const float ax = r.getRight() - 26.0f;
        const float ay = r.getCentreY() - 4.0f;
        juce::Path extArrow;
        extArrow.startNewSubPath(ax, ay + 8.0f);
        extArrow.lineTo(ax + 8.0f, ay);
        extArrow.startNewSubPath(ax + 3.0f, ay);
        extArrow.lineTo(ax + 8.0f, ay);
        extArrow.lineTo(ax + 8.0f, ay + 5.0f);
        g.strokePath(extArrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };

    drawLinkCard(doerdCard_,   "doerd.de",          "https://doerd.de",
                 theme::kAmber400, 0);
    drawLinkCard(pantherCard_, "buntepanther.com",  "https://buntepanther.com",
                 theme::kCyan400, 1);
    drawLinkCard(githubCard_,  "GitHub Repository", "github.com/gemichelst/NovationNocturnSequencer",
                 theme::kZinc300, 2);

    // Footer separator + version caption
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(static_cast<int>(dialogRect_.getBottom() - 56.0f), x + 24.0f, x + w - 24.0f);
    g.setColour(theme::kZinc500);
    g.setFont(theme::monoFont(10.5f));
    g.drawText("NOCTURN.sequencer · v" NOCTURN_APP_VERSION,
               static_cast<int>(x + 24.0f), static_cast<int>(dialogRect_.getBottom() - 44.0f),
               260, 28, juce::Justification::centredLeft, false);
}

} // namespace nocturn
