/*
  ==============================================================================

    Comp Lab UpDown
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/UpDownBarMeter.h"

//==============================================================================
class CompLabUpDownAudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit CompLabUpDownAudioProcessorEditor (CompLabUpDownAudioProcessor&);
    ~CompLabUpDownAudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabUpDownAudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLabUpDownAudioProcessor& audioProcessor;
        complab::ui::CompLabTheme    theme;

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate: [LOW LEVEL] [UP Bar] [Compact OUT/IN VU] [DN Bar] [HIGH LEVEL]
        complab::ui::LabeledKnob       lowLevelKnob;
        complab::ui::LabeledKnob       highLevelKnob;
        juce::Label                    lowSubLabel;
        juce::Label                    highSubLabel;
        complab::updown::UpDownBarMeter upBarMeter;
        complab::updown::UpDownBarMeter dnBarMeter;
        complab::ui::AnalogVuMeter     vuMeter;
        complab::ui::SegmentedSwitch   meterModeSwitch;
        juce::Label                    modelCaptionLabel;

        // Bottom utility bar (4 columns: UP FLOOR | STEREO | MIX | OUTPUT)
        complab::ui::LabeledKnob     floorKnob;
        juce::Label                  stereoTitleLabel;
        complab::ui::SegmentedSwitch stereoSwitch;
        complab::ui::LabeledKnob     mixKnob;
        complab::ui::LabeledKnob     outputKnob;

        int lastDisplayedModel = -1;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 760;
    static constexpr int kBaseHeight = 370;

    CompLabUpDownAudioProcessor& audioProcessor;
    Faceplate                    faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabUpDownAudioProcessorEditor)
};
