/*
  ==============================================================================

    Comp Lab Spectral
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/SpectralDisplay.h"
#include "UI/SpectralControls.h"

//==============================================================================
class CompLabSpectralAudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit CompLabSpectralAudioProcessorEditor (CompLabSpectralAudioProcessor&);
    ~CompLabSpectralAudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabSpectralAudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLabSpectralAudioProcessor& audioProcessor;
        complab::ui::CompLabTheme      theme;

        // Top bar (Model | PresetBar | FFT 1K/2K/4K | Power)
        juce::ComboBox                           modelSelector;
        complab::ui::PresetBar                   presetBar;
        complab::spectral::FftResolutionButton   fftResButton;
        complab::ui::PowerBypassButton           bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Interactive Spectral Display
        complab::spectral::SpectralDisplay       display;

        // Main control bank
        complab::ui::LabeledKnob                 depthKnob;
        complab::ui::LabeledKnob                 thresholdKnob;
        complab::ui::LabeledKnob                 sharpnessKnob;
        complab::ui::LabeledKnob                 attackKnob;
        complab::ui::LabeledKnob                 releaseKnob;
        complab::ui::LabeledKnob                 tiltKnob;
        juce::TextButton                         deltaButton { "DELTA" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> deltaAttachment;

        // Bottom utility bar (STEREO | EXT | MIX | OUTPUT | METER + CAPTION)
        juce::Label                              stereoTitleLabel;
        complab::ui::SegmentedSwitch             stereoSwitch;
        juce::TextButton                         extScButton { "EXT" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;
        complab::ui::LabeledKnob                 mixKnob;
        complab::ui::LabeledKnob                 outputKnob;
        complab::spectral::SpectralOutputMeter   masterMeter;
        juce::Label                              modelCaptionLabel;

        int      lastDisplayedModel  = -1;
        uint32_t lastMeterCounter    = 0;
        double   lastAudioActiveTime = 0.0;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 88;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 880;
    static constexpr int kBaseHeight = 520;

    CompLabSpectralAudioProcessor& audioProcessor;
    Faceplate                      faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabSpectralAudioProcessorEditor)
};
