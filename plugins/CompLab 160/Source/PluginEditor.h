/*
  ==============================================================================

    Comp Lab 160
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLab160AudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit CompLab160AudioProcessorEditor (CompLab160AudioProcessor&);
    ~CompLab160AudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLab160AudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLab160AudioProcessor& audioProcessor;
        complab::ui::CompLabTheme theme;

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate (iconic 3-knob 160 layout + OverEasy switch)
        complab::ui::LabeledKnob     thresholdKnob;
        complab::ui::LabeledKnob     compressionKnob;
        complab::ui::LabeledKnob     outputKnob;
        juce::Label                  kneeTitleLabel;
        complab::ui::SegmentedSwitch overEasySwitch;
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

        int lastDisplayedModel = -1;

        juce::Rectangle<int> thresholdLedBounds;
        float ledBelowGlow    = 0.0f;
        float ledOverEasyGlow = 0.0f;
        float ledAboveGlow    = 0.0f;
        bool  ledOverEasyMode = true;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 720;
    static constexpr int kBaseHeight = 430;

    CompLab160AudioProcessor& audioProcessor;
    Faceplate                 faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLab160AudioProcessorEditor)
};
