/*
  ==============================================================================

    Comp Lab Mu
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLabMuAudioProcessorEditor::Faceplate::Faceplate (CompLabMuAudioProcessor& p,
                                                     const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      inputKnob (p.getAPVTS(),
                 CompLabMuAudioProcessor::ParamIDs::input,
                 "INPUT",
                 theme,
                 complab::ui::KnobSize::Large),
      outputKnob (p.getAPVTS(),
                  CompLabMuAudioProcessor::ParamIDs::output,
                  "OUTPUT",
                  theme,
                  complab::ui::KnobSize::Large),
      thresholdKnob (p.getAPVTS(),
                     CompLabMuAudioProcessor::ParamIDs::threshold,
                     "THRESHOLD",
                     theme,
                     complab::ui::KnobSize::Compact),
      modeSwitch (juce::StringArray { "COMP", "LIMIT" }, theme),
      attackKnob (p.getAPVTS(),
                  CompLabMuAudioProcessor::ParamIDs::attack,
                  "ATTACK",
                  theme,
                  complab::ui::KnobSize::Compact),
      recoveryKnob (p.getAPVTS(),
                    CompLabMuAudioProcessor::ParamIDs::recovery,
                    "RECOVERY",
                    theme,
                    complab::ui::KnobSize::Compact),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      scHpfKnob (p.getAPVTS(),
                 CompLabMuAudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL", "M/S" }, theme),
      mixKnob (p.getAPVTS(),
               CompLabMuAudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact)
{
    activeProfile = complab::mu::getMuModelProfile (complab::mu::MuModelId::Mastering_Tube);

    modelSelector.addItemList (complab::mu::getMuModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLabMuAudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabMuAudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabMuAudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (inputKnob);
    addAndMakeVisible (outputKnob);
    addAndMakeVisible (thresholdKnob);

    modeTitleLabel.setText ("MODE", juce::dontSendNotification);
    modeTitleLabel.setJustificationType (juce::Justification::centred);
    modeTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    modeTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (modeTitleLabel);

    modeSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabMuAudioProcessor::ParamIDs::mode);
    addAndMakeVisible (modeSwitch);

    attackKnob.setValueFormatter (
        [this] (double normVal)
        {
            const float ms = complab::mu::attackNormToMs (activeProfile, static_cast<float> (normVal));
            return (ms < 10.0f) ? (juce::String (ms, 1) + " ms")
                                : (juce::String (juce::roundToInt (ms)) + " ms");
        },
        [this] (const juce::String& raw) -> std::optional<double>
        {
            auto cleaned = raw.replaceCharacter (',', '.').retainCharacters ("0123456789.");
            if (! cleaned.containsAnyOf ("0123456789"))
                return std::nullopt;
            const float ms = static_cast<float> (cleaned.getDoubleValue());
            return static_cast<double> (complab::mu::attackMsToNorm (activeProfile, ms));
        });

    recoveryKnob.setValueFormatter (
        [this] (double normVal)
        {
            const float ms = complab::mu::recoveryNormToMs (activeProfile, static_cast<float> (normVal));
            if (ms >= 1000.0f)
                return juce::String (ms * 0.001f, 2) + " s";
            return juce::String (juce::roundToInt (ms)) + " ms";
        },
        [this] (const juce::String& raw) -> std::optional<double>
        {
            const auto lower = raw.trim().toLowerCase();
            auto cleaned = lower.replaceCharacter (',', '.').retainCharacters ("0123456789.");
            if (! cleaned.containsAnyOf ("0123456789"))
                return std::nullopt;
            float ms = static_cast<float> (cleaned.getDoubleValue());
            if (lower.endsWith ("s") && ! lower.endsWith ("ms"))
                ms *= 1000.0f;
            return static_cast<double> (complab::mu::recoveryMsToNorm (activeProfile, ms));
        });

    addAndMakeVisible (attackKnob);
    addAndMakeVisible (recoveryKnob);
    vuMeter.setShowClipLed (true);
    vuMeter.setTooltip ("Analog VU meter (click to reset CLIP LED)");
    vuMeter.onClipReset = [this] { audioProcessor.clearOutputClip(); };
    addAndMakeVisible (vuMeter);

    meterModeSwitch.onChange = [this] (int index)
    {
        audioProcessor.setMeterMode (index);
        vuMeter.setMode (static_cast<complab::ui::VuMeterMode> (index));
    };
    const int initialMode = audioProcessor.getMeterData().getMeterMode();
    meterModeSwitch.setSelectedIndex (initialMode, false);
    vuMeter.setMode (static_cast<complab::ui::VuMeterMode> (initialMode));
    addAndMakeVisible (meterModeSwitch);

    modelCaptionLabel.setJustificationType (juce::Justification::centred);
    modelCaptionLabel.setColour (juce::Label::textColourId, theme.textMuted);
    modelCaptionLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    addAndMakeVisible (modelCaptionLabel);

    addAndMakeVisible (scHpfKnob);

    extScButton.setClickingTogglesState (true);
    extScButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    extScButton.setColour (juce::TextButton::textColourOnId, theme.barBg);
    addAndMakeVisible (extScButton);
    extScAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabMuAudioProcessor::ParamIDs::extSidechain,
        extScButton);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabMuAudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (mixKnob);

    updateMetersAndCaption();
}

void CompLabMuAudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();

    juce::ColourGradient panelGrad (theme.panelBgLight, 0.0f, static_cast<float> (kTopBarHeight),
                                    theme.panelBg,      0.0f, static_cast<float> (bounds.getHeight() - kBottomBarHeight),
                                    false);
    g.setGradientFill (panelGrad);
    g.fillRect (bounds);

    const auto topBar = bounds.withHeight (kTopBarHeight);
    g.setColour (theme.barBg);
    g.fillRect (topBar);
    g.setColour (theme.border);
    g.drawHorizontalLine (kTopBarHeight - 1, 0.0f, static_cast<float> (bounds.getWidth()));

    g.setColour (theme.textSecondary);
    g.setFont (juce::Font (juce::FontOptions (14.5f, juce::Font::bold)));
    g.drawText ("COMPLAB", 18, 8, 84, 20, juce::Justification::centredLeft, false);

    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (15.5f, juce::Font::bold)));
    g.drawText ("MU", 100, 8, 30, 20, juce::Justification::centredLeft, false);

    // Subtle topology badge (UI only)
    const juce::Rectangle<float> varimuBadge (134.0f, 10.5f, 58.0f, 15.0f);
    g.setColour (theme.accent.withAlpha (0.14f));
    g.fillRoundedRectangle (varimuBadge, 3.5f);
    g.setColour (theme.accent.withAlpha (0.55f));
    g.drawRoundedRectangle (varimuBadge, 3.5f, 1.0f);
    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("VARI-MU", varimuBadge, juce::Justification::centred, false);

    g.setColour (theme.textMuted);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("HABA THE JUT", 18, 27, 130, 14, juce::Justification::centredLeft, false);

    const int bottomY    = bounds.getHeight() - kBottomBarHeight;
    const auto bottomBar = bounds.withTop (bottomY);
    g.setColour (theme.barBg);
    g.fillRect (bottomBar);
    g.setColour (theme.border);
    g.drawHorizontalLine (bottomY, 0.0f, static_cast<float> (bounds.getWidth()));

    const float colW = static_cast<float> (bounds.getWidth()) / 3.0f;
    g.setColour (theme.divider);
    for (int i = 1; i < 3; ++i)
    {
        const int x = juce::roundToInt (colW * static_cast<float> (i));
        g.drawVerticalLine (x, static_cast<float> (bottomY + 14),
                            static_cast<float> (bounds.getHeight() - 14));
    }

    auto drawScrew = [&] (float cx, float cy)
    {
        g.setColour (juce::Colour (0xff121418));
        g.fillEllipse (cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
        g.setColour (theme.border.withAlpha (0.8f));
        g.drawEllipse (cx - 4.0f, cy - 4.0f, 8.0f, 8.0f, 1.0f);
        g.drawLine (cx - 2.3f, cy - 1.5f, cx + 2.3f, cy + 1.5f, 1.0f);
    };

    const float screwTop = static_cast<float> (kTopBarHeight + 13);
    const float screwBot = static_cast<float> (bottomY - 13);
    drawScrew (14.0f, screwTop);
    drawScrew (static_cast<float> (bounds.getWidth() - 14), screwTop);
    drawScrew (14.0f, screwBot);
    drawScrew (static_cast<float> (bounds.getWidth() - 14), screwBot);
}

void CompLabMuAudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (204, topBar.getCentreY() - 13, 150, 26);
    presetBar.setBounds          (modelSelector.getRight() + 8,
                                  topBar.getCentreY() - 13,
                                  oversamplingSwitch.getX() - 10 - (modelSelector.getRight() + 8),
                                  26);

    // 2. Bottom utility bar (3 columns: SC HPF + EXT | STEREO (LINK/DUAL/M/S) | MIX)
    auto bottomBar = bounds.removeFromBottom (kBottomBarHeight).reduced (8, 8);
    const int colW = bottomBar.getWidth() / 3;

    auto col1 = bottomBar.removeFromLeft (colW);
    auto col2 = bottomBar.removeFromLeft (colW);
    auto col3 = bottomBar;

    auto scGroup = col1.withSizeKeepingCentre (164, 84);
    scHpfKnob.setBounds (scGroup.removeFromLeft (104));
    scGroup.removeFromLeft (10);
    extScButton.setBounds (scGroup.withSizeKeepingCentre (48, 24));

    auto stereoArea = col2.withSizeKeepingCentre (164, 54);
    stereoTitleLabel.setBounds (stereoArea.removeFromTop (16));
    stereoArea.removeFromTop (8);
    stereoSwitch.setBounds (stereoArea.removeFromTop (26));

    mixKnob.setBounds (col3.withSizeKeepingCentre (104, 84));

    // 3. Main faceplate
    auto mainArea = bounds.reduced (22, 10);
    const int sideW = 198;

    auto topRow    = mainArea.removeFromTop (150);
    auto topLeft   = topRow.removeFromLeft (sideW);
    auto topRight  = topRow.removeFromRight (sideW);
    auto topCenter = topRow.reduced (12, 0);

    inputKnob.setBounds  (topLeft.withSizeKeepingCentre  (152, 148));
    outputKnob.setBounds (topRight.withSizeKeepingCentre (152, 148));

    vuMeter.setBounds (topCenter.removeFromTop (122).withSizeKeepingCentre (226, 122));
    topCenter.removeFromTop (5);
    meterModeSwitch.setBounds (topCenter.removeFromTop (22).withSizeKeepingCentre (164, 22));

    mainArea.removeFromTop (4);

    auto captionRow = mainArea.removeFromBottom (18);
    modelCaptionLabel.setBounds (captionRow);

    // Symmetrical 4-column bottom row: THRESHOLD | MODE | ATTACK | RECOVERY
    const int cy     = mainArea.getCentreY();
    const int leftCx = mainArea.getX() + sideW / 2;
    const int rgtCx  = mainArea.getRight() - sideW / 2;
    const int span   = rgtCx - leftCx;
    const int col2Cx = leftCx + span / 3;
    const int col3Cx = leftCx + (2 * span) / 3;

    thresholdKnob.setBounds (leftCx - 56, cy - 46, 112, 92);

    auto modeBox = juce::Rectangle<int> (col2Cx - 64, cy - 25, 128, 50);
    modeTitleLabel.setBounds (modeBox.removeFromTop (16));
    modeBox.removeFromTop (6);
    modeSwitch.setBounds (modeBox.removeFromTop (28));

    attackKnob.setBounds   (col3Cx - 56, cy - 46, 112, 92);
    recoveryKnob.setBounds (rgtCx  - 56, cy - 46, 112, 92);
}

void CompLabMuAudioProcessorEditor::Faceplate::updateMetersAndCaption()
{
    presetBar.syncLabel();

    const auto& meter = audioProcessor.getMeterData();
    const float grDb  = meter.getGainReductionDb();
    const float inDb  = std::max (meter.getInputDbL(), meter.getInputDbR());
    const float outDb = std::max (meter.getOutputDbL(), meter.getOutputDbR());

    const int syncedMode = meter.getMeterMode();
    if (meterModeSwitch.getSelectedIndex() != syncedMode)
    {
        meterModeSwitch.setSelectedIndex (syncedMode, false);
        vuMeter.setMode (static_cast<complab::ui::VuMeterMode> (syncedMode));
    }

    vuMeter.setClippedState (meter.isOutputClipped());
    vuMeter.updateLevels (grDb, inDb, outDb);

    const int modelIdx = modelSelector.getSelectedItemIndex();
    if (modelIdx != lastDisplayedModel)
    {
        lastDisplayedModel = modelIdx;
        const auto id = static_cast<complab::mu::MuModelId> (std::max (0, modelIdx));
        activeProfile = complab::mu::getMuModelProfile (id);
        modelCaptionLabel.setText (activeProfile.caption, juce::dontSendNotification);
        attackKnob.refreshValueLabel();
        recoveryKnob.refreshValueLabel();
    }
}

//==============================================================================
CompLabMuAudioProcessorEditor::CompLabMuAudioProcessorEditor (CompLabMuAudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::makeMu(),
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
    startTimerHz (60);
}

CompLabMuAudioProcessorEditor::~CompLabMuAudioProcessorEditor()
{
    stopTimer();
}

void CompLabMuAudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
