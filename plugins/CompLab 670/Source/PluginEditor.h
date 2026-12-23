/*
  ==============================================================================

    Comp Lab 670
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLab670AudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit CompLab670AudioProcessorEditor (CompLab670AudioProcessor&);
    ~CompLab670AudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLab670AudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLab670AudioProcessor& audioProcessor;
        complab::ui::CompLabTheme theme;

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate (authentic 670 layout: INPUT | VU | DC THRESHOLD over TIME CONSTANT 1-6)
        complab::ui::LabeledKnob     inputKnob;
        complab::ui::LabeledKnob     dcThresholdKnob;
        juce::Label                  tcTitleLabel;
        complab::ui::SegmentedSwitch tcSwitch;
        complab::ui::AnalogVuMeter   vuMeter;
        complab::ui::SegmentedSwitch meterModeSwitch;
        juce::Label                  modelCaptionLabel;

        // Bottom utility bar (4 columns: SC HPF + EXT | STEREO (LINK/DUAL/M/S) | MIX | OUT TRIM)
        complab::ui::LabeledKnob     scHpfKnob;
        juce::TextButton             extScButton { "EXT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;
        juce::Label                  stereoTitleLabel;
        complab::ui::SegmentedSwitch stereoSwitch;
        complab::ui::LabeledKnob     mixKnob;
        complab::ui::LabeledKnob     outTrimKnob;

        int lastDisplayedModel = -1;
        int lastDisplayedTc    = -1;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 760;
    static constexpr int kBaseHeight = 440;

    CompLab670AudioProcessor& audioProcessor;
    Faceplate                 faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLab670AudioProcessorEditor)
};
