/*
  ==============================================================================

    Comp Lab 4000
    PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DSP/Bus4000Compressor.h"

//==============================================================================
class CompLab4000AudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    struct ParamIDs
    {
        static constexpr const char* model       = "model";
        static constexpr const char* threshold   = "threshold";
        static constexpr const char* makeup      = "makeup";
        static constexpr const char* ratio       = "ratio";
        static constexpr const char* attack      = "attack";
        static constexpr const char* release     = "release";
        static constexpr const char* autoRelease = "autoRelease";
        static constexpr const char* scHpf        = "scHpf";
        static constexpr const char* extSidechain = "extSidechain";
        static constexpr const char* mix          = "mix";
        static constexpr const char* stereoLink   = "stereoLink";
        static constexpr const char* oversampling = "oversampling";
        static constexpr const char* bypass       = "bypass";
    };

    //==============================================================================
    CompLab4000AudioProcessor();
    ~CompLab4000AudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;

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
    juce::AudioProcessorParameter* getBypassParameter() const override;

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
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept           { return apvts; }
    complab::PresetManager&             getPresetManager() noexcept   { return presetManager; }
    const complab::MeterData&           getMeterData() const noexcept { return meterData; }
    void                                clearOutputClip() noexcept    { meterData.clearOutputClip(); }
    void                                setMeterMode (int m) noexcept { meterData.setMeterMode (m); }

    juce::VST3ClientExtensions* getVST3ClientExtensions() override    { return &reaperEmbeddedVu; }

    int  getLastEditorWidth() const noexcept     { return lastEditorWidth.load (std::memory_order_relaxed); }
    void setLastEditorWidth (int width) noexcept { lastEditorWidth.store (width, std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;
    complab::PresetManager             presetManager;

    complab::bus4000::Bus4000Compressor compressor;
    complab::StereoOversampler          oversampler;
    complab::MeterData                         meterData;
    complab::reaper::ReaperEmbeddedVuExtension reaperEmbeddedVu { meterData, complab::ui::CompLabTheme::make4000(), true };

    double baseSampleRate  = 44100.0;
    int    baseBlockSize   = 512;
    int    currentOsFactor = 1;

    std::atomic<float>* modelParam        = nullptr;
    std::atomic<float>* thresholdParam    = nullptr;
    std::atomic<float>* makeupParam       = nullptr;
    std::atomic<float>* ratioParam        = nullptr;
    std::atomic<float>* attackParam       = nullptr;
    std::atomic<float>* releaseParam      = nullptr;
    std::atomic<float>* autoReleaseParam  = nullptr;
    std::atomic<float>* scHpfParam        = nullptr;
    std::atomic<float>* extSidechainParam = nullptr;
    std::atomic<float>* mixParam          = nullptr;
    std::atomic<float>* stereoLinkParam   = nullptr;
    std::atomic<float>* oversamplingParam = nullptr;
    std::atomic<float>* bypassParam       = nullptr;

    std::atomic<int>    lastEditorWidth  { 760 };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLab4000AudioProcessor)
};
