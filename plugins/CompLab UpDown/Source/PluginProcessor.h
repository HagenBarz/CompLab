/*
  ==============================================================================

    Comp Lab UpDown
    PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DSP/UpDownCompressor.h"

//==============================================================================
class CompLabUpDownAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    struct ParamIDs
    {
        static constexpr const char* model      = "model";
        static constexpr const char* lowLevel   = "lowLevel";
        static constexpr const char* highLevel  = "highLevel";
        static constexpr const char* output     = "output";
        static constexpr const char* floorDb    = "floorDb";
        static constexpr const char* mix          = "mix";
        static constexpr const char* stereoLink   = "stereoLink";
        static constexpr const char* oversampling = "oversampling";
        static constexpr const char* bypass       = "bypass";
    };

    //==============================================================================
    CompLabUpDownAudioProcessor();
    ~CompLabUpDownAudioProcessor() override;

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
    juce::AudioProcessorValueTreeState&      getAPVTS() noexcept           { return apvts; }
    complab::PresetManager&                  getPresetManager() noexcept   { return presetManager; }
    const complab::updown::UpDownMeterData&  getMeterData() const noexcept      { return meterData; }
    const complab::MeterData&                getEmbedMeterData() const noexcept { return embedMeterData; }
    void                                     clearOutputClip() noexcept         { embedMeterData.clearOutputClip(); }
    void                                     setMeterMode (int m) noexcept      { embedMeterData.setMeterMode (m); }

    juce::VST3ClientExtensions* getVST3ClientExtensions() override              { return &reaperEmbeddedVu; }

    int  getLastEditorWidth() const noexcept     { return lastEditorWidth.load (std::memory_order_relaxed); }
    void setLastEditorWidth (int width) noexcept { lastEditorWidth.store (width, std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;
    complab::PresetManager             presetManager;

    complab::updown::UpDownCompressor compressor;
    complab::StereoOversampler        oversampler;
    complab::TransportSeekDetector    seekDetector;
    complab::updown::UpDownMeterData           meterData;
    complab::MeterData                         embedMeterData;
    complab::reaper::ReaperEmbeddedVuExtension reaperEmbeddedVu { embedMeterData, complab::ui::CompLabTheme::makeUpDown(), true };

    double baseSampleRate  = 44100.0;
    int    baseBlockSize   = 512;
    int    currentOsFactor = 1;

    std::atomic<float>* modelParam        = nullptr;
    std::atomic<float>* lowLevelParam     = nullptr;
    std::atomic<float>* highLevelParam    = nullptr;
    std::atomic<float>* outputParam       = nullptr;
    std::atomic<float>* floorDbParam      = nullptr;
    std::atomic<float>* mixParam          = nullptr;
    std::atomic<float>* stereoLinkParam   = nullptr;
    std::atomic<float>* oversamplingParam = nullptr;
    std::atomic<float>* bypassParam       = nullptr;

    std::atomic<int>    lastEditorWidth { 760 };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabUpDownAudioProcessor)
};
