#include "StepSequencerComponent.h"
#include "Theme.h"
#include <cmath>

namespace nocturn
{

// -----------------------------------------------------------------------------
// DragExportButton: click to save via FileChooser, drag (>5px) to drag into DAW
// -----------------------------------------------------------------------------
StepSequencerComponent::DragExportButton::DragExportButton(const juce::String& text, bool isPrimary)
    : text_(text), isPrimary_(isPrimary)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void StepSequencerComponent::DragExportButton::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    juce::Colour bg, border, fg;
    if (isPrimary_)
    {
        bg = hovered_ ? theme::kAmber400 : theme::kAmber500;
        border = theme::kAmber300;
        fg = theme::kZinc950;
    }
    else
    {
        bg = hovered_ ? theme::kCyan400.withAlpha(0.24f) : theme::kCyan400.withAlpha(0.14f);
        border = hovered_ ? theme::kCyan300 : theme::kCyan400.withAlpha(0.75f);
        fg = theme::kCyan200;
    }
    g.setColour(bg);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(border);
    g.drawRoundedRectangle(r, 6.0f, 1.0f);
    g.setColour(fg);
    g.setFont(theme::monoFont(10.0f, true));
    g.drawText(text_, getLocalBounds(), juce::Justification::centred, false);
}

void StepSequencerComponent::DragExportButton::mouseDown(const juce::MouseEvent&)
{
    dragStarted_ = false;
}

void StepSequencerComponent::DragExportButton::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragStarted_ && e.getDistanceFromDragStart() >= 5 && onPrepareDragFile != nullptr)
    {
        dragStarted_ = true;
        const juce::File tempFile = onPrepareDragFile();
        if (tempFile.existsAsFile())
        {
            if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this))
                container->performExternalDragDropOfFiles({ tempFile.getFullPathName() }, false, this);
        }
    }
}

void StepSequencerComponent::DragExportButton::mouseUp(const juce::MouseEvent&)
{
    if (!dragStarted_ && onClickSave != nullptr)
        onClickSave();
    dragStarted_ = false;
}

// -----------------------------------------------------------------------------
// StepSequencerComponent
// -----------------------------------------------------------------------------
StepSequencerComponent::StepSequencerComponent(NovationNocturnProcessor& proc)
    : proc_(proc)
{
    // Transport bar
    playBtn_.setTooltip("Play / Stop transport. In VST3/AU mode, transport is always synced to your DAW host.");
    playBtn_.onClick = [this]()
    {
        proc_.handleTogglePlayRequest();
        refresh();
    };
    addAndMakeVisible(playBtn_);

    bpmSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider_.setRange(60.0, 200.0, 1.0);
    bpmSlider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    bpmSlider_.setTooltip("Internal tempo (60-200 BPM). Used in Standalone mode; VST3/AU always follows your DAW tempo.");
    bpmSlider_.onValueChange = [this]()
    {
        proc_.getSequencer().setBpm(static_cast<int>(bpmSlider_.getValue()));
        repaint();
    };
    addAndMakeVisible(bpmSlider_);

    swingSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    swingSlider_.setRange(0.0, 65.0, 1.0);
    swingSlider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    swingSlider_.setTooltip("Groove swing (0-65%). Delays odd 16th notes while staying locked to the DAW bar grid.");
    swingSlider_.onValueChange = [this]()
    {
        proc_.getSequencer().setSwing(static_cast<int>(swingSlider_.getValue()));
        repaint();
    };
    addAndMakeVisible(swingSlider_);

    hostSyncToggle_.setVisible(false);
    hostSyncToggle_.setToggleState(true, juce::dontSendNotification);
    addChildComponent(hostSyncToggle_);

    const auto& presets = getPatternPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        presetCombo_.addItem("Preset: " + juce::String(presets[static_cast<size_t>(i)].name), i + 1);
    presetCombo_.setSelectedId(1, juce::dontSendNotification);
    presetCombo_.onChange = [this]()
    {
        const int idx = presetCombo_.getSelectedId() - 1;
        if (idx >= 0 && idx < static_cast<int>(getPatternPresets().size()))
        {
            proc_.handleSelectPatternPreset(getPatternPresets()[static_cast<size_t>(idx)].id);
            refresh();
        }
    };
    addAndMakeVisible(presetCombo_);

    midiCfgBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    midiCfgBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    midiCfgBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc200);
    midiCfgBtn_.onClick = [this]()
    {
        fileChooser_ = std::make_unique<juce::FileChooser>(
            "Export nocturn-sequencer-midi.json",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("nocturn-sequencer-midi.json"),
            "*.json");
        fileChooser_->launchAsync(juce::FileBrowserComponent::saveMode, [](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f != juce::File{})
                f.replaceWithText(NocturnMappingEngine::getPresetJson(PresetKey::NocturnMidi));
        });
    };
    addAndMakeVisible(midiCfgBtn_);

    // Saved Patterns bank
    patternNameEd_.setTextToShowWhenEmpty("Pattern name...", theme::kZinc500);
    patternNameEd_.setFont(theme::uiFont(12.0f));
    patternNameEd_.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950);
    patternNameEd_.setColour(juce::TextEditor::outlineColourId, theme::kZinc700);
    patternNameEd_.setColour(juce::TextEditor::textColourId, theme::kZinc100);
    patternNameEd_.setTooltip("Name for this groove/pattern preset.");
    addAndMakeVisible(patternNameEd_);

    projectTitleEd_.setTextToShowWhenEmpty("Project / track title...", theme::kZinc500);
    projectTitleEd_.setFont(theme::uiFont(12.0f));
    projectTitleEd_.setColour(juce::TextEditor::backgroundColourId, theme::kZinc950);
    projectTitleEd_.setColour(juce::TextEditor::outlineColourId, theme::kZinc700);
    projectTitleEd_.setColour(juce::TextEditor::textColourId, theme::kZinc100);
    projectTitleEd_.setTooltip("Optional DAW project or track title so you can remember where this pattern was used.");
    addAndMakeVisible(projectTitleEd_);

    savePatternBtn_.setColour(juce::TextButton::buttonColourId, theme::kAmber500);
    savePatternBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc950);
    savePatternBtn_.setColour(juce::ComboBox::outlineColourId, theme::kAmber400);
    savePatternBtn_.setTooltip("Save all 8 tracks, lengths, velocities, Bank 1 & 2 params, routing, BPM, swing, and project title.");
    savePatternBtn_.onClick = [this]()
    {
        proc_.handleSavePattern(patternNameEd_.getText(), projectTitleEd_.getText());
        patternNameEd_.clear();
        projectTitleEd_.clear();
        refresh(true);
    };
    addAndMakeVisible(savePatternBtn_);

    exportPatBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    exportPatBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    exportPatBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    exportPatBtn_.onClick = [this]()
    {
        const juce::String json = proc_.getSequencer().exportPatternsToJson();
        fileChooser_ = std::make_unique<juce::FileChooser>(
            "Export Saved Pattern Bank",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("nocturn-saved-patterns.json"),
            "*.json");
        fileChooser_->launchAsync(juce::FileBrowserComponent::saveMode, [json](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f != juce::File{}) f.replaceWithText(json);
        });
    };
    addAndMakeVisible(exportPatBtn_);

    importPatBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    importPatBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    importPatBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    importPatBtn_.onClick = [this]()
    {
        fileChooser_ = std::make_unique<juce::FileChooser>(
            "Import Saved Pattern Bank",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
            "*.json");
        fileChooser_->launchAsync(juce::FileBrowserComponent::openMode, [this](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f != juce::File{})
            {
                const int n = proc_.getSequencer().importPatternsFromJson(f.loadFileAsString());
                proc_.setMidiNotice(n > 0
                    ? ("Imported " + juce::String(n) + " pattern" + (n == 1 ? "" : "s") + " from \"" + f.getFileName() + "\".")
                    : ("No valid patterns found in \"" + f.getFileName() + "\"."));
                refresh(true);
            }
        });
    };
    addAndMakeVisible(importPatBtn_);

    // Surface header buttons
    auto styleMutedBtn = [](juce::TextButton& b, juce::Colour bg = theme::kZinc800)
    {
        b.setColour(juce::TextButton::buttonColourId, bg);
        b.setColour(juce::ComboBox::outlineColourId, theme::kZinc700);
        b.setColour(juce::TextButton::textColourOffId, theme::kZinc200);
    };
    styleMutedBtn(syncLedsBtn_);
    styleMutedBtn(triggerBtn_);
    styleMutedBtn(clearLaneBtn_, theme::kZinc950);
    syncLedsBtn_.setTooltip("Clear and re-sync all 16 button LEDs, K1-K8 rings, and Speed Dial LED on the Nocturn hardware.");
    triggerBtn_.setTooltip("Audition (one-shot trigger) the currently selected sample lane.");
    clearLaneBtn_.setTooltip("Clear all active steps on the currently selected lane.");
    syncLedsBtn_.onClick  = [this]() { proc_.syncHardwareLeds(true); };
    triggerBtn_.onClick   = [this]() { proc_.auditionSample(proc_.getSequencer().getSelectedSample()); };
    clearLaneBtn_.onClick = [this]() { proc_.handleClearTrack(proc_.getSequencer().getSelectedSample()); refresh(); };
    addAndMakeVisible(syncLedsBtn_);
    addAndMakeVisible(triggerBtn_);
    addAndMakeVisible(clearLaneBtn_);

    // Selected-lane MIDI Note & Output Bus routing + Export controls
    for (int n = 24; n <= 84; ++n)
        laneMidiNoteCombo_.addItem(formatMidiNoteName(n), n + 1);
    laneMidiNoteCombo_.setTooltip("MIDI output note emitted for the selected lane (default GM C1-G1 / 36-43).");
    laneMidiNoteCombo_.onChange = [this]()
    {
        const int note = laneMidiNoteCombo_.getSelectedId() - 1;
        if (note >= 0 && note <= 127)
            proc_.handleSetTrackMidiNote(proc_.getSequencer().getSelectedSample(), note);
        repaint();
    };
    addAndMakeVisible(laneMidiNoteCombo_);

    laneOutRouteCombo_.addItem("Main", 1);
    laneOutRouteCombo_.addItem("Aux", 2);
    laneOutRouteCombo_.addItem("Both", 3);
    laneOutRouteCombo_.setTooltip("Multi-output audio routing for the selected lane: Main stereo, dedicated K1-K8 Aux stereo bus, or Both.");
    laneOutRouteCombo_.onChange = [this]()
    {
        const int id = laneOutRouteCombo_.getSelectedId();
        if (id >= 1 && id <= 3)
            proc_.handleSetTrackOutputRoute(proc_.getSequencer().getSelectedSample(), static_cast<OutputRoute>(id - 1));
        repaint();
    };
    addAndMakeVisible(laneOutRouteCombo_);

    exportStemCombo_.addItem("Stem: Master Mix", 1);
    {
        const auto initTracks = proc_.getSequencer().getTracksSnapshot();
        for (int i = 0; i < 8; ++i)
            exportStemCombo_.addItem("Stem: K" + juce::String(i + 1) + " " + initTracks[static_cast<size_t>(i)].name, i + 2);
    }
    exportStemCombo_.setSelectedId(1, juce::dontSendNotification);
    exportStemCombo_.setTooltip("Choose whether DRAG WAV renders the full Master Mix or a single K1-K8 drum stem (2-pass seamless loop).");
    addAndMakeVisible(exportStemCombo_);

    dragMidiBtn_.setTooltip("Drag directly into your DAW timeline or click to save a single-track SMF Format 0 .mid clip (LCM loop length, swing, velocities, channels).");
    dragMidiBtn_.onPrepareDragFile = [this]() { return proc_.exportMidiToTempFile(); };
    dragMidiBtn_.onClickSave = [this]()
    {
        fileChooser_ = std::make_unique<juce::FileChooser>(
            "Save SMF Format 0 MIDI Clip",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("nocturn-pattern.mid"),
            "*.mid");
        fileChooser_->launchAsync(juce::FileBrowserComponent::saveMode, [this](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f != juce::File{})
            {
                const bool ok = proc_.saveMidiClipToFile(f);
                proc_.setMidiNotice(ok ? ("Saved MIDI clip to \"" + f.getFileName() + "\".")
                                       : ("Failed to save MIDI clip."));
            }
        });
    };
    addAndMakeVisible(dragMidiBtn_);

    dragWavBtn_.setTooltip("Drag directly into your DAW timeline or click to save a 2-pass loop-optimized 16-bit stereo WAV (Master or selected K1-K8 stem).");
    dragWavBtn_.onPrepareDragFile = [this]()
    {
        const int stemIdx = exportStemCombo_.getSelectedId() - 2; // -1 = Master, 0..7 = K1..K8
        return proc_.exportWavToTempFile(stemIdx);
    };
    dragWavBtn_.onClickSave = [this]()
    {
        const int stemIdx = exportStemCombo_.getSelectedId() - 2;
        const juce::String defaultName = stemIdx < 0
            ? "nocturn-master-loop.wav"
            : ("nocturn-k" + juce::String(stemIdx + 1) + "-loop.wav");
        fileChooser_ = std::make_unique<juce::FileChooser>(
            "Save 2-Pass Loop-Optimized WAV",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(defaultName),
            "*.wav");
        fileChooser_->launchAsync(juce::FileBrowserComponent::saveMode, [this, stemIdx](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f != juce::File{})
            {
                const bool ok = proc_.saveWavStemToFile(stemIdx, f);
                proc_.setMidiNotice(ok ? ("Saved loop WAV to \"" + f.getFileName() + "\".")
                                       : ("Failed to render loop WAV."));
            }
        });
    };
    addAndMakeVisible(dragWavBtn_);

    // Bank 1 / Bank 2 toggle buttons
    bank1Btn_.setTooltip("Switch Speed Dial to Bank 1 (VOL, PCH, ATK, DEC, SUS, REL, FLT, REV, DLY). Shortcut: SHIFT + B5 or double-tap CC 81.");
    bank2Btn_.setTooltip("Switch Speed Dial to Bank 2 (PAN, RES, DRV, STR). Shortcut: SHIFT + B5 or double-tap CC 81.");
    bank1Btn_.onClick = [this]() { proc_.handleSelectBank(KnobBank::Bank1); refresh(true); };
    bank2Btn_.onClick = [this]() { proc_.handleSelectBank(KnobBank::Bank2); refresh(true); };
    addAndMakeVisible(bank1Btn_);
    addAndMakeVisible(bank2Btn_);

    // 13-attribute bar (Bank 1: 0..8, Bank 2: 9..12)
    const auto& attrs = getKnobAttributes();
    for (int i = 0; i < kNumKnobAttributes; ++i)
    {
        auto& b = attrBtns_[static_cast<size_t>(i)];
        const juce::String lbl = juce::String(attrs[static_cast<size_t>(i)].shortLabel) + " | " +
                                 juce::String(attrs[static_cast<size_t>(i)].label)
                                     .replace("ADSR ", "").replace("FX ", "").replace(" Cutoff", "");
        b.setButtonText(lbl);
        b.setTooltip(juce::String(attrs[static_cast<size_t>(i)].label) + ": " + attrs[static_cast<size_t>(i)].description
                     + " (Or turn Speed Dial CC 74 on Nocturn.)");
        b.onClick = [this, i]() { proc_.handleSelectAttrIndex(i); refresh(); };
        addAndMakeVisible(b);
    }

    // K1-K8 sample encoders
    for (int i = 0; i < 8; ++i)
    {
        auto& sel = trackSelectBtns_[static_cast<size_t>(i)];
        sel.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        sel.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        sel.setTooltip("Select & audition sample lane K" + juce::String(i + 1) + " (Nocturn Touch CC " + juce::String(95 + i) + ").");
        sel.onClick = [this, i]() { proc_.handleSelectSample(i, true); refresh(); };
        addAndMakeVisible(sel);

        trackKnobs_[static_cast<size_t>(i)] = std::make_unique<RotaryEncoderComponent>(
            RotaryEncoderComponent::Size::Medium, RotaryEncoderComponent::Accent::Cyan);
        trackKnobs_[static_cast<size_t>(i)]->setTooltip("K" + juce::String(i + 1) + " Encoder (CC " + juce::String(64 + i)
            + "): hold SHIFT while dragging or scrolling for 0.1x precision fine-tune.");
        trackKnobs_[static_cast<size_t>(i)]->onFloatChange = [this, i](float v, float d)
        {
            const auto attr = static_cast<KnobAttribute>(proc_.getSequencer().getSelectedAttrIndex());
            proc_.handleKnobParamFloatChange(i, attr, v, d);
            refresh();
        };
        trackKnobs_[static_cast<size_t>(i)]->onTouchChange = [this, i](bool t)
        {
            if (t) proc_.handleSelectSample(i, false);
            proc_.handleKnobTouch(i, t);
            refresh();
        };
        addAndMakeVisible(*trackKnobs_[static_cast<size_t>(i)]);

        auto& mute = trackMuteBtns_[static_cast<size_t>(i)];
        mute.setButtonText("M");
        mute.setTooltip("Mute / unmute sample lane K" + juce::String(i + 1) + ".");
        mute.onClick = [this, i]() { proc_.getSequencer().toggleMute(i); refresh(); };
        addAndMakeVisible(mute);

        auto& load = trackLoadBtns_[static_cast<size_t>(i)];
        load.setButtonText("WAV");
        load.setTooltip("Load a custom WAV/AIFF/MP3/OGG/FLAC sample onto lane K" + juce::String(i + 1) + ".");
        load.setColour(juce::TextButton::buttonColourId, theme::kZinc900);
        load.setColour(juce::TextButton::textColourOffId, theme::kZinc400);
        load.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
        load.onClick = [this, i]()
        {
            fileChooser_ = std::make_unique<juce::FileChooser>(
                "Load Sample for K" + juce::String(i + 1),
                juce::File::getSpecialLocation(juce::File::userMusicDirectory),
                "*.wav;*.aif;*.aiff;*.mp3;*.ogg;*.flac");
            fileChooser_->launchAsync(juce::FileBrowserComponent::openMode, [this, i](const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f != juce::File{}) { proc_.handleLoadCustomSample(i, f); refresh(); }
            });
        };
        addAndMakeVisible(load);

        auto& rev = trackRevertBtns_[static_cast<size_t>(i)];
        rev.setButtonText("R");
        rev.setTooltip("Revert lane K" + juce::String(i + 1) + " back to its built-in TR drum synth voice.");
        rev.setColour(juce::TextButton::buttonColourId, theme::kZinc900);
        rev.setColour(juce::TextButton::textColourOffId, theme::kAmber300);
        rev.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
        rev.onClick = [this, i]() { proc_.handleResetCustomSample(i); refresh(); };
        addAndMakeVisible(rev);
    }

    // Speed Dial column
    speedDial_ = std::make_unique<RotaryEncoderComponent>(
        RotaryEncoderComponent::Size::Large, RotaryEncoderComponent::Accent::Cyan);
    speedDial_->setTooltip("Speed Dial (CC 74 / LED CC 80): select parameter in current Bank (Single-Dot ring). Hold SHIFT for length (16/32/64). Hold any step B1-B16 to edit velocity.");
    speedDial_->onChange = [this](int v, int d) { proc_.handleSpeedDialSequencerChange(v, d); refresh(); };
    speedDial_->onTouchChange = [this](bool t) { proc_.setVirtualSpeedDialTouch(t); };
    addAndMakeVisible(*speedDial_);

    shiftToggleBtn_.setTooltip("Toggle SHIFT overlay: B1-B4 Pages, B5 Bank 1/2, B8 Follow, B14-B16 & Speed Dial length (16/32/64), K1-K8 0.1x fine-tune.");
    shiftToggleBtn_.onClick = [this]() { proc_.handleToggleShift(); refresh(); };
    addAndMakeVisible(shiftToggleBtn_);

    dialPushBtn_.setTooltip("Simulates Nocturn Speed Dial Push (CC 81): Tap Play/Stop, double-tap (<350ms) Bank 1/2, hold for SHIFT.");
    dialPushBtn_.onClick = [this]()
    {
        proc_.handleSequencerSpeedDialButton(true);
        proc_.handleSequencerSpeedDialButton(false);
        refresh();
    };
    addAndMakeVisible(dialPushBtn_);

    // Length & Page controls
    const int lens[3] = { 16, 32, 64 };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = lenBtns_[static_cast<size_t>(i)];
        b.setButtonText(juce::String(lens[i]));
        b.onClick = [this, l = lens[i]]()
        {
            proc_.handleSetTrackLength(proc_.getSequencer().getSelectedSample(), static_cast<StepLength>(l));
            refresh();
        };
        addAndMakeVisible(b);
    }
    applyAllLenBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc900);
    applyAllLenBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    applyAllLenBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    applyAllLenBtn_.onClick = [this]()
    {
        const auto len = proc_.getSequencer().getTrackSnapshot(proc_.getSequencer().getSelectedSample()).stepLength;
        proc_.handleSetAllTracksLength(len);
        refresh();
    };
    addAndMakeVisible(applyAllLenBtn_);

    for (int p = 0; p < 4; ++p)
    {
        auto& b = pageBtns_[static_cast<size_t>(p)];
        b.setButtonText(juce::String(p * 16 + 1) + "-" + juce::String(p * 16 + 16));
        b.onClick = [this, p]() { proc_.handleSelectPage(p); refresh(); };
        addAndMakeVisible(b);
    }
    copyPageBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc900);
    copyPageBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    copyPageBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    copyPageBtn_.onClick = [this]()
    {
        proc_.handleCopyPageToNext(proc_.getSequencer().getSelectedSample(), proc_.getSequencer().getActivePage());
        refresh();
    };
    addAndMakeVisible(copyPageBtn_);

    followBtn_.onClick = [this]() { proc_.handleToggleFollowPlayhead(); refresh(); };
    addAndMakeVisible(followBtn_);

    toggleVelBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc950);
    toggleVelBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
    toggleVelBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc300);
    toggleVelBtn_.onClick = [this]() { showVelocityLane_ = !showVelocityLane_; refresh(true); };
    addAndMakeVisible(toggleVelBtn_);

    // Running Light / MIDI Out controls
    chaseModeCombo_.addItem("Smooth Trail (Comet)", 1);
    chaseModeCombo_.addItem("Running Light (Pulse On)", 2);
    chaseModeCombo_.addItem("TR Invert", 3);
    chaseModeCombo_.addItem("Empty Steps Only", 4);
    chaseModeCombo_.addItem("Off", 5);
    chaseModeCombo_.onChange = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.mode = static_cast<LedChaseMode>(chaseModeCombo_.getSelectedId() - 1);
        proc_.getSequencer().setChaseSettings(s);
        repaint();
    };
    addAndMakeVisible(chaseModeCombo_);

    for (int ch = 1; ch <= 16; ++ch)
        midiChCombo_.addItem("Ch " + juce::String(ch) + " (" + formatHexByte(0xB0 | (ch - 1)) + ")", ch);
    midiChCombo_.onChange = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.midiOutChannel = midiChCombo_.getSelectedId();
        proc_.getSequencer().setChaseSettings(s);
        repaint();
    };
    addAndMakeVisible(midiChCombo_);

    ledOnCombo_.addItem("127", 1);
    ledOnCombo_.addItem("1", 2);
    ledOnCombo_.onChange = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.ledOnValue = ledOnCombo_.getSelectedId() == 2 ? 1 : 127;
        proc_.getSequencer().setChaseSettings(s);
        repaint();
    };
    addAndMakeVisible(ledOnCombo_);

    gateSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    gateSlider_.setRange(15.0, 95.0, 1.0);
    gateSlider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    gateSlider_.onValueChange = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.gatePercent = static_cast<int>(gateSlider_.getValue());
        proc_.getSequencer().setChaseSettings(s);
        repaint();
    };
    addAndMakeVisible(gateSlider_);

    paceSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    paceSlider_.setRange(0.0, 8.0, 1.0);
    paceSlider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    paceSlider_.onValueChange = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.paceMs = static_cast<int>(paceSlider_.getValue());
        proc_.getSequencer().setChaseSettings(s);
        repaint();
    };
    addAndMakeVisible(paceSlider_);

    testSweepBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc800);
    testSweepBtn_.setColour(juce::TextButton::textColourOffId, theme::kAmber200);
    testSweepBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc700);
    testSweepBtn_.onClick = [this]() { proc_.testLedSweep(); };
    addAndMakeVisible(testSweepBtn_);

    // v1.0.0 Encoder mode, Transport backend & Live MIDI Note Out controls
    encModeCombo_.addItem("RAW (Relative)", 1);
    encModeCombo_.addItem("ACC (0-127 Abs)", 2);
    encModeCombo_.setTooltip("RAW relative delta mode eliminates value jumps when switching attributes/banks. ACC uses absolute 0-127 values.");
    encModeCombo_.onChange = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.encoderMode = encModeCombo_.getSelectedId() == 2 ? EncoderMode::Accumulate : EncoderMode::Raw;
        proc_.getSequencer().setChaseSettings(s);
        repaint();
    };
    addAndMakeVisible(encModeCombo_);

    transportCombo_.addItem("Auto (IOKit -> MIDI)", 1);
    transportCombo_.addItem("Direct USB (IOKit)", 2);
    transportCombo_.addItem("autocrap MIDI", 3);
    transportCombo_.addItem("OSC Bridge", 4);
    transportCombo_.setTooltip("Select the hardware communication backend. Direct USB (IOKit) runs zero-daemon on macOS with full LED ring mode control.");
    transportCombo_.onChange = [this]()
    {
        const int id = transportCombo_.getSelectedId();
        if (id >= 1 && id <= 4)
            proc_.applyTransportBackend(static_cast<TransportBackend>(id - 1));
        repaint();
    };
    addAndMakeVisible(transportCombo_);

    midiNoteOutToggle_.setTooltip("Emit live MIDI Note On/Off messages for triggered steps to the DAW host MIDI output.");
    midiNoteOutToggle_.onClick = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.midiNoteOutEnabled = midiNoteOutToggle_.getToggleState();
        proc_.getSequencer().setChaseSettings(s);
    };
    addAndMakeVisible(midiNoteOutToggle_);

    perLaneChToggle_.setTooltip("Route MIDI Note Out per lane on Ch 1-8 instead of global GM drum channel Ch 10.");
    perLaneChToggle_.onClick = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.midiNotePerLaneChannels = perLaneChToggle_.getToggleState();
        proc_.getSequencer().setChaseSettings(s);
    };
    addAndMakeVisible(perLaneChToggle_);

    autoSelectToggle_.onClick = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.autoSelectOnKnobTurn = autoSelectToggle_.getToggleState();
        proc_.getSequencer().setChaseSettings(s);
    };
    autoChToggle_.onClick = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.autoDetectChannel = autoChToggle_.getToggleState();
        proc_.getSequencer().setChaseSettings(s);
    };
    beatRingToggle_.onClick = [this]()
    {
        auto s = proc_.getSequencer().getChaseSettings();
        s.beatRingPulse = beatRingToggle_.getToggleState();
        proc_.getSequencer().setChaseSettings(s);
    };
    addAndMakeVisible(autoSelectToggle_);
    addAndMakeVisible(autoChToggle_);
    addAndMakeVisible(beatRingToggle_);

    // Crossfader target buttons
    const char* xfLabels[3] = { "Swing", "Master", "FX Return" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = xfTargetBtns_[static_cast<size_t>(i)];
        b.setButtonText(xfLabels[i]);
        b.onClick = [this, i]()
        {
            proc_.getSequencer().setXfaderTarget(static_cast<CrossfaderTarget>(i));
            refresh();
        };
        addAndMakeVisible(b);
    }
    xfaderSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    xfaderSlider_.setRange(0.0, 255.0, 1.0);
    xfaderSlider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    xfaderSlider_.onValueChange = [this]()
    {
        proc_.handleXfaderChange(static_cast<int>(xfaderSlider_.getValue()));
        repaint();
    };
    addAndMakeVisible(xfaderSlider_);

    applyAllLenBtn_.setTooltip("Apply the selected lane's step length (16/32/64) to all 8 sample lanes.");
    copyPageBtn_.setTooltip("Copy the current 16-step page onto the next page of this lane.");
    followBtn_.setTooltip("Follow Playhead: automatically flip visible page (1-4) as 32/64-step patterns play.");
    toggleVelBtn_.setTooltip("Show or hide the per-step velocity bar lane below B1-B16.");
    chaseModeCombo_.setTooltip("Choose how the playhead running light animates across hardware LEDs B1-B16.");
    midiChCombo_.setTooltip("MIDI output channel for Nocturn LED feedback (default Ch 14 / 0xBD).");
    ledOnCombo_.setTooltip("MIDI CC value sent to turn a Nocturn LED ON (127 or 1).");
    gateSlider_.setTooltip("Running-light blink duration (% of step length).");
    paceSlider_.setTooltip("Delay (ms) between LED sync messages to avoid USB buffer drops.");
    testSweepBtn_.setTooltip("Sweep B1-B16 LEDs one by one to verify your Nocturn hardware connection.");
    xfaderSlider_.setTooltip("Crossfader (Nocturn 8-bit CC [72, 73], Touch CC 83): smoothly sweeps Swing, Master Volume, or FX Return.");
    presetCombo_.setTooltip("Load one of the built-in starter drum patterns.");
    midiCfgBtn_.setTooltip("Export nocturn-sequencer-midi.json for autocrap.");
    exportPatBtn_.setTooltip("Export your saved pattern bank as JSON.");
    importPatBtn_.setTooltip("Import a saved pattern bank JSON file.");
    matrixPageBtn_.setTooltip("Show the current 16-step page across all 8 lanes.");
    matrixFullBtn_.setTooltip("Show all 16/32/64 steps across all 8 lanes at once.");
    matrixPageBtn_.onClick = [this]() { matrixFullView_ = false; refresh(); };
    matrixFullBtn_.onClick = [this]() { matrixFullView_ = true; refresh(); };
    addAndMakeVisible(matrixPageBtn_);
    addAndMakeVisible(matrixFullBtn_);

    refresh(true);
}

int StepSequencerComponent::getPreferredHeight() const noexcept
{
    return totalPreferredH_;
}

void StepSequencerComponent::updatePulseAnimation()
{
    const auto& seq = proc_.getSequencer();
    const int cur = seq.getCurrentStep();
    const int sw = proc_.getSweepStep();
    const int sig = sw >= 0 ? (1000 + sw) : cur;
    if (sig != lastAnimatedStep_ && sig >= 0)
    {
        lastAnimatedStep_ = sig;
        stepHitTimeMs_ = juce::Time::currentTimeMillis();
    }
    const double sixteenthMs = (60.0 / std::max(20.0, seq.getEffectiveBpm()) / 4.0) * 1000.0;
    const double pulseDur = juce::jlimit(140.0, 420.0, sixteenthMs * 1.35);
    const double elapsed = static_cast<double>(juce::Time::currentTimeMillis() - stepHitTimeMs_);
    pulsePhase_ = static_cast<float>(juce::jlimit(0.0, 1.0, 1.0 - elapsed / pulseDur));
}

void StepSequencerComponent::refresh(bool forceLayout)
{
    updatePulseAnimation();

    const auto& seq = proc_.getSequencer();
    const auto tracks = seq.getTracksSnapshot();
    const int sel = seq.getSelectedSample();
    const int attrIdx = seq.getSelectedAttrIndex();
    const auto activeBank = seq.getActiveBank();
    const auto& allAttrs = getKnobAttributes();
    const auto& attr = allAttrs[static_cast<size_t>(attrIdx)];
    const auto& activeTrack = tracks[static_cast<size_t>(sel)];
    const bool shift = seq.isShiftActive();
    const bool isStandalone = proc_.isStandalone();
    const bool playing = seq.isEffectivePlaying();
    const double effBpm = seq.getEffectiveBpm();
    const auto chase = seq.getChaseSettings();
    const int heldStep = proc_.getHeldStep();

    playBtn_.setButtonText(playing ? "Stop" : "Play");
    playBtn_.setColour(juce::TextButton::buttonColourId,
                       playing ? theme::kRose500
                               : (!isStandalone ? theme::kAmber500.withAlpha(0.75f) : theme::kAmber500));
    playBtn_.setColour(juce::ComboBox::outlineColourId, playing ? theme::kRose400 : theme::kAmber400);
    playBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc950);

    hostSyncToggle_.setVisible(false);
    bpmSlider_.setVisible(isStandalone);
    if (isStandalone)
        bpmSlider_.setValue(juce::jlimit(60.0, 200.0, effBpm), juce::dontSendNotification);
    swingSlider_.setValue(seq.getSwing(), juce::dontSendNotification);

    // Selected-lane MIDI Note & Output Bus
    laneMidiNoteCombo_.setSelectedId(juce::jlimit(24, 84, activeTrack.midiNote) + 1, juce::dontSendNotification);
    laneOutRouteCombo_.setSelectedId(static_cast<int>(activeTrack.outputRoute) + 1, juce::dontSendNotification);

    // Bank 1 / Bank 2 buttons
    const bool b1 = (activeBank == KnobBank::Bank1);
    bank1Btn_.setColour(juce::TextButton::buttonColourId, b1 ? theme::kAmber500 : theme::kZinc950);
    bank1Btn_.setColour(juce::TextButton::textColourOffId, b1 ? theme::kZinc950 : theme::kZinc400);
    bank1Btn_.setColour(juce::ComboBox::outlineColourId, b1 ? theme::kAmber400 : theme::kZinc800);
    bank2Btn_.setColour(juce::TextButton::buttonColourId, !b1 ? theme::kCyan400 : theme::kZinc950);
    bank2Btn_.setColour(juce::TextButton::textColourOffId, !b1 ? theme::kZinc950 : theme::kZinc400);
    bank2Btn_.setColour(juce::ComboBox::outlineColourId, !b1 ? theme::kCyan300 : theme::kZinc800);

    for (int i = 0; i < kNumKnobAttributes; ++i)
    {
        const bool inBank = (allAttrs[static_cast<size_t>(i)].bank == activeBank);
        const bool isAct = (!shift && i == attrIdx);
        auto& b = attrBtns_[static_cast<size_t>(i)];
        b.setVisible(inBank);
        const auto accentBg = activeBank == KnobBank::Bank2 ? theme::kCyan400.withAlpha(0.18f) : theme::kAmber500.withAlpha(0.16f);
        const auto accentBd = activeBank == KnobBank::Bank2 ? theme::kCyan300 : theme::kAmber400;
        const auto accentFg = activeBank == KnobBank::Bank2 ? theme::kCyan200 : theme::kAmber200;
        b.setColour(juce::TextButton::buttonColourId, isAct ? accentBg : theme::kZinc950);
        b.setColour(juce::ComboBox::outlineColourId, isAct ? accentBd : theme::kZinc800);
        b.setColour(juce::TextButton::textColourOffId, isAct ? accentFg : theme::kZinc400);
    }

    for (int i = 0; i < 8; ++i)
    {
        const auto& t = tracks[static_cast<size_t>(i)];
        const bool isSel = (i == sel);
        const float mv = t.params.getFloat(attr.key);
        const juce::String dispName = t.customSampleName.isNotEmpty()
            ? t.customSampleName.upToLastOccurrenceOf(".", false, false)
            : t.name;

        trackSelectBtns_[static_cast<size_t>(i)].setButtonText("K" + juce::String(i + 1) + " | " + dispName);
        trackSelectBtns_[static_cast<size_t>(i)].setColour(juce::TextButton::textColourOffId, isSel ? theme::kAmber300 : theme::kZinc300);

        auto& k = *trackKnobs_[static_cast<size_t>(i)];
        k.setAccent(isSel ? RotaryEncoderComponent::Accent::Amber
                          : (activeBank == KnobBank::Bank2 ? RotaryEncoderComponent::Accent::Cyan : RotaryEncoderComponent::Accent::Cyan));
        k.setRingMode(attr.ringMode);
        k.setDefaultValue(attr.defaultValue);
        k.setValueFloat(mv);
        k.setTouched(isSel);
        k.setLabels(attr.shortLabel, attr.formatValue(mv) + " | " + juce::String(t.lengthInt()) + "st");

        auto& m = trackMuteBtns_[static_cast<size_t>(i)];
        m.setColour(juce::TextButton::buttonColourId, t.muted ? theme::kRose500.withAlpha(0.22f) : theme::kZinc900);
        m.setColour(juce::TextButton::textColourOffId, t.muted ? theme::kRose300 : theme::kZinc400);
        m.setColour(juce::ComboBox::outlineColourId, t.muted ? theme::kRose400.withAlpha(0.5f) : theme::kZinc800);

        trackRevertBtns_[static_cast<size_t>(i)].setVisible(t.customSampleName.isNotEmpty());
    }

    // Speed Dial column (mirrors held step velocity when a step is held)
    if (heldStep >= 0 && heldStep < 64)
    {
        const int hv = activeTrack.velocities[static_cast<size_t>(heldStep)];
        speedDial_->setRingMode(LedRingMode::MinMax);
        speedDial_->setAccent(RotaryEncoderComponent::Accent::Amber);
        speedDial_->setValueFloat(static_cast<float>(hv));
        speedDial_->setTouched(true);
        speedDial_->setLabels("VEL " + juce::String(hv), "Step " + juce::String(heldStep + 1) + " (12-127)");
    }
    else if (shift)
    {
        speedDial_->setRingMode(LedRingMode::SingleDot);
        speedDial_->setAccent(RotaryEncoderComponent::Accent::Amber);
        speedDial_->setValueFloat(static_cast<float>(stepLengthToDialVal(activeTrack.stepLength)));
        speedDial_->setTouched(true);
        speedDial_->setLabels(juce::String(activeTrack.lengthInt()) + " ST", "Turn: 16 / 32 / 64");
    }
    else
    {
        const auto bankIndices = getAttributeIndicesForBank(activeBank);
        int posInBank = 0;
        for (size_t k = 0; k < bankIndices.size(); ++k)
            if (bankIndices[k] == attrIdx) posInBank = static_cast<int>(k);
        const float denom = static_cast<float>(std::max(1, static_cast<int>(bankIndices.size()) - 1));
        speedDial_->setRingMode(LedRingMode::SingleDot);
        speedDial_->setAccent(RotaryEncoderComponent::Accent::Cyan);
        speedDial_->setValueFloat((posInBank / denom) * 127.0f);
        speedDial_->setTouched(proc_.getVirtualSpeedDialTouched());
        speedDial_->setLabels(attr.shortLabel, "CC 74 / Out 80");
    }

    shiftToggleBtn_.setButtonText(shift ? "SHIFT Active (Done)" : "SHIFT | Steps & Pages");
    shiftToggleBtn_.setColour(juce::TextButton::buttonColourId, shift ? theme::kCyan400 : theme::kZinc900);
    shiftToggleBtn_.setColour(juce::TextButton::textColourOffId, shift ? theme::kZinc950 : theme::kCyan300);
    shiftToggleBtn_.setColour(juce::ComboBox::outlineColourId, shift ? theme::kCyan300 : theme::kZinc700);

    dialPushBtn_.setButtonText(juce::String("Tap: ") + (playing ? "Stop" : "Play") + " | 2x: Bank");
    dialPushBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc900);
    dialPushBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc400);
    dialPushBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc800);

    const int lens[3] = { 16, 32, 64 };
    for (int i = 0; i < 3; ++i)
    {
        const bool isAct = (activeTrack.lengthInt() == lens[i]);
        auto& b = lenBtns_[static_cast<size_t>(i)];
        b.setColour(juce::TextButton::buttonColourId, isAct ? theme::kAmber500 : theme::kZinc900);
        b.setColour(juce::TextButton::textColourOffId, isAct ? theme::kZinc950 : theme::kZinc400);
        b.setColour(juce::ComboBox::outlineColourId, isAct ? theme::kAmber400 : theme::kZinc800);
    }
    applyAllLenBtn_.setButtonText("Apply " + juce::String(activeTrack.lengthInt()) + " to All");

    const int maxPages = activeTrack.lengthInt() / 16;
    const int activePage = seq.getActivePage();
    for (int p = 0; p < 4; ++p)
    {
        const bool enabled = p < maxPages;
        const bool isSel = (activePage == p);
        auto& b = pageBtns_[static_cast<size_t>(p)];
        b.setEnabled(enabled);
        b.setColour(juce::TextButton::buttonColourId, isSel ? theme::kZinc700 : theme::kZinc900);
        b.setColour(juce::TextButton::textColourOffId, !enabled ? theme::kZinc700 : (isSel ? theme::kZinc100 : theme::kZinc400));
        b.setColour(juce::ComboBox::outlineColourId, isSel ? theme::kZinc600 : theme::kZinc800);
    }
    copyPageBtn_.setVisible(maxPages > 1);

    const bool flw = seq.isFollowPlayhead();
    followBtn_.setButtonText(flw ? "Follow: On" : "Follow: Off");
    followBtn_.setColour(juce::TextButton::buttonColourId, flw ? theme::kCyan400.withAlpha(0.16f) : theme::kZinc900);
    followBtn_.setColour(juce::ComboBox::outlineColourId, flw ? theme::kCyan400.withAlpha(0.65f) : theme::kZinc800);
    followBtn_.setColour(juce::TextButton::textColourOffId, flw ? theme::kCyan200 : theme::kZinc400);

    toggleVelBtn_.setButtonText(showVelocityLane_ ? "Hide Velocity" : "Show Velocity");

    chaseModeCombo_.setSelectedId(static_cast<int>(chase.mode) + 1, juce::dontSendNotification);
    midiChCombo_.setSelectedId(chase.midiOutChannel, juce::dontSendNotification);
    ledOnCombo_.setSelectedId(chase.ledOnValue == 1 ? 2 : 1, juce::dontSendNotification);
    gateSlider_.setValue(chase.gatePercent, juce::dontSendNotification);
    paceSlider_.setValue(chase.paceMs, juce::dontSendNotification);
    encModeCombo_.setSelectedId(chase.encoderMode == EncoderMode::Accumulate ? 2 : 1, juce::dontSendNotification);
    transportCombo_.setSelectedId(static_cast<int>(chase.transportBackend) + 1, juce::dontSendNotification);
    midiNoteOutToggle_.setToggleState(chase.midiNoteOutEnabled, juce::dontSendNotification);
    perLaneChToggle_.setToggleState(chase.midiNotePerLaneChannels, juce::dontSendNotification);
    autoSelectToggle_.setToggleState(chase.autoSelectOnKnobTurn, juce::dontSendNotification);
    autoChToggle_.setToggleState(chase.autoDetectChannel, juce::dontSendNotification);
    beatRingToggle_.setToggleState(chase.beatRingPulse, juce::dontSendNotification);

    const auto xft = seq.getXfaderTarget();
    for (int i = 0; i < 3; ++i)
    {
        const bool isAct = (static_cast<int>(xft) == i);
        auto& b = xfTargetBtns_[static_cast<size_t>(i)];
        b.setColour(juce::TextButton::buttonColourId, isAct ? theme::kZinc800 : theme::kZinc950);
        b.setColour(juce::TextButton::textColourOffId, isAct ? theme::kZinc100 : theme::kZinc400);
        b.setColour(juce::ComboBox::outlineColourId, isAct ? theme::kZinc700 : theme::kZinc800);
    }
    xfaderSlider_.setValue(seq.getXfaderValue(), juce::dontSendNotification);

    int maxLoop = 16;
    for (const auto& t : tracks) maxLoop = std::max(maxLoop, t.lengthInt());
    const int pageOff = activePage * 16;
    matrixPageBtn_.setButtonText("Page " + juce::String(activePage + 1) + " (" + juce::String(pageOff + 1) + "-" + juce::String(pageOff + 16) + ")");
    matrixFullBtn_.setButtonText("Full " + juce::String(maxLoop) + " Steps");
    matrixPageBtn_.setColour(juce::TextButton::buttonColourId, !matrixFullView_ ? theme::kZinc800 : theme::kZinc950);
    matrixPageBtn_.setColour(juce::TextButton::textColourOffId, !matrixFullView_ ? theme::kZinc100 : theme::kZinc400);
    matrixFullBtn_.setColour(juce::TextButton::buttonColourId, matrixFullView_ ? theme::kZinc800 : theme::kZinc950);
    matrixFullBtn_.setColour(juce::TextButton::textColourOffId, matrixFullView_ ? theme::kZinc100 : theme::kZinc400);

    // Rebuild saved patterns chips when needed
    const auto saved = seq.getSavedPatterns();
    if (saved.size() != savedPatLoadBtns_.size() || forceLayout)
    {
        savedPatLoadBtns_.clear();
        savedPatDelBtns_.clear();
        for (const auto& pat : saved)
        {
            const juce::String label = pat.name
                + (pat.projectTitle.isNotEmpty() ? (" | " + pat.projectTitle) : juce::String{})
                + "  " + juce::String(pat.bpm) + " BPM";
            auto loadB = std::make_unique<juce::TextButton>(label);
            loadB->setColour(juce::TextButton::buttonColourId, theme::kZinc950);
            loadB->setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
            loadB->setColour(juce::TextButton::textColourOffId, theme::kZinc100);
            loadB->setTooltip("Load pattern \"" + pat.name + "\""
                              + (pat.projectTitle.isNotEmpty() ? (" from project \"" + pat.projectTitle + "\"") : juce::String{})
                              + " (" + juce::String(pat.bpm) + " BPM, " + juce::String(pat.swing) + "% swing).");
            const auto patId = pat.id;
            loadB->onClick = [this, patId]() { proc_.handleLoadSavedPattern(patId); refresh(true); };
            addAndMakeVisible(*loadB);
            savedPatLoadBtns_.push_back(std::move(loadB));

            auto delB = std::make_unique<juce::TextButton>("x");
            delB->setColour(juce::TextButton::buttonColourId, theme::kZinc950);
            delB->setColour(juce::ComboBox::outlineColourId, theme::kZinc800);
            delB->setColour(juce::TextButton::textColourOffId, theme::kZinc500);
            delB->setTooltip("Delete saved pattern \"" + pat.name + "\".");
            delB->onClick = [this, patId]() { proc_.getSequencer().deleteSavedPattern(patId); refresh(true); };
            addAndMakeVisible(*delB);
            savedPatDelBtns_.push_back(std::move(delB));
        }
        layoutSections();
    }

    repaint();
}

void StepSequencerComponent::layoutSections()
{
    const int w = getWidth();
    if (w < 400) return;

    const bool isStandalone = proc_.isStandalone();
    const auto activeBank = proc_.getSequencer().getActiveBank();
    const auto& allAttrs = getKnobAttributes();

    // 1. Transport bar (y: 0..56)
    playBtn_.setBounds(14, 10, 82, 36);
    bpmSlider_.setBounds(252, 16, 104, 24);
    swingSlider_.setBounds(isStandalone ? 438 : 426, 16, 104, 24);
    hostSyncToggle_.setBounds(0, 0, 0, 0);
    midiCfgBtn_.setBounds(w - 112, 11, 98, 34);
    presetCombo_.setBounds(w - 294, 11, 174, 34);

    // 2. Saved Patterns card (y: 72..)
    const int patY = 72;
    importPatBtn_.setBounds(w - 76, patY + 12, 62, 28);
    exportPatBtn_.setBounds(w - 144, patY + 12, 62, 28);
    savePatternBtn_.setBounds(w - 252, patY + 12, 102, 28);
    projectTitleEd_.setBounds(w - 418, patY + 12, 158, 28);
    patternNameEd_.setBounds(w - 574, patY + 12, 148, 28);

    savedPatRowHeight_ = 28;
    int px = 14, py = patY + 52;
    for (size_t i = 0; i < savedPatLoadBtns_.size(); ++i)
    {
        const int cw = 210;
        if (px + cw + 28 > w - 14 && px > 14)
        {
            px = 14;
            py += 32;
            savedPatRowHeight_ += 32;
        }
        savedPatLoadBtns_[i]->setBounds(px, py, cw, 26);
        savedPatDelBtns_[i]->setBounds(px + cw + 2, py, 24, 26);
        px += cw + 34;
    }

    // 3. Main Hardware Surface card
    const int mainY = patY + 62 + savedPatRowHeight_ + 16;
    clearLaneBtn_.setBounds(w - 108, mainY + 20, 88, 28);
    triggerBtn_.setBounds(w - 202, mainY + 20, 86, 28);
    syncLedsBtn_.setBounds(w - 290, mainY + 20, 80, 28);

    // Selected-lane routing & MIDI/WAV drag export row
    const int laneRowY = mainY + 68;
    laneMidiNoteCombo_.setBounds(86, laneRowY, 100, 26);
    laneOutRouteCombo_.setBounds(252, laneRowY, 82, 26);
    dragWavBtn_.setBounds(w - 110, laneRowY, 90, 26);
    dragMidiBtn_.setBounds(w - 208, laneRowY, 90, 26);
    exportStemCombo_.setBounds(w - 364, laneRowY, 148, 26);

    // Bank 1 / Bank 2 toggle row
    const int bankRowY = laneRowY + 38;
    bank1Btn_.setBounds(200, bankRowY, 84, 22);
    bank2Btn_.setBounds(288, bankRowY, 84, 22);

    // Speed Dial Attribute Bar (Bank 1: 9 buttons, Bank 2: 4 wide buttons)
    const int attrY = bankRowY + 28;
    const auto bankIndices = getAttributeIndicesForBank(activeBank);
    const int count = static_cast<int>(bankIndices.size());
    const int attrGap = 5;
    const int attrW = (w - 40 - attrGap * (count - 1)) / std::max(1, count);
    for (int i = 0; i < kNumKnobAttributes; ++i)
        attrBtns_[static_cast<size_t>(i)].setVisible(allAttrs[static_cast<size_t>(i)].bank == activeBank);
    for (int k = 0; k < count; ++k)
        attrBtns_[static_cast<size_t>(bankIndices[static_cast<size_t>(k)])].setBounds(
            20 + k * (attrW + attrGap), attrY, attrW, 30);

    // K1-K8 encoders + Speed Dial column
    const int encY = attrY + 44;
    const int encH = 212;
    const int sdW = 198;
    const int trackAreaW = w - 40 - sdW - 18;
    const int tGap = 8;
    const int tw = (trackAreaW - tGap * 7) / 8;
    for (int i = 0; i < 8; ++i)
    {
        const int tx = 20 + i * (tw + tGap);
        trackSelectBtns_[static_cast<size_t>(i)].setBounds(tx + 2, encY + 8, tw - 4, 22);
        trackKnobs_[static_cast<size_t>(i)]->setBounds(tx + 2, encY + 42, tw - 4, 114);
        trackMuteBtns_[static_cast<size_t>(i)].setBounds(tx + 8, encY + 178, 26, 24);
        trackLoadBtns_[static_cast<size_t>(i)].setBounds(tx + 38, encY + 178, 38, 24);
        trackRevertBtns_[static_cast<size_t>(i)].setBounds(tx + tw - 28, encY + 178, 22, 24);
    }

    const int sdX = 20 + trackAreaW + 18;
    speedDial_->setBounds(sdX + 12, encY + 18, sdW - 24, 132);
    shiftToggleBtn_.setBounds(sdX + 14, encY + 152, sdW - 28, 24);
    dialPushBtn_.setBounds(sdX + 14, encY + 180, sdW - 28, 24);

    // Length / Page / Follow bar
    const int pageBarY = encY + encH + 12;
    lenBtns_[0].setBounds(96, pageBarY + 9, 38, 26);
    lenBtns_[1].setBounds(138, pageBarY + 9, 38, 26);
    lenBtns_[2].setBounds(180, pageBarY + 9, 38, 26);
    applyAllLenBtn_.setBounds(228, pageBarY + 9, 106, 26);

    followBtn_.setBounds(w - 118, pageBarY + 9, 88, 26);
    copyPageBtn_.setBounds(w - 220, pageBarY + 9, 94, 26);
    for (int p = 0; p < 4; ++p)
        pageBtns_[static_cast<size_t>(p)].setBounds(w - 468 + p * 60, pageBarY + 9, 56, 26);

    // Mirror Strip & Step Header
    const int mirrorHeaderY = pageBarY + 56;
    toggleVelBtn_.setBounds(w - 216, mirrorHeaderY, 96, 24);
    mirrorRect_ = { 20, mirrorHeaderY + 30, w - 40, 34 };

    // 16 Physical Step Buttons (4 beat groups of 4)
    const int padY = mirrorRect_.getBottom() + 12;
    const int groupGap = 12;
    const int padGap = 7;
    const int groupW = (w - 40 - groupGap * 3) / 4;
    const int padW = (groupW - padGap * 3) / 4;
    for (int grp = 0; grp < 4; ++grp)
    {
        const int gx = 20 + grp * (groupW + groupGap);
        for (int s = 0; s < 4; ++s)
        {
            const int idx = grp * 4 + s;
            padRects_[static_cast<size_t>(idx)] = { gx + s * (padW + padGap), padY, padW, 86 };
        }
    }

    // Per-Step Velocity Lane
    int afterPadsY = padY + 98;
    if (showVelocityLane_ && !proc_.getSequencer().isShiftActive())
    {
        const int vGap = 6;
        const int vw = (w - 64 - vGap * 15) / 16;
        for (int i = 0; i < 16; ++i)
            velRects_[static_cast<size_t>(i)] = { 32 + i * (vw + vGap), afterPadsY + 26, vw, 56 };
        afterPadsY += 108;
    }
    else
    {
        for (auto& r : velRects_) r = {};
    }

    // Running Light / MIDI Out Controls (Row 1)
    const int chaseY = afterPadsY + 12;
    chaseModeCombo_.setBounds(108, chaseY, 178, 28);
    midiChCombo_.setBounds(376, chaseY, 114, 28);
    ledOnCombo_.setBounds(568, chaseY, 62, 28);
    gateSlider_.setBounds(706, chaseY + 2, 76, 24);
    paceSlider_.setBounds(874, chaseY + 2, 62, 24);
    testSweepBtn_.setBounds(w - 134, chaseY, 114, 28);

    // v1.0.0 Encoder Mode / Transport Backend / Live MIDI Note Out (Row 2)
    const int hwRowY = chaseY + 38;
    encModeCombo_.setBounds(108, hwRowY, 146, 26);
    transportCombo_.setBounds(336, hwRowY, 186, 26);
    midiNoteOutToggle_.setBounds(544, hwRowY + 2, 130, 22);
    perLaneChToggle_.setBounds(682, hwRowY + 2, 150, 22);

    // Hardware checkboxes (Row 3)
    const int chkY = hwRowY + 36;
    autoSelectToggle_.setBounds(20, chkY, 340, 22);
    autoChToggle_.setBounds(368, chkY, 410, 22);
    beatRingToggle_.setBounds(786, chkY, 260, 22);

    // Crossfader row
    const int xfY = chkY + 38;
    for (int i = 0; i < 3; ++i)
        xfTargetBtns_[static_cast<size_t>(i)].setBounds(96 + i * 74, xfY, 70, 26);
    xfaderSlider_.setBounds(336, xfY + 1, std::max(120, w - 494), 24);

    // 8-Lane Overview Matrix Card
    const int matCardY = xfY + 54;
    matrixPageBtn_.setBounds(w - 236, matCardY + 10, 114, 26);
    matrixFullBtn_.setBounds(w - 116, matCardY + 10, 102, 26);
    matrixRect_ = { 12, matCardY + 46, w - 24, 8 * 28 + 14 };

    totalPreferredH_ = matrixRect_.getBottom() + 44;
}

void StepSequencerComponent::resized()
{
    layoutSections();
}

void StepSequencerComponent::paint(juce::Graphics& g)
{
    const auto& seq = proc_.getSequencer();
    const auto tracks = seq.getTracksSnapshot();
    const int sel = seq.getSelectedSample();
    const auto& activeTrack = tracks[static_cast<size_t>(sel)];
    const int attrIdx = seq.getSelectedAttrIndex();
    const auto activeBank = seq.getActiveBank();
    const auto& activeAttr = getKnobAttributes()[static_cast<size_t>(attrIdx)];
    const int activePage = seq.getActivePage();
    const int pageOff = activePage * 16;
    const bool shift = seq.isShiftActive();
    const bool playing = seq.isEffectivePlaying();
    const double effBpm = seq.getEffectiveBpm();
    const int currentStep = seq.getCurrentStep();
    const int sweepStep = proc_.getSweepStep();
    const auto chase = seq.getChaseSettings();
    const int heldStep = proc_.getHeldStep();
    const int w = getWidth();

    const int activeTrackStep = (playing && currentStep >= 0) ? (currentStep % activeTrack.lengthInt()) : -1;
    const int visibleLocalPlayhead = (sweepStep >= 0)
        ? sweepStep
        : ((activeTrackStep >= pageOff && activeTrackStep < pageOff + 16) ? (activeTrackStep - pageOff) : -1);
    const int prevLocalPlayhead = (chase.mode == LedChaseMode::GlowTrail && visibleLocalPlayhead >= 0)
        ? (visibleLocalPlayhead == 0 ? (sweepStep >= 0 ? -1 : 15) : visibleLocalPlayhead - 1)
        : -1;
    const bool isQuarter = playing && currentStep >= 0 && (currentStep % 4 == 0);
    const bool isDownbeat = playing && currentStep >= 0 && (currentStep % 16 == 0);

    // 1. Transport bar card
    theme::drawCard(g, { 0.0f, 0.0f, static_cast<float>(w), 56.0f }, theme::kZinc900, theme::kZinc800, 12.0f);
    const juce::Rectangle<float> stepBadge(108.0f, 11.0f, 102.0f, 34.0f);
    if (isDownbeat && pulsePhase_ > 0.1f)
        theme::drawGlowRect(g, stepBadge, theme::kAmber300, 8.0f, 5.0f, 0.35f * pulsePhase_);
    theme::drawCard(g, stepBadge, theme::kZinc950,
                    isDownbeat ? theme::kAmber300 : (isQuarter ? theme::kAmber400.withAlpha(0.65f) : theme::kZinc800),
                    8.0f);
    g.setFont(theme::monoFont(12.5f, true));
    g.setColour(isDownbeat ? theme::kAmber200 : theme::kZinc100);
    const juce::String stText = "Step " + (activeTrackStep >= 0 ? juce::String(activeTrackStep + 1).paddedLeft('0', 2) : "--") +
                                " / " + juce::String(activeTrack.lengthInt());
    g.drawText(stText, stepBadge.toNearestInt(), juce::Justification::centred, false);

    const bool isStandalone = proc_.isStandalone();
    const bool isFracBpm = std::abs(effBpm - std::round(effBpm)) > 0.05;
    const juce::String bpmText = isFracBpm ? juce::String(effBpm, 1) : juce::String(static_cast<int>(std::round(effBpm)));

    if (!isStandalone)
    {
        const juce::Rectangle<float> bpmBadge(220.0f, 11.0f, 148.0f, 34.0f);
        theme::drawCard(g, bpmBadge, theme::kZinc950, theme::kAmber400.withAlpha(0.55f), 8.0f);
        g.setFont(theme::monoFont(12.5f, true));
        g.setColour(theme::kAmber200);
        g.drawText(bpmText + " BPM", 230, 11, 82, 34, juce::Justification::centredLeft, false);
        g.setFont(theme::monoFont(9.0f, true));
        g.setColour(theme::kAmber400);
        g.drawText("HOST", 312, 11, 46, 34, juce::Justification::centredRight, false);

        g.setFont(theme::uiFont(11.5f));
        g.setColour(theme::kZinc300);
        g.drawText("Swing", 384, 16, 38, 24, juce::Justification::centredLeft, false);
        g.setFont(theme::monoFont(11.5f, true));
        g.setColour(theme::kZinc100);
        g.drawText(juce::String(seq.getSwing()) + "%", 534, 16, 34, 24, juce::Justification::centredRight, false);
    }
    else
    {
        g.setFont(theme::uiFont(11.5f));
        g.setColour(theme::kZinc300);
        g.drawText("BPM", 220, 16, 30, 24, juce::Justification::centredLeft, false);
        g.setFont(theme::monoFont(11.5f, true));
        g.setColour(theme::kZinc100);
        g.drawText(bpmText, 356, 16, 38, 24, juce::Justification::centredRight, false);

        g.setFont(theme::uiFont(11.5f));
        g.setColour(theme::kZinc300);
        g.drawText("Swing", 398, 16, 38, 24, juce::Justification::centredLeft, false);
        g.setFont(theme::monoFont(11.5f, true));
        g.setColour(theme::kZinc100);
        g.drawText(juce::String(seq.getSwing()) + "%", 546, 16, 34, 24, juce::Justification::centredRight, false);
    }

    // 2. Saved Patterns Card
    const int patY = 72;
    const int patH = 62 + savedPatRowHeight_;
    theme::drawCard(g, { 0.0f, static_cast<float>(patY), static_cast<float>(w), static_cast<float>(patH) },
                    theme::kZinc900, theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.5f, true));
    g.drawText("Saved Patterns", 16, patY + 10, 160, 20, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.0f));
    g.drawText("Saves 8 tracks, lengths, velocities, Bank 1 & 2 params, routing, BPM, swing & project title.",
               16, patY + 29, std::max(100, w - 600), 16, juce::Justification::centredLeft, true);
    if (savedPatLoadBtns_.empty())
    {
        g.setColour(theme::kZinc500);
        g.drawText("No custom patterns saved yet. Enter a pattern name and project/track title, then click Save Pattern.",
                   16, patY + 54, w - 32, 20, juce::Justification::centredLeft, true);
    }

    // 3. Main Hardware Surface Card
    const int mainY = patY + patH + 16;
    const int mainBottom = xfaderSlider_.getBottom() + 18;
    theme::drawCard(g, { 0.0f, static_cast<float>(mainY), static_cast<float>(w), static_cast<float>(mainBottom - mainY) },
                    theme::kZinc900, theme::kZinc800, 16.0f);

    const juce::String outHex = formatHexByte(protocol::midiCcStatus(chase.midiOutChannel));
    const juce::String det = proc_.getDetectedMidiInfo();
    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.5f));
    g.drawText("Transport: " + proc_.getDriverBridge().getActiveTransportName()
               + " | Out Ch " + juce::String(chase.midiOutChannel) + " (" + outHex + ")"
               + (det.isNotEmpty() ? (" | Input: " + det) : ""),
               20, mainY + 12, w - 330, 16, juce::Justification::centredLeft, true);

    const juce::String sampleTitle = "K" + juce::String(activeTrack.index + 1) + " | " +
                                     (activeTrack.customSampleName.isNotEmpty() ? activeTrack.customSampleName : activeTrack.name);
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(19.0f, true));
    g.drawText(sampleTitle, 20, mainY + 28, 220, 26, juce::Justification::centredLeft, true);

    g.setColour(heldStep >= 0 ? theme::kCyan300 : theme::kAmber400);
    g.setFont(theme::monoFont(13.0f, true));
    juce::String attrReadout;
    if (heldStep >= 0 && heldStep < 64)
        attrReadout = "HOLD STEP " + juce::String(heldStep + 1) + " | VEL " + juce::String(activeTrack.velocities[static_cast<size_t>(heldStep)]) + " (turn dial)";
    else if (shift)
        attrReadout = "SHIFT | Length " + juce::String(activeTrack.lengthInt()) + " steps | B5: Bank";
    else
        attrReadout = juce::String(activeAttr.label) + ": " + activeAttr.formatValue(activeTrack.params.getFloat(activeAttr.key));
    g.drawText(attrReadout, 240, mainY + 32, w - 550, 22, juce::Justification::centredLeft, true);

    // Selected-lane routing & export row labels
    const int laneRowY = laneMidiNoteCombo_.getY();
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(laneRowY - 6, 20.0f, static_cast<float>(w - 20));
    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.0f));
    g.drawText("MIDI Note", 20, laneRowY, 64, 26, juce::Justification::centredLeft, false);
    g.drawText("Out Bus", 198, laneRowY, 50, 26, juce::Justification::centredLeft, false);
    g.drawText("Drag to DAW / Click to Save:", std::max(340, w - 548), laneRowY, 178, 26, juce::Justification::centredRight, true);

    // Bank toggle header row
    const int bankRowY = bank1Btn_.getY();
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(bankRowY - 6, 20.0f, static_cast<float>(w - 20));
    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.0f));
    g.drawText(shift ? "SHIFT Overlay Active" : "Speed Dial Attributes", 20, bankRowY, 174, 22, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc500);
    g.drawText(shift ? "Turn CC 74 / B14-B16: length | B5: Bank | K1-K8: 0.1x fine"
                     : ("Bank " + juce::String(activeBank == KnobBank::Bank2 ? 2 : 1) + " | " + juce::String(activeAttr.description)
                        + "  (2x CC 81 / SHIFT+B5 | SHIFT+drag: 0.1x)"),
               384, bankRowY, std::max(100, w - 404), 22, juce::Justification::centredRight, true);

    // K1-K8 sample encoder card frames + live hit flash
    const int encY = trackKnobs_[0]->getY() - 42;
    const int sdW = 198;
    const int trackAreaW = w - 40 - sdW - 18;
    const int tGap = 8;
    const int tw = (trackAreaW - tGap * 7) / 8;
    for (int i = 0; i < 8; ++i)
    {
        const auto& t = tracks[static_cast<size_t>(i)];
        const bool isSel = (i == sel);
        const bool hitNow = playing && currentStep >= 0 && !t.muted && t.steps[static_cast<size_t>(currentStep % t.lengthInt())];
        const juce::Rectangle<float> card(static_cast<float>(20 + i * (tw + tGap)), static_cast<float>(encY),
                                          static_cast<float>(tw), 212.0f);
        if (hitNow && pulsePhase_ > 0.1f)
            theme::drawGlowRect(g, card, theme::kAmber300, 12.0f, 5.0f, 0.35f * pulsePhase_);
        theme::drawCard(g, card,
                        isSel ? theme::kZinc800.withAlpha(0.8f) : theme::kZinc950,
                        isSel ? theme::kAmber400 : (hitNow ? theme::kAmber400.withAlpha(0.75f) : theme::kZinc800),
                        12.0f);
        g.setColour(theme::kZinc800.withAlpha(0.8f));
        g.drawHorizontalLine(encY + 170, card.getX() + 6.0f, card.getRight() - 6.0f);
    }

    // Speed Dial column card
    const juce::Rectangle<float> sdCard(static_cast<float>(20 + trackAreaW + 18), static_cast<float>(encY),
                                        static_cast<float>(sdW), 212.0f);
    theme::drawCard(g, sdCard, shift ? theme::kCyan950.withAlpha(0.4f) : theme::kZinc950,
                    (shift || heldStep >= 0) ? theme::kCyan400 : theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc200);
    g.setFont(theme::uiFont(11.5f, true));
    const auto bankIndices = getAttributeIndicesForBank(activeBank);
    int posInBank = 0;
    for (size_t k = 0; k < bankIndices.size(); ++k)
        if (bankIndices[k] == attrIdx) posInBank = static_cast<int>(k);
    g.drawText(heldStep >= 0 ? ("Step " + juce::String(heldStep + 1) + " Velocity")
             : (shift ? ("SHIFT | " + juce::String(activeTrack.lengthInt()) + " Steps")
                      : ("Bank " + juce::String(activeBank == KnobBank::Bank2 ? 2 : 1) + " | "
                         + juce::String(posInBank + 1) + " / " + juce::String(static_cast<int>(bankIndices.size())))),
               sdCard.toNearestInt().removeFromTop(20), juce::Justification::centred, false);

    // Length / Page / Follow bar frame
    const int pageBarY = encY + 224;
    theme::drawCard(g, { 20.0f, static_cast<float>(pageBarY), static_cast<float>(w - 40), 44.0f },
                    theme::kZinc950, theme::kZinc800, 10.0f);
    g.setColour(theme::kZinc400);
    g.setFont(theme::uiFont(11.5f));
    g.drawText("K" + juce::String(sel + 1) + " Length", 32, pageBarY + 10, 62, 24, juce::Justification::centredLeft, false);
    g.drawText("Page", w - 506, pageBarY + 10, 34, 24, juce::Justification::centredRight, false);

    if (playing && activeTrackStep >= 0)
    {
        const int pp = activeTrackStep / 16;
        if (pp >= 0 && pp < 4)
        {
            const auto pb = pageBtns_[static_cast<size_t>(pp)].getBounds().toFloat();
            g.setColour(theme::kAmber300);
            g.fillRoundedRectangle(pb.getX() + 6.0f, pb.getBottom() - 3.5f, pb.getWidth() - 12.0f, 2.5f, 1.2f);
        }
    }

    // Mirror Strip Header
    const int mirrorHeaderY = pageBarY + 56;
    g.setFont(theme::uiFont(11.5f));
    g.setColour(shift ? theme::kCyan300 : theme::kZinc400);
    if (shift)
        g.drawText("SHIFT Overlay - B1-B4: Pages | B5: Bank 1/2 | B8: Follow | B14/B15/B16: Length 16 / 32 / 64",
                   20, mirrorHeaderY + 3, w - 250, 18, juce::Justification::centredLeft, true);
    else
        g.drawText("Showing steps " + juce::String(pageOff + 1) + "-" + juce::String(pageOff + 16) +
                   " of " + juce::String(activeTrack.lengthInt()) + " for K" + juce::String(sel + 1) +
                   " " + (activeTrack.customSampleName.isNotEmpty() ? activeTrack.customSampleName : activeTrack.name) +
                   "  (Hold pad + turn Speed Dial = velocity)",
                   20, mirrorHeaderY + 3, w - 250, 18, juce::Justification::centredLeft, true);

    int activeCount = 0;
    for (int i = 0; i < activeTrack.lengthInt(); ++i)
        if (activeTrack.steps[static_cast<size_t>(i)]) ++activeCount;
    g.setFont(theme::monoFont(11.5f));
    g.setColour(theme::kZinc500);
    g.drawText(juce::String(activeCount) + " active steps", w - 114, mirrorHeaderY + 3, 94, 18,
               juce::Justification::centredRight, false);

    // 16-LED Hardware Mirror Strip (CC 112-127)
    theme::drawCard(g, mirrorRect_.toFloat(), theme::kZinc950, theme::kZinc800, 10.0f);
    g.setColour(theme::kZinc400);
    g.setFont(theme::monoFont(10.5f));
    g.drawText(shift ? "Hardware LEDs (SHIFT)" : ("Hardware LEDs | Ch " + juce::String(chase.midiOutChannel)),
               mirrorRect_.getX() + 12, mirrorRect_.getY(), 158, mirrorRect_.getHeight(),
               juce::Justification::centredLeft, false);

    const float stripX = static_cast<float>(mirrorRect_.getX() + 180);
    const float stripW = static_cast<float>(mirrorRect_.getWidth() - 310);
    const float dotStep = stripW / 16.0f;
    const float dotCy = static_cast<float>(mirrorRect_.getCentreY());
    for (int i = 0; i < 16; ++i)
    {
        const juce::Point<float> c(stripX + dotStep * (static_cast<float>(i) + 0.5f), dotCy);
        if (shift)
        {
            const int lenBtn = activeTrack.stepLength == StepLength::Steps16 ? 13
                             : (activeTrack.stepLength == StepLength::Steps32 ? 14 : 15);
            const bool lit = (i == activePage) || (i == protocol::kBankToggleBtn && activeBank == KnobBank::Bank2)
                          || (i == 7 && seq.isFollowPlayhead()) || (i == lenBtn);
            const juce::Colour col = (i < 4 || i == protocol::kBankToggleBtn) ? theme::kCyan300
                                   : (i == 7 ? theme::kEmerald300 : theme::kAmber300);
            if (lit) theme::drawGlowCircle(g, c, 4.5f, col, 0.45f);
            g.setColour(lit ? col : theme::kZinc800);
            g.fillEllipse(c.x - 4.5f, c.y - 4.5f, 9.0f, 9.0f);
        }
        else
        {
            const bool isOn = activeTrack.steps[static_cast<size_t>(pageOff + i)];
            const bool isCur = (visibleLocalPlayhead == i);
            const bool isTrail = (!isCur && prevLocalPlayhead == i && !isOn && chase.mode == LedChaseMode::GlowTrail);
            const bool skip = (chase.mode == LedChaseMode::OffOnly && isOn);
            const bool activeChase = isCur && chase.mode != LedChaseMode::Off && !skip;
            const bool hwLit = activeChase ? (chase.mode == LedChaseMode::Invert ? !isOn : true) : (isOn || isTrail);

            juce::Colour col = theme::kZinc800;
            if (activeChase && hwLit)
            {
                col = isOn ? juce::Colours::white : theme::kZinc100;
                const float rr = 4.5f + (1.0f - pulsePhase_) * 7.0f;
                g.setColour((isOn ? theme::kAmber300 : theme::kZinc200).withAlpha(0.75f * pulsePhase_));
                g.drawEllipse(c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f, 1.5f);
                theme::drawGlowCircle(g, c, 4.5f, isOn ? theme::kAmber300 : theme::kZinc200, 0.65f);
            }
            else if (isTrail)
            {
                col = theme::kAmber300.withAlpha(0.65f);
                theme::drawGlowCircle(g, c, 4.5f, theme::kAmber400, 0.3f);
            }
            else if (isOn && hwLit)
            {
                col = theme::kAmber400;
                theme::drawGlowCircle(g, c, 4.5f, theme::kAmber400, 0.42f);
            }
            g.setColour(col);
            g.fillEllipse(c.x - 4.5f, c.y - 4.5f, 9.0f, 9.0f);
        }
    }
    g.setColour(theme::kZinc500);
    g.drawText((chase.beatRingPulse && playing) ? "CC 80 Beat Pulse" : ("LED ON " + juce::String(chase.ledOnValue)),
               mirrorRect_.getRight() - 122, mirrorRect_.getY(), 110, mirrorRect_.getHeight(),
               juce::Justification::centredRight, false);

    // 16 Physical Step Pads
    const int maxPages = activeTrack.lengthInt() / 16;
    for (int i = 0; i < 16; ++i)
    {
        const auto rf = padRects_[static_cast<size_t>(i)].toFloat();
        if (shift)
        {
            juce::String lbl = "B" + juce::String(i + 1);
            juce::String sub = "-";
            juce::Colour bg = theme::kZinc950, border = theme::kZinc800.withAlpha(0.6f), fg = theme::kZinc700, led = theme::kZinc800;

            if (i < 4)
            {
                lbl = "P" + juce::String(i + 1);
                sub = juce::String(i * 16 + 1) + "-" + juce::String(i * 16 + 16);
                if (i >= maxPages) { border = theme::kZinc800.withAlpha(0.35f); }
                else if (i == activePage) { bg = theme::kCyan400.withAlpha(0.24f); border = theme::kCyan300; fg = theme::kCyan200; led = theme::kCyan300; }
                else { bg = theme::kZinc900; border = theme::kCyan400.withAlpha(0.45f); fg = theme::kCyan300; led = theme::kCyan400.withAlpha(0.4f); }
            }
            else if (i == protocol::kBankToggleBtn)
            {
                const bool isB2 = (activeBank == KnobBank::Bank2);
                lbl = "BNK";
                sub = isB2 ? "B2" : "B1";
                bg = isB2 ? theme::kCyan400.withAlpha(0.26f) : theme::kZinc900;
                border = isB2 ? theme::kCyan300 : theme::kCyan400.withAlpha(0.55f);
                fg = isB2 ? theme::kCyan200 : theme::kCyan300;
                led = isB2 ? theme::kCyan300 : theme::kAmber400;
            }
            else if (i == 7)
            {
                lbl = "FLW";
                sub = seq.isFollowPlayhead() ? "ON" : "OFF";
                bg = seq.isFollowPlayhead() ? theme::kEmerald400.withAlpha(0.2f) : theme::kZinc900;
                border = seq.isFollowPlayhead() ? theme::kEmerald400 : theme::kZinc700;
                fg = seq.isFollowPlayhead() ? theme::kEmerald200 : theme::kZinc300;
                led = seq.isFollowPlayhead() ? theme::kEmerald400 : theme::kZinc700;
            }
            else if (i >= 13)
            {
                const int lv = (i == 13) ? 16 : (i == 14 ? 32 : 64);
                const bool actL = (activeTrack.lengthInt() == lv);
                lbl = juce::String(lv);
                sub = "STEPS";
                bg = actL ? theme::kAmber400.withAlpha(0.25f) : theme::kZinc900;
                border = actL ? theme::kAmber300 : theme::kAmber500.withAlpha(0.45f);
                fg = actL ? theme::kAmber100 : theme::kAmber300;
                led = actL ? theme::kAmber300 : theme::kAmber800;
            }
            theme::drawCard(g, rf, bg, border, 11.0f);
            g.setColour(led);
            g.fillRoundedRectangle(rf.getCentreX() - 13.0f, rf.getY() + 9.0f, 26.0f, 5.5f, 2.75f);
            g.setColour(fg);
            g.setFont(theme::monoFont(14.0f, true));
            g.drawText(lbl, rf.toNearestInt(), juce::Justification::centred, false);
            g.setFont(theme::monoFont(9.0f));
            g.drawText(sub, static_cast<int>(rf.getX()), static_cast<int>(rf.getBottom() - 20),
                       static_cast<int>(rf.getWidth()), 14, juce::Justification::centred, false);
            continue;
        }

        const int globalIdx = pageOff + i;
        const bool isOn = activeTrack.steps[static_cast<size_t>(globalIdx)];
        const bool isHeld = (heldStep == globalIdx);
        const int vel = activeTrack.velocities[static_cast<size_t>(globalIdx)];
        const bool isCur = (visibleLocalPlayhead == i);
        const bool isTrail = (!isCur && prevLocalPlayhead == i && chase.mode == LedChaseMode::GlowTrail);
        const bool skip = (chase.mode == LedChaseMode::OffOnly && isOn);
        const bool showChase = isCur && chase.mode != LedChaseMode::Off && !skip;

        juce::Colour bg = theme::kZinc950, border = theme::kZinc800, fg = theme::kZinc500, led = theme::kZinc800;
        if (isHeld)
        {
            bg = theme::kCyan400.withAlpha(0.28f); border = theme::kCyan300; fg = theme::kCyan200; led = theme::kCyan300;
            theme::drawGlowRect(g, rf, theme::kCyan300, 11.0f, 5.0f, 0.45f);
        }
        else if (isOn && showChase)
        {
            if (chase.mode == LedChaseMode::Invert)
            {
                bg = theme::kZinc900; border = juce::Colours::white; fg = theme::kZinc100; led = theme::kZinc500;
            }
            else
            {
                bg = theme::kAmber300; border = juce::Colours::white; fg = theme::kZinc950; led = juce::Colours::white;
                theme::drawGlowRect(g, rf, theme::kAmber300, 11.0f, 6.0f, 0.55f);
            }
        }
        else if (isOn)
        {
            bg = isTrail ? theme::kAmber400.withAlpha(0.3f) : theme::kAmber500.withAlpha(0.2f);
            border = isTrail ? theme::kAmber300 : theme::kAmber400;
            fg = theme::kAmber100;
            led = isTrail ? theme::kAmber200 : theme::kAmber400;
            theme::drawGlowRect(g, rf, theme::kAmber500, 11.0f, 4.0f, isTrail ? 0.35f : 0.2f);
        }
        else if (showChase)
        {
            bg = theme::kZinc700; border = theme::kZinc100; fg = juce::Colours::white; led = juce::Colours::white;
            theme::drawGlowRect(g, rf, theme::kZinc200, 11.0f, 5.0f, 0.42f);
        }
        else if (isTrail)
        {
            bg = theme::kAmber500.withAlpha(0.11f); border = theme::kAmber400.withAlpha(0.5f); fg = theme::kAmber200; led = theme::kAmber300.withAlpha(0.75f);
        }

        const float scaleBump = showChase ? (1.0f + 0.035f * pulsePhase_) : 1.0f;
        const auto drawnRf = showChase ? rf.withSizeKeepingCentre(rf.getWidth() * scaleBump, rf.getHeight() * scaleBump) : rf;
        if (showChase && pulsePhase_ > 0.05f)
        {
            const float exp = (1.0f - pulsePhase_) * 7.0f;
            g.setColour((isOn ? theme::kAmber200 : theme::kZinc200).withAlpha(0.85f * pulsePhase_));
            g.drawRoundedRectangle(rf.expanded(exp), 12.0f, 2.0f);
        }

        theme::drawCard(g, drawnRf, bg, border, 11.0f, (showChase || isHeld) ? 1.6f : 1.0f);

        const float lw = showChase ? (28.0f + 4.0f * pulsePhase_) : 28.0f;
        const juce::Rectangle<float> ledBar(drawnRf.getCentreX() - lw * 0.5f, drawnRf.getY() + 8.5f, lw, 5.5f);
        if (isOn || showChase || isHeld)
            theme::drawGlowRect(g, ledBar, led, 3.0f, 3.0f, 0.45f);
        g.setColour(led);
        g.fillRoundedRectangle(ledBar, 2.75f);

        g.setColour(fg);
        g.setFont(theme::monoFont(14.0f, true));
        g.drawText(juce::String(globalIdx + 1), static_cast<int>(drawnRf.getX()), static_cast<int>(drawnRf.getY() + 24),
                   static_cast<int>(drawnRf.getWidth()), 18, juce::Justification::centred, false);
        if (isOn || isHeld)
        {
            g.setFont(theme::monoFont(10.0f));
            g.setColour(fg.withAlpha(0.85f));
            g.drawText(juce::String(vel), static_cast<int>(drawnRf.getX()), static_cast<int>(drawnRf.getY() + 42),
                       static_cast<int>(drawnRf.getWidth()), 14, juce::Justification::centred, false);
        }

        const juce::Rectangle<float> barTrack(drawnRf.getX() + 7.0f, drawnRf.getBottom() - 23.0f, drawnRf.getWidth() - 14.0f, 4.0f);
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(barTrack, 2.0f);
        g.setColour(isHeld ? theme::kCyan300 : ((isOn && showChase) ? theme::kZinc950.withAlpha(0.7f) : (isOn ? theme::kAmber400 : (showChase ? theme::kZinc100 : theme::kZinc700))));
        g.fillRoundedRectangle(barTrack.withWidth(barTrack.getWidth() * (vel / 127.0f)), 2.0f);

        g.setFont(theme::monoFont(8.8f));
        g.setColour(fg.withAlpha((i % 4 == 0) ? 0.92f : 0.65f));
        const juce::String cap = (i % 4 == 0)
            ? ("Bar " + juce::String(activePage + 1) + "." + juce::String(i / 4 + 1))
            : ("CC " + juce::String(protocol::kButtonInBase + i));
        g.drawText(cap, static_cast<int>(drawnRf.getX()), static_cast<int>(drawnRf.getBottom() - 15),
                   static_cast<int>(drawnRf.getWidth()), 12, juce::Justification::centred, false);
    }

    // Per-Step Velocity Lane
    if (showVelocityLane_ && !shift && !velRects_[0].isEmpty())
    {
        const int vy = velRects_[0].getY() - 26;
        theme::drawCard(g, { 20.0f, static_cast<float>(vy), static_cast<float>(w - 40), 102.0f },
                        theme::kZinc950, theme::kZinc800, 10.0f);
        g.setColour(theme::kZinc400);
        g.setFont(theme::uiFont(11.0f));
        g.drawText("Per-Step Velocity | Steps " + juce::String(pageOff + 1) + "-" + juce::String(pageOff + 16) + " (drag bars or hold step + turn dial, 12-127)",
                   32, vy + 5, 480, 16, juce::Justification::centredLeft, false);

        for (int i = 0; i < 16; ++i)
        {
            const auto vr = velRects_[static_cast<size_t>(i)].toFloat();
            const int globalIdx = pageOff + i;
            const bool isOn = activeTrack.steps[static_cast<size_t>(globalIdx)];
            const bool isCur = (visibleLocalPlayhead == i);
            const int vel = activeTrack.velocities[static_cast<size_t>(globalIdx)];
            const float pct = juce::jlimit(0.09f, 1.0f, vel / 127.0f);

            theme::drawCard(g, vr, theme::kZinc900,
                            isCur ? (isOn ? theme::kAmber200 : theme::kZinc400) : theme::kZinc800, 5.0f);
            const float fillH = vr.getHeight() * pct;
            g.setColour((isCur && isOn) ? theme::kAmber200 : (isOn ? theme::kAmber500 : (isCur ? theme::kZinc500 : theme::kZinc700.withAlpha(0.75f))));
            g.fillRoundedRectangle(vr.getX() + 1.0f, vr.getBottom() - fillH, vr.getWidth() - 2.0f, fillH, 4.0f);

            g.setFont(theme::monoFont(8.8f, isCur));
            g.setColour(isCur ? juce::Colours::white : theme::kZinc300);
            g.drawText(juce::String(vel), static_cast<int>(vr.getX()), static_cast<int>(vr.getY() + 2),
                       static_cast<int>(vr.getWidth()), 12, juce::Justification::centred, false);

            g.setColour(isCur ? theme::kAmber300 : theme::kZinc500);
            g.drawText(juce::String(globalIdx + 1), static_cast<int>(vr.getX()), static_cast<int>(vr.getBottom() + 2),
                       static_cast<int>(vr.getWidth()), 12, juce::Justification::centred, false);
        }
    }

    // Running Light / MIDI Out controls labels (Row 1)
    const int chaseY = chaseModeCombo_.getY();
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(chaseY - 12, 20.0f, static_cast<float>(w - 20));
    g.setColour(theme::kZinc300);
    g.setFont(theme::uiFont(11.5f));
    g.drawText("Running Light", 20, chaseY, 84, 28, juce::Justification::centredLeft, false);
    g.drawText("MIDI Out Ch", 296, chaseY, 76, 28, juce::Justification::centredLeft, false);
    g.drawText("LED ON Val", 498, chaseY, 66, 28, juce::Justification::centredLeft, false);
    g.drawText("Blink Gate", 640, chaseY, 62, 28, juce::Justification::centredLeft, false);
    g.drawText("USB Pace", 814, chaseY, 56, 28, juce::Justification::centredLeft, false);

    g.setFont(theme::monoFont(11.0f, true));
    g.setColour(theme::kZinc100);
    g.drawText(juce::String(chase.gatePercent) + "%", 784, chaseY, 32, 28, juce::Justification::centredLeft, false);
    g.drawText(juce::String(chase.paceMs) + "ms", 938, chaseY, 34, 28, juce::Justification::centredLeft, false);

    // v1.0.0 Encoder / Transport / Live MIDI Note Out labels (Row 2)
    const int hwRowY = encModeCombo_.getY();
    g.setColour(theme::kZinc300);
    g.setFont(theme::uiFont(11.5f));
    g.drawText("Encoder", 20, hwRowY, 82, 26, juce::Justification::centredLeft, false);
    g.drawText("Transport", 268, hwRowY, 64, 26, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc500);
    g.setFont(theme::monoFont(10.0f));
    g.drawText("Multi-Out: Main + K1-K8 + FX", w - 230, hwRowY, 210, 26, juce::Justification::centredRight, false);

    // Crossfader row labels
    const int xfY = xfaderSlider_.getY() - 1;
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(xfY - 12, 20.0f, static_cast<float>(w - 20));
    g.setColour(theme::kZinc300);
    g.setFont(theme::uiFont(11.5f, true));
    g.drawText("Crossfader", 20, xfY, 70, 26, juce::Justification::centredLeft, false);
    g.setFont(theme::monoFont(11.0f));
    g.setColour(theme::kZinc400);
    g.drawText("seq [72, 73] | " + juce::String(seq.getXfaderValue()) + " / 255",
               w - 152, xfY, 134, 26, juce::Justification::centredRight, false);

    // 4. Full 8-Lane Overview Matrix Card
    int maxLoop = 16;
    for (const auto& t : tracks) maxLoop = std::max(maxLoop, t.lengthInt());
    const int lcmLoop = computeTracksLoopSteps(tracks);
    const int matCardY = matrixRect_.getY() - 46;
    const int matCardH = matrixRect_.getHeight() + 56;
    theme::drawCard(g, { 0.0f, static_cast<float>(matCardY), static_cast<float>(w), static_cast<float>(matCardH) },
                    theme::kZinc900, theme::kZinc800, 12.0f);
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(matCardY + 42, 0.0f, static_cast<float>(w));
    g.setColour(theme::kZinc100);
    g.setFont(theme::uiFont(13.5f, true));
    g.drawText("All 8 Sample Lanes", 16, matCardY + 10, 160, 24, juce::Justification::centredLeft, false);
    g.setColour(theme::kZinc500);
    g.setFont(theme::monoFont(11.0f));
    g.drawText("Max: " + juce::String(maxLoop) + " | LCM Loop: " + juce::String(lcmLoop) + " steps",
               168, matCardY + 10, 260, 24, juce::Justification::centredLeft, false);

    const int colCount = matrixFullView_ ? maxLoop : 16;
    const int startIdx = matrixFullView_ ? 0 : pageOff;
    const int labelColW = 196;
    const int gridX = matrixRect_.getX() + labelColW + 6;
    const float cellW = static_cast<float>(matrixRect_.getWidth() - labelColW - 12) / static_cast<float>(colCount);
    const int rowH = 28;

    for (int ti = 0; ti < 8; ++ti)
    {
        const auto& t = tracks[static_cast<size_t>(ti)];
        const bool isSel = (ti == sel);
        const int ry = matrixRect_.getY() + ti * rowH + 4;
        if (isSel)
        {
            g.setColour(theme::kZinc800.withAlpha(0.75f));
            g.fillRoundedRectangle(static_cast<float>(matrixRect_.getX() + 2), static_cast<float>(ry),
                                   static_cast<float>(matrixRect_.getWidth() - 4), static_cast<float>(rowH - 2), 6.0f);
        }

        const juce::String tLbl = "K" + juce::String(ti + 1) + " | " +
                                  (t.customSampleName.isNotEmpty() ? t.customSampleName.upToLastOccurrenceOf(".", false, false) : t.name);
        g.setFont(theme::uiFont(11.5f, isSel));
        g.setColour(isSel ? theme::kAmber200 : (t.muted ? theme::kZinc500 : theme::kZinc300));
        g.drawText(tLbl, matrixRect_.getX() + 10, ry, labelColW - 62, rowH - 2, juce::Justification::centredLeft, true);
        g.setFont(theme::monoFont(9.0f));
        g.setColour(theme::kZinc500);
        const juce::String routeTag = t.outputRoute == OutputRoute::Aux ? "A" : (t.outputRoute == OutputRoute::Both ? "B" : "M");
        g.drawText(routeTag + " " + juce::String(t.lengthInt()) + "st",
                   matrixRect_.getX() + labelColW - 52, ry, 50, rowH - 2,
                   juce::Justification::centredRight, false);

        const int tLocal = (playing && currentStep >= 0) ? (currentStep % t.lengthInt()) : -1;
        for (int c = 0; c < colCount; ++c)
        {
            const int gIdx = startIdx + c;
            const bool inB = (gIdx < t.lengthInt());
            const bool isOn = inB && t.steps[static_cast<size_t>(gIdx)];
            const bool isCur = inB && (tLocal == gIdx);
            const float sep = (c > 0 && (c % 4 == 0)) ? 1.5f : 0.0f;
            const juce::Rectangle<float> cell(static_cast<float>(gridX) + static_cast<float>(c) * cellW + sep,
                                              static_cast<float>(ry + 2),
                                              std::max(2.0f, cellW - 2.5f - sep),
                                              static_cast<float>(rowH - 6));

            if (!inB)
            {
                g.setColour(theme::kZinc950.withAlpha(0.45f));
                g.fillRoundedRectangle(cell, 3.0f);
            }
            else if (isOn && isCur)
            {
                theme::drawGlowRect(g, cell, theme::kAmber200, 3.0f, 4.0f, 0.55f);
                g.setColour(theme::kAmber200);
                g.fillRoundedRectangle(cell, 3.0f);
                g.setColour(juce::Colours::white);
                g.drawRoundedRectangle(cell, 3.0f, 1.0f);
            }
            else if (isOn)
            {
                g.setColour(t.muted ? theme::kZinc700 : theme::kZinc900);
                g.fillRoundedRectangle(cell, 3.0f);
                const float vp = juce::jlimit(0.25f, 1.0f, t.velocities[static_cast<size_t>(gIdx)] / 127.0f);
                g.setColour(t.muted ? theme::kZinc500 : theme::kAmber500.withAlpha(0.85f));
                g.fillRoundedRectangle(cell.getX(), cell.getBottom() - cell.getHeight() * vp,
                                       cell.getWidth(), cell.getHeight() * vp, 2.5f);
                if (!t.muted)
                {
                    g.setColour(theme::kAmber500.withAlpha(0.55f));
                    g.drawRoundedRectangle(cell, 3.0f, 1.0f);
                }
            }
            else if (isCur)
            {
                g.setColour(theme::kZinc500);
                g.fillRoundedRectangle(cell, 3.0f);
                g.setColour(theme::kZinc200);
                g.drawRoundedRectangle(cell, 3.0f, 1.0f);
            }
            else
            {
                g.setColour((gIdx % 4 == 0) ? theme::kZinc800 : theme::kZinc950);
                g.fillRoundedRectangle(cell, 3.0f);
                if (gIdx % 4 != 0)
                {
                    g.setColour(theme::kZinc800.withAlpha(0.75f));
                    g.drawRoundedRectangle(cell, 3.0f, 0.8f);
                }
            }
        }
    }

    // 5. Hardware MIDI Map Footer Reference
    g.setFont(theme::monoFont(10.0f));
    g.setColour(theme::kZinc500);
    g.drawText("Out Ch " + juce::String(chase.midiOutChannel) + " (" + outHex +
               ")  K1-K8: CC 64-71  B1-B16: CC 112-127  Dial: CC 74/80  Tap CC 81: Play | 2x CC 81 / SHIFT+B5: Bank 1/2 | Hold Step+Dial: Velocity | SHIFT+K1-K8: 0.1x Fine",
               4, matrixRect_.getBottom() + 18, w - 8, 18, juce::Justification::centredLeft, true);
}

void StepSequencerComponent::handleStepPress(int localIdx)
{
    auto& seq = proc_.getSequencer();
    const int sel = seq.getSelectedSample();
    if (seq.isShiftActive())
    {
        if (localIdx < 4) proc_.handleSelectPage(localIdx);
        else if (localIdx == protocol::kBankToggleBtn) { proc_.handleToggleBank(); refresh(true); return; }
        else if (localIdx == 7) proc_.handleToggleFollowPlayhead();
        else if (localIdx == 13) proc_.handleSetTrackLength(sel, StepLength::Steps16);
        else if (localIdx == 14) proc_.handleSetTrackLength(sel, StepLength::Steps32);
        else if (localIdx == 15) proc_.handleSetTrackLength(sel, StepLength::Steps64);
    }
    else
    {
        const int globalIdx = seq.getActivePage() * 16 + localIdx;
        heldPadGlobal_ = globalIdx;
        proc_.handleStepHoldStart(globalIdx);
        proc_.handleStepToggle(sel, globalIdx);
    }
    refresh();
}

void StepSequencerComponent::updateVelocityAtPoint(juce::Point<int> pt)
{
    if (draggingVelStep_ < 0 || draggingVelStep_ >= 16) return;
    const auto r = velRects_[static_cast<size_t>(draggingVelStep_)];
    const float ratio = 1.0f - static_cast<float>(pt.y - r.getY()) / static_cast<float>(std::max(1, r.getHeight()));
    const int vel = juce::jlimit(protocol::kMinVelocity, protocol::kMaxVelocity,
                                 static_cast<int>(std::round(ratio * 127.0f)));
    auto& seq = proc_.getSequencer();
    seq.setStepVelocity(seq.getSelectedSample(), seq.getActivePage() * 16 + draggingVelStep_, vel);
    repaint();
}

void StepSequencerComponent::handleMatrixClick(juce::Point<int> pt)
{
    const auto tracks = proc_.getSequencer().getTracksSnapshot();
    const int ti = (pt.y - (matrixRect_.getY() + 4)) / 28;
    if (ti < 0 || ti >= 8) return;

    const int labelColW = 196;
    const int gridX = matrixRect_.getX() + labelColW + 6;
    if (pt.x < gridX)
    {
        proc_.handleSelectSample(ti, true);
        refresh();
        return;
    }

    int maxLoop = 16;
    for (const auto& t : tracks) maxLoop = std::max(maxLoop, t.lengthInt());
    const int colCount = matrixFullView_ ? maxLoop : 16;
    const int startIdx = matrixFullView_ ? 0 : proc_.getSequencer().getActivePage() * 16;
    const float cellW = static_cast<float>(matrixRect_.getWidth() - labelColW - 12) / static_cast<float>(colCount);
    const int c = static_cast<int>((pt.x - gridX) / cellW);
    if (c >= 0 && c < colCount)
    {
        const int gIdx = startIdx + c;
        if (gIdx < tracks[static_cast<size_t>(ti)].lengthInt())
        {
            proc_.handleStepToggle(ti, gIdx);
            refresh();
        }
    }
}

void StepSequencerComponent::mouseDown(const juce::MouseEvent& e)
{
    const auto pt = e.getPosition();

    for (int i = 0; i < 16; ++i)
    {
        if (padRects_[static_cast<size_t>(i)].contains(pt))
        {
            handleStepPress(i);
            return;
        }
    }

    if (showVelocityLane_ && !proc_.getSequencer().isShiftActive())
    {
        for (int i = 0; i < 16; ++i)
        {
            if (velRects_[static_cast<size_t>(i)].contains(pt))
            {
                draggingVelStep_ = i;
                updateVelocityAtPoint(pt);
                return;
            }
        }
    }

    if (matrixRect_.contains(pt))
        handleMatrixClick(pt);
}

void StepSequencerComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (draggingVelStep_ >= 0)
        updateVelocityAtPoint(e.getPosition());
}

void StepSequencerComponent::mouseUp(const juce::MouseEvent&)
{
    if (heldPadGlobal_ >= 0)
    {
        proc_.handleStepHoldEnd(heldPadGlobal_);
        heldPadGlobal_ = -1;
        refresh();
    }
    draggingVelStep_ = -1;
}

void StepSequencerComponent::mouseMove(const juce::MouseEvent& e)
{
    const auto pt = e.getPosition();
    const auto& seq = proc_.getSequencer();
    const int pageOff = seq.getActivePage() * 16;
    const bool shift = seq.isShiftActive();

    for (int i = 0; i < 16; ++i)
    {
        if (padRects_[static_cast<size_t>(i)].contains(pt))
        {
            juce::String tip;
            if (shift)
            {
                if (i < 4) tip = "SHIFT + B" + juce::String(i + 1) + " (CC " + juce::String(112 + i) + "): Jump to Page " + juce::String(i + 1) + ".";
                else if (i == protocol::kBankToggleBtn) tip = "SHIFT + B5 (CC 116): Toggle Speed Dial Bank 1 (VOL..DLY) <-> Bank 2 (PAN, RES, DRV, STR).";
                else if (i == 7) tip = "SHIFT + B8 (CC 119): Toggle Follow Playhead auto page flip.";
                else if (i == 13) tip = "SHIFT + B14 (CC 125): Set selected lane length to 16 steps.";
                else if (i == 14) tip = "SHIFT + B15 (CC 126): Set selected lane length to 32 steps.";
                else if (i == 15) tip = "SHIFT + B16 (CC 127): Set selected lane length to 64 steps.";
                else tip = "B" + juce::String(i + 1) + " (CC " + juce::String(112 + i) + "): Unassigned in SHIFT mode.";
            }
            else
            {
                tip = "Step " + juce::String(pageOff + i + 1) + " / Nocturn B" + juce::String(i + 1)
                    + " (CC " + juce::String(112 + i) + "): Click to toggle step. Hold and turn Speed Dial to set velocity (12-127).";
            }
            setTooltip(tip);
            return;
        }
    }

    if (showVelocityLane_ && !shift)
    {
        for (int i = 0; i < 16; ++i)
        {
            if (velRects_[static_cast<size_t>(i)].contains(pt))
            {
                const int vel = seq.getTrackSnapshot(seq.getSelectedSample()).velocities[static_cast<size_t>(pageOff + i)];
                setTooltip("Step " + juce::String(pageOff + i + 1) + " Velocity (" + juce::String(vel) + "): Drag up/down to set hit strength (12-127).");
                return;
            }
        }
    }

    if (mirrorRect_.contains(pt))
    {
        setTooltip("Nocturn 16-LED Mirror Strip (CC 112-127): shows the live hardware LED state and running light.");
        return;
    }

    if (matrixRect_.contains(pt))
    {
        setTooltip("8-Lane Overview Matrix: click a track name on the left to select/audition, or click any step cell to toggle it. Route badge: M=Main, A=Aux, B=Both.");
        return;
    }

    setTooltip({});
}

void StepSequencerComponent::mouseExit(const juce::MouseEvent&)
{
    setTooltip({});
}

} // namespace nocturn
