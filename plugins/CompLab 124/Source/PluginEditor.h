/*
  ==============================================================================

    Comp Lab 124
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class CompLab124AudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit CompLab124AudioProcessorEditor (CompLab124AudioProcessor&);
    ~CompLab124AudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLab124AudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLab124AudioProcessor& audioProcessor;
        complab::ui::CompLabTheme theme;

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Main faceplate (RS124 layout: [INPUT | VU | OUTPUT] over [HOLD | RECOVERY 1-6 | ATTACK])
        complab::ui::LabeledKnob     inputKnob;
        complab::ui::LabeledKnob     outputKnob;
        complab::ui::LabeledKnob     holdKnob;
        juce::Label                  recoveryTitleLabel;
        complab::ui::SegmentedSwitch recoverySwitch;
        juce::Label                  smashTitleLabel;
        juce::TextButton             smashButton { "SMASH" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> smashAttachment;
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

        int  lastDisplayedModel = -1;
        int  lastDisplayedRec   = -1;
        bool lastSuperFuse      = false;
        bool captionInitialized = false;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 104;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 760;
    static constexpr int kBaseHeight = 440;

    CompLab124AudioProcessor& audioProcessor;
    Faceplate                 faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLab124AudioProcessorEditor)
};
