/*
  ==============================================================================

    Comp Lab UpDown
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> createUpDownFactoryPresets()
{
    using P = CompLabUpDownAudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init Neutral", {
            { P::model, 0.0f }, { P::lowLevel, 0.0f }, { P::highLevel, 0.0f },
            { P::output, 0.0f }, { P::floorDb, -64.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals
        { "Vocals", "Vocal Presence & Density", {
            { P::model, 1.0f }, { P::lowLevel, 3.5f }, { P::highLevel, 4.0f },
            { P::output, -1.5f }, { P::floorDb, -56.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Whisper & Breath Bring-Up", {
            { P::model, 1.0f }, { P::lowLevel, 5.2f }, { P::highLevel, 2.5f },
            { P::output, -2.0f }, { P::floorDb, -52.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Podcast & Dialogue Level Lock", {
            { P::model, 0.0f }, { P::lowLevel, 4.5f }, { P::highLevel, 5.5f },
            { P::output, -1.5f }, { P::floorDb, -50.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Backing Vocals Thick Wall", {
            { P::model, 1.0f }, { P::lowLevel, 5.0f }, { P::highLevel, 5.0f },
            { P::output, -2.5f }, { P::floorDb, -58.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Bass Solidifier", {
            { P::model, 0.0f }, { P::lowLevel, 4.5f }, { P::highLevel, 5.0f },
            { P::output, -1.0f }, { P::floorDb, -62.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Sub & Finger Bass Weight", {
            { P::model, 2.0f }, { P::lowLevel, 5.5f }, { P::highLevel, 4.0f },
            { P::output, -2.0f }, { P::floorDb, -60.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Acoustic Detail Enhancer", {
            { P::model, 1.0f }, { P::lowLevel, 4.0f }, { P::highLevel, 2.5f },
            { P::output, -1.0f }, { P::floorDb, -60.0f }, { P::mix, 85.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Clean Guitar Sustain Bloom", {
            { P::model, 1.0f }, { P::lowLevel, 5.5f }, { P::highLevel, 3.0f },
            { P::output, -2.0f }, { P::floorDb, -58.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Drums
        { "Drums", "Drum Room Energy Lift", {
            { P::model, 2.0f }, { P::lowLevel, 6.0f }, { P::highLevel, 4.5f },
            { P::output, -2.5f }, { P::floorDb, -66.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Parallel Thickener", {
            { P::model, 2.0f }, { P::lowLevel, 7.5f }, { P::highLevel, 7.0f },
            { P::output, -2.0f }, { P::floorDb, -64.0f }, { P::mix, 40.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Snare Ghost-Note Revealer", {
            { P::model, 2.0f }, { P::lowLevel, 5.0f }, { P::highLevel, 3.5f },
            { P::output, -1.5f }, { P::floorDb, -56.0f }, { P::mix, 85.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Drum Bus Punch & Tail", {
            { P::model, 2.0f }, { P::lowLevel, 3.5f }, { P::highLevel, 4.5f },
            { P::output, -1.5f }, { P::floorDb, -64.0f }, { P::mix, 75.0f }, { P::stereoLink, 0.0f }
        }},
        // Keys & Synths
        { "Keys & Synths", "Piano Resonance & Body", {
            { P::model, 0.0f }, { P::lowLevel, 3.2f }, { P::highLevel, 2.5f },
            { P::output, -1.0f }, { P::floorDb, -64.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Keys & Synths", "Synth Pads Rich Tail", {
            { P::model, 1.0f }, { P::lowLevel, 4.2f }, { P::highLevel, 2.0f },
            { P::output, -1.5f }, { P::floorDb, -66.0f }, { P::mix, 100.0f }, { P::stereoLink, 1.0f }
        }},
        // Mastering & Mix Bus
        { "Mastering", "Mastering Micro-Dynamics", {
            { P::model, 0.0f }, { P::lowLevel, 1.8f }, { P::highLevel, 2.0f },
            { P::output, -0.8f }, { P::floorDb, -68.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Mix Bus Instant Energy", {
            { P::model, 2.0f }, { P::lowLevel, 2.4f }, { P::highLevel, 3.0f },
            { P::output, -1.2f }, { P::floorDb, -66.0f }, { P::mix, 70.0f }, { P::stereoLink, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "Pure Upward Detail Lift (No Down GR)", {
            { P::model, 0.0f }, { P::lowLevel, 4.5f }, { P::highLevel, 0.0f },
            { P::output, -2.0f }, { P::floorDb, -62.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Reverb Return Tail Enhancer", {
            { P::model, 1.0f }, { P::lowLevel, 5.5f }, { P::highLevel, 1.5f },
            { P::output, -2.5f }, { P::floorDb, -68.0f }, { P::mix, 100.0f }, { P::stereoLink, 1.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLabUpDownAudioProcessor::CompLabUpDownAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "CompLabUpDownState", createParameterLayout()),
       presetManager (apvts, "CompLab UpDown", "CompLabUpDownPreset", createUpDownFactoryPresets(), "Factory/Init Neutral")
#else
     : apvts (*this, nullptr, "CompLabUpDownState", createParameterLayout()),
       presetManager (apvts, "CompLab UpDown", "CompLabUpDownPreset", createUpDownFactoryPresets(), "Factory/Init Neutral")
#endif
{
    modelParam      = apvts.getRawParameterValue (ParamIDs::model);
    lowLevelParam   = apvts.getRawParameterValue (ParamIDs::lowLevel);
    highLevelParam  = apvts.getRawParameterValue (ParamIDs::highLevel);
    outputParam     = apvts.getRawParameterValue (ParamIDs::output);
    floorDbParam    = apvts.getRawParameterValue (ParamIDs::floorDb);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
    embedMeterData.setMeterMode (1); // Default UpDown center VU to OUT
}

CompLabUpDownAudioProcessor::~CompLabUpDownAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabUpDownAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto signedDb = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (std::abs (value) < 0.05f)
                return juce::String ("0.0 dB");
            return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
        });

    auto dialFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (value < 0.05f)
                return juce::String ("Off");
            return juce::String (value, 1);
        });

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::model, 1 },
        "UpDown Mode",
        complab::updown::getUpDownModelNames(),
        static_cast<int> (complab::updown::UpDownModelId::Modern_Clean)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::lowLevel, 1 },
        "Low Level (Up)",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f),
        0.0f,
        dialFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::highLevel, 1 },
        "High Level (Down)",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f),
        0.0f,
        dialFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 },
        "Output",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::floorDb, 1 },
        "Up Floor",
        juce::NormalisableRange<float> (-80.0f, -36.0f, 0.5f),
        -64.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (value, 1) + " dB";
            })));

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
const juce::String CompLabUpDownAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLabUpDownAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabUpDownAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabUpDownAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabUpDownAudioProcessor::getTailLengthSeconds() const
{
    return (baseSampleRate > 0.0)
         ? (static_cast<double> (getLatencySamples()) / baseSampleRate)
         : 0.0;
}

juce::AudioProcessorParameter* CompLabUpDownAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLabUpDownAudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLabUpDownAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLabUpDownAudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLabUpDownAudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLabUpDownAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLabUpDownAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    baseSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
    baseBlockSize  = std::max (64, samplesPerBlock);

    const int osIdx = juce::jlimit (0, 2, static_cast<int> (std::lround (oversamplingParam->load (std::memory_order_relaxed))));
    const auto osMode = static_cast<complab::OversamplingFactor> (osIdx);
    currentOsFactor   = complab::getOversamplingMultiplier (osMode);

    oversampler.prepare (baseBlockSize, baseSampleRate);
    compressor.prepare (baseSampleRate * currentOsFactor, baseBlockSize * currentOsFactor);
    setLatencySamples (complab::StereoOversampler::getLatencySamples (osMode)
                     + (compressor.getLatencySamples() / std::max (1, currentOsFactor)));
    seekDetector.reset();
    meterData.reset();
    embedMeterData.reset();
}

void CompLabUpDownAudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    seekDetector.reset();
    meterData.reset();
    embedMeterData.reset();
}

void CompLabUpDownAudioProcessor::reset()
{
    oversampler.reset();
    compressor.reset();
    seekDetector.reset();
    meterData.reset();
    embedMeterData.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabUpDownAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void CompLabUpDownAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int  osIdx    = juce::jlimit (0, 2, static_cast<int> (std::lround (oversamplingParam->load (std::memory_order_relaxed))));
    const auto osMode   = static_cast<complab::OversamplingFactor> (osIdx);
    const int  osFactor = complab::getOversamplingMultiplier (osMode);

    if (osFactor != currentOsFactor)
    {
        currentOsFactor = osFactor;
        oversampler.reset();
        compressor.prepare (baseSampleRate * currentOsFactor, baseBlockSize * currentOsFactor);
        setLatencySamples (complab::StereoOversampler::getLatencySamples (osMode)
                         + (compressor.getLatencySamples() / std::max (1, currentOsFactor)));
    }

    complab::updown::UpDownParameters params;

    const int modelIdx = juce::jlimit (0, static_cast<int> (complab::updown::UpDownModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));

    params.model      = static_cast<complab::updown::UpDownModelId> (modelIdx);
    params.lowLevel   = lowLevelParam->load (std::memory_order_relaxed);
    params.highLevel  = highLevelParam->load (std::memory_order_relaxed);
    params.outputDb   = outputParam->load (std::memory_order_relaxed);
    params.floorDb    = floorDbParam->load (std::memory_order_relaxed);
    params.mix        = mixParam->load (std::memory_order_relaxed);
    params.stereoMode = (stereoLinkParam->load (std::memory_order_relaxed) >= 0.5f)
                            ? complab::StereoMode::DualMono
                            : complab::StereoMode::Linked;
    params.bypass     = bypassParam->load (std::memory_order_relaxed) >= 0.5f;

    if (seekDetector.checkForSeek (getPlayHead(), baseSampleRate, buffer.getNumSamples()))
    {
        oversampler.reset();
        compressor.reset();
    }

    oversampler.process (buffer, nullptr, osMode,
                         [this, &params] (juce::AudioBuffer<float>& osMain, const juce::AudioBuffer<float>*) noexcept
                         {
                             compressor.process (osMain, params, meterData);
                         });

    meterData.copyRawTo (embedMeterData, buffer.getMagnitude (0, buffer.getNumSamples()));
}

//==============================================================================
bool CompLabUpDownAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLabUpDownAudioProcessor::createEditor()
{
    return new CompLabUpDownAudioProcessorEditor (*this);
}

//==============================================================================
void CompLabUpDownAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabUpDownAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLabUpDownAudioProcessor();
}
