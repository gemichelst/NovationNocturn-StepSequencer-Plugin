#include "PluginEditor.h"
#include "UI/Theme.h"

namespace nocturn
{

NovationNocturnEditor::NovationNocturnEditor(NovationNocturnProcessor& p)
    : AudioProcessorEditor(&p),
      proc_(p),
      sequencerComp_(p),
      hardwareComp_(p),
      signalMonitor_(p),
      configComp_(p),
      daemonComp_(p),
      helpComp_(p)
{
    setLookAndFeel(&lnf_);
    setResizable(true, true);
    setResizeLimits(960, 640, 1920, 1400);
    setSize(1240, 820);
    setWantsKeyboardFocus(true);

    // Brand button
    brandBtn_.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    brandBtn_.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    brandBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc100);
    brandBtn_.setTooltip("About NOCTURN.sequencer - developer info & links.");
    brandBtn_.onClick = [this]()
    {
        aboutModal_.setBounds(getLocalBounds());
        aboutModal_.setVisible(true);
        aboutModal_.toFront(true);
    };
    addAndMakeVisible(brandBtn_);

    // Nav tabs
    const char* navLabels[5] = { "Sequencer", "Controller", "Config", "Daemon", "Help" };
    const char* navTips[5] = {
        "Step Sequencer: 16/32/64-step polymetric drum machine synced to your DAW host.",
        "Virtual Controller: test knobs, touch sensors, buttons, Speed Dial, and crossfader.",
        "Config & Mappings: edit nocturn-midi.json / OSC mappings and inspect expanded controls.",
        "LaunchDaemon: generate macOS plist and startup wrapper for autocrap.",
        "Help: interactive Novation Nocturn outline, control guide, and DAW MIDI setup notes."
    };
    for (int i = 0; i < 5; ++i)
    {
        auto& b = navBtns_[static_cast<size_t>(i)];
        b.setButtonText(navLabels[i]);
        b.setTooltip(navTips[i]);
        b.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        b.onClick = [this, i]() { selectTab(static_cast<ActiveTab>(i)); };
        addAndMakeVisible(b);
    }

    // MIDI Connect / Port Selector
    connectMidiBtn_.setColour(juce::TextButton::buttonColourId, theme::kZinc900);
    connectMidiBtn_.setColour(juce::ComboBox::outlineColourId, theme::kZinc700);
    connectMidiBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc100);
    connectMidiBtn_.onClick = [this]()
    {
        proc_.connectPreferredMidi();
        refreshHeader();
    };
    addAndMakeVisible(connectMidiBtn_);

    midiPortCombo_.setColour(juce::ComboBox::backgroundColourId, theme::kZinc900);
    midiPortCombo_.setColour(juce::ComboBox::outlineColourId, theme::kAmber400.withAlpha(0.55f));
    midiPortCombo_.setColour(juce::ComboBox::textColourId, theme::kAmber200);
    midiPortCombo_.onChange = [this]()
    {
        const int idx = midiPortCombo_.getSelectedId() - 1;
        if (idx >= 0)
        {
            proc_.getDriverBridge().selectMidiOutputByIndex(idx);
            proc_.syncHardwareLeds(true);
        }
    };
    addAndMakeVisible(midiPortCombo_);

    dismissNoticeBtn_.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    dismissNoticeBtn_.setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    dismissNoticeBtn_.setColour(juce::TextButton::textColourOffId, theme::kZinc400);
    dismissNoticeBtn_.onClick = [this]() { proc_.clearMidiNotice(); resized(); repaint(); };
    addAndMakeVisible(dismissNoticeBtn_);

    connectMidiBtn_.setTooltip("Connect directly to the Novation Nocturn / autocrap MIDI port. Keep Nocturn DISABLED in your DAW MIDI settings.");
    midiPortCombo_.setTooltip("Select the MIDI output port used for bidirectional Nocturn LED feedback.");
    content_.addAndMakeVisible(sequencerComp_);
    content_.addAndMakeVisible(hardwareComp_);
    content_.addAndMakeVisible(signalMonitor_);
    content_.addAndMakeVisible(configComp_);
    content_.addAndMakeVisible(daemonComp_);
    content_.addAndMakeVisible(helpComp_);
    viewport_.setViewedComponent(&content_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);

    aboutModal_.onClose = [this]() { aboutModal_.setVisible(false); };
    addChildComponent(aboutModal_);

    selectTab(proc_.getActiveTab());
    refreshHeader();
    startTimerHz(30);
}

NovationNocturnEditor::~NovationNocturnEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void NovationNocturnEditor::selectTab(ActiveTab tab)
{
    proc_.setActiveTab(tab);
    sequencerComp_.setVisible(tab == ActiveTab::Sequencer);
    hardwareComp_.setVisible(tab == ActiveTab::Controller);
    signalMonitor_.setVisible(tab == ActiveTab::Sequencer || tab == ActiveTab::Controller);
    configComp_.setVisible(tab == ActiveTab::Config);
    daemonComp_.setVisible(tab == ActiveTab::Daemon);
    helpComp_.setVisible(tab == ActiveTab::Help);

    for (int i = 0; i < 5; ++i)
    {
        const bool active = (static_cast<int>(tab) == i);
        navBtns_[static_cast<size_t>(i)].setColour(juce::TextButton::textColourOffId,
                                                    active ? theme::kZinc100 : theme::kZinc400);
    }

    if (tab == ActiveTab::Sequencer) sequencerComp_.refresh(true);
    if (tab == ActiveTab::Controller) hardwareComp_.refresh();
    if (tab == ActiveTab::Config) configComp_.refresh();
    if (tab == ActiveTab::Daemon) daemonComp_.refresh();
    if (tab == ActiveTab::Help) helpComp_.repaint();
    signalMonitor_.refresh();
    resized();
    repaint();
}

void NovationNocturnEditor::refreshHeader()
{
    const auto outNames = proc_.getDriverBridge().getMidiOutputNames();
    const bool hasConnected = proc_.getDriverBridge().hasMidiOutput() && !outNames.isEmpty();

    connectMidiBtn_.setVisible(!hasConnected);
    midiPortCombo_.setVisible(hasConnected);
    if (hasConnected)
    {
        midiPortCombo_.clear(juce::dontSendNotification);
        for (int i = 0; i < outNames.size(); ++i)
            midiPortCombo_.addItem(outNames[i], i + 1);
        const int sel = proc_.getDriverBridge().getSelectedOutputIndex();
        midiPortCombo_.setSelectedId(sel >= 0 ? sel + 1 : 1, juce::dontSendNotification);
    }
}

void NovationNocturnEditor::timerCallback()
{
    const auto tab = proc_.getActiveTab();
    if (tab == ActiveTab::Sequencer)
    {
        sequencerComp_.refresh(false);
    }
    else if (tab == ActiveTab::Controller)
    {
        hardwareComp_.refresh();
    }

    // Throttle signal monitor redraws (~10Hz) like src/App.tsx
    if ((++lastTickCounter_ % 3) == 0)
    {
        if (tab == ActiveTab::Sequencer || tab == ActiveTab::Controller)
            signalMonitor_.refresh();
        refreshHeader();
    }

    const bool hasNotice = proc_.getMidiNotice().isNotEmpty();
    dismissNoticeBtn_.setVisible(hasNotice);
}

bool NovationNocturnEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
    {
        proc_.handleTogglePlayRequest();
        sequencerComp_.refresh(false);
        return true;
    }
    return false;
}

void NovationNocturnEditor::paint(juce::Graphics& g)
{
    g.fillAll(theme::kZinc950);

    // Three-zone top header bar (h=60)
    g.setColour(theme::kZinc950);
    g.fillRect(0, 0, getWidth(), 60);
    g.setColour(theme::kZinc800);
    g.drawHorizontalLine(60, 0.0f, static_cast<float>(getWidth()));

    // Amber slider accent icon next to brand
    g.setColour(theme::kAmber400);
    g.fillRoundedRectangle(18.0f, 22.0f, 2.5f, 16.0f, 1.2f);
    g.fillRoundedRectangle(23.0f, 26.0f, 2.5f, 12.0f, 1.2f);
    g.fillRoundedRectangle(28.0f, 19.0f, 2.5f, 19.0f, 1.2f);

    // Version badge right after NOCTURN.sequencer title in top bar
    g.setColour(theme::kAmber300);
    g.setFont(theme::monoFont(11.0f, true));
    g.drawText("v" NOCTURN_APP_VERSION, brandBtn_.getRight() + 2, 14, 72, 32,
               juce::Justification::centredLeft, false);

    // Active tab amber bottom indicator
    const int activeIdx = static_cast<int>(proc_.getActiveTab());
    const auto nb = navBtns_[static_cast<size_t>(activeIdx)].getBounds().toFloat();
    g.setColour(theme::kAmber400);
    g.fillRoundedRectangle(nb.getX() + 6.0f, 57.5f, nb.getWidth() - 12.0f, 2.5f, 1.2f);

    // Optional MIDI notice banner
    const auto notice = proc_.getMidiNotice();
    if (notice.isNotEmpty())
    {
        const juce::Rectangle<float> nbRect(20.0f, 68.0f, static_cast<float>(getWidth() - 40), 34.0f);
        theme::drawCard(g, nbRect, theme::kZinc900, theme::kZinc700, 8.0f);
        g.setColour(theme::kZinc200);
        g.setFont(theme::uiFont(11.5f));
        g.drawText(notice, 34, 68, getWidth() - 130, 34, juce::Justification::centredLeft, true);
    }

    // Quiet Version Footer (h=32)
    const int fy = getHeight() - 32;
    g.setColour(theme::kZinc900);
    g.drawHorizontalLine(fy, 0.0f, static_cast<float>(getWidth()));
    g.setColour(theme::kZinc500);
    g.setFont(theme::uiFont(11.0f));
    g.drawText(juce::String("NOCTURN.sequencer | v" NOCTURN_APP_VERSION)
               + (proc_.isStandalone() ? " (Standalone)" : " (VST3 / AU)"),
               20, fy, 420, 32, juce::Justification::centredLeft, false);
    g.drawText("Spacebar to play/stop | Hold CC 81: SHIFT | 2x CC 81: Bank 2 | MIDI Ch " +
               juce::String(proc_.getSequencer().getChaseSettings().midiOutChannel),
               getWidth() - 500, fy, 480, 32, juce::Justification::centredRight, false);
}

void NovationNocturnEditor::resized()
{
    const int w = getWidth();

    // Header controls (brand + version on left, centered nav with overlap guard)
    brandBtn_.setBounds(34, 14, 152, 32);
    const int brandZoneEnd = brandBtn_.getRight() + 74;

    const int navItemW = 78;
    const int navGap = 4;
    const int navTotalW = 5 * navItemW + 4 * navGap;
    int nx = std::max(brandZoneEnd + 12, (w - navTotalW) / 2);
    for (int i = 0; i < 5; ++i)
    {
        navBtns_[static_cast<size_t>(i)].setBounds(nx, 14, navItemW, 32);
        nx += navItemW + navGap;
    }

    connectMidiBtn_.setBounds(w - 144, 14, 124, 32);
    midiPortCombo_.setBounds(w - 200, 14, 180, 32);

    const bool hasNotice = proc_.getMidiNotice().isNotEmpty();
    dismissNoticeBtn_.setVisible(hasNotice);
    dismissNoticeBtn_.setBounds(w - 92, 72, 66, 26);

    const int vpTop = hasNotice ? 112 : 66;
    const int vpH = std::max(200, getHeight() - vpTop - 34);
    viewport_.setBounds(0, vpTop, w, vpH);

    const int innerW = std::max(940, w - 48);
    const int padX = (w - 14 - innerW) / 2;
    const auto tab = proc_.getActiveTab();

    if (tab == ActiveTab::Sequencer)
    {
        sequencerComp_.setBounds(padX, 12, innerW, 1200);
        const int seqH = sequencerComp_.getPreferredHeight();
        sequencerComp_.setBounds(padX, 12, innerW, seqH);
        signalMonitor_.setBounds(padX, 12 + seqH + 18, innerW, 290);
        content_.setSize(w - 12, 12 + seqH + 18 + 290 + 24);
    }
    else if (tab == ActiveTab::Controller)
    {
        hardwareComp_.setBounds(padX, 14, innerW, 430);
        signalMonitor_.setBounds(padX, 462, innerW, 300);
        content_.setSize(w - 12, 790);
    }
    else if (tab == ActiveTab::Config)
    {
        const int ch = std::max(560, vpH - 28);
        configComp_.setBounds(padX, 14, innerW, ch);
        content_.setSize(w - 12, ch + 28);
    }
    else if (tab == ActiveTab::Daemon)
    {
        const int dh = std::max(daemonComp_.getPreferredHeight(), vpH - 28);
        daemonComp_.setBounds(padX, 14, innerW, dh);
        content_.setSize(w - 12, dh + 28);
    }
    else
    {
        const int hh = std::max(helpComp_.getPreferredHeight(), vpH - 28);
        helpComp_.setBounds(padX, 14, innerW, hh);
        content_.setSize(w - 12, hh + 28);
    }

    if (aboutModal_.isVisible())
        aboutModal_.setBounds(getLocalBounds());
}

} // namespace nocturn
