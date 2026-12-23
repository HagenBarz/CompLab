/*
  ==============================================================================

    Comp Lab 160
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLab160AudioProcessorEditor::Faceplate::Faceplate (CompLab160AudioProcessor& p,
                                                      const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      thresholdKnob (p.getAPVTS(),
                     CompLab160AudioProcessor::ParamIDs::threshold,
                     "THRESHOLD",
                     theme,
                     complab::ui::KnobSize::Large),
      compressionKnob (p.getAPVTS(),
                       CompLab160AudioProcessor::ParamIDs::compression,
                       "COMPRESSION",
                       theme,
                       complab::ui::KnobSize::Compact),
      outputKnob (p.getAPVTS(),
                  CompLab160AudioProcessor::ParamIDs::output,
                  "OUTPUT",
                  theme,
                  complab::ui::KnobSize::Large),
      overEasySwitch (juce::StringArray { "HARD", "OVER EASY" }, theme),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      scHpfKnob (p.getAPVTS(),
                 CompLab160AudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      mixKnob (p.getAPVTS(),
               CompLab160AudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact)
{
    modelSelector.addItemList (complab::dbx160::getDbx160ModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLab160AudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab160AudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab160AudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (thresholdKnob);
    addAndMakeVisible (compressionKnob);
    addAndMakeVisible (outputKnob);

    // Support typing "inf" for brickwall INF:1 compression in addition to numeric ratios
    compressionKnob.setValueFormatter (
        [] (double v)
        {
            if (v >= 49.5)
                return juce::String ("INF : 1");
            return juce::String (v, 1) + " : 1";
        },
        [] (const juce::String& raw) -> std::optional<double>
        {
            const auto trimmed = raw.trim().toLowerCase();
            if (trimmed.startsWith ("inf"))
                return 50.0;
            auto cleaned = trimmed.upToFirstOccurrenceOf (":", false, false)
                                  .replaceCharacter (',', '.')
                                  .retainCharacters ("0123456789.");
            if (! cleaned.containsAnyOf ("0123456789"))
                return std::nullopt;
            return cleaned.getDoubleValue();
        });

    kneeTitleLabel.setText ("KNEE", juce::dontSendNotification);
    kneeTitleLabel.setJustificationType (juce::Justification::centred);
    kneeTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    kneeTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (kneeTitleLabel);

    overEasySwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab160AudioProcessor::ParamIDs::overEasy);
    addAndMakeVisible (overEasySwitch);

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
        CompLab160AudioProcessor::ParamIDs::extSidechain,
        extScButton);

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab160AudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (mixKnob);

    updateMetersAndCaption();
}

void CompLab160AudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("160", 100, 8, 34, 20, juce::Justification::centredLeft, false);

    // Subtle topology badge (UI only)
    const juce::Rectangle<float> vcaBadge (136.0f, 10.5f, 34.0f, 15.0f);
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

    // Classic dbx 160 threshold LED trio: BELOW (green) | OE (yellow) | ABOVE (red)
    if (! thresholdLedBounds.isEmpty())
    {
        const auto strip = thresholdLedBounds.toFloat();
        g.setColour (juce::Colour (0xff101216));
        g.fillRoundedRectangle (strip, 5.0f);
        g.setColour (theme.border.withAlpha (0.85f));
        g.drawRoundedRectangle (strip.reduced (0.5f), 5.0f, 1.0f);

        auto drawLedSlot = [&] (float slotX, float slotW,
                                juce::Colour onCol, juce::Colour offCol,
                                float glow, const char* label, bool enabled)
        {
            const float cx = slotX + slotW * 0.5f;
            const float cy = strip.getY() + 9.5f;
            const float r  = 3.8f;

            // Recessed bezel
            g.setColour (juce::Colour (0xff07080a));
            g.fillEllipse (cx - r - 1.3f, cy - r - 1.3f, (r + 1.3f) * 2.0f, (r + 1.3f) * 2.0f);

            const float effectiveGlow = enabled ? std::clamp (glow, 0.0f, 1.0f) : 0.0f;
            if (effectiveGlow > 0.02f)
            {
                juce::ColourGradient halo (onCol.withAlpha (0.55f * effectiveGlow), cx, cy,
                                           onCol.withAlpha (0.0f), cx + 10.5f, cy, true);
                g.setGradientFill (halo);
                g.fillEllipse (cx - 10.5f, cy - 10.5f, 21.0f, 21.0f);
            }

            const auto ledCol = offCol.interpolatedWith (onCol, effectiveGlow);
            g.setColour (ledCol);
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

            if (effectiveGlow > 0.15f)
            {
                g.setColour (juce::Colours::white.withAlpha (0.55f * effectiveGlow));
                g.fillEllipse (cx - 1.5f, cy - 1.9f, 2.2f, 1.8f);
            }

            g.setColour (enabled
                             ? theme.textSecondary.interpolatedWith (onCol, 0.45f * effectiveGlow)
                             : theme.textMuted.withAlpha (0.45f));
            g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
            g.drawText (label,
                        juce::roundToInt (slotX),
                        juce::roundToInt (strip.getY() + 15.0f),
                        juce::roundToInt (slotW),
                        11,
                        juce::Justification::centred,
                        false);
        };

        const float slotW = strip.getWidth() / 3.0f;
        drawLedSlot (strip.getX(),               slotW, juce::Colour (0xff2de36d), juce::Colour (0xff143320), ledBelowGlow,    "BELOW", true);
        drawLedSlot (strip.getX() + slotW,       slotW, juce::Colour (0xfff6c734), juce::Colour (0xff342b12), ledOverEasyGlow, "OE",    ledOverEasyMode);
        drawLedSlot (strip.getX() + slotW * 2.0f, slotW, juce::Colour (0xfff2483c), juce::Colour (0xff381614), ledAboveGlow,    "ABOVE", true);
    }
}

void CompLab160AudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (180, topBar.getCentreY() - 13, 142, 26);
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

    // 3. Main faceplate (classic 3-knob 160 layout + OverEasy toggle)
    auto mainArea = bounds.reduced (22, 10);

    auto captionRow = mainArea.removeFromBottom (18);
    modelCaptionLabel.setBounds (captionRow);

    const int sideW = 194;
    auto topRow    = mainArea.removeFromTop (148);
    auto topLeft   = topRow.removeFromLeft (sideW);
    auto topRight  = topRow.removeFromRight (sideW);
    auto topCenter = topRow.reduced (10, 0);

    thresholdKnob.setBounds (topLeft.withSizeKeepingCentre  (152, 148));
    outputKnob.setBounds    (topRight.withSizeKeepingCentre (152, 148));

    vuMeter.setBounds (topCenter.removeFromTop (118).withSizeKeepingCentre (226, 118));
    topCenter.removeFromTop (5);
    meterModeSwitch.setBounds (topCenter.removeFromTop (22).withSizeKeepingCentre (164, 22));

    auto botRow    = mainArea;
    auto botLeft   = botRow.removeFromLeft (sideW);
    botRow.removeFromRight (sideW);
    auto botCenter = botRow;

    auto leftCtrl = botLeft.withSizeKeepingCentre (156, 82);
    thresholdLedBounds = leftCtrl.removeFromTop (27);
    leftCtrl.removeFromTop (7);
    kneeTitleLabel.setBounds (leftCtrl.removeFromTop (15));
    leftCtrl.removeFromTop (5);
    overEasySwitch.setBounds (leftCtrl.removeFromTop (26));

    compressionKnob.setBounds (botCenter.withSizeKeepingCentre (118, 92));
}

void CompLab160AudioProcessorEditor::Faceplate::updateMetersAndCaption()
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

    // Update dbx 160 threshold LEDs (instant hit + smooth ~70 ms release glow)
    const int  zone     = audioProcessor.getThresholdZone();
    const bool oeActive = audioProcessor.isOverEasyEnabled();

    const float prevBelow = ledBelowGlow;
    const float prevOe    = ledOverEasyGlow;
    const float prevAbove = ledAboveGlow;
    const bool  prevMode  = ledOverEasyMode;

    ledBelowGlow    = (zone == 1) ? 1.0f : (ledBelowGlow    * 0.72f);
    ledOverEasyGlow = (zone == 2) ? 1.0f : (ledOverEasyGlow * 0.72f);
    ledAboveGlow    = (zone == 3) ? 1.0f : (ledAboveGlow    * 0.72f);
    if (ledBelowGlow    < 0.01f) ledBelowGlow    = 0.0f;
    if (ledOverEasyGlow < 0.01f) ledOverEasyGlow = 0.0f;
    if (ledAboveGlow    < 0.01f) ledAboveGlow    = 0.0f;
    ledOverEasyMode = oeActive;

    if (prevMode != ledOverEasyMode
     || std::abs (ledBelowGlow    - prevBelow) > 0.005f
     || std::abs (ledOverEasyGlow - prevOe)    > 0.005f
     || std::abs (ledAboveGlow    - prevAbove) > 0.005f)
    {
        repaint (thresholdLedBounds);
    }

    const int modelIdx = modelSelector.getSelectedItemIndex();
    if (modelIdx != lastDisplayedModel)
    {
        lastDisplayedModel = modelIdx;
        const auto id   = static_cast<complab::dbx160::Dbx160ModelId> (std::max (0, modelIdx));
        const auto prof = complab::dbx160::getDbx160ModelProfile (id);
        modelCaptionLabel.setText (prof.caption, juce::dontSendNotification);
    }
}

//==============================================================================
CompLab160AudioProcessorEditor::CompLab160AudioProcessorEditor (CompLab160AudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::make160(),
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

CompLab160AudioProcessorEditor::~CompLab160AudioProcessorEditor()
{
    stopTimer();
}

void CompLab160AudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
