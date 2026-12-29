#include "SignalMonitorComponent.h"
#include "Theme.h"

namespace nocturn
{

SignalMonitorComponent::SignalMonitorComponent(NovationNocturnProcessor& proc)
    : proc_(proc)
{
    auto setupFilterBtn = [this](juce::TextButton& btn, Filter f)
    {
        btn.onClick = [this, f]() { filter_ = f; refresh(); };
        addAndMakeVisible(btn);
    };
    setupFilterBtn(allBtn_, Filter::All);
    setupFilterBtn(inBtn_, Filter::In);
    setupFilterBtn(outBtn_, Filter::Out);

    clearBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    clearBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc400);
    clearBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    clearBtn_.onClick = [this]() { proc_.clearLogs(); refresh(); };
    addAndMakeVisible(clearBtn_);

    viewport_.setViewedComponent(&logList_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
}

void SignalMonitorComponent::LogListComponent::paint(juce::Graphics& g)
{
    g.fillAll(theme::kZinc950.withAlpha(0.5f));
    if (entries.empty())
    {
        g.setColour(theme::kZinc500);
        g.setFont(theme::monoFont(11.5f));
        g.drawText("Move any encoder, press a button, or slide the crossfader to inspect live USB -> " +
                   juce::String(midiMode ? "MIDI" : "OSC") + " translations.",
                   getLocalBounds().reduced(16, 12), juce::Justification::centred, true);
        return;
    }

    const int rowH = 26;
    for (size_t i = 0; i < entries.size(); ++i)
    {
        const auto& e = entries[i];
        const int y = static_cast<int>(i) * rowH;
        const juce::Rectangle<int> row(0, y, getWidth(), rowH);

        if (i > 0)
        {
            g.setColour(theme::kZinc800.withAlpha(0.55f));
            g.drawHorizontalLine(y, 0.0f, static_cast<float>(getWidth()));
        }

        // Timestamp
        g.setFont(theme::monoFont(10.5f));
        g.setColour(theme::kZinc500);
        g.drawText(e.timestamp, 14, y, 86, rowH, juce::Justification::centredLeft, false);

        // Direction badge
        const juce::Rectangle<float> badge(106.0f, static_cast<float>(y + 5), 42.0f, 16.0f);
        g.setColour((e.isInbound ? theme::kAmber500 : theme::kCyan400).withAlpha(0.16f));
        g.fillRoundedRectangle(badge, 4.0f);
        g.setColour(e.isInbound ? theme::kAmber300 : theme::kCyan300);
        g.setFont(theme::monoFont(9.5f, true));
        g.drawText(e.isInbound ? "IN" : "OUT", badge.toNearestInt(), juce::Justification::centred, false);

        // Control name
        g.setFont(theme::monoFont(11.0f));
        g.setColour(theme::kZinc100);
        g.drawText(e.controlName, 160, y, 134, rowH, juce::Justification::centredLeft, true);

        // Raw packet
        g.setFont(theme::monoFont(10.5f));
        g.setColour(theme::kZinc400);
        g.drawText(e.rawPacket, 304, y, 165, rowH, juce::Justification::centredLeft, true);

        // MIDI / OSC summary
        g.setColour(theme::kEmerald300.withAlpha(0.92f));
        g.drawText(midiMode ? e.midiSummary : e.oscSummary,
                   478, y, std::max(40, getWidth() - 492), rowH,
                   juce::Justification::centredLeft, true);
    }
}

void SignalMonitorComponent::refresh()
{
    const auto all = proc_.getLogsSnapshot();
    std::vector<SignalLogEntry> filtered;
    filtered.reserve(all.size());
    for (const auto& e : all)
    {
        if (filter_ == Filter::All || (filter_ == Filter::In && e.isInbound) || (filter_ == Filter::Out && !e.isInbound))
            filtered.push_back(e);
    }
    filteredCount_ = static_cast<int>(filtered.size());
    logList_.midiMode = proc_.isMidiMode();
    logList_.entries = std::move(filtered);

    const int contentH = std::max(110, filteredCount_ * 26);
    logList_.setSize(std::max(100, viewport_.getWidth() - 10), contentH);
    logList_.repaint();

    auto styleFilter = [](juce::TextButton& b, bool active)
    {
        b.setColour(juce::TextButton::buttonColourId, active ? theme::kZinc800 : theme::kZinc950);
        b.setColour(juce::TextButton::textColourOffId, active ? theme::kZinc100 : theme::kZinc400);
        b.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    };
    styleFilter(allBtn_, filter_ == Filter::All);
    styleFilter(inBtn_, filter_ == Filter::In);
    styleFilter(outBtn_, filter_ == Filter::Out);
    repaint();
}

void SignalMonitorComponent::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    theme::drawCard(g, b, theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);

    // Header background
    g.setColour(theme::kZinc900);
    g.fillRoundedRectangle(b.withHeight(44.0f), 12.0f);
    g.fillRect(0.0f, 32.0f, b.getWidth(), 12.0f);
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(44, 0.0f, b.getWidth());

    // Activity dot + title
    g.setColour(theme::kAmber400);
    g.fillEllipse(16.0f, 17.0f, 9.0f, 9.0f);

    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.5f, true));
    g.drawText("Live Signal Monitor", 32, 10, 160, 24, juce::Justification::centredLeft, false);

    // Event count pill
    const juce::Rectangle<float> pill(186.0f, 13.0f, 68.0f, 18.0f);
    g.setColour(theme::kZinc800);
    g.fillRoundedRectangle(pill, 4.0f);
    g.setColour(theme::kZinc400);
    g.setFont(theme::monoFont(10.0f));
    g.drawText(juce::String(filteredCount_) + " events", pill.toNearestInt(), juce::Justification::centred, false);
}

void SignalMonitorComponent::resized()
{
    const int r = getWidth() - 14;
    clearBtn_.setBounds(r - 58, 9, 58, 26);
    outBtn_.setBounds(r - 110, 9, 44, 26);
    inBtn_.setBounds(r - 152, 9, 40, 26);
    allBtn_.setBounds(r - 196, 9, 42, 26);

    viewport_.setBounds(2, 46, getWidth() - 4, std::max(60, getHeight() - 48));
    logList_.setSize(std::max(100, viewport_.getWidth() - 10), std::max(110, filteredCount_ * 26));
}

} // namespace nocturn
