/*
  ==============================================================================

    Comp Lab MB 4
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLabMB4AudioProcessorEditor::BandStrip::BandStrip (juce::AudioProcessorValueTreeState& apvts,
                                                      int bandIndex,
                                                      const juce::String& bandName,
                                                      const complab::ui::CompLabTheme& themeToUse,
                                                      juce::Colour bandColourToUse)
    : bandIdx (bandIndex),
      title (bandName),
      theme (themeToUse),
      bandColour (bandColourToUse),
      grMeter (themeToUse, bandColourToUse),
      threshKnob  (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "thresh"),  "THRESH",  themeToUse, complab::ui::KnobSize::Compact),
      ratioKnob   (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "ratio"),   "RATIO",   themeToUse, complab::ui::KnobSize::Compact),
      attackKnob  (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "attack"),  "ATTACK",  themeToUse, complab::ui::KnobSize::Compact),
      releaseKnob (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "release"), "RELEASE", themeToUse, complab::ui::KnobSize::Compact),
      rangeKnob   (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "range"),   "RANGE",   themeToUse, complab::ui::KnobSize::Compact),
      gainKnob    (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "gain"),    "GAIN",    themeToUse, complab::ui::KnobSize::Compact)
{
    auto setupToggle = [this] (juce::TextButton& btn, juce::Colour onBg, juce::Colour onText)
    {
        btn.setClickingTogglesState (true);
        btn.setColour (juce::TextButton::buttonOnColourId, onBg);
        btn.setColour (juce::TextButton::textColourOnId,   onText);
        addAndMakeVisible (btn);
    };

    setupToggle (soloButton,   juce::Colour (0xffe5b842), theme.barBg);
    setupToggle (bypassButton, theme.bypassActive,        theme.textPrimary);
    setupToggle (extScButton,  bandColour,                theme.barBg);

    soloAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "solo"),   soloButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "bypass"), bypassButton);
    extScAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, CompLabMB4AudioProcessor::ParamIDs::bandId (bandIndex, "extSc"),  extScButton);

    addAndMakeVisible (grMeter);
    addAndMakeVisible (threshKnob);
    addAndMakeVisible (ratioKnob);
    addAndMakeVisible (attackKnob);
    addAndMakeVisible (releaseKnob);
    addAndMakeVisible (rangeKnob);
    addAndMakeVisible (gainKnob);

    addMouseListener (this, true);
}

CompLabMB4AudioProcessorEditor::BandStrip::~BandStrip()
{
    removeMouseListener (this);
}

void CompLabMB4AudioProcessorEditor::BandStrip::paint (juce::Graphics& g)
{
    const auto rf = getLocalBounds().toFloat().reduced (0.5f);

    g.setColour (theme.barBg.withAlpha (isHovered ? 0.72f : 0.56f));
    g.fillRoundedRectangle (rf, 6.0f);

    g.setColour (isHovered ? bandColour.withAlpha (0.55f) : theme.border.withAlpha (0.85f));
    g.drawRoundedRectangle (rf, 6.0f, 1.0f);

    // Subtle colored top accent bar
    g.setColour (bandColour.withAlpha (lastBypassState ? 0.25f : 0.85f));
    g.fillRoundedRectangle (rf.getX() + 6.0f, rf.getY() + 1.0f, rf.getWidth() - 12.0f, 2.5f, 1.0f);

    // Header separator
    const float headerBot = rf.getY() + 28.0f;
    g.setColour (theme.divider.withAlpha (0.8f));
    g.drawHorizontalLine (juce::roundToInt (headerBot), rf.getX() + 6.0f, rf.getRight() - 6.0f);

    // Band title
    g.setColour (lastBypassState ? theme.textMuted : bandColour);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (title, juce::Rectangle<float> (rf.getX() + 8.0f, rf.getY() + 5.0f, 82.0f, 20.0f),
                juce::Justification::centredLeft, false);
}

void CompLabMB4AudioProcessorEditor::BandStrip::resized()
{
    auto b = getLocalBounds().reduced (6, 5);

    // Header row: Band name left (painted), [S | B | EXT] right
    auto header = b.removeFromTop (22);
    extScButton.setBounds  (header.removeFromRight (34).reduced (0, 1));
    header.removeFromRight (3);
    bypassButton.setBounds (header.removeFromRight (24).reduced (0, 1));
    header.removeFromRight (3);
    soloButton.setBounds   (header.removeFromRight (24).reduced (0, 1));

    b.removeFromTop (6);

    // Left slim bipolar GR/Expansion bar meter
    auto meterCol = b.removeFromLeft (14);
    grMeter.setBounds (meterCol.reduced (0, 2));
    b.removeFromLeft (4);

    // 3 rows x 2 columns of Compact LabeledKnobs
    const int colW = b.getWidth() / 2;
    const int rowH = b.getHeight() / 3;

    auto placeRow = [&] (juce::Rectangle<int> row, complab::ui::LabeledKnob& leftK, complab::ui::LabeledKnob& rightK)
    {
        auto lc = row.removeFromLeft (colW);
        leftK.setBounds  (lc.withSizeKeepingCentre  (std::min (92, lc.getWidth()),  std::min (76, lc.getHeight())));
        rightK.setBounds (row.withSizeKeepingCentre (std::min (92, row.getWidth()), std::min (76, row.getHeight())));
    };

    placeRow (b.removeFromTop (rowH), threshKnob, ratioKnob);
    placeRow (b.removeFromTop (rowH), attackKnob, releaseKnob);
    placeRow (b,                      rangeKnob,  gainKnob);
}

void CompLabMB4AudioProcessorEditor::BandStrip::updateMeter (float signedGainChangeDb)
{
    const bool isByp = bypassButton.getToggleState();
    grMeter.setGainChangeDb (signedGainChangeDb, isByp);

    if (isByp != lastBypassState)
    {
        lastBypassState = isByp;
        const float a = isByp ? 0.40f : 1.0f;
        threshKnob.setAlpha  (a);
        ratioKnob.setAlpha   (a);
        attackKnob.setAlpha  (a);
        releaseKnob.setAlpha (a);
        rangeKnob.setAlpha   (a);
        gainKnob.setAlpha    (a);
        repaint();
    }
}

void CompLabMB4AudioProcessorEditor::BandStrip::mouseEnter (const juce::MouseEvent&)
{
    if (! isHovered)
    {
        isHovered = true;
        if (onHoverChanged)
            onHoverChanged (bandIdx, true);
        repaint();
    }
}

void CompLabMB4AudioProcessorEditor::BandStrip::mouseExit (const juce::MouseEvent&)
{
    if (isHovered && ! isMouseOver (true))
    {
        isHovered = false;
        if (onHoverChanged)
            onHoverChanged (bandIdx, false);
        repaint();
    }
}

//==============================================================================
CompLabMB4AudioProcessorEditor::Faceplate::Faceplate (CompLabMB4AudioProcessor& p,
                                                      const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      slopeSwitch (juce::StringArray { "12 dB", "24 dB" }, theme),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      display (p.getAPVTS(),
               { CompLabMB4AudioProcessor::ParamIDs::xover1,
                 CompLabMB4AudioProcessor::ParamIDs::xover2,
                 CompLabMB4AudioProcessor::ParamIDs::xover3 },
               { CompLabMB4AudioProcessor::ParamIDs::bandId (0, "gain"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (1, "gain"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (2, "gain"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (3, "gain") },
               { CompLabMB4AudioProcessor::ParamIDs::bandId (0, "range"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (1, "range"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (2, "range"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (3, "range") },
               { CompLabMB4AudioProcessor::ParamIDs::bandId (0, "solo"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (1, "solo"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (2, "solo"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (3, "solo") },
               { CompLabMB4AudioProcessor::ParamIDs::bandId (0, "bypass"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (1, "bypass"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (2, "bypass"),
                 CompLabMB4AudioProcessor::ParamIDs::bandId (3, "bypass") },
               CompLabMB4AudioProcessor::ParamIDs::slope,
               theme,
               getBandColours()),
      stereoSwitch (juce::StringArray { "LINK", "DUAL" }, theme),
      mixKnob (p.getAPVTS(),
               CompLabMB4AudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact),
      outputKnob (p.getAPVTS(),
                  CompLabMB4AudioProcessor::ParamIDs::output,
                  "OUTPUT",
                  theme,
                  complab::ui::KnobSize::Compact),
      masterMeter (theme)
{
    modelSelector.addItemList (complab::mb4::getMb4ModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLabMB4AudioProcessor::ParamIDs::model,
        modelSelector);

    slopeSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabMB4AudioProcessor::ParamIDs::slope);
    addAndMakeVisible (slopeSwitch);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabMB4AudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLabMB4AudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (display);

    static const char* kTitles[complab::mb4::kNumBands] = { "1 LOW", "2 LO-MID", "3 HI-MID", "4 HIGH" };
    const auto colours = getBandColours();

    for (int b = 0; b < complab::mb4::kNumBands; ++b)
    {
        auto strip = std::make_unique<BandStrip> (audioProcessor.getAPVTS(),
                                                  b,
                                                  kTitles[b],
                                                  theme,
                                                  colours[static_cast<size_t> (b)]);
        strip->onHoverChanged = [this] (int idx, bool entered)
        {
            display.setHighlightedBand (entered ? idx : -1);
        };
        addAndMakeVisible (*strip);
        bandStrips[static_cast<size_t> (b)] = std::move (strip);
    }

    stereoTitleLabel.setText ("STEREO", juce::dontSendNotification);
    stereoTitleLabel.setJustificationType (juce::Justification::centred);
    stereoTitleLabel.setColour (juce::Label::textColourId, theme.textSecondary);
    stereoTitleLabel.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    addAndMakeVisible (stereoTitleLabel);

    stereoSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLabMB4AudioProcessor::ParamIDs::stereoLink);
    addAndMakeVisible (stereoSwitch);

    addAndMakeVisible (mixKnob);
    addAndMakeVisible (outputKnob);
    addAndMakeVisible (masterMeter);

    modelCaptionLabel.setJustificationType (juce::Justification::centredLeft);
    modelCaptionLabel.setColour (juce::Label::textColourId, theme.textMuted);
    modelCaptionLabel.setFont (juce::Font (juce::FontOptions (10.0f)));
    addAndMakeVisible (modelCaptionLabel);

    updateMetersAndCaption();
}

void CompLabMB4AudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("MB 4", 100, 8, 46, 20, juce::Justification::centredLeft, false);

    // Subtle topology badge
    const juce::Rectangle<float> mbBadge (148.0f, 10.5f, 46.0f, 15.0f);
    g.setColour (theme.accent.withAlpha (0.14f));
    g.fillRoundedRectangle (mbBadge, 3.5f);
    g.setColour (theme.accent.withAlpha (0.55f));
    g.drawRoundedRectangle (mbBadge, 3.5f, 1.0f);
    g.setColour (theme.accent);
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("MULTI", mbBadge, juce::Justification::centred, false);

    g.setColour (theme.textMuted);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("HABA THE JUT", 18, 27, 130, 14, juce::Justification::centredLeft, false);

    // Bottom utility bar
    const int bottomY    = bounds.getHeight() - kBottomBarHeight;
    const auto bottomBar = bounds.withTop (bottomY);
    g.setColour (theme.barBg);
    g.fillRect (bottomBar);
    g.setColour (theme.border);
    g.drawHorizontalLine (bottomY, 0.0f, static_cast<float> (bounds.getWidth()));

    // Subtle dividers in bottom bar (after STEREO, MIX, OUTPUT)
    g.setColour (theme.divider);
    for (int x : { 172, 316, 460 })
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

void CompLabMB4AudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar: Brand | Model | Slope (12/24 dB) | Presets | OS | Power
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (204, topBar.getCentreY() - 13, 152, 26);
    slopeSwitch.setBounds        (362, topBar.getCentreY() - 12, 96, 24);
    presetBar.setBounds          (slopeSwitch.getRight() + 8,
                                  topBar.getCentreY() - 13,
                                  oversamplingSwitch.getX() - 10 - (slopeSwitch.getRight() + 8),
                                  26);

    // 2. Bottom utility bar (STEREO | MIX | OUTPUT | MASTER METER + CAPTION)
    auto bottomBar = bounds.removeFromBottom (kBottomBarHeight).reduced (8, 6);

    auto colStereo = bottomBar.removeFromLeft (164);
    auto colMix    = bottomBar.removeFromLeft (144);
    auto colOut    = bottomBar.removeFromLeft (144);
    auto colMeter  = bottomBar.reduced (14, 2);

    auto stereoArea = colStereo.withSizeKeepingCentre (122, 50);
    stereoTitleLabel.setBounds (stereoArea.removeFromTop (15));
    stereoArea.removeFromTop (6);
    stereoSwitch.setBounds (stereoArea.removeFromTop (26));

    mixKnob.setBounds    (colMix.withSizeKeepingCentre (100, 76));
    outputKnob.setBounds (colOut.withSizeKeepingCentre (100, 76));

    masterMeter.setBounds       (colMeter.removeFromTop (52));
    colMeter.removeFromTop (4);
    modelCaptionLabel.setBounds (colMeter);

    // 3. Main faceplate: Crossover & Dynamics Display over 4 equal Band Strips
    auto mainArea = bounds.reduced (18, 10);

    display.setBounds (mainArea.removeFromTop (168));
    mainArea.removeFromTop (8);

    const int gap    = 8;
    const int stripW = (mainArea.getWidth() - gap * (complab::mb4::kNumBands - 1)) / complab::mb4::kNumBands;
    for (int b = 0; b < complab::mb4::kNumBands; ++b)
    {
        auto slot = (b < complab::mb4::kNumBands - 1) ? mainArea.removeFromLeft (stripW) : mainArea;
        bandStrips[static_cast<size_t> (b)]->setBounds (slot);
        if (b < complab::mb4::kNumBands - 1)
            mainArea.removeFromLeft (gap);
    }
}

void CompLabMB4AudioProcessorEditor::Faceplate::updateMetersAndCaption()
{
    presetBar.syncLabel();

    const auto& meter = audioProcessor.getMeterData();
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    const uint32_t ctr = meter.getUpdateCounter();

    if (ctr != lastMeterCounter)
    {
        lastMeterCounter    = ctr;
        lastAudioActiveTime = nowMs;
    }

    const bool audioActive = (ctr > 0) && ((nowMs - lastAudioActiveTime) < 110.0);

    display.updateFromMeterData (meter, audioActive);

    for (int b = 0; b < complab::mb4::kNumBands; ++b)
    {
        const float gc = audioActive ? meter.getBandGainChangeDb (b) : 0.0f;
        bandStrips[static_cast<size_t> (b)]->updateMeter (gc);
    }

    const float outL = audioActive ? meter.getOutputDbL() : -100.0f;
    const float outR = audioActive ? meter.getOutputDbR() : -100.0f;
    const float pk   = audioActive ? meter.getOutputPeak() : 0.0f;
    masterMeter.updateLevels (outL, outR, pk);

    const int modelIdx = modelSelector.getSelectedItemIndex();
    if (modelIdx != lastDisplayedModel)
    {
        lastDisplayedModel = modelIdx;
        const auto id   = static_cast<complab::mb4::Mb4ModelId> (std::max (0, modelIdx));
        const auto prof = complab::mb4::getMb4ModelProfile (id);
        modelCaptionLabel.setText (prof.caption, juce::dontSendNotification);
    }
}

//==============================================================================
CompLabMB4AudioProcessorEditor::CompLabMB4AudioProcessorEditor (CompLabMB4AudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::makeMb4(),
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

CompLabMB4AudioProcessorEditor::~CompLabMB4AudioProcessorEditor()
{
    stopTimer();
}

void CompLabMB4AudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
