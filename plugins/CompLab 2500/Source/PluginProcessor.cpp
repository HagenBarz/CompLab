/*
  ==============================================================================

    Comp Lab 2500
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> create2500FactoryPresets()
{
    using P = CompLab2500AudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init Classic", {
            { P::model, 0.0f }, { P::threshold, -12.0f }, { P::makeup, 0.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 4.0f }, { P::attack, 3.0f }, { P::release, 300.0f },
            { P::type, 0.0f }, { P::knee, 1.0f }, { P::thrust, 1.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        // Drums
        { "Drums", "Drum Bus Punch OLD+Loud", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::makeup, 3.5f }, { P::autoMakeup, 0.0f },
            { P::ratio, 4.0f }, { P::attack, 10.0f }, { P::release, 100.0f },
            { P::type, 0.0f }, { P::knee, 0.0f }, { P::thrust, 2.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::link, 80.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Drums", "Parallel Drum Smash", {
            { P::model, 0.0f }, { P::threshold, -26.0f }, { P::makeup, 8.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 20.0f }, { P::attack, 1.0f }, { P::release, 80.0f },
            { P::type, 1.0f }, { P::knee, 0.0f }, { P::thrust, 2.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 35.0f }, { P::outTrim, 0.0f }
        }},
        { "Drums", "Kick & Snare Thrust Slam", {
            { P::model, 0.0f }, { P::threshold, -18.0f }, { P::makeup, 4.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 6.0f }, { P::attack, 10.0f }, { P::release, 70.0f },
            { P::type, 0.0f }, { P::knee, 0.0f }, { P::thrust, 2.0f },
            { P::scHpf, 40.0f }, { P::extSidechain, 0.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Drums", "Room Mics Explosive Pump", {
            { P::model, 0.0f }, { P::threshold, -24.0f }, { P::makeup, 7.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 8.0f }, { P::attack, 0.3f }, { P::release, 120.0f },
            { P::type, 0.0f }, { P::knee, 1.0f }, { P::thrust, 1.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::link, 60.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -1.5f }
        }},
        // Mix Bus
        { "Mix Bus", "Mix Bus Glue NEW+Med", {
            { P::model, 0.0f }, { P::threshold, -14.0f }, { P::makeup, 2.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 2.5f }, { P::attack, 10.0f }, { P::release, 300.0f },
            { P::type, 1.0f }, { P::knee, 1.0f }, { P::thrust, 1.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Mix Bus", "Dual-Mono Wide 50% Link (LP)", {
            { P::model, 0.0f }, { P::threshold, -15.0f }, { P::makeup, 2.5f }, { P::autoMakeup, 0.0f },
            { P::ratio, 3.0f }, { P::attack, 10.0f }, { P::release, 250.0f },
            { P::type, 0.0f }, { P::knee, 2.0f }, { P::thrust, 1.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::link, 60.0f }, { P::linkShape, 2.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Mix Bus", "Heavy Rock Hard+Auto", {
            { P::model, 0.0f }, { P::threshold, -18.0f }, { P::makeup, 0.0f }, { P::autoMakeup, 1.0f },
            { P::ratio, 4.0f }, { P::attack, 3.0f }, { P::release, 150.0f },
            { P::type, 0.0f }, { P::knee, 0.0f }, { P::thrust, 2.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::link, 90.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -1.0f }
        }},
        { "Mix Bus", "Hip-Hop & Trap Sub Weight (LOUD)", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::makeup, 3.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 3.0f }, { P::attack, 10.0f }, { P::release, 120.0f },
            { P::type, 1.0f }, { P::knee, 1.0f }, { P::thrust, 2.0f },
            { P::scHpf, 30.0f }, { P::extSidechain, 0.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Mix Bus", "Vintage Feedback Glue OLD+Soft", {
            { P::model, 0.0f }, { P::threshold, -14.0f }, { P::makeup, 2.2f }, { P::autoMakeup, 0.0f },
            { P::ratio, 2.0f }, { P::attack, 30.0f }, { P::release, 400.0f },
            { P::type, 0.0f }, { P::knee, 2.0f }, { P::thrust, 1.0f },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::link, 75.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        // Mastering
        { "Mastering", "Mastering Soft Clean", {
            { P::model, 1.0f }, { P::threshold, -11.0f }, { P::makeup, 1.2f }, { P::autoMakeup, 0.0f },
            { P::ratio, 2.0f }, { P::attack, 30.0f }, { P::release, 600.0f },
            { P::type, 1.0f }, { P::knee, 2.0f }, { P::thrust, 1.0f },
            { P::scHpf, 50.0f }, { P::extSidechain, 0.0f }, { P::link, 85.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Mastering", "Mastering Punch 2520 Iron", {
            { P::model, 0.0f }, { P::threshold, -12.0f }, { P::makeup, 1.5f }, { P::autoMakeup, 0.0f },
            { P::ratio, 1.8f }, { P::attack, 30.0f }, { P::release, 450.0f },
            { P::type, 0.0f }, { P::knee, 2.0f }, { P::thrust, 1.0f },
            { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::link, 70.0f }, { P::linkShape, 2.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Bass Tightener", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::makeup, 3.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 4.0f }, { P::attack, 3.0f }, { P::release, 180.0f },
            { P::type, 1.0f }, { P::knee, 1.0f }, { P::thrust, 0.0f },
            { P::scHpf, 40.0f }, { P::extSidechain, 0.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Bass & Guitars", "Electric Guitar Bus Bite", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::makeup, 2.5f }, { P::autoMakeup, 0.0f },
            { P::ratio, 3.5f }, { P::attack, 10.0f }, { P::release, 200.0f },
            { P::type, 0.0f }, { P::knee, 1.0f }, { P::thrust, 1.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::link, 50.0f }, { P::linkShape, 2.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Bass & Guitars", "Acoustic Guitar Wide Stereo", {
            { P::model, 1.0f }, { P::threshold, -18.0f }, { P::makeup, 2.5f }, { P::autoMakeup, 0.0f },
            { P::ratio, 2.5f }, { P::attack, 15.0f }, { P::release, 250.0f },
            { P::type, 1.0f }, { P::knee, 2.0f }, { P::thrust, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::link, 25.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        // Vocals & Keys
        { "Vocals & Keys", "Vocal Bus Forward Punch", {
            { P::model, 0.0f }, { P::threshold, -18.0f }, { P::makeup, 3.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 3.0f }, { P::attack, 3.0f }, { P::release, 220.0f },
            { P::type, 0.0f }, { P::knee, 2.0f }, { P::thrust, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        { "Vocals & Keys", "Brass & Horns Section Glue", {
            { P::model, 0.0f }, { P::threshold, -16.0f }, { P::makeup, 3.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 4.0f }, { P::attack, 8.0f }, { P::release, 200.0f },
            { P::type, 0.0f }, { P::knee, 1.0f }, { P::thrust, 1.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::link, 65.0f }, { P::linkShape, 3.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }},
        // Special & FX
        { "Special & FX", "2520 Transformer Color (Drive+Trim)", {
            { P::model, 0.0f }, { P::threshold, 0.0f }, { P::makeup, 12.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 1.5f }, { P::attack, 30.0f }, { P::release, 300.0f },
            { P::type, 0.0f }, { P::knee, 2.0f }, { P::thrust, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, -12.0f }
        }},
        { "Special & FX", "Sidechain Kick Ducking (EXT)", {
            { P::model, 1.0f }, { P::threshold, -26.0f }, { P::makeup, 0.0f }, { P::autoMakeup, 0.0f },
            { P::ratio, 8.0f }, { P::attack, 0.3f }, { P::release, 140.0f },
            { P::type, 1.0f }, { P::knee, 0.0f }, { P::thrust, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::link, 100.0f }, { P::linkShape, 0.0f }, { P::mix, 100.0f }, { P::outTrim, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLab2500AudioProcessor::CompLab2500AudioProcessor()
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
       apvts (*this, nullptr, "CompLab2500State", createParameterLayout()),
       presetManager (apvts, "CompLab 2500", "CompLab2500Preset", create2500FactoryPresets(), "Factory/Init Classic")
#else
     : apvts (*this, nullptr, "CompLab2500State", createParameterLayout()),
       presetManager (apvts, "CompLab 2500", "CompLab2500Preset", create2500FactoryPresets(), "Factory/Init Classic")
#endif
{
    modelParam      = apvts.getRawParameterValue (ParamIDs::model);
    thresholdParam  = apvts.getRawParameterValue (ParamIDs::threshold);
    makeupParam     = apvts.getRawParameterValue (ParamIDs::makeup);
    autoMakeupParam = apvts.getRawParameterValue (ParamIDs::autoMakeup);
    ratioParam      = apvts.getRawParameterValue (ParamIDs::ratio);
    attackParam     = apvts.getRawParameterValue (ParamIDs::attack);
    releaseParam    = apvts.getRawParameterValue (ParamIDs::release);
    typeParam       = apvts.getRawParameterValue (ParamIDs::type);
    kneeParam       = apvts.getRawParameterValue (ParamIDs::knee);
    thrustParam     = apvts.getRawParameterValue (ParamIDs::thrust);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    linkParam         = apvts.getRawParameterValue (ParamIDs::link);
    linkShapeParam    = apvts.getRawParameterValue (ParamIDs::linkShape);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    outTrimParam      = apvts.getRawParameterValue (ParamIDs::outTrim);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLab2500AudioProcessor::~CompLab2500AudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLab2500AudioProcessor::createParameterLayout()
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
        "Output Stage",
        complab::api2500::getApi2500ModelNames(),
        static_cast<int> (complab::api2500::Api2500ModelId::Classic)));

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
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::autoMakeup, 1 },
        "Makeup Mode",
        juce::StringArray { "Manual", "Auto" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::ratio, 1 },
        "Ratio",
        juce::NormalisableRange<float> (1.5f, 20.0f, 0.05f, 0.42f),
        4.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (complab::api2500::isApi2500InfinityRatio (value))
                    return juce::String ("Inf : 1");
                return juce::String (value, 1) + " : 1";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 },
        "Attack",
        juce::NormalisableRange<float> (0.03f, 30.0f, 0.01f, 0.30f),
        3.0f,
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
        juce::NormalisableRange<float> (50.0f, 3000.0f, 1.0f, 0.38f),
        300.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                if (value >= 1000.0f)
                    return juce::String (value * 0.001f, 2) + " s";
                return juce::String (juce::roundToInt (value)) + " ms";
            })));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::type, 1 },
        "Tone Type",
        juce::StringArray { "Old", "New" },
        0)); // Default: Old (Feedback)

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::knee, 1 },
        "Tone Knee",
        juce::StringArray { "Hard", "Med", "Soft" },
        1)); // Default: Med

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::thrust, 1 },
        "Tone Thrust",
        juce::StringArray { "Norm", "Med", "Loud" },
        1)); // Default: Med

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
        juce::ParameterID { ParamIDs::link, 1 },
        "L/R Link",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),
        100.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                const int pct = juce::roundToInt (value);
                if (pct <= 0)
                    return juce::String ("IND");
                return juce::String (pct) + " %";
            })));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::linkShape, 1 },
        "Link Shape",
        complab::api2500::getApi2500LinkShapeNames(),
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
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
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
const juce::String CompLab2500AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLab2500AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLab2500AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLab2500AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLab2500AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLab2500AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLab2500AudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLab2500AudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLab2500AudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLab2500AudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLab2500AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLab2500AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLab2500AudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLab2500AudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLab2500AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLab2500AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::api2500::Api2500Parameters params;

    const int modelIdx  = juce::jlimit (0, static_cast<int> (complab::api2500::Api2500ModelId::NumModels) - 1,
                                        static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int typeIdx   = juce::jlimit (0, 1, static_cast<int> (std::lround (typeParam->load (std::memory_order_relaxed))));
    const int kneeIdx   = juce::jlimit (0, 2, static_cast<int> (std::lround (kneeParam->load (std::memory_order_relaxed))));
    const int thrustIdx    = juce::jlimit (0, 2, static_cast<int> (std::lround (thrustParam->load (std::memory_order_relaxed))));
    const int linkShapeIdx = juce::jlimit (0, 3, static_cast<int> (std::lround (linkShapeParam->load (std::memory_order_relaxed))));

    params.model       = static_cast<complab::api2500::Api2500ModelId> (modelIdx);
    params.thresholdDb = thresholdParam->load (std::memory_order_relaxed);
    params.makeupDb    = makeupParam->load (std::memory_order_relaxed);
    params.autoMakeup  = autoMakeupParam->load (std::memory_order_relaxed) >= 0.5f;
    params.ratio       = ratioParam->load (std::memory_order_relaxed);
    params.attackMs    = attackParam->load (std::memory_order_relaxed);
    params.releaseMs   = releaseParam->load (std::memory_order_relaxed);
    params.type        = static_cast<complab::api2500::Api2500Type> (typeIdx);
    params.knee        = static_cast<complab::api2500::Api2500Knee> (kneeIdx);
    params.thrust      = static_cast<complab::api2500::Api2500Thrust> (thrustIdx);
    params.scHpfHz     = scHpfParam->load (std::memory_order_relaxed);
    params.linkPercent = linkParam->load (std::memory_order_relaxed);
    params.linkShape   = static_cast<complab::api2500::Api2500LinkShape> (linkShapeIdx);
    params.mix         = mixParam->load (std::memory_order_relaxed);
    params.outTrimDb   = outTrimParam->load (std::memory_order_relaxed);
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
bool CompLab2500AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLab2500AudioProcessor::createEditor()
{
    return new CompLab2500AudioProcessorEditor (*this);
}

//==============================================================================
void CompLab2500AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLab2500AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLab2500AudioProcessor();
}
