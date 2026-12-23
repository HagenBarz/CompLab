/*
  ==============================================================================

    CompLab Analyzer
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace
{
juce::String fmtSigned (float v, int dec, const char* unit = "")
{
    if (std::abs (v) < 0.005f)
        return "0." + juce::String::repeatedString ("0", dec) + unit;
    return (v > 0.0f ? "+" : "") + juce::String (v, dec) + unit;
}
} // namespace

//==============================================================================
CompLabAnalyzerAudioProcessorEditor::Faceplate::Faceplate (CompLabAnalyzerAudioProcessor& p,
                                                           const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      roleSwitch (juce::StringArray { "GEN", "SLOT A", "SLOT B" }, theme),
      display (theme)
{
    roleSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabAnalyzerAudioProcessor::ParamIDs::role);
    addAndMakeVisible (roleSwitch);

    muteOutButton.setClickingTogglesState (true);
    muteOutButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffc94848));
    muteOutButton.setColour (juce::TextButton::textColourOnId,   juce::Colours::white);
    muteOutButton.setTooltip ("Mute analyzer output (SLOT A / B) so test tones stay silent");
    addAndMakeVisible (muteOutButton);
    muteOutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(), CompLabAnalyzerAudioProcessor::ParamIDs::muteOut, muteOutButton);

    freezeButton.setTooltip ("Freeze current measurement curve as white dashed reference (REF)");
    freezeButton.onClick = [this]
    {
        auto& bus = audioProcessor.getSharedBus();
        const auto role = audioProcessor.getCurrentRole();
        const int srcSlot = (role == complab::analyzer::InstanceRole::SlotB)
                                ? 1
                                : (slotAAlive ? 0 : (slotBAlive ? 1 : 0));
        bus.freezeFromSlot (srcSlot);
        pollSharedBus();
    };
    addAndMakeVisible (freezeButton);

    clearRefButton.setTooltip ("Clear frozen reference curve");
    clearRefButton.onClick = [this]
    {
        audioProcessor.getSharedBus().clearFrozenRef();
        pollSharedBus();
    };
    addAndMakeVisible (clearRefButton);

    copyButton.setTooltip ("Copy exact numeric curves and metrics of Slot A / B / REF to clipboard");
    copyButton.onClick = [this] { copyMeasurementReportToClipboard(); };
    addAndMakeVisible (copyButton);

    auto setupVisToggle = [this] (juce::TextButton& btn, juce::Colour onCol, const char* tip)
    {
        btn.setClickingTogglesState (true);
        btn.setToggleState (true, juce::dontSendNotification);
        btn.setColour (juce::TextButton::buttonOnColourId, onCol);
        btn.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
        btn.setColour (juce::TextButton::textColourOffId,  theme.textMuted);
        btn.setTooltip (tip);
        btn.onClick = [this] { pollSharedBus(); };
        addAndMakeVisible (btn);
    };
    setupVisToggle (toggleAButton,   complab::analyzer::AnalyzerDisplay::kColA,   "Show/Hide SLOT A trace");
    setupVisToggle (toggleBButton,   complab::analyzer::AnalyzerDisplay::kColB,   "Show/Hide SLOT B trace");
    setupVisToggle (toggleRefButton, juce::Colour (0xffe8eef5),                   "Show/Hide frozen REF trace");

    // 6 Mode Tab Buttons
    static const char* kModeNames[6] = { "TRANSFER", "ENVELOPE", "HARMONICS", "SIDECHAIN", "LINEAR", "STEREO" };
    for (int i = 0; i < 6; ++i)
    {
        auto& b = modeButtons[static_cast<size_t> (i)];
        b.setButtonText (kModeNames[i]);
        b.setClickingTogglesState (false);
        b.setColour (juce::TextButton::buttonOnColourId, theme.accent);
        b.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
        b.setColour (juce::TextButton::textColourOffId,  theme.textSecondary);
        b.onClick = [this, i] { selectMode (static_cast<complab::analyzer::TestMode> (i)); };
        addAndMakeVisible (b);
    }

    // Context controls
    auto& bus = audioProcessor.getSharedBus();

    transferSpeedBtn.setClickingTogglesState (true);
    transferSpeedBtn.setToggleState (bus.transferSlow.load (std::memory_order_relaxed), juce::dontSendNotification);
    transferSpeedBtn.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    transferSpeedBtn.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
    transferSpeedBtn.setTooltip ("Slower 140 ms/step sweep for very slow Opto / Vari-Mu compressors");
    transferSpeedBtn.onClick = [this]
    {
        auto& sb = audioProcessor.getSharedBus();
        sb.transferSlow.store (transferSpeedBtn.getToggleState(), std::memory_order_relaxed);
        sb.bumpControlEpoch();
    };
    addChildComponent (transferSpeedBtn);

    alignGainBtn.setClickingTogglesState (true);
    alignGainBtn.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    alignGainBtn.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
    alignGainBtn.setTooltip ("Remove static makeup gain so Slot A & B knees align directly on 1:1");
    addChildComponent (alignGainBtn);
    alignGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(), CompLabAnalyzerAudioProcessor::ParamIDs::alignGain, alignGainBtn);

    envMemoryBtn.setClickingTogglesState (true);
    envMemoryBtn.setToggleState (bus.envelopeMemory.load (std::memory_order_relaxed), juce::dontSendNotification);
    envMemoryBtn.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    envMemoryBtn.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
    envMemoryBtn.setTooltip ("Compare release tail after Short (40 ms) vs Long (1000 ms) burst");
    envMemoryBtn.onClick = [this]
    {
        auto& sb = audioProcessor.getSharedBus();
        sb.envelopeMemory.store (envMemoryBtn.getToggleState(), std::memory_order_relaxed);
        sb.bumpControlEpoch();
    };
    addChildComponent (envMemoryBtn);

    envBurstBox.addItemList (juce::StringArray { "Burst -12 dBFS", "Burst -6 dBFS" }, 1);
    envBurstBox.setSelectedItemIndex (bus.envelopeLvlIdx.load (std::memory_order_relaxed), juce::dontSendNotification);
    envBurstBox.onChange = [this]
    {
        auto& sb = audioProcessor.getSharedBus();
        sb.envelopeLvlIdx.store (std::max (0, envBurstBox.getSelectedItemIndex()), std::memory_order_relaxed);
        sb.bumpControlEpoch();
    };
    addChildComponent (envBurstBox);

    harmImdBtn.setClickingTogglesState (true);
    harmImdBtn.setToggleState (bus.harmImdMode.load (std::memory_order_relaxed), juce::dontSendNotification);
    harmImdBtn.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    harmImdBtn.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
    harmImdBtn.setTooltip ("SMPTE 4:1 Two-Tone IMD (60 Hz + 7 kHz) to expose bass-to-treble pumping & aliasing");
    harmImdBtn.onClick = [this]
    {
        auto& sb = audioProcessor.getSharedBus();
        const bool on = harmImdBtn.getToggleState();
        sb.harmImdMode.store (on, std::memory_order_relaxed);
        harmFreqBox.setEnabled (! on);
        harmFreqBox.setAlpha   (on ? 0.40f : 1.0f);
        sb.bumpControlEpoch();
    };
    addChildComponent (harmImdBtn);

    harmFreqBox.addItemList (juce::StringArray { "50 Hz", "100 Hz", "1 kHz", "5 kHz", "10 kHz" }, 1);
    harmFreqBox.setSelectedItemIndex (bus.harmFreqIdx.load (std::memory_order_relaxed), juce::dontSendNotification);
    harmFreqBox.onChange = [this]
    {
        auto& sb = audioProcessor.getSharedBus();
        sb.harmFreqIdx.store (std::max (0, harmFreqBox.getSelectedItemIndex()), std::memory_order_relaxed);
        sb.bumpControlEpoch();
    };
    addChildComponent (harmFreqBox);

    harmLevelBox.addItemList (juce::StringArray { "-24 dBFS", "-18 dBFS", "-12 dBFS", "-6 dBFS", "-3 dBFS", "0 dBFS" }, 1);
    harmLevelBox.setSelectedItemIndex (bus.harmLevelIdx.load (std::memory_order_relaxed), juce::dontSendNotification);
    harmLevelBox.onChange = [this]
    {
        auto& sb = audioProcessor.getSharedBus();
        sb.harmLevelIdx.store (std::max (0, harmLevelBox.getSelectedItemIndex()), std::memory_order_relaxed);
        sb.bumpControlEpoch();
    };
    addChildComponent (harmLevelBox);

    scLevelBox.addItemList (juce::StringArray { "Sweep -18 dBFS", "Sweep -12 dBFS", "Sweep -6 dBFS" }, 1);
    scLevelBox.setSelectedItemIndex (bus.scLevelIdx.load (std::memory_order_relaxed), juce::dontSendNotification);
    scLevelBox.onChange = [this]
    {
        auto& sb = audioProcessor.getSharedBus();
        sb.scLevelIdx.store (std::max (0, scLevelBox.getSelectedItemIndex()), std::memory_order_relaxed);
        sb.bumpControlEpoch();
    };
    addChildComponent (scLevelBox);

    showPhaseBtn.setClickingTogglesState (true);
    showPhaseBtn.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    showPhaseBtn.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
    showPhaseBtn.setTooltip ("Overlay linear phase response (-180..+180 deg)");
    addChildComponent (showPhaseBtn);
    showPhaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(), CompLabAnalyzerAudioProcessor::ParamIDs::showPhase, showPhaseBtn);

    stereoBurstBox.addItemList (juce::StringArray { "L-Burst -12 dBFS", "L-Burst -6 dBFS" }, 1);
    stereoBurstBox.setSelectedItemIndex (bus.stereoLvlIdx.load (std::memory_order_relaxed), juce::dontSendNotification);
    stereoBurstBox.onChange = [this]
    {
        auto& sb = audioProcessor.getSharedBus();
        sb.stereoLvlIdx.store (std::max (0, stereoBurstBox.getSelectedItemIndex()), std::memory_order_relaxed);
        sb.bumpControlEpoch();
    };
    addChildComponent (stereoBurstBox);

    addAndMakeVisible (display);

    cachedMode = static_cast<complab::analyzer::TestMode> (
        juce::jlimit (0, static_cast<int> (complab::analyzer::TestMode::NumModes) - 1,
                      bus.mode.load (std::memory_order_relaxed)));
    updateContextControlsVisibility();
    pollSharedBus();
}

void CompLabAnalyzerAudioProcessorEditor::Faceplate::selectMode (complab::analyzer::TestMode newMode)
{
    auto& bus = audioProcessor.getSharedBus();
    bus.mode.store (static_cast<int> (newMode), std::memory_order_relaxed);
    bus.bumpControlEpoch();
    cachedMode = newMode;
    updateContextControlsVisibility();
    pollSharedBus();
    repaint();
}

void CompLabAnalyzerAudioProcessorEditor::Faceplate::updateContextControlsVisibility()
{
    for (int i = 0; i < 6; ++i)
        modeButtons[static_cast<size_t> (i)].setToggleState (i == static_cast<int> (cachedMode), juce::dontSendNotification);

    const bool isHarm = (cachedMode == complab::analyzer::TestMode::Harmonics);
    const bool imdOn  = harmImdBtn.getToggleState();

    transferSpeedBtn.setVisible (cachedMode == complab::analyzer::TestMode::Transfer);
    alignGainBtn.setVisible     (cachedMode == complab::analyzer::TestMode::Transfer);
    envMemoryBtn.setVisible     (cachedMode == complab::analyzer::TestMode::Envelope);
    envBurstBox.setVisible      (cachedMode == complab::analyzer::TestMode::Envelope);
    harmImdBtn.setVisible       (isHarm);
    harmFreqBox.setVisible      (isHarm);
    harmFreqBox.setEnabled      (! imdOn);
    harmFreqBox.setAlpha        (imdOn ? 0.40f : 1.0f);
    harmLevelBox.setVisible     (isHarm);
    scLevelBox.setVisible       (cachedMode == complab::analyzer::TestMode::Sidechain);
    showPhaseBtn.setVisible     (cachedMode == complab::analyzer::TestMode::Linear);
    stereoBurstBox.setVisible   (cachedMode == complab::analyzer::TestMode::Stereo);
}

void CompLabAnalyzerAudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();

    juce::ColourGradient panelGrad (theme.panelBgLight, 0.0f, static_cast<float> (kTopBarHeight),
                                    theme.panelBg,      0.0f, static_cast<float> (bounds.getHeight() - kBottomBarHeight),
                                    false);
    g.setGradientFill (panelGrad);
    g.fillRect (bounds);

    // Top bar
    const auto topBar = bounds.withHeight (kTopBarHeight);
    g.setColour (theme.barBg);
    g.fillRect (topBar);
    g.setColour (theme.border);
    g.drawHorizontalLine (kTopBarHeight - 1, 0.0f, static_cast<float> (bounds.getWidth()));

    g.setColour (theme.textSecondary);
    g.setFont (juce::Font (juce::FontOptions (14.5f, juce::Font::bold)));
    g.drawText ("COMPLAB", 18, 8, 84, 20, juce::Justification::centredLeft, false);

    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    g.drawText ("ANALYZER", 98, 8, 92, 20, juce::Justification::centredLeft, false);

    const juce::Rectangle<float> labBadge (190.0f, 10.5f, 34.0f, 15.0f);
    g.setColour (theme.accent.withAlpha (0.14f));
    g.fillRoundedRectangle (labBadge, 3.5f);
    g.setColour (theme.accent.withAlpha (0.55f));
    g.drawRoundedRectangle (labBadge, 3.5f, 1.0f);
    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("LAB", labBadge, juce::Justification::centred, false);

    g.setColour (theme.textMuted);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("HABA THE JUT", 18, 27, 130, 14, juce::Justification::centredLeft, false);

    // Bottom readout deck
    const int bottomY = bounds.getHeight() - kBottomBarHeight;
    g.setColour (theme.barBg);
    g.fillRect (bounds.withTop (bottomY));
    g.setColour (theme.border);
    g.drawHorizontalLine (bottomY, 0.0f, static_cast<float> (bounds.getWidth()));

    const juce::Rectangle<float> cardA (18.0f, static_cast<float> (bottomY + 10), 416.0f, 68.0f);
    const juce::Rectangle<float> cardB (446.0f, static_cast<float> (bottomY + 10), 416.0f, 68.0f);

    paintReadoutCard (g, cardA, "SLOT A", complab::analyzer::AnalyzerDisplay::kColA, snapA, slotAAlive);
    paintReadoutCard (g, cardB, "SLOT B", complab::analyzer::AnalyzerDisplay::kColB, snapB, slotBAlive);
}

void CompLabAnalyzerAudioProcessorEditor::Faceplate::paintReadoutCard (
    juce::Graphics& g,
    juce::Rectangle<float> area,
    const char* title,
    juce::Colour accent,
    const complab::analyzer::SlotSnapshot& snap,
    bool slotActive) const
{
    g.setColour (theme.controlBg);
    g.fillRoundedRectangle (area, 5.0f);
    g.setColour (slotActive ? accent.withAlpha (0.55f) : theme.border);
    g.drawRoundedRectangle (area, 5.0f, 1.0f);

    // Left colored stripe + title
    g.setColour (slotActive ? accent : theme.textMuted.withAlpha (0.4f));
    g.fillRoundedRectangle (area.getX(), area.getY() + 6.0f, 3.5f, area.getHeight() - 12.0f, 2.0f);

    auto inner = area.reduced (10.0f, 5.0f);
    auto hdr   = inner.removeFromTop (15.0f);

    g.setColour (slotActive ? accent : theme.textMuted);
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText (title, hdr.removeFromLeft (60.0f), juce::Justification::centredLeft, false);

    g.setColour (theme.textMuted);
    g.setFont (juce::Font (juce::FontOptions (9.5f)));
    g.drawText (slotActive ? "ACTIVE" : "INACTIVE", hdr, juce::Justification::centredRight, false);

    inner.removeFromTop (4.0f);

    struct Cell { const char* lbl; juce::String val; };
    std::array<Cell, 5> cells {{
        { "-", "--" }, { "-", "--" }, { "-", "--" }, { "-", "--" }, { "-", "--" }
    }};

    if (cachedMode == complab::analyzer::TestMode::Transfer)
    {
        const auto& tr = snap.transfer;
        cells[0] = { "MAKEUP",      tr.valid ? fmtSigned (tr.staticGainDb, 1, " dB") : "--" };
        cells[1] = { "GR @ -6 dB",  tr.valid ? ("-" + juce::String (tr.grAtMinus6Db, 1) + " dB") : "--" };
        cells[2] = { "GR @ 0 dB",   tr.valid ? ("-" + juce::String (tr.grAt0Db, 1) + " dB") : "--" };
        cells[3] = { "RATIO LOW",   tr.valid ? (juce::String (tr.ratioLow, 2) + ":1") : "--" };
        cells[4] = { "RATIO HIGH",  tr.valid ? (juce::String (tr.ratioHigh, 2) + ":1") : "--" };
    }
    else if (cachedMode == complab::analyzer::TestMode::Envelope)
    {
        const auto& ev = snap.envelope;
        if (ev.valid && ev.memoryMode)
        {
            cells[0] = { "STEADY GR",   "-" + juce::String (ev.steadyGrDb, 1) + " dB" };
            cells[1] = { "OVERSHOOT",   "+" + juce::String (ev.overshootDb, 1) + " dB" };
            cells[2] = { "REL SHORT",   ev.hasShortCurve ? (juce::String (ev.releaseShortMs, 1) + " ms") : "--" };
            cells[3] = { "REL LONG",    ev.hasLongCurve  ? (juce::String (ev.releaseLongMs, 1)  + " ms") : "--" };
            const float memRatio = (ev.hasShortCurve && ev.hasLongCurve && ev.releaseShortMs > 1.0f)
                                       ? (ev.releaseLongMs / ev.releaseShortMs) : 0.0f;
            cells[4] = { "MEM RATIO",   memRatio > 0.0f ? (juce::String (memRatio, 2) + "x") : "--" };
        }
        else
        {
            cells[0] = { "STEADY GR",   ev.valid ? ("-" + juce::String (ev.steadyGrDb, 1) + " dB") : "--" };
            cells[1] = { "OVERSHOOT",   ev.valid ? ("+" + juce::String (ev.overshootDb, 1) + " dB") : "--" };
            cells[2] = { "ATTACK 63%",  ev.valid ? (juce::String (ev.attackMs, 1) + " ms") : "--" };
            cells[3] = { "RELEASE 63%", ev.valid ? (juce::String (ev.releaseMs, 1) + " ms") : "--" };
            cells[4] = { "BURST",       ev.valid ? (juce::String (juce::roundToInt (ev.burstLevelDb)) + " dBFS") : "--" };
        }
    }
    else if (cachedMode == complab::analyzer::TestMode::Harmonics)
    {
        const auto& hr = snap.harmonics;
        if (hr.valid && hr.imdMode)
        {
            cells[0] = { "CARRIER 7k",  juce::String (hr.imdHighDb, 1) + " dB" };
            cells[1] = { "SMPTE IMD",   juce::String (hr.imdPercent, 3) + " %" };
            cells[2] = { "+-60 Hz SB",  juce::String (hr.imdSb1Dbc, 1) + " dBc" };
            cells[3] = { "+-120 Hz SB", juce::String (hr.imdSb2Dbc, 1) + " dBc" };
            cells[4] = { "NOISE FLR",   juce::String (hr.noiseFloorDb, 1) + " dB" };
        }
        else
        {
            cells[0] = { "H1 (FUND)",   hr.valid ? (juce::String (hr.fundDb, 1) + " dBFS") : "--" };
            cells[1] = { "THD",         hr.valid ? (juce::String (hr.thdPercent, 3) + " %") : "--" };
            cells[2] = { "H2 / H3",     hr.valid ? (juce::String (hr.h2Dbc, 1) + "/" + juce::String (hr.h3Dbc, 1)) : "--" };
            cells[3] = { "H4 / H5",     hr.valid ? (juce::String (juce::roundToInt (hr.h4Dbc)) + "/" + juce::String (juce::roundToInt (hr.h5Dbc))) : "--" };
            cells[4] = { "H7 / H9",     hr.valid ? (juce::String (juce::roundToInt (hr.h7Dbc)) + "/" + juce::String (juce::roundToInt (hr.h9Dbc))) : "--" };
        }
    }
    else if (cachedMode == complab::analyzer::TestMode::Sidechain)
    {
        const auto& sc = snap.sidechain;
        cells[0] = { "@ 50 Hz",     sc.valid ? fmtSigned (sc.gr50Hz,  1, " dB") : "--" };
        cells[1] = { "@ 200 Hz",    sc.valid ? fmtSigned (sc.gr200Hz, 1, " dB") : "--" };
        cells[2] = { "@ 1 kHz",     sc.valid ? fmtSigned (sc.gr1kHz,  1, " dB") : "--" };
        cells[3] = { "@ 8 kHz",     sc.valid ? fmtSigned (sc.gr8kHz,  1, " dB") : "--" };
        cells[4] = { "TILT 8k-50",  sc.valid ? fmtSigned (sc.tiltDb,  1, " dB") : "--" };
    }
    else if (cachedMode == complab::analyzer::TestMode::Linear)
    {
        const auto& lr = snap.linear;
        cells[0] = { "MAX DEV",     lr.valid ? (juce::String (lr.maxDevDb, 2) + " dB") : "--" };
        cells[1] = { "@ 30 Hz",     lr.valid ? fmtSigned (lr.mag30HzDb,  2, " dB") : "--" };
        cells[2] = { "@ 18 kHz",    lr.valid ? fmtSigned (lr.mag18kHzDb, 2, " dB") : "--" };
        cells[3] = { "NOISE FLR",   lr.valid ? (lr.noiseFloorDb <= -135.0f ? "<-135 dB" : (juce::String (lr.noiseFloorDb, 1) + " dB")) : "--" };
        cells[4] = { "LATENCY",     lr.valid ? (juce::String (lr.latencySamples) + " smp") : "--" };
    }
    else // Stereo
    {
        const auto& st = snap.stereo;
        cells[0] = { "L DRIVEN GR", st.valid ? ("-" + juce::String (st.leftSteadyGrDb,  1) + " dB") : "--" };
        cells[1] = { "R LINKED GR", st.valid ? ("-" + juce::String (st.rightLinkedGrDb, 1) + " dB") : "--" };
        cells[2] = { "STEREO LINK", st.valid ? (juce::String (st.linkPercent, 0) + " %") : "--" };
        cells[3] = { "IMG SHIFT",   st.valid ? (juce::String (st.imageShiftDb, 1) + " dB") : "--" };
        cells[4] = { "L/R BAL",     st.valid ? fmtSigned (st.lrBalanceDb, 2, " dB") : "--" };
    }

    const float colW = inner.getWidth() / 5.0f;
    for (int i = 0; i < 5; ++i)
    {
        const juce::Rectangle<float> c (inner.getX() + static_cast<float> (i) * colW, inner.getY(), colW, inner.getHeight());
        g.setColour (theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
        g.drawText (cells[static_cast<size_t> (i)].lbl, c.withHeight (13.0f), juce::Justification::centredLeft, false);

        g.setColour (slotActive ? theme.textPrimary : theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText (cells[static_cast<size_t> (i)].val, c.withTrimmedTop (14.0f), juce::Justification::centredLeft, false);
    }
}

void CompLabAnalyzerAudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    const int cy = topBar.getCentreY() - 13;

    roleSwitch.setBounds     (236, cy, 174, 26);
    muteOutButton.setBounds  (420, cy, 74,  26);
    freezeButton.setBounds   (502, cy, 64,  26);
    clearRefButton.setBounds (570, cy, 38,  26);
    copyButton.setBounds     (616, cy, 86,  26);

    toggleRefButton.setBounds (topBar.getRight() - 42, cy, 24, 26);
    toggleBButton.setBounds   (toggleRefButton.getX() - 28, cy, 24, 26);
    toggleAButton.setBounds   (toggleBButton.getX() - 28,   cy, 24, 26);

    // 2. Bottom bar reserved for paintReadoutCard
    bounds.removeFromBottom (kBottomBarHeight);

    // 3. Mode & context bar (6 tabs)
    auto modeBar = bounds.removeFromTop (kModeBarHeight).reduced (18, 5);
    for (int i = 0; i < 6; ++i)
    {
        modeButtons[static_cast<size_t> (i)].setBounds (modeBar.removeFromLeft (78));
        modeBar.removeFromLeft (5);
    }

    // Mode-specific context controls aligned on right side of modeBar
    auto rightCtx = modeBar;
    alignGainBtn.setBounds     (rightCtx.removeFromRight (92));
    rightCtx.removeFromRight   (6);
    transferSpeedBtn.setBounds (rightCtx.removeFromRight (74));

    auto envCtx = modeBar;
    envBurstBox.setBounds      (envCtx.removeFromRight (118));
    envCtx.removeFromRight     (6);
    envMemoryBtn.setBounds     (envCtx.removeFromRight (78));

    auto harmCtx = modeBar;
    harmLevelBox.setBounds     (harmCtx.removeFromRight (84));
    harmCtx.removeFromRight    (5);
    harmFreqBox.setBounds      (harmCtx.removeFromRight (74));
    harmCtx.removeFromRight    (5);
    harmImdBtn.setBounds       (harmCtx.removeFromRight (52));

    auto scCtx = modeBar;
    scLevelBox.setBounds       (scCtx.removeFromRight (122));

    auto linCtx = modeBar;
    showPhaseBtn.setBounds     (linCtx.removeFromRight (74));

    auto stCtx = modeBar;
    stereoBurstBox.setBounds   (stCtx.removeFromRight (126));

    // 4. Main Scope Display
    display.setBounds (bounds.reduced (18, 6));
}

void CompLabAnalyzerAudioProcessorEditor::Faceplate::pollSharedBus()
{
    auto& bus = audioProcessor.getSharedBus();
    const double nowMs = juce::Time::getMillisecondCounterHiRes();

    // Sync mode & shared context widgets if changed in another open Analyzer window
    const auto busMode = static_cast<complab::analyzer::TestMode> (
        juce::jlimit (0, static_cast<int> (complab::analyzer::TestMode::NumModes) - 1,
                      bus.mode.load (std::memory_order_relaxed)));
    if (busMode != cachedMode)
    {
        cachedMode = busMode;
        updateContextControlsVisibility();
        repaint();
    }

    const bool trSlow = bus.transferSlow.load (std::memory_order_relaxed);
    if (transferSpeedBtn.getToggleState() != trSlow)
        transferSpeedBtn.setToggleState (trSlow, juce::dontSendNotification);

    const bool envMem = bus.envelopeMemory.load (std::memory_order_relaxed);
    if (envMemoryBtn.getToggleState() != envMem)
        envMemoryBtn.setToggleState (envMem, juce::dontSendNotification);

    const int envIdx = bus.envelopeLvlIdx.load (std::memory_order_relaxed);
    if (envBurstBox.getSelectedItemIndex() != envIdx)
        envBurstBox.setSelectedItemIndex (envIdx, juce::dontSendNotification);

    const bool imdOn = bus.harmImdMode.load (std::memory_order_relaxed);
    if (harmImdBtn.getToggleState() != imdOn)
    {
        harmImdBtn.setToggleState (imdOn, juce::dontSendNotification);
        harmFreqBox.setEnabled (! imdOn);
        harmFreqBox.setAlpha   (imdOn ? 0.40f : 1.0f);
    }

    const int hfIdx = bus.harmFreqIdx.load (std::memory_order_relaxed);
    if (harmFreqBox.getSelectedItemIndex() != hfIdx)
        harmFreqBox.setSelectedItemIndex (hfIdx, juce::dontSendNotification);

    const int hlIdx = bus.harmLevelIdx.load (std::memory_order_relaxed);
    if (harmLevelBox.getSelectedItemIndex() != hlIdx)
        harmLevelBox.setSelectedItemIndex (hlIdx, juce::dontSendNotification);

    const int scIdx = bus.scLevelIdx.load (std::memory_order_relaxed);
    if (scLevelBox.getSelectedItemIndex() != scIdx)
        scLevelBox.setSelectedItemIndex (scIdx, juce::dontSendNotification);

    const int stIdx = bus.stereoLvlIdx.load (std::memory_order_relaxed);
    if (stereoBurstBox.getSelectedItemIndex() != stIdx)
        stereoBurstBox.setSelectedItemIndex (stIdx, juce::dontSendNotification);

    // Heartbeat liveness check (timeout 400 ms)
    const uint64_t gHb = bus.genHeartbeat.load (std::memory_order_relaxed);
    const uint64_t aHb = bus.slotAHeartbeat.load (std::memory_order_relaxed);
    const uint64_t bHb = bus.slotBHeartbeat.load (std::memory_order_relaxed);

    if (gHb != lastGenHb)   { lastGenHb   = gHb; lastGenMs   = nowMs; }
    if (aHb != lastSlotAHb) { lastSlotAHb = aHb; lastSlotAMs = nowMs; }
    if (bHb != lastSlotBHb) { lastSlotBHb = bHb; lastSlotBMs = nowMs; }

    const bool prevGen = genAlive, prevA = slotAAlive, prevB = slotBAlive, prevRef = hasRef;
    genAlive   = (gHb > 0) && ((nowMs - lastGenMs)   < 400.0);
    slotAAlive = (aHb > 0) && ((nowMs - lastSlotAMs) < 400.0);
    slotBAlive = (bHb > 0) && ((nowMs - lastSlotBMs) < 400.0);
    hasRef     = bus.hasFrozenRef.load (std::memory_order_acquire);

    const uint32_t prevCntA = snapA.updateCount;
    const uint32_t prevCntB = snapB.updateCount;

    if (slotAAlive)
        bus.slotA.read (snapA);
    if (slotBAlive)
        bus.slotB.read (snapB);
    if (hasRef)
        bus.frozenRef.read (snapRef);

    // Only show MUTE OUT button prominently when this instance is SLOT A or SLOT B
    const bool isAnalyzer = (audioProcessor.getCurrentRole() != complab::analyzer::InstanceRole::Generator);
    muteOutButton.setEnabled (isAnalyzer);
    muteOutButton.setAlpha   (isAnalyzer ? 1.0f : 0.40f);

    if (copyFlashEnd > 0.0 && nowMs >= copyFlashEnd)
    {
        copyFlashEnd = 0.0;
        copyButton.setButtonText ("COPY DATA");
    }

    display.setDisplayOptions (cachedMode,
                               alignGainBtn.getToggleState(),
                               showPhaseBtn.getToggleState(),
                               toggleAButton.getToggleState(),
                               toggleBButton.getToggleState(),
                               toggleRefButton.getToggleState());

    display.updateSnapshots (snapA, slotAAlive, snapB, slotBAlive, snapRef, hasRef, genAlive);

    if (prevGen != genAlive || prevA != slotAAlive || prevB != slotBAlive || prevRef != hasRef
     || prevCntA != snapA.updateCount || prevCntB != snapB.updateCount)
    {
        repaint (0, getHeight() - kBottomBarHeight, getWidth(), kBottomBarHeight);
    }
}

void CompLabAnalyzerAudioProcessorEditor::Faceplate::copyMeasurementReportToClipboard()
{
    juce::String out;
    out << "=== CompLab Analyzer Report ===\n";

    auto appendSlot = [&] (const char* name, const complab::analyzer::SlotSnapshot& s, bool active)
    {
        if (! active)
            return;

        out << "\n[" << name << "] SR=" << juce::String (s.sampleRate, 0) << " Hz\n";

        if (s.transfer.valid)
        {
            const auto& tr = s.transfer;
            out << "TRANSFER: Makeup=" << fmtSigned (tr.staticGainDb, 2, " dB")
                << " | GR@-6=" << juce::String (tr.grAtMinus6Db, 2) << " dB"
                << " | GR@0=" << juce::String (tr.grAt0Db, 2) << " dB"
                << " | Ratio(-18..-6)=" << juce::String (tr.ratioLow, 2) << ":1"
                << " | Ratio(-6..0)=" << juce::String (tr.ratioHigh, 2) << ":1\n";
            out << "  In->Out(dBFS): ";
            for (int i = 0; i < complab::analyzer::kTransferSteps; i += 2)
                out << juce::String (juce::roundToInt (tr.inDb[static_cast<size_t> (i)]))
                    << ":" << juce::String (tr.outDb[static_cast<size_t> (i)], 1) << " ";
            out << "\n";
        }

        if (s.envelope.valid)
        {
            const auto& ev = s.envelope;
            out << "ENVELOPE: SteadyGR=" << juce::String (ev.steadyGrDb, 2) << " dB"
                << " | Overshoot=" << juce::String (ev.overshootDb, 2) << " dB"
                << " | Attack63=" << juce::String (ev.attackMs, 2) << " ms"
                << " | Release63=" << juce::String (ev.releaseMs, 2) << " ms";
            if (ev.memoryMode && ev.hasShortCurve && ev.hasLongCurve)
                out << " | RelShort(40ms)=" << juce::String (ev.releaseShortMs, 1) << " ms"
                    << " | RelLong(1s)=" << juce::String (ev.releaseLongMs, 1) << " ms";
            out << "\n";
        }

        if (s.harmonics.valid)
        {
            const auto& hr = s.harmonics;
            if (hr.imdMode)
            {
                out << "IMD (60 Hz + 7 kHz @ " << juce::String (hr.testLevelDb, 0) << " dBFS): "
                    << "Low60=" << juce::String (hr.imdLowDb, 2) << " dBFS"
                    << " | Carrier7k=" << juce::String (hr.imdHighDb, 2) << " dBFS"
                    << " | IMD=" << juce::String (hr.imdPercent, 4) << "%"
                    << " | SB1(+-60)=" << juce::String (hr.imdSb1Dbc, 1) << " dBc"
                    << " | SB2(+-120)=" << juce::String (hr.imdSb2Dbc, 1) << " dBc"
                    << " | NoiseFloor=" << juce::String (hr.noiseFloorDb, 1) << " dBFS\n";
            }
            else
            {
                out << "HARMONICS (" << juce::String (hr.testFreqHz, 0) << " Hz @ " << juce::String (hr.testLevelDb, 0) << " dBFS): "
                    << "Fund=" << juce::String (hr.fundDb, 2) << " dBFS"
                    << " | THD=" << juce::String (hr.thdPercent, 4) << "%"
                    << " | H2=" << juce::String (hr.h2Dbc, 1) << " dBc"
                    << " | H3=" << juce::String (hr.h3Dbc, 1) << " dBc"
                    << " | H4=" << juce::String (hr.h4Dbc, 1) << " dBc"
                    << " | H5=" << juce::String (hr.h5Dbc, 1) << " dBc"
                    << " | H6=" << juce::String (hr.h6Dbc, 1) << " dBc"
                    << " | H7=" << juce::String (hr.h7Dbc, 1) << " dBc"
                    << " | H8=" << juce::String (hr.h8Dbc, 1) << " dBc"
                    << " | H9=" << juce::String (hr.h9Dbc, 1) << " dBc"
                    << " | NoiseFloor=" << juce::String (hr.noiseFloorDb, 1) << " dBFS";
                if (hr.spurPeakDb > -120.0f)
                    out << " | SpurPeak=" << juce::String (hr.spurPeakDb, 1) << " dBFS @ " << juce::String (hr.spurPeakHz, 0) << " Hz\n";
                else
                    out << " | SpurPeak=Clean\n";
                out << "  H10..H20:"
                    << " H10=" << juce::String (hr.harmDbc[8],  1)
                    << " | H11=" << juce::String (hr.harmDbc[9],  1)
                    << " | H12=" << juce::String (hr.harmDbc[10], 1)
                    << " | H13=" << juce::String (hr.harmDbc[11], 1)
                    << " | H14=" << juce::String (hr.harmDbc[12], 1)
                    << " | H15=" << juce::String (hr.harmDbc[13], 1)
                    << " | H16=" << juce::String (hr.harmDbc[14], 1)
                    << " | H17=" << juce::String (hr.harmDbc[15], 1)
                    << " | H18=" << juce::String (hr.harmDbc[16], 1)
                    << " | H19=" << juce::String (hr.harmDbc[17], 1)
                    << " | H20=" << juce::String (hr.harmDbc[18], 1) << " dBc\n";
            }
        }

        if (s.sidechain.valid)
        {
            const auto& sc = s.sidechain;
            out << "SIDECHAIN (@ " << juce::String (sc.testLevelDb, 0) << " dBFS): "
                << "50Hz=" << fmtSigned (sc.gr50Hz, 1, "dB")
                << " | 200Hz=" << fmtSigned (sc.gr200Hz, 1, "dB")
                << " | 1kHz=" << fmtSigned (sc.gr1kHz, 1, "dB")
                << " | 8kHz=" << fmtSigned (sc.gr8kHz, 1, "dB")
                << " | Tilt=" << fmtSigned (sc.tiltDb, 1, "dB") << "\n";
        }

        if (s.linear.valid)
        {
            const auto& lr = s.linear;
            out << "LINEAR: MaxDev=" << juce::String (lr.maxDevDb, 3) << " dB"
                << " | 30Hz=" << fmtSigned (lr.mag30HzDb, 2, "dB")
                << " | 10kHz=" << fmtSigned (lr.mag10kHzDb, 2, "dB")
                << " | 18kHz=" << fmtSigned (lr.mag18kHzDb, 2, "dB")
                << " | Ph100=" << fmtSigned (lr.phase100HzDeg, 1, "deg")
                << " | Ph10k=" << fmtSigned (lr.phase10kHzDeg, 1, "deg")
                << " | NoiseFloor=" << juce::String (lr.noiseFloorDb, 1) << " dBFS"
                << " | Latency=" << juce::String (lr.latencySamples) << " smp\n";
        }

        if (s.stereo.valid)
        {
            const auto& st = s.stereo;
            out << "STEREO (L-Burst @ " << juce::String (st.burstLevelDb, 0) << " dBFS): "
                << "L_GR=" << juce::String (st.leftSteadyGrDb, 2) << " dB"
                << " | R_GR=" << juce::String (st.rightLinkedGrDb, 2) << " dB"
                << " | Link=" << juce::String (st.linkPercent, 1) << "%"
                << " | ImgShift=" << juce::String (st.imageShiftDb, 2) << " dB"
                << " | LR_Bal=" << fmtSigned (st.lrBalanceDb, 2, " dB") << "\n";
        }
    };

    appendSlot ("SLOT A", snapA, slotAAlive);
    appendSlot ("SLOT B", snapB, slotBAlive);
    appendSlot ("FROZEN REF", snapRef, hasRef);

    juce::SystemClipboard::copyTextToClipboard (out);
    copyButton.setButtonText ("COPIED!");
    copyFlashEnd = juce::Time::getMillisecondCounterHiRes() + 1200.0;
}

//==============================================================================
CompLabAnalyzerAudioProcessorEditor::CompLabAnalyzerAudioProcessorEditor (CompLabAnalyzerAudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::makeAnalyzer(),
                                                 kBaseWidth,
                                                 kBaseHeight,
                                                 0.75f,
                                                 2.0f),
      audioProcessor (p),
      faceplate (p, getTheme())
{
    onEditorWidthChanged = [this] (int newWidth)
    {
        audioProcessor.setLastEditorWidth (newWidth);
    };

    initialiseScalableContent (faceplate, audioProcessor.getLastEditorWidth());
    startTimerHz (30);
}

CompLabAnalyzerAudioProcessorEditor::~CompLabAnalyzerAudioProcessorEditor()
{
    stopTimer();
}

void CompLabAnalyzerAudioProcessorEditor::timerCallback()
{
    faceplate.pollSharedBus();
}
