/*
  ==============================================================================

    Comp Lab 33609
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> create33609FactoryPresets()
{
    using P = CompLab33609AudioProcessor::ParamIDs;
    using CRec = complab::diode33609::CompRecoveryStep;
    using LRec = complab::diode33609::LimRecoveryStep;
    constexpr float k2254   = static_cast<float> (complab::diode33609::Diode33609ModelId::Vintage_2254);
    constexpr float k33609  = static_cast<float> (complab::diode33609::Diode33609ModelId::Bus_33609);
    constexpr float kModern = static_cast<float> (complab::diode33609::Diode33609ModelId::Modern_Diode);

    constexpr float kC100  = static_cast<float> (CRec::Ms100);
    constexpr float kC400  = static_cast<float> (CRec::Ms400);
    constexpr float kCA1   = static_cast<float> (CRec::A1);
    constexpr float kCA2   = static_cast<float> (CRec::A2);

    constexpr float kL50   = static_cast<float> (LRec::Ms50);
    constexpr float kL100  = static_cast<float> (LRec::Ms100);
    constexpr float kL200  = static_cast<float> (LRec::Ms200);
    constexpr float kLA1   = static_cast<float> (LRec::A1);

    return {
        // Factory
        { "Factory", "Init 33609 Bus", {
            { P::model, k33609 }, { P::compIn, 1.0f }, { P::compThresh, -14.0f }, { P::makeup, 0.0f },
            { P::compRatio, 3.0f }, { P::compAttack, 0.0f }, { P::compRecovery, kC400 },
            { P::limitIn, 0.0f }, { P::limThresh, -4.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL200 },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Mix Bus
        { "Mix Bus", "Classic Mix Bus Glue (A1)", {
            { P::model, k33609 }, { P::compIn, 1.0f }, { P::compThresh, -14.0f }, { P::makeup, 2.0f },
            { P::compRatio, 2.0f }, { P::compAttack, 1.0f }, { P::compRecovery, kCA1 },
            { P::limitIn, 0.0f }, { P::limThresh, -4.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL200 },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "2254 Vintage Mojo (A1)", {
            { P::model, k2254 }, { P::compIn, 1.0f }, { P::compThresh, -16.0f }, { P::makeup, 3.0f },
            { P::compRatio, 3.0f }, { P::compAttack, 0.0f }, { P::compRecovery, kCA1 },
            { P::limitIn, 1.0f }, { P::limThresh, -5.0f }, { P::limAttack, 1.0f }, { P::limRecovery, kL200 },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Rock & Indie Thick Bus", {
            { P::model, k33609 }, { P::compIn, 1.0f }, { P::compThresh, -17.0f }, { P::makeup, 3.5f },
            { P::compRatio, 3.0f }, { P::compAttack, 1.0f }, { P::compRecovery, kC400 },
            { P::limitIn, 1.0f }, { P::limThresh, -4.5f }, { P::limAttack, 1.0f }, { P::limRecovery, kL100 },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mix Bus", "Electronic Punch + Peak Catch", {
            { P::model, kModern }, { P::compIn, 1.0f }, { P::compThresh, -15.0f }, { P::makeup, 2.5f },
            { P::compRatio, 2.5f }, { P::compAttack, 1.0f }, { P::compRecovery, kC100 },
            { P::limitIn, 1.0f }, { P::limThresh, -3.5f }, { P::limAttack, 0.0f }, { P::limRecovery, kL50 },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Mastering
        { "Mastering", "Master Bus Gentle 1.2:1 (A2)", {
            { P::model, k33609 }, { P::compIn, 1.0f }, { P::compThresh, -12.0f }, { P::makeup, 1.2f },
            { P::compRatio, 1.2f }, { P::compAttack, 1.0f }, { P::compRecovery, kCA2 },
            { P::limitIn, 1.0f }, { P::limThresh, -3.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kLA1 },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Modern Clean Diode Bus (A1)", {
            { P::model, kModern }, { P::compIn, 1.0f }, { P::compThresh, -13.0f }, { P::makeup, 1.5f },
            { P::compRatio, 2.0f }, { P::compAttack, 1.0f }, { P::compRecovery, kCA1 },
            { P::limitIn, 1.0f }, { P::limThresh, -2.5f }, { P::limAttack, 0.0f }, { P::limRecovery, kLA1 },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Mastering Dual-Mono Wide (A2)", {
            { P::model, k33609 }, { P::compIn, 1.0f }, { P::compThresh, -13.0f }, { P::makeup, 1.4f },
            { P::compRatio, 1.5f }, { P::compAttack, 1.0f }, { P::compRecovery, kCA2 },
            { P::limitIn, 1.0f }, { P::limThresh, -2.5f }, { P::limAttack, 1.0f }, { P::limRecovery, kLA1 },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 1.0f }
        }},
        // Drums
        { "Drums", "Drum Bus Smash + Limiter", {
            { P::model, k2254 }, { P::compIn, 1.0f }, { P::compThresh, -20.0f }, { P::makeup, 5.0f },
            { P::compRatio, 4.0f }, { P::compAttack, 1.0f }, { P::compRecovery, kC100 },
            { P::limitIn, 1.0f }, { P::limThresh, -6.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL100 },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Parallel British Crush", {
            { P::model, k2254 }, { P::compIn, 1.0f }, { P::compThresh, -28.0f }, { P::makeup, 8.5f },
            { P::compRatio, 6.0f }, { P::compAttack, 0.0f }, { P::compRecovery, kC100 },
            { P::limitIn, 1.0f }, { P::limThresh, -10.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL50 },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 35.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Drum Room Explosive 2254", {
            { P::model, k2254 }, { P::compIn, 1.0f }, { P::compThresh, -24.0f }, { P::makeup, 7.0f },
            { P::compRatio, 6.0f }, { P::compAttack, 0.0f }, { P::compRecovery, kC100 },
            { P::limitIn, 1.0f }, { P::limThresh, -8.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL100 },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Overheads Crisp & Warm (A1)", {
            { P::model, k33609 }, { P::compIn, 1.0f }, { P::compThresh, -16.0f }, { P::makeup, 2.5f },
            { P::compRatio, 2.5f }, { P::compAttack, 0.0f }, { P::compRecovery, kCA1 },
            { P::limitIn, 1.0f }, { P::limThresh, -5.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL100 },
            { P::scHpf, 180.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals
        { "Vocals", "Vocal Comp + Peak Limiter (A2)", {
            { P::model, k33609 }, { P::compIn, 1.0f }, { P::compThresh, -18.0f }, { P::makeup, 3.5f },
            { P::compRatio, 3.0f }, { P::compAttack, 0.0f }, { P::compRecovery, kCA2 },
            { P::limitIn, 1.0f }, { P::limThresh, -6.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kLA1 },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "2254 Thick Rock Vocal", {
            { P::model, k2254 }, { P::compIn, 1.0f }, { P::compThresh, -20.0f }, { P::makeup, 4.5f },
            { P::compRatio, 4.0f }, { P::compAttack, 0.0f }, { P::compRecovery, kC400 },
            { P::limitIn, 1.0f }, { P::limThresh, -7.0f }, { P::limAttack, 1.0f }, { P::limRecovery, kL100 },
            { P::scHpf, 105.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Fat British Bass Anchor", {
            { P::model, k2254 }, { P::compIn, 1.0f }, { P::compThresh, -18.0f }, { P::makeup, 4.0f },
            { P::compRatio, 4.0f }, { P::compAttack, 1.0f }, { P::compRecovery, kC100 },
            { P::limitIn, 1.0f }, { P::limThresh, -6.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL100 },
            { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Guitar Bus Wall Glue (A1)", {
            { P::model, k33609 }, { P::compIn, 1.0f }, { P::compThresh, -16.0f }, { P::makeup, 2.5f },
            { P::compRatio, 3.0f }, { P::compAttack, 1.0f }, { P::compRecovery, kCA1 },
            { P::limitIn, 0.0f }, { P::limThresh, -4.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL200 },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Piano & Keys Thick Sustain (A2)", {
            { P::model, k2254 }, { P::compIn, 1.0f }, { P::compThresh, -16.0f }, { P::makeup, 3.0f },
            { P::compRatio, 2.5f }, { P::compAttack, 1.0f }, { P::compRecovery, kCA2 },
            { P::limitIn, 1.0f }, { P::limThresh, -5.0f }, { P::limAttack, 1.0f }, { P::limRecovery, kL200 },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 90.0f }, { P::stereoLink, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "Peak Limiter Only (Comp Off)", {
            { P::model, k33609 }, { P::compIn, 0.0f }, { P::compThresh, 0.0f }, { P::makeup, 0.0f },
            { P::compRatio, 1.5f }, { P::compAttack, 1.0f }, { P::compRecovery, kC400 },
            { P::limitIn, 1.0f }, { P::limThresh, -6.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL100 },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Sidechain Kick Pump (EXT)", {
            { P::model, kModern }, { P::compIn, 1.0f }, { P::compThresh, -26.0f }, { P::makeup, 0.0f },
            { P::compRatio, 6.0f }, { P::compAttack, 0.0f }, { P::compRecovery, kC100 },
            { P::limitIn, 0.0f }, { P::limThresh, -4.0f }, { P::limAttack, 0.0f }, { P::limRecovery, kL200 },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLab33609AudioProcessor::CompLab33609AudioProcessor()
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
       apvts (*this, nullptr, "CompLab33609State", createParameterLayout()),
       presetManager (apvts, "CompLab 33609", "CompLab33609Preset", create33609FactoryPresets(), "Factory/Init 33609 Bus")
#else
     : apvts (*this, nullptr, "CompLab33609State", createParameterLayout()),
       presetManager (apvts, "CompLab 33609", "CompLab33609Preset", create33609FactoryPresets(), "Factory/Init 33609 Bus")
#endif
{
    modelParam        = apvts.getRawParameterValue (ParamIDs::model);
    compInParam       = apvts.getRawParameterValue (ParamIDs::compIn);
    compThreshParam   = apvts.getRawParameterValue (ParamIDs::compThresh);
    makeupParam       = apvts.getRawParameterValue (ParamIDs::makeup);
    compRatioParam    = apvts.getRawParameterValue (ParamIDs::compRatio);
    compAttackParam   = apvts.getRawParameterValue (ParamIDs::compAttack);
    compRecoveryParam = apvts.getRawParameterValue (ParamIDs::compRecovery);
    limitInParam      = apvts.getRawParameterValue (ParamIDs::limitIn);
    limThreshParam    = apvts.getRawParameterValue (ParamIDs::limThresh);
    limAttackParam    = apvts.getRawParameterValue (ParamIDs::limAttack);
    limRecoveryParam  = apvts.getRawParameterValue (ParamIDs::limRecovery);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLab33609AudioProcessor::~CompLab33609AudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLab33609AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto signedDb = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (std::abs (value) < 0.05f)
                return juce::String ("0.0 dB");
            return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
        });

    auto threshDb = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (std::abs (value) < 0.05f)
                return juce::String ("0.0 dB");
            return juce::String (value, 1) + " dB";
        });

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::model, 1 },
        "Diode Model",
        complab::diode33609::getDiode33609ModelNames(),
        static_cast<int> (complab::diode33609::Diode33609ModelId::Bus_33609)));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::compIn, 1 },
        "Compressor In",
        true));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::compThresh, 1 },
        "Comp Threshold",
        juce::NormalisableRange<float> (-36.0f, 0.0f, 0.1f),
        -14.0f,
        threshDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::makeup, 1 },
        "Makeup",
        juce::NormalisableRange<float> (-6.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::compRatio, 1 },
        "Ratio",
        juce::NormalisableRange<float> (1.1f, 6.0f, 0.05f, 0.70f),
        3.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (value, 1) + " : 1";
            })));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::compAttack, 1 },
        "Comp Attack",
        juce::StringArray { "Fast", "Slow" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::compRecovery, 1 },
        "Recovery",
        complab::diode33609::getCompRecoveryStepNames(),
        static_cast<int> (complab::diode33609::CompRecoveryStep::Ms400)));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::limitIn, 1 },
        "Limiter",
        juce::StringArray { "Off", "On" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::limThresh, 1 },
        "Limiter Threshold",
        juce::NormalisableRange<float> (-24.0f, 0.0f, 0.1f),
        -4.0f,
        threshDb));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::limAttack, 1 },
        "Limiter Attack",
        juce::StringArray { "Fast", "Slow" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::limRecovery, 1 },
        "Limiter Recovery",
        complab::diode33609::getLimRecoveryStepNames(),
        static_cast<int> (complab::diode33609::LimRecoveryStep::Ms200)));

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
const juce::String CompLab33609AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLab33609AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLab33609AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLab33609AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLab33609AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLab33609AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLab33609AudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLab33609AudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLab33609AudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLab33609AudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLab33609AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLab33609AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLab33609AudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLab33609AudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLab33609AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLab33609AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::diode33609::Diode33609Parameters params;

    const int modelIdx   = juce::jlimit (0, static_cast<int> (complab::diode33609::Diode33609ModelId::NumModels) - 1,
                                         static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int compRecIdx = juce::jlimit (0, 5, static_cast<int> (std::lround (compRecoveryParam->load (std::memory_order_relaxed))));
    const int limRecIdx  = juce::jlimit (0, 5, static_cast<int> (std::lround (limRecoveryParam->load (std::memory_order_relaxed))));

    params.model          = static_cast<complab::diode33609::Diode33609ModelId> (modelIdx);
    params.compIn         = compInParam->load (std::memory_order_relaxed) >= 0.5f;
    params.compThreshDb   = compThreshParam->load (std::memory_order_relaxed);
    params.makeupDb       = makeupParam->load (std::memory_order_relaxed);
    params.compRatio      = compRatioParam->load (std::memory_order_relaxed);
    params.compSlowAttack = compAttackParam->load (std::memory_order_relaxed) >= 0.5f;
    params.compRecovery   = static_cast<complab::diode33609::CompRecoveryStep> (compRecIdx);
    params.limitIn        = limitInParam->load (std::memory_order_relaxed) >= 0.5f;
    params.limThreshDb    = limThreshParam->load (std::memory_order_relaxed);
    params.limSlowAttack  = limAttackParam->load (std::memory_order_relaxed) >= 0.5f;
    params.limRecovery    = static_cast<complab::diode33609::LimRecoveryStep> (limRecIdx);
    params.scHpfHz        = scHpfParam->load (std::memory_order_relaxed);
    params.mix            = mixParam->load (std::memory_order_relaxed);
    params.stereoMode     = (stereoLinkParam->load (std::memory_order_relaxed) >= 0.5f)
                                ? complab::StereoMode::DualMono
                                : complab::StereoMode::Linked;
    params.bypass         = bypassParam->load (std::memory_order_relaxed) >= 0.5f;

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
bool CompLab33609AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLab33609AudioProcessor::createEditor()
{
    return new CompLab33609AudioProcessorEditor (*this);
}

//==============================================================================
void CompLab33609AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLab33609AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLab33609AudioProcessor();
}
