/*
  ==============================================================================

    Comp Lab Spectral
    PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DSP/SpectralEngine.h"
#include <array>

//==============================================================================
class CompLabSpectralAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    struct ParamIDs
    {
        static constexpr const char* model         = "model";
        static constexpr const char* fftResolution = "fftResolution";
        static constexpr const char* depth         = "depth";
        static constexpr const char* threshold     = "threshold";
        static constexpr const char* sharpness     = "sharpness";
        static constexpr const char* attack        = "attack";
        static constexpr const char* release       = "release";
        static constexpr const char* tilt          = "tilt";
        static constexpr const char* lowFocus      = "lowFocus";
        static constexpr const char* highFocus     = "highFocus";
        static constexpr const char* stereoLink    = "stereoLink";
        static constexpr const char* extSidechain  = "extSidechain";
        static constexpr const char* delta         = "delta";
        static constexpr const char* mix           = "mix";
        static constexpr const char* output        = "output";
        static constexpr const char* bypass        = "bypass";

        static juce::String nodeId (int nodeIndex, const char* suffix)
        {
            return "n" + juce::String (nodeIndex + 1) + "_" + suffix;
        }
    };

    //==============================================================================
    CompLabSpectralAudioProcessor();
    ~CompLabSpectralAudioProcessor() override;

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
    juce::AudioProcessorValueTreeState&          getAPVTS() noexcept           { return apvts; }
    complab::PresetManager&                      getPresetManager() noexcept   { return presetManager; }
    complab::spectral::SpectralMeterData&        getMeterData() noexcept       { return meterData; }
    const complab::spectral::SpectralMeterData&  getMeterData() const noexcept { return meterData; }

    juce::VST3ClientExtensions* getVST3ClientExtensions() override             { return &reaperEmbeddedVu; }

    int  getLastEditorWidth() const noexcept     { return lastEditorWidth.load (std::memory_order_relaxed); }
    void setLastEditorWidth (int width) noexcept { lastEditorWidth.store (width, std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    //==============================================================================
    struct NodeRawParams
    {
        std::atomic<float>* freq = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q    = nullptr;
    };

    juce::AudioProcessorValueTreeState apvts;
    complab::PresetManager             presetManager;

    complab::spectral::SpectralEngine    engine;
    complab::TransportSeekDetector       seekDetector;
    complab::spectral::SpectralMeterData       meterData;
    complab::MeterData                         embedMeterData;
    complab::reaper::ReaperEmbeddedVuExtension reaperEmbeddedVu { embedMeterData, complab::ui::CompLabTheme::makeSpectral(), true };

    double  baseSampleRate     = 44100.0;
    int     currentResIdx      = 1;

    std::atomic<float>* modelParam        = nullptr;
    std::atomic<float>* fftResParam       = nullptr;
    std::atomic<float>* depthParam        = nullptr;
    std::atomic<float>* thresholdParam    = nullptr;
    std::atomic<float>* sharpnessParam    = nullptr;
    std::atomic<float>* attackParam       = nullptr;
    std::atomic<float>* releaseParam      = nullptr;
    std::atomic<float>* tiltParam         = nullptr;
    std::atomic<float>* lowFocusParam     = nullptr;
    std::atomic<float>* highFocusParam    = nullptr;
    std::atomic<float>* stereoLinkParam   = nullptr;
    std::atomic<float>* extSidechainParam = nullptr;
    std::atomic<float>* deltaParam        = nullptr;
    std::atomic<float>* mixParam          = nullptr;
    std::atomic<float>* outputParam       = nullptr;
    std::atomic<float>* bypassParam       = nullptr;

    std::array<NodeRawParams, complab::spectral::kNumNodes> nodeParams;

    std::atomic<int>    lastEditorWidth   { 880 };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabSpectralAudioProcessor)
};
