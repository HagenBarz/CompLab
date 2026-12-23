/*
  ==============================================================================

    Comp Lab 160
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> create160FactoryPresets()
{
    using P = CompLab160AudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init 160 VU", {
            { P::model, 0.0f }, { P::threshold, -14.0f }, { P::compression, 4.0f },
            { P::output, 0.0f }, { P::overEasy, 1.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Drums
        { "Drums", "Kick Drum Thump", {
            { P::model, 0.0f }, { P::threshold, -18.0f }, { P::compression, 5.0f },
            { P::output, 3.5f }, { P::overEasy, 0.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Kick Sub-Heavy Brickwall", {
            { P::model, 1.0f }, { P::threshold, -20.0f }, { P::compression, 10.0f },
            { P::output, 4.5f }, { P::overEasy, 0.0f },
            { P::scHpf, 35.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Snare Snap Hard", {
            { P::model, 2.0f }, { P::threshold, -16.0f }, { P::compression, 6.0f },
            { P::output, 3.0f }, { P::overEasy, 0.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Snare Vintage 160 VU Crack", {
            { P::model, 1.0f }, { P::threshold, -17.0f }, { P::compression, 4.5f },
            { P::output, 3.0f }, { P::overEasy, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Toms Punchy Attack", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::compression, 4.0f },
            { P::output, 2.5f }, { P::overEasy, 0.0f },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Parallel Drum Squash", {
            { P::model, 1.0f }, { P::threshold, -28.0f }, { P::compression, 12.0f },
            { P::output, 9.0f }, { P::overEasy, 0.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 35.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Percussion & Congas Pop", {
            { P::model, 2.0f }, { P::threshold, -17.0f }, { P::compression, 5.0f },
            { P::output, 3.0f }, { P::overEasy, 0.0f },
            { P::scHpf, 120.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Bass Brickwall", {
            { P::model, 2.0f }, { P::threshold, -18.0f }, { P::compression, 15.0f },
            { P::output, 4.5f }, { P::overEasy, 0.0f },
            { P::scHpf, 40.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Funk Slap Bass 160 VU", {
            { P::model, 0.0f }, { P::threshold, -18.0f }, { P::compression, 6.0f },
            { P::output, 4.0f }, { P::overEasy, 0.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Acoustic Guitar OverEasy Even", {
            { P::model, 2.0f }, { P::threshold, -16.0f }, { P::compression, 3.0f },
            { P::output, 2.0f }, { P::overEasy, 1.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Clean Electric Guitar Spank", {
            { P::model, 0.0f }, { P::threshold, -15.0f }, { P::compression, 4.5f },
            { P::output, 2.5f }, { P::overEasy, 0.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 85.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals & Keys
        { "Vocals", "OverEasy Vocal Leveler", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::compression, 3.5f },
            { P::output, 2.5f }, { P::overEasy, 1.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Rock Vocal Hard Edge", {
            { P::model, 1.0f }, { P::threshold, -18.0f }, { P::compression, 6.0f },
            { P::output, 3.5f }, { P::overEasy, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Synth Lead Solid Lock", {
            { P::model, 3.0f }, { P::threshold, -16.0f }, { P::compression, 4.0f },
            { P::output, 2.0f }, { P::overEasy, 1.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bus & Mix
        { "Bus & Mix", "Modern RMS Glue", {
            { P::model, 3.0f }, { P::threshold, -12.0f }, { P::compression, 2.2f },
            { P::output, 1.5f }, { P::overEasy, 1.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bus & Mix", "Drum Bus Parallel New York", {
            { P::model, 1.0f }, { P::threshold, -26.0f }, { P::compression, 10.0f },
            { P::output, 8.0f }, { P::overEasy, 0.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 30.0f }, { P::stereoLink, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "INF-1 Brickwall Limiter", {
            { P::model, 2.0f }, { P::threshold, -12.0f }, { P::compression, 50.0f },
            { P::output, 4.0f }, { P::overEasy, 0.0f },
            { P::scHpf, 40.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Sidechain Kick Duck (EXT)", {
            { P::model, 3.0f }, { P::threshold, -24.0f }, { P::compression, 10.0f },
            { P::output, 0.0f }, { P::overEasy, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLab160AudioProcessor::CompLab160AudioProcessor()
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
       apvts (*this, nullptr, "CompLab160State", createParameterLayout()),
       presetManager (apvts, "CompLab 160", "CompLab160Preset", create160FactoryPresets(), "Factory/Init 160 VU")
#else
     : apvts (*this, nullptr, "CompLab160State", createParameterLayout()),
       presetManager (apvts, "CompLab 160", "CompLab160Preset", create160FactoryPresets(), "Factory/Init 160 VU")
#endif
{
    modelParam       = apvts.getRawParameterValue (ParamIDs::model);
    thresholdParam   = apvts.getRawParameterValue (ParamIDs::threshold);
    compressionParam = apvts.getRawParameterValue (ParamIDs::compression);
    outputParam      = apvts.getRawParameterValue (ParamIDs::output);
    overEasyParam    = apvts.getRawParameterValue (ParamIDs::overEasy);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLab160AudioProcessor::~CompLab160AudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLab160AudioProcessor::createParameterLayout()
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
        "160 Model",
        complab::dbx160::getDbx160ModelNames(),
        static_cast<int> (complab::dbx160::Dbx160ModelId::VU_160_1)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::threshold, 1 },
        "Threshold",
        juce::NormalisableRange<float> (-40.0f, 0.0f, 0.1f),
        -14.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (std::abs (value) < 0.05f)
                    return juce::String ("0.0 dB");
                return juce::String (value, 1) + " dB";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::compression, 1 },
        "Compression",
        juce::NormalisableRange<float> (1.0f, 50.0f, 0.05f, 0.35f),
        4.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (value >= 49.5f)
                    return juce::String ("INF : 1");
                return juce::String (value, 1) + " : 1";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 },
        "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::overEasy, 1 },
        "Knee",
        juce::StringArray { "Hard", "OverEasy" },
        1));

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
const juce::String CompLab160AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLab160AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLab160AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLab160AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLab160AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLab160AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLab160AudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLab160AudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLab160AudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLab160AudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLab160AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLab160AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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
    thresholdZone.store (0, std::memory_order_relaxed);
}

void CompLab160AudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
    thresholdZone.store (0, std::memory_order_relaxed);
}

void CompLab160AudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLab160AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLab160AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::dbx160::Dbx160Parameters params;

    const int modelIdx = juce::jlimit (0,
                                       static_cast<int> (complab::dbx160::Dbx160ModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));

    params.model       = static_cast<complab::dbx160::Dbx160ModelId> (modelIdx);
    params.thresholdDb = thresholdParam->load (std::memory_order_relaxed);
    params.compression = compressionParam->load (std::memory_order_relaxed);
    params.outputDb    = outputParam->load (std::memory_order_relaxed);
    params.overEasy    = overEasyParam->load (std::memory_order_relaxed) >= 0.5f;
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

    thresholdZone.store (compressor.getLastThresholdZone(), std::memory_order_relaxed);
    meterData.updateOutputPeak (mainBuf.getMagnitude (0, mainBuf.getNumSamples()));
}

//==============================================================================
bool CompLab160AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLab160AudioProcessor::createEditor()
{
    return new CompLab160AudioProcessorEditor (*this);
}

//==============================================================================
void CompLab160AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLab160AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLab160AudioProcessor();
}
