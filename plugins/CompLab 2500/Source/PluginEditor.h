/*
  ==============================================================================

    Comp Lab 2500
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLab2500AudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit CompLab2500AudioProcessorEditor (CompLab2500AudioProcessor&);
    ~CompLab2500AudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLab2500AudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLab2500AudioProcessor& audioProcessor;
        complab::ui::CompLabTheme  theme;

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate (Row 1: THRESHOLD | VU | MAKEUP + MANUAL/AUTO)
        complab::ui::LabeledKnob     thresholdKnob;
        complab::ui::LabeledKnob     makeupKnob;
        juce::TextButton             makeupModeButton { "MANUAL" };
        std::unique_ptr<juce::ParameterAttachment> makeupModeAttachment;
        complab::ui::AnalogVuMeter   vuMeter;
        complab::ui::SegmentedSwitch meterModeSwitch;

        // Main faceplate (Row 2: ATTACK | RATIO | RELEASE)
        complab::ui::LabeledKnob     attackKnob;
        complab::ui::LabeledKnob     ratioKnob;
        complab::ui::LabeledKnob     releaseKnob;

        // Main faceplate (Row 3: TONE strip - TYPE | KNEE | THRUST)
        juce::Label                  typeTitleLabel;
        complab::ui::SegmentedSwitch typeSwitch;
        juce::Label                  kneeTitleLabel;
        complab::ui::SegmentedSwitch kneeSwitch;
        juce::Label                  thrustTitleLabel;
        complab::ui::SegmentedSwitch thrustSwitch;
        juce::Rectangle<int>         toneStripBounds;

        juce::Label                  modelCaptionLabel;

        // Bottom utility bar (4 columns: SC HPF + EXT | L/R LINK + SHAPE | MIX | OUT TRIM)
        complab::ui::LabeledKnob     scHpfKnob;
        juce::TextButton             extScButton { "EXT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;
        complab::ui::LabeledKnob     linkKnob;
        juce::Label                  linkShapeTitleLabel;
        complab::ui::SegmentedSwitch linkShapeSwitch;
        complab::ui::LabeledKnob     mixKnob;
        complab::ui::LabeledKnob     outTrimKnob;
        std::array<int, 3>           bottomDividerX { 190, 414, 593 };

        int  lastModelIdx     = -1;
        int  lastTypeIdx      = -1;
        int  lastKneeIdx      = -1;
        int  lastThrustIdx    = -1;
        int  lastLinkShapeIdx = -1;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 780;
    static constexpr int kBaseHeight = 500;

    CompLab2500AudioProcessor& audioProcessor;
    Faceplate                  faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLab2500AudioProcessorEditor)
};
