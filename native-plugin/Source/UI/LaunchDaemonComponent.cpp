#include "LaunchDaemonComponent.h"
#include "Theme.h"
#include "../Drivers/MacInstallerBuilder.h"

#ifndef NOCTURN_APP_VERSION
#define NOCTURN_APP_VERSION "1.9.0.1"
#endif

namespace nocturn
{

LaunchDaemonComponent::LaunchDaemonComponent(NovationNocturnProcessor& proc)
    : proc_(proc)
{
    dismissStatusBtn_.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    dismissStatusBtn_.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    dismissStatusBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc400);
    dismissStatusBtn_.onClick = [this]() { clearStatusMessage(); };
    addChildComponent(dismissStatusBtn_);

    auto setupLockedField = [this](juce::TextEditor& ed, const juce::String& value, const juce::String& tip)
    {
        ed.setFont(theme::monoFont(10.5f));
        ed.setReadOnly(true);
        ed.setCaretVisible(false);
        ed.setTooltip(tip);
        ed.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950.withAlpha(0.9f));
        ed.setColour(juce::TextEditor::outlineColourId, theme::kZinc800);
        ed.setColour(juce::TextEditor::textColourId, theme::kZinc200);
        ed.setText(value, false);
        addAndMakeVisible(ed);
    };

    const auto& s = proc_.getPlistSettings();
    setupLockedField(baseEd_,  s.basePath,  "Default Path (read-only default)");
    setupLockedField(labelEd_, s.label,     "LaunchDaemon Label (read-only default)");
    setupLockedField(vst3Ed_,  s.vst3Path,  "Default VST3 Path (read-only default)");
    setupLockedField(auEd_,    s.auPath,    "Default AU Path (read-only default)");
    setupLockedField(binEd_,   s.binPath,   "Executable bash wrapper (+x) included in both archives.");
    setupLockedField(cfgEd_,   s.configPath,"nocturn-midi.json (default), plus nocturn-osc.json & nocturn-osc-raw.json.");
    setupLockedField(outEd_,   s.stdoutPath,"StandardOutPath (read-only default)");
    setupLockedField(errEd_,   s.stderrPath,"StandardErrorPath (read-only default)");

    dlBundleBtn_.setColour(juce::TextButton::buttonColourId, theme::kAmber500);
    dlBundleBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc950);
    dlBundleBtn_.setColour(juce::ComboBox::outlineColourId, theme::kAmber400);
    dlBundleBtn_.setTooltip(juce::String("Download NOCTURNsequencer-LaunchDaemon_v") + NOCTURN_APP_VERSION
                            + ".zip with folder structure, wrapper script, configs, logs, and plist template");
    dlBundleBtn_.onClick = [this]() { downloadBundleZip(); };
    addAndMakeVisible(dlBundleBtn_);

    dlInstallerBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc800);
    dlInstallerBtn_.setColour(juce::TextButton::textColourOffId, theme::kCyan200);
    dlInstallerBtn_.setColour(juce::ComboBox::outlineColourId, theme::kCyan400.withAlpha(0.65f));
    dlInstallerBtn_.setTooltip(juce::String("Download NOVATION.sequencer.v") + NOCTURN_APP_VERSION
                               + "_installer.zip with separate Apple Silicon & Intel macOS installers");
    dlInstallerBtn_.onClick = [this]() { downloadInstallerZip(); };
    addAndMakeVisible(dlInstallerBtn_);

    simBtn_.setColour(juce::TextButton::buttonColourId, theme::kCyan400);
    simBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc950);
    simBtn_.setColour(juce::ComboBox::outlineColourId, theme::kCyan300);
    simBtn_.setTooltip("Simulate a Novation Nocturn USB plug-in event and watch log rotation");
    simBtn_.onClick = [this]() { simulateAttach(); };
    addAndMakeVisible(simBtn_);

    resetBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    resetBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    resetBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    resetBtn_.setTooltip("Reset simulated log files");
    resetBtn_.onClick = [this]() { resetLogs(); };
    addAndMakeVisible(resetBtn_);

    auto setupLinkBtn = [this](juce::TextButton& b, const char* url)
    {
        b.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        b.setColour(juce::TextButton::textColourOffId, theme::kAmber300);
        b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        b.setTooltip(juce::String("Open ") + url);
        b.onClick = [url]() { juce::URL(url).launchInDefaultBrowser(); };
        addAndMakeVisible(b);
    };
    setupLinkBtn(standaloneLinkBtn_, MacInstallerBuilder::kStandaloneDownloadUrl);
    setupLinkBtn(vst3LinkBtn_,       MacInstallerBuilder::kVst3DownloadUrl);
    setupLinkBtn(auLinkBtn_,         MacInstallerBuilder::kAuDownloadUrl);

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
    copyPlistBtn_.setTooltip("Copy LaunchDaemon plist XML to clipboard");
    copyScriptBtn_.setTooltip("Copy bash wrapper script to clipboard");

    copyPlistBtn_.onClick = [this]()
    {
        juce::SystemClipboard::copyTextToClipboard(plistView_.getText());
        copiedKey_ = 1;
        copyPlistBtn_.setButtonText("Copied");
        copyPlistBtn_.setColour(juce::TextButton::textColourOffId, theme::kEmerald400);
        startTimer(1600);
    };
    copyScriptBtn_.onClick = [this]()
    {
        juce::SystemClipboard::copyTextToClipboard(scriptView_.getText());
        copiedKey_ = 2;
        copyScriptBtn_.setButtonText("Copied");
        copyScriptBtn_.setColour(juce::TextButton::textColourOffId, theme::kEmerald400);
        startTimer(1600);
    };

    addAndMakeVisible(copyPlistBtn_);
    addAndMakeVisible(copyScriptBtn_);

    refresh();
}

LaunchDaemonComponent::~LaunchDaemonComponent()
{
    stopTimer();
}

void LaunchDaemonComponent::timerCallback()
{
    stopTimer();
    if (copiedKey_ == 1)
    {
        copyPlistBtn_.setButtonText("Copy");
        copyPlistBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc200);
    }
    else if (copiedKey_ == 2)
    {
        copyScriptBtn_.setButtonText("Copy");
        copyScriptBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc200);
    }
    copiedKey_ = 0;
}

int LaunchDaemonComponent::getPreferredHeight() const noexcept
{
    return (statusMessage_.isNotEmpty() ? 46 : 0) + 744;
}

void LaunchDaemonComponent::setStatusMessage(const juce::String& msg)
{
    statusMessage_ = msg;
    dismissStatusBtn_.setVisible(true);
    resized();
    if (auto* ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        ed->resized();
    repaint();
}

void LaunchDaemonComponent::clearStatusMessage()
{
    statusMessage_.clear();
    dismissStatusBtn_.setVisible(false);
    resized();
    if (auto* ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        ed->resized();
    repaint();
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

            int count = 0;
            if (MacInstallerBuilder::writeLaunchDaemonZip(target, proc_.getPlistSettings(),
                                                          NOCTURN_APP_VERSION, count))
            {
                setStatusMessage("Downloaded LaunchDaemon bundle \"" + target.getFileName()
                                 + "\" (" + juce::String(count) + " files with ~/NOCTURN.sequencer folder layout).");
            }
            else
            {
                setStatusMessage("ERROR: Could not write \"" + target.getFullPathName() + "\".");
            }
        });
}

void LaunchDaemonComponent::downloadInstallerZip()
{
    const juce::String defaultName = juce::String("NOVATION.sequencer.v") + NOCTURN_APP_VERSION + "_installer.zip";
    chooser_ = std::make_unique<juce::FileChooser>(
        "Save macOS Installer Archive (.zip)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(defaultName),
        "*.zip");

    chooser_->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            const auto target = fc.getResult();
            if (target == juce::File{})
                return;

            int count = 0;
            if (MacInstallerBuilder::writeMacInstallerZip(target, proc_.getPlistSettings(),
                                                          NOCTURN_APP_VERSION, count))
            {
                setStatusMessage("Downloaded macOS Installer archive \"" + target.getFileName()
                                 + "\" (" + juce::String(count) + " files -- Intel & Apple Silicon launchers included).");
            }
            else
            {
                setStatusMessage("ERROR: Could not write \"" + target.getFullPathName() + "\".");
            }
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
    const int yOff = statusMessage_.isNotEmpty() ? 46 : 0;

    // Optional dismissible status banner
    if (statusMessage_.isNotEmpty())
    {
        theme::drawCard(g, { 0.0f, 0.0f, static_cast<float>(getWidth()), 34.0f },
                        theme::kZinc900, theme::kAmber400.withAlpha(0.55f), 8.0f);
        g.setColour(theme::kAmber200);
        g.setFont(theme::uiFont(11.0f));
        g.drawText(statusMessage_, 14, 0, getWidth() - 96, 34, juce::Justification::centredLeft, true);
    }

    const int topH = 420;
    const int simH = 264;
    const int dlY  = yOff + simH + 14;
    const int dlH  = topH - simH - 14; // 142
    const int botY = yOff + topH + 16;
    const int botH = std::max(180, getHeight() - botY);

    // Top-left card: LaunchDaemon Generator
    theme::drawCard(g, { 0.0f, static_cast<float>(yOff), static_cast<float>(halfW), static_cast<float>(topH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);
    // Top-right card A: Log Rotation Simulator
    theme::drawCard(g, { static_cast<float>(halfW + 16), static_cast<float>(yOff), static_cast<float>(halfW), static_cast<float>(simH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);
    // Top-right card B: macOS Installer Download Targets
    theme::drawCard(g, { static_cast<float>(halfW + 16), static_cast<float>(dlY), static_cast<float>(halfW), static_cast<float>(dlH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);
    // Bottom code preview cards
    theme::drawCard(g, { 0.0f, static_cast<float>(botY), static_cast<float>(halfW), static_cast<float>(botH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);
    theme::drawCard(g, { static_cast<float>(halfW + 16), static_cast<float>(botY), static_cast<float>(halfW), static_cast<float>(botH) },
                    theme::kZinc900.withAlpha(0.85f), theme::kZinc800, 12.0f);

    // Card titles & dividers
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.5f, true));
    g.drawText("macOS LaunchDaemon Generator", 16, yOff + 12, 240, 22, juce::Justification::centredLeft, false);
    g.drawText("Log Rotation Simulator", halfW + 32, yOff + 12, 200, 22, juce::Justification::centredLeft, false);

    // "Fixed defaults" lock badge (matching web LaunchDaemonTab.tsx)
    const int badgeX = halfW - 118;
    const int badgeY = yOff + 16;
    g.setColour(theme::kAmber400);
    g.drawRoundedRectangle(static_cast<float>(badgeX), static_cast<float>(badgeY + 4), 8.0f, 6.0f, 1.5f, 1.2f);
    juce::Path shackle;
    shackle.addArc(static_cast<float>(badgeX + 1.5f), static_cast<float>(badgeY + 1), 5.0f, 5.0f,
                   juce::MathConstants<float>::pi, juce::MathConstants<float>::twoPi, true);
    g.strokePath(shackle, juce::PathStrokeType(1.2f));
    g.setColour(theme::kZinc400);
    g.setFont(theme::monoFont(10.0f));
    g.drawText("Fixed defaults", badgeX + 12, yOff + 13, 94, 20, juce::Justification::centredLeft, false);

    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(yOff + 42, 12.0f, static_cast<float>(halfW - 12));
    g.drawHorizontalLine(yOff + 42, static_cast<float>(halfW + 28), static_cast<float>(getWidth() - 12));

    // Explanation matching launchd ~ rule
    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(10.5f));
    g.drawFittedText(
        "Standard macOS paths used when USB device 4661:10 (Novation Nocturn) attaches. "
        "Fields are locked; the macOS installer resolves '~' to your absolute home path (launchd does not expand '~').",
        16, yOff + 48, halfW - 32, 32, juce::Justification::topLeft, 2);

    // Locked field labels
    const int fw = (halfW - 44) / 2;
    g.drawText("Default Path", 16, yOff + 86, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("LaunchDaemon Label", 28 + fw, yOff + 86, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("Default VST3 Path", 16, yOff + 134, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("Default AU Path", 28 + fw, yOff + 134, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("Wrapper Script Path (Program)", 16, yOff + 182, halfW - 32, 14, juce::Justification::centredLeft, false);
    g.drawText("Autocrap Config Path", 16, yOff + 230, halfW - 32, 14, juce::Justification::centredLeft, false);
    g.drawText("StandardOutPath", 16, yOff + 278, fw, 14, juce::Justification::centredLeft, false);
    g.drawText("StandardErrorPath", 28 + fw, yOff + 278, fw, 14, juce::Justification::centredLeft, false);

    // Divider above unified download buttons
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(yOff + 332, 16.0f, static_cast<float>(halfW - 16));

    // Archive filename captions
    g.setColour(theme::kZinc500);
    g.setFont(theme::monoFont(10.0f));
    g.drawText(juce::String("Bundle: NOCTURNsequencer-LaunchDaemon_v") + NOCTURN_APP_VERSION + ".zip",
               16, yOff + 378, halfW - 32, 16, juce::Justification::centredLeft, true);
    g.drawText(juce::String("Installer: NOVATION.sequencer.v") + NOCTURN_APP_VERSION + "_installer.zip (Apple Silicon + Intel)",
               16, yOff + 394, halfW - 32, 16, juce::Justification::centredLeft, true);

    // Log stat cards
    const int sx = halfW + 32;
    const int sw = (halfW - 44) / 2;
    theme::drawCard(g, { static_cast<float>(sx), static_cast<float>(yOff + 54), static_cast<float>(sw), 44.0f },
                    theme::kZinc950, theme::kZinc800, 8.0f);
    theme::drawCard(g, { static_cast<float>(sx + sw + 12), static_cast<float>(yOff + 54), static_cast<float>(sw), 44.0f },
                    theme::kZinc950, theme::kZinc800, 8.0f);
    g.setColour(theme::kZinc500);
    g.setFont(theme::monoFont(9.5f));
    g.drawText("DATED LOG FILES", sx + 10, yOff + 60, sw - 20, 14, juce::Justification::centredLeft, false);
    g.drawText("ERROR LOG SIZE", sx + sw + 22, yOff + 60, sw - 20, 14, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc100);
    g.setFont(theme::monoFont(12.0f, true));
    g.drawText(juce::String(logFiles_.size()) + " / 10 before purge", sx + 10, yOff + 76, sw - 20, 16, juce::Justification::centredLeft, false);
    g.drawText(juce::String(errorLogSize_) + " bytes", sx + sw + 22, yOff + 76, sw - 20, 16, juce::Justification::centredLeft, false);

    // macOS Installer Download Targets card
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(12.0f, true));
    g.drawText("macOS Installer Download Targets", halfW + 32, dlY + 12, halfW - 48, 18, juce::Justification::centredLeft, false);

    const char* targetLabels[3] = {
        "Standalone -> /Applications/",
        "VST3 -> chosen VST3 path",
        "AU -> chosen AU path"
    };
    for (int i = 0; i < 3; ++i)
    {
        const float ry = static_cast<float>(dlY + 38 + i * 32);
        theme::drawCard(g, { static_cast<float>(halfW + 32), ry, static_cast<float>(halfW - 48), 26.0f },
                        theme::kZinc950, theme::kZinc800, 6.0f);
        g.setColour(theme::kZinc400);
        g.setFont(theme::monoFont(10.0f));
        g.drawText(targetLabels[i], halfW + 42, static_cast<int>(ry), 210, 26, juce::Justification::centredLeft, true);
    }

    // Bottom code headers (exact archive paths matching LaunchDaemonTab.tsx)
    g.setFont(theme::monoFont(11.0f));
    g.setColour(theme::kZinc200);
    g.drawText("LaunchDaemons/" + proc_.getPlistSettings().label + ".plist",
               16, botY + 10, halfW - 100, 22, juce::Justification::centredLeft, true);
    g.drawText("NOCTURN.sequencer/bin/NOCTURN.sequencer",
               halfW + 32, botY + 10, halfW - 100, 22, juce::Justification::centredLeft, true);
}

void LaunchDaemonComponent::resized()
{
    const int halfW = (getWidth() - 16) / 2;
    const int fw = (halfW - 44) / 2;
    const int yOff = statusMessage_.isNotEmpty() ? 46 : 0;

    dismissStatusBtn_.setVisible(statusMessage_.isNotEmpty());
    dismissStatusBtn_.setBounds(getWidth() - 74, 4, 62, 26);

    baseEd_.setBounds(16, yOff + 103, fw, 24);
    labelEd_.setBounds(28 + fw, yOff + 103, fw, 24);
    vst3Ed_.setBounds(16, yOff + 151, fw, 24);
    auEd_.setBounds(28 + fw, yOff + 151, fw, 24);
    binEd_.setBounds(16, yOff + 199, halfW - 32, 24);
    cfgEd_.setBounds(16, yOff + 247, halfW - 32, 24);
    outEd_.setBounds(16, yOff + 295, fw, 24);
    errEd_.setBounds(28 + fw, yOff + 295, fw, 24);

    // Unified download buttons side by side
    const int btnGap = 10;
    const int bundleW = std::min(176, (halfW - 32 - btnGap) / 2);
    const int instW = std::min(252, halfW - 32 - btnGap - bundleW);
    dlBundleBtn_.setBounds(16, yOff + 342, bundleW, 30);
    dlInstallerBtn_.setBounds(16 + bundleW + btnGap, yOff + 342, instW, 30);

    // Log Rotation Simulator
    resetBtn_.setBounds(getWidth() - 68, yOff + 10, 56, 26);
    simBtn_.setBounds(getWidth() - 220, yOff + 10, 146, 26);
    logView_.setBounds(halfW + 32, yOff + 108, halfW - 48, 142);

    // Download target link buttons
    const int dlY = yOff + 264 + 14;
    const int linkW = std::max(160, halfW - 266);
    const int linkX = getWidth() - 24 - linkW;
    standaloneLinkBtn_.setBounds(linkX, dlY + 38, linkW, 26);
    vst3LinkBtn_.setBounds(linkX, dlY + 70, linkW, 26);
    auLinkBtn_.setBounds(linkX, dlY + 102, linkW, 26);

    // Bottom code previews
    const int botY = yOff + 420 + 16;
    const int codeH = std::max(140, getHeight() - botY - 48);
    copyPlistBtn_.setBounds(halfW - 72, botY + 8, 58, 24);
    plistView_.setBounds(12, botY + 38, halfW - 24, codeH);

    copyScriptBtn_.setBounds(getWidth() - 72, botY + 8, 58, 24);
    scriptView_.setBounds(halfW + 28, botY + 38, halfW - 24, codeH);
}

} // namespace nocturn
