/*
  ==============================================================================

    Comp Lab FET
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLabFETAudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit CompLabFETAudioProcessorEditor (CompLabFETAudioProcessor&);
    ~CompLabFETAudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabFETAudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLabFETAudioProcessor& audioProcessor;
        complab::ui::CompLabTheme theme;

        // Top bar (common CompLab header)
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate (1176-inspired layout)
        complab::ui::LabeledKnob     inputKnob;
        complab::ui::LabeledKnob     outputKnob;
        complab::ui::LabeledKnob     attackKnob;
        complab::ui::LabeledKnob     releaseKnob;
        complab::ui::AnalogVuMeter   vuMeter;
        complab::ui::SegmentedSwitch meterModeSwitch;
        juce::Label                  ratioTitleLabel;
        complab::ui::SegmentedSwitch ratioSwitch;
        juce::Label                  modelCaptionLabel;

        // Bottom utility bar (common CompLab strip: SC HPF + EXT | STEREO | MIX)
        complab::ui::LabeledKnob     scHpfKnob;
        juce::TextButton             extScButton { "EXT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;
        juce::Label                  stereoTitleLabel;
        complab::ui::SegmentedSwitch stereoSwitch;
        complab::ui::LabeledKnob     mixKnob;

        int lastDisplayedModel = -1;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 760;
    static constexpr int kBaseHeight = 440;

    CompLabFETAudioProcessor& audioProcessor;
    Faceplate                 faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabFETAudioProcessorEditor)
};
