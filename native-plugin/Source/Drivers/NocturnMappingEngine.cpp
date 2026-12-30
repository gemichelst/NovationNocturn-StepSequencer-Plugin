#include "NocturnMappingEngine.h"

namespace nocturn
{

const std::array<NocturnMappingEngine::PresetMeta, 3>& NocturnMappingEngine::getPresets()
{
    static const std::array<PresetMeta, 3> kPresets {{
        {
            PresetKey::NocturnMidi,
            "MIDI (Virtual)",
            "nocturn-midi.json",
            "Default config launched by novationNocturn script. Virtual MIDI port \"autocrap\" on Channel 13."
        },
        {
            PresetKey::NocturnOsc,
            "OSC (Accumulate)",
            "nocturn-osc.json",
            "Bridges Nocturn controls to local UDP OSC endpoints (9900/9901/9902) with accumulated knob & toggle button states."
        },
        {
            PresetKey::NocturnOscRaw,
            "OSC (Raw)",
            "nocturn-osc-raw.json",
            "Forwards raw relative deltas and raw button events over OSC (127.0.0.1:9900-9902)."
        }
    }};
    return kPresets;
}

NocturnMappingEngine::PresetMeta NocturnMappingEngine::getPresetMeta(PresetKey key)
{
    return getPresets()[static_cast<size_t>(key)];
}

juce::String NocturnMappingEngine::getPresetJson(PresetKey key)
{
    switch (key)
    {
        case PresetKey::NocturnMidi:
            return R"json({
  "vendor_id": 4661,
  "product_id": 10,
  "in_endpoint": 1,
  "out_endpoint": 2,
  "interface": {
    "Midi": {
      "client_name": "autocrap",
      "out_port": { "Virtual": "autocrap" },
      "in_port": { "Virtual": "autocrap" }
    }
  },
  "mappings": [
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knob{i}",
          "ctrl_in_num": 64,
          "ctrl_out_num": 64,
          "ctrl_kind": { "Relative": { "mode": "Accumulate" } },
          "midi": { "channel": 13, "kind": "Cc", "num": 64 }
        }
      }
    },
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knob{i}Touch",
          "ctrl_in_num": 95,
          "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
          "midi": { "channel": 13, "kind": "Cc", "num": 95 }
        }
      }
    },
    {
      "Range": {
        "count": 16,
        "mapping": {
          "name": "button{i}",
          "ctrl_in_num": 112,
          "ctrl_out_num": 112,
          "ctrl_kind": { "OnOff": { "mode": "Toggle" } },
          "midi": { "channel": 13, "kind": "Cc", "num": 112 }
        }
      }
    },
    {
      "Single": {
        "name": "xfader",
        "ctrl_in_sequence": [72, 73],
        "ctrl_kind": "EightBit",
        "midi": { "channel": 13, "kind": "Cc", "num": 72 }
      }
    },
    {
      "Single": {
        "name": "xfaderTouch",
        "ctrl_in_num": 83,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 13, "kind": "Cc", "num": 83 }
      }
    },
    {
      "Single": {
        "name": "speedDial",
        "ctrl_in_num": 74,
        "ctrl_out_num": 80,
        "ctrl_kind": { "Relative": { "mode": "Accumulate" } },
        "midi": { "channel": 13, "kind": "Cc", "num": 74 }
      }
    },
    {
      "Single": {
        "name": "speedDialTouch",
        "ctrl_in_num": 82,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 13, "kind": "Cc", "num": 82 }
      }
    },
    {
      "Single": {
        "name": "speedDialButton",
        "ctrl_in_num": 81,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 13, "kind": "Cc", "num": 81 }
      }
    }
  ]
})json";

        case PresetKey::NocturnOsc:
            return R"json({
  "vendor_id": 4661,
  "product_id": 10,
  "in_endpoint": 1,
  "out_endpoint": 2,
  "interface": {
    "Osc": {
      "host_addr": "127.0.0.1:9900",
      "out_addr": "127.0.0.1:9901",
      "in_addr": "127.0.0.1:9902"
    }
  },
  "mappings": [
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knob{i}",
          "ctrl_in_num": 64,
          "ctrl_out_num": 64,
          "midi_num": 0,
          "ctrl_kind": { "Relative": { "mode": "Accumulate" } },
          "midi_kind": "Cc"
        }
      }
    },
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knobTouch{i}",
          "ctrl_in_num": 96,
          "midi_num": 0,
          "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
          "midi_kind": "Cc"
        }
      }
    },
    {
      "Range": {
        "count": 16,
        "mapping": {
          "name": "button{i}",
          "ctrl_in_num": 112,
          "ctrl_out_num": 112,
          "midi_num": 0,
          "ctrl_kind": { "OnOff": { "mode": "Toggle" } },
          "midi_kind": "Cc"
        }
      }
    },
    {
      "Single": {
        "name": "xfader",
        "ctrl_in_sequence": [72, 73],
        "midi_num": 20,
        "ctrl_kind": "EightBit",
        "midi_kind": "CoarseFine"
      }
    },
    {
      "Single": {
        "name": "xfaderTouch",
        "ctrl_in_num": 83,
        "midi_num": 20,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi_kind": "Cc"
      }
    },
    {
      "Single": {
        "name": "speedDial",
        "ctrl_in_num": 74,
        "ctrl_out_num": 80,
        "midi_num": 10,
        "ctrl_kind": { "Relative": { "mode": "Accumulate" } },
        "midi_kind": "Cc"
      }
    },
    {
      "Single": {
        "name": "speedDialButton",
        "ctrl_in_num": 81,
        "midi_num": 10,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi_kind": "Cc"
      }
    }
  ]
})json";

        case PresetKey::NocturnOscRaw:
            return R"json({
  "vendor_id": 4661,
  "product_id": 10,
  "in_endpoint": 1,
  "out_endpoint": 2,
  "interface": {
    "Osc": {
      "host_addr": "127.0.0.1:9900",
      "out_addr": "127.0.0.1:9901",
      "in_addr": "127.0.0.1:9902"
    }
  },
  "mappings": [
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knob{i}",
          "ctrl_in_num": 64,
          "ctrl_out_num": 64,
          "midi_num": 0,
          "ctrl_kind": { "Relative": { "mode": "Raw" } },
          "midi_kind": "Cc"
        }
      }
    },
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knobTouch{i}",
          "ctrl_in_num": 96,
          "midi_num": 0,
          "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
          "midi_kind": "Cc"
        }
      }
    },
    {
      "Range": {
        "count": 16,
        "mapping": {
          "name": "button{i}",
          "ctrl_in_num": 112,
          "ctrl_out_num": 112,
          "midi_num": 0,
          "ctrl_kind": { "OnOff": { "mode": "Raw" } },
          "midi_kind": "Cc"
        }
      }
    },
    {
      "Single": {
        "name": "xfader",
        "ctrl_in_sequence": [72, 73],
        "midi_num": 20,
        "ctrl_kind": "EightBit",
        "midi_kind": "CoarseFine"
      }
    },
    {
      "Single": {
        "name": "xfaderTouch",
        "ctrl_in_num": 83,
        "midi_num": 20,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi_kind": "Cc"
      }
    },
    {
      "Single": {
        "name": "speedDial",
        "ctrl_in_num": 74,
        "ctrl_out_num": 80,
        "midi_num": 10,
        "ctrl_kind": { "Relative": { "mode": "Raw" } },
        "midi_kind": "Cc"
      }
    },
    {
      "Single": {
        "name": "speedDialButton",
        "ctrl_in_num": 81,
        "midi_num": 10,
        "ctrl_kind": { "OnOff": { "mode": "Raw" } },
        "midi_kind": "Cc"
      }
    }
  ]
})json";
    }
    return {};
}

const std::array<NocturnMappingEngine::DawProfileMeta, 2>& NocturnMappingEngine::getDawProfiles()
{
    static const std::array<DawProfileMeta, 2> kProfiles {{
        {
            DawProfile::Maschine,
            "MASCHINE",
            "nocturn-maschine.json",
            1,
            "Ch 1 (0xB0)  |  Knobs CC 14-21  |  Pads Note 36-51 (C1-D#2)  |  Dial CC 1  |  Xfader CC 7",
            "Configured for NI Maschine MIDI Mode & Macro Learn: Ch 1 macros (CC 14-21), touch (CC 22-29), 16 group pads (Notes 36-51), Speed Dial CC 1, Push CC 64, Xfader CC 7."
        },
        {
            DawProfile::Bitwig,
            "BITWIG",
            "nocturn-bitwig.json",
            1,
            "Ch 1 Remote CC 20-27  |  Ch 10 Pads Note 36-51 (C1-D#2)  |  Dial CC 74  |  Xfader CC 11",
            "Configured for Bitwig Studio Remote Controls & Drum Machine: Ch 1 Remote knobs (CC 20-27), touch (CC 102-109), Ch 10 drum pads (Notes 36-51), Speed Dial CC 74, Push CC 81, Xfader CC 11."
        }
    }};
    return kProfiles;
}

NocturnMappingEngine::DawProfileMeta NocturnMappingEngine::getDawProfileMeta(DawProfile profile)
{
    if (profile == DawProfile::Bitwig)
        return getDawProfiles()[1];
    return getDawProfiles()[0];
}

juce::String NocturnMappingEngine::getDawProfileJson(DawProfile profile)
{
    switch (profile)
    {
        case DawProfile::Maschine:
            return R"json({
  "vendor_id": 4661,
  "product_id": 10,
  "in_endpoint": 1,
  "out_endpoint": 2,
  "daw_profile": "MASCHINE",
  "interface": {
    "Midi": {
      "client_name": "autocrap-maschine",
      "out_port": { "Virtual": "autocrap-maschine" },
      "in_port": { "Virtual": "autocrap-maschine" }
    }
  },
  "mappings": [
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knob{i}",
          "ctrl_in_num": 64,
          "ctrl_out_num": 64,
          "ctrl_kind": { "Relative": { "mode": "Accumulate" } },
          "midi": { "channel": 0, "kind": "Cc", "num": 14 }
        }
      }
    },
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knob{i}Touch",
          "ctrl_in_num": 95,
          "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
          "midi": { "channel": 0, "kind": "Cc", "num": 22 }
        }
      }
    },
    {
      "Range": {
        "count": 16,
        "mapping": {
          "name": "button{i}",
          "ctrl_in_num": 112,
          "ctrl_out_num": 112,
          "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
          "midi": { "channel": 0, "kind": "Note", "num": 36 }
        }
      }
    },
    {
      "Single": {
        "name": "xfader",
        "ctrl_in_sequence": [72, 73],
        "ctrl_kind": "EightBit",
        "midi": { "channel": 0, "kind": "Cc", "num": 7 }
      }
    },
    {
      "Single": {
        "name": "xfaderTouch",
        "ctrl_in_num": 83,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 0, "kind": "Cc", "num": 83 }
      }
    },
    {
      "Single": {
        "name": "speedDial",
        "ctrl_in_num": 74,
        "ctrl_out_num": 80,
        "ctrl_kind": { "Relative": { "mode": "Accumulate" } },
        "midi": { "channel": 0, "kind": "Cc", "num": 1 }
      }
    },
    {
      "Single": {
        "name": "speedDialTouch",
        "ctrl_in_num": 82,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 0, "kind": "Cc", "num": 82 }
      }
    },
    {
      "Single": {
        "name": "speedDialButton",
        "ctrl_in_num": 81,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 0, "kind": "Cc", "num": 64 }
      }
    }
  ]
})json";

        case DawProfile::Bitwig:
            return R"json({
  "vendor_id": 4661,
  "product_id": 10,
  "in_endpoint": 1,
  "out_endpoint": 2,
  "daw_profile": "BITWIG",
  "interface": {
    "Midi": {
      "client_name": "autocrap-bitwig",
      "out_port": { "Virtual": "autocrap-bitwig" },
      "in_port": { "Virtual": "autocrap-bitwig" }
    }
  },
  "mappings": [
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knob{i}",
          "ctrl_in_num": 64,
          "ctrl_out_num": 64,
          "ctrl_kind": { "Relative": { "mode": "Accumulate" } },
          "midi": { "channel": 0, "kind": "Cc", "num": 20 }
        }
      }
    },
    {
      "Range": {
        "count": 8,
        "mapping": {
          "name": "knob{i}Touch",
          "ctrl_in_num": 95,
          "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
          "midi": { "channel": 0, "kind": "Cc", "num": 102 }
        }
      }
    },
    {
      "Range": {
        "count": 16,
        "mapping": {
          "name": "button{i}",
          "ctrl_in_num": 112,
          "ctrl_out_num": 112,
          "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
          "midi": { "channel": 9, "kind": "Note", "num": 36 }
        }
      }
    },
    {
      "Single": {
        "name": "xfader",
        "ctrl_in_sequence": [72, 73],
        "ctrl_kind": "EightBit",
        "midi": { "channel": 0, "kind": "Cc", "num": 11 }
      }
    },
    {
      "Single": {
        "name": "xfaderTouch",
        "ctrl_in_num": 83,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 0, "kind": "Cc", "num": 83 }
      }
    },
    {
      "Single": {
        "name": "speedDial",
        "ctrl_in_num": 74,
        "ctrl_out_num": 80,
        "ctrl_kind": { "Relative": { "mode": "Accumulate" } },
        "midi": { "channel": 0, "kind": "Cc", "num": 74 }
      }
    },
    {
      "Single": {
        "name": "speedDialTouch",
        "ctrl_in_num": 82,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 0, "kind": "Cc", "num": 82 }
      }
    },
    {
      "Single": {
        "name": "speedDialButton",
        "ctrl_in_num": 81,
        "ctrl_kind": { "OnOff": { "mode": "Momentary" } },
        "midi": { "channel": 0, "kind": "Cc", "num": 81 }
      }
    }
  ]
})json";

        case DawProfile::Default:
            return getPresetJson(PresetKey::NocturnMidi);
    }
    return {};
}

static void describeCtrlKind(const juce::var& kind, juce::String& outLogic, juce::String& outMode)
{
    if (kind.isString() && kind.toString() == "EightBit")
    {
        outLogic = "EightBitLogic";
        outMode = "EightBit";
        return;
    }
    if (auto* obj = kind.getDynamicObject())
    {
        if (obj->hasProperty("Relative"))
        {
            outLogic = "RelativeLogic";
            if (auto* r = obj->getProperty("Relative").getDynamicObject())
                outMode = r->getProperty("mode").toString();
            else
                outMode = "Accumulate";
            return;
        }
        if (obj->hasProperty("OnOff"))
        {
            outLogic = "OnOffLogic";
            if (auto* o = obj->getProperty("OnOff").getDynamicObject())
                outMode = o->getProperty("mode").toString();
            else
                outMode = "Momentary";
            return;
        }
    }
    outLogic = "OnOffLogic";
    outMode = "Momentary";
}

static ExpandedControl buildExpanded(const juce::var& mapping, int offset)
{
    ExpandedControl c;
    auto* m = mapping.getDynamicObject();
    if (!m) return c;

    c.name = m->getProperty("name").toString().replace("{i}", juce::String(offset));
    c.id = c.name + "-" + juce::String(offset);
    c.oscAddr = "/" + c.name;
    describeCtrlKind(m->getProperty("ctrl_kind"), c.logicType, c.mode);

    if (m->hasProperty("ctrl_in_num"))
        c.ctrlInNum = static_cast<int>(m->getProperty("ctrl_in_num")) + offset;
    if (m->hasProperty("ctrl_out_num"))
        c.ctrlOutNum = static_cast<int>(m->getProperty("ctrl_out_num")) + offset;
    if (const auto* seq = m->getProperty("ctrl_in_sequence").getArray())
    {
        for (const auto& sv : *seq)
            c.ctrlInSequence.push_back(static_cast<int>(sv));
    }

    if (auto* midi = m->getProperty("midi").getDynamicObject())
    {
        c.midiChannel = static_cast<int>(midi->getProperty("channel"));
        c.midiKind = midi->getProperty("kind").toString();
        if (midi->hasProperty("num"))
            c.midiNum = static_cast<int>(midi->getProperty("num")) + offset;
    }
    else
    {
        c.midiKind = m->hasProperty("midi_kind") ? m->getProperty("midi_kind").toString() : "Cc";
        if (m->hasProperty("midi_num"))
            c.midiNum = static_cast<int>(m->getProperty("midi_num")) + offset;
    }
    return c;
}

bool NocturnMappingEngine::parseConfig(const juce::String& jsonText,
                                       juce::var& outConfig,
                                       std::vector<ExpandedControl>& outControls,
                                       juce::String& outError)
{
    juce::var parsed;
    const auto res = juce::JSON::parse(jsonText, parsed);
    if (res.failed())
    {
        outError = res.getErrorMessage();
        return false;
    }

    auto* root = parsed.getDynamicObject();
    if (!root || !root->hasProperty("interface") || !root->getProperty("mappings").isArray())
    {
        outError = "Config must include \"interface\" and \"mappings\" array.";
        return false;
    }

    outControls.clear();
    if (const auto* arr = root->getProperty("mappings").getArray())
    {
        for (const auto& entry : *arr)
        {
            auto* eo = entry.getDynamicObject();
            if (!eo) continue;
            if (eo->hasProperty("Range"))
            {
                if (auto* r = eo->getProperty("Range").getDynamicObject())
                {
                    const int count = juce::jlimit(0, 128, static_cast<int>(r->getProperty("count")));
                    const auto m = r->getProperty("mapping");
                    for (int i = 0; i < count; ++i)
                        outControls.push_back(buildExpanded(m, i));
                }
            }
            else if (eo->hasProperty("Single"))
            {
                outControls.push_back(buildExpanded(eo->getProperty("Single"), 0));
            }
        }
    }

    outConfig = parsed;
    outError.clear();
    return true;
}

bool NocturnMappingEngine::isMidiInterface(const juce::var& config)
{
    if (auto* r = config.getDynamicObject())
        if (auto* iface = r->getProperty("interface").getDynamicObject())
            return iface->hasProperty("Midi");
    return true;
}

juce::String NocturnMappingEngine::getOscOutAddr(const juce::var& config)
{
    if (auto* r = config.getDynamicObject())
        if (auto* iface = r->getProperty("interface").getDynamicObject())
            if (auto* osc = iface->getProperty("Osc").getDynamicObject())
                if (osc->hasProperty("out_addr"))
                    return osc->getProperty("out_addr").toString();
    return "127.0.0.1:9901";
}

int NocturnMappingEngine::getInEndpoint(const juce::var& config)
{
    if (auto* r = config.getDynamicObject())
        if (r->hasProperty("in_endpoint"))
            return static_cast<int>(r->getProperty("in_endpoint"));
    return protocol::kInEndpoint;
}

int NocturnMappingEngine::getOutEndpoint(const juce::var& config)
{
    if (auto* r = config.getDynamicObject())
        if (r->hasProperty("out_endpoint"))
            return static_cast<int>(r->getProperty("out_endpoint"));
    return protocol::kOutEndpoint;
}

int NocturnMappingEngine::getVendorId(const juce::var& config)
{
    if (auto* r = config.getDynamicObject())
        if (r->hasProperty("vendor_id"))
            return static_cast<int>(r->getProperty("vendor_id"));
    return protocol::kVendorId;
}

int NocturnMappingEngine::getProductId(const juce::var& config)
{
    if (auto* r = config.getDynamicObject())
        if (r->hasProperty("product_id"))
            return static_cast<int>(r->getProperty("product_id"));
    return protocol::kProductId;
}

juce::StringArray NocturnMappingEngine::generateStartupTrace(const juce::var& config,
                                                             const std::vector<ExpandedControl>& controls)
{
    const int vid = getVendorId(config);
    const int pid = getProductId(config);
    const int inEp = getInEndpoint(config);
    const int outEp = getOutEndpoint(config);

    juce::StringArray lines;
    lines.add("[*] config loaded: vendor_id=" + juce::String(vid) + " (" + formatHexWord(vid) +
              "), product_id=" + juce::String(pid) + " (" + formatHexWord(pid) + ")");
    lines.add("[*] active configuration: 1");
    lines.add("[*] manufacturer: Some(\"Novation DMS Ltd\")");
    lines.add("[*] product: Some(\"Nocturn\")");
    lines.add("[*] control in endpoint: address=" + juce::String(128 + inEp) +
              " (" + formatHexByte(128 + inEp) + "), Interrupt, In");
    lines.add("[*] control out endpoint: address=" + juce::String(outEp) +
              " (" + formatHexByte(outEp) + "), Interrupt, Out");

    for (const auto& ctrl : controls)
    {
        const juce::String outStr = ctrl.ctrlOutNum >= 0 ? juce::String(ctrl.ctrlOutNum) : "None";
        if (ctrl.logicType == "RelativeLogic")
        {
            lines.add("[*] adding RelativeLogic { mode: " + ctrl.mode +
                      ", ctrl_in_num: " + juce::String(ctrl.ctrlInNum) +
                      ", ctrl_out_num: " + outStr +
                      ", osc_addr: \"" + ctrl.oscAddr + "\" }");
        }
        else if (ctrl.logicType == "OnOffLogic")
        {
            lines.add("[*] adding OnOffLogic { mode: " + ctrl.mode +
                      ", ctrl_in_num: " + juce::String(ctrl.ctrlInNum) +
                      ", ctrl_out_num: " + outStr +
                      ", osc_addr: \"" + ctrl.oscAddr + "\" }");
        }
        else
        {
            juce::StringArray seq;
            for (int v : ctrl.ctrlInSequence) seq.add(juce::String(v));
            lines.add("[*] adding EightBitLogic { ctrl_in_sequence: [" + seq.joinIntoString(", ") +
                      "], osc_addr: \"" + ctrl.oscAddr + "\" }");
        }
    }
    return lines;
}

static juce::String xmlEsc(const juce::String& s)
{
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;");
}

juce::String NocturnMappingEngine::generatePlistXml(const PlistSettings& settings,
                                                    const juce::String& resolvedHome,
                                                    const juce::String& resolvedUser)
{
    auto resolve = [&resolvedHome](const juce::String& p) -> juce::String
    {
        if (resolvedHome.isNotEmpty() && p.startsWith("~/"))
            return resolvedHome + p.substring(1);
        if (resolvedHome.isNotEmpty() && p == "~")
            return resolvedHome;
        return p;
    };

    const juce::String user = resolvedUser.isNotEmpty()
        ? resolvedUser
        : (settings.userName.startsWith("auto") ? juce::String("__USER__") : settings.userName);
    const juce::String bin = resolve(settings.binPath);
    const juce::String out = resolve(settings.stdoutPath);
    const juce::String err = resolve(settings.stderrPath);

    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
           "<plist version=\"1.0\">\n"
           "<dict>\n"
           "\t<key>UserName</key>\n\t<string>" + xmlEsc(user) + "</string>\n"
           "\t<key>StandardOutPath</key>\n\t<string>" + xmlEsc(out) + "</string>\n"
           "\t<key>StandardErrorPath</key>\n\t<string>" + xmlEsc(err) + "</string>\n"
           "\t<key>Label</key>\n\t<string>" + xmlEsc(settings.label) + "</string>\n"
           "\t<key>Program</key>\n\t<string>" + xmlEsc(bin) + "</string>\n"
           "\t<key>ProgramArguments</key>\n\t<array>\n\t\t<string>" + xmlEsc(bin) + "</string>\n\t</array>\n"
           "\t<key>ThrottleInterval</key>\n\t<integer>10</integer>\n"
           "\t<key>LaunchEvents</key>\n\t<dict>\n"
           "\t\t<key>com.apple.iokit.matching</key>\n\t\t<dict>\n"
           "\t\t\t<key>com.apple.device-attach</key>\n\t\t\t<dict>\n"
           "\t\t\t\t<key>idVendor</key>\n\t\t\t\t<integer>" + juce::String(settings.vendorId) + "</integer>\n"
           "\t\t\t\t<key>idProduct</key>\n\t\t\t\t<integer>" + juce::String(settings.productId) + "</integer>\n"
           "\t\t\t\t<key>IOProviderClass</key>\n\t\t\t\t<string>IOUSBDevice</string>\n"
           "\t\t\t\t<key>IOMatchLaunchStream</key>\n\t\t\t\t<true/>\n"
           "\t\t\t</dict>\n\t\t</dict>\n\t</dict>\n</dict>\n</plist>\n";
}

juce::String NocturnMappingEngine::generateLauncherScript(const PlistSettings& settings)
{
    auto expandBash = [](const juce::String& p) -> juce::String
    {
        if (p.startsWith("~/"))
            return "$HOME" + p.substring(1);
        if (p == "~")
            return "$HOME";
        return p;
    };

    const juce::String binPathBash = expandBash(settings.binPath);
    const juce::String outPathBash = expandBash(settings.stdoutPath);
    const juce::String errPathBash = expandBash(settings.stderrPath);
    const juce::String cfgPathBash = expandBash(settings.configPath);

    return "#!/usr/bin/env bash\n"
           "set -euo pipefail\n\n"
           "export PATH=\"/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin:${PATH:-}\"\n\n"
           "d=\"$(date '+%Y-%m-%d_%H%M%S')\"\n"
           "binPath=\"" + binPathBash + "\"\n"
           "binDir=\"$(dirname \"$binPath\")\"\n"
           "logFile=\"" + outPathBash + "\"\n"
           "logFileE=\"" + errPathBash + "\"\n"
           "logDir=\"$(dirname \"$logFile\")\"\n"
           "cfgFile=\"" + cfgPathBash + "\"\n"
           "logFileD=\"$logDir/NOCTURN.sequencer-$d.log\"\n\n"
           "mkdir -p \"$logDir\" \"$(dirname \"$logFileE\")\"\n\n"
           "logger() {\n"
           "\tlocal curDate\n"
           "\tcurDate=\"$(date '+%Y-%m-%d_%H:%M:%S')\"\n"
           "\tprintf '\\n%s   %s\\n' \"$curDate\" \"$1\" >> \"$logFile\"\n"
           "}\n\n"
           "logFileCount=\"$(find \"$logDir\" -maxdepth 1 -type f -name 'NOCTURN.sequencer-20*.log' 2>/dev/null | wc -l | tr -d ' ')\"\n\n"
           "if [[ \"$logFileCount\" -ge 10 ]]; then\n"
           "\tlogger \"found $logFileCount datelog files > deleting\"\n"
           "\tfind \"$logDir\" -maxdepth 1 -type f -name 'NOCTURN.sequencer-20*.log' -delete\n"
           "\tlogger \"deleted $logFileCount datelog files\"\n"
           "\t: > \"$logFileE\"\n"
           "\tlogger \"reset errorlog file\"\n"
           "fi\n\n"
           ": > \"$logFileD\"\n"
           "logger \"created datelog file ($logFileD)\"\n\n"
           "AUTOCRAP_BIN=\"\"\n"
           "for candidate in \\\n"
           "\t\"$binDir/autocrap/autocrap\" \\\n"
           "\t\"$binDir/autocrap\" \\\n"
           "\t\"/opt/homebrew/bin/autocrap\" \\\n"
           "\t\"/usr/local/bin/autocrap\" \\\n"
           "\t\"$(command -v autocrap 2>/dev/null || true)\"; do\n"
           "\tif [[ -n \"$candidate\" && -x \"$candidate\" ]]; then\n"
           "\t\tAUTOCRAP_BIN=\"$candidate\"\n"
           "\t\tbreak\n"
           "\tfi\n"
           "done\n\n"
           "if [[ -z \"$AUTOCRAP_BIN\" ]]; then\n"
           "\tlogger \"ERROR: autocrap binary not found. Place autocrap in $binDir/autocrap or install it into /opt/homebrew/bin or /usr/local/bin.\"\n"
           "\techo \"ERROR: autocrap binary not found.\" >> \"$logFileE\"\n"
           "\texit 1\n"
           "fi\n\n"
           "if [[ ! -f \"$cfgFile\" ]]; then\n"
           "\tlogger \"ERROR: config file not found at $cfgFile\"\n"
           "\techo \"ERROR: config file not found at $cfgFile\" >> \"$logFileE\"\n"
           "\texit 1\n"
           "fi\n\n"
           "logger \"exec $AUTOCRAP_BIN -c $cfgFile\"\n"
           "exec \"$AUTOCRAP_BIN\" -c \"$cfgFile\" >> \"$logFileD\" 2>> \"$logFileE\"\n";
}

const ExpandedControl* NocturnMappingEngine::findControl(const std::vector<ExpandedControl>& controls,
                                                         const juce::String& name)
{
    for (const auto& c : controls)
        if (c.name == name) return &c;
    return nullptr;
}

} // namespace nocturn
