#include "LaunchDaemonComponent.h"
#include "Theme.h"

namespace nocturn
{

LaunchDaemonComponent::LaunchDaemonComponent(NovationNocturnProcessor& proc)
    : proc_(proc)
{
    auto setupField = [this](juce::TextEditor& ed, const juce::String& initial, std::function<void(const juce::String&)> onEdit)
    {
        ed.setFont(theme::monoFont(11.0f));
        ed.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950);
        ed.setColour(juce::TextEditor::outlineColourId, theme::kZinc800);
        ed.setColour(juce::TextEditor::textColourId, theme::kZinc100);
        ed.setText(initial, false);
        ed.onTextChange = [this, &ed, onEdit]() { onEdit(ed.getText()); refresh(); };
        addAndMakeVisible(ed);
    };

    auto& s = proc_.getPlistSettings();
    setupField(userEd_,  s.userName,   [this](const juce::String& v) { proc_.getPlistSettings().userName = v; });
    setupField(labelEd_, s.label,      [this](const juce::String& v) { proc_.getPlistSettings().label = v; });
    setupField(binEd_,   s.binPath,    [this](const juce::String& v) { proc_.getPlistSettings().binPath = v; });
    setupField(cfgEd_,   s.configPath, [this](const juce::String& v) { proc_.getPlistSettings().configPath = v; });
    setupField(outEd_,   s.stdoutPath, [this](const juce::String& v) { proc_.getPlistSettings().stdoutPath = v; });
    setupField(errEd_,   s.stderrPath, [this](const juce::String& v) { proc_.getPlistSettings().stderrPath = v; });

    simBtn_.setColour(juce::TextButton::buttonColourId, theme::kCyan400);
    simBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc950);
    simBtn_.setColour(juce::ComboBox::outlineColourId, theme::kCyan300);
    simBtn_.onClick = [this]() { simulateAttach(); };
    addAndMakeVisible(simBtn_);

    resetBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    resetBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    resetBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    resetBtn_.onClick = [this]() { resetLogs(); };
    addAndMakeVisible(resetBtn_);

    mainLog_.add("Ready. Click \"Simulate USB Plug-in\" to test the novationNocturn log rotation logic.");
    logView_.setMultiLine(true);
    logView_.setReadOnly(true);
    logView_.setFont(theme::monoFont(10.5f));
    logView_.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950);
    logView_.setColour(juce::TextEditor::outlineColourId, theme::kZinc800);
    logView_.setColour(juce::TextEditor::textColourId, theme::kZinc300);
    addAndMakeVisible(logView_);

    auto setupCodeView = [this](juce::TextEditor& ed)
    {
        ed.setMultiLine(true);
        ed.setReadOnly(true);
        ed.setFont(theme::monoFont(10.5f));
        ed.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950);
        ed.setColour(juce::TextEditor::outlineColourId, theme::kZinc800);
        ed.setColour(juce::TextEditor::textColourId, theme::kZinc300);
        addAndMakeVisible(ed);
    };
    setupCodeView(plistView_);
    setupCodeView(scriptView_);

    auto styleAction = [](juce::TextButton& b, bool primary)
    {
        b.setColour(juce::TextButton::buttonColourId, primary ? theme::kAmber500 : theme::kZinc800);
        b.setColour(juce::TextButton::textColourOffId, primary ? theme::kZinc950 : theme::kZinc200);
        b.setColour(juce::ComboBox::outlineColourId, primary ? theme::kAmber400 : theme::kZinc700);
    };
    styleAction(copyPlistBtn_, false);
    styleAction(dlPlistBtn_, true);
    styleAction(copyScriptBtn_, false);
    styleAction(dlScriptBtn_, true);

    copyPlistBtn_.onClick = [this]()
    {
        juce::SystemClipboard::copyTextToClipboard(plistView_.getText());
    };
    copyScriptBtn_.onClick = [this]()
    {
        juce::SystemClipboard::copyTextToClipboard(scriptView_.getText());
    };
    dlPlistBtn_.onClick = [this]()
    {
        const juce::String fname = proc_.getPlistSettings().label + ".plist";
        chooser_ = std::make_unique<juce::FileChooser>("Save LaunchDaemon plist",
                                                       juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(fname),
                                                       "*.plist");
        chooser_->launchAsync(juce::FileBrowserComponent::saveMode,
                              [this](const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f != juce::File{}) f.replaceWithText(plistView_.getText());
                              });
    };
    dlScriptBtn_.onClick = [this]()
    {
        chooser_ = std::make_unique<juce::FileChooser>("Save novationNocturn wrapper script",
                                                       juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("novationNocturn"),
                                                       "*");
        chooser_->launchAsync(juce::FileBrowserComponent::saveMode,
                              [this](const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f != juce::File{}) f.replaceWithText(scriptView_.getText());
                              });
    };

    addAndMakeVisible(copyPlistBtn_);
    addAndMakeVisible(dlPlistBtn_);
    addAndMakeVisible(copyScriptBtn_);
    addAndMakeVisible(dlScriptBtn_);

    refresh();
}

void LaunchDaemonComponent::simulateAttach()
{
    const auto now = juce::Time::getCurrentTime();
    const juce::String stamp = now.formatted("%Y-%m-%d_%H:%M:%S");
    const juce::String compact = now.formatted("%Y-%m-%d_%H%M%S");
    juce::StringArray added;

    if (logFiles_.size() >= 10)
    {
        added.add(stamp + "   found " + juce::String(logFiles_.size()) + " datelog files > deleting");
        added.add(stamp + "   deleted " + juce::String(logFiles_.size()) + " datelog files");
        logFiles_.clear();
        errorLogSize_ = 0;
        added.add(stamp + "   reset errorlog file");
    }

    DaemonLogFile nf;
    nf.name = "novationNocturn-" + compact + "-" + juce::String(logFiles_.size()) + ".log";
    nf.createdAt = stamp;
    logFiles_.push_back(nf);
    errorLogSize_ += 3480;
    added.add(stamp + "   created datelog file (" + nf.name + ")");
    added.add(stamp + "   exec autocrap -c " + proc_.getPlistSettings().configPath);

    for (int i = added.size() - 1; i >= 0; --i)
        mainLog_.insert(0, added[i]);
    while (mainLog_.size() > 24)
        mainLog_.remove(mainLog_.size() - 1);

    refresh();
}

void LaunchDaemonComponent::resetLogs()
{
    logFiles_.clear();
    errorLogSize_ = 0;
    mainLog_.clear();
    mainLog_.add(juce::Time::getCurrentTime().formatted("%Y-%m-%d_%H:%M:%S") + "   deleted all log files");
    refresh();
}

void LaunchDaemonComponent::refresh()
{
    const auto& s = proc_.getPlistSettings();
    if (cfgEd_.getText() != s.configPath)
        cfgEd_.setText(s.configPath, false);
    plistView_.setText(NocturnMappingEngine::generatePlistXml(s), false);
    scriptView_.setText(NocturnMappingEngine::generateLauncherScript(s), false);
    logView_.setText(mainLog_.joinIntoString("\n"), false);
    repaint();
}

void LaunchDaemonComponent::paint(juce::Graphics& g)
{
    const int halfW = (getWidth() - 16) / 2;
    const int topH = 278;
    const int botY = topH + 16;
    const int botH = std::max(140, getHeight() - botY);

    theme::drawCard(g, { 0.0f, 0.0f, static_cast<float>(halfW), static_cast<float>(topH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);
    theme::drawCard(g, { static_cast<float>(halfW + 16), 0.0f, static_cast<float>(halfW), static_cast<float>(topH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);
    theme::drawCard(g, { 0.0f, static_cast<float>(botY), static_cast<float>(halfW), static_cast<float>(botH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);
    theme::drawCard(g, { static_cast<float>(halfW + 16), static_cast<float>(botY), static_cast<float>(halfW), static_cast<float>(botH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);

    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.5f, true));
    g.drawText("macOS LaunchDaemon Generator", 16, 12, 260, 22, juce::Justification::centredLeft, false);
    g.drawText("Log Rotation Simulator", halfW + 32, 12, 200, 22, juce::Justification::centredLeft, false);

    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(42, 12.0f, static_cast<float>(halfW - 12));
    g.drawHorizontalLine(42, static_cast<float>(halfW + 28), static_cast<float>(getWidth() - 12));

    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.0f));
    g.drawText("Auto-launch when USB device 4661:10 (Novation Nocturn) attaches.", 16, 48, halfW - 32, 18, juce::Justification::centredLeft, true);

    const int fw = (halfW - 44) / 2;
    g.drawText("macOS UserName", 16, 70, fw, 16, juce::Justification::centredLeft, false);
    g.drawText("LaunchDaemon Label", 28 + fw, 70, fw, 16, juce::Justification::centredLeft, false);
    g.drawText("Wrapper Script Path (Program)", 16, 120, halfW - 32, 16, juce::Justification::centredLeft, false);
    g.drawText("Autocrap Config Path", 16, 170, halfW - 32, 16, juce::Justification::centredLeft, false);
    g.drawText("StandardOutPath", 16, 220, fw, 16, juce::Justification::centredLeft, false);
    g.drawText("StandardErrorPath", 28 + fw, 220, fw, 16, juce::Justification::centredLeft, false);

    // Log stat cards
    const int sx = halfW + 32;
    const int sw = (halfW - 44) / 2;
    theme::drawCard(g, { static_cast<float>(sx), 54.0f, static_cast<float>(sw), 44.0f }, theme::kZinc950, theme::kZinc800, 8.0f);
    theme::drawCard(g, { static_cast<float>(sx + sw + 12), 54.0f, static_cast<float>(sw), 44.0f }, theme::kZinc950, theme::kZinc800, 8.0f);
    g.setColour(theme::kZinc500);
    g.setFont(theme::monoFont(9.5f));
    g.drawText("DATED LOG FILES", sx + 10, 60, sw - 20, 14, juce::Justification::centredLeft, false);
    g.drawText("ERROR LOG SIZE", sx + sw + 22, 60, sw - 20, 14, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc100);
    g.setFont(theme::monoFont(12.0f, true));
    g.drawText(juce::String(logFiles_.size()) + " / 10 before purge", sx + 10, 76, sw - 20, 16, juce::Justification::centredLeft, false);
    g.drawText(juce::String(errorLogSize_) + " bytes", sx + sw + 22, 76, sw - 20, 16, juce::Justification::centredLeft, false);

    // Bottom code headers
    g.setFont(theme::monoFont(11.5f));
    g.setColour(theme::kZinc200);
    g.drawText(proc_.getPlistSettings().label + ".plist", 16, botY + 10, halfW - 180, 22, juce::Justification::centredLeft, true);
    g.drawText("novationNocturn (bash wrapper)", halfW + 32, botY + 10, halfW - 180, 22, juce::Justification::centredLeft, true);
}

void LaunchDaemonComponent::resized()
{
    const int halfW = (getWidth() - 16) / 2;
    const int fw = (halfW - 44) / 2;

    userEd_.setBounds(16, 88, fw, 26);
    labelEd_.setBounds(28 + fw, 88, fw, 26);
    binEd_.setBounds(16, 138, halfW - 32, 26);
    cfgEd_.setBounds(16, 188, halfW - 32, 26);
    outEd_.setBounds(16, 238, fw, 26);
    errEd_.setBounds(28 + fw, 238, fw, 26);

    resetBtn_.setBounds(getWidth() - 68, 10, 56, 26);
    simBtn_.setBounds(getWidth() - 220, 10, 146, 26);
    logView_.setBounds(halfW + 32, 108, halfW - 48, 156);

    const int botY = 294;
    const int codeH = std::max(100, getHeight() - botY - 48);
    copyPlistBtn_.setBounds(halfW - 154, botY + 8, 56, 24);
    dlPlistBtn_.setBounds(halfW - 92, botY + 8, 78, 24);
    plistView_.setBounds(12, botY + 38, halfW - 24, codeH);

    copyScriptBtn_.setBounds(getWidth() - 154, botY + 8, 56, 24);
    dlScriptBtn_.setBounds(getWidth() - 92, botY + 8, 78, 24);
    scriptView_.setBounds(halfW + 28, botY + 38, halfW - 24, codeH);
}

} // namespace nocturn
