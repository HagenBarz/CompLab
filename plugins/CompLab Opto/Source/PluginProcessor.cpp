/*
  ==============================================================================

    Comp Lab Opto
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

static std::vector<complab::FactoryPreset> createOptoFactoryPresets()
{
    using P = CompLabOptoAudioProcessor::ParamIDs;
    return {
        // Factory / Init
        { "Factory", "Init Unity", {
            { P::model, 0.0f }, { P::peakReduction, 0.0f }, { P::gain, 3.24f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Factory", "Init LA-3A Unity", {
            { P::model, 2.0f }, { P::peakReduction, 0.0f }, { P::gain, 4.08f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals
        { "Vocals", "Lead Vocal Velvet", {
            { P::model, 0.0f }, { P::peakReduction, 5.4f }, { P::gain, 4.10f }, { P::mode, 0.0f },
            { P::emphasis, 2.0f }, { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Serial Vocal 2nd Stage (After 1176)", {
            { P::model, 0.0f }, { P::peakReduction, 4.8f }, { P::gain, 3.85f }, { P::mode, 0.0f },
            { P::emphasis, 1.5f }, { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Broadcast Voice Limit", {
            { P::model, 1.0f }, { P::peakReduction, 6.4f }, { P::gain, 4.55f }, { P::mode, 1.0f },
            { P::emphasis, 3.5f }, { P::scHpf, 110.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Vocal Sibilance Tamer (R37 De-Ess)", {
            { P::model, 0.0f }, { P::peakReduction, 5.2f }, { P::gain, 3.95f }, { P::mode, 1.0f },
            { P::emphasis, 8.0f }, { P::scHpf, 140.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Backing Vocals Smooth Bed", {
            { P::model, 0.0f }, { P::peakReduction, 6.2f }, { P::gain, 4.40f }, { P::mode, 0.0f },
            { P::emphasis, 4.0f }, { P::scHpf, 120.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Warm Bass Glue", {
            { P::model, 1.0f }, { P::peakReduction, 5.8f }, { P::gain, 4.20f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Solid DI Bass Limit", {
            { P::model, 1.0f }, { P::peakReduction, 6.6f }, { P::gain, 4.60f }, { P::mode, 1.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "LA-3A Guitar Forward", {
            { P::model, 2.0f }, { P::peakReduction, 5.6f }, { P::gain, 4.95f }, { P::mode, 0.0f },
            { P::emphasis, 1.5f }, { P::scHpf, 85.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Acoustic Guitar Strum Even", {
            { P::model, 2.0f }, { P::peakReduction, 5.2f }, { P::gain, 4.75f }, { P::mode, 0.0f },
            { P::emphasis, 3.0f }, { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Clean Guitar Sustain Bloom", {
            { P::model, 0.0f }, { P::peakReduction, 6.0f }, { P::gain, 4.35f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 80.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        // Keys & Strings
        { "Keys & Strings", "Grand Piano Warmth", {
            { P::model, 0.0f }, { P::peakReduction, 4.6f }, { P::gain, 3.75f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Keys & Strings", "Strings & Pads Lush Ride", {
            { P::model, 0.0f }, { P::peakReduction, 5.0f }, { P::gain, 3.90f }, { P::mode, 0.0f },
            { P::emphasis, 2.5f }, { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        // Drums & Bus
        { "Drums & Bus", "LA-3A Drum Room Squeeze", {
            { P::model, 2.0f }, { P::peakReduction, 7.2f }, { P::gain, 5.45f }, { P::mode, 1.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 65.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums & Bus", "Overheads Silky Cymbal Control", {
            { P::model, 2.0f }, { P::peakReduction, 4.8f }, { P::gain, 4.55f }, { P::mode, 0.0f },
            { P::emphasis, 5.5f }, { P::scHpf, 160.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums & Bus", "Mix Bus Gentle Opto Hug", {
            { P::model, 1.0f }, { P::peakReduction, 3.8f }, { P::gain, 3.55f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 85.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        // Mastering
        { "Mastering", "Modern Transparent Leveler", {
            { P::model, 3.0f }, { P::peakReduction, 4.6f }, { P::gain, 3.70f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "Pure LA-2A Tube Color (No GR)", {
            { P::model, 0.0f }, { P::peakReduction, 0.0f }, { P::gain, 5.50f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -8.5f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Sidechain Vocal Ducking (EXT)", {
            { P::model, 3.0f }, { P::peakReduction, 6.2f }, { P::gain, 3.24f }, { P::mode, 0.0f },
            { P::emphasis, 0.0f }, { P::scHpf, 100.0f }, { P::extSidechain, 1.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }, { P::stereoLink, 0.0f }
        }}
    };
}

//==============================================================================
CompLabOptoAudioProcessor::CompLabOptoAudioProcessor()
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
       apvts (*this, nullptr, "CompLabOptoState", createParameterLayout()),
       presetManager (apvts, "CompLab Opto", "CompLabOptoPreset", createOptoFactoryPresets(), "Factory/Init Unity")
#else
     : apvts (*this, nullptr, "CompLabOptoState", createParameterLayout()),
       presetManager (apvts, "CompLab Opto", "CompLabOptoPreset", createOptoFactoryPresets(), "Factory/Init Unity")
#endif
{
    modelParam         = apvts.getRawParameterValue (ParamIDs::model);
    peakReductionParam = apvts.getRawParameterValue (ParamIDs::peakReduction);
    gainParam          = apvts.getRawParameterValue (ParamIDs::gain);
    modeParam          = apvts.getRawParameterValue (ParamIDs::mode);
    emphasisParam      = apvts.getRawParameterValue (ParamIDs::emphasis);
    scHpfParam         = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam  = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam           = apvts.getRawParameterValue (ParamIDs::mix);
    outTrimParam       = apvts.getRawParameterValue (ParamIDs::outTrim);
    stereoLinkParam    = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam  = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam        = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLabOptoAudioProcessor::~CompLabOptoAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabOptoAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::model, 1 },
        "Opto Model",
        complab::opto::getOptoModelNames(),
        0));

    auto twoDecimals = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int) { return juce::String (value, 2); });

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::peakReduction, 1 },
        "Peak Reduction",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f),
        0.0f,
        twoDecimals));

    // Teletronix LA-2A 0..10 log-pot gain scale: 0 = -51 dB, 3.24 = 0 dB (unity), 10 = +40 dB
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::gain, 1 },
        "Gain",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f),
        3.24f,
        twoDecimals));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::mode, 1 },
        "Mode",
        juce::StringArray { "Comp", "Limit" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::emphasis, 1 },
        "Emphasis",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f),
        0.0f,
        twoDecimals));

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

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::outTrim, 1 },
        "Out Trim",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (std::abs (value) < 0.05f)
                    return juce::String ("0.0 dB");
                return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
            })));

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
const juce::String CompLabOptoAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLabOptoAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabOptoAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabOptoAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabOptoAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLabOptoAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLabOptoAudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLabOptoAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLabOptoAudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLabOptoAudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLabOptoAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLabOptoAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLabOptoAudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLabOptoAudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabOptoAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLabOptoAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::opto::OptoParameters params;
    const int modelIdx = juce::jlimit (0,
                                       static_cast<int> (complab::opto::OptoModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));

    params.model         = static_cast<complab::opto::OptoModelId> (modelIdx);
    params.peakReduction = peakReductionParam->load (std::memory_order_relaxed) * 10.0f;

    // Smooth Teletronix LA-2A log-pot gain taper (+40 dB max spec, max deviation < 0.2 dB):
    // 0 -> -51 dB, 3.24 -> 0 dB (unity), 5 -> +17 dB, 7.5 -> +32 dB, 10 -> +40 dB
    const float gainDial = std::clamp (gainParam->load (std::memory_order_relaxed), 0.0f, 10.0f);
    params.makeupGainDb  = -668.9225f + 292.4685f * std::log (gainDial + 8.27f) - 14.0868f * gainDial;

    params.limitMode     = modeParam->load (std::memory_order_relaxed) >= 0.5f;
    params.emphasis      = emphasisParam->load (std::memory_order_relaxed) * 10.0f;
    params.scHpfHz       = scHpfParam->load (std::memory_order_relaxed);
    params.mix           = mixParam->load (std::memory_order_relaxed);
    params.outTrimDb     = outTrimParam->load (std::memory_order_relaxed);
    params.stereoMode    = (stereoLinkParam->load (std::memory_order_relaxed) >= 0.5f)
                               ? complab::StereoMode::DualMono
                               : complab::StereoMode::Linked;
    params.bypass        = bypassParam->load (std::memory_order_relaxed) >= 0.5f;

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
bool CompLabOptoAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLabOptoAudioProcessor::createEditor()
{
    return new CompLabOptoAudioProcessorEditor (*this);
}

//==============================================================================
void CompLabOptoAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabOptoAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLabOptoAudioProcessor();
}
