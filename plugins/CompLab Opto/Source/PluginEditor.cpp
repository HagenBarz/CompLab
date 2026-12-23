/*
  ==============================================================================

    Comp Lab Opto
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLabOptoAudioProcessorEditor::Faceplate::Faceplate (CompLabOptoAudioProcessor& p,
                                                       const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      gainKnob (p.getAPVTS(),
                CompLabOptoAudioProcessor::ParamIDs::gain,
                "GAIN",
                theme,
                complab::ui::KnobSize::Large),
      peakReductionKnob (p.getAPVTS(),
                         CompLabOptoAudioProcessor::ParamIDs::peakReduction,
                         "PEAK REDUCTION",
                         theme,
                         complab::ui::KnobSize::Large),
      modeSwitch (juce::StringArray { "COMP", "LIMIT" }, theme),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      scHpfKnob (p.getAPVTS(),
                 CompLabOptoAudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      mixKnob (p.getAPVTS(),
               CompLabOptoAudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      emphasisKnob (p.getAPVTS(),
                    CompLabOptoAudioProcessor::ParamIDs::emphasis,
                    "R37 EMPHASIS",
                    theme,
                    complab::ui::KnobSize::Compact),
      outTrimKnob (p.getAPVTS(),
                   CompLabOptoAudioProcessor::ParamIDs::outTrim,
                   "OUT TRIM",
                   theme,
                   complab::ui::KnobSize::Compact)
{
    // Top bar: Model selector & Bypass
    modelSelector.addItemList (complab::opto::getOptoModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLabOptoAudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabOptoAudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabOptoAudioProcessor::ParamIDs::bypass,
        bypassButton);

    // Main faceplate controls
    gainKnob.setShowDialScale (true);
    peakReductionKnob.setShowDialScale (true);
    addAndMakeVisible (gainKnob);
    addAndMakeVisible (peakReductionKnob);

    modeSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabOptoAudioProcessor::ParamIDs::mode);
    addAndMakeVisible (modeSwitch);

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

    // Bottom utility bar controls
    addAndMakeVisible (scHpfKnob);

    extScButton.setClickingTogglesState (true);
    extScButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    extScButton.setColour (juce::TextButton::textColourOnId, theme.barBg);
    addAndMakeVisible (extScButton);
    extScAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabOptoAudioProcessor::ParamIDs::extSidechain,
        extScButton);

    addAndMakeVisible (mixKnob);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabOptoAudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (emphasisKnob);
    addAndMakeVisible (outTrimKnob);

    updateMetersAndCaption();
}

void CompLabOptoAudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();

    // 1. Main faceplate background with subtle vertical studio-metal gradient
    juce::ColourGradient panelGrad (theme.panelBgLight, 0.0f, static_cast<float> (kTopBarHeight),
                                    theme.panelBg,      0.0f, static_cast<float> (bounds.getHeight() - kBottomBarHeight),
                                    false);
    g.setGradientFill (panelGrad);
    g.fillRect (bounds);

    // 2. Top bar
    const auto topBar = bounds.withHeight (kTopBarHeight);
    g.setColour (theme.barBg);
    g.fillRect (topBar);
    g.setColour (theme.border);
    g.drawHorizontalLine (kTopBarHeight - 1, 0.0f, static_cast<float> (bounds.getWidth()));

    // Brand mark: "COMPLAB OPTO" + subtle developer tag
    g.setColour (theme.textSecondary);
    g.setFont (juce::Font (juce::FontOptions (14.5f, juce::Font::bold)));
    g.drawText ("COMPLAB", 18, 8, 84, 20, juce::Justification::centredLeft, false);

    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (15.5f, juce::Font::bold)));
    g.drawText ("OPTO", 100, 8, 60, 20, juce::Justification::centredLeft, false);

    g.setColour (theme.textMuted);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("HABA THE JUT", 18, 27, 130, 14, juce::Justification::centredLeft, false);

    // 3. Bottom utility bar
    const int bottomY    = bounds.getHeight() - kBottomBarHeight;
    const auto bottomBar = bounds.withTop (bottomY);
    g.setColour (theme.barBg);
    g.fillRect (bottomBar);
    g.setColour (theme.border);
    g.drawHorizontalLine (bottomY, 0.0f, static_cast<float> (bounds.getWidth()));

    // Subtle vertical dividers between the 5 utility slots
    const float colW = static_cast<float> (bounds.getWidth()) / 5.0f;
    g.setColour (theme.divider);
    for (int i = 1; i < 5; ++i)
    {
        const int x = juce::roundToInt (colW * static_cast<float> (i));
        g.drawVerticalLine (x, static_cast<float> (bottomY + 14),
                            static_cast<float> (bounds.getHeight() - 14));
    }

    // 4. Subtle corner rack screws on faceplate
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

void CompLabOptoAudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (170, topBar.getCentreY() - 13, 154, 26);
    presetBar.setBounds          (modelSelector.getRight() + 8,
                                  topBar.getCentreY() - 13,
                                  oversamplingSwitch.getX() - 10 - (modelSelector.getRight() + 8),
                                  26);

    // 2. Bottom utility bar (5 equal columns, left-to-right signal flow:
    //    Sidechain [SC HPF + EXT | R37 EMPHASIS] | STEREO | Output [MIX | OUT TRIM])
    auto bottomBar = bounds.removeFromBottom (kBottomBarHeight).reduced (8, 8);
    const int colW = bottomBar.getWidth() / 5;

    auto col1 = bottomBar.removeFromLeft (colW);
    auto col2 = bottomBar.removeFromLeft (colW);
    auto col3 = bottomBar.removeFromLeft (colW);
    auto col4 = bottomBar.removeFromLeft (colW);
    auto col5 = bottomBar;

    auto scGroup = col1.withSizeKeepingCentre (136, 84);
    scHpfKnob.setBounds (scGroup.removeFromLeft (92));
    scGroup.removeFromLeft (4);
    extScButton.setBounds (scGroup.withSizeKeepingCentre (40, 24));
    emphasisKnob.setBounds (col2.withSizeKeepingCentre (104, 84));

    auto stereoArea = col3.withSizeKeepingCentre (112, 54);
    stereoTitleLabel.setBounds (stereoArea.removeFromTop (16));
    stereoArea.removeFromTop (8);
    stereoSwitch.setBounds (stereoArea.removeFromTop (26));

    mixKnob.setBounds (col4.withSizeKeepingCentre (104, 84));
    outTrimKnob.setBounds (col5.withSizeKeepingCentre (104, 84));

    // 3. Main faceplate (Gain left | VU center | Peak Reduction right)
    auto mainArea  = bounds.reduced (20, 12);
    const int sideW = 198;

    auto leftCol   = mainArea.removeFromLeft (sideW);
    auto rightCol  = mainArea.removeFromRight (sideW);
    auto centerCol = mainArea.reduced (10, 4);

    // Left column: GAIN + COMP/LIMIT
    gainKnob.setBounds (leftCol.removeFromTop (182).withSizeKeepingCentre (184, 180));
    leftCol.removeFromTop (10);
    modeSwitch.setBounds (leftCol.removeFromTop (28).withSizeKeepingCentre (132, 26));

    // Right column: PEAK REDUCTION
    peakReductionKnob.setBounds (rightCol.removeFromTop (182).withSizeKeepingCentre (184, 180));

    // Center column: VU Meter + GR/OUT/IN switch + Model caption
    centerCol.removeFromTop (14);
    vuMeter.setBounds (centerCol.removeFromTop (126).withSizeKeepingCentre (226, 126));
    centerCol.removeFromTop (12);
    meterModeSwitch.setBounds (centerCol.removeFromTop (26).withSizeKeepingCentre (168, 24));
    centerCol.removeFromTop (6);
    modelCaptionLabel.setBounds (centerCol.removeFromTop (18));
}

void CompLabOptoAudioProcessorEditor::Faceplate::updateMetersAndCaption()
{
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
    presetBar.syncLabel();

    const int modelIdx = modelSelector.getSelectedItemIndex();
    if (modelIdx != lastDisplayedModel)
    {
        lastDisplayedModel = modelIdx;
        const auto id   = static_cast<complab::opto::OptoModelId> (std::max (0, modelIdx));
        const auto prof = complab::opto::getOptoModelProfile (id);
        modelCaptionLabel.setText (prof.caption, juce::dontSendNotification);
    }
}

//==============================================================================
CompLabOptoAudioProcessorEditor::CompLabOptoAudioProcessorEditor (CompLabOptoAudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::makeOpto(),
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

CompLabOptoAudioProcessorEditor::~CompLabOptoAudioProcessorEditor()
{
    stopTimer();
}

void CompLabOptoAudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
