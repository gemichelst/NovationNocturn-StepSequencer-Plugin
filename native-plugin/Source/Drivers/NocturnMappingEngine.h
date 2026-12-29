#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>
#include "../Sequencer/SequencerTypes.h"

namespace nocturn
{

/**
 * Full C++ port of src/data/presets.ts + src/utils/mappingEngine.ts:
 * - Provides nocturn-midi.json, nocturn-osc.json, nocturn-osc-raw.json
 * - Expands Range and Single mapping definitions into ExpandedControl list
 * - Generates autocrap startup trace, macOS LaunchDaemon plist XML, and bash wrapper script
 */
class NocturnMappingEngine
{
public:
    struct PresetMeta
    {
        PresetKey    key;
        const char*  label;
        const char*  filename;
        const char*  description;
    };

    struct DawProfileMeta
    {
        DawProfile   profile;
        const char*  label;
        const char*  filename;
        int          defaultChannelOneIdx; // 1..16
        const char*  summary;
        const char*  description;
    };

    static const std::array<PresetMeta, 3>& getPresets();
    static juce::String getPresetJson(PresetKey key);
    static PresetMeta getPresetMeta(PresetKey key);

    static const std::array<DawProfileMeta, 2>& getDawProfiles();
    static DawProfileMeta getDawProfileMeta(DawProfile profile);
    static juce::String getDawProfileJson(DawProfile profile);

    static bool parseConfig(const juce::String& jsonText,
                            juce::var& outConfig,
                            std::vector<ExpandedControl>& outControls,
                            juce::String& outError);

    static bool isMidiInterface(const juce::var& config);
    static juce::String getOscOutAddr(const juce::var& config);
    static int getInEndpoint(const juce::var& config);
    static int getOutEndpoint(const juce::var& config);
    static int getVendorId(const juce::var& config);
    static int getProductId(const juce::var& config);

    static juce::StringArray generateStartupTrace(const juce::var& config,
                                                  const std::vector<ExpandedControl>& controls);

    static juce::String generatePlistXml(const PlistSettings& settings,
                                         const juce::String& resolvedHome = {},
                                         const juce::String& resolvedUser = {});
    static juce::String generateLauncherScript(const PlistSettings& settings);

    static const ExpandedControl* findControl(const std::vector<ExpandedControl>& controls,
                                              const juce::String& name);
};

} // namespace nocturn
