#pragma once

#include <JuceHeader.h>
#include "../Sequencer/SequencerTypes.h"

namespace nocturn
{

/**
 * Native C++ port of src/utils/macInstaller.ts + LaunchDaemon/Installer ZIP builders:
 * - Produces NOCTURNsequencer-LaunchDaemon_v<ver>.zip (folder tree, wrapper, configs, logs, plist, README)
 * - Produces NOVATION.sequencer.v<ver>_installer.zip (adds Intel x86_64 & Apple Silicon arm64 installers)
 * - Exposes the exact macOS release download URLs used by both web app and plugin
 */
class MacInstallerBuilder
{
public:
    static constexpr const char* kStandaloneDownloadUrl =
        "https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-STANDALONE_mac.zip";
    static constexpr const char* kVst3DownloadUrl =
        "https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-VST3.zip";
    static constexpr const char* kAuDownloadUrl =
        "https://tools.doerd.de/NOCTURNsequencer/NOCTURNsequencer-AU.zip";

    static juce::String stripTildePrefix(const juce::String& path);

    static juce::String generateInstallerCoreScript(const PlistSettings& settings,
                                                    const juce::String& version);
    static juce::String generateArchLauncher(const juce::String& arch,
                                             const juce::String& version);
    static juce::String generateDaemonReadme(const PlistSettings& settings,
                                             const juce::String& version);
    static juce::String generateInstallerReadme(const PlistSettings& settings,
                                                const juce::String& version);

    static bool writeLaunchDaemonZip(const juce::File& targetZip,
                                     const PlistSettings& settings,
                                     const juce::String& version,
                                     int& outEntryCount);

    static bool writeMacInstallerZip(const juce::File& targetZip,
                                     const PlistSettings& settings,
                                     const juce::String& version,
                                     int& outEntryCount);
};

} // namespace nocturn
