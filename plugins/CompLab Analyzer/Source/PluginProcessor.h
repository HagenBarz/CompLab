/*
  ==============================================================================

    CompLab Analyzer
    PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DSP/AnalyzerSharedBus.h"
#include "DSP/AnalyzerGenerator.h"
#include "DSP/AnalyzerEngine.h"

//==============================================================================
class CompLabAnalyzerAudioProcessor  : public juce::AudioProcessor
{
public:
    struct ParamIDs
    {
        static constexpr const char* role      = "role";
        static constexpr const char* muteOut   = "muteOut";
        static constexpr const char* alignGain = "alignGain";
        static constexpr const char* showPhase = "showPhase";
    };

    //==============================================================================
    CompLabAnalyzerAudioProcessor();
    ~CompLabAnalyzerAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState&      getAPVTS() noexcept     { return apvts; }
    complab::analyzer::AnalyzerSharedBus&    getSharedBus() noexcept { return *sharedBus; }
    complab::analyzer::InstanceRole          getCurrentRole() const noexcept;

    int  getLastEditorWidth() const noexcept     { return lastEditorWidth.load (std::memory_order_relaxed); }
    void setLastEditorWidth (int width) noexcept { lastEditorWidth.store (width, std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::SharedResourcePointer<complab::analyzer::AnalyzerSharedBus> sharedBus;
    juce::AudioProcessorValueTreeState apvts;

    complab::analyzer::AnalyzerGenerator generator;
    complab::analyzer::AnalyzerEngine    analyzer;

    std::atomic<float>* roleParam      = nullptr;
    std::atomic<float>* muteOutParam   = nullptr;
    std::atomic<int>    lastEditorWidth { 880 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabAnalyzerAudioProcessor)
};
