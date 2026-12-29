#include "LaunchDaemonComponent.h"
#include "Theme.h"

#ifndef NOCTURN_APP_VERSION
#define NOCTURN_APP_VERSION "1.8.0.0"
#endif

namespace nocturn
{

namespace
{
juce::String stripTildePrefix(const juce::String& p)
{
    juce::String out = p;
    if (out.startsWith("~/"))
        out = out.substring(2);
    while (out.startsWith("/"))
        out = out.substring(1);
    return out;
}

void addZipTextEntry(juce::ZipFile::Builder& builder, const juce::String& entryPath, const juce::String& content)
{
    auto* stream = new juce::MemoryInputStream(content.toRawUTF8(),
                                               static_cast<size_t>(content.getNumBytesAsUTF8()),
                                               true);
    builder.addEntry(stream, 9, entryPath, juce::Time::getCurrentTime());
}
} // namespace

LaunchDaemonComponent::LaunchDaemonComponent(NovationNocturnProcessor& proc)
    : proc_(proc)
{
    auto setupLockedField = [this](juce::TextEditor& ed, const juce::String& value)
    {
        ed.setFont(theme::monoFont(10.5f));
        ed.setReadOnly(true);
        ed.setCaretVisible(false);
        ed.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950.withAlpha(0.7f));
        ed.setColour(juce::TextEditor::outlineColourId, theme::kZinc800);
        ed.setColour(juce::TextEditor::textColourId, theme::kZinc300);
        ed.setText(value, false);
        addAndMakeVisible(ed);
    };

    const auto& s = proc_.getPlistSettings();
    setupLockedField(baseEd_,  s.basePath);
    setupLockedField(labelEd_, s.label);
    setupLockedField(vst3Ed_,  s.vst3Path);
    setupLockedField(auEd_,    s.auPath);
    setupLockedField(binEd_,   s.binPath);
    setupLockedField(cfgEd_,   s.configPath);
    setupLockedField(outEd_,   s.stdoutPath);
    setupLockedField(errEd_,   s.stderrPath);

    dlBundleBtn_.setColour(juce::TextButton::buttonColourId, theme::kAmber500);
    dlBundleBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc950);
    dlBundleBtn_.setColour(juce::ComboBox::outlineColourId, theme::kAmber400);
    dlBundleBtn_.onClick = [this]() { downloadBundleZip(); };
    addAndMakeVisible(dlBundleBtn_);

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

    mainLog_.add("Ready. Click \"Simulate USB Plug-in\" to test the NOCTURN.sequencer log rotation logic.");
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

    auto styleCopy = [](juce::TextButton& b)
    {
        b.setColour(juce::TextButton::buttonColourId, theme::kZinc800);
        b.setColour(juce::TextButton::textColourOffId, theme::kZinc200);
        b.setColour(juce::ComboBox::outlineColourId, theme::kZinc700);
    };
    styleCopy(copyPlistBtn_);
    styleCopy(copyScriptBtn_);

    copyPlistBtn_.onClick = [this]()
    {
        juce::SystemClipboard::copyTextToClipboard(plistView_.getText());
    };
    copyScriptBtn_.onClick = [this]()
    {
        juce::SystemClipboard::copyTextToClipboard(scriptView_.getText());
    };

    addAndMakeVisible(copyPlistBtn_);
    addAndMakeVisible(copyScriptBtn_);

    refresh();
}

void LaunchDaemonComponent::downloadBundleZip()
{
    const juce::String defaultName = juce::String("NOCTURNsequencer-LaunchDaemon_v") + NOCTURN_APP_VERSION + ".zip";
    chooser_ = std::make_unique<juce::FileChooser>(
        "Save LaunchDaemon Bundle (.zip)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(defaultName),
        "*.zip");

    chooser_->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            const auto target = fc.getResult();
            if (target == juce::File{})
                return;

            const auto& s = proc_.getPlistSettings();
            const juce::String baseRel = stripTildePrefix(s.basePath);
            const juce::String binRel  = stripTildePrefix(s.binPath);
            const juce::String outRel  = stripTildePrefix(s.stdoutPath);
            const juce::String errRel  = stripTildePrefix(s.stderrPath);

            juce::ZipFile::Builder builder;
            addZipTextEntry(builder, binRel, NocturnMappingEngine::generateLauncherScript(s));
            addZipTextEntry(builder, baseRel + "/config/nocturn-midi.json",
                            NocturnMappingEngine::getPresetJson(PresetKey::NocturnMidi));
            addZipTextEntry(builder, baseRel + "/config/nocturn-osc.json",
                            NocturnMappingEngine::getPresetJson(PresetKey::NocturnOsc));
            addZipTextEntry(builder, baseRel + "/config/nocturn-osc-raw.json",
                            NocturnMappingEngine::getPresetJson(PresetKey::NocturnOscRaw));
            addZipTextEntry(builder, outRel, "");
            addZipTextEntry(builder, errRel, "");
            addZipTextEntry(builder, "LaunchDaemons/" + s.label + ".plist",
                            NocturnMappingEngine::generatePlistXml(s, "__HOME__", "__USER__"));

            const juce::String readme =
                "NOCTURN.sequencer v" + juce::String(NOCTURN_APP_VERSION) + " - macOS LaunchDaemon Bundle\n"
                "=========================================================\n\n"
                "Contents:\n"
                "  " + binRel + " (run chmod +x after extracting)\n"
                "  " + baseRel + "/config/nocturn-midi.json\n"
                "  " + baseRel + "/config/nocturn-osc.json\n"
                "  " + baseRel + "/config/nocturn-osc-raw.json\n"
                "  " + outRel + "\n"
                "  " + errRel + "\n"
                "  LaunchDaemons/" + s.label + ".plist\n\n"
                "IMPORTANT macOS launchd note:\n"
                "  launchd does NOT expand '~' inside .plist files.\n"
                "  Replace __HOME__ with /Users/<username> and __USER__ with <username>\n"
                "  before loading the plist with launchctl bootstrap.\n";
            addZipTextEntry(builder, "README-DAEMON.txt", readme);

            if (target.existsAsFile())
                target.deleteFile();
            juce::FileOutputStream fos(target);
            if (fos.openedOk())
                builder.writeToStream(fos, nullptr);
        });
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
    nf.name = "NOCTURN.sequencer-" + compact + "-" + juce::String(logFiles_.size()) + ".log";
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
    baseEd_.setText(s.basePath, false);
    labelEd_.setText(s.label, false);
    vst3Ed_.setText(s.vst3Path, false);
    auEd_.setText(s.auPath, false);
    binEd_.setText(s.binPath, false);
    cfgEd_.setText(s.configPath, false);
    outEd_.setText(s.stdoutPath, false);
    errEd_.setText(s.stderrPath, false);
    plistView_.setText(NocturnMappingEngine::generatePlistXml(s, "__HOME__", "__USER__"), false);
    scriptView_.setText(NocturnMappingEngine::generateLauncherScript(s), false);
    logView_.setText(mainLog_.joinIntoString("\n"), false);
    repaint();
}

void LaunchDaemonComponent::paint(juce::Graphics& g)
{
    const int halfW = (getWidth() - 16) / 2;
    const int topH = 296;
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
    g.drawText("macOS LaunchDaemon Generator", 16, 12, 240, 22, juce::Justification::centredLeft, false);
    g.drawText("Log Rotation Simulator", halfW + 32, 12, 200, 22, juce::Justification::centredLeft, false);

    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(42, 12.0f, static_cast<float>(halfW - 12));
    g.drawHorizontalLine(42, static_cast<float>(halfW + 28), static_cast<float>(getWidth() - 12));

    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(10.5f));
    g.drawText("Locked default paths (USB 4661:10). Export everything in one ZIP bundle.", 16, 47, halfW - 32, 16, juce::Justification::centredLeft, true);

    const int fw = (halfW - 44) / 2;
    g.drawText("Default Path", 16, 66, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("LaunchDaemon Label", 28 + fw, 66, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("Default VST3 Path", 16, 110, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("Default AU Path", 28 + fw, 110, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("Wrapper Script Path (Program)", 16, 154, halfW - 32, 14, juce::Justification::centredLeft, false);
    g.drawText("Autocrap Config Path", 16, 198, halfW - 32, 14, juce::Justification::centredLeft, false);
    g.drawText("StandardOutPath", 16, 242, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("StandardErrorPath", 28 + fw, 242, fw, 14, juce::Justification::centredLeft, false);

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
    g.setFont(theme::monoFont(11.0f));
    g.setColour(theme::kZinc200);
    g.drawText(proc_.getPlistSettings().label + ".plist (template)", 16, botY + 10, halfW - 100, 22, juce::Justification::centredLeft, true);
    g.drawText("NOCTURN.sequencer (bash wrapper)", halfW + 32, botY + 10, halfW - 100, 22, juce::Justification::centredLeft, true);
}

void LaunchDaemonComponent::resized()
{
    const int halfW = (getWidth() - 16) / 2;
    const int fw = (halfW - 44) / 2;

    dlBundleBtn_.setBounds(halfW - 168, 10, 156, 26);

    baseEd_.setBounds(16, 82, fw, 23);
    labelEd_.setBounds(28 + fw, 82, fw, 23);
    vst3Ed_.setBounds(16, 126, fw, 23);
    auEd_.setBounds(28 + fw, 126, fw, 23);
    binEd_.setBounds(16, 170, halfW - 32, 23);
    cfgEd_.setBounds(16, 214, halfW - 32, 23);
    outEd_.setBounds(16, 258, fw, 23);
    errEd_.setBounds(28 + fw, 258, fw, 23);

    resetBtn_.setBounds(getWidth() - 68, 10, 56, 26);
    simBtn_.setBounds(getWidth() - 220, 10, 146, 26);
    logView_.setBounds(halfW + 32, 108, halfW - 48, 174);

    const int botY = 312;
    const int codeH = std::max(100, getHeight() - botY - 48);
    copyPlistBtn_.setBounds(halfW - 72, botY + 8, 58, 24);
    plistView_.setBounds(12, botY + 38, halfW - 24, codeH);

    copyScriptBtn_.setBounds(getWidth() - 72, botY + 8, 58, 24);
    scriptView_.setBounds(halfW + 28, botY + 38, halfW - 24, codeH);
}

} // namespace nocturn
