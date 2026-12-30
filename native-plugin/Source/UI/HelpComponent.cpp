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
        h.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  |  Turn: CC " + juce::String(protocol::kKnobInBase + i)
                   + "  |  LED Ring: CC " + juce::String(protocol::kKnobOutBase + i)
                   + "  |  Touch: CC " + juce::String(protocol::kKnobTouchBase + i);
        h.normalUse = "Adjusts the active Speed Dial parameter for lane K" + juce::String(i + 1) + " (" + displayName
                    + "). Bank 1: VOL/PCH/ATK/DEC/SUS/REL/FLT/REV/DLY. Bank 2: PAN/RES/DRV/STR. PCH & PAN use Center-Zero LED rings.";
        h.shiftUse = "Hold SHIFT (CC 81) while turning K" + juce::String(i + 1)
                   + " for 0.1x fine-adjustment precision (micro-pitch, subtle filter & pan sweeps).";
        h.tip = "Hold any step button B1-B16 and turn K" + juce::String(i + 1) + " or Speed Dial to edit that step's velocity (12-127).";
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
        h.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  |  Press: CC " + juce::String(protocol::kButtonInBase + i)
                   + "  |  LED Out: CC " + juce::String(protocol::kButtonOutBase + i);
        h.normalUse = "Toggles step " + juce::String(i + 1) + " on the active page (1-64) for the selected lane. Hold B"
                    + juce::String(i + 1) + " and turn the Speed Dial (or K1-K8) to set exact step velocity (12-127).";
        if (i < 4)
            h.shiftUse = "SHIFT + B" + juce::String(i + 1) + ": Jump straight to Page " + juce::String(i + 1)
                       + " (steps " + juce::String(i * 16 + 1) + "-" + juce::String((i + 1) * 16) + ").";
        else if (i == protocol::kBankToggleBtn)
            h.shiftUse = "SHIFT + B5: Toggle Speed Dial Bank 1 (VOL..DLY) <-> Bank 2 (PAN, RES, DRV, STR).";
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
        h.tip = "While holding a step pad, the Speed Dial 11-LED ring mirrors that step's velocity and snaps back on release.";
        hotspots_.push_back(std::move(h));
    };

    // B1-B8 arranged 4x2 on the left of the Speed Dial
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
        sd.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  |  Turn: CC " + juce::String(protocol::kSpeedDialIn)
                    + "  |  LED Ring: CC " + juce::String(protocol::kSpeedDialOut);
        sd.normalUse = "Selects which parameter K1-K8 control across all 8 lanes using Single-Dot LED ring mode. Bank 1: VOL..DLY (9 attrs). Bank 2: PAN, RES, DRV, STR (4 attrs).";
        sd.shiftUse = "Hold CC 81 + Turn Speed Dial: sets lane length (16/32/64). Hold any step B1-B16 + Turn Speed Dial: edits that step's velocity (12-127).";
        sd.tip = "Double-tap CC 81 (<350 ms) or press SHIFT + B5 to toggle between Bank 1 and Bank 2.";
        hotspots_.push_back(std::move(sd));

        Hotspot sdb;
        sdb.kind = HotspotKind::SpeedDialBtn;
        sdb.index = 0;
        sdb.bounds = { sdCx - 54.0f, sdCy + 46.0f, 108.0f, 24.0f };
        sdb.title = "Speed Dial Push Button (CC 81)";
        sdb.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  |  Push: CC " + juce::String(protocol::kSpeedDialButtonIn)
                     + "  |  Tap / Double-Tap (<350 ms) / Hold";
        sdb.normalUse = "Quick Tap: Play / Stop in Standalone mode (DAW owns transport in VST3/AU). Double-Tap (<350 ms): Toggle Bank 1 <-> Bank 2 attributes.";
        sdb.shiftUse = "Press & Hold: Activates SHIFT overlay on B1-B16 (Pages, B5 Bank, B8 Follow, 16/32/64 length), Speed Dial (length), and K1-K8 (0.1x fine-tune).";
        sdb.tip = "You can also toggle SHIFT and Bank 1 / Bank 2 directly in the Sequencer UI.";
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
        xf.midiInfo = "Ch " + juce::String(ch) + " (" + chHex + ")  |  8-bit Seq: CC [" + juce::String(protocol::kXfaderCoarseIn)
                    + ", " + juce::String(protocol::kXfaderFineIn) + "] (0-255)  |  Touch: CC " + juce::String(protocol::kXfaderTouchIn);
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

    // 1. Zero-Daemon IOKit USB & DAW MIDI Setup Notice Card
    theme::drawCard(g, warnCard_, theme::kAmber500.withAlpha(0.11f), theme::kAmber400.withAlpha(0.75f), 12.0f);
    juce::Path tri;
    tri.addTriangle(28.0f, 22.0f, 16.0f, 44.0f, 40.0f, 44.0f);
    g.setColour(theme::kAmber400);
    g.strokePath(tri, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setFont(theme::uiFont(12.0f, true));
    g.drawText("!", 16, 26, 24, 18, juce::Justification::centred, false);

    g.setColour(theme::kAmber200);
    g.setFont(theme::uiFont(13.5f, true));
    g.drawText("Built-In Zero-Daemon USB (macOS IOKit) & DAW MIDI Setup",
               52, 12, static_cast<int>(w - 72), 20, juce::Justification::centredLeft, true);

    g.setColour(theme::kZinc200);
    g.setFont(theme::uiFont(11.5f));
    g.drawFittedText(
        "On macOS, NOCTURN.sequencer includes a native IOKit direct USB driver (VID 0x1235 / PID 0x000A) with full MinMax / CenterZero / SingleDot LED ring modes - zero external daemon required. "
        "If using the optional autocrap MIDI bridge instead, keep Novation Nocturn / autocrap MIDI Input and Output DISABLED in your DAW preferences so the port is never locked.",
        52, 34, static_cast<int>(w - 72), 48, juce::Justification::topLeft, 3);

    // 2. Interactive Hardware Outline Diagram Card
    theme::drawCard(g, diagramCard_, theme::kZinc900, theme::kZinc800, 14.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(14.5f, true));
    g.drawText("Novation Nocturn Hardware Guide", 18, static_cast<int>(diagramCard_.getY()) + 14, 340, 22, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.5f));
    g.drawText("Hover or click any knob, button, dial, or slider on the Nocturn outline below to inspect its MIDI mapping, Bank 2 controls, and fine-tune gestures.",
               18, static_cast<int>(diagramCard_.getY()) + 36, static_cast<int>(w - 36), 18, juce::Justification::centredLeft, true);

    // Hardware chassis outline
    theme::drawGlowRect(g, chassisRect_, theme::kAmber400, 18.0f, 3.0f, 0.06f);
    theme::drawCard(g, chassisRect_, juce::Colour(0xFF101014), theme::kZinc600, 18.0f);
    theme::drawCard(g, chassisRect_.reduced(10.0f), juce::Colour(0xFF0A0A0D), theme::kZinc800, 13.0f);

    // Subtle branding badge on chassis top edge
    g.setColour(theme::kAmber400);
    g.fillEllipse(chassisRect_.getX() + 24.0f, chassisRect_.getY() + 18.0f, 7.0f, 7.0f);
    g.setColour(theme::kZinc400);
    g.setFont(theme::monoFont(10.0f, true));
    g.drawText("NOVATION NOCTURN  |  VID 0x1235 : PID 0x000A  |  CH "
               + juce::String(proc_.getSequencer().getChaseSettings().midiOutChannel),
               static_cast<int>(chassisRect_.getX() + 38),
               static_cast<int>(chassisRect_.getY() + 13),
               440, 16, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc600);
    g.drawText(proc_.getDriverBridge().isUsingIoKit() ? "IOKIT USB" : "USB",
               static_cast<int>(chassisRect_.getRight() - 88),
               static_cast<int>(chassisRect_.getY() + 13), 66, 16, juce::Justification::centredRight, false);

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

            for (int l = 0; l < 11; ++l)
            {
                const float frac = static_cast<float>(l) / 10.0f;
                const float ang = juce::degreesToRadians(-135.0f + frac * 270.0f - 90.0f);
                const float lx = cx + std::cos(ang) * ringR;
                const float ly = cy + std::sin(ang) * ringR;
                g.setColour(isActive ? theme::kAmber400 : (l <= 6 ? theme::kCyan400.withAlpha(0.75f) : theme::kZinc700));
                g.fillEllipse(lx - 2.3f, ly - 2.3f, 4.6f, 4.6f);
            }

            g.setColour(isActive ? theme::kZinc800 : theme::kZinc900);
            g.fillEllipse(cx - 21.0f, cy - 21.0f, 42.0f, 42.0f);
            g.setColour(isActive ? theme::kAmber300 : theme::kZinc500);
            g.drawEllipse(cx - 21.0f, cy - 21.0f, 42.0f, 42.0f, isActive ? 1.8f : 1.2f);
            g.setColour(isActive ? theme::kAmber300 : theme::kZinc400);
            g.fillRoundedRectangle(cx - 1.5f, cy - 17.0f, 3.0f, 10.0f, 1.5f);

            g.setFont(theme::monoFont(10.0f, true));
            g.setColour(isActive ? theme::kAmber200 : theme::kZinc200);
            g.drawText("K" + juce::String(h.index + 1), static_cast<int>(cx - 28), static_cast<int>(cy + 27), 56, 13, juce::Justification::centred, false);
            g.setFont(theme::monoFont(8.5f));
            g.setColour(theme::kZinc500);
            g.drawText("CC " + juce::String(64 + h.index), static_cast<int>(cx - 28), static_cast<int>(cy + 39), 56, 12, juce::Justification::centred, false);
        }
        else if (h.kind == HotspotKind::Button)
        {
            const bool isShiftKey = (h.index < 4 || h.index == protocol::kBankToggleBtn || h.index == 7 || h.index >= 13);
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
            g.drawText("PUSH | CC 81", h.bounds.toNearestInt(), juce::Justification::centred, false);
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
            const juce::Rectangle<float> cap(track.getCentreX() - 16.0f, track.getY() - 9.0f, 32.0f, 26.0f);
            theme::drawCard(g, cap, isActive ? theme::kAmber500.withAlpha(0.3f) : theme::kZinc800,
                            isActive ? theme::kAmber300 : theme::kZinc400, 4.0f);
            g.setColour(isActive ? theme::kAmber200 : theme::kZinc200);
            g.drawVerticalLine(static_cast<int>(cap.getCentreX()), cap.getY() + 4.0f, cap.getBottom() - 4.0f);

            g.setFont(theme::monoFont(8.5f, true));
            g.setColour(isActive ? theme::kAmber200 : theme::kZinc400);
            g.drawText("CROSSFADER  |  SEQ [72, 73]  |  TOUCH CC 83",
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
    const float refH = 330.0f;

    // Card A: Bank 1 + Bank 2 Speed Dial Attributes (13 total)
    const juce::Rectangle<float> c1(0.0f, refY, refW, refH);
    theme::drawCard(g, c1, theme::kZinc900, theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.0f, true));
    g.drawText("Bank 1 & Bank 2 Attributes (13)", 16, static_cast<int>(refY + 14), static_cast<int>(refW - 32), 20, juce::Justification::centredLeft, false);
    const auto& attrs = getKnobAttributes();
    for (int i = 0; i < kNumKnobAttributes; ++i)
    {
        const int ry = static_cast<int>(refY + 42 + i * 21);
        const auto& a = attrs[static_cast<size_t>(i)];
        g.setColour(a.bank == KnobBank::Bank2 ? theme::kCyan300 : theme::kAmber300);
        g.setFont(theme::monoFont(9.5f, true));
        g.drawText(juce::String(a.shortLabel) + (a.bank == KnobBank::Bank2 ? "*" : ""), 16, ry, 42, 16, juce::Justification::centredLeft, false);
        g.setColour(theme::kZinc300);
        g.setFont(theme::uiFont(10.0f));
        g.drawText(a.description, 58, ry, static_cast<int>(refW - 72), 16, juce::Justification::centredLeft, true);
    }

    // Card B: SHIFT, Bank 2, Velocity & Fine-Tune Map
    const juce::Rectangle<float> c2(refW + refGap, refY, refW, refH);
    theme::drawCard(g, c2, theme::kZinc900, theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.0f, true));
    g.drawText("SHIFT, Bank 2 & Fine-Tune", static_cast<int>(c2.getX() + 16), static_cast<int>(refY + 14), static_cast<int>(refW - 32), 20, juce::Justification::centredLeft, false);

    struct ShiftRow { const char* key; const char* desc; };
    const ShiftRow shiftRows[] = {
        { "B1 - B4",       "Jump directly to Pages 1-4 (steps 1-64)" },
        { "SHIFT + B5",    "Toggle Bank 1 (VOL..DLY) <-> Bank 2 (PAN..STR)" },
        { "2x CC 81",      "Double-tap Speed Dial Push (<350 ms) for Bank" },
        { "B8",            "Toggle Follow Playhead auto page flip" },
        { "B14 / 15 / 16", "Set selected lane length to 16 / 32 / 64" },
        { "Hold Step+Dial","Edit held step velocity (12-127) on LED ring" },
        { "SHIFT + K1-K8", "0.1x precision fine-tune (cents & sweeps)" },
        { "Speed Dial",    "Sweep lane length while SHIFT is held" },
        { "Tap CC 81",     "Play/Stop in Standalone (DAW owns in host)" },
        { "Touch K1-K8",   "Select & audition sample lane" }
    };
    for (int i = 0; i < 10; ++i)
    {
        const int ry = static_cast<int>(refY + 44 + i * 26);
        g.setColour(theme::kCyan300);
        g.setFont(theme::monoFont(9.5f, true));
        g.drawText(shiftRows[i].key, static_cast<int>(c2.getX() + 16), ry, 100, 18, juce::Justification::centredLeft, false);
        g.setColour(theme::kZinc300);
        g.setFont(theme::uiFont(10.5f));
        g.drawText(shiftRows[i].desc, static_cast<int>(c2.getX() + 118), ry, static_cast<int>(refW - 134), 18, juce::Justification::centredLeft, true);
    }

    // Card C: DAW, USB, Routing & Export Checklist
    const juce::Rectangle<float> c3((refW + refGap) * 2.0f, refY, refW, refH);
    theme::drawCard(g, c3, theme::kZinc900, theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.0f, true));
    g.drawText("USB, Routing & Export (v1.0.0)", static_cast<int>(c3.getX() + 16), static_cast<int>(refY + 14), static_cast<int>(refW - 32), 20, juce::Justification::centredLeft, false);

    const char* tips[] = {
        "1. Direct macOS IOKit USB connects automatically to VID 0x1235 / PID 0x000A with zero external daemon.",
        "2. Raw relative encoder mode is enabled by default to eliminate parameter jumps when switching attributes or banks.",
        "3. If using autocrap MIDI instead, DISABLE Novation Nocturn / autocrap in your DAW's MIDI Input/Output settings.",
        "4. Multi-Out buses expose Main Stereo plus K1-K8 Aux Stereo outs and an FX Return bus (route per lane: Main/Aux/Both).",
        "5. Drag DRAG MIDI straight into your DAW for a single-track SMF Format 0 clip with polymetric LCM length & swing.",
        "6. Drag DRAG WAV for 2-pass loop-optimized 16-bit stereo WAV stems (Master or K1-K8) with baked reverb/delay tails."
    };
    int ty = static_cast<int>(refY + 44);
    g.setFont(theme::uiFont(10.8f));
    for (int i = 0; i < 6; ++i)
    {
        g.setColour(i == 2 ? theme::kAmber200 : theme::kZinc300);
        g.drawFittedText(tips[i], static_cast<int>(c3.getX() + 16), ty, static_cast<int>(refW - 32), 42, juce::Justification::topLeft, 3);
        ty += 45;
    }
}

} // namespace nocturn
