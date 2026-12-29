#include "HelpComponent.h"
#include "Theme.h"
#include "../Drivers/NocturnProtocol.h"
#include "../Sequencer/SequencerTypes.h"
#include <algorithm>
#include <cmath>

namespace nocturn
{

HelpComponent::HelpComponent(NovationNocturnProcessor& proc)
    : proc_(proc)
{
    setRepaintsOnMouseActivity(true);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void HelpComponent::resized()
{
    const float w = static_cast<float>(getWidth());
    warnCard_ = { 0.0f, 0.0f, w, 92.0f };
    diagramCard_ = { 0.0f, 108.0f, w, 396.0f };

    // Centered realistic Nocturn hardware outline inside diagramCard_
    const float chW = std::min(880.0f, w - 56.0f);
    const float chH = 296.0f;
    chassisRect_ = { (w - chW) * 0.5f, diagramCard_.getY() + 74.0f, chW, chH };

    inspectorCard_ = { 0.0f, diagramCard_.getBottom() + 16.0f, w, 134.0f };
    rebuildHotspots();
}

void HelpComponent::rebuildHotspots()
{
    hotspots_.clear();
    if (chassisRect_.isEmpty()) return;

    const int ch = proc_.getSequencer().getChaseSettings().midiOutChannel;
    const juce::String chHex = formatHexByte(protocol::midiCcStatus(ch));
    const auto tracks = proc_.getSequencer().getTracksSnapshot();

    const float cx = chassisRect_.getX();
    const float cy = chassisRect_.getY();
    const float cw = chassisRect_.getWidth();

    // 1. Top row: K1-K8 rotary encoders with touch rings
    const float knobRowY = cy + 66.0f;
    const float knobSpacing = (cw - 84.0f) / 8.0f;
    for (int i = 0; i < 8; ++i)
    {
        const float kx = cx + 42.0f + knobSpacing * (static_cast<float>(i) + 0.5f);
        const float r = 34.0f;
        const auto& trk = tracks[static_cast<size_t>(i)];
        const juce::String displayName = trk.customSampleName.isNotEmpty() ? trk.customSampleName : trk.name;
        Hotspot h;
        h.kind = HotspotKind::Knob;
        h.index = i;
        h.bounds = { kx - r, knobRowY - r, r * 2.0f, r * 2.0f + 18.0f };
        h.title = "K" + juce::String(i + 1) + " Rotary Encoder (" + displayName + ")";
        h.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  ·  Turn: CC " + juce::String(protocol::kKnobInBase + i)
                   + "  ·  LED Ring: CC " + juce::String(protocol::kKnobOutBase + i)
                   + "  ·  Touch: CC " + juce::String(protocol::kKnobTouchBase + i);
        h.normalUse = "Adjusts the currently selected Speed Dial parameter (VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, or DLY) for lane K"
                    + juce::String(i + 1) + " (" + displayName + "). Touching the cap selects lane K" + juce::String(i + 1) + " and auditions the sound when stopped.";
        h.shiftUse = "Same lane parameter control while holding SHIFT. LED collar updates immediately to mirror the lane value.";
        h.tip = "Turn slowly for fine tweaks. Click WAV on a lane card in Sequencer to load your own sample onto K" + juce::String(i + 1) + ".";
        hotspots_.push_back(std::move(h));
    }

    // 2. Middle row: B1-B8 (left), Speed Dial + Push (center), B9-B16 (right)
    const float midY = cy + 162.0f;
    const float padW = std::min(52.0f, (cw * 0.36f - 28.0f) / 4.0f);
    const float padH = 32.0f;
    const float padGap = 7.0f;
    const float leftStartX = cx + 32.0f;

    auto makeBtnHotspot = [&](int i, juce::Rectangle<float> r)
    {
        Hotspot h;
        h.kind = HotspotKind::Button;
        h.index = i;
        h.bounds = r;
        h.title = "Button B" + juce::String(i + 1) + " (Step " + juce::String(i + 1) + ")";
        h.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  ·  Press: CC " + juce::String(protocol::kButtonInBase + i)
                   + "  ·  LED Out: CC " + juce::String(protocol::kButtonOutBase + i);
        h.normalUse = "Toggles step " + juce::String(i + 1) + " on the active page (1-16, 17-32, 33-48, or 49-64) for the currently selected sample lane. Blinks with the playhead running light.";
        if (i < 4)
            h.shiftUse = "SHIFT + B" + juce::String(i + 1) + ": Jump straight to Page " + juce::String(i + 1)
                       + " (steps " + juce::String(i * 16 + 1) + "-" + juce::String((i + 1) * 16) + ").";
        else if (i == 7)
            h.shiftUse = "SHIFT + B8: Toggle Follow Playhead (auto-flip pages as the sequence plays across 32/64 steps).";
        else if (i == 13)
            h.shiftUse = "SHIFT + B14: Set selected lane length to 16 steps (1 bar).";
        else if (i == 14)
            h.shiftUse = "SHIFT + B15: Set selected lane length to 32 steps (2 bars, auto-tiles bar 1 if empty).";
        else if (i == 15)
            h.shiftUse = "SHIFT + B16: Set selected lane length to 64 steps (4 bars, auto-tiles if empty).";
        else
            h.shiftUse = "Hold CC 81 (Speed Dial Push) to switch to SHIFT overlay mode. Unassigned SHIFT buttons do nothing.";
        h.tip = "Use the Velocity lane directly below the pads in Sequencer to shape accents per step (12-127).";
        hotspots_.push_back(std::move(h));
    };

    // B1-B8 arranged 4x2 on the left of the Speed Dial (mirroring Nocturn layout)
    for (int i = 0; i < 8; ++i)
    {
        const int col = i % 4;
        const int row = i / 4;
        const float bx = leftStartX + col * (padW + padGap);
        const float by = midY - 22.0f + row * (padH + 8.0f);
        makeBtnHotspot(i, { bx, by, padW, padH });
    }

    // Center: Large Speed Dial + Push button underneath
    const float sdCx = cx + cw * 0.5f;
    const float sdCy = midY + 4.0f;
    {
        Hotspot sd;
        sd.kind = HotspotKind::SpeedDial;
        sd.index = 0;
        sd.bounds = { sdCx - 42.0f, sdCy - 42.0f, 84.0f, 84.0f };
        sd.title = "Speed Dial (Large Center Encoder)";
        sd.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  ·  Turn: CC " + juce::String(protocol::kSpeedDialIn)
                    + "  ·  LED Ring: CC " + juce::String(protocol::kSpeedDialOut);
        sd.normalUse = "Selects which parameter K1-K8 control across all 8 lanes: VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, or DLY. Pulses on every quarter-note beat when beat ring pulse is enabled.";
        sd.shiftUse = "Hold CC 81 + Turn Speed Dial: changes the selected lane length between 16, 32, and 64 steps.";
        sd.tip = "Hover any attribute button in Sequencer to see its exact range and sound-shaping effect.";
        hotspots_.push_back(std::move(sd));

        Hotspot sdb;
        sdb.kind = HotspotKind::SpeedDialBtn;
        sdb.index = 0;
        sdb.bounds = { sdCx - 54.0f, sdCy + 46.0f, 108.0f, 24.0f };
        sdb.title = "Speed Dial Push Button (CC 81)";
        sdb.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  ·  Push: CC " + juce::String(protocol::kSpeedDialButtonIn)
                     + "  ·  Tap (<260 ms) vs Hold";
        sdb.normalUse = "Quick Tap (<260 ms): Play / Stop in Standalone mode. When running as a VST3/AU plugin inside a DAW, transport is always controlled by your host DAW.";
        sdb.shiftUse = "Press & Hold: Activates SHIFT overlay on B1-B16 (Pages 1-4, Follow Playhead, 16/32/64 lane length) and Speed Dial (lane length).";
        sdb.tip = "You can also toggle SHIFT on screen using the SHIFT button under the Speed Dial in the Sequencer tab.";
        hotspots_.push_back(std::move(sdb));
    }

    // B9-B16 arranged 4x2 on the right of the Speed Dial
    const float rightBlockW = 4 * padW + 3 * padGap;
    const float rightStartX = cx + cw - 32.0f - rightBlockW;
    for (int i = 0; i < 8; ++i)
    {
        const int col = i % 4;
        const int row = i / 4;
        const float bx = rightStartX + col * (padW + padGap);
        const float by = midY - 22.0f + row * (padH + 8.0f);
        makeBtnHotspot(8 + i, { bx, by, padW, padH });
    }

    // 3. Bottom center: Crossfader slider
    const float xfW = std::min(260.0f, cw * 0.34f);
    const float xfX = cx + (cw - xfW) * 0.5f;
    const float xfY = cy + 244.0f;
    {
        Hotspot xf;
        xf.kind = HotspotKind::Crossfader;
        xf.index = 0;
        xf.bounds = { xfX - 8.0f, xfY - 12.0f, xfW + 16.0f, 38.0f };
        xf.title = "Crossfader (8-bit High-Resolution Slider)";
        xf.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  ·  8-bit Seq: CC [" + juce::String(protocol::kXfaderCoarseIn)
                    + ", " + juce::String(protocol::kXfaderFineIn) + "] (0-255)  ·  Touch: CC " + juce::String(protocol::kXfaderTouchIn);
        xf.normalUse = "Smoothly sweeps the selected performance target at the bottom of Sequencer: Groove Swing (0-65%), Master Volume (0-120%), or FX Return (Reverb + Delay mix).";
        xf.shiftUse = "Same smooth performance control while holding SHIFT.";
        xf.tip = "Switch the target between Swing, Master Volume, and FX Return using the 3 buttons next to the Crossfader bar.";
        hotspots_.push_back(std::move(xf));
    }
}

int HelpComponent::hitTestHotspot(juce::Point<float> pt) const
{
    for (int i = 0; i < static_cast<int>(hotspots_.size()); ++i)
    {
        if (hotspots_[static_cast<size_t>(i)].bounds.contains(pt))
            return i;
    }
    return -1;
}

void HelpComponent::mouseMove(const juce::MouseEvent& e)
{
    const int hit = hitTestHotspot(e.position);
    if (hit != hoveredIdx_)
    {
        hoveredIdx_ = hit;
        repaint();
    }
}

void HelpComponent::mouseDown(const juce::MouseEvent& e)
{
    const int hit = hitTestHotspot(e.position);
    if (hit >= 0)
    {
        pinnedIdx_ = hit;
        repaint();
    }
}

void HelpComponent::mouseExit(const juce::MouseEvent&)
{
    if (hoveredIdx_ != -1)
    {
        hoveredIdx_ = -1;
        repaint();
    }
}

void HelpComponent::paint(juce::Graphics& g)
{
    if (hotspots_.empty()) rebuildHotspots();
    const float w = static_cast<float>(getWidth());

    // 1. Critical DAW MIDI Setup Warning Card
    theme::drawCard(g, warnCard_, theme::kAmber500.withAlpha(0.11f), theme::kAmber400.withAlpha(0.75f), 12.0f);
    // Warning triangle icon
    juce::Path tri;
    tri.addTriangle(28.0f, 22.0f, 16.0f, 44.0f, 40.0f, 44.0f);
    g.setColour(theme::kAmber400);
    g.strokePath(tri, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setFont(theme::uiFont(12.0f, true));
    g.drawText("!", 16, 26, 24, 18, juce::Justification::centred, false);

    g.setColour(theme::kAmber200);
    g.setFont(theme::uiFont(13.5f, true));
    g.drawText("IMPORTANT: Disable Novation Nocturn in Your DAW's MIDI Settings",
               52, 12, static_cast<int>(w - 72), 20, juce::Justification::centredLeft, true);

    g.setColour(theme::kZinc200);
    g.setFont(theme::uiFont(11.5f));
    g.drawFittedText(
        "In Ableton Live, Logic Pro, Bitwig Studio, Maschine, Studio One, Cubase, FL Studio, or Reaper, make sure the Novation Nocturn / autocrap MIDI Input and Output ports are DISABLED in your DAW preferences. "
        "This plugin connects directly to the Nocturn hardware port for bidirectional LED feedback and knob sync — leaving it enabled in your DAW locks the MIDI port and causes a controller error.",
        52, 34, static_cast<int>(w - 72), 48, juce::Justification::topLeft, 3);

    // 2. Interactive Hardware Outline Diagram Card
    theme::drawCard(g, diagramCard_, theme::kZinc900, theme::kZinc800, 14.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(14.5f, true));
    g.drawText("Novation Nocturn Hardware Guide", 18, static_cast<int>(diagramCard_.getY()) + 14, 340, 22, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.5f));
    g.drawText("Hover or click any knob, button, dial, or slider on the Nocturn outline below to inspect its MIDI mapping and usage.",
               18, static_cast<int>(diagramCard_.getY()) + 36, static_cast<int>(w - 36), 18, juce::Justification::centredLeft, true);

    // Hardware chassis outline
    theme::drawGlowRect(g, chassisRect_, theme::kAmber400, 18.0f, 3.0f, 0.06f);
    theme::drawCard(g, chassisRect_, juce::Colour(0xFF101014), theme::kZinc600, 18.0f);
    // Inner recessed bezel
    theme::drawCard(g, chassisRect_.reduced(10.0f), juce::Colour(0xFF0A0A0D), theme::kZinc800, 13.0f);

    // Subtle branding badge on chassis top edge
    g.setColour(theme::kAmber400);
    g.fillEllipse(chassisRect_.getX() + 24.0f, chassisRect_.getY() + 18.0f, 7.0f, 7.0f);
    g.setColour(theme::kZinc400);
    g.setFont(theme::monoFont(10.0f, true));
    g.drawText("NOVATION NOCTURN  ·  VID 0x1235 : PID 0x000A  ·  CH "
               + juce::String(proc_.getSequencer().getChaseSettings().midiOutChannel),
               static_cast<int>(chassisRect_.getX() + 38),
               static_cast<int>(chassisRect_.getY() + 13),
               440, 16, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc600);
    g.drawText("USB", static_cast<int>(chassisRect_.getRight() - 60),
               static_cast<int>(chassisRect_.getY() + 13), 38, 16, juce::Justification::centredRight, false);

    const int activeIdx = (hoveredIdx_ >= 0) ? hoveredIdx_ : pinnedIdx_;

    // Draw every control outline
    for (int i = 0; i < static_cast<int>(hotspots_.size()); ++i)
    {
        const auto& h = hotspots_[static_cast<size_t>(i)];
        const bool isActive = (i == activeIdx);
        const bool isHover = (i == hoveredIdx_);

        if (h.kind == HotspotKind::Knob)
        {
            const float cx = h.bounds.getCentreX();
            const float cy = h.bounds.getY() + 34.0f;
            const float ringR = 29.0f;

            if (isActive)
                theme::drawGlowCircle(g, { cx, cy }, 34.0f, theme::kAmber400, isHover ? 0.35f : 0.22f);

            // 11-LED collar dots
            for (int l = 0; l < 11; ++l)
            {
                const float frac = static_cast<float>(l) / 10.0f;
                const float ang = juce::degreesToRadians(-135.0f + frac * 270.0f - 90.0f);
                const float lx = cx + std::cos(ang) * ringR;
                const float ly = cy + std::sin(ang) * ringR;
                g.setColour(isActive ? theme::kAmber400 : (l <= 6 ? theme::kCyan400.withAlpha(0.75f) : theme::kZinc700));
                g.fillEllipse(lx - 2.3f, ly - 2.3f, 4.6f, 4.6f);
            }

            // Knob body outline
            g.setColour(isActive ? theme::kZinc800 : theme::kZinc900);
            g.fillEllipse(cx - 21.0f, cy - 21.0f, 42.0f, 42.0f);
            g.setColour(isActive ? theme::kAmber300 : theme::kZinc500);
            g.drawEllipse(cx - 21.0f, cy - 21.0f, 42.0f, 42.0f, isActive ? 1.8f : 1.2f);
            // Touch marker dot
            g.setColour(isActive ? theme::kAmber300 : theme::kZinc400);
            g.fillRoundedRectangle(cx - 1.5f, cy - 17.0f, 3.0f, 10.0f, 1.5f);

            // Label underneath
            g.setFont(theme::monoFont(10.0f, true));
            g.setColour(isActive ? theme::kAmber200 : theme::kZinc200);
            g.drawText("K" + juce::String(h.index + 1), static_cast<int>(cx - 28), static_cast<int>(cy + 27), 56, 13, juce::Justification::centred, false);
            g.setFont(theme::monoFont(8.5f));
            g.setColour(theme::kZinc500);
            g.drawText("CC " + juce::String(64 + h.index), static_cast<int>(cx - 28), static_cast<int>(cy + 39), 56, 12, juce::Justification::centred, false);
        }
        else if (h.kind == HotspotKind::Button)
        {
            const bool isShiftKey = (h.index < 4 || h.index == 7 || h.index >= 13);
            if (isActive)
                theme::drawGlowRect(g, h.bounds, theme::kAmber400, 6.0f, 4.0f, isHover ? 0.35f : 0.22f);
            g.setColour(isActive ? theme::kAmber500.withAlpha(0.24f) : (isShiftKey ? theme::kZinc900 : theme::kZinc950));
            g.fillRoundedRectangle(h.bounds, 6.0f);
            g.setColour(isActive ? theme::kAmber300 : (isShiftKey ? theme::kZinc600 : theme::kZinc700));
            g.drawRoundedRectangle(h.bounds, 6.0f, isActive ? 1.8f : 1.1f);

            g.setFont(theme::monoFont(9.5f, true));
            g.setColour(isActive ? theme::kAmber200 : theme::kZinc200);
            g.drawText("B" + juce::String(h.index + 1), h.bounds.toNearestInt().withTrimmedBottom(12), juce::Justification::centred, false);
            g.setFont(theme::monoFont(7.5f));
            g.setColour(theme::kZinc500);
            g.drawText(juce::String(112 + h.index), h.bounds.toNearestInt().withTrimmedTop(15), juce::Justification::centred, false);
        }
        else if (h.kind == HotspotKind::SpeedDial)
        {
            const float cx = h.bounds.getCentreX();
            const float cy = h.bounds.getCentreY();
            if (isActive)
                theme::drawGlowCircle(g, { cx, cy }, 44.0f, theme::kCyan400, isHover ? 0.35f : 0.22f);

            for (int l = 0; l < 11; ++l)
            {
                const float frac = static_cast<float>(l) / 10.0f;
                const float ang = juce::degreesToRadians(-135.0f + frac * 270.0f - 90.0f);
                const float lx = cx + std::cos(ang) * 38.0f;
                const float ly = cy + std::sin(ang) * 38.0f;
                g.setColour(isActive ? theme::kCyan400 : (l % 2 == 0 ? theme::kAmber400.withAlpha(0.75f) : theme::kZinc700));
                g.fillEllipse(lx - 2.6f, ly - 2.6f, 5.2f, 5.2f);
            }
            g.setColour(isActive ? theme::kZinc800 : theme::kZinc900);
            g.fillEllipse(cx - 28.0f, cy - 28.0f, 56.0f, 56.0f);
            g.setColour(isActive ? theme::kCyan300 : theme::kZinc500);
            g.drawEllipse(cx - 28.0f, cy - 28.0f, 56.0f, 56.0f, isActive ? 2.0f : 1.3f);
            g.setFont(theme::monoFont(8.5f, true));
            g.setColour(isActive ? theme::kCyan200 : theme::kZinc300);
            g.drawText("SPEED\nDIAL", static_cast<int>(cx - 24), static_cast<int>(cy - 12), 48, 24, juce::Justification::centred, false);
        }
        else if (h.kind == HotspotKind::SpeedDialBtn)
        {
            theme::drawCard(g, h.bounds,
                            isActive ? theme::kCyan400.withAlpha(0.22f) : theme::kZinc900,
                            isActive ? theme::kCyan300 : theme::kZinc600, 6.0f);
            g.setFont(theme::monoFont(8.5f, true));
            g.setColour(isActive ? theme::kCyan200 : theme::kZinc300);
            g.drawText("PUSH · CC 81", h.bounds.toNearestInt(), juce::Justification::centred, false);
        }
        else if (h.kind == HotspotKind::Crossfader)
        {
            const auto track = h.bounds.reduced(10.0f, 15.0f);
            if (isActive)
                theme::drawGlowRect(g, h.bounds, theme::kAmber400, 8.0f, 3.0f, isHover ? 0.25f : 0.14f);
            g.setColour(theme::kZinc950);
            g.fillRoundedRectangle(track, 4.0f);
            g.setColour(isActive ? theme::kAmber400 : theme::kZinc700);
            g.drawRoundedRectangle(track, 4.0f, 1.2f);
            // Fader cap
            const juce::Rectangle<float> cap(track.getCentreX() - 16.0f, track.getY() - 9.0f, 32.0f, 26.0f);
            theme::drawCard(g, cap, isActive ? theme::kAmber500.withAlpha(0.3f) : theme::kZinc800,
                            isActive ? theme::kAmber300 : theme::kZinc400, 4.0f);
            g.setColour(isActive ? theme::kAmber200 : theme::kZinc200);
            g.drawVerticalLine(static_cast<int>(cap.getCentreX()), cap.getY() + 4.0f, cap.getBottom() - 4.0f);

            g.setFont(theme::monoFont(8.5f, true));
            g.setColour(isActive ? theme::kAmber200 : theme::kZinc400);
            g.drawText("CROSSFADER  ·  SEQ [72, 73]  ·  TOUCH CC 83",
                       static_cast<int>(h.bounds.getX() - 40), static_cast<int>(h.bounds.getBottom() - 2),
                       static_cast<int>(h.bounds.getWidth() + 80), 14, juce::Justification::centred, false);
        }
    }

    // 3. Inspector Detail Card for hovered / pinned control
    theme::drawCard(g, inspectorCard_, theme::kZinc900, theme::kAmber400.withAlpha(0.42f), 12.0f);
    if (activeIdx >= 0 && activeIdx < static_cast<int>(hotspots_.size()))
    {
        const auto& h = hotspots_[static_cast<size_t>(activeIdx)];
        g.setColour(theme::kAmber300);
        g.setFont(theme::uiFont(14.0f, true));
        g.drawText(h.title, 18, static_cast<int>(inspectorCard_.getY() + 12), static_cast<int>(w - 300), 20, juce::Justification::centredLeft, true);

        g.setColour(theme::kCyan300);
        g.setFont(theme::monoFont(10.5f));
        g.drawText(h.midiInfo, 18, static_cast<int>(inspectorCard_.getY() + 33), static_cast<int>(w - 36), 16, juce::Justification::centredLeft, true);

        g.setColour(theme::kZinc200);
        g.setFont(theme::uiFont(11.5f));
        g.drawFittedText("Normal: " + h.normalUse, 18, static_cast<int>(inspectorCard_.getY() + 56), static_cast<int>(w - 36), 28, juce::Justification::topLeft, 2);
        g.setColour(theme::kZinc300);
        g.drawFittedText("SHIFT: " + h.shiftUse, 18, static_cast<int>(inspectorCard_.getY() + 86), static_cast<int>(w - 36), 22, juce::Justification::topLeft, 2);
        g.setColour(theme::kZinc500);
        g.drawText("Tip: " + h.tip, 18, static_cast<int>(inspectorCard_.getY() + 109), static_cast<int>(w - 36), 16, juce::Justification::centredLeft, true);
    }

    // 4. Three Quick-Reference Cards below inspector
    const float refY = inspectorCard_.getBottom() + 18.0f;
    const float refGap = 14.0f;
    const float refW = (w - refGap * 2.0f) / 3.0f;
    const float refH = 290.0f;

    // Card A: Speed Dial 9 Attributes
    const juce::Rectangle<float> c1(0.0f, refY, refW, refH);
    theme::drawCard(g, c1, theme::kZinc900, theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.0f, true));
    g.drawText("Speed Dial Attributes (K1-K8)", 16, static_cast<int>(refY + 14), static_cast<int>(refW - 32), 20, juce::Justification::centredLeft, false);
    const auto& attrs = getKnobAttributes();
    for (int i = 0; i < 9; ++i)
    {
        const int ry = static_cast<int>(refY + 46 + i * 25);
        g.setColour(theme::kAmber300);
        g.setFont(theme::monoFont(10.5f, true));
        g.drawText(attrs[static_cast<size_t>(i)].shortLabel, 16, ry, 42, 18, juce::Justification::centredLeft, false);
        g.setColour(theme::kZinc300);
        g.setFont(theme::uiFont(11.0f));
        g.drawText(attrs[static_cast<size_t>(i)].description, 60, ry, static_cast<int>(refW - 76), 18, juce::Justification::centredLeft, true);
    }

    // Card B: SHIFT Overlay Map
    const juce::Rectangle<float> c2(refW + refGap, refY, refW, refH);
    theme::drawCard(g, c2, theme::kZinc900, theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.0f, true));
    g.drawText("SHIFT Overlay (Hold CC 81)", static_cast<int>(c2.getX() + 16), static_cast<int>(refY + 14), static_cast<int>(refW - 32), 20, juce::Justification::centredLeft, false);

    struct ShiftRow { const char* key; const char* desc; };
    const ShiftRow shiftRows[] = {
        { "B1 - B4",     "Jump directly to Pages 1-4 (steps 1-64)" },
        { "B8",          "Toggle Follow Playhead auto page flip" },
        { "B14",         "Set selected lane length to 16 steps" },
        { "B15",         "Set selected lane length to 32 steps" },
        { "B16",         "Set selected lane length to 64 steps" },
        { "Speed Dial",  "Sweep lane length (16 / 32 / 64 steps)" },
        { "Tap CC 81",   "Play/Stop in Standalone (DAW owns in host)" },
        { "Touch K1-K8", "Select & audition sample lane" }
    };
    for (int i = 0; i < 8; ++i)
    {
        const int ry = static_cast<int>(refY + 46 + i * 28);
        g.setColour(theme::kCyan300);
        g.setFont(theme::monoFont(10.0f, true));
        g.drawText(shiftRows[i].key, static_cast<int>(c2.getX() + 16), ry, 86, 20, juce::Justification::centredLeft, false);
        g.setColour(theme::kZinc300);
        g.setFont(theme::uiFont(11.0f));
        g.drawText(shiftRows[i].desc, static_cast<int>(c2.getX() + 104), ry, static_cast<int>(refW - 120), 20, juce::Justification::centredLeft, true);
    }

    // Card C: DAW Setup Checklist
    const juce::Rectangle<float> c3((refW + refGap) * 2.0f, refY, refW, refH);
    theme::drawCard(g, c3, theme::kZinc900, theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.0f, true));
    g.drawText("DAW & Hardware Setup", static_cast<int>(c3.getX() + 16), static_cast<int>(refY + 14), static_cast<int>(refW - 32), 20, juce::Justification::centredLeft, false);

    const char* tips[] = {
        "1. Run autocrap daemon (or LaunchDaemon tab) so the Nocturn exposes its MIDI port.",
        "2. DISABLE Novation Nocturn / autocrap in your DAW's MIDI Input & Output preferences to prevent port conflicts.",
        "3. Load this plugin as a VST3/AU instrument on a stereo track and click Connect MIDI if not auto-connected.",
        "4. Tempo & Play/Stop ALWAYS sync to your DAW host automatically — changing BPM in your host updates the plugin instantly.",
        "5. Hover any knob, pad, button, or slider in the plugin UI to see its live tooltip description.",
        "6. Save grooves with a Pattern Name and Project/Track Title — stored right inside your DAW project state."
    };
    int ty = static_cast<int>(refY + 44);
    g.setFont(theme::uiFont(11.0f));
    for (int i = 0; i < 6; ++i)
    {
        g.setColour(i == 1 ? theme::kAmber200 : theme::kZinc300);
        g.drawFittedText(tips[i], static_cast<int>(c3.getX() + 16), ty, static_cast<int>(refW - 32), 36, juce::Justification::topLeft, 3);
        ty += 39;
    }
}

} // namespace nocturn
