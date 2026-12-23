/*
  ==============================================================================

    Comp Lab Opto
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLabOptoAudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit CompLabOptoAudioProcessorEditor (CompLabOptoAudioProcessor&);
    ~CompLabOptoAudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabOptoAudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLabOptoAudioProcessor& audioProcessor;
        complab::ui::CompLabTheme  theme;

        // Top bar (common CompLab header)
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate (LA-2A / LA-3A layout: Gain left, VU center, Peak Reduction right)
        complab::ui::LabeledKnob     gainKnob;
        complab::ui::LabeledKnob     peakReductionKnob;
        complab::ui::SegmentedSwitch modeSwitch;
        complab::ui::AnalogVuMeter   vuMeter;
        complab::ui::SegmentedSwitch meterModeSwitch;
        juce::Label                  modelCaptionLabel;

        // Bottom utility bar (common CompLab strip + Opto R37 Emphasis trimmer)
        complab::ui::LabeledKnob     scHpfKnob;
        juce::TextButton             extScButton { "EXT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;
        complab::ui::LabeledKnob     mixKnob;
        juce::Label                  stereoTitleLabel;
        complab::ui::SegmentedSwitch stereoSwitch;
        complab::ui::LabeledKnob     emphasisKnob;
        complab::ui::LabeledKnob     outTrimKnob;

        int lastDisplayedModel = -1;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 720;
    static constexpr int kBaseHeight = 410;

    CompLabOptoAudioProcessor& audioProcessor;
    Faceplate                  faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabOptoAudioProcessorEditor)
};
