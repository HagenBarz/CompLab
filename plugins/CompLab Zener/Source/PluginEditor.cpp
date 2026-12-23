/*
  ==============================================================================

    Comp Lab Zener
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLabZenerAudioProcessorEditor::Faceplate::Faceplate (CompLabZenerAudioProcessor& p,
                                                        const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      inputKnob (p.getAPVTS(),
                 CompLabZenerAudioProcessor::ParamIDs::input,
                 "INPUT",
                 theme,
                 complab::ui::KnobSize::Large),
      outputKnob (p.getAPVTS(),
                  CompLabZenerAudioProcessor::ParamIDs::output,
                  "OUTPUT",
                  theme,
                  complab::ui::KnobSize::Large),
      modeSwitch (juce::StringArray { "COMP", "LIMIT", "THD" }, theme),
      recoverySwitch (juce::StringArray { "1", "2", "3", "4", "5", "6" }, theme),
      attackKnob (p.getAPVTS(),
                  CompLabZenerAudioProcessor::ParamIDs::attack,
                  "ATTACK",
                  theme,
                  complab::ui::KnobSize::Compact),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      scHpfKnob (p.getAPVTS(),
                 CompLabZenerAudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      mixKnob (p.getAPVTS(),
               CompLabZenerAudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact)
{
    modelSelector.addItemList (complab::zener::getZenerModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLabZenerAudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabZenerAudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabZenerAudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (inputKnob);
    addAndMakeVisible (outputKnob);

    auto setupTitle = [this] (juce::Label& lbl, const juce::String& text)
    {
        lbl.setText (text, juce::dontSendNotification);
        lbl.setJustificationType (juce::Justification::centred);
        lbl.setColour (juce::Label::textColourId, theme.textSecondary);
        lbl.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        addAndMakeVisible (lbl);
    };

    setupTitle (modeTitleLabel, "MODE");
    modeSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabZenerAudioProcessor::ParamIDs::mode);
    addAndMakeVisible (modeSwitch);

    setupTitle (recoveryTitleLabel, "RECOVERY");
    recoverySwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabZenerAudioProcessor::ParamIDs::recovery);
    addAndMakeVisible (recoverySwitch);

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
        CompLabZenerAudioProcessor::ParamIDs::extSidechain,
        extScButton);

    setupTitle (stereoTitleLabel, "STEREO");
    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabZenerAudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);
    addAndMakeVisible (mixKnob);

    updateMetersAndCaption();
}

void CompLabZenerAudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("ZENER", 100, 8, 56, 20, juce::Justification::centredLeft, false);

    // Subtle topology badge (UI only)
    const juce::Rectangle<float> diodeBadge (158.0f, 10.5f, 44.0f, 15.0f);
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

void CompLabZenerAudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (210, topBar.getCentreY() - 13, 148, 26);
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

    // 3. Main faceplate ([INPUT | VU | OUTPUT] over [MODE | RECOVERY 1-6 | ATTACK])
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
    auto botCenter = botRow.reduced (10, 0);

    auto modeBox = botLeft.withSizeKeepingCentre (168, 52);
    modeTitleLabel.setBounds (modeBox.removeFromTop (16));
    modeBox.removeFromTop (6);
    modeSwitch.setBounds (modeBox.removeFromTop (28));

    auto recBox = botCenter.withSizeKeepingCentre (246, 52);
    recoveryTitleLabel.setBounds (recBox.removeFromTop (16));
    recBox.removeFromTop (6);
    recoverySwitch.setBounds (recBox.removeFromTop (28));

    attackKnob.setBounds (botRight.withSizeKeepingCentre (112, 92));
}

void CompLabZenerAudioProcessorEditor::Faceplate::updateMetersAndCaption()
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
    const int modeIdx  = modeSwitch.getSelectedIndex();
    const int recIdx   = recoverySwitch.getSelectedIndex();

    if (modelIdx != lastDisplayedModel || modeIdx != lastDisplayedMode || recIdx != lastDisplayedRec)
    {
        lastDisplayedModel = modelIdx;
        lastDisplayedMode  = modeIdx;
        lastDisplayedRec   = recIdx;

        const bool isThd = (modeIdx == 2);
        attackKnob.getSlider().setEnabled (! isThd);
        recoverySwitch.setEnabled (! isThd);
        const float timingAlpha = isThd ? 0.40f : 1.0f;
        attackKnob.setAlpha (timingAlpha);
        recoveryTitleLabel.setAlpha (timingAlpha);
        recoverySwitch.setAlpha (timingAlpha);

        static const char* kModel[3] = { "EMI TG12413 Zener", "Pushed Zener Hot", "Zener Clean Stage" };
        static const char* kMode[3]  = { "COMP (2.1:1 Punch)", "LIMIT (20:1 Zener Crush)", "THD (Pure Zener Color)" };
        static const char* kRec[6]   = { "50 ms", "120 ms", "250 ms", "500 ms", "1.20 s", "2.50 s" };

        const juce::String text = juce::String (kModel[juce::jlimit (0, 2, modelIdx)])
                                + "  |  " + kMode[juce::jlimit (0, 2, modeIdx)]
                                + (isThd ? "" : (juce::String ("  |  Recovery ") + juce::String (recIdx + 1) + ": " + kRec[juce::jlimit (0, 5, recIdx)]));
        modelCaptionLabel.setText (text, juce::dontSendNotification);
    }
}

//==============================================================================
CompLabZenerAudioProcessorEditor::CompLabZenerAudioProcessorEditor (CompLabZenerAudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::makeZener(),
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

CompLabZenerAudioProcessorEditor::~CompLabZenerAudioProcessorEditor()
{
    stopTimer();
}

void CompLabZenerAudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
