/*
  ==============================================================================

    Comp Lab UpDown
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLabUpDownAudioProcessorEditor::Faceplate::Faceplate (CompLabUpDownAudioProcessor& p,
                                                         const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      lowLevelKnob (p.getAPVTS(),
                    CompLabUpDownAudioProcessor::ParamIDs::lowLevel,
                    "LOW LEVEL",
                    theme,
                    complab::ui::KnobSize::Large),
      highLevelKnob (p.getAPVTS(),
                     CompLabUpDownAudioProcessor::ParamIDs::highLevel,
                     "HIGH LEVEL",
                     theme,
                     complab::ui::KnobSize::Large),
      upBarMeter (complab::updown::BarDirection::Upward,   "UP", theme),
      dnBarMeter (complab::updown::BarDirection::Downward, "DN", theme),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "OUT", "IN" }, theme),
      floorKnob (p.getAPVTS(),
                 CompLabUpDownAudioProcessor::ParamIDs::floorDb,
                 "UP FLOOR",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      mixKnob (p.getAPVTS(),
               CompLabUpDownAudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact),
      outputKnob (p.getAPVTS(),
                  CompLabUpDownAudioProcessor::ParamIDs::output,
                  "OUTPUT",
                  theme,
                  complab::ui::KnobSize::Compact)
{
    modelSelector.addItemList (complab::updown::getUpDownModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLabUpDownAudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabUpDownAudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabUpDownAudioProcessor::ParamIDs::bypass,
        bypassButton);

    lowLevelKnob.setShowDialScale  (true, 0, 10);
    highLevelKnob.setShowDialScale (true, 0, 10);
    addAndMakeVisible (lowLevelKnob);
    addAndMakeVisible (highLevelKnob);

    lowSubLabel.setText ("UPWARD LIFT", juce::dontSendNotification);
    lowSubLabel.setJustificationType (juce::Justification::centred);
    lowSubLabel.setColour (juce::Label::textColourId, theme.accent.withAlpha (0.85f));
    lowSubLabel.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    addAndMakeVisible (lowSubLabel);

    highSubLabel.setText ("DOWNWARD GR", juce::dontSendNotification);
    highSubLabel.setJustificationType (juce::Justification::centred);
    highSubLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    highSubLabel.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    addAndMakeVisible (highSubLabel);

    addAndMakeVisible (upBarMeter);
    addAndMakeVisible (dnBarMeter);

    vuMeter.setShowClipLed (true);
    vuMeter.setTooltip ("Analog VU meter (click to reset CLIP LED)");
    vuMeter.onClipReset = [this] { audioProcessor.clearOutputClip(); };
    addAndMakeVisible (vuMeter);

    meterModeSwitch.onChange = [this] (int index)
    {
        const int sharedMode = (index == 0) ? 1 : 2; // 1 = Output, 2 = Input
        audioProcessor.setMeterMode (sharedMode);
        vuMeter.setMode (static_cast<complab::ui::VuMeterMode> (sharedMode));
    };
    const int initShared = audioProcessor.getEmbedMeterData().getMeterMode();
    const int initSwitch = (initShared == 2) ? 1 : 0;
    meterModeSwitch.setSelectedIndex (initSwitch, false);
    vuMeter.setMode ((initSwitch == 0) ? complab::ui::VuMeterMode::Output
                                       : complab::ui::VuMeterMode::Input);
    addAndMakeVisible (meterModeSwitch);

    modelCaptionLabel.setJustificationType (juce::Justification::centred);
    modelCaptionLabel.setColour (juce::Label::textColourId, theme.textMuted);
    modelCaptionLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    addAndMakeVisible (modelCaptionLabel);

    addAndMakeVisible (floorKnob);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabUpDownAudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (mixKnob);
    addAndMakeVisible (outputKnob);

    updateMetersAndCaption();
}

void CompLabUpDownAudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("UPDOWN", 100, 8, 90, 20, juce::Justification::centredLeft, false);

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

void CompLabUpDownAudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (190, topBar.getCentreY() - 13, 150, 26);
    presetBar.setBounds          (modelSelector.getRight() + 8,
                                  topBar.getCentreY() - 13,
                                  oversamplingSwitch.getX() - 10 - (modelSelector.getRight() + 8),
                                  26);

    // 2. Bottom utility bar (4 columns: UP FLOOR | STEREO | MIX | OUTPUT)
    auto bottomBar = bounds.removeFromBottom (kBottomBarHeight).reduced (8, 8);
    const int colW = bottomBar.getWidth() / 4;

    auto col1 = bottomBar.removeFromLeft (colW);
    auto col2 = bottomBar.removeFromLeft (colW);
    auto col3 = bottomBar.removeFromLeft (colW);
    auto col4 = bottomBar;

    floorKnob.setBounds (col1.withSizeKeepingCentre (104, 84));

    auto stereoArea = col2.withSizeKeepingCentre (118, 54);
    stereoTitleLabel.setBounds (stereoArea.removeFromTop (16));
    stereoArea.removeFromTop (8);
    stereoSwitch.setBounds (stereoArea.removeFromTop (26));

    mixKnob.setBounds    (col3.withSizeKeepingCentre (104, 84));
    outputKnob.setBounds (col4.withSizeKeepingCentre (104, 84));

    // 3. Main faceplate: mirror-symmetrical [LOW LEVEL] [UP Bar] [Compact VU] [DN Bar] [HIGH LEVEL]
    auto mainArea   = bounds.reduced (20, 10);
    auto captionRow = mainArea.removeFromBottom (18);
    modelCaptionLabel.setBounds (captionRow);

    mainArea.removeFromBottom (4);

    const int cx = mainArea.getCentreX();
    const int cy = mainArea.getCentreY();

    // Compact center VU (226 px wide) + OUT/IN switch below
    auto vuCol = juce::Rectangle<int> (cx - 113, cy - 75, 226, 150);
    vuMeter.setBounds (vuCol.removeFromTop (120));
    vuCol.removeFromTop (6);
    meterModeSwitch.setBounds (vuCol.removeFromTop (22).withSizeKeepingCentre (118, 22));

    // Vertical UP & DN bar meters flanking the VU meter
    upBarMeter.setBounds (cx - 114 - 20 - 48, cy - 75, 48, 150);
    dnBarMeter.setBounds (cx + 114 + 20,      cy - 75, 48, 150);

    // LOW LEVEL (left) and HIGH LEVEL (right)
    auto leftCol = juce::Rectangle<int> (cx - 276 - 76, cy - 82, 152, 164);
    lowLevelKnob.setBounds (leftCol.removeFromTop (148));
    lowSubLabel.setBounds  (leftCol.removeFromTop (14));

    auto rightCol = juce::Rectangle<int> (cx + 276 - 76, cy - 82, 152, 164);
    highLevelKnob.setBounds (rightCol.removeFromTop (148));
    highSubLabel.setBounds  (rightCol.removeFromTop (14));
}

void CompLabUpDownAudioProcessorEditor::Faceplate::updateMetersAndCaption()
{
    presetBar.syncLabel();

    const auto& meter  = audioProcessor.getMeterData();
    const float downDb = meter.getDownGrDb();
    const float upDb   = meter.getUpBoostDb();
    const float inDb   = std::max (meter.getInputDbL(), meter.getInputDbR());
    const float outDb  = std::max (meter.getOutputDbL(), meter.getOutputDbR());

    const auto& embedMeter = audioProcessor.getEmbedMeterData();
    const int   sharedMode = embedMeter.getMeterMode();
    if (sharedMode == 1 || sharedMode == 2)
    {
        const int swIdx = (sharedMode == 2) ? 1 : 0;
        if (meterModeSwitch.getSelectedIndex() != swIdx)
        {
            meterModeSwitch.setSelectedIndex (swIdx, false);
            vuMeter.setMode (static_cast<complab::ui::VuMeterMode> (sharedMode));
        }
    }

    upBarMeter.setValueDb (upDb);
    dnBarMeter.setValueDb (downDb);
    vuMeter.setClippedState (embedMeter.isOutputClipped());
    vuMeter.updateLevels  (0.0f, inDb, outDb);

    const int modelIdx = modelSelector.getSelectedItemIndex();
    if (modelIdx != lastDisplayedModel)
    {
        lastDisplayedModel = modelIdx;
        const auto id   = static_cast<complab::updown::UpDownModelId> (std::max (0, modelIdx));
        const auto prof = complab::updown::getUpDownModelProfile (id);
        modelCaptionLabel.setText (prof.caption, juce::dontSendNotification);
    }
}

//==============================================================================
CompLabUpDownAudioProcessorEditor::CompLabUpDownAudioProcessorEditor (CompLabUpDownAudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::makeUpDown(),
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

CompLabUpDownAudioProcessorEditor::~CompLabUpDownAudioProcessorEditor()
{
    stopTimer();
}

void CompLabUpDownAudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
