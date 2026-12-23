/*
  ==============================================================================

    Comp Lab 33609
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLab33609AudioProcessorEditor::Faceplate::Faceplate (CompLab33609AudioProcessor& p,
                                                        const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      compThreshKnob (p.getAPVTS(),
                      CompLab33609AudioProcessor::ParamIDs::compThresh,
                      "THRESHOLD",
                      theme,
                      complab::ui::KnobSize::Large),
      makeupKnob (p.getAPVTS(),
                  CompLab33609AudioProcessor::ParamIDs::makeup,
                  "MAKEUP",
                  theme,
                  complab::ui::KnobSize::Large),
      compRatioKnob (p.getAPVTS(),
                     CompLab33609AudioProcessor::ParamIDs::compRatio,
                     "RATIO",
                     theme,
                     complab::ui::KnobSize::Compact),
      compAttackSwitch (juce::StringArray { "FAST", "SLOW" }, theme),
      compRecoveryKnob (p.getAPVTS(),
                        CompLab33609AudioProcessor::ParamIDs::compRecovery,
                        "RECOVERY",
                        theme,
                        complab::ui::KnobSize::Compact),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      limitInSwitch (juce::StringArray { "OFF", "ON" }, theme),
      limThreshKnob (p.getAPVTS(),
                     CompLab33609AudioProcessor::ParamIDs::limThresh,
                     "LIM THRESH",
                     theme,
                     complab::ui::KnobSize::Compact),
      limAttackSwitch (juce::StringArray { "FAST", "SLOW" }, theme),
      limRecoveryKnob (p.getAPVTS(),
                       CompLab33609AudioProcessor::ParamIDs::limRecovery,
                       "LIM RECOV",
                       theme,
                       complab::ui::KnobSize::Compact),
      scHpfKnob (p.getAPVTS(),
                 CompLab33609AudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      mixKnob (p.getAPVTS(),
               CompLab33609AudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact)
{
    modelSelector.addItemList (complab::diode33609::getDiode33609ModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLab33609AudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab33609AudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab33609AudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (compThreshKnob);
    addAndMakeVisible (makeupKnob);
    addAndMakeVisible (compRatioKnob);

    auto setupTitle = [this] (juce::Label& lbl, const juce::String& text)
    {
        lbl.setText (text, juce::dontSendNotification);
        lbl.setJustificationType (juce::Justification::centred);
        lbl.setColour (juce::Label::textColourId, theme.textSecondary);
        lbl.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        addAndMakeVisible (lbl);
    };

    compInButton.setClickingTogglesState (true);
    compInButton.setColour (juce::TextButton::buttonColourId,   theme.controlBg);
    compInButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    compInButton.setColour (juce::TextButton::textColourOffId,  theme.textSecondary);
    compInButton.setColour (juce::TextButton::textColourOnId,   theme.barBg);
    compInButton.setTooltip ("Enable or bypass Compressor stage independently of Peak Limiter");
    addAndMakeVisible (compInButton);
    compInAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab33609AudioProcessor::ParamIDs::compIn,
        compInButton);

    setupTitle (compAttackTitleLabel, "COMP ATTACK");
    compAttackSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab33609AudioProcessor::ParamIDs::compAttack);
    addAndMakeVisible (compAttackSwitch);

    addAndMakeVisible (compRecoveryKnob);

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

    // Recessed Peak Limiter strip
    setupTitle (limiterTitleLabel, "PEAK LIMITER");
    limitInSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab33609AudioProcessor::ParamIDs::limitIn);
    addAndMakeVisible (limitInSwitch);

    addAndMakeVisible (limThreshKnob);

    setupTitle (limAttackTitleLabel, "LIM ATTACK");
    limAttackSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab33609AudioProcessor::ParamIDs::limAttack);
    addAndMakeVisible (limAttackSwitch);

    addAndMakeVisible (limRecoveryKnob);

    modelCaptionLabel.setJustificationType (juce::Justification::centred);
    modelCaptionLabel.setColour (juce::Label::textColourId, theme.textMuted);
    modelCaptionLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    addAndMakeVisible (modelCaptionLabel);

    // Bottom utility bar
    addAndMakeVisible (scHpfKnob);

    extScButton.setClickingTogglesState (true);
    extScButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    extScButton.setColour (juce::TextButton::textColourOnId, theme.barBg);
    addAndMakeVisible (extScButton);
    extScAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab33609AudioProcessor::ParamIDs::extSidechain,
        extScButton);

    setupTitle (stereoTitleLabel, "STEREO");
    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab33609AudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);
    addAndMakeVisible (mixKnob);

    updateMetersAndCaption();
}

void CompLab33609AudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.setFont (juce::Font (juce::FontOptions (15.5f, juce::Font::bold)));
    g.drawText ("33609", 100, 8, 52, 20, juce::Justification::centredLeft, false);

    // Subtle topology badge (UI only)
    const juce::Rectangle<float> diodeBadge (156.0f, 10.5f, 44.0f, 15.0f);
    g.setColour (theme.accent.withAlpha (0.14f));
    g.fillRoundedRectangle (diodeBadge, 3.5f);
    g.setColour (theme.accent.withAlpha (0.55f));
    g.drawRoundedRectangle (diodeBadge, 3.5f, 1.0f);
    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("DIODE", diodeBadge, juce::Justification::centred, false);

    g.setColour (theme.textMuted);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("HABA THE JUT", 18, 27, 130, 14, juce::Justification::centredLeft, false);

    // Recessed Peak Limiter section frame
    if (! limiterStripBounds.isEmpty())
    {
        const auto rf = limiterStripBounds.toFloat();
        g.setColour (theme.barBg.withAlpha (0.72f));
        g.fillRoundedRectangle (rf, 6.0f);
        g.setColour (theme.border.withAlpha (0.85f));
        g.drawRoundedRectangle (rf.reduced (0.5f), 6.0f, 1.0f);

        const float slotW = rf.getWidth() / 4.0f;
        g.setColour (theme.divider);
        for (int i = 1; i < 4; ++i)
        {
            const float x = rf.getX() + slotW * static_cast<float> (i);
            g.drawLine (x, rf.getY() + 10.0f, x, rf.getBottom() - 10.0f, 1.0f);
        }
    }

    // Bottom utility bar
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

void CompLab33609AudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (208, topBar.getCentreY() - 13, 150, 26);
    presetBar.setBounds          (modelSelector.getRight() + 8,
                                  topBar.getCentreY() - 13,
                                  oversamplingSwitch.getX() - 10 - (modelSelector.getRight() + 8),
                                  26);

    // 2. Bottom utility bar (3 columns: SC HPF + EXT | STEREO | MIX)
    auto bottomBar = bounds.removeFromBottom (kBottomBarHeight).reduced (8, 8);
    const int colW = bottomBar.getWidth() / 3;

    auto col1 = bottomBar.removeFromLeft (colW);
    auto col2 = bottomBar.removeFromLeft (colW);
    auto col3 = bottomBar;

    auto scGroup = col1.withSizeKeepingCentre (164, 84);
    scHpfKnob.setBounds (scGroup.removeFromLeft (104));
    scGroup.removeFromLeft (10);
    extScButton.setBounds (scGroup.withSizeKeepingCentre (48, 24));

    auto stereoArea = col2.withSizeKeepingCentre (118, 54);
    stereoTitleLabel.setBounds (stereoArea.removeFromTop (16));
    stereoArea.removeFromTop (8);
    stereoSwitch.setBounds (stereoArea.removeFromTop (26));

    mixKnob.setBounds (col3.withSizeKeepingCentre (104, 84));

    // 3. Main faceplate
    auto mainArea = bounds.reduced (22, 8);
    const int sideW = 198;

    // Row 1: THRESHOLD | VU | MAKEUP
    auto topRow    = mainArea.removeFromTop (146);
    auto topLeft   = topRow.removeFromLeft (sideW);
    auto topRight  = topRow.removeFromRight (sideW);
    auto topCenter = topRow.reduced (14, 2);

    compThreshKnob.setBounds (topLeft.withSizeKeepingCentre  (148, 144));
    makeupKnob.setBounds     (topRight.withSizeKeepingCentre (148, 144));

    vuMeter.setBounds (topCenter.removeFromTop (118).withSizeKeepingCentre (226, 118));
    topCenter.removeFromTop (4);
    meterModeSwitch.setBounds (topCenter.removeFromTop (22).withSizeKeepingCentre (164, 22));

    mainArea.removeFromTop (4);

    // Caption at bottom
    auto captionRow = mainArea.removeFromBottom (18);
    modelCaptionLabel.setBounds (captionRow);

    mainArea.removeFromBottom (3);

    // Row 3: Recessed PEAK LIMITER strip (4 equal slots)
    limiterStripBounds = mainArea.removeFromBottom (92);
    {
        auto strip = limiterStripBounds.reduced (6, 4);
        const int slotW = strip.getWidth() / 4;

        auto s1 = strip.removeFromLeft (slotW);
        auto s2 = strip.removeFromLeft (slotW);
        auto s3 = strip.removeFromLeft (slotW);
        auto s4 = strip;

        auto limEnableBox = s1.withSizeKeepingCentre (122, 48);
        limiterTitleLabel.setBounds (limEnableBox.removeFromTop (16));
        limEnableBox.removeFromTop (6);
        limitInSwitch.setBounds (limEnableBox.removeFromTop (26));

        limThreshKnob.setBounds (s2.withSizeKeepingCentre (108, 82));

        auto limAtkBox = s3.withSizeKeepingCentre (122, 48);
        limAttackTitleLabel.setBounds (limAtkBox.removeFromTop (16));
        limAtkBox.removeFromTop (6);
        limAttackSwitch.setBounds (limAtkBox.removeFromTop (26));

        limRecoveryKnob.setBounds (s4.withSizeKeepingCentre (108, 82));
    }

    mainArea.removeFromBottom (6);

    // Row 2: Compressor timing (RATIO | COMPRESSOR IN + COMP ATTACK | RECOVERY 6-step)
    auto midRow    = mainArea;
    auto midLeft   = midRow.removeFromLeft (176);
    auto midRight  = midRow.removeFromRight (176);
    auto midCenter = midRow.reduced (6, 0);

    compRatioKnob.setBounds    (midLeft.withSizeKeepingCentre  (112, 86));
    compRecoveryKnob.setBounds (midRight.withSizeKeepingCentre (112, 86));

    auto centerGroup = midCenter.withSizeKeepingCentre (256, 48);
    auto compInBox   = centerGroup.removeFromLeft (96);
    compInBox.removeFromTop (22);
    compInButton.setBounds (compInBox.removeFromTop (26));

    centerGroup.removeFromLeft (32);

    auto atkBox = centerGroup;
    compAttackTitleLabel.setBounds (atkBox.removeFromTop (16));
    atkBox.removeFromTop (6);
    compAttackSwitch.setBounds (atkBox.removeFromTop (26));
}

void CompLab33609AudioProcessorEditor::Faceplate::updateMetersAndCaption()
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

    const int compState = compInButton.getToggleState() ? 1 : 0;
    if (compState != lastCompState)
    {
        lastCompState = compState;
        const bool compOn = (compState == 1);
        const float ca    = compOn ? 1.0f : 0.40f;

        compThreshKnob.getSlider().setEnabled (compOn);
        compRatioKnob.getSlider().setEnabled (compOn);
        compAttackSwitch.setEnabled (compOn);
        compRecoveryKnob.getSlider().setEnabled (compOn);

        compThreshKnob.setAlpha (ca);
        compRatioKnob.setAlpha (ca);
        compAttackTitleLabel.setAlpha (ca);
        compAttackSwitch.setAlpha (ca);
        compRecoveryKnob.setAlpha (ca);
    }

    const int limIdx = limitInSwitch.getSelectedIndex();
    if (limIdx != lastLimState)
    {
        lastLimState = limIdx;
        const bool limOn = (limIdx >= 1);
        limThreshKnob.getSlider().setEnabled (limOn);
        limRecoveryKnob.getSlider().setEnabled (limOn);
        limAttackSwitch.setEnabled (limOn);
        const float a = limOn ? 1.0f : 0.40f;
        limThreshKnob.setAlpha (a);
        limAttackTitleLabel.setAlpha (a);
        limAttackSwitch.setAlpha (a);
        limRecoveryKnob.setAlpha (a);
    }

    const int modelIdx = modelSelector.getSelectedItemIndex();
    if (modelIdx != lastModelIdx)
    {
        lastModelIdx = modelIdx;
        const auto id   = static_cast<complab::diode33609::Diode33609ModelId> (std::max (0, modelIdx));
        const auto prof = complab::diode33609::getDiode33609ModelProfile (id);
        modelCaptionLabel.setText (prof.caption, juce::dontSendNotification);
    }
}

//==============================================================================
CompLab33609AudioProcessorEditor::CompLab33609AudioProcessorEditor (CompLab33609AudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::make33609(),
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

CompLab33609AudioProcessorEditor::~CompLab33609AudioProcessorEditor()
{
    stopTimer();
}

void CompLab33609AudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
