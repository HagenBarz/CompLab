/*
  ==============================================================================

    Comp Lab Zener
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLabZenerAudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit CompLabZenerAudioProcessorEditor (CompLabZenerAudioProcessor&);
    ~CompLabZenerAudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabZenerAudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLabZenerAudioProcessor& audioProcessor;
        complab::ui::CompLabTheme   theme;

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate ([INPUT | VU | OUTPUT] over [MODE | RECOVERY 1-6 | ATTACK])
        complab::ui::LabeledKnob     inputKnob;
        complab::ui::LabeledKnob     outputKnob;
        juce::Label                  modeTitleLabel;
        complab::ui::SegmentedSwitch modeSwitch;
        juce::Label                  recoveryTitleLabel;
        complab::ui::SegmentedSwitch recoverySwitch;
        complab::ui::LabeledKnob     attackKnob;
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
        int lastDisplayedMode  = -1;
        int lastDisplayedRec   = -1;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 760;
    static constexpr int kBaseHeight = 440;

    CompLabZenerAudioProcessor& audioProcessor;
    Faceplate                   faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabZenerAudioProcessorEditor)
};
