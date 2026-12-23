/*
  ==============================================================================

    Comp Lab 2500
    PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLab2500AudioProcessorEditor::Faceplate::Faceplate (CompLab2500AudioProcessor& p,
                                                       const complab::ui::CompLabTheme& themeToUse)
    : audioProcessor (p),
      theme (themeToUse),
      presetBar (p.getPresetManager(), theme),
      oversamplingSwitch (theme),
      bypassButton (theme),
      thresholdKnob (p.getAPVTS(),
                     CompLab2500AudioProcessor::ParamIDs::threshold,
                     "THRESHOLD",
                     theme,
                     complab::ui::KnobSize::Large),
      makeupKnob (p.getAPVTS(),
                  CompLab2500AudioProcessor::ParamIDs::makeup,
                  "MAKEUP",
                  theme,
                  complab::ui::KnobSize::Large),
      vuMeter (theme),
      meterModeSwitch (juce::StringArray { "GR", "OUT", "IN" }, theme),
      attackKnob (p.getAPVTS(),
                  CompLab2500AudioProcessor::ParamIDs::attack,
                  "ATTACK",
                  theme,
                  complab::ui::KnobSize::Compact),
      ratioKnob (p.getAPVTS(),
                 CompLab2500AudioProcessor::ParamIDs::ratio,
                 "RATIO",
                 theme,
                 complab::ui::KnobSize::Compact),
      releaseKnob (p.getAPVTS(),
                   CompLab2500AudioProcessor::ParamIDs::release,
                   "RELEASE",
                   theme,
                   complab::ui::KnobSize::Compact),
      typeSwitch (juce::StringArray { "OLD", "NEW" }, theme),
      kneeSwitch (juce::StringArray { "HARD", "MED", "SOFT" }, theme),
      thrustSwitch (juce::StringArray { "NORM", "MED", "LOUD" }, theme),
      scHpfKnob (p.getAPVTS(),
                 CompLab2500AudioProcessor::ParamIDs::scHpf,
                 "SC HPF",
                 theme,
                 complab::ui::KnobSize::Compact),
      linkKnob (p.getAPVTS(),
                CompLab2500AudioProcessor::ParamIDs::link,
                "L/R LINK",
                theme,
                complab::ui::KnobSize::Compact),
      linkShapeSwitch (juce::StringArray { "OFF", "HP", "LP", "BP" }, theme),
      mixKnob (p.getAPVTS(),
               CompLab2500AudioProcessor::ParamIDs::mix,
               "MIX",
               theme,
               complab::ui::KnobSize::Compact),
      outTrimKnob (p.getAPVTS(),
                   CompLab2500AudioProcessor::ParamIDs::outTrim,
                   "OUT TRIM",
                   theme,
                   complab::ui::KnobSize::Compact)
{
    modelSelector.addItemList (complab::api2500::getApi2500ModelNames(), 1);
    modelSelector.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (modelSelector);
    modelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.getAPVTS(),
        CompLab2500AudioProcessor::ParamIDs::model,
        modelSelector);

    addAndMakeVisible (presetBar);

    oversamplingSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab2500AudioProcessor::ParamIDs::oversampling);
    addAndMakeVisible (oversamplingSwitch);

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(),
        CompLab2500AudioProcessor::ParamIDs::bypass,
        bypassButton);

    addAndMakeVisible (thresholdKnob);
    addAndMakeVisible (makeupKnob);

    makeupModeButton.setClickingTogglesState (true);
    makeupModeButton.setColour (juce::TextButton::buttonColourId,   theme.controlBg);
    makeupModeButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
    makeupModeButton.setColour (juce::TextButton::textColourOffId,  theme.textSecondary);
    makeupModeButton.setColour (juce::TextButton::textColourOnId,   theme.barBg);
    makeupModeButton.setTooltip ("Toggle Manual Makeup (lit) vs. Auto Makeup (unlit)");
    addAndMakeVisible (makeupModeButton);

    auto applyMakeupModeUi = [this] (bool isManual)
    {
        makeupModeButton.setToggleState (isManual, juce::dontSendNotification);
        makeupModeButton.setButtonText (isManual ? "MANUAL" : "AUTO");
        makeupKnob.getSlider().setEnabled (isManual);
        makeupKnob.setAlpha (isManual ? 1.0f : 0.45f);
    };

    if (auto* param = audioProcessor.getAPVTS().getParameter (CompLab2500AudioProcessor::ParamIDs::autoMakeup))
    {
        makeupModeAttachment = std::make_unique<juce::ParameterAttachment> (
            *param,
            [applyMakeupModeUi] (float newValue)
            {
                const bool isManual = (newValue < 0.5f);
                applyMakeupModeUi (isManual);
            },
            nullptr);
        makeupModeAttachment->sendInitialUpdate();
    }

    makeupModeButton.onClick = [this, applyMakeupModeUi]
    {
        const bool isManual = makeupModeButton.getToggleState();
        applyMakeupModeUi (isManual);
        if (makeupModeAttachment != nullptr)
            makeupModeAttachment->setValueAsCompleteGesture (isManual ? 0.0f : 1.0f);
    };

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

    addAndMakeVisible (attackKnob);
    addAndMakeVisible (ratioKnob);
    addAndMakeVisible (releaseKnob);

    auto setupSectionTitle = [this] (juce::Label& lbl, const juce::String& text)
    {
        lbl.setText (text, juce::dontSendNotification);
        lbl.setJustificationType (juce::Justification::centred);
        lbl.setColour (juce::Label::textColourId, theme.textSecondary);
        lbl.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        addAndMakeVisible (lbl);
    };

    setupSectionTitle (typeTitleLabel,   "TYPE");
    setupSectionTitle (kneeTitleLabel,   "KNEE");
    setupSectionTitle (thrustTitleLabel, "THRUST");

    typeSwitch.attachToParameter   (audioProcessor.getAPVTS(), CompLab2500AudioProcessor::ParamIDs::type);
    kneeSwitch.attachToParameter   (audioProcessor.getAPVTS(), CompLab2500AudioProcessor::ParamIDs::knee);
    thrustSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab2500AudioProcessor::ParamIDs::thrust);

    addAndMakeVisible (typeSwitch);
    addAndMakeVisible (kneeSwitch);
    addAndMakeVisible (thrustSwitch);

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
        CompLab2500AudioProcessor::ParamIDs::extSidechain,
        extScButton);

    addAndMakeVisible (linkKnob);
    setupSectionTitle (linkShapeTitleLabel, "SHAPE");
    linkShapeSwitch.attachToParameter (audioProcessor.getAPVTS(), CompLab2500AudioProcessor::ParamIDs::linkShape);
    addAndMakeVisible (linkShapeSwitch);
    addAndMakeVisible (mixKnob);
    addAndMakeVisible (outTrimKnob);

    updateMetersAndCaption();
}

void CompLab2500AudioProcessorEditor::Faceplate::paint (juce::Graphics& g)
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
    g.drawText ("2500", 100, 8, 44, 20, juce::Justification::centredLeft, false);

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

    // Recessed TONE section frame
    if (! toneStripBounds.isEmpty())
    {
        const auto rf = toneStripBounds.toFloat();
        g.setColour (theme.barBg.withAlpha (0.72f));
        g.fillRoundedRectangle (rf, 6.0f);
        g.setColour (theme.border.withAlpha (0.85f));
        g.drawRoundedRectangle (rf.reduced (0.5f), 6.0f, 1.0f);

        // Subtle section dividers inside TONE strip
        const float thirdW = rf.getWidth() / 3.0f;
        g.setColour (theme.divider);
        for (int i = 1; i < 3; ++i)
        {
            const float x = rf.getX() + thirdW * static_cast<float> (i);
            g.drawLine (x, rf.getY() + 8.0f, x, rf.getBottom() - 8.0f, 1.0f);
        }
    }

    // Bottom utility bar (4 columns)
    const int bottomY    = bounds.getHeight() - kBottomBarHeight;
    const auto bottomBar = bounds.withTop (bottomY);
    g.setColour (theme.barBg);
    g.fillRect (bottomBar);
    g.setColour (theme.border);
    g.drawHorizontalLine (bottomY, 0.0f, static_cast<float> (bounds.getWidth()));

    g.setColour (theme.divider);
    for (int x : bottomDividerX)
    {
        g.drawVerticalLine (x, static_cast<float> (bottomY + 14),
                            static_cast<float> (bounds.getHeight() - 14));
    }

    // Corner rack screws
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

void CompLab2500AudioProcessorEditor::Faceplate::resized()
{
    auto bounds = getLocalBounds();

    // 1. Top bar
    auto topBar = bounds.removeFromTop (kTopBarHeight);
    bypassButton.setBounds       (topBar.getRight() - 42, topBar.getCentreY() - 13, 28, 26);
    oversamplingSwitch.setBounds (bypassButton.getX() - 60, topBar.getCentreY() - 13, 52, 26);
    modelSelector.setBounds      (192, topBar.getCentreY() - 13, 154, 26);
    presetBar.setBounds          (modelSelector.getRight() + 8,
                                  topBar.getCentreY() - 13,
                                  oversamplingSwitch.getX() - 10 - (modelSelector.getRight() + 8),
                                  26);

    // 2. Bottom utility bar (4 columns: SC HPF + EXT | L/R LINK + SHAPE | MIX | OUT TRIM)
    auto bottomBar = bounds.removeFromBottom (kBottomBarHeight).reduced (8, 8);
    const int totalW = bottomBar.getWidth();
    const int col1W  = (totalW * 24) / 100;
    const int col2W  = (totalW * 30) / 100;
    const int col3W  = (totalW - col1W - col2W) / 2;

    auto col1 = bottomBar.removeFromLeft (col1W);
    auto col2 = bottomBar.removeFromLeft (col2W);
    auto col3 = bottomBar.removeFromLeft (col3W);
    auto col4 = bottomBar;

    bottomDividerX = { col1.getRight(), col2.getRight(), col3.getRight() };

    auto scGroup = col1.withSizeKeepingCentre (148, 84);
    scHpfKnob.setBounds (scGroup.removeFromLeft (96));
    scGroup.removeFromLeft (6);
    extScButton.setBounds (scGroup.withSizeKeepingCentre (44, 24));

    auto linkGroup = col2.withSizeKeepingCentre (216, 84);
    linkKnob.setBounds (linkGroup.removeFromLeft (94));
    linkGroup.removeFromLeft (6);
    auto shapeCol = linkGroup.withSizeKeepingCentre (116, 44);
    linkShapeTitleLabel.setBounds (shapeCol.removeFromTop (14));
    shapeCol.removeFromTop (4);
    linkShapeSwitch.setBounds (shapeCol.removeFromTop (24));

    mixKnob.setBounds     (col3.withSizeKeepingCentre (104, 84));
    outTrimKnob.setBounds (col4.withSizeKeepingCentre (104, 84));

    // 3. Main faceplate
    auto mainArea = bounds.reduced (22, 10);
    const int sideW = 198;

    // Row 1: THRESHOLD | VU | MAKEUP + MANUAL/AUTO
    auto topRow    = mainArea.removeFromTop (156);
    auto topLeft   = topRow.removeFromLeft (sideW);
    auto topRight  = topRow.removeFromRight (sideW);
    auto topCenter = topRow.reduced (14, 2);

    thresholdKnob.setBounds (topLeft.withSizeKeepingCentre (152, 148));

    auto makeupCol = topRight.withSizeKeepingCentre (152, 156);
    makeupKnob.setBounds (makeupCol.removeFromTop (132));
    makeupCol.removeFromTop (3);
    makeupModeButton.setBounds (makeupCol.removeFromTop (20).withSizeKeepingCentre (88, 20));

    vuMeter.setBounds (topCenter.removeFromTop (124).withSizeKeepingCentre (226, 124));
    topCenter.removeFromTop (5);
    meterModeSwitch.setBounds (topCenter.removeFromTop (22).withSizeKeepingCentre (164, 22));

    mainArea.removeFromTop (6);

    // Caption at bottom
    auto captionRow = mainArea.removeFromBottom (18);
    modelCaptionLabel.setBounds (captionRow);

    mainArea.removeFromBottom (4);

    // Row 3: Recessed TONE strip (TYPE | KNEE | THRUST)
    toneStripBounds = mainArea.removeFromBottom (52);
    {
        auto strip = toneStripBounds.reduced (8, 5);
        const int segW = strip.getWidth() / 3;

        auto s1 = strip.removeFromLeft (segW);
        auto s2 = strip.removeFromLeft (segW);
        auto s3 = strip;

        auto placeTone = [] (juce::Rectangle<int> area, juce::Label& lbl, complab::ui::SegmentedSwitch& sw, int swWidth)
        {
            lbl.setBounds (area.removeFromTop (15));
            area.removeFromTop (3);
            sw.setBounds (area.removeFromTop (24).withSizeKeepingCentre (swWidth, 24));
        };

        placeTone (s1, typeTitleLabel,   typeSwitch,   136);
        placeTone (s2, kneeTitleLabel,   kneeSwitch,   178);
        placeTone (s3, thrustTitleLabel, thrustSwitch, 184);
    }

    mainArea.removeFromBottom (4);

    // Row 2: ATTACK | RATIO | RELEASE
    auto midRow    = mainArea;
    auto midLeft   = midRow.removeFromLeft (sideW);
    auto midRight  = midRow.removeFromRight (sideW);
    auto midCenter = midRow.reduced (10, 0);

    attackKnob.setBounds  (midLeft.withSizeKeepingCentre   (112, 88));
    ratioKnob.setBounds   (midCenter.withSizeKeepingCentre (112, 88));
    releaseKnob.setBounds (midRight.withSizeKeepingCentre  (112, 88));
}

void CompLab2500AudioProcessorEditor::Faceplate::updateMetersAndCaption()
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

    const int modelIdx     = modelSelector.getSelectedItemIndex();
    const int typeIdx      = typeSwitch.getSelectedIndex();
    const int kneeIdx      = kneeSwitch.getSelectedIndex();
    const int thrustIdx    = thrustSwitch.getSelectedIndex();
    const int linkShapeIdx = linkShapeSwitch.getSelectedIndex();

    if (modelIdx != lastModelIdx || typeIdx != lastTypeIdx || kneeIdx != lastKneeIdx
        || thrustIdx != lastThrustIdx || linkShapeIdx != lastLinkShapeIdx)
    {
        lastModelIdx     = modelIdx;
        lastTypeIdx      = typeIdx;
        lastKneeIdx      = kneeIdx;
        lastThrustIdx    = thrustIdx;
        lastLinkShapeIdx = linkShapeIdx;

        static const char* kStage[2]     = { "2520 + 2503 Iron", "Clean Stage" };
        static const char* kType[2]      = { "OLD Feedback", "NEW Feedforward" };
        static const char* kKnee[3]      = { "HARD Knee", "MED Knee", "SOFT Knee" };
        static const char* kThrust[3]    = { "NORM Flat", "MED Thrust", "LOUD Thrust (10 dB/dec)" };
        static const char* kLinkShape[4] = { "", "  |  Link HP", "  |  Link LP", "  |  Link BP" };

        const juce::String caption = juce::String (kStage[juce::jlimit (0, 1, modelIdx)])
                                   + "  |  " + kType[juce::jlimit (0, 1, typeIdx)]
                                   + "  |  " + kKnee[juce::jlimit (0, 2, kneeIdx)]
                                   + "  |  " + kThrust[juce::jlimit (0, 2, thrustIdx)]
                                   + kLinkShape[juce::jlimit (0, 3, linkShapeIdx)];

        modelCaptionLabel.setText (caption, juce::dontSendNotification);
    }
}

//==============================================================================
CompLab2500AudioProcessorEditor::CompLab2500AudioProcessorEditor (CompLab2500AudioProcessor& p)
    : complab::ui::ScalableAudioProcessorEditor (p,
                                                 complab::ui::CompLabTheme::make2500(),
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

CompLab2500AudioProcessorEditor::~CompLab2500AudioProcessorEditor()
{
    stopTimer();
}

void CompLab2500AudioProcessorEditor::timerCallback()
{
    faceplate.updateMetersAndCaption();
}
