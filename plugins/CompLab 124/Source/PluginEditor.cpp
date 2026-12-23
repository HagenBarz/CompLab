/*
  ==============================================================================

    Comp Lab 124
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLab124AudioProcessorEditor::Faceplate::Faceplate (CompLab124AudioProcessor& p,
                                                      const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      inputKnob (p.getAPVTS(),
                 CompLab124AudioProcessor::ParamIDs::input,
                 "INPUT",
                 theme,
                 complab::ui::KnobSize::Large),
      outputKnob (p.getAPVTS(),
                  CompLab124AudioProcessor::ParamIDs::output,
                  "OUTPUT",
                  theme,
                  complab::ui::KnobSize::Large),
      holdKnob (p.getAPVTS(),
                CompLab124AudioProcessor::ParamIDs::hold,
                "HOLD",
                theme,
                complab::ui::KnobSize::Compact),
      recoverySwitch (juce::StringArray { "1", "2", "3", "4", "5", "6" }, theme),
      attackKnob (p.getAPVTS(),
                  CompLab124AudioProcessor::ParamIDs::attack,
                  "ATTACK",
                  theme,
                  complab::ui::KnobSize::Compact),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      scHpfKnob (p.getAPVTS(),
                 CompLab124AudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      mixKnob (p.getAPVTS(),
               CompLab124AudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact)
{
    modelSelector.addItemList (complab::rs124::getRs124ModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLab124AudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab124AudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab124AudioProcessor::ParamIDs::bypass,
        bypassButton);

    inputKnob.setShowDialScale (true, 0, 10);
    addAndMakeVisible (inputKnob);
    addAndMakeVisible (outputKnob);
    holdKnob.setShowDialScale (true, 0, 10);
    addAndMakeVisible (holdKnob);

    recoveryTitleLabel.setText ("RECOVERY", juce::dontSendNotification);
    recoveryTitleLabel.setJustificationType (juce::Justification::centred);
    recoveryTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    recoveryTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (recoveryTitleLabel);

    recoverySwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab124AudioProcessor::ParamIDs::recovery);
    addAndMakeVisible (recoverySwitch);

    smashTitleLabel.setText ("MODE", juce::dontSendNotification);
    smashTitleLabel.setJustificationType (juce::Justification::centred);
    smashTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    smashTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (smashTitleLabel);

    smashButton.setClickingTogglesState (true);
    smashButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe05832));
    smashButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff0c0e12));
    smashButton.setTooltip ("250 mA Smash mod: ultra-fast coupled Attack/Release + rich odd harmonics");
    addAndMakeVisible (smashButton);
    smashAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab124AudioProcessor::ParamIDs::superFuse,
        smashButton);

    addAndMakeVisible (attackKnob);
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
        CompLab124AudioProcessor::ParamIDs::extSidechain,
        extScButton);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab124AudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (mixKnob);

    updateMetersAndCaption();
}

void CompLab124AudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("124", 100, 8, 34, 20, juce::Justification::centredLeft, false);

    // Subtle topology badge (UI only)
    const juce::Rectangle<float> varimuBadge (138.0f, 10.5f, 58.0f, 15.0f);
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

void CompLab124AudioProcessorEditor::Faceplate::resized()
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

    // 3. Main faceplate ([INPUT | VU | OUTPUT] over [HOLD | RECOVERY 1-6 | ATTACK])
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

    auto botRow    = mainArea;
    auto botLeft   = botRow.removeFromLeft (sideW);
    auto botRight  = botRow.removeFromRight (sideW);
    auto botCenter = botRow.reduced (6, 0);

    holdKnob.setBounds   (botLeft.withSizeKeepingCentre  (124, 96));
    attackKnob.setBounds (botRight.withSizeKeepingCentre (112, 92));

    auto recRow   = botCenter.withSizeKeepingCentre (298, 52);
    auto recBlock = recRow.removeFromLeft (210);
    recRow.removeFromLeft (12);
    auto smashBlock = recRow;

    recoveryTitleLabel.setBounds (recBlock.removeFromTop (16));
    recBlock.removeFromTop (6);
    recoverySwitch.setBounds (recBlock.removeFromTop (28));

    smashTitleLabel.setBounds (smashBlock.removeFromTop (16));
    smashBlock.removeFromTop (6);
    smashButton.setBounds (smashBlock.removeFromTop (28));
}

void CompLab124AudioProcessorEditor::Faceplate::updateMetersAndCaption()
{
    presetBar.syncLabel();

    const auto& meter  = audioProcessor.getMeterData();
    const int   syncedMode = meter.getMeterMode();
    if (meterModeSwitch.getSelectedIndex() != syncedMode)
    {
        meterModeSwitch.setSelectedIndex (syncedMode, false);
        vuMeter.setMode (static_cast<complab::ui::VuMeterMode> (syncedMode));
    }

    const float grDb   = meter.getGainReductionDb();
    const float inDb   = std::max (meter.getInputDbL(), meter.getInputDbR());
    const float outDb  = std::max (meter.getOutputDbL(), meter.getOutputDbR());

    vuMeter.setClippedState (meter.isOutputClipped());
    vuMeter.updateLevels (grDb, inDb, outDb);

    const int  modelIdx = modelSelector.getSelectedItemIndex();
    const int  recIdx   = recoverySwitch.getSelectedIndex();
    const bool sfOn     = smashButton.getToggleState();

    if (! captionInitialized || modelIdx != lastDisplayedModel || recIdx != lastDisplayedRec || sfOn != lastSuperFuse)
    {
        captionInitialized = true;
        lastDisplayedModel = modelIdx;
        lastDisplayedRec   = recIdx;
        lastSuperFuse      = sfOn;

        // Smash overrides Attack & Recovery with coupled ultra-fast pumping
        const float timeAlpha = sfOn ? 0.45f : 1.0f;
        attackKnob.setAlpha (timeAlpha);
        recoverySwitch.setAlpha (timeAlpha);
        recoveryTitleLabel.setAlpha (timeAlpha);

        static const char* kStage[3] = {
            "6BC8 EMI Mod",
            "1958 Altec 436B Tube",
            "124 Dynamics (Clean)"
        };
        static const char* kRecDesc[6] = {
            "Recovery 1: 0.21 s (Snappy)",
            "Recovery 2: 0.49 s (Punchy)",
            "Recovery 3: 1.02 s (Studio Glue)",
            "Recovery 4: 1.95 s (Sustain)",
            "Recovery 5: 3.50 s (Leveling)",
            "Recovery 6: 5.40 s (Lush)"
        };

        const juce::String timingDesc = sfOn
            ? juce::String ("SMASH: ~4.6 ms Atk / ~24 ms Rel | Rich Odd Tube Drive")
            : (juce::String (kRecDesc[juce::jlimit (0, 5, recIdx)]) + "  |  Program Hold");

        const juce::String text = juce::String (kStage[juce::jlimit (0, 2, modelIdx)])
                                + "  |  " + timingDesc;
        modelCaptionLabel.setText (text, juce::dontSendNotification);
    }
}

//==============================================================================
CompLab124AudioProcessorEditor::CompLab124AudioProcessorEditor (CompLab124AudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::make124(),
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

CompLab124AudioProcessorEditor::~CompLab124AudioProcessorEditor()
{
    stopTimer();
}

void CompLab124AudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
