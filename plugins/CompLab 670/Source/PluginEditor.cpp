/*
  ==============================================================================

    Comp Lab 670
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLab670AudioProcessorEditor::Faceplate::Faceplate (CompLab670AudioProcessor& p,
                                                      const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      inputKnob (p.getAPVTS(),
                 CompLab670AudioProcessor::ParamIDs::input,
                 "INPUT",
                 theme,
                 complab::ui::KnobSize::Large),
      dcThresholdKnob (p.getAPVTS(),
                       CompLab670AudioProcessor::ParamIDs::dcThreshold,
                       "DC THRESHOLD",
                       theme,
                       complab::ui::KnobSize::Large),
      tcSwitch (juce::StringArray { "1", "2", "3", "4", "5", "6" }, theme),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      scHpfKnob (p.getAPVTS(),
                 CompLab670AudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL", "M/S" }, theme),
      mixKnob (p.getAPVTS(),
               CompLab670AudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact),
      outTrimKnob (p.getAPVTS(),
                   CompLab670AudioProcessor::ParamIDs::outTrim,
                   "OUT TRIM",
                   theme,
                   complab::ui::KnobSize::Compact)
{
    modelSelector.addItemList (complab::fc670::getFc670ModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLab670AudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab670AudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab670AudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (inputKnob);
    dcThresholdKnob.setShowDialScale (true, 0, 10);
    addAndMakeVisible (dcThresholdKnob);

    tcTitleLabel.setText ("TIME CONSTANT", juce::dontSendNotification);
    tcTitleLabel.setJustificationType (juce::Justification::centred);
    tcTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    tcTitleLabel.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    addAndMakeVisible (tcTitleLabel);

    tcSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab670AudioProcessor::ParamIDs::timeConstant);
    addAndMakeVisible (tcSwitch);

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
        CompLab670AudioProcessor::ParamIDs::extSidechain,
        extScButton);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab670AudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (mixKnob);
    addAndMakeVisible (outTrimKnob);

    updateMetersAndCaption();
}

void CompLab670AudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("670", 100, 8, 34, 20, juce::Justification::centredLeft, false);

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

    const float colW = static_cast<float> (bounds.getWidth()) / 4.0f;
    g.setColour (theme.divider);
    for (int i = 1; i < 4; ++i)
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

void CompLab670AudioProcessorEditor::Faceplate::resized()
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

    // 2. Bottom utility bar (4 columns: SC HPF + EXT | STEREO | MIX | OUT TRIM)
    auto bottomBar = bounds.removeFromBottom (kBottomBarHeight).reduced (8, 8);
    const int colW = bottomBar.getWidth() / 4;

    auto col1 = bottomBar.removeFromLeft (colW);
    auto col2 = bottomBar.removeFromLeft (colW);
    auto col3 = bottomBar.removeFromLeft (colW);
    auto col4 = bottomBar;

    auto scGroup = col1.withSizeKeepingCentre (148, 84);
    scHpfKnob.setBounds (scGroup.removeFromLeft (96));
    scGroup.removeFromLeft (6);
    extScButton.setBounds (scGroup.withSizeKeepingCentre (44, 24));

    auto stereoArea = col2.withSizeKeepingCentre (156, 54);
    stereoTitleLabel.setBounds (stereoArea.removeFromTop (16));
    stereoArea.removeFromTop (8);
    stereoSwitch.setBounds (stereoArea.removeFromTop (26));

    mixKnob.setBounds     (col3.withSizeKeepingCentre (104, 84));
    outTrimKnob.setBounds (col4.withSizeKeepingCentre (104, 84));

    // 3. Main faceplate
    auto mainArea = bounds.reduced (22, 10);
    const int sideW = 198;

    auto topRow    = mainArea.removeFromTop (158);
    auto topLeft   = topRow.removeFromLeft (sideW);
    auto topRight  = topRow.removeFromRight (sideW);
    auto topCenter = topRow.reduced (12, 2);

    inputKnob.setBounds       (topLeft.withSizeKeepingCentre  (156, 152));
    dcThresholdKnob.setBounds (topRight.withSizeKeepingCentre (156, 152));

    vuMeter.setBounds (topCenter.removeFromTop (124).withSizeKeepingCentre (226, 124));
    topCenter.removeFromTop (6);
    meterModeSwitch.setBounds (topCenter.removeFromTop (22).withSizeKeepingCentre (164, 22));

    auto captionRow = mainArea.removeFromBottom (18);
    modelCaptionLabel.setBounds (captionRow);

    auto tcArea = mainArea.withSizeKeepingCentre (340, 56);
    tcTitleLabel.setBounds (tcArea.removeFromTop (17));
    tcArea.removeFromTop (7);
    tcSwitch.setBounds (tcArea.removeFromTop (30));
}

void CompLab670AudioProcessorEditor::Faceplate::updateMetersAndCaption()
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
    const int tcIdx    = tcSwitch.getSelectedIndex();

    if (modelIdx != lastDisplayedModel || tcIdx != lastDisplayedTc)
    {
        lastDisplayedModel = modelIdx;
        lastDisplayedTc    = tcIdx;

        static const char* kStage[2] = { "6386 Push-Pull + UTC Iron", "6386 Dynamics (Clean Stage)" };
        static const char* kTcDesc[6] = {
            "TC 1: 0.2 ms / 0.3 s (Fast)",
            "TC 2: 0.2 ms / 0.8 s (Classic Glue)",
            "TC 3: 0.4 ms / 2.0 s (Smooth)",
            "TC 4: 0.8 ms / 4.5 s (Leveling)",
            "TC 5: 0.4 ms / Auto Dual-Stage",
            "TC 6: 0.2 ms / Abbey Auto Dual-Stage"
        };

        const juce::String text = juce::String (kStage[juce::jlimit (0, 1, modelIdx)])
                                + "  |  " + kTcDesc[juce::jlimit (0, 5, tcIdx)];
        modelCaptionLabel.setText (text, juce::dontSendNotification);
    }
}

//==============================================================================
CompLab670AudioProcessorEditor::CompLab670AudioProcessorEditor (CompLab670AudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::make670(),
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

CompLab670AudioProcessorEditor::~CompLab670AudioProcessorEditor()
{
    stopTimer();
}

void CompLab670AudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
