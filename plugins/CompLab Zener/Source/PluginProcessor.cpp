/*
  ==============================================================================

    Comp Lab Zener
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> createZenerFactoryPresets()
{
    using P = CompLabZenerAudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init TG12413 Comp", {
            { P::model, 0.0f }, { P::input, 0.0f }, { P::output, 0.0f },
            { P::mode, 0.0f }, { P::recovery, 2.0f }, { P::attack, 8.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Drums
        { "Drums", "Abbey Drum Crush Limit", {
            { P::model, 0.0f }, { P::input, 10.0f }, { P::output, -3.5f },
            { P::mode, 1.0f }, { P::recovery, 0.0f }, { P::attack, 3.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Punchy Parallel Drums", {
            { P::model, 1.0f }, { P::input, 14.0f }, { P::output, -4.5f },
            { P::mode, 1.0f }, { P::recovery, 1.0f }, { P::attack, 5.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::mix, 35.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Room Mic Zener Explosion", {
            { P::model, 1.0f }, { P::input, 15.0f }, { P::output, -5.5f },
            { P::mode, 1.0f }, { P::recovery, 2.0f }, { P::attack, 1.5f },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Snare Grit & Smack", {
            { P::model, 0.0f }, { P::input, 8.5f }, { P::output, -2.5f },
            { P::mode, 0.0f }, { P::recovery, 0.0f }, { P::attack, 12.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Overheads 69 British Glue", {
            { P::model, 0.0f }, { P::input, 5.0f }, { P::output, -1.5f },
            { P::mode, 0.0f }, { P::recovery, 2.0f }, { P::attack, 10.0f },
            { P::scHpf, 160.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Mix Bus & Mastering
        { "Mix Bus", "Zener Hot Grit Bus", {
            { P::model, 1.0f }, { P::input, 5.5f }, { P::output, -2.0f },
            { P::mode, 0.0f }, { P::recovery, 2.0f }, { P::attack, 14.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Classic TG Mix Bus Glue", {
            { P::model, 0.0f }, { P::input, 4.0f }, { P::output, -1.2f },
            { P::mode, 0.0f }, { P::recovery, 3.0f }, { P::attack, 18.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Clean Zener Dynamics", {
            { P::model, 2.0f }, { P::input, 4.0f }, { P::output, -1.0f },
            { P::mode, 0.0f }, { P::recovery, 3.0f }, { P::attack, 15.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Mastering Gentle TG Sheen", {
            { P::model, 0.0f }, { P::input, 2.5f }, { P::output, -0.8f },
            { P::mode, 0.0f }, { P::recovery, 3.0f }, { P::attack, 24.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Clean Zener Mastering", {
            { P::model, 2.0f }, { P::input, 3.0f }, { P::output, -0.8f },
            { P::mode, 0.0f }, { P::recovery, 3.0f }, { P::attack, 20.0f },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals
        { "Vocals", "Vocal Edge & Bite", {
            { P::model, 0.0f }, { P::input, 6.0f }, { P::output, -2.0f },
            { P::mode, 0.0f }, { P::recovery, 1.0f }, { P::attack, 6.0f },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Indie & Rock Vocal Limit", {
            { P::model, 1.0f }, { P::input, 9.0f }, { P::output, -3.5f },
            { P::mode, 1.0f }, { P::recovery, 1.0f }, { P::attack, 4.0f },
            { P::scHpf, 110.0f }, { P::extSidechain, 0.0f }, { P::mix, 85.0f }, { P::stereoLink, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Fuzzy Rock Bass Drive", {
            { P::model, 1.0f }, { P::input, 8.5f }, { P::output, -3.0f },
            { P::mode, 0.0f }, { P::recovery, 1.0f }, { P::attack, 10.0f },
            { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Electric Guitar Midrange Bark", {
            { P::model, 0.0f }, { P::input, 6.5f }, { P::output, -2.0f },
            { P::mode, 0.0f }, { P::recovery, 2.0f }, { P::attack, 12.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Synth Bass & Analog Keys Grit", {
            { P::model, 1.0f }, { P::input, 7.5f }, { P::output, -2.5f },
            { P::mode, 0.0f }, { P::recovery, 1.0f }, { P::attack, 6.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::mix, 80.0f }, { P::stereoLink, 0.0f }
        }},
        // Color & THD
        { "Color & THD", "Pure Zener THD Color", {
            { P::model, 1.0f }, { P::input, 8.0f }, { P::output, -6.5f },
            { P::mode, 2.0f }, { P::recovery, 2.0f }, { P::attack, 8.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Color & THD", "Subtle Mastering THD Warmth", {
            { P::model, 0.0f }, { P::input, 4.0f }, { P::output, -3.5f },
            { P::mode, 2.0f }, { P::recovery, 2.0f }, { P::attack, 8.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Color & THD", "Extreme Zener Saturation FX", {
            { P::model, 1.0f }, { P::input, 16.0f }, { P::output, -12.0f },
            { P::mode, 2.0f }, { P::recovery, 2.0f }, { P::attack, 8.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 60.0f }, { P::stereoLink, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "Sidechain Kick Pump (EXT)", {
            { P::model, 2.0f }, { P::input, 10.0f }, { P::output, 0.0f },
            { P::mode, 1.0f }, { P::recovery, 0.0f }, { P::attack, 2.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLabZenerAudioProcessor::CompLabZenerAudioProcessor()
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
       apvts (*this, nullptr, "CompLabZenerState", createParameterLayout()),
       presetManager (apvts, "CompLab Zener", "CompLabZenerPreset", createZenerFactoryPresets(), "Factory/Init TG12413 Comp")
#else
     : apvts (*this, nullptr, "CompLabZenerState", createParameterLayout()),
       presetManager (apvts, "CompLab Zener", "CompLabZenerPreset", createZenerFactoryPresets(), "Factory/Init TG12413 Comp")
#endif
{
    modelParam      = apvts.getRawParameterValue (ParamIDs::model);
    inputParam      = apvts.getRawParameterValue (ParamIDs::input);
    outputParam     = apvts.getRawParameterValue (ParamIDs::output);
    modeParam       = apvts.getRawParameterValue (ParamIDs::mode);
    recoveryParam   = apvts.getRawParameterValue (ParamIDs::recovery);
    attackParam     = apvts.getRawParameterValue (ParamIDs::attack);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLabZenerAudioProcessor::~CompLabZenerAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabZenerAudioProcessor::createParameterLayout()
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
        "Zener Model",
        complab::zener::getZenerModelNames(),
        static_cast<int> (complab::zener::ZenerModelId::TG12413)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::input, 1 },
        "Input",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 },
        "Output",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::mode, 1 },
        "Mode",
        juce::StringArray { "Comp", "Limit", "THD" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::recovery, 1 },
        "Recovery",
        juce::StringArray { "1", "2", "3", "4", "5", "6" },
        2)); // Default: Position 3 (250 ms)

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 },
        "Attack",
        juce::NormalisableRange<float> (1.0f, 50.0f, 0.1f, 0.45f),
        8.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (value, 1) + " ms";
            })));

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

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::mix, 1 },
        "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::stereoLink, 1 },
        "Stereo",
        juce::StringArray { "Linked", "Dual Mono" },
        0));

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
const juce::String CompLabZenerAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLabZenerAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabZenerAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabZenerAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabZenerAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLabZenerAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLabZenerAudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLabZenerAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLabZenerAudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLabZenerAudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLabZenerAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLabZenerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLabZenerAudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLabZenerAudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabZenerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLabZenerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::zener::ZenerParameters params;

    const int modelIdx = juce::jlimit (0, static_cast<int> (complab::zener::ZenerModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int modeIdx  = juce::jlimit (0, 2, static_cast<int> (std::lround (modeParam->load (std::memory_order_relaxed))));
    const int recIdx   = juce::jlimit (0, 5, static_cast<int> (std::lround (recoveryParam->load (std::memory_order_relaxed))));

    params.model       = static_cast<complab::zener::ZenerModelId> (modelIdx);
    params.inputDb     = inputParam->load (std::memory_order_relaxed);
    params.outputDb    = outputParam->load (std::memory_order_relaxed);
    params.mode        = static_cast<complab::zener::ZenerMode> (modeIdx);
    params.recoveryIdx = recIdx;
    params.attackMs    = attackParam->load (std::memory_order_relaxed);
    params.scHpfHz     = scHpfParam->load (std::memory_order_relaxed);
    params.mix         = mixParam->load (std::memory_order_relaxed);
    params.stereoMode  = (stereoLinkParam->load (std::memory_order_relaxed) >= 0.5f)
                             ? complab::StereoMode::DualMono
                             : complab::StereoMode::Linked;
    params.bypass      = bypassParam->load (std::memory_order_relaxed) >= 0.5f;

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
bool CompLabZenerAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLabZenerAudioProcessor::createEditor()
{
    return new CompLabZenerAudioProcessorEditor (*this);
}

//==============================================================================
void CompLabZenerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabZenerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLabZenerAudioProcessor();
}
