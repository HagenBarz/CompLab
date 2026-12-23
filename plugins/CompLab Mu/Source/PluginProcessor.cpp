/*
  ==============================================================================

    Comp Lab Mu
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> createMuFactoryPresets()
{
    using P = CompLabMuAudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init Mastering Tube", {
            { P::model, 0.0f }, { P::input, 0.0f }, { P::output, 0.0f }, { P::threshold, -16.0f },
            { P::mode, 0.0f }, { P::attack, 0.35f }, { P::recovery, 0.35f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Mastering
        { "Mastering", "Mastering Glue 2 dB", {
            { P::model, 0.0f }, { P::input, 2.0f }, { P::output, -0.8f }, { P::threshold, -14.0f },
            { P::mode, 0.0f }, { P::attack, 0.60f }, { P::recovery, 0.45f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Mid-Side Wide Master", {
            { P::model, 0.0f }, { P::input, 2.5f }, { P::output, -1.0f }, { P::threshold, -15.0f },
            { P::mode, 0.0f }, { P::attack, 0.55f }, { P::recovery, 0.50f },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 2.0f }
        }},
        { "Mastering", "Modern Transparent Master", {
            { P::model, 3.0f }, { P::input, 1.5f }, { P::output, -0.5f }, { P::threshold, -14.5f },
            { P::mode, 0.0f }, { P::attack, 0.50f }, { P::recovery, 0.40f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Acoustic & Classical Breath", {
            { P::model, 0.0f }, { P::input, 1.5f }, { P::output, -0.5f }, { P::threshold, -15.5f },
            { P::mode, 0.0f }, { P::attack, 0.80f }, { P::recovery, 0.65f },
            { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Modern Loudness Limit Catch", {
            { P::model, 3.0f }, { P::input, 3.0f }, { P::output, -1.2f }, { P::threshold, -13.0f },
            { P::mode, 1.0f }, { P::attack, 0.25f }, { P::recovery, 0.30f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 2.0f }
        }},
        { "Mastering", "Dual-Mono Stereo Image Polish", {
            { P::model, 1.0f }, { P::input, 2.0f }, { P::output, -0.8f }, { P::threshold, -15.0f },
            { P::mode, 0.0f }, { P::attack, 0.50f }, { P::recovery, 0.40f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 1.0f }
        }},
        // Mix Bus
        { "Mix Bus", "Mix Bus Limit Polish", {
            { P::model, 1.0f }, { P::input, 4.0f }, { P::output, -1.5f }, { P::threshold, -16.0f },
            { P::mode, 1.0f }, { P::attack, 0.35f }, { P::recovery, 0.30f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Warm Tube Lift", {
            { P::model, 2.0f }, { P::input, 6.0f }, { P::output, -3.5f }, { P::threshold, -12.0f },
            { P::mode, 0.0f }, { P::attack, 0.55f }, { P::recovery, 0.45f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Pop & R&B Velvety Glue", {
            { P::model, 0.0f }, { P::input, 3.5f }, { P::output, -1.2f }, { P::threshold, -16.5f },
            { P::mode, 0.0f }, { P::attack, 0.45f }, { P::recovery, 0.35f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 2.0f }
        }},
        { "Mix Bus", "Parallel Tube Bus Sheen", {
            { P::model, 1.0f }, { P::input, 8.0f }, { P::output, -2.5f }, { P::threshold, -22.0f },
            { P::mode, 1.0f }, { P::attack, 0.25f }, { P::recovery, 0.25f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 30.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals
        { "Vocals", "Silky Vocal Bus", {
            { P::model, 0.0f }, { P::input, 4.5f }, { P::output, -1.5f }, { P::threshold, -18.0f },
            { P::mode, 0.0f }, { P::attack, 0.25f }, { P::recovery, 0.40f },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Lead Vocal Creamy Limit", {
            { P::model, 2.0f }, { P::input, 5.0f }, { P::output, -2.0f }, { P::threshold, -17.5f },
            { P::mode, 1.0f }, { P::attack, 0.25f }, { P::recovery, 0.35f },
            { P::scHpf, 105.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Instruments & Sub-Buses
        { "Instruments", "Drum Bus Analog Cushion", {
            { P::model, 1.0f }, { P::input, 5.5f }, { P::output, -2.0f }, { P::threshold, -18.0f },
            { P::mode, 1.0f }, { P::attack, 0.55f }, { P::recovery, 0.25f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 75.0f }, { P::stereoLink, 0.0f }
        }},
        { "Instruments", "Acoustic & Piano Stereo Warmth", {
            { P::model, 0.0f }, { P::input, 3.0f }, { P::output, -1.0f }, { P::threshold, -17.0f },
            { P::mode, 0.0f }, { P::attack, 0.55f }, { P::recovery, 0.55f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 2.0f }
        }},
        { "Instruments", "Strings & Synth Pads Luxury", {
            { P::model, 2.0f }, { P::input, 4.0f }, { P::output, -1.5f }, { P::threshold, -18.0f },
            { P::mode, 0.0f }, { P::attack, 0.65f }, { P::recovery, 0.65f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 2.0f }
        }},
        { "Instruments", "Bass Guitar Tube Thickness", {
            { P::model, 2.0f }, { P::input, 5.0f }, { P::output, -1.5f }, { P::threshold, -18.5f },
            { P::mode, 0.0f }, { P::attack, 0.35f }, { P::recovery, 0.40f },
            { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "Pure Mastering Tube Stage (No GR)", {
            { P::model, 0.0f }, { P::input, 7.0f }, { P::output, -7.0f }, { P::threshold, 0.0f },
            { P::mode, 0.0f }, { P::attack, 0.50f }, { P::recovery, 0.50f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLabMuAudioProcessor::CompLabMuAudioProcessor()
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
       apvts (*this, nullptr, "CompLabMuState", createParameterLayout()),
       presetManager (apvts, "CompLab Mu", "CompLabMuPreset", createMuFactoryPresets(), "Factory/Init Mastering Tube")
#else
     : apvts (*this, nullptr, "CompLabMuState", createParameterLayout()),
       presetManager (apvts, "CompLab Mu", "CompLabMuPreset", createMuFactoryPresets(), "Factory/Init Mastering Tube")
#endif
{
    modelParam      = apvts.getRawParameterValue (ParamIDs::model);
    inputParam      = apvts.getRawParameterValue (ParamIDs::input);
    outputParam     = apvts.getRawParameterValue (ParamIDs::output);
    thresholdParam  = apvts.getRawParameterValue (ParamIDs::threshold);
    modeParam       = apvts.getRawParameterValue (ParamIDs::mode);
    attackParam     = apvts.getRawParameterValue (ParamIDs::attack);
    recoveryParam   = apvts.getRawParameterValue (ParamIDs::recovery);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLabMuAudioProcessor::~CompLabMuAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabMuAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto signedDb = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (std::abs (value) < 0.05f)
                return juce::String ("0.0 dB");
            return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
        });

    auto normPct = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            return juce::String (juce::roundToInt (value * 100.0f)) + " %";
        });

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::model, 1 },
        "Mu Model",
        complab::mu::getMuModelNames(),
        static_cast<int> (complab::mu::MuModelId::Mastering_Tube)));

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

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::threshold, 1 },
        "Threshold",
        juce::NormalisableRange<float> (-30.0f, 0.0f, 0.1f),
        -16.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (std::abs (value) < 0.05f)
                    return juce::String ("0.0 dB");
                return juce::String (value, 1) + " dB";
            })));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::mode, 1 },
        "Mode",
        juce::StringArray { "Comp", "Limit" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 },
        "Attack",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.35f,
        normPct));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::recovery, 1 },
        "Recovery",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.35f,
        normPct));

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
        juce::StringArray { "Linked", "Dual Mono", "Mid/Side" },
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
const juce::String CompLabMuAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLabMuAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabMuAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabMuAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabMuAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLabMuAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLabMuAudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLabMuAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLabMuAudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLabMuAudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLabMuAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLabMuAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLabMuAudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLabMuAudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabMuAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLabMuAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::mu::MasterMuParameters params;

    const int modelIdx  = juce::jlimit (0, static_cast<int> (complab::mu::MuModelId::NumModels) - 1,
                                        static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int stereoIdx = juce::jlimit (0, 2, static_cast<int> (std::lround (stereoLinkParam->load (std::memory_order_relaxed))));

    params.model        = static_cast<complab::mu::MuModelId> (modelIdx);
    params.inputDb      = inputParam->load (std::memory_order_relaxed);
    params.outputDb     = outputParam->load (std::memory_order_relaxed);
    params.thresholdDb  = thresholdParam->load (std::memory_order_relaxed);
    params.limitMode    = modeParam->load (std::memory_order_relaxed) >= 0.5f;
    params.attackNorm   = attackParam->load (std::memory_order_relaxed);
    params.recoveryNorm = recoveryParam->load (std::memory_order_relaxed);
    params.scHpfHz      = scHpfParam->load (std::memory_order_relaxed);
    params.mix          = mixParam->load (std::memory_order_relaxed);
    params.stereoMode   = static_cast<complab::mu::MuStereoMode> (stereoIdx);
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
bool CompLabMuAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLabMuAudioProcessor::createEditor()
{
    return new CompLabMuAudioProcessorEditor (*this);
}

//==============================================================================
void CompLabMuAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabMuAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLabMuAudioProcessor();
}
