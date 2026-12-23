/*
  ==============================================================================

    Comp Lab Spectral
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct NodeSpec
{
    float freq = 1000.0f;
    float gain = 0.0f;
    float q    = 1.2f;
};

complab::FactoryPreset makeSpectralPreset (const char* category,
                                           const char* name,
                                           float mode,
                                           float depth,
                                           float threshold,
                                           float sharpness,
                                           float attack,
                                           float release,
                                           float tilt,
                                           float lowFocus,
                                           float highFocus,
                                           float stereo,
                                           float extSc,
                                           float mix,
                                           float output,
                                           const std::array<NodeSpec, complab::spectral::kNumNodes>& nodes)
{
    using P = CompLabSpectralAudioProcessor::ParamIDs;
    std::vector<std::pair<juce::String, float>> values {
        { P::model, mode }, { P::depth, depth }, { P::threshold, threshold },
        { P::sharpness, sharpness }, { P::attack, attack }, { P::release, release },
        { P::tilt, tilt }, { P::lowFocus, lowFocus }, { P::highFocus, highFocus },
        { P::stereoLink, stereo }, { P::extSidechain, extSc },
        { P::mix, mix }, { P::output, output }
    };

    for (int n = 0; n < complab::spectral::kNumNodes; ++n)
    {
        const auto& ns = nodes[static_cast<size_t> (n)];
        values.emplace_back (P::nodeId (n, "freq"), ns.freq);
        values.emplace_back (P::nodeId (n, "gain"), ns.gain);
        values.emplace_back (P::nodeId (n, "q"),    ns.q);
    }

    return { category, name, std::move (values) };
}

std::vector<complab::FactoryPreset> createSpectralFactoryPresets()
{
    static constexpr std::array<NodeSpec, 4> kFlatNodes {{
        { 120.0f, 0.0f, 1.2f }, { 550.0f, 0.0f, 1.2f }, { 2800.0f, 0.0f, 1.2f }, { 8000.0f, 0.0f, 1.2f }
    }};

    return {
        // Factory
        makeSpectralPreset ("Factory", "Init Resonance Smooth", 0.0f, 45.0f, -18.0f, 55.0f, 12.0f, 120.0f, 0.0f, 20.0f, 20000.0f, 0.0f, 0.0f, 100.0f, 0.0f, kFlatNodes),
        makeSpectralPreset ("Factory", "Init Spectral Comp",    1.0f, 40.0f, -20.0f, 35.0f, 18.0f, 160.0f, 0.0f, 20.0f, 20000.0f, 0.0f, 0.0f, 100.0f, 0.0f, kFlatNodes),
        makeSpectralPreset ("Factory", "Init Sidechain Carve",  2.0f, 55.0f, -24.0f, 50.0f, 10.0f, 110.0f, 0.0f, 20.0f, 20000.0f, 0.0f, 1.0f, 100.0f, 0.0f, kFlatNodes),
        makeSpectralPreset ("Factory", "Init Spectral Balance", 3.0f, 45.0f, -20.0f, 45.0f, 15.0f, 140.0f, 0.0f, 20.0f, 20000.0f, 0.0f, 0.0f, 100.0f, 0.0f, kFlatNodes),

        // Vocals
        makeSpectralPreset ("Vocals", "Vocal Harshness & Sibilance", 0.0f, 55.0f, -22.0f, 65.0f, 6.0f, 95.0f, 1.0f, 180.0f, 16000.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 220.0f, -2.0f, 1.2f }, { 850.0f, 0.0f, 1.2f }, { 3200.0f, 4.5f, 1.5f }, { 7200.0f, 5.5f, 1.8f }
        }}),
        makeSpectralPreset ("Vocals", "Vocal De-Esser Surgical", 0.0f, 70.0f, -24.0f, 82.0f, 2.0f, 55.0f, 1.5f, 2000.0f, 14000.0f, 0.0f, 0.0f, 100.0f, 0.0f, {{
            { 2500.0f, -3.0f, 1.2f }, { 4800.0f, 3.0f, 1.6f }, { 6800.0f, 7.0f, 2.2f }, { 9800.0f, 3.5f, 1.8f }
        }}),
        makeSpectralPreset ("Vocals", "Vocal Proximity Boom Control", 0.0f, 50.0f, -20.0f, 45.0f, 14.0f, 130.0f, -1.5f, 60.0f, 1200.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 160.0f, 6.0f, 1.4f }, { 320.0f, 3.5f, 1.5f }, { 900.0f, -2.0f, 1.0f }, { 4000.0f, 0.0f, 1.2f }
        }}),
        makeSpectralPreset ("Vocals", "Podcast & Broadcast Clarity", 1.0f, 45.0f, -22.0f, 35.0f, 10.0f, 110.0f, 0.5f, 80.0f, 16000.0f, 0.0f, 0.0f, 100.0f, 1.5f, {{
            { 180.0f, 3.5f, 1.3f }, { 650.0f, 1.0f, 1.2f }, { 3000.0f, 2.5f, 1.4f }, { 6800.0f, 4.5f, 1.8f }
        }}),
        makeSpectralPreset ("Vocals", "Vocal Spectral OTT Presence", 3.0f, 42.0f, -20.0f, 45.0f, 12.0f, 120.0f, 0.8f, 100.0f, 16000.0f, 0.0f, 0.0f, 70.0f, 0.0f, {{
            { 180.0f, -1.5f, 1.2f }, { 600.0f, 0.0f, 1.2f }, { 3200.0f, 2.5f, 1.3f }, { 9500.0f, 3.0f, 1.2f }
        }}),

        // Guitars & Instruments
        makeSpectralPreset ("Instruments", "Electric Guitar Fizz Tamer", 0.0f, 60.0f, -22.0f, 70.0f, 5.0f, 85.0f, 1.5f, 800.0f, 12000.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 350.0f, -3.0f, 1.0f }, { 1800.0f, 1.5f, 1.2f }, { 3800.0f, 6.0f, 1.8f }, { 6500.0f, 5.0f, 1.6f }
        }}),
        makeSpectralPreset ("Instruments", "Acoustic Guitar Body & Pick", 0.0f, 52.0f, -21.0f, 58.0f, 8.0f, 110.0f, 0.5f, 80.0f, 16000.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 170.0f, 5.0f, 1.5f }, { 520.0f, 1.5f, 1.2f }, { 2600.0f, 3.5f, 1.5f }, { 7500.0f, 3.0f, 1.4f }
        }}),
        makeSpectralPreset ("Instruments", "Piano Room Resonance Smooth", 0.0f, 48.0f, -20.0f, 62.0f, 12.0f, 150.0f, 0.0f, 60.0f, 14000.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 180.0f, 4.0f, 1.6f }, { 480.0f, 3.0f, 1.5f }, { 2400.0f, 3.0f, 1.4f }, { 6500.0f, 1.5f, 1.2f }
        }}),
        makeSpectralPreset ("Instruments", "Strings & Brass Bite Control", 0.0f, 50.0f, -21.0f, 55.0f, 10.0f, 140.0f, 1.0f, 400.0f, 15000.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 200.0f, -2.0f, 1.0f }, { 900.0f, 1.0f, 1.2f }, { 2900.0f, 5.5f, 1.5f }, { 6200.0f, 3.5f, 1.4f }
        }}),
        makeSpectralPreset ("Instruments", "Synth Lead Digital Edge Smooth", 0.0f, 55.0f, -22.0f, 68.0f, 5.0f, 90.0f, 1.2f, 500.0f, 18000.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 250.0f, -3.0f, 1.0f }, { 1400.0f, 1.5f, 1.2f }, { 3400.0f, 5.0f, 1.6f }, { 8200.0f, 4.5f, 1.5f }
        }}),

        // Drums
        makeSpectralPreset ("Drums", "Cymbal & Overhead Harshness", 0.0f, 62.0f, -22.0f, 70.0f, 3.0f, 75.0f, 1.8f, 1500.0f, 18000.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 400.0f, -4.0f, 1.0f }, { 2200.0f, 2.0f, 1.3f }, { 4600.0f, 5.5f, 1.7f }, { 9000.0f, 6.0f, 1.6f }
        }}),
        makeSpectralPreset ("Drums", "Snare Ring Suppressor", 0.0f, 65.0f, -24.0f, 84.0f, 3.5f, 90.0f, 0.0f, 220.0f, 4000.0f, 0.0f, 0.0f, 100.0f, 0.5f, {{
            { 340.0f, 5.5f, 2.5f }, { 620.0f, 6.0f, 2.8f }, { 1200.0f, 3.5f, 2.0f }, { 3200.0f, 1.5f, 1.5f }
        }}),
        makeSpectralPreset ("Drums", "Drum Bus Tame & Polish", 1.0f, 38.0f, -20.0f, 35.0f, 16.0f, 120.0f, 0.5f, 45.0f, 18000.0f, 0.0f, 0.0f, 80.0f, 1.0f, {{
            { 90.0f, -2.5f, 1.2f }, { 380.0f, 3.0f, 1.3f }, { 3500.0f, 2.5f, 1.4f }, { 8500.0f, 3.0f, 1.3f }
        }}),
        makeSpectralPreset ("Drums", "Drum Bus Spectral Density", 3.0f, 45.0f, -19.0f, 42.0f, 18.0f, 110.0f, 0.5f, 35.0f, 18000.0f, 0.0f, 0.0f, 65.0f, 0.0f, {{
            { 80.0f, 2.0f, 1.2f }, { 360.0f, -2.0f, 1.3f }, { 3200.0f, 1.5f, 1.3f }, { 9000.0f, 2.0f, 1.2f }
        }}),

        // Mix Bus
        makeSpectralPreset ("Mix Bus", "Mix Bus Spectral Glue", 1.0f, 32.0f, -20.0f, 28.0f, 20.0f, 180.0f, 0.0f, 30.0f, 18000.0f, 0.0f, 0.0f, 100.0f, 1.0f, {{
            { 100.0f, -1.5f, 1.0f }, { 350.0f, 2.0f, 1.1f }, { 3000.0f, 2.0f, 1.2f }, { 9000.0f, 1.0f, 1.1f }
        }}),
        makeSpectralPreset ("Mix Bus", "Mix Bus Spectral Balance", 3.0f, 38.0f, -20.0f, 38.0f, 20.0f, 160.0f, 0.0f, 30.0f, 19000.0f, 0.0f, 0.0f, 80.0f, 0.0f, kFlatNodes),
        makeSpectralPreset ("Mix Bus", "Mix Bus Mud & Boxiness Clean", 0.0f, 46.0f, -20.0f, 50.0f, 14.0f, 140.0f, -1.0f, 80.0f, 1200.0f, 0.0f, 0.0f, 100.0f, 0.4f, {{
            { 160.0f, 3.5f, 1.3f }, { 340.0f, 5.5f, 1.4f }, { 680.0f, 2.5f, 1.4f }, { 4000.0f, -2.0f, 1.0f }
        }}),
        makeSpectralPreset ("Mix Bus", "Mix Bus M-S Wide Polish", 0.0f, 38.0f, -20.0f, 52.0f, 12.0f, 140.0f, 0.8f, 120.0f, 18000.0f, 2.0f, 0.0f, 100.0f, 0.4f, {{
            { 150.0f, 1.5f, 1.2f }, { 500.0f, 1.5f, 1.2f }, { 3200.0f, 4.0f, 1.4f }, { 8500.0f, 3.0f, 1.4f }
        }}),

        // Mastering
        makeSpectralPreset ("Mastering", "Mastering Transparent Balance", 1.0f, 24.0f, -18.0f, 22.0f, 25.0f, 220.0f, 0.0f, 25.0f, 20000.0f, 0.0f, 0.0f, 100.0f, 0.6f, kFlatNodes),
        makeSpectralPreset ("Mastering", "Mastering Spectral OTT Polish", 3.0f, 35.0f, -20.0f, 40.0f, 18.0f, 180.0f, 0.0f, 30.0f, 19000.0f, 0.0f, 0.0f, 75.0f,  0.0f, kFlatNodes),
        makeSpectralPreset ("Mastering", "Mastering Warm Silk Tilt", 0.0f, 30.0f, -19.0f, 45.0f, 16.0f, 170.0f, 1.2f, 250.0f, 18000.0f, 2.0f, 0.0f, 100.0f, 0.3f, {{
            { 120.0f, -3.0f, 1.0f }, { 550.0f, 0.0f, 1.2f }, { 3400.0f, 3.5f, 1.4f }, { 9200.0f, 2.5f, 1.4f }
        }}),

        // Sidechain Unmask
        makeSpectralPreset ("Sidechain Unmask", "Vocal Carves Backing Bus (EXT)", 2.0f, 52.0f, -26.0f, 55.0f, 8.0f, 110.0f, 0.5f, 180.0f, 10000.0f, 2.0f, 1.0f, 100.0f, 0.0f, {{
            { 160.0f, -4.0f, 1.2f }, { 600.0f, 1.0f, 1.2f }, { 2400.0f, 5.0f, 1.3f }, { 6500.0f, 2.0f, 1.3f }
        }}),
        makeSpectralPreset ("Sidechain Unmask", "Kick Carves Bass Sub (EXT)", 2.0f, 68.0f, -26.0f, 42.0f, 3.0f, 95.0f, -2.0f, 20.0f, 450.0f, 0.0f, 1.0f, 100.0f, 0.0f, {{
            { 65.0f, 6.0f, 1.2f }, { 140.0f, 3.0f, 1.2f }, { 1200.0f, -4.0f, 1.0f }, { 6000.0f, -4.0f, 1.0f }
        }}),
        makeSpectralPreset ("Sidechain Unmask", "Spectral Match To Reference (EXT)", 3.0f, 55.0f, -18.0f, 45.0f, 20.0f, 160.0f, 0.0f, 30.0f, 18000.0f, 0.0f, 1.0f, 100.0f, 0.0f, kFlatNodes)
    };
}
} // namespace

//==============================================================================
CompLabSpectralAudioProcessor::CompLabSpectralAudioProcessor()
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
       apvts (*this, nullptr, "CompLabSpectralState", createParameterLayout()),
       presetManager (apvts, "CompLab Spectral", "CompLabSpectralPreset", createSpectralFactoryPresets(), "Factory/Init Resonance Smooth")
#else
     : apvts (*this, nullptr, "CompLabSpectralState", createParameterLayout()),
       presetManager (apvts, "CompLab Spectral", "CompLabSpectralPreset", createSpectralFactoryPresets(), "Factory/Init Resonance Smooth")
#endif
{
    modelParam        = apvts.getRawParameterValue (ParamIDs::model);
    fftResParam       = apvts.getRawParameterValue (ParamIDs::fftResolution);
    depthParam        = apvts.getRawParameterValue (ParamIDs::depth);
    thresholdParam    = apvts.getRawParameterValue (ParamIDs::threshold);
    sharpnessParam    = apvts.getRawParameterValue (ParamIDs::sharpness);
    attackParam       = apvts.getRawParameterValue (ParamIDs::attack);
    releaseParam      = apvts.getRawParameterValue (ParamIDs::release);
    tiltParam         = apvts.getRawParameterValue (ParamIDs::tilt);
    lowFocusParam     = apvts.getRawParameterValue (ParamIDs::lowFocus);
    highFocusParam    = apvts.getRawParameterValue (ParamIDs::highFocus);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    extSidechainParam = apvts.getRawParameterValue (ParamIDs::extSidechain);
    deltaParam        = apvts.getRawParameterValue (ParamIDs::delta);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    outputParam       = apvts.getRawParameterValue (ParamIDs::output);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    for (int n = 0; n < complab::spectral::kNumNodes; ++n)
    {
        auto& np = nodeParams[static_cast<size_t> (n)];
        np.freq  = apvts.getRawParameterValue (ParamIDs::nodeId (n, "freq"));
        np.gain  = apvts.getRawParameterValue (ParamIDs::nodeId (n, "gain"));
        np.q     = apvts.getRawParameterValue (ParamIDs::nodeId (n, "q"));
    }

    presetManager.initialize();
}

CompLabSpectralAudioProcessor::~CompLabSpectralAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabSpectralAudioProcessor::createParameterLayout()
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
            return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
        });

    auto pctFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int) { return juce::String (value, 1) + " %"; });

    auto freqFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (value >= 1000.0f)
                return juce::String (value * 0.001f, 2) + " kHz";
            return juce::String (juce::roundToInt (value)) + " Hz";
        });

    auto msFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (value < 10.0f)
                return juce::String (value, 1) + " ms";
            return juce::String (juce::roundToInt (value)) + " ms";
        });

    auto tiltFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (std::abs (value) < 0.05f)
                return juce::String ("0.0 dB/oct");
            return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB/oct";
        });

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::model, 1 },
        "Spectral Mode",
        complab::spectral::getSpectralModeNames(),
        static_cast<int> (complab::spectral::SpectralModeId::Resonance_Smooth)));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::fftResolution, 1 },
        "FFT Resolution",
        juce::StringArray { "1K (Fast)", "2K (Balanced)", "4K (Surgical)" },
        1)); // Default: 2048

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::depth, 1 },
        "Depth",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        45.0f,
        pctFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::threshold, 1 },
        "Threshold",
        juce::NormalisableRange<float> (-48.0f, 18.0f, 0.1f),
        -18.0f,
        threshDb));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::sharpness, 1 },
        "Sharpness",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        55.0f,
        pctFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 },
        "Attack",
        juce::NormalisableRange<float> (1.0f, 100.0f, 0.1f, 0.40f),
        12.0f,
        msFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::release, 1 },
        "Release",
        juce::NormalisableRange<float> (20.0f, 1000.0f, 1.0f, 0.40f),
        120.0f,
        msFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::tilt, 1 },
        "Tilt",
        juce::NormalisableRange<float> (-6.0f, 6.0f, 0.1f),
        0.0f,
        tiltFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::lowFocus, 1 },
        "Low Focus",
        juce::NormalisableRange<float> (20.0f, 8000.0f, 1.0f, 0.30f),
        20.0f,
        freqFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::highFocus, 1 },
        "High Focus",
        juce::NormalisableRange<float> (200.0f, 20000.0f, 1.0f, 0.30f),
        20000.0f,
        freqFmt));

    // 4 interactive sensitivity/weighting nodes
    static constexpr float kDefNodeFreq[complab::spectral::kNumNodes] = { 120.0f, 550.0f, 2800.0f, 8000.0f };
    for (int n = 0; n < complab::spectral::kNumNodes; ++n)
    {
        const juce::String pfx = "Node " + juce::String (n + 1);

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::nodeId (n, "freq"), 1 },
            pfx + " Freq",
            juce::NormalisableRange<float> (30.0f, 16000.0f, 1.0f, 0.30f),
            kDefNodeFreq[n],
            freqFmt));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::nodeId (n, "gain"), 1 },
            pfx + " Sensitivity",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f),
            0.0f,
            signedDb));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::nodeId (n, "q"), 1 },
            pfx + " Q",
            juce::NormalisableRange<float> (0.5f, 6.0f, 0.05f, 0.50f),
            1.2f));
    }

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::stereoLink, 1 },
        "Stereo",
        juce::StringArray { "Linked", "Dual Mono", "Mid/Side" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::extSidechain, 1 },
        "External Sidechain",
        false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::delta, 1 },
        "Delta Listen",
        false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::mix, 1 },
        "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        100.0f,
        pctFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 },
        "Output",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f,
        signedDb));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::bypass, 1 },
        "Bypass",
        false));

    return { params.begin(), params.end() };
}

//==============================================================================
const juce::String CompLabSpectralAudioProcessor::getName() const { return JucePlugin_Name; }

bool CompLabSpectralAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabSpectralAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabSpectralAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabSpectralAudioProcessor::getTailLengthSeconds() const
{
    return (baseSampleRate > 0.0)
         ? (static_cast<double> (engine.getLatencySamples()) / baseSampleRate)
         : 0.0;
}

juce::AudioProcessorParameter* CompLabSpectralAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLabSpectralAudioProcessor::getNumPrograms()                        { return presetManager.getNumPrograms(); }
int CompLabSpectralAudioProcessor::getCurrentProgram()                     { return presetManager.getCurrentProgram(); }
void CompLabSpectralAudioProcessor::setCurrentProgram (int index)          { presetManager.setCurrentProgram (index); }
const juce::String CompLabSpectralAudioProcessor::getProgramName (int idx) { return presetManager.getProgramName (idx); }
void CompLabSpectralAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void CompLabSpectralAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    baseSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
    currentResIdx  = juce::jlimit (0, 2, static_cast<int> (std::lround (fftResParam->load (std::memory_order_relaxed))));
    const auto res = static_cast<complab::spectral::FftResolution> (currentResIdx);

    engine.prepare (baseSampleRate, res);
    setLatencySamples (engine.getLatencySamples());
    seekDetector.reset();
    meterData.reset();
    embedMeterData.reset();
}

void CompLabSpectralAudioProcessor::releaseResources()
{
    engine.reset();
    seekDetector.reset();
    meterData.reset();
    embedMeterData.reset();
}

void CompLabSpectralAudioProcessor::reset()
{
    engine.flushForSeek();
    seekDetector.reset();
    meterData.reset();
    embedMeterData.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabSpectralAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLabSpectralAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto mainBuf = getBusBuffer (buffer, true, 0);
    auto outBuf  = getBusBuffer (buffer, false, 0);

    for (int i = mainBuf.getNumChannels(); i < outBuf.getNumChannels(); ++i)
        outBuf.clear (i, 0, outBuf.getNumSamples());

    const int resIdx = juce::jlimit (0, 2, static_cast<int> (std::lround (fftResParam->load (std::memory_order_relaxed))));
    if (resIdx != currentResIdx)
    {
        currentResIdx = resIdx;
        engine.prepare (baseSampleRate, static_cast<complab::spectral::FftResolution> (currentResIdx));
        setLatencySamples (engine.getLatencySamples());
    }

    complab::spectral::SpectralParameters params;

    const int modeIdx   = juce::jlimit (0, static_cast<int> (complab::spectral::SpectralModeId::NumModels) - 1,
                                        static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int stereoIdx = juce::jlimit (0, 2, static_cast<int> (std::lround (stereoLinkParam->load (std::memory_order_relaxed))));

    params.mode         = static_cast<complab::spectral::SpectralModeId> (modeIdx);
    params.resolution   = static_cast<complab::spectral::FftResolution> (currentResIdx);
    params.depthPct     = depthParam->load (std::memory_order_relaxed);
    params.thresholdDb  = thresholdParam->load (std::memory_order_relaxed);
    params.sharpness    = sharpnessParam->load (std::memory_order_relaxed);
    params.attackMs     = attackParam->load (std::memory_order_relaxed);
    params.releaseMs    = releaseParam->load (std::memory_order_relaxed);
    params.tiltDbOct    = tiltParam->load (std::memory_order_relaxed);
    params.lowFocusHz   = lowFocusParam->load (std::memory_order_relaxed);
    params.highFocusHz  = highFocusParam->load (std::memory_order_relaxed);
    params.stereoMode   = static_cast<complab::spectral::SpectralStereoMode> (stereoIdx);
    params.extSidechain = extSidechainParam->load (std::memory_order_relaxed) >= 0.5f;
    params.deltaListen  = deltaParam->load (std::memory_order_relaxed) >= 0.5f;
    params.mix          = mixParam->load (std::memory_order_relaxed);
    params.outputDb     = outputParam->load (std::memory_order_relaxed);
    params.bypass       = bypassParam->load (std::memory_order_relaxed) >= 0.5f;

    for (int n = 0; n < complab::spectral::kNumNodes; ++n)
    {
        const auto ni = static_cast<size_t> (n);
        params.nodes[ni].freqHz = nodeParams[ni].freq->load (std::memory_order_relaxed);
        params.nodes[ni].gainDb = nodeParams[ni].gain->load (std::memory_order_relaxed);
        params.nodes[ni].q      = nodeParams[ni].q->load    (std::memory_order_relaxed);
    }

    const juce::AudioBuffer<float>* extScPtr = nullptr;
    juce::AudioBuffer<float> scBusBuf;
    const bool wantsExt = params.extSidechain || (params.mode == complab::spectral::SpectralModeId::Sidechain_Carve);
    if (wantsExt && getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        scBusBuf = getBusBuffer (buffer, true, 1);
        if (scBusBuf.getNumChannels() > 0)
            extScPtr = &scBusBuf;
    }

    const int numCh  = mainBuf.getNumChannels();
    const int numSmp = mainBuf.getNumSamples();

    if (seekDetector.checkForSeek (getPlayHead(), baseSampleRate, numSmp))
        engine.flushForSeek();

    float inDbL = complab::kMinusInfinityDb;
    float inDbR = complab::kMinusInfinityDb;
    if (numCh > 0 && numSmp > 0)
    {
        const float rmsL = mainBuf.getRMSLevel (0, 0, numSmp);
        const float rmsR = (numCh > 1) ? mainBuf.getRMSLevel (1, 0, numSmp) : rmsL;
        inDbL = complab::fastPowerToDb (rmsL * rmsL);
        inDbR = complab::fastPowerToDb (rmsR * rmsR);
    }

    engine.process (mainBuf, extScPtr, params, meterData);

    embedMeterData.setInputDb  (inDbL, inDbR);
    embedMeterData.setOutputDb (meterData.getOutputDbL(), meterData.getOutputDbR());
    embedMeterData.setGainReductionDb (meterData.getMaxGrDb());
    embedMeterData.updateOutputPeak (mainBuf.getMagnitude (0, numSmp));
}

//==============================================================================
bool CompLabSpectralAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* CompLabSpectralAudioProcessor::createEditor()
{
    return new CompLabSpectralAudioProcessorEditor (*this);
}

//==============================================================================
void CompLabSpectralAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabSpectralAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLabSpectralAudioProcessor();
}
