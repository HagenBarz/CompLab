/*
  ==============================================================================

    Comp Lab PWM
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> createPwmFactoryPresets()
{
    using P = CompLabPWMAudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init Pye 4060", {
            { P::model, 0.0f }, { P::threshold, -14.0f }, { P::makeup, 0.0f },
            { P::ratio, 3.0f }, { P::attack, 2.0f }, { P::decay, 250.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Drums
        { "Drums", "Ultra-Fast Drum Bus Snap", {
            { P::model, 0.0f }, { P::threshold, -18.0f }, { P::makeup, 4.0f },
            { P::ratio, 5.0f }, { P::attack, 0.4f }, { P::decay, 120.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 85.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Snare & Percussion Crack", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::makeup, 3.5f },
            { P::ratio, 8.0f }, { P::attack, 4.5f }, { P::decay, 100.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Parallel PWM Punch", {
            { P::model, 0.0f }, { P::threshold, -26.0f }, { P::makeup, 8.0f },
            { P::ratio, 20.0f }, { P::attack, 0.15f }, { P::decay, 90.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::mix, 35.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Kick Attack Shaper", {
            { P::model, 0.0f }, { P::threshold, -17.0f }, { P::makeup, 3.5f },
            { P::ratio, 6.0f }, { P::attack, 8.0f }, { P::decay, 85.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Room Mics Pye Smash", {
            { P::model, 0.0f }, { P::threshold, -24.0f }, { P::makeup, 7.0f },
            { P::ratio, 12.0f }, { P::attack, 0.2f }, { P::decay, 160.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals
        { "Vocals", "Broadcast Vocal Control", {
            { P::model, 0.0f }, { P::threshold, -18.0f }, { P::makeup, 3.5f },
            { P::ratio, 3.5f }, { P::attack, 1.0f }, { P::decay, 250.0f }, { P::autoDecay, 1.0f },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Pop Vocal Glassy Sheen (STC-8)", {
            { P::model, 1.0f }, { P::threshold, -17.0f }, { P::makeup, 3.0f },
            { P::ratio, 3.0f }, { P::attack, 2.5f }, { P::decay, 220.0f }, { P::autoDecay, 1.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Voiceover & Podcast Crisp", {
            { P::model, 2.0f }, { P::threshold, -20.0f }, { P::makeup, 4.0f },
            { P::ratio, 4.5f }, { P::attack, 0.5f }, { P::decay, 180.0f }, { P::autoDecay, 1.0f },
            { P::scHpf, 110.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Precision Bass Anchor", {
            { P::model, 0.0f }, { P::threshold, -17.0f }, { P::makeup, 3.5f },
            { P::ratio, 5.0f }, { P::attack, 3.5f }, { P::decay, 150.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Acoustic Guitar Clean Catch", {
            { P::model, 2.0f }, { P::threshold, -18.0f }, { P::makeup, 2.5f },
            { P::ratio, 3.0f }, { P::attack, 0.8f }, { P::decay, 160.0f }, { P::autoDecay, 1.0f },
            { P::scHpf, 105.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Funk & Clean Guitar Snap", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::makeup, 3.0f },
            { P::ratio, 5.0f }, { P::attack, 5.0f }, { P::decay, 90.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Mix Bus & Mastering
        { "Mastering", "STC-8 Mastering Glue", {
            { P::model, 1.0f }, { P::threshold, -12.0f }, { P::makeup, 1.5f },
            { P::ratio, 2.0f }, { P::attack, 8.0f }, { P::decay, 350.0f }, { P::autoDecay, 1.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Modern Transparent PWM", {
            { P::model, 2.0f }, { P::threshold, -13.0f }, { P::makeup, 1.5f },
            { P::ratio, 2.5f }, { P::attack, 3.0f }, { P::decay, 200.0f }, { P::autoDecay, 1.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Mix Bus Punchy British Pye", {
            { P::model, 0.0f }, { P::threshold, -14.0f }, { P::makeup, 2.2f },
            { P::ratio, 2.5f }, { P::attack, 10.0f }, { P::decay, 250.0f }, { P::autoDecay, 1.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "STC-8 Open Glass Bus", {
            { P::model, 1.0f }, { P::threshold, -13.0f }, { P::makeup, 1.8f },
            { P::ratio, 2.2f }, { P::attack, 6.0f }, { P::decay, 280.0f }, { P::autoDecay, 1.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Synth & Electronic Bus Tight", {
            { P::model, 2.0f }, { P::threshold, -15.0f }, { P::makeup, 2.5f },
            { P::ratio, 3.5f }, { P::attack, 1.5f }, { P::decay, 140.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "Ultra-Fast PWM Peak Limiter", {
            { P::model, 2.0f }, { P::threshold, -8.0f }, { P::makeup, 3.0f },
            { P::ratio, 50.0f }, { P::attack, 0.05f }, { P::decay, 75.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Sidechain Kick Pump (EXT)", {
            { P::model, 2.0f }, { P::threshold, -26.0f }, { P::makeup, 0.0f },
            { P::ratio, 10.0f }, { P::attack, 0.1f }, { P::decay, 130.0f }, { P::autoDecay, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLabPWMAudioProcessor::CompLabPWMAudioProcessor()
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
       apvts (*this, nullptr, "CompLabPWMState", createParameterLayout()),
       presetManager (apvts, "CompLab PWM", "CompLabPWMPreset", createPwmFactoryPresets(), "Factory/Init Pye 4060")
#else
     : apvts (*this, nullptr, "CompLabPWMState", createParameterLayout()),
       presetManager (apvts, "CompLab PWM", "CompLabPWMPreset", createPwmFactoryPresets(), "Factory/Init Pye 4060")
#endif
{
    modelParam        = apvts.getRawParameterValue (ParamIDs::model);
    thresholdParam    = apvts.getRawParameterValue (ParamIDs::threshold);
    makeupParam       = apvts.getRawParameterValue (ParamIDs::makeup);
    ratioParam        = apvts.getRawParameterValue (ParamIDs::ratio);
    attackParam       = apvts.getRawParameterValue (ParamIDs::attack);
    decayParam        = apvts.getRawParameterValue (ParamIDs::decay);
    autoDecayParam    = apvts.getRawParameterValue (ParamIDs::autoDecay);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLabPWMAudioProcessor::~CompLabPWMAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabPWMAudioProcessor::createParameterLayout()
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
        "PWM Model",
        complab::pwm::getPwmModelNames(),
        static_cast<int> (complab::pwm::PwmModelId::Pye_4060)));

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
        juce::ParameterID { ParamIDs::makeup, 1 },
        "Makeup",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::ratio, 1 },
        "Ratio",
        juce::NormalisableRange<float> (1.5f, 50.0f, 0.05f, 0.35f),
        3.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (value >= 49.5f)
                    return juce::String ("LIMIT");
                return juce::String (value, 1) + " : 1";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 },
        "Attack",
        juce::NormalisableRange<float> (0.05f, 25.0f, 0.01f, 0.30f),
        2.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (value < 1.0f)
                    return juce::String (value, 2) + " ms";
                return juce::String (value, 1) + " ms";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::decay, 1 },
        "Decay",
        juce::NormalisableRange<float> (50.0f, 2000.0f, 1.0f, 0.42f),
        250.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (value >= 1000.0f)
                    return juce::String (value * 0.001f, 2) + " s";
                return juce::String (juce::roundToInt (value)) + " ms";
            })));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::autoDecay, 1 },
        "Auto Decay",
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
const juce::String CompLabPWMAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLabPWMAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabPWMAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabPWMAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabPWMAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLabPWMAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLabPWMAudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLabPWMAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLabPWMAudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLabPWMAudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLabPWMAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLabPWMAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLabPWMAudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLabPWMAudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabPWMAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLabPWMAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::pwm::PwmParameters params;

    const int modelIdx = juce::jlimit (0, static_cast<int> (complab::pwm::PwmModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));

    params.model       = static_cast<complab::pwm::PwmModelId> (modelIdx);
    params.thresholdDb = thresholdParam->load (std::memory_order_relaxed);
    params.makeupDb    = makeupParam->load (std::memory_order_relaxed);
    params.ratio       = ratioParam->load (std::memory_order_relaxed);
    params.attackMs    = attackParam->load (std::memory_order_relaxed);
    params.decayMs     = decayParam->load (std::memory_order_relaxed);
    params.autoDecay   = autoDecayParam->load (std::memory_order_relaxed) >= 0.5f;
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
bool CompLabPWMAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLabPWMAudioProcessor::createEditor()
{
    return new CompLabPWMAudioProcessorEditor (*this);
}

//==============================================================================
void CompLabPWMAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabPWMAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLabPWMAudioProcessor();
}
