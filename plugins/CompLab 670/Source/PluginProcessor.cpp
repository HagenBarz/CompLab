/*
  ==============================================================================

    Comp Lab 670
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> create670FactoryPresets()
{
    using P = CompLab670AudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init Vintage", {
            { P::model, 0.0f }, { P::input, 0.0f }, { P::dcThreshold, 3.5f }, { P::timeConstant, 1.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        // Mastering
        { "Mastering", "Master Bus Warmth TC2", {
            { P::model, 0.0f }, { P::input, 3.0f }, { P::dcThreshold, 4.0f }, { P::timeConstant, 1.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -1.0f }
        }},
        { "Mastering", "Lat-Vert M-S Master Glue", {
            { P::model, 0.0f }, { P::input, 3.5f }, { P::dcThreshold, 4.5f }, { P::timeConstant, 4.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 2.0f }, { P::mix, 100.0f }, { P::outTrim, -1.2f }
        }},
        { "Mastering", "Vinyl Cutting Warmth TC3", {
            { P::model, 0.0f }, { P::input, 4.0f }, { P::dcThreshold, 5.0f }, { P::timeConstant, 2.0f },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 2.0f }, { P::mix, 100.0f }, { P::outTrim, -1.5f }
        }},
        { "Mastering", "Clean 670 Precision", {
            { P::model, 1.0f }, { P::input, 2.5f }, { P::dcThreshold, 3.0f }, { P::timeConstant, 2.0f },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -0.8f }
        }},
        { "Mastering", "Dual-Mono Stereo Openness", {
            { P::model, 0.0f }, { P::input, 3.0f }, { P::dcThreshold, 3.8f }, { P::timeConstant, 4.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 1.0f }, { P::mix, 100.0f }, { P::outTrim, -1.0f }
        }},
        // Mix Bus
        { "Mix Bus", "Abbey Auto Glue TC6", {
            { P::model, 0.0f }, { P::input, 5.0f }, { P::dcThreshold, 5.0f }, { P::timeConstant, 5.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -2.0f }
        }},
        { "Mix Bus", "Rock & Soul Bus Density TC5", {
            { P::model, 0.0f }, { P::input, 6.5f }, { P::dcThreshold, 5.5f }, { P::timeConstant, 4.0f },
            { P::scHpf, 85.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -2.8f }
        }},
        { "Mix Bus", "Acoustic & Folk Mix Hug TC3", {
            { P::model, 0.0f }, { P::input, 3.5f }, { P::dcThreshold, 4.0f }, { P::timeConstant, 2.0f },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -1.2f }
        }},
        { "Mix Bus", "Clean 670 Transparent Glue", {
            { P::model, 1.0f }, { P::input, 4.0f }, { P::dcThreshold, 4.2f }, { P::timeConstant, 5.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -1.2f }
        }},
        // Vocals
        { "Vocals", "Silky Vocal Leveller TC4", {
            { P::model, 0.0f }, { P::input, 6.0f }, { P::dcThreshold, 5.5f }, { P::timeConstant, 3.0f },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -2.5f }
        }},
        { "Vocals", "Classic Crooner Lead Vocal TC2", {
            { P::model, 0.0f }, { P::input, 5.5f }, { P::dcThreshold, 5.0f }, { P::timeConstant, 1.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -2.2f }
        }},
        { "Vocals", "Vocal Choir & Harmony Bed TC6", {
            { P::model, 0.0f }, { P::input, 6.5f }, { P::dcThreshold, 6.0f }, { P::timeConstant, 5.0f },
            { P::scHpf, 115.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 2.0f }, { P::mix, 100.0f }, { P::outTrim, -2.8f }
        }},
        // Drums
        { "Drums", "Drum Bus Thickener TC1", {
            { P::model, 0.0f }, { P::input, 8.0f }, { P::dcThreshold, 6.5f }, { P::timeConstant, 0.0f },
            { P::scHpf, 85.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 65.0f }, { P::outTrim, -2.5f }
        }},
        { "Drums", "Abbey Road Overheads TC6", {
            { P::model, 0.0f }, { P::input, 6.0f }, { P::dcThreshold, 5.5f }, { P::timeConstant, 5.0f },
            { P::scHpf, 160.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -2.2f }
        }},
        { "Drums", "Parallel 670 Drum Fatness", {
            { P::model, 0.0f }, { P::input, 12.0f }, { P::dcThreshold, 8.0f }, { P::timeConstant, 0.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 35.0f }, { P::outTrim, -4.5f }
        }},
        // Instruments
        { "Instruments", "Grand Piano Tube Polish TC3", {
            { P::model, 0.0f }, { P::input, 4.5f }, { P::dcThreshold, 4.5f }, { P::timeConstant, 2.0f },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -1.5f }
        }},
        { "Instruments", "Strings & Orchestra Lush TC4", {
            { P::model, 0.0f }, { P::input, 4.0f }, { P::dcThreshold, 4.5f }, { P::timeConstant, 3.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 2.0f }, { P::mix, 100.0f }, { P::outTrim, -1.4f }
        }},
        { "Instruments", "Warm Motown Bass TC2", {
            { P::model, 0.0f }, { P::input, 7.0f }, { P::dcThreshold, 5.5f }, { P::timeConstant, 1.0f },
            { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -3.0f }
        }},
        // Special & FX
        { "Special & FX", "6386 + UTC Iron Color (Low GR)", {
            { P::model, 0.0f }, { P::input, 6.0f }, { P::dcThreshold, 0.5f }, { P::timeConstant, 1.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -5.5f }
        }},
        { "Special & FX", "Sidechain Kick Hug (EXT)", {
            { P::model, 1.0f }, { P::input, 9.0f }, { P::dcThreshold, 7.0f }, { P::timeConstant, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::stereoLink, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLab670AudioProcessor::CompLab670AudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                       .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)
                      #endif
                       .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "CompLab670State", createParameterLayout()),
       presetManager (apvts, "CompLab 670", "CompLab670Preset", create670FactoryPresets(), "Factory/Init Vintage")
#else
     : apvts (*this, nullptr, "CompLab670State", createParameterLayout()),
       presetManager (apvts, "CompLab 670", "CompLab670Preset", create670FactoryPresets(), "Factory/Init Vintage")
#endif
{
    modelParam        = apvts.getRawParameterValue (ParamIDs::model);
    inputParam        = apvts.getRawParameterValue (ParamIDs::input);
    dcThresholdParam  = apvts.getRawParameterValue (ParamIDs::dcThreshold);
    timeConstantParam = apvts.getRawParameterValue (ParamIDs::timeConstant);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    outTrimParam      = apvts.getRawParameterValue (ParamIDs::outTrim);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLab670AudioProcessor::~CompLab670AudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLab670AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto signedDb = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (std::abs (value) < 0.05f)
                return juce::String ("0.0 dB");
            return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
        });

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::model, 1 },
        "670 Stage",
        complab::fc670::getFc670ModelNames(),
        static_cast<int> (complab::fc670::Fc670ModelId::Vintage)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::input, 1 },
        "Input",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::dcThreshold, 1 },
        "DC Threshold",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f),
        3.5f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (value, 2);
            })));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::timeConstant, 1 },
        "Time Constant",
        juce::StringArray { "1", "2", "3", "4", "5", "6" },
        1)); // Default: TC 2

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::scHpf, 1 },
        "SC HPF",
        juce::NormalisableRange<float> (20.0f, 250.0f, 0.1f, 0.45f),
        20.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (value <= 20.5f)
                    return juce::String ("Off");
                return juce::String (juce::roundToInt (value)) + " Hz";
            })));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::extSidechain, 1 },
        "External Sidechain",
        false));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::stereoLink, 1 },
        "Stereo",
        juce::StringArray { "Linked", "Dual Mono", "Lat/Vert" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::mix, 1 },
        "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::outTrim, 1 },
        "Out Trim",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::oversampling, 1 },
        "Oversampling",
        juce::StringArray { "1x", "2x", "4x" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::bypass, 1 },
        "Bypass",
        false));

    return { params.begin(), params.end() };
}

//==============================================================================
const juce::String CompLab670AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLab670AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLab670AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLab670AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLab670AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLab670AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLab670AudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLab670AudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLab670AudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLab670AudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLab670AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLab670AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    baseSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
    baseBlockSize  = std::max (64, samplesPerBlock);

    const int osIdx = juce::jlimit (0, 2, static_cast<int> (std::lround (oversamplingParam->load (std::memory_order_relaxed))));
    const auto osMode = static_cast<complab::OversamplingFactor> (osIdx);
    currentOsFactor   = complab::getOversamplingMultiplier (osMode);

    oversampler.prepare (baseBlockSize, baseSampleRate);
    compressor.prepare (baseSampleRate * currentOsFactor, baseBlockSize * currentOsFactor);
    setLatencySamples (complab::StereoOversampler::getLatencySamples (osMode));
    meterData.reset();
}

void CompLab670AudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLab670AudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLab670AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono()
     && mainOut != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (mainOut != mainIn)
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto& scIn = layouts.getChannelSet (true, 1);
        if (! scIn.isDisabled()
         && scIn != juce::AudioChannelSet::mono()
         && scIn != juce::AudioChannelSet::stereo())
            return false;
    }
   #endif

    return true;
  #endif
}
#endif

void CompLab670AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto mainBuf = getBusBuffer (buffer, true, 0);
    auto outBuf  = getBusBuffer (buffer, false, 0);

    for (int i = mainBuf.getNumChannels(); i < outBuf.getNumChannels(); ++i)
        outBuf.clear (i, 0, outBuf.getNumSamples());

    const juce::AudioBuffer<float>* extScPtr = nullptr;
    juce::AudioBuffer<float> scBusBuf;
    const bool extScEnabled = extSidechainParam->load (std::memory_order_relaxed) >= 0.5f;
    if (extScEnabled && getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        scBusBuf = getBusBuffer (buffer, true, 1);
        if (scBusBuf.getNumChannels() > 0)
            extScPtr = &scBusBuf;
    }

    const int  osIdx    = juce::jlimit (0, 2, static_cast<int> (std::lround (oversamplingParam->load (std::memory_order_relaxed))));
    const auto osMode   = static_cast<complab::OversamplingFactor> (osIdx);
    const int  osFactor = complab::getOversamplingMultiplier (osMode);

    if (osFactor != currentOsFactor)
    {
        currentOsFactor = osFactor;
        oversampler.reset();
        compressor.prepare (baseSampleRate * currentOsFactor, baseBlockSize * currentOsFactor);
        setLatencySamples (complab::StereoOversampler::getLatencySamples (osMode));
    }

    complab::fc670::Fc670Parameters params;

    const int modelIdx  = juce::jlimit (0, static_cast<int> (complab::fc670::Fc670ModelId::NumModels) - 1,
                                        static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int tcIdx     = juce::jlimit (0, 5, static_cast<int> (std::lround (timeConstantParam->load (std::memory_order_relaxed))));
    const int stereoIdx = juce::jlimit (0, 2, static_cast<int> (std::lround (stereoLinkParam->load (std::memory_order_relaxed))));

    params.model        = static_cast<complab::fc670::Fc670ModelId> (modelIdx);
    params.inputDb      = inputParam->load (std::memory_order_relaxed);
    params.dcThreshold  = dcThresholdParam->load (std::memory_order_relaxed);
    params.timeConstant = tcIdx;
    params.scHpfHz      = scHpfParam->load (std::memory_order_relaxed);
    params.stereoMode   = static_cast<complab::fc670::Fc670StereoMode> (stereoIdx);
    params.mix          = mixParam->load (std::memory_order_relaxed);
    params.outTrimDb    = outTrimParam->load (std::memory_order_relaxed);
    params.bypass       = bypassParam->load (std::memory_order_relaxed) >= 0.5f;

    const bool wantBypass = params.bypass;
    oversampler.processWithBypass (mainBuf, extScPtr, osMode, wantBypass,
                                   [this, &params] (juce::AudioBuffer<float>& osMain, const juce::AudioBuffer<float>* osSc, bool effBypass) noexcept
                                   {
                                       params.bypass = effBypass;
                                       compressor.process (osMain, osSc, params, meterData);
                                   });

    meterData.updateOutputPeak (mainBuf.getMagnitude (0, mainBuf.getNumSamples()));
}

//==============================================================================
bool CompLab670AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLab670AudioProcessor::createEditor()
{
    return new CompLab670AudioProcessorEditor (*this);
}

//==============================================================================
void CompLab670AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLab670AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary (data, sizeInBytes))
    {
        if (xmlState->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xmlState);
            if (tree.hasProperty ("editorWidth"))
            {
                const int savedW = static_cast<int> (tree.getProperty ("editorWidth"));
                if (savedW >= 400 && savedW <= 2400)
                    lastEditorWidth.store (savedW, std::memory_order_relaxed);
            }
            apvts.replaceState (tree);
            presetManager.restoreMetadataFromState (tree);
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CompLab670AudioProcessor();
}
