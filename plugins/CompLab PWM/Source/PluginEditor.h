/*
  ==============================================================================

    Comp Lab PWM
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLabPWMAudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit CompLabPWMAudioProcessorEditor (CompLabPWMAudioProcessor&);
    ~CompLabPWMAudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabPWMAudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLabPWMAudioProcessor& audioProcessor;
        complab::ui::CompLabTheme theme;

        // Top bar (Model | Presets | OS | Power)
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate ([THRESHOLD | VU | MAKEUP] over [ATTACK | RATIO | AUTO + DECAY])
        complab::ui::LabeledKnob     thresholdKnob;
        complab::ui::LabeledKnob     makeupKnob;
        complab::ui::LabeledKnob     attackKnob;
        complab::ui::LabeledKnob     ratioKnob;
        complab::ui::LabeledKnob     decayKnob;
        juce::TextButton             autoDecayButton { "AUTO" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoDecayAttachment;
        complab::ui::AnalogVuMeter   vuMeter;
        complab::ui::SegmentedSwitch meterModeSwitch;
        juce::Label                  modelCaptionLabel;

        // Bottom utility bar (SC HPF + EXT | STEREO | MIX)
        complab::ui::LabeledKnob     scHpfKnob;
        juce::TextButton             extScButton { "EXT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;
        juce::Label                  stereoTitleLabel;
        complab::ui::SegmentedSwitch stereoSwitch;
        complab::ui::LabeledKnob     mixKnob;

        int  lastDisplayedModel = -1;
        bool lastAutoState      = false;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 760;
    static constexpr int kBaseHeight = 440;

    CompLabPWMAudioProcessor& audioProcessor;
    Faceplate                 faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabPWMAudioProcessorEditor)
};
