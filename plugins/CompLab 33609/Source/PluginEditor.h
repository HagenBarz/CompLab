/*
  ==============================================================================

    Comp Lab 33609
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLab33609AudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit CompLab33609AudioProcessorEditor (CompLab33609AudioProcessor&);
    ~CompLab33609AudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLab33609AudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLab33609AudioProcessor& audioProcessor;
        complab::ui::CompLabTheme   theme;

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Compressor section (Row 1 + Row 2)
        complab::ui::LabeledKnob     compThreshKnob;
        juce::TextButton             compInButton { "COMP IN" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compInAttachment;
        complab::ui::LabeledKnob     makeupKnob;
        complab::ui::LabeledKnob     compRatioKnob;
        juce::Label                  compAttackTitleLabel;
        complab::ui::SegmentedSwitch compAttackSwitch;
        complab::ui::LabeledKnob     compRecoveryKnob;
        complab::ui::AnalogVuMeter   vuMeter;
        complab::ui::SegmentedSwitch meterModeSwitch;

        // Recessed Peak Limiter strip (Row 3)
        juce::Label                  limiterTitleLabel;
        complab::ui::SegmentedSwitch limitInSwitch;
        complab::ui::LabeledKnob     limThreshKnob;
        juce::Label                  limAttackTitleLabel;
        complab::ui::SegmentedSwitch limAttackSwitch;
        complab::ui::LabeledKnob     limRecoveryKnob;
        juce::Rectangle<int>         limiterStripBounds;

        juce::Label                  modelCaptionLabel;

        // Bottom utility bar (SC HPF + EXT | STEREO | MIX)
        complab::ui::LabeledKnob     scHpfKnob;
        juce::TextButton             extScButton { "EXT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;
        juce::Label                  stereoTitleLabel;
        complab::ui::SegmentedSwitch stereoSwitch;
        complab::ui::LabeledKnob     mixKnob;

        int  lastModelIdx  = -1;
        int  lastCompState = -1;
        int  lastLimState  = -1;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 780;
    static constexpr int kBaseHeight = 525;

    CompLab33609AudioProcessor& audioProcessor;
    Faceplate                   faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLab33609AudioProcessorEditor)
};
