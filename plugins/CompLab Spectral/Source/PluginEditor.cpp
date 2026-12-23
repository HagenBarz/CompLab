/*
  ==============================================================================

    Comp Lab Spectral
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

namespace
{
complab::spectral::SpectralDisplay::ParamBindings makeDisplayBindings()
{
    using P = CompLabSpectralAudioProcessor::ParamIDs;
    complab::spectral::SpectralDisplay::ParamBindings b;
    b.modeId      = P::model;
    b.tiltId      = P::tilt;
    b.lowFocusId  = P::lowFocus;
    b.highFocusId = P::highFocus;
    b.deltaId     = P::delta;
    b.extScId     = P::extSidechain;
    for (int n = 0; n < complab::spectral::kNumNodes; ++n)
    {
        const auto ni = static_cast<size_t> (n);
        b.nodeFreqIds[ni] = P::nodeId (n, "freq");
        b.nodeGainIds[ni] = P::nodeId (n, "gain");
        b.nodeQIds[ni]    = P::nodeId (n, "q");
    }
    return b;
}
} // namespace

//==============================================================================
CompLabSpectralAudioProcessorEditor::Faceplate::Faceplate (CompLabSpectralAudioProcessor& p,
                                                           const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      fftResButton (theme),
      bypassButton (theme),
      display (p.getAPVTS(), makeDisplayBindings(), theme),
      depthKnob (p.getAPVTS(),
                 CompLabSpectralAudioProcessor::ParamIDs::depth,
                 "DEPTH",
                 theme,
                 complab::ui::KnobSize::Large),
      thresholdKnob (p.getAPVTS(),
                     CompLabSpectralAudioProcessor::ParamIDs::threshold,
                     "THRESHOLD",
                     theme,
                     complab::ui::KnobSize::Compact),
      sharpnessKnob (p.getAPVTS(),
                     CompLabSpectralAudioProcessor::ParamIDs::sharpness,
                     "SHARPNESS",
                     theme,
                     complab::ui::KnobSize::Compact),
      attackKnob (p.getAPVTS(),
                  CompLabSpectralAudioProcessor::ParamIDs::attack,
                  "ATTACK",
                  theme,
                  complab::ui::KnobSize::Compact),
      releaseKnob (p.getAPVTS(),
                   CompLabSpectralAudioProcessor::ParamIDs::release,
                   "RELEASE",
                   theme,
                   complab::ui::KnobSize::Compact),
      tiltKnob (p.getAPVTS(),
                CompLabSpectralAudioProcessor::ParamIDs::tilt,
                "TILT",
                theme,
                complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL", "M/S" }, theme),
      mixKnob (p.getAPVTS(),
               CompLabSpectralAudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact),
      outputKnob (p.getAPVTS(),
                  CompLabSpectralAudioProcessor::ParamIDs::output,
                  "OUTPUT",
                  theme,
                  complab::ui::KnobSize::Compact),
      masterMeter (theme)
{
    modelSelector.addItemList (complab::spectral::getSpectralModeNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLabSpectralAudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    fftResButton.attachToParameter (audioProcessor.getAPVTS(), CompLabSpectralAudioProcessor::ParamIDs::fftResolution);
    addAndMakeVisible (fftResButton);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabSpectralAudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (display);

    addAndMakeVisible (depthKnob);
    addAndMakeVisible (thresholdKnob);
    addAndMakeVisible (sharpnessKnob);
    addAndMakeVisible (attackKnob);
    addAndMakeVisible (releaseKnob);
    addAndMakeVisible (tiltKnob);

    deltaButton.setClickingTogglesState (true);
    deltaButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe59b32));
    deltaButton.setColour (juce::TextButton::textColourOnId, theme.barBg);
    deltaButton.setTooltip ("Audition removed spectral signal (Delta)");
    addAndMakeVisible (deltaButton);
    deltaAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabSpectralAudioProcessor::ParamIDs::delta,
        deltaButton);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabSpectralAudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    extScButton.setClickingTogglesState (true);
    extScButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    extScButton.setColour (juce::TextButton::textColourOnId, theme.barBg);
    extScButton.setTooltip ("Use external sidechain input for spectral detector");
    addAndMakeVisible (extScButton);
    extScAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabSpectralAudioProcessor::ParamIDs::extSidechain,
        extScButton);

    addAndMakeVisible (mixKnob);
    addAndMakeVisible (outputKnob);
    addAndMakeVisible (masterMeter);

    modelCaptionLabel.setJustificationType (juce::Justification::centredLeft);
    modelCaptionLabel.setColour (juce::Label::textColourId, theme.textMuted);
    modelCaptionLabel.setFont (juce::Font (juce::FontOptions (10.0f)));
    addAndMakeVisible (modelCaptionLabel);

    updateMetersAndCaption();
}

void CompLabSpectralAudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("SPECTRAL", 100, 8, 84, 20, juce::Justification::centredLeft, false);

    // Subtle topology badge
    const juce::Rectangle<float> fftBadge (186.0f, 10.5f, 34.0f, 15.0f);
    g.setColour (theme.accent.withAlpha (0.14f));
    g.fillRoundedRectangle (fftBadge, 3.5f);
    g.setColour (theme.accent.withAlpha (0.55f));
    g.drawRoundedRectangle (fftBadge, 3.5f, 1.0f);
    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("FFT", fftBadge, juce::Justification::centred, false);

    g.setColour (theme.textMuted);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("HABA THE JUT", 18, 27, 130, 14, juce::Justification::centredLeft, false);

    // Subtle recessed container behind main control bank
    const int bottomY = bounds.getHeight() - kBottomBarHeight;
    const juce::Rectangle<float> ctrlDeck (18.0f, static_cast<float> (kTopBarHeight + 248),
                                           static_cast<float> (bounds.getWidth() - 36),
                                           static_cast<float> (bottomY - (kTopBarHeight + 256)));
    if (ctrlDeck.getHeight() > 40.0f)
    {
        g.setColour (theme.barBg.withAlpha (0.52f));
        g.fillRoundedRectangle (ctrlDeck, 6.0f);
        g.setColour (theme.border.withAlpha (0.75f));
        g.drawRoundedRectangle (ctrlDeck.reduced (0.5f), 6.0f, 1.0f);
    }

    // Bottom utility bar
    const auto bottomBar = bounds.withTop (bottomY);
    g.setColour (theme.barBg);
    g.fillRect (bottomBar);
    g.setColour (theme.border);
    g.drawHorizontalLine (bottomY, 0.0f, static_cast<float> (bounds.getWidth()));

    // Subtle dividers in bottom bar
    g.setColour (theme.divider);
    for (int x : { 236, 368, 500 })
        g.drawVerticalLine (x, static_cast<float> (bottomY + 12), static_cast<float> (bounds.getHeight() - 12));

    auto drawScrew = [&] (float cx, float cy)
    {
        g.setColour (juce::Colour (0xff121418));
        g.fillEllipse (cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);
        g.setColour (theme.border.withAlpha (0.75f));
        g.drawEllipse (cx - 3.5f, cy - 3.5f, 7.0f, 7.0f, 1.0f);
        g.drawLine (cx - 2.0f, cy - 1.3f, cx + 2.0f, cy + 1.3f, 1.0f);
    };

    const float screwTop = static_cast<float> (kTopBarHeight + 10);
    const float screwBot = static_cast<float> (bottomY - 10);
    drawScrew (10.0f, screwTop);
    drawScrew (static_cast<float> (bounds.getWidth() - 10), screwTop);
    drawScrew (10.0f, screwBot);
    drawScrew (static_cast<float> (bounds.getWidth() - 10), screwBot);
}

void CompLabSpectralAudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar: Brand | Mode | PresetBar | FFT 1K/2K/4K | Power
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds  (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    fftResButton.setBounds  (bypassButton.getX() - 66, topBar.getCentreY() - 13, 58, 26);
    modelSelector.setBounds (230, topBar.getCentreY() - 13, 166, 26);
    presetBar.setBounds     (modelSelector.getRight() + 8,
                             topBar.getCentreY() - 13,
                             fftResButton.getX() - 10 - (modelSelector.getRight() + 8),
                             26);

    // 2. Bottom utility bar (STEREO + EXT | MIX | OUTPUT | MASTER METER + CAPTION)
    auto bottomBar = bounds.removeFromBottom (kBottomBarHeight).reduced (8, 6);

    auto colStereo = bottomBar.removeFromLeft (228);
    auto colMix    = bottomBar.removeFromLeft (132);
    auto colOut    = bottomBar.removeFromLeft (132);
    auto colMeter  = bottomBar.reduced (14, 2);

    auto stereoGroup = colStereo.withSizeKeepingCentre (208, 50);
    auto stereoLeft  = stereoGroup.removeFromLeft (152);
    stereoTitleLabel.setBounds (stereoLeft.removeFromTop (15));
    stereoLeft.removeFromTop (6);
    stereoSwitch.setBounds (stereoLeft.removeFromTop (26));
    stereoGroup.removeFromLeft (8);
    extScButton.setBounds (stereoGroup.withSizeKeepingCentre (46, 26).translated (0, 9));

    mixKnob.setBounds    (colMix.withSizeKeepingCentre (100, 76));
    outputKnob.setBounds (colOut.withSizeKeepingCentre (100, 76));

    masterMeter.setBounds       (colMeter.removeFromTop (52));
    colMeter.removeFromTop (4);
    modelCaptionLabel.setBounds (colMeter);

    // 3. Main faceplate: Interactive Spectral Display over Control Bank
    auto mainArea = bounds.reduced (18, 10);

    display.setBounds (mainArea.removeFromTop (230));
    mainArea.removeFromTop (10);

    auto ctrlRow = mainArea.reduced (8, 2);
    auto depthCol = ctrlRow.removeFromLeft (164);
    depthKnob.setBounds (depthCol.withSizeKeepingCentre (162, 114));

    auto deltaCol = ctrlRow.removeFromRight (84);
    deltaButton.setBounds (deltaCol.withSizeKeepingCentre (72, 32));

    const int knobColW = ctrlRow.getWidth() / 5;
    auto placeCompact = [&] (complab::ui::LabeledKnob& k)
    {
        auto slot = ctrlRow.removeFromLeft (knobColW);
        k.setBounds (slot.withSizeKeepingCentre (110, 96));
    };

    placeCompact (thresholdKnob);
    placeCompact (sharpnessKnob);
    placeCompact (attackKnob);
    placeCompact (releaseKnob);
    tiltKnob.setBounds (ctrlRow.withSizeKeepingCentre (110, 96));
}

void CompLabSpectralAudioProcessorEditor::Faceplate::updateMetersAndCaption()
{
    presetBar.syncLabel();

    auto& meter        = audioProcessor.getMeterData();
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    const uint32_t ctr = meter.getUpdateCounter();

    if (ctr != lastMeterCounter)
    {
        lastMeterCounter    = ctr;
        lastAudioActiveTime = nowMs;
    }

    const bool audioActive = (ctr > 0) && ((nowMs - lastAudioActiveTime) < 150.0);

    display.updateFromMeterData (meter, audioActive);

    const float consumedPeak = meter.consumeOutputPeak();
    const float outL = audioActive ? meter.getOutputDbL() : -100.0f;
    const float outR = audioActive ? meter.getOutputDbR() : -100.0f;
    const float pk   = audioActive ? consumedPeak         : 0.0f;
    const float gr   = audioActive ? meter.getMaxGrDb()   : 0.0f;
    masterMeter.updateLevels (outL, outR, pk, gr);

    const int modelIdx = modelSelector.getSelectedItemIndex();
    if (modelIdx != lastDisplayedModel)
    {
        lastDisplayedModel = modelIdx;
        const auto id   = static_cast<complab::spectral::SpectralModeId> (std::max (0, modelIdx));
        const auto prof = complab::spectral::getSpectralModeProfile (id);
        modelCaptionLabel.setText (prof.caption, juce::dontSendNotification);
    }
}

//==============================================================================
CompLabSpectralAudioProcessorEditor::CompLabSpectralAudioProcessorEditor (CompLabSpectralAudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::makeSpectral(),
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

CompLabSpectralAudioProcessorEditor::~CompLabSpectralAudioProcessorEditor()
{
    stopTimer();
}

void CompLabSpectralAudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
