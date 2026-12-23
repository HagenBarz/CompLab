/*
  ==============================================================================

    Comp Lab 4000
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLab4000AudioProcessorEditor::Faceplate::Faceplate (CompLab4000AudioProcessor& p,
                                                       const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      thresholdKnob (p.getAPVTS(),
                     CompLab4000AudioProcessor::ParamIDs::threshold,
                     "THRESHOLD",
                     theme,
                     complab::ui::KnobSize::Large),
      makeupKnob (p.getAPVTS(),
                  CompLab4000AudioProcessor::ParamIDs::makeup,
                  "MAKEUP",
                  theme,
                  complab::ui::KnobSize::Large),
      attackKnob (p.getAPVTS(),
                  CompLab4000AudioProcessor::ParamIDs::attack,
                  "ATTACK",
                  theme,
                  complab::ui::KnobSize::Compact),
      ratioKnob (p.getAPVTS(),
                 CompLab4000AudioProcessor::ParamIDs::ratio,
                 "RATIO",
                 theme,
                 complab::ui::KnobSize::Compact),
      releaseKnob (p.getAPVTS(),
                   CompLab4000AudioProcessor::ParamIDs::release,
                   "RELEASE",
                   theme,
                   complab::ui::KnobSize::Compact),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      scHpfKnob (p.getAPVTS(),
                 CompLab4000AudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      mixKnob (p.getAPVTS(),
               CompLab4000AudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact)
{
    modelSelector.addItemList (complab::bus4000::getBus4000ModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLab4000AudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab4000AudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab4000AudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (thresholdKnob);
    addAndMakeVisible (makeupKnob);
    addAndMakeVisible (attackKnob);
    addAndMakeVisible (ratioKnob);
    addAndMakeVisible (releaseKnob);

    autoReleaseButton.setClickingTogglesState (true);
    autoReleaseButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    autoReleaseButton.setColour (juce::TextButton::textColourOnId, theme.barBg);
    addAndMakeVisible (autoReleaseButton);
    autoReleaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab4000AudioProcessor::ParamIDs::autoRelease,
        autoReleaseButton);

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
        CompLab4000AudioProcessor::ParamIDs::extSidechain,
        extScButton);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab4000AudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (mixKnob);

    updateMetersAndCaption();
}

void CompLab4000AudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("4000", 100, 8, 44, 20, juce::Justification::centredLeft, false);

    // Subtle topology badge (UI only)
    const juce::Rectangle<float> vcaBadge (146.0f, 10.5f, 34.0f, 15.0f);
    g.setColour (theme.accent.withAlpha (0.14f));
    g.fillRoundedRectangle (vcaBadge, 3.5f);
    g.setColour (theme.accent.withAlpha (0.55f));
    g.drawRoundedRectangle (vcaBadge, 3.5f, 1.0f);
    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("VCA", vcaBadge, juce::Justification::centred, false);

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

void CompLab4000AudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (192, topBar.getCentreY() - 13, 150, 26);
    presetBar.setBounds          (modelSelector.getRight() + 8,
                                  topBar.getCentreY() - 13,
                                  oversamplingSwitch.getX() - 10 - (modelSelector.getRight() + 8),
                                  26);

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

    auto mainArea = bounds.reduced (22, 10);
    const int sideW = 198;

    auto topRow    = mainArea.removeFromTop (150);
    auto topLeft   = topRow.removeFromLeft (sideW);
    auto topRight  = topRow.removeFromRight (sideW);
    auto topCenter = topRow.reduced (12, 0);

    thresholdKnob.setBounds (topLeft.withSizeKeepingCentre  (152, 148));
    makeupKnob.setBounds    (topRight.withSizeKeepingCentre (152, 148));

    vuMeter.setBounds (topCenter.removeFromTop (122).withSizeKeepingCentre (226, 122));
    topCenter.removeFromTop (5);
    meterModeSwitch.setBounds (topCenter.removeFromTop (22).withSizeKeepingCentre (164, 22));

    mainArea.removeFromTop (4);

    auto captionRow = mainArea.removeFromBottom (18);
    modelCaptionLabel.setBounds (captionRow);

    auto botRow    = mainArea;
    auto botLeft   = botRow.removeFromLeft (sideW);
    auto botRight  = botRow.removeFromRight (sideW);
    auto botCenter = botRow.reduced (10, 0);

    attackKnob.setBounds  (botLeft.withSizeKeepingCentre  (112, 92));
    ratioKnob.setBounds   (botCenter.withSizeKeepingCentre (112, 92));
    releaseKnob.setBounds (botRight.withSizeKeepingCentre (112, 92));

    const auto relBounds = releaseKnob.getBounds();
    autoReleaseButton.setBounds (relBounds.getX() - 70,
                                 relBounds.getCentreY() - 13,
                                 60,
                                 26);
}

void CompLab4000AudioProcessorEditor::Faceplate::updateMetersAndCaption()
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

    const bool isAuto = autoReleaseButton.getToggleState();
    if (isAuto != lastAutoState)
    {
        lastAutoState = isAuto;
        releaseKnob.getSlider().setEnabled (! isAuto);
        releaseKnob.setAlpha (isAuto ? 0.45f : 1.0f);
    }

    const int modelIdx = modelSelector.getSelectedItemIndex();
    if (modelIdx != lastDisplayedModel)
    {
        lastDisplayedModel = modelIdx;
        const auto id   = static_cast<complab::bus4000::Bus4000ModelId> (std::max (0, modelIdx));
        const auto prof = complab::bus4000::getBus4000ModelProfile (id);
        modelCaptionLabel.setText (prof.caption, juce::dontSendNotification);
    }
}

//==============================================================================
CompLab4000AudioProcessorEditor::CompLab4000AudioProcessorEditor (CompLab4000AudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::make4000(),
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

CompLab4000AudioProcessorEditor::~CompLab4000AudioProcessorEditor()
{
    stopTimer();
}

void CompLab4000AudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
