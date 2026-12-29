#pragma once

#include <JuceHeader.h>
#include <vector>
#include "../PluginProcessor.h"

namespace nocturn
{

/**
 * Native JUCE port of src/components/LaunchDaemonTab.tsx:
 * - Locked (read-only) macOS LaunchDaemon defaults with "Fixed defaults" badge & launchd ~ note
 * - Unified Bundle ZIP download (NOCTURNsequencer-LaunchDaemon_v<ver>.zip)
 * - Automated macOS Installer ZIP download (NOVATION.sequencer.v<ver>_installer.zip — Intel & Apple Silicon)
 * - Clickable macOS Installer Download Targets card (tools.doerd.de)
 * - Dismissible export status banner
 * - Log Rotation Simulator (exact 10-file purge rule)
 * - Generated plist XML & NOCTURN.sequencer bash wrapper script with Copy/Copied feedback
 */
class LaunchDaemonComponent : public juce::Component,
                              private juce::Timer
{
public:
    explicit LaunchDaemonComponent(NovationNocturnProcessor& proc);
    ~LaunchDaemonComponent() override;

    void refresh();
    int getPreferredHeight() const noexcept;
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void simulateAttach();
    void resetLogs();
    void downloadBundleZip();
    void downloadInstallerZip();
    void setStatusMessage(const juce::String& msg);
    void clearStatusMessage();

    NovationNocturnProcessor& proc_;
    juce::String statusMessage_;
    juce::TextButton dismissStatusBtn_ { "Dismiss" };

    juce::TextEditor baseEd_, vst3Ed_, auEd_, labelEd_, binEd_, cfgEd_, outEd_, errEd_;
    juce::TextButton dlBundleBtn_      { "Download Bundle (.zip)" };
    juce::TextButton dlInstallerBtn_   { "Download macOS Installer (.zip)" };
    juce::TextButton simBtn_           { "Simulate USB Plug-in" };
    juce::TextButton resetBtn_         { "Reset" };
    juce::TextEditor logView_;

    juce::TextButton standaloneLinkBtn_ { "NOCTURNsequencer-STANDALONE_mac.zip" };
    juce::TextButton vst3LinkBtn_       { "NOCTURNsequencer-VST3.zip" };
    juce::TextButton auLinkBtn_         { "NOCTURNsequencer-AU.zip" };

    juce::TextEditor plistView_;
    juce::TextEditor scriptView_;
    juce::TextButton copyPlistBtn_     { "Copy" };
    juce::TextButton copyScriptBtn_    { "Copy" };
    int copiedKey_ = 0; // 0 = none, 1 = plist, 2 = script

    std::vector<DaemonLogFile> logFiles_;
    juce::StringArray          mainLog_;
    int64_t                    errorLogSize_ = 0;
    std::unique_ptr<juce::FileChooser> chooser_;
};

} // namespace nocturn
