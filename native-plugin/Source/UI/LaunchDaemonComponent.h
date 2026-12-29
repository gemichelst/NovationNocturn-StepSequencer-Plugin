#pragma once

#include <JuceHeader.h>
#include <vector>
#include "../PluginProcessor.h"

namespace nocturn
{

/**
 * Native JUCE port of src/components/LaunchDaemonTab.tsx:
 * - Locked (read-only) macOS LaunchDaemon defaults
 * - Unified ZIP bundle download containing folder structure, wrapper script, configs, logs & plist
 * - Log Rotation Simulator (exact 10-file purge rule)
 * - Generated plist XML & NOCTURN.sequencer bash wrapper script with Copy buttons
 */
class LaunchDaemonComponent : public juce::Component
{
public:
    explicit LaunchDaemonComponent(NovationNocturnProcessor& proc);

    void refresh();
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void simulateAttach();
    void resetLogs();
    void downloadBundleZip();

    NovationNocturnProcessor& proc_;
    juce::TextEditor baseEd_, vst3Ed_, auEd_, labelEd_, binEd_, cfgEd_, outEd_, errEd_;
    juce::TextButton dlBundleBtn_   { "Download Bundle (.zip)" };
    juce::TextButton simBtn_        { "Simulate USB Plug-in" };
    juce::TextButton resetBtn_      { "Reset" };
    juce::TextEditor logView_;

    juce::TextEditor plistView_;
    juce::TextEditor scriptView_;
    juce::TextButton copyPlistBtn_  { "Copy" };
    juce::TextButton copyScriptBtn_ { "Copy" };

    std::vector<DaemonLogFile> logFiles_;
    juce::StringArray          mainLog_;
    int64_t                    errorLogSize_ = 0;
    std::unique_ptr<juce::FileChooser> chooser_;
};

} // namespace nocturn
