/*
  ==============================================================================

    CompLab Analyzer
    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/AnalyzerDisplay.h"
#include <array>

//==============================================================================
class CompLabAnalyzerAudioProcessorEditor  : public complab::ui::ScalableAudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit CompLabAnalyzerAudioProcessorEditor (CompLabAnalyzerAudioProcessor&);
    ~CompLabAnalyzerAudioProcessorEditor() override;

private:
    class Faceplate : public juce::Component
    {
    public:
        Faceplate (CompLabAnalyzerAudioProcessor& processor, const complab::ui::CompLabTheme& themeToUse);

        void paint (juce::Graphics&) override;
        void resized() override;
        void pollSharedBus();

    private:
        void selectMode (complab::analyzer::TestMode newMode);
        void updateContextControlsVisibility();
        void copyMeasurementReportToClipboard();
        void paintReadoutCard (juce::Graphics& g,
                               juce::Rectangle<float> area,
                               const char* title,
                               juce::Colour accent,
                               const complab::analyzer::SlotSnapshot& snap,
                               bool slotActive) const;

        CompLabAnalyzerAudioProcessor& audioProcessor;
        complab::ui::CompLabTheme      theme;

        // Top bar
        complab::ui::SegmentedSwitch roleSwitch;
        juce::TextButton             muteOutButton { "MUTE OUT" };
        juce::TextButton             freezeButton  { "FREEZE" };
        juce::TextButton             clearRefButton { "CLR" };
        juce::TextButton             copyButton    { "COPY DATA" };
        juce::TextButton             toggleAButton { "A" };
        juce::TextButton             toggleBButton { "B" };
        juce::TextButton             toggleRefButton { "R" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteOutAttachment;

        // Mode tabs (Transfer, Envelope, Harmonics, Sidechain, Linear, Stereo)
        std::array<juce::TextButton, 6> modeButtons;

        // Context controls (mode-specific)
        juce::TextButton transferSpeedBtn  { "PRECISE" };
        juce::TextButton alignGainBtn      { "ALIGN GAIN" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> alignGainAttachment;

        juce::TextButton envMemoryBtn      { "MEMORY" };
        juce::ComboBox   envBurstBox;

        juce::TextButton harmImdBtn        { "IMD" };
        juce::ComboBox   harmFreqBox;
        juce::ComboBox   harmLevelBox;

        juce::ComboBox   scLevelBox;

        juce::TextButton showPhaseBtn      { "PHASE" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> showPhaseAttachment;

        juce::ComboBox   stereoBurstBox;

        // Main Scope
        complab::analyzer::AnalyzerDisplay display;

        // Cached snapshots & presence tracking
        complab::analyzer::TestMode     cachedMode = complab::analyzer::TestMode::Transfer;
        complab::analyzer::SlotSnapshot snapA;
        complab::analyzer::SlotSnapshot snapB;
        complab::analyzer::SlotSnapshot snapRef;

        uint64_t lastGenHb    = 0;
        uint64_t lastSlotAHb  = 0;
        uint64_t lastSlotBHb  = 0;
        double   lastGenMs    = -10000.0;
        double   lastSlotAMs  = -10000.0;
        double   lastSlotBMs  = -10000.0;
        bool     genAlive     = false;
        bool     slotAAlive   = false;
        bool     slotBAlive   = false;
        bool     hasRef       = false;
        double   copyFlashEnd = 0.0;

        static constexpr int kTopBarHeight    = 48;
        static constexpr int kModeBarHeight   = 36;
        static constexpr int kBottomBarHeight = 88;
    };

    void timerCallback() override;

    static constexpr int kBaseWidth  = 880;
    static constexpr int kBaseHeight = 540;

    CompLabAnalyzerAudioProcessor& audioProcessor;
    Faceplate                      faceplate;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabAnalyzerAudioProcessorEditor)
};
