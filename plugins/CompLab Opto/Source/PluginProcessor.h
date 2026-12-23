/*
  ==============================================================================

    Comp Lab Opto
    PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "DSP/OptoCompressor.h"

//==============================================================================
class CompLabOptoAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    struct ParamIDs
    {
        static constexpr const char* model         = "model";
        static constexpr const char* peakReduction = "peakReduction";
        static constexpr const char* gain          = "gain";
        static constexpr const char* mode          = "mode";
        static constexpr const char* emphasis      = "emphasis";
        static constexpr const char* scHpf         = "scHpf";
        static constexpr const char* extSidechain  = "extSidechain";
        static constexpr const char* mix           = "mix";
        static constexpr const char* outTrim       = "outTrim";
        static constexpr const char* stereoLink    = "stereoLink";
        static constexpr const char* oversampling  = "oversampling";
        static constexpr const char* bypass        = "bypass";
    };

    //==============================================================================
    CompLabOptoAudioProcessor();
    ~CompLabOptoAudioProcessor() override;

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
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept             { return apvts; }
    complab::PresetManager&             getPresetManager() noexcept     { return presetManager; }
    const complab::MeterData&           getMeterData() const noexcept   { return meterData; }
    void                                clearOutputClip() noexcept      { meterData.clearOutputClip(); }
    void                                setMeterMode (int m) noexcept   { meterData.setMeterMode (m); }

    juce::VST3ClientExtensions* getVST3ClientExtensions() override      { return &reaperEmbeddedVu; }

    int  getLastEditorWidth() const noexcept       { return lastEditorWidth.load (std::memory_order_relaxed); }
    void setLastEditorWidth (int width) noexcept   { lastEditorWidth.store (width, std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;
    complab::PresetManager             presetManager;

    complab::opto::OptoCompressor compressor;
    complab::StereoOversampler    oversampler;
    complab::MeterData                         meterData;
    complab::reaper::ReaperEmbeddedVuExtension reaperEmbeddedVu { meterData, complab::ui::CompLabTheme::makeOpto(), true };

    double baseSampleRate  = 44100.0;
    int    baseBlockSize   = 512;
    int    currentOsFactor = 1;

    // Lock-free cached raw parameter pointers
    std::atomic<float>* modelParam         = nullptr;
    std::atomic<float>* peakReductionParam = nullptr;
    std::atomic<float>* gainParam          = nullptr;
    std::atomic<float>* modeParam          = nullptr;
    std::atomic<float>* emphasisParam      = nullptr;
    std::atomic<float>* scHpfParam         = nullptr;
    std::atomic<float>* extSidechainParam  = nullptr;
    std::atomic<float>* mixParam           = nullptr;
    std::atomic<float>* outTrimParam       = nullptr;
    std::atomic<float>* stereoLinkParam    = nullptr;
    std::atomic<float>* oversamplingParam  = nullptr;
    std::atomic<float>* bypassParam        = nullptr;

    std::atomic<int>    lastEditorWidth    { 720 };

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompLabOptoAudioProcessor)
};
