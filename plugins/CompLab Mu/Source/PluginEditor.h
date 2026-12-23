/*
  ==============================================================================

    Comp Lab Mu
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLabMuAudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit CompLabMuAudioProcessorEditor (CompLabMuAudioProcessor&);
    ~CompLabMuAudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabMuAudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLabMuAudioProcessor&  audioProcessor;
        complab::ui::CompLabTheme theme;

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate ([INPUT | VU | OUTPUT] over [THRESHOLD | MODE | ATTACK | RECOVERY])
        complab::ui::LabeledKnob     inputKnob;
        complab::ui::LabeledKnob     outputKnob;
        complab::ui::LabeledKnob     thresholdKnob;
        juce::Label                  modeTitleLabel;
        complab::ui::SegmentedSwitch modeSwitch;
        complab::ui::LabeledKnob     attackKnob;
        complab::ui::LabeledKnob     recoveryKnob;
        complab::ui::AnalogVuMeter   vuMeter;
        complab::ui::SegmentedSwitch meterModeSwitch;
        juce::Label                  modelCaptionLabel;

        // Bottom utility bar (SC HPF + EXT | STEREO (LINK/DUAL/M/S) | MIX)
        complab::ui::LabeledKnob     scHpfKnob;
        juce::TextButton             extScButton { "EXT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;
        juce::Label                  stereoTitleLabel;
        complab::ui::SegmentedSwitch stereoSwitch;
        complab::ui::LabeledKnob     mixKnob;

        complab::mu::MuModelProfile activeProfile;
        int lastDisplayedModel = -1;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 760;
    static constexpr int kBaseHeight = 440;

    CompLabMuAudioProcessor& audioProcessor;
    Faceplate                faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabMuAudioProcessorEditor)
};
