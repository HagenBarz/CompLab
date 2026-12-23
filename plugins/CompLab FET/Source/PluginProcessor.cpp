/*
  ==============================================================================

    Comp Lab FET
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> createFetFactoryPresets()
{
    using P = CompLabFETAudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init 1176 4:1", {
            { P::model, 1.0f }, { P::input, 0.0f }, { P::output, 0.0f },
            { P::attack, 4.0f }, { P::release, 5.0f }, { P::ratio, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals
        { "Vocals", "Lead Vocal Blackface", {
            { P::model, 1.0f }, { P::input, 6.0f }, { P::output, -1.5f },
            { P::attack, 3.0f }, { P::release, 6.5f }, { P::ratio, 0.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Serial Vocal 1st Stage (Peak Catch)", {
            { P::model, 1.0f }, { P::input, 5.0f }, { P::output, -1.0f },
            { P::attack, 6.2f }, { P::release, 7.0f }, { P::ratio, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Aggressive Bluestripe Vocal", {
            { P::model, 0.0f }, { P::input, 9.0f }, { P::output, -2.5f },
            { P::attack, 4.5f }, { P::release, 7.0f }, { P::ratio, 1.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Parallel Vocal Grit Throw", {
            { P::model, 0.0f }, { P::input, 14.0f }, { P::output, -4.5f },
            { P::attack, 5.5f }, { P::release, 6.8f }, { P::ratio, 4.0f },
            { P::scHpf, 120.0f }, { P::extSidechain, 0.0f }, { P::mix, 28.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Rap & Spoken Word Upfront", {
            { P::model, 2.0f }, { P::input, 8.5f }, { P::output, -2.5f },
            { P::attack, 4.0f }, { P::release, 6.8f }, { P::ratio, 1.0f },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Drums
        { "Drums", "Snare Crack 8:1", {
            { P::model, 1.0f }, { P::input, 8.0f }, { P::output, -1.0f },
            { P::attack, 1.8f }, { P::release, 6.8f }, { P::ratio, 1.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Kick Transient Punch (Dr Pepper)", {
            { P::model, 1.0f }, { P::input, 7.5f }, { P::output, -1.5f },
            { P::attack, 2.0f }, { P::release, 6.5f }, { P::ratio, 0.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Toms Body & Smack", {
            { P::model, 4.0f }, { P::input, 6.5f }, { P::output, -1.0f },
            { P::attack, 2.2f }, { P::release, 5.5f }, { P::ratio, 0.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Room All-Buttons Smash", {
            { P::model, 0.0f }, { P::input, 12.0f }, { P::output, -4.0f },
            { P::attack, 6.2f }, { P::release, 6.5f }, { P::ratio, 4.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Parallel Compex Crush", {
            { P::model, 3.0f }, { P::input, 14.0f }, { P::output, -3.5f },
            { P::attack, 5.5f }, { P::release, 6.0f }, { P::ratio, 2.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::mix, 35.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Compex Drum Room Smash", {
            { P::model, 3.0f }, { P::input, 12.0f }, { P::output, -3.0f },
            { P::attack, 4.8f }, { P::release, 5.8f }, { P::ratio, 1.0f },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 85.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Overheads Crisp Control", {
            { P::model, 2.0f }, { P::input, 5.5f }, { P::output, -1.0f },
            { P::attack, 3.2f }, { P::release, 6.2f }, { P::ratio, 0.0f },
            { P::scHpf, 180.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Tight DI Bass 4:1", {
            { P::model, 2.0f }, { P::input, 6.5f }, { P::output, -1.0f },
            { P::attack, 2.8f }, { P::release, 5.8f }, { P::ratio, 0.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Rock Pick Bass Bite 8to1", {
            { P::model, 0.0f }, { P::input, 9.0f }, { P::output, -2.5f },
            { P::attack, 3.5f }, { P::release, 6.4f }, { P::ratio, 1.0f },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Compex Rock Bass Grit", {
            { P::model, 3.0f }, { P::input, 8.5f }, { P::output, -2.0f },
            { P::attack, 3.2f }, { P::release, 5.6f }, { P::ratio, 1.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Funk Guitar Snap", {
            { P::model, 1.0f }, { P::input, 7.0f }, { P::output, -1.5f },
            { P::attack, 2.5f }, { P::release, 6.8f }, { P::ratio, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Acoustic Guitar Pick Tamer", {
            { P::model, 5.0f }, { P::input, 5.0f }, { P::output, -1.0f },
            { P::attack, 5.8f }, { P::release, 6.5f }, { P::ratio, 0.0f },
            { P::scHpf, 110.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bus & Mix
        { "Bus & Mix", "Daking Class-A Bus Punch", {
            { P::model, 4.0f }, { P::input, 4.0f }, { P::output, -0.5f },
            { P::attack, 2.2f }, { P::release, 5.5f }, { P::ratio, 0.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bus & Mix", "Guitar Bus Wall of Sound", {
            { P::model, 4.0f }, { P::input, 6.0f }, { P::output, -1.5f },
            { P::attack, 2.6f }, { P::release, 5.2f }, { P::ratio, 0.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 85.0f }, { P::stereoLink, 1.0f }
        }},
        // Special & FX
        { "Special & FX", "Modern Ultra-Fast Peak Shaver", {
            { P::model, 5.0f }, { P::input, 8.0f }, { P::output, -2.0f },
            { P::attack, 7.0f }, { P::release, 7.0f }, { P::ratio, 3.0f },
            { P::scHpf, 40.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Sidechain Kick Pump (EXT)", {
            { P::model, 5.0f }, { P::input, 10.0f }, { P::output, 0.0f },
            { P::attack, 6.5f }, { P::release, 5.2f }, { P::ratio, 2.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLabFETAudioProcessor::CompLabFETAudioProcessor()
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
       apvts (*this, nullptr, "CompLabFETState", createParameterLayout()),
       presetManager (apvts, "CompLab FET", "CompLabFETPreset", createFetFactoryPresets(), "Factory/Init 1176 4:1")
#else
     : apvts (*this, nullptr, "CompLabFETState", createParameterLayout()),
       presetManager (apvts, "CompLab FET", "CompLabFETPreset", createFetFactoryPresets(), "Factory/Init 1176 4:1")
#endif
{
    modelParam      = apvts.getRawParameterValue (ParamIDs::model);
    inputParam      = apvts.getRawParameterValue (ParamIDs::input);
    outputParam     = apvts.getRawParameterValue (ParamIDs::output);
    attackParam     = apvts.getRawParameterValue (ParamIDs::attack);
    releaseParam    = apvts.getRawParameterValue (ParamIDs::release);
    ratioParam      = apvts.getRawParameterValue (ParamIDs::ratio);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLabFETAudioProcessor::~CompLabFETAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabFETAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto signedDb = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (std::abs (value) < 0.05f)
                return juce::String ("0.0 dB");
            return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
        });

    auto twoDecimals = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int) { return juce::String (value, 2); });

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::model, 1 },
        "FET Model",
        complab::fet::getFetModelNames(),
        static_cast<int> (complab::fet::FetModelId::RevD_Blackface)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::input, 1 },
        "Input",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 },
        "Output",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    // Classic 1176 1..7 dial (1 = slowest, 7 = fastest)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 },
        "Attack",
        juce::NormalisableRange<float> (1.0f, 7.0f, 0.01f),
        4.0f,
        twoDecimals));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::release, 1 },
        "Release",
        juce::NormalisableRange<float> (1.0f, 7.0f, 0.01f),
        5.0f,
        twoDecimals));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::ratio, 1 },
        "Ratio",
        complab::fet::getFetRatioNames(),
        0));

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
const juce::String CompLabFETAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLabFETAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabFETAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabFETAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabFETAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLabFETAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLabFETAudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLabFETAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLabFETAudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLabFETAudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLabFETAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLabFETAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLabFETAudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLabFETAudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabFETAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLabFETAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::fet::FetParameters params;

    const int modelIdx = juce::jlimit (0,
                                       static_cast<int> (complab::fet::FetModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int ratioIdx = juce::jlimit (0,
                                       static_cast<int> (complab::fet::FetRatioMode::NumRatios) - 1,
                                       static_cast<int> (std::lround (ratioParam->load (std::memory_order_relaxed))));

    params.model       = static_cast<complab::fet::FetModelId> (modelIdx);
    params.inputDb     = inputParam->load (std::memory_order_relaxed);
    params.outputDb    = outputParam->load (std::memory_order_relaxed);
    params.attackDial  = attackParam->load (std::memory_order_relaxed);
    params.releaseDial = releaseParam->load (std::memory_order_relaxed);
    params.ratioMode   = static_cast<complab::fet::FetRatioMode> (ratioIdx);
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
bool CompLabFETAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLabFETAudioProcessor::createEditor()
{
    return new CompLabFETAudioProcessorEditor (*this);
}

//==============================================================================
void CompLabFETAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabFETAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
            presetManager.restoreMetadataFromState (tree);
            apvts.replaceState (tree);
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CompLabFETAudioProcessor();
}
