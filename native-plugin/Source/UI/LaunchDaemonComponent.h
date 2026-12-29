#pragma once

#include <JuceHeader.h>
#include <functional>
#include <vector>
#include "../PluginProcessor.h"

namespace nocturn
{

/**
 * 1:1 native JUCE port of src/components/LaunchDaemonTab.tsx:
 * - macOS LaunchDaemon form (userName, label, binPath, configPath, stdoutPath, stderrPath)
 * - Log Rotation Simulator (exact 10-file purge rule)
 * - Generated plist XML & novationNocturn bash wrapper script with Copy & Download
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

    NovationNocturnProcessor& proc_;
    juce::TextEditor userEd_, labelEd_, binEd_, cfgEd_, outEd_, errEd_;
    juce::TextButton simBtn_   { "Simulate USB Plug-in" };
    juce::TextButton resetBtn_ { "Reset" };
    juce::TextEditor logView_;

    juce::TextEditor plistView_;
    juce::TextEditor scriptView_;
    juce::TextButton copyPlistBtn_   { "Copy" };
    juce::TextButton dlPlistBtn_     { "Download" };
    juce::TextButton copyScriptBtn_  { "Copy" };
    juce::TextButton dlScriptBtn_    { "Download" };

    std::vector<DaemonLogFile> logFiles_;
    juce::StringArray          mainLog_;
    int64_t                    errorLogSize_ = 0;
    std::unique_ptr<juce::FileChooser> chooser_;
};

} // namespace nocturn
