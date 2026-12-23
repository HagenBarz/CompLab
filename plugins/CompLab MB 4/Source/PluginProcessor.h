/*
  ==============================================================================

    Comp Lab MB 4
    PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DSP/MultibandCompressor.h"
#include <array>

//==============================================================================
class CompLabMB4AudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    struct ParamIDs
    {
        static constexpr const char* model        = "model";
        static constexpr const char* slope        = "slope";
        static constexpr const char* xover1       = "xover1";
        static constexpr const char* xover2       = "xover2";
        static constexpr const char* xover3       = "xover3";
        static constexpr const char* mix          = "mix";
        static constexpr const char* output       = "output";
        static constexpr const char* stereoLink   = "stereoLink";
        static constexpr const char* oversampling = "oversampling";
        static constexpr const char* bypass       = "bypass";

        static juce::String bandId (int bandIndex, const char* suffix)
        {
            return "b" + juce::String (bandIndex + 1) + "_" + suffix;
        }
    };

    //==============================================================================
    CompLabMB4AudioProcessor();
    ~CompLabMB4AudioProcessor() override;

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
    const complab::mb4::MultibandMeterData&  getMeterData() const noexcept { return meterData; }

    juce::VST3ClientExtensions* getVST3ClientExtensions() override         { return &reaperEmbeddedVu; }

    int  getLastEditorWidth() const noexcept     { return lastEditorWidth.load (std::memory_order_relaxed); }
    void setLastEditorWidth (int width) noexcept { lastEditorWidth.store (width, std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    //==============================================================================
    struct BandRawParams
    {
        std::atomic<float>* thresh  = nullptr;
        std::atomic<float>* ratio   = nullptr;
        std::atomic<float>* attack  = nullptr;
        std::atomic<float>* release = nullptr;
        std::atomic<float>* range   = nullptr;
        std::atomic<float>* gain    = nullptr;
        std::atomic<float>* solo    = nullptr;
        std::atomic<float>* bypass  = nullptr;
        std::atomic<float>* extSc   = nullptr;
    };

    juce::AudioProcessorValueTreeState apvts;
    complab::PresetManager             presetManager;

    complab::mb4::MultibandCompressor compressor;
    complab::StereoOversampler        oversampler;
    complab::mb4::MultibandMeterData           meterData;
    complab::MeterData                         embedMeterData;
    complab::reaper::ReaperEmbeddedVuExtension reaperEmbeddedVu { embedMeterData, complab::ui::CompLabTheme::makeMb4(), true };

    double baseSampleRate  = 44100.0;
    int    baseBlockSize   = 512;
    int    currentOsFactor = 1;

    std::atomic<float>* modelParam        = nullptr;
    std::atomic<float>* slopeParam        = nullptr;
    std::atomic<float>* xover1Param       = nullptr;
    std::atomic<float>* xover2Param       = nullptr;
    std::atomic<float>* xover3Param       = nullptr;
    std::atomic<float>* mixParam          = nullptr;
    std::atomic<float>* outputParam       = nullptr;
    std::atomic<float>* stereoLinkParam   = nullptr;
    std::atomic<float>* oversamplingParam = nullptr;
    std::atomic<float>* bypassParam       = nullptr;

    std::array<BandRawParams, complab::mb4::kNumBands> bandParams;

    std::atomic<int>    lastEditorWidth   { 880 };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabMB4AudioProcessor)
};
