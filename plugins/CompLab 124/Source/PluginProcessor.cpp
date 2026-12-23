/*
  ==============================================================================

    Comp Lab 124
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
std::vector<complab::FactoryPreset> create124FactoryPresets()
{
    using P = CompLab124AudioProcessor::ParamIDs;
    return {
        // Factory
        { "Factory", "Init RS124 Studio", {
            { P::model, 0.0f }, { P::input, 5.0f }, { P::output, 0.0f },
            { P::hold, 0.0f }, { P::recovery, 2.0f }, { P::attack, 14.5f }, { P::superFuse, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bass & Guitars
        { "Bass & Guitars", "Beatles Bass Hold", {
            { P::model, 0.0f }, { P::input, 5.5f }, { P::output, 5.0f },
            { P::hold, 4.5f }, { P::recovery, 3.0f }, { P::attack, 28.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 45.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Motown Upright & Fretless", {
            { P::model, 1.0f }, { P::input, 5.0f }, { P::output, 4.5f },
            { P::hold, 3.0f }, { P::recovery, 4.0f }, { P::attack, 32.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 40.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Vintage 60s Clean Guitar", {
            { P::model, 1.0f }, { P::input, 5.2f }, { P::output, 4.5f },
            { P::hold, 2.5f }, { P::recovery, 2.0f }, { P::attack, 24.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 85.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bass & Guitars", "Acoustic Strum Creamy Hold", {
            { P::model, 0.0f }, { P::input, 4.8f }, { P::output, 4.0f },
            { P::hold, 3.0f }, { P::recovery, 3.0f }, { P::attack, 30.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Drums
        { "Drums", "Drum Room Sustain Hold", {
            { P::model, 0.0f }, { P::input, 7.0f }, { P::output, 6.5f },
            { P::hold, 6.5f }, { P::recovery, 4.0f }, { P::attack, 16.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Parallel Crush & Pump", {
            { P::model, 1.0f }, { P::input, 8.2f }, { P::output, 8.0f },
            { P::hold, 5.0f }, { P::recovery, 0.0f }, { P::attack, 10.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 80.0f }, { P::extSidechain, 0.0f }, { P::mix, 40.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Smash Drum Room", {
            { P::model, 0.0f }, { P::input, 6.5f }, { P::output, 4.5f },
            { P::hold, 0.0f }, { P::recovery, 2.0f }, { P::attack, 14.5f }, { P::superFuse, 1.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 75.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "SuperFuse Parallel Snare Smash", {
            { P::model, 0.0f }, { P::input, 7.2f }, { P::output, 5.5f },
            { P::hold, 0.0f }, { P::recovery, 1.0f }, { P::attack, 10.0f }, { P::superFuse, 1.0f },
            { P::scHpf, 95.0f }, { P::extSidechain, 0.0f }, { P::mix, 40.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Abbey Road Overheads Glue", {
            { P::model, 0.0f }, { P::input, 5.5f }, { P::output, 4.5f },
            { P::hold, 3.5f }, { P::recovery, 2.0f }, { P::attack, 26.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 150.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Drums", "Vintage Mono Drum Kit Squash", {
            { P::model, 1.0f }, { P::input, 7.5f }, { P::output, 7.0f },
            { P::hold, 6.0f }, { P::recovery, 1.0f }, { P::attack, 18.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::mix, 85.0f }, { P::stereoLink, 0.0f }
        }},
        // Vocals
        { "Vocals", "Vintage 436B Vocal Warmth", {
            { P::model, 1.0f }, { P::input, 5.0f }, { P::output, 4.5f },
            { P::hold, 2.0f }, { P::recovery, 2.0f }, { P::attack, 26.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 90.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Intimate Ballad Vocal Hold", {
            { P::model, 0.0f }, { P::input, 5.2f }, { P::output, 4.5f },
            { P::hold, 4.0f }, { P::recovery, 4.0f }, { P::attack, 28.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 100.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Vocals", "Backing Vocals Velvet Bed", {
            { P::model, 0.0f }, { P::input, 6.0f }, { P::output, 5.5f },
            { P::hold, 5.5f }, { P::recovery, 5.0f }, { P::attack, 20.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 120.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Bus & Mix
        { "Bus & Mix", "Piano & Acoustic Glue", {
            { P::model, 0.0f }, { P::input, 4.4f }, { P::output, 3.5f },
            { P::hold, 1.5f }, { P::recovery, 3.0f }, { P::attack, 32.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 65.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bus & Mix", "Clean 124 Leveling", {
            { P::model, 2.0f }, { P::input, 4.6f }, { P::output, 3.5f },
            { P::hold, 2.5f }, { P::recovery, 2.0f }, { P::attack, 28.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bus & Mix", "Mix Bus 60s British Glue", {
            { P::model, 0.0f }, { P::input, 4.2f }, { P::output, 3.0f },
            { P::hold, 1.5f }, { P::recovery, 2.0f }, { P::attack, 34.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 75.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Bus & Mix", "Strings & Brass Lush Hold", {
            { P::model, 0.0f }, { P::input, 4.6f }, { P::output, 3.5f },
            { P::hold, 3.5f }, { P::recovery, 5.0f }, { P::attack, 35.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 70.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        // Mastering & Special
        { "Mastering", "Gentle Mastering Tube Kiss", {
            { P::model, 0.0f }, { P::input, 3.6f }, { P::output, 2.5f },
            { P::hold, 0.5f }, { P::recovery, 3.0f }, { P::attack, 40.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Mastering", "Clean 124 Precision Master", {
            { P::model, 2.0f }, { P::input, 3.8f }, { P::output, 2.5f },
            { P::hold, 1.0f }, { P::recovery, 3.0f }, { P::attack, 36.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 55.0f }, { P::extSidechain, 0.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Extreme Hold Infinite Sustain", {
            { P::model, 1.0f }, { P::input, 8.8f }, { P::output, 8.0f },
            { P::hold, 9.0f }, { P::recovery, 5.0f }, { P::attack, 10.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 60.0f }, { P::extSidechain, 0.0f }, { P::mix, 70.0f }, { P::stereoLink, 0.0f }
        }},
        { "Special & FX", "Sidechain Vintage Duck (EXT)", {
            { P::model, 2.0f }, { P::input, 7.0f }, { P::output, 0.0f },
            { P::hold, 0.0f }, { P::recovery, 0.0f }, { P::attack, 8.0f }, { P::superFuse, 0.0f },
            { P::scHpf, 20.0f }, { P::extSidechain, 1.0f }, { P::mix, 100.0f }, { P::stereoLink, 0.0f }
        }}
    };
}
} // namespace

//==============================================================================
CompLab124AudioProcessor::CompLab124AudioProcessor()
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
       apvts (*this, nullptr, "CompLab124State", createParameterLayout()),
       presetManager (apvts, "CompLab 124", "CompLab124Preset", create124FactoryPresets(), "Factory/Init RS124 Studio")
#else
     : apvts (*this, nullptr, "CompLab124State", createParameterLayout()),
       presetManager (apvts, "CompLab 124", "CompLab124Preset", create124FactoryPresets(), "Factory/Init RS124 Studio")
#endif
{
    modelParam      = apvts.getRawParameterValue (ParamIDs::model);
    inputParam      = apvts.getRawParameterValue (ParamIDs::input);
    outputParam     = apvts.getRawParameterValue (ParamIDs::output);
    holdParam         = apvts.getRawParameterValue (ParamIDs::hold);
    recoveryParam     = apvts.getRawParameterValue (ParamIDs::recovery);
    attackParam       = apvts.getRawParameterValue (ParamIDs::attack);
    superFuseParam    = apvts.getRawParameterValue (ParamIDs::superFuse);
    scHpfParam        = apvts.getRawParameterValue (ParamIDs::scHpf);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    presetManager.initialize();
}

CompLab124AudioProcessor::~CompLab124AudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLab124AudioProcessor::createParameterLayout()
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
        "124 Model",
        complab::rs124::getRs124ModelNames(),
        static_cast<int> (complab::rs124::Rs124ModelId::RS124_Studio)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::input, 1 },
        "Input Control",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f),
        5.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (value, 2);
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 },
        "Output",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::hold, 1 },
        "Hold",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f),
        0.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (value, 1);
            })));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::recovery, 1 },
        "Recovery",
        juce::StringArray { "1", "2", "3", "4", "5", "6" },
        2)); // Default: Position 3

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 },
        "Attack",
        juce::NormalisableRange<float> (5.0f, 60.0f, 0.1f, 0.55f),
        14.5f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float value, int)
            {
                return juce::String (value, 1) + " ms";
            })));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::superFuse, 1 },
        "Smash",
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
const juce::String CompLab124AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLab124AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLab124AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLab124AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLab124AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLab124AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLab124AudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLab124AudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLab124AudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLab124AudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLab124AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLab124AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

void CompLab124AudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
}

void CompLab124AudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLab124AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLab124AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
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

    complab::rs124::Rs124Parameters params;

    const int modelIdx = juce::jlimit (0, static_cast<int> (complab::rs124::Rs124ModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int recIdx   = juce::jlimit (0, 5, static_cast<int> (std::lround (recoveryParam->load (std::memory_order_relaxed))));

    params.model       = static_cast<complab::rs124::Rs124ModelId> (modelIdx);
    params.inputDial   = inputParam->load (std::memory_order_relaxed);
    params.outputDb    = outputParam->load (std::memory_order_relaxed);
    params.holdDial    = holdParam->load (std::memory_order_relaxed);
    params.recoveryIdx = recIdx;
    params.attackMs    = attackParam->load (std::memory_order_relaxed);
    params.superFuse   = superFuseParam->load (std::memory_order_relaxed) >= 0.5f;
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
bool CompLab124AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLab124AudioProcessor::createEditor()
{
    return new CompLab124AudioProcessorEditor (*this);
}

//==============================================================================
void CompLab124AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLab124AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLab124AudioProcessor();
}
