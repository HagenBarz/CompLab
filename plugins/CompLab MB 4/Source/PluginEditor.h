/*
  ==============================================================================

    Comp Lab MB 4
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/MultibandDisplay.h"
#include "UI/BandStripMeter.h"
#include <array>
#include <memory>

//==============================================================================
class CompLabMB4AudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit CompLabMB4AudioProcessorEditor (CompLabMB4AudioProcessor&);
    ~CompLabMB4AudioProcessorEditor() override;

private:
    class BandStrip : public juce::Component
    {
    public:
        BandStrip (juce::AudioProcessorValueTreeState& apvts,
                   int bandIndex,
                   const juce::String& bandName,
                   const complab::ui::CompLabTheme& themeToUse,
                   juce::Colour bandColourToUse);
        ~BandStrip() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMeter (float signedGainChangeDb);

        void mouseEnter (const juce::MouseEvent&) override;
        void mouseExit  (const juce::MouseEvent&) override;

        std::function<void (int, bool)> onHoverChanged;

    private:
        int                       bandIdx = 0;
        juce::String              title;
        complab::ui::CompLabTheme theme;
        juce::Colour              bandColour;

        juce::TextButton soloButton   { "S" };
        juce::TextButton bypassButton { "B" };
        juce::TextButton extScButton  { "EXT" };

        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> soloAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> extScAttachment;

        complab::mb4::BipolarBandMeter grMeter;

        complab::ui::LabeledKnob threshKnob;
        complab::ui::LabeledKnob ratioKnob;
        complab::ui::LabeledKnob attackKnob;
        complab::ui::LabeledKnob releaseKnob;
        complab::ui::LabeledKnob rangeKnob;
        complab::ui::LabeledKnob gainKnob;

        bool lastBypassState = false;
        bool isHovered       = false;
    };

    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabMB4AudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void updateMetersAndCaption();

    private:
        CompLabMB4AudioProcessor& audioProcessor;
        complab::ui::CompLabTheme theme;

        static std::array<juce::Colour, complab::mb4::kNumBands> getBandColours() noexcept
        {
            return {
                juce::Colour (0xffeb8c34), // 1 LOW    (Warm Amber)
                juce::Colour (0xffd9b44a), // 2 LO-MID (Studio Ochre-Gold)
                juce::Colour (0xff45b8a8), // 3 HI-MID (Clean Petrol-Teal)
                juce::Colour (0xff5ea6e0)  // 4 HIGH   (Crisp Air-Blue)
            };
        }

        // Top bar
        juce::ComboBox                  modelSelector;
        complab::ui::SegmentedSwitch    slopeSwitch;
        complab::ui::PresetBar          presetBar;
        complab::ui::OversamplingButton oversamplingSwitch;
        complab::ui::PowerBypassButton  bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bypassAttachment;

        // Interactive Crossover & Dynamics Scope
        complab::mb4::MultibandDisplay display;

        // 4 Simultaneous Band Strips
        std::array<std::unique_ptr<BandStrip>, complab::mb4::kNumBands> bandStrips;

        // Bottom utility bar (STEREO | MIX | OUTPUT | MASTER METER + CAPTION)
        juce::Label                     stereoTitleLabel;
        complab::ui::SegmentedSwitch    stereoSwitch;
        complab::ui::LabeledKnob        mixKnob;
        complab::ui::LabeledKnob        outputKnob;
        complab::mb4::MasterOutputMeter masterMeter;
        juce::Label                     modelCaptionLabel;

        int      lastDisplayedModel  = -1;
        uint32_t lastMeterCounter    = 0;
        double   lastAudioActiveTime = 0.0;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kBottomBarHeight = 88;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 880;
    static constexpr int kBaseHeight = 590;

    CompLabMB4AudioProcessor& audioProcessor;
    Faceplate                 faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabMB4AudioProcessorEditor)
};
