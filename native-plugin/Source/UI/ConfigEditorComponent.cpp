#include "ConfigEditorComponent.h"
#include "Theme.h"

namespace nocturn
{

ConfigEditorComponent::ConfigEditorComponent(NovationNocturnProcessor& proc)
    : proc_(proc)
{
    const auto& presets = NocturnMappingEngine::getPresets();
    for (size_t i = 0; i < 3; ++i)
    {
        presetBtns_[i].setButtonText(juce::String(presets[i].label) + " — " + presets[i].filename);
        presetBtns_[i].onClick = [this, i]()
        {
            proc_.selectConfigPreset(static_cast<PresetKey>(i));
            jsonEditor_.setText(proc_.getConfigJson(), false);
            refresh();
        };
        addAndMakeVisible(presetBtns_[i]);
    }

    tabMappings_.onClick = [this]() { subView_ = SubView::Mappings; refresh(); };
    tabJson_.onClick     = [this]() { subView_ = SubView::Json; refresh(); };
    tabTrace_.onClick    = [this]() { subView_ = SubView::Trace; refresh(); };
    addAndMakeVisible(tabMappings_);
    addAndMakeVisible(tabJson_);
    addAndMakeVisible(tabTrace_);

    revertBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    revertBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    revertBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    revertBtn_.onClick = [this]()
    {
        proc_.selectConfigPreset(proc_.getPresetKey());
        jsonEditor_.setText(proc_.getConfigJson(), false);
        refresh();
    };
    addAndMakeVisible(revertBtn_);

    downloadBtn_.setColour(juce::TextButton::buttonColourId, theme::kAmber500);
    downloadBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc950);
    downloadBtn_.setColour(juce::ComboBox::outlineColourId, theme::kAmber400);
    downloadBtn_.onClick = [this]()
    {
        const auto meta = NocturnMappingEngine::getPresetMeta(proc_.getPresetKey());
        chooser_ = std::make_unique<juce::FileChooser>("Save autocrap config JSON",
                                                       juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(meta.filename),
                                                       "*.json");
        chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                              [this](const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f != juce::File{})
                                      f.replaceWithText(proc_.getConfigJson());
                              });
    };
    addAndMakeVisible(downloadBtn_);

    mappingsViewport_.setViewedComponent(&mappingsTable_, false);
    addAndMakeVisible(mappingsViewport_);

    jsonEditor_.setMultiLine(true);
    jsonEditor_.setReturnKeyStartsNewLine(true);
    jsonEditor_.setTabKeyUsedAsCharacter(true);
    jsonEditor_.setFont(theme::monoFont(11.5f));
    jsonEditor_.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950);
    jsonEditor_.setColour(juce::TextEditor::textColourId, theme::kZinc200);
    jsonEditor_.setColour(juce::TextEditor::outlineColourId, theme::kZinc800);
    jsonEditor_.setText(proc_.getConfigJson(), false);
    jsonEditor_.onTextChange = [this]()
    {
        proc_.updateConfigJson(jsonEditor_.getText());
        refresh();
    };
    addAndMakeVisible(jsonEditor_);

    traceViewer_.setMultiLine(true);
    traceViewer_.setReadOnly(true);
    traceViewer_.setFont(theme::monoFont(11.0f));
    traceViewer_.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950);
    traceViewer_.setColour(juce::TextEditor::textColourId, theme::kZinc300);
    traceViewer_.setColour(juce::TextEditor::outlineColourId, theme::kZinc800);
    addAndMakeVisible(traceViewer_);

    refresh();
}

void ConfigEditorComponent::MappingsTable::paint(juce::Graphics& g)
{
    g.fillAll(theme::kZinc950);
    const int headerH = 30;
    const int rowH = 26;
    const int w = getWidth();

    const int colX[6] = { 16, w * 20 / 100, w * 38 / 100, w * 54 / 100, w * 68 / 100, w * 80 / 100 };
    const char* headers[6] = { "Control", "Logic", "Mode", "USB In", "USB Out", "MIDI / OSC" };

    g.setColour(theme::kZinc950);
    g.fillRect(0, 0, w, headerH);
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(headerH, 0.0f, static_cast<float>(w));

    g.setFont(theme::monoFont(11.0f, true));
    g.setColour(theme::kZinc400);
    for (int c = 0; c < 6; ++c)
        g.drawText(headers[c], colX[c], 0, 140, headerH, juce::Justification::centredLeft, false);

    g.setFont(theme::monoFont(11.0f));
    for (size_t i = 0; i < controls.size(); ++i)
    {
        const auto& ctrl = controls[i];
        const int y = headerH + static_cast<int>(i) * rowH;
        if (i > 0)
        {
            g.setColour(theme::kZinc800.withAlpha(0.5f));
            g.drawHorizontalLine(y, 0.0f, static_cast<float>(w));
        }

        g.setColour(theme::kZinc100);
        g.drawText(ctrl.oscAddr, colX[0], y, 160, rowH, juce::Justification::centredLeft, true);

        g.setColour(theme::kZinc300);
        g.drawText(ctrl.logicType, colX[1], y, 140, rowH, juce::Justification::centredLeft, true);

        const juce::Colour modeCol = ctrl.mode == "Raw" ? theme::kRose300
                                   : (ctrl.mode == "Accumulate" ? theme::kAmber300 : theme::kZinc300);
        const juce::Rectangle<float> badge(static_cast<float>(colX[2]), static_cast<float>(y + 5), 76.0f, 16.0f);
        g.setColour(modeCol.withAlpha(0.16f));
        g.fillRoundedRectangle(badge, 4.0f);
        g.setColour(modeCol);
        g.setFont(theme::monoFont(9.5f, true));
        g.drawText(ctrl.mode, badge.toNearestInt(), juce::Justification::centred, false);

        g.setFont(theme::monoFont(11.0f));
        g.setColour(theme::kZinc400);
        juce::String inStr = "—";
        if (!ctrl.ctrlInSequence.empty())
        {
            juce::StringArray s;
            for (int v : ctrl.ctrlInSequence) s.add(juce::String(v));
            inStr = "[" + s.joinIntoString(", ") + "]";
        }
        else if (ctrl.ctrlInNum >= 0)
            inStr = juce::String(ctrl.ctrlInNum);
        g.drawText(inStr, colX[3], y, 100, rowH, juce::Justification::centredLeft, false);

        g.drawText(ctrl.ctrlOutNum >= 0 ? juce::String(ctrl.ctrlOutNum) : "—",
                   colX[4], y, 80, rowH, juce::Justification::centredLeft, false);

        g.setColour(theme::kEmerald300);
        const juce::String targetStr = ctrl.midiChannel > 0
            ? ("Ch " + juce::String(ctrl.midiChannel) + " " + ctrl.midiKind + " " + juce::String(ctrl.midiNum))
            : (ctrl.midiKind + " #" + juce::String(std::max(0, ctrl.midiNum)));
        g.drawText(targetStr, colX[5], y, std::max(80, w - colX[5] - 10), rowH,
                   juce::Justification::centredLeft, true);
    }
}

void ConfigEditorComponent::refresh()
{
    const auto activeKey = proc_.getPresetKey();
    for (size_t i = 0; i < 3; ++i)
    {
        const bool active = (static_cast<PresetKey>(i) == activeKey);
        presetBtns_[i].setColour(juce::TextButton::buttonColourId, active ? theme::kAmber500.withAlpha(0.14f) : theme::kZinc900);
        presetBtns_[i].setColour(juce::ComboBox::outlineColourId, active ? theme::kAmber400 : theme::kZinc800);
        presetBtns_[i].setColour(juce::TextButton::textColourOffId, active ? theme::kAmber200 : theme::kZinc200);
    }

    const auto& ctrls = proc_.getExpandedControls();
    tabMappings_.setButtonText("Expanded Mappings (" + juce::String(ctrls.size()) + ")");

    auto styleTab = [](juce::TextButton& b, bool active)
    {
        b.setColour(juce::TextButton::buttonColourId, active ? theme::kZinc800 : theme::kZinc950);
        b.setColour(juce::TextButton::textColourOffId, active ? theme::kZinc100 : theme::kZinc400);
        b.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    };
    styleTab(tabMappings_, subView_ == SubView::Mappings);
    styleTab(tabJson_, subView_ == SubView::Json);
    styleTab(tabTrace_, subView_ == SubView::Trace);

    mappingsViewport_.setVisible(subView_ == SubView::Mappings);
    jsonEditor_.setVisible(subView_ == SubView::Json);
    traceViewer_.setVisible(subView_ == SubView::Trace);

    mappingsTable_.controls = ctrls;
    mappingsTable_.setSize(std::max(600, mappingsViewport_.getWidth() - 10), 30 + static_cast<int>(ctrls.size()) * 26);
    mappingsTable_.repaint();

    traceViewer_.setText(NocturnMappingEngine::generateStartupTrace(proc_.getConfigVar(), ctrls).joinIntoString("\n"), false);
    repaint();
}

void ConfigEditorComponent::paint(juce::Graphics& g)
{
    const float cardY = 82.0f;
    theme::drawCard(g, { 0.0f, cardY, static_cast<float>(getWidth()), static_cast<float>(getHeight()) - cardY },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(static_cast<int>(cardY + 46), 0.0f, static_cast<float>(getWidth()));

    if (subView_ == SubView::Json && proc_.getConfigError().isNotEmpty())
    {
        const juce::Rectangle<float> errBox(14.0f, cardY + 54.0f, static_cast<float>(getWidth() - 28), 26.0f);
        g.setColour(theme::kRose500.withAlpha(0.16f));
        g.fillRoundedRectangle(errBox, 6.0f);
        g.setColour(theme::kRose400.withAlpha(0.6f));
        g.drawRoundedRectangle(errBox, 6.0f, 1.0f);
        g.setColour(theme::kRose200);
        g.setFont(theme::monoFont(11.0f));
        g.drawText("Invalid JSON: " + proc_.getConfigError(), errBox.reduced(10, 0).toNearestInt(),
                   juce::Justification::centredLeft, true);
    }
}

void ConfigEditorComponent::resized()
{
    const int pw = (getWidth() - 24) / 3;
    for (int i = 0; i < 3; ++i)
        presetBtns_[static_cast<size_t>(i)].setBounds(i * (pw + 12), 0, pw, 68);

    const int topY = 90;
    tabMappings_.setBounds(14, topY, 174, 28);
    tabJson_.setBounds(194, topY, 108, 28);
    tabTrace_.setBounds(308, topY, 114, 28);

    downloadBtn_.setBounds(getWidth() - 128, topY, 114, 28);
    revertBtn_.setBounds(getWidth() - 208, topY, 72, 28);

    const int bodyY = 132;
    const int bodyH = std::max(120, getHeight() - bodyY - 8);
    mappingsViewport_.setBounds(4, bodyY, getWidth() - 8, bodyH);
    mappingsTable_.setSize(std::max(600, mappingsViewport_.getWidth() - 10),
                           30 + static_cast<int>(mappingsTable_.controls.size()) * 26);

    const int jsonOffset = proc_.getConfigError().isNotEmpty() ? 36 : 8;
    jsonEditor_.setBounds(14, bodyY + jsonOffset, getWidth() - 28, std::max(80, bodyH - jsonOffset - 6));
    traceViewer_.setBounds(14, bodyY + 8, getWidth() - 28, std::max(80, bodyH - 14));
}

} // namespace nocturn
