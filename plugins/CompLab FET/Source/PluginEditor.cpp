/*
  ==============================================================================

    Comp Lab FET
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLabFETAudioProcessorEditor::Faceplate::Faceplate (CompLabFETAudioProcessor& p,
                                                      const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      inputKnob (p.getAPVTS(),
                 CompLabFETAudioProcessor::ParamIDs::input,
                 "INPUT",
                 theme,
                 complab::ui::KnobSize::Large),
      outputKnob (p.getAPVTS(),
                  CompLabFETAudioProcessor::ParamIDs::output,
                  "OUTPUT",
                  theme,
                  complab::ui::KnobSize::Large),
      attackKnob (p.getAPVTS(),
                  CompLabFETAudioProcessor::ParamIDs::attack,
                  "ATTACK",
                  theme,
                  complab::ui::KnobSize::Compact),
      releaseKnob (p.getAPVTS(),
                   CompLabFETAudioProcessor::ParamIDs::release,
                   "RELEASE",
                   theme,
                   complab::ui::KnobSize::Compact),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      ratioSwitch (complab::fet::getFetRatioNames(), theme),
      scHpfKnob (p.getAPVTS(),
                 CompLabFETAudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      mixKnob (p.getAPVTS(),
               CompLabFETAudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact)
{
    // Top bar: Model selector & Bypass
    modelSelector.addItemList (complab::fet::getFetModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLabFETAudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabFETAudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabFETAudioProcessor::ParamIDs::bypass,
        bypassButton);

    // Main faceplate controls
    addAndMakeVisible (inputKnob);
    addAndMakeVisible (outputKnob);

    attackKnob.setShowDialScale (true, 1, 7);
    releaseKnob.setShowDialScale (true, 1, 7);
    addAndMakeVisible (attackKnob);
    addAndMakeVisible (releaseKnob);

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

    ratioTitleLabel.setText ("RATIO", juce::dontSendNotification);
    ratioTitleLabel.setJustificationType (juce::Justification::centred);
    ratioTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    ratioTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (ratioTitleLabel);

    ratioSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabFETAudioProcessor::ParamIDs::ratio);
    addAndMakeVisible (ratioSwitch);

    modelCaptionLabel.setJustificationType (juce::Justification::centred);
    modelCaptionLabel.setColour (juce::Label::textColourId, theme.textMuted);
    modelCaptionLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    addAndMakeVisible (modelCaptionLabel);

    // Bottom utility bar controls (left-to-right signal flow: SC HPF + EXT | STEREO | MIX)
    addAndMakeVisible (scHpfKnob);

    extScButton.setClickingTogglesState (true);
    extScButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    extScButton.setColour (juce::TextButton::textColourOnId, theme.barBg);
    addAndMakeVisible (extScButton);
    extScAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabFETAudioProcessor::ParamIDs::extSidechain,
        extScButton);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabFETAudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (mixKnob);

    updateMetersAndCaption();
}

void CompLabFETAudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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

    // Brand mark: "COMPLAB FET" + subtle developer tag
    g.setColour (theme.textSecondary);
    g.setFont (juce::Font (juce::FontOptions (14.5f, juce::Font::bold)));
    g.drawText ("COMPLAB", 18, 8, 84, 20, juce::Justification::centredLeft, false);

    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (15.5f, juce::Font::bold)));
    g.drawText ("FET", 100, 8, 60, 20, juce::Justification::centredLeft, false);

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

    // Subtle vertical dividers between the 3 utility slots
    const float colW = static_cast<float> (bounds.getWidth()) / 3.0f;
    g.setColour (theme.divider);
    for (int i = 1; i < 3; ++i)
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

void CompLabFETAudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (176, topBar.getCentreY() - 13, 156, 26);
    presetBar.setBounds          (modelSelector.getRight() + 8,
                                  topBar.getCentreY() - 13,
                                  oversamplingSwitch.getX() - 10 - (modelSelector.getRight() + 8),
                                  26);

    // 2. Bottom utility bar (3 equal columns: SC HPF + EXT | STEREO | MIX)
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

    // 3. Main faceplate (2 rows: [INPUT | VU | OUTPUT] over [ATTACK | RATIO | RELEASE])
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

    auto botRow    = mainArea;
    auto botLeft   = botRow.removeFromLeft (sideW);
    auto botRight  = botRow.removeFromRight (sideW);
    auto botCenter = botRow.reduced (10, 0);

    attackKnob.setBounds  (botLeft.withSizeKeepingCentre  (140, 112));
    releaseKnob.setBounds (botRight.withSizeKeepingCentre (140, 112));

    auto ratioBox = botCenter.withSizeKeepingCentre (292, 74);
    ratioTitleLabel.setBounds (ratioBox.removeFromTop (16));
    ratioBox.removeFromTop (4);
    ratioSwitch.setBounds (ratioBox.removeFromTop (28));
    ratioBox.removeFromTop (8);
    modelCaptionLabel.setBounds (ratioBox.removeFromTop (18));
}

void CompLabFETAudioProcessorEditor::Faceplate::updateMetersAndCaption()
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
        const auto id = static_cast<complab::fet::FetModelId> (std::max (0, modelIdx));
        modelCaptionLabel.setText (complab::fet::getFetModelProfile (id).caption,
                                   juce::dontSendNotification);
    }
}

//==============================================================================
CompLabFETAudioProcessorEditor::CompLabFETAudioProcessorEditor (CompLabFETAudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::makeFet(),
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

CompLabFETAudioProcessorEditor::~CompLabFETAudioProcessorEditor()
{
    stopTimer();
}

void CompLabFETAudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
