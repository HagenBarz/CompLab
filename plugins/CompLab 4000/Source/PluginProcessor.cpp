/*
  ==============================================================================

    Comp Lab 4000
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> create4000FactoryPresets()
{
    using P = CompLab4000AudioProcessor::ParamIDs;
    constexpr float kEBus   = static_cast<float> (complab::bus4000::Bus4000ModelId::E_Bus);
    constexpr float kGBus   = static_cast<float> (complab::bus4000::Bus4000ModelId::G_Bus);
    constexpr float kModern = static_cast<float> (complab::bus4000::Bus4000ModelId::Modern_Bus);

    return {
        // Factory
        { "Factory", "Init G-Bus", {
            { P::model, kGBus }, { P::threshold, -12.0f }, { P::makeup, 0.0f },
            { P::ratio, 4.0f }, { P::attack, 10.0f }, { P::release, 300.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Mix Bus
        { "Mix Bus", "Classic Mix Bus Glue 4:1 Auto", {
            { P::model, kGBus }, { P::threshold, -14.0f }, { P::makeup, 2.0f },
            { P::ratio, 4.0f }, { P::attack, 10.0f }, { P::release, 300.0f }, { P::autoRelease, 1.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "British Pop Glue 30ms Auto", {
            { P::model, kGBus }, { P::threshold, -15.0f }, { P::makeup, 2.5f },
            { P::ratio, 4.0f }, { P::attack, 30.0f }, { P::release, 300.0f }, { P::autoRelease, 1.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "E-Bus Rock Bite", {
            { P::model, kEBus }, { P::threshold, -16.0f }, { P::makeup, 3.0f },
            { P::ratio, 4.0f }, { P::attack, 3.0f }, { P::release, 100.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "EDM & Hip-Hop Tight Bounce", {
            { P::model, kGBus }, { P::threshold, -16.0f }, { P::makeup, 3.0f },
            { P::ratio, 4.0f }, { P::attack, 10.0f }, { P::release, 100.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 110.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Acoustic & Jazz Open Bus", {
            { P::model, kModern }, { P::threshold, -13.0f }, { P::makeup, 1.2f },
            { P::ratio, 1.8f }, { P::attack, 30.0f }, { P::release, 600.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Mastering
        { "Mastering", "Gentle Master 2:1", {
            { P::model, kGBus }, { P::threshold, -11.0f }, { P::makeup, 1.2f },
            { P::ratio, 2.0f }, { P::attack, 30.0f }, { P::release, 300.0f }, { P::autoRelease, 1.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Modern Transparent Bus", {
            { P::model, kModern }, { P::threshold, -12.0f }, { P::makeup, 1.5f },
            { P::ratio, 2.0f }, { P::attack, 10.0f }, { P::release, 300.0f }, { P::autoRelease, 1.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Dual-Mono Stereo Width Master", {
            { P::model, kModern }, { P::threshold, -12.5f }, { P::makeup, 1.2f },
            { P::ratio, 1.6f }, { P::attack, 30.0f }, { P::release, 400.0f }, { P::autoRelease, 1.0f },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 1.0f }
        }},
        // Drums
        { "Drums", "Punchy Drum Bus", {
            { P::model, kEBus }, { P::threshold, -18.0f }, { P::makeup, 4.0f },
            { P::ratio, 4.0f }, { P::attack, 30.0f }, { P::release, 100.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Parallel Drum Crush", {
            { P::model, kEBus }, { P::threshold, -26.0f }, { P::makeup, 8.0f },
            { P::ratio, 10.0f }, { P::attack, 0.3f }, { P::release, 100.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 35.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Snare & Percussion Snap", {
            { P::model, kEBus }, { P::threshold, -18.0f }, { P::makeup, 3.5f },
            { P::ratio, 6.0f }, { P::attack, 10.0f }, { P::release, 100.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 120.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Overhead Glue Auto", {
            { P::model, kGBus }, { P::threshold, -16.0f }, { P::makeup, 2.5f },
            { P::ratio, 3.0f }, { P::attack, 3.0f }, { P::release, 300.0f }, { P::autoRelease, 1.0f },
            { P::scHpf, 180.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Sub-Buses & Instruments
        { "Instruments", "Vocal Bus Cohesion", {
            { P::model, kGBus }, { P::threshold, -18.0f }, { P::makeup, 3.0f },
            { P::ratio, 3.0f }, { P::attack, 3.0f }, { P::release, 200.0f }, { P::autoRelease, 1.0f },
            { P::scHpf, 110.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Instruments", "Guitar Bus Tight Chug", {
            { P::model, kEBus }, { P::threshold, -17.0f }, { P::makeup, 2.5f },
            { P::ratio, 4.0f }, { P::attack, 10.0f }, { P::release, 150.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Instruments", "Synth & Keys Bus Polish", {
            { P::model, kModern }, { P::threshold, -16.0f }, { P::makeup, 2.0f },
            { P::ratio, 2.5f }, { P::attack, 10.0f }, { P::release, 250.0f }, { P::autoRelease, 1.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Instruments", "Piano Pop Punch", {
            { P::model, kGBus }, { P::threshold, -17.0f }, { P::makeup, 3.0f },
            { P::ratio, 4.0f }, { P::attack, 10.0f }, { P::release, 150.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 85.0f }, { P::stereoLink, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "Sidechain Kick Pumping (EXT)", {
            { P::model, kModern }, { P::threshold, -26.0f }, { P::makeup, 0.0f },
            { P::ratio, 8.0f }, { P::attack, 0.3f }, { P::release, 140.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Parallel Mix Bus Energy", {
            { P::model, kEBus }, { P::threshold, -24.0f }, { P::makeup, 6.5f },
            { P::ratio, 8.0f }, { P::attack, 1.0f }, { P::release, 100.0f }, { P::autoRelease, 0.0f },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 25.0f }, { P::stereoLink, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLab4000AudioProcessor::CompLab4000AudioProcessor()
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
       apvts (*this, nullptr, "CompLab4000State", createParameterLayout()),
       presetManager (apvts, "CompLab 4000", "CompLab4000Preset", create4000FactoryPresets(), "Factory/Init G-Bus")
#else
     : apvts (*this, nullptr, "CompLab4000State", createParameterLayout()),
       presetManager (apvts, "CompLab 4000", "CompLab4000Preset", create4000FactoryPresets(), "Factory/Init G-Bus")
#endif
{
    modelParam       = apvts.getRawParameterValue (ParamIDs::model);
    thresholdParam   = apvts.getRawParameterValue (ParamIDs::threshold);
    makeupParam      = apvts.getRawParameterValue (ParamIDs::makeup);
    ratioParam       = apvts.getRawParameterValue (ParamIDs::ratio);
    attackParam      = apvts.getRawParameterValue (ParamIDs::attack);
    releaseParam     = apvts.getRawParameterValue (ParamIDs::release);
    autoReleaseParam = apvts.getRawParameterValue (ParamIDs::autoRelease);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLab4000AudioProcessor::~CompLab4000AudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLab4000AudioProcessor::createParameterLayout()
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
        "Bus Model",
        complab::bus4000::getBus4000ModelNames(),
        static_cast<int> (complab::bus4000::Bus4000ModelId::G_Bus)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::threshold, 1 },
        "Threshold",
        juce::NormalisableRange<float> (-40.0f, 0.0f, 0.1f),
        -12.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (std::abs (value) < 0.05f)
                    return juce::String ("0.0 dB");
                return juce::String (value, 1) + " dB";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::makeup, 1 },
        "Makeup",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::ratio, 1 },
        "Ratio",
        juce::NormalisableRange<float> (1.2f, 20.0f, 0.05f, 0.42f),
        4.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (value, 1) + " : 1";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 },
        "Attack",
        juce::NormalisableRange<float> (0.1f, 30.0f, 0.05f, 0.35f),
        10.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (value < 1.0f)
                    return juce::String (value, 2) + " ms";
                return juce::String (value, 1) + " ms";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::release, 1 },
        "Release",
        juce::NormalisableRange<float> (50.0f, 2000.0f, 1.0f, 0.42f),
        300.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (juce::roundToInt (value)) + " ms";
            })));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::autoRelease, 1 },
        "Auto Release",
        false));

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
const juce::String CompLab4000AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLab4000AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLab4000AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLab4000AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLab4000AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLab4000AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLab4000AudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLab4000AudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLab4000AudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLab4000AudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLab4000AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLab4000AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLab4000AudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLab4000AudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLab4000AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLab4000AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::bus4000::Bus4000Parameters params;

    const int modelIdx = juce::jlimit (0,
                                       static_cast<int> (complab::bus4000::Bus4000ModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));

    params.model       = static_cast<complab::bus4000::Bus4000ModelId> (modelIdx);
    params.thresholdDb = thresholdParam->load (std::memory_order_relaxed);
    params.makeupDb    = makeupParam->load (std::memory_order_relaxed);
    params.ratio       = ratioParam->load (std::memory_order_relaxed);
    params.attackMs    = attackParam->load (std::memory_order_relaxed);
    params.releaseMs   = releaseParam->load (std::memory_order_relaxed);
    params.autoRelease = autoReleaseParam->load (std::memory_order_relaxed) >= 0.5f;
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
bool CompLab4000AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLab4000AudioProcessor::createEditor()
{
    return new CompLab4000AudioProcessorEditor (*this);
}

//==============================================================================
void CompLab4000AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLab4000AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLab4000AudioProcessor();
}
