/*
  ==============================================================================

    Comp Lab MB 4
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct BandSpec
{
    float thresh, ratio, attack, release, range, gain;
    float bypass = 0.0f;
    float extSc  = 0.0f;
};

complab::FactoryPreset makeMb4Preset (const char* category,
                                      const char* name,
                                      float model,
                                      float slope,
                                      float x1,
                                      float x2,
                                      float x3,
                                      float mix,
                                      float output,
                                      const std::array<BandSpec, complab::mb4::kNumBands>& bands)
{
    using P = CompLabMB4AudioProcessor::ParamIDs;
    std::vector<std::pair<juce::String, float>> values {
        { P::model, model }, { P::slope, slope },
        { P::xover1, x1 }, { P::xover2, x2 }, { P::xover3, x3 },
        { P::mix, mix }, { P::output, output }, { P::stereoLink, 0.0f }
    };

    for (int b = 0; b < complab::mb4::kNumBands; ++b)
    {
        const auto& bs = bands[static_cast<size_t> (b)];
        values.emplace_back (P::bandId (b, "thresh"),  bs.thresh);
        values.emplace_back (P::bandId (b, "ratio"),   bs.ratio);
        values.emplace_back (P::bandId (b, "attack"),  bs.attack);
        values.emplace_back (P::bandId (b, "release"), bs.release);
        values.emplace_back (P::bandId (b, "range"),   bs.range);
        values.emplace_back (P::bandId (b, "gain"),    bs.gain);
        values.emplace_back (P::bandId (b, "solo"),    0.0f);
        values.emplace_back (P::bandId (b, "bypass"),  bs.bypass);
        values.emplace_back (P::bandId (b, "extSc"),   bs.extSc);
    }

    return { category, name, std::move (values) };
}

std::vector<complab::FactoryPreset> createMb4FactoryPresets()
{
    return {
        // Factory
        makeMb4Preset ("Factory", "Init Flat 4-Band", 0.0f, 1.0f, 120.0f, 850.0f, 4200.0f, 100.0f, 0.0f, {{
            { -18.0f, 3.0f, 25.0f, 220.0f, -12.0f, 0.0f },
            { -18.0f, 3.0f, 15.0f, 160.0f, -12.0f, 0.0f },
            { -18.0f, 3.0f,  8.0f, 120.0f, -12.0f, 0.0f },
            { -18.0f, 3.0f,  4.0f,  80.0f, -12.0f, 0.0f }
        }}),
        // Mastering
        makeMb4Preset ("Mastering", "Mastering Gentle Balance", 0.0f, 1.0f, 110.0f, 750.0f, 4500.0f, 100.0f, 0.5f, {{
            { -16.0f, 2.0f, 30.0f, 240.0f, -3.5f, 0.5f },
            { -18.0f, 1.8f, 18.0f, 180.0f, -3.0f, 0.0f },
            { -18.0f, 2.0f, 10.0f, 130.0f, -3.0f, 0.4f },
            { -20.0f, 2.2f,  5.0f,  90.0f, -3.5f, 0.8f }
        }}),
        makeMb4Preset ("Mastering", "Tube SMC Warm Master", 1.0f, 0.0f, 125.0f, 900.0f, 4800.0f, 100.0f, 0.5f, {{
            { -15.0f, 2.2f, 35.0f, 260.0f, -4.0f, 0.6f },
            { -17.0f, 2.0f, 22.0f, 200.0f, -3.5f, 0.2f },
            { -18.0f, 2.2f, 12.0f, 150.0f, -3.5f, 0.4f },
            { -19.0f, 2.5f,  6.0f, 110.0f, -4.0f, 0.8f }
        }}),
        makeMb4Preset ("Mastering", "Mastering Un-Mud & Clarify", 0.0f, 1.0f, 120.0f, 520.0f, 3800.0f, 100.0f, 0.4f, {{
            { -18.0f, 2.5f, 28.0f, 200.0f, -3.0f,  0.4f },
            { -22.0f, 3.0f, 14.0f, 140.0f, -4.5f, -0.8f },
            { -18.0f, 2.0f, 10.0f, 120.0f, -2.5f,  0.5f },
            { -20.0f, 2.0f,  5.0f,  90.0f, -2.5f,  0.7f }
        }}),
        makeMb4Preset ("Mastering", "Broadcast & Streaming Polish", 0.0f, 1.0f, 100.0f, 700.0f, 4200.0f, 100.0f, 0.8f, {{
            { -17.0f, 2.8f, 24.0f, 180.0f, -4.5f, 0.6f },
            { -18.0f, 2.4f, 14.0f, 150.0f, -4.0f, 0.2f },
            { -18.0f, 2.5f,  8.0f, 110.0f, -4.0f, 0.4f },
            { -20.0f, 3.0f,  3.5f,  75.0f, -4.5f, 0.6f }
        }}),
        makeMb4Preset ("Mastering", "Mastering High-End De-Harsh", 0.0f, 1.0f, 120.0f, 2200.0f, 6800.0f, 100.0f, 0.0f, {{
            { -14.0f, 1.5f, 30.0f, 220.0f, -2.0f, 0.0f, 1.0f },
            { -16.0f, 1.5f, 18.0f, 160.0f, -2.0f, 0.0f, 1.0f },
            { -22.0f, 3.5f,  3.5f,  80.0f, -4.5f, 0.0f },
            { -24.0f, 3.0f,  2.5f,  65.0f, -4.0f, 0.3f }
        }}),
        makeMb4Preset ("Mastering", "Silky LR2 12dB Gentle Glue", 1.0f, 0.0f, 130.0f, 950.0f, 4500.0f, 100.0f, 0.4f, {{
            { -18.0f, 2.0f, 35.0f, 240.0f, -3.0f, 0.2f },
            { -18.0f, 1.8f, 22.0f, 200.0f, -2.5f, 0.0f },
            { -18.0f, 1.8f, 14.0f, 160.0f, -2.5f, 0.2f },
            { -20.0f, 2.0f,  8.0f, 120.0f, -3.0f, 0.3f }
        }}),
        // Mix Bus
        makeMb4Preset ("Mix Bus", "VCA Console Mix Bus Punch", 2.0f, 1.0f, 115.0f, 800.0f, 4000.0f, 100.0f, 0.8f, {{
            { -16.0f, 3.0f, 28.0f, 180.0f, -5.0f, 0.8f },
            { -18.0f, 2.5f, 14.0f, 140.0f, -4.5f, 0.0f },
            { -18.0f, 2.8f,  8.0f, 110.0f, -4.5f, 0.5f },
            { -20.0f, 3.0f,  3.5f,  80.0f, -5.0f, 0.7f }
        }}),
        makeMb4Preset ("Mix Bus", "EDM & Hip-Hop Sub Lock + Air", 2.0f, 1.0f, 105.0f, 700.0f, 5200.0f, 100.0f, 0.6f, {{
            { -18.0f, 4.0f, 22.0f, 150.0f, -6.5f, 1.2f },
            { -19.0f, 2.5f, 14.0f, 130.0f, -4.0f, -0.4f },
            { -18.0f, 2.5f,  9.0f, 110.0f, -4.0f, 0.4f },
            { -22.0f, 2.2f,  4.0f,  80.0f,  3.0f, 0.8f }
        }}),
        makeMb4Preset ("Mix Bus", "Parallel Multiband Energy", 2.0f, 1.0f, 115.0f, 800.0f, 4200.0f, 35.0f, 1.0f, {{
            { -24.0f, 5.0f, 18.0f, 130.0f, -9.0f, 2.0f },
            { -24.0f, 4.5f, 10.0f, 110.0f, -8.5f, 1.0f },
            { -24.0f, 4.5f,  6.0f,  90.0f, -8.5f, 1.5f },
            { -26.0f, 4.5f,  3.0f,  70.0f, -8.5f, 1.8f }
        }}),
        // Vocals
        makeMb4Preset ("Vocals", "Vocal De-Harsh & Air Lift", 0.0f, 1.0f, 180.0f, 1800.0f, 6200.0f, 100.0f, 0.5f, {{
            { -22.0f, 3.0f, 15.0f, 160.0f, -6.0f, -0.5f },
            { -18.0f, 2.5f, 10.0f, 140.0f, -4.5f,  0.5f },
            { -22.0f, 4.5f,  2.5f,  75.0f, -6.5f,  0.0f },
            { -24.0f, 2.2f,  6.0f,  90.0f,  3.5f,  1.2f }
        }}),
        makeMb4Preset ("Vocals", "Vocal Broadcast & Podcast Control", 0.0f, 1.0f, 160.0f, 1200.0f, 5500.0f, 100.0f, 1.0f, {{
            { -22.0f, 4.0f, 12.0f, 140.0f, -7.0f,  0.5f },
            { -20.0f, 3.2f,  8.0f, 120.0f, -6.0f,  0.5f },
            { -22.0f, 3.8f,  3.0f,  80.0f, -6.5f,  0.8f },
            { -24.0f, 5.0f,  1.5f,  55.0f, -7.0f,  0.4f }
        }}),
        makeMb4Preset ("Vocals", "Surgical Multiband De-Esser", 0.0f, 1.0f, 200.0f, 4200.0f, 9500.0f, 100.0f, 0.0f, {{
            { -14.0f, 1.5f, 20.0f, 160.0f, -2.0f, 0.0f, 1.0f },
            { -14.0f, 1.5f, 12.0f, 130.0f, -2.0f, 0.0f, 1.0f },
            { -26.0f, 6.0f,  0.8f,  45.0f, -9.0f, 0.0f },
            { -24.0f, 3.5f,  1.5f,  60.0f, -4.5f, 0.5f }
        }}),
        // Drums
        makeMb4Preset ("Drums", "Drum Bus Dynamic Sculpt", 2.0f, 1.0f, 110.0f, 700.0f, 5000.0f, 100.0f, 0.8f, {{
            { -18.0f, 4.0f, 30.0f, 140.0f, -6.0f, 1.5f },
            { -20.0f, 3.5f, 12.0f, 110.0f, -5.5f, -0.8f },
            { -18.0f, 3.0f, 10.0f,  95.0f, -4.5f, 0.8f },
            { -20.0f, 3.5f,  3.0f,  70.0f, -5.0f, 1.0f }
        }}),
        makeMb4Preset ("Drums", "Overheads Cymbal Tamer + Body", 1.0f, 0.0f, 180.0f, 1400.0f, 5800.0f, 100.0f, 0.5f, {{
            { -18.0f, 2.2f, 25.0f, 180.0f, -3.5f,  0.6f },
            { -18.0f, 2.5f, 14.0f, 150.0f, -4.0f,  0.4f },
            { -20.0f, 3.5f,  4.0f,  90.0f, -5.5f, -0.5f },
            { -22.0f, 4.5f,  1.8f,  65.0f, -7.0f, -0.8f }
        }}),
        // Bass & Guitars
        makeMb4Preset ("Bass & Low-End", "Bass & Low-End Tightener", 2.0f, 1.0f, 135.0f, 650.0f, 3500.0f, 100.0f, 0.5f, {{
            { -20.0f, 4.5f, 18.0f, 140.0f, -8.0f, 2.0f },
            { -16.0f, 2.2f, 16.0f, 150.0f, -4.0f, 0.0f },
            { -14.0f, 1.8f, 10.0f, 120.0f, -2.5f, 0.0f, 1.0f },
            { -14.0f, 1.8f,  5.0f,  80.0f, -2.5f, 0.0f, 1.0f }
        }}),
        makeMb4Preset ("Bass & Low-End", "Electric Guitar Palm-Mute Tamer (Andy Sneap)", 2.0f, 1.0f, 110.0f, 340.0f, 4200.0f, 100.0f, 0.0f, {{
            { -16.0f, 2.0f, 25.0f, 180.0f, -3.0f, 0.0f, 1.0f },
            { -22.0f, 4.5f,  6.0f,  95.0f, -6.5f, 0.0f },
            { -16.0f, 2.0f, 12.0f, 140.0f, -2.5f, 0.0f, 1.0f },
            { -22.0f, 3.5f,  3.0f,  75.0f, -4.5f, -0.5f }
        }}),
        makeMb4Preset ("Bass & Low-End", "Acoustic Guitar Body & Sparkle", 1.0f, 0.0f, 160.0f, 950.0f, 4800.0f, 100.0f, 0.5f, {{
            { -22.0f, 3.5f, 18.0f, 160.0f, -5.5f, -0.6f },
            { -18.0f, 2.5f, 14.0f, 150.0f, -4.0f,  0.4f },
            { -20.0f, 3.0f,  5.0f, 100.0f, -4.5f,  0.0f },
            { -22.0f, 2.2f,  6.0f,  95.0f,  3.0f,  1.0f }
        }}),
        // Expansion
        makeMb4Preset ("Expansion", "Upward Air & Punch Expander", 0.0f, 0.0f, 120.0f, 900.0f, 4800.0f, 100.0f, -0.5f, {{
            { -20.0f, 2.2f, 20.0f, 180.0f,  3.5f, 0.0f },
            { -18.0f, 2.0f, 16.0f, 160.0f, -3.0f, 0.0f },
            { -20.0f, 2.0f, 10.0f, 120.0f,  3.0f, 0.0f },
            { -22.0f, 2.2f,  5.0f,  85.0f,  4.5f, 0.5f }
        }}),
        makeMb4Preset ("Expansion", "Drum Transient & Snare Lift", 2.0f, 1.0f, 110.0f, 750.0f, 4200.0f, 100.0f, -0.8f, {{
            { -18.0f, 2.5f,  6.0f,  90.0f,  4.0f, 0.0f },
            { -18.0f, 2.0f, 14.0f, 130.0f, -3.5f, 0.0f },
            { -18.0f, 2.8f,  3.0f,  70.0f,  5.0f, 0.0f },
            { -20.0f, 2.2f,  2.5f,  60.0f,  3.5f, 0.0f }
        }}),
        // Special & Sidechain
        makeMb4Preset ("Special & Sidechain", "Kick Ducks Bass Only (Band 1 EXT)", 0.0f, 1.0f, 125.0f, 800.0f, 4200.0f, 100.0f, 0.0f, {{
            { -26.0f, 6.0f,  3.0f, 120.0f, -9.0f, 0.0f, 0.0f, 1.0f },
            { -18.0f, 2.0f, 15.0f, 160.0f, -3.0f, 0.0f, 1.0f, 0.0f },
            { -18.0f, 2.0f,  8.0f, 120.0f, -3.0f, 0.0f, 1.0f, 0.0f },
            { -18.0f, 2.0f,  4.0f,  80.0f, -3.0f, 0.0f, 1.0f, 0.0f }
        }}),
        makeMb4Preset ("Special & Sidechain", "Vocal Carves Mix Mids (Band 3 EXT)", 0.0f, 1.0f, 140.0f, 950.0f, 4200.0f, 100.0f, 0.0f, {{
            { -18.0f, 2.0f, 25.0f, 200.0f, -3.0f, 0.0f, 1.0f, 0.0f },
            { -18.0f, 2.0f, 15.0f, 160.0f, -3.0f, 0.0f, 1.0f, 0.0f },
            { -28.0f, 4.0f,  4.0f, 110.0f, -4.5f, 0.0f, 0.0f, 1.0f },
            { -18.0f, 2.0f,  4.0f,  80.0f, -3.0f, 0.0f, 1.0f, 0.0f }
        }})
    };
}
} // namespace

//==============================================================================
CompLabMB4AudioProcessor::CompLabMB4AudioProcessor()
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
       apvts (*this, nullptr, "CompLabMB4State", createParameterLayout()),
       presetManager (apvts, "CompLab MB 4", "CompLabMB4Preset", createMb4FactoryPresets(), "Factory/Init Flat 4-Band")
#else
     : apvts (*this, nullptr, "CompLabMB4State", createParameterLayout()),
       presetManager (apvts, "CompLab MB 4", "CompLabMB4Preset", createMb4FactoryPresets(), "Factory/Init Flat 4-Band")
#endif
{
    modelParam        = apvts.getRawParameterValue (ParamIDs::model);
    slopeParam        = apvts.getRawParameterValue (ParamIDs::slope);
    xover1Param       = apvts.getRawParameterValue (ParamIDs::xover1);
    xover2Param       = apvts.getRawParameterValue (ParamIDs::xover2);
    xover3Param       = apvts.getRawParameterValue (ParamIDs::xover3);
    mixParam          = apvts.getRawParameterValue (ParamIDs::mix);
    outputParam       = apvts.getRawParameterValue (ParamIDs::output);
    stereoLinkParam   = apvts.getRawParameterValue (ParamIDs::stereoLink);
    oversamplingParam = apvts.getRawParameterValue (ParamIDs::oversampling);
    bypassParam       = apvts.getRawParameterValue (ParamIDs::bypass);

    for (int b = 0; b < complab::mb4::kNumBands; ++b)
    {
        auto& bp   = bandParams[static_cast<size_t> (b)];
        bp.thresh  = apvts.getRawParameterValue (ParamIDs::bandId (b, "thresh"));
        bp.ratio   = apvts.getRawParameterValue (ParamIDs::bandId (b, "ratio"));
        bp.attack  = apvts.getRawParameterValue (ParamIDs::bandId (b, "attack"));
        bp.release = apvts.getRawParameterValue (ParamIDs::bandId (b, "release"));
        bp.range   = apvts.getRawParameterValue (ParamIDs::bandId (b, "range"));
        bp.gain    = apvts.getRawParameterValue (ParamIDs::bandId (b, "gain"));
        bp.solo    = apvts.getRawParameterValue (ParamIDs::bandId (b, "solo"));
        bp.bypass  = apvts.getRawParameterValue (ParamIDs::bandId (b, "bypass"));
        bp.extSc   = apvts.getRawParameterValue (ParamIDs::bandId (b, "extSc"));
    }

    presetManager.initialize();
}

CompLabMB4AudioProcessor::~CompLabMB4AudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabMB4AudioProcessor::createParameterLayout()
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

    auto freqFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (value >= 1000.0f)
                return juce::String (value * 0.001f, 2) + " kHz";
            return juce::String (juce::roundToInt (value)) + " Hz";
        });

    auto ratioFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int) { return juce::String (value, 1) + " : 1"; });

    auto attackFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (value < 10.0f)
                return juce::String (value, 1) + " ms";
            return juce::String (juce::roundToInt (value)) + " ms";
        });

    auto releaseFmt = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float value, int)
        {
            if (value >= 1000.0f)
                return juce::String (value * 0.001f, 2) + " s";
            return juce::String (juce::roundToInt (value)) + " ms";
        });

    // Global controls
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::model, 1 },
        "MB4 Model",
        complab::mb4::getMb4ModelNames(),
        static_cast<int> (complab::mb4::Mb4ModelId::Clean_Mastering)));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::slope, 1 },
        "Crossover Slope",
        juce::StringArray { "12 dB", "24 dB" },
        1)); // Default: 24 dB (LR4)

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::xover1, 1 },
        "Crossover 1",
        juce::NormalisableRange<float> (35.0f, 1000.0f, 1.0f, 0.35f),
        120.0f,
        freqFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::xover2, 1 },
        "Crossover 2",
        juce::NormalisableRange<float> (100.0f, 5000.0f, 1.0f, 0.35f),
        850.0f,
        freqFmt));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::xover3, 1 },
        "Crossover 3",
        juce::NormalisableRange<float> (400.0f, 15000.0f, 1.0f, 0.35f),
        4200.0f,
        freqFmt));

    // Per-band controls (4 bands)
    static const char* kBandNames[complab::mb4::kNumBands]       = { "Low", "Lo-Mid", "Hi-Mid", "High" };
    static constexpr float kDefaultAttack[complab::mb4::kNumBands]  = { 25.0f, 15.0f, 8.0f, 4.0f };
    static constexpr float kDefaultRelease[complab::mb4::kNumBands] = { 220.0f, 160.0f, 120.0f, 80.0f };

    for (int b = 0; b < complab::mb4::kNumBands; ++b)
    {
        const juce::String prefix (kBandNames[b]);

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::bandId (b, "thresh"), 1 },
            prefix + " Threshold",
            juce::NormalisableRange<float> (-48.0f, 0.0f, 0.1f),
            -18.0f,
            threshDb));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::bandId (b, "ratio"), 1 },
            prefix + " Ratio",
            juce::NormalisableRange<float> (1.0f, 20.0f, 0.05f, 0.42f),
            3.0f,
            ratioFmt));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::bandId (b, "attack"), 1 },
            prefix + " Attack",
            juce::NormalisableRange<float> (0.5f, 150.0f, 0.1f, 0.32f),
            kDefaultAttack[b],
            attackFmt));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::bandId (b, "release"), 1 },
            prefix + " Release",
            juce::NormalisableRange<float> (20.0f, 1500.0f, 1.0f, 0.38f),
            kDefaultRelease[b],
            releaseFmt));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::bandId (b, "range"), 1 },
            prefix + " Range",
            juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f),
            -12.0f,
            signedDb));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::bandId (b, "gain"), 1 },
            prefix + " Gain",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f),
            0.0f,
            signedDb));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { ParamIDs::bandId (b, "solo"), 1 },
            prefix + " Solo",
            false));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { ParamIDs::bandId (b, "bypass"), 1 },
            prefix + " Bypass",
            false));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { ParamIDs::bandId (b, "extSc"), 1 },
            prefix + " External SC",
            false));
    }

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::mix, 1 },
        "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output, 1 },
        "Output",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f),
        0.0f,
        signedDb));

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
const juce::String CompLabMB4AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CompLabMB4AudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabMB4AudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabMB4AudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabMB4AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

juce::AudioProcessorParameter* CompLabMB4AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int CompLabMB4AudioProcessor::getNumPrograms()
{
    return presetManager.getNumPrograms();
}

int CompLabMB4AudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentProgram();
}

void CompLabMB4AudioProcessor::setCurrentProgram (int index)
{
    presetManager.setCurrentProgram (index);
}

const juce::String CompLabMB4AudioProcessor::getProgramName (int index)
{
    return presetManager.getProgramName (index);
}

void CompLabMB4AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void CompLabMB4AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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
    embedMeterData.reset();
}

void CompLabMB4AudioProcessor::releaseResources()
{
    oversampler.reset();
    compressor.reset();
    meterData.reset();
    embedMeterData.reset();
}

void CompLabMB4AudioProcessor::reset()
{
    releaseResources();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabMB4AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void CompLabMB4AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto mainBuf = getBusBuffer (buffer, true, 0);
    auto outBuf  = getBusBuffer (buffer, false, 0);

    for (int i = mainBuf.getNumChannels(); i < outBuf.getNumChannels(); ++i)
        outBuf.clear (i, 0, outBuf.getNumSamples());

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

    complab::mb4::MultibandParameters params;

    const int modelIdx = juce::jlimit (0, static_cast<int> (complab::mb4::Mb4ModelId::NumModels) - 1,
                                       static_cast<int> (std::lround (modelParam->load (std::memory_order_relaxed))));
    const int slopeIdx = juce::jlimit (0, 1, static_cast<int> (std::lround (slopeParam->load (std::memory_order_relaxed))));

    params.model    = static_cast<complab::mb4::Mb4ModelId> (modelIdx);
    params.slope    = static_cast<complab::mb4::CrossoverSlope> (slopeIdx);
    params.xover1Hz = xover1Param->load (std::memory_order_relaxed);
    params.xover2Hz = xover2Param->load (std::memory_order_relaxed);
    params.xover3Hz = xover3Param->load (std::memory_order_relaxed);
    params.mix      = mixParam->load (std::memory_order_relaxed);
    params.outputDb = outputParam->load (std::memory_order_relaxed);
    params.stereoMode = (stereoLinkParam->load (std::memory_order_relaxed) >= 0.5f)
                            ? complab::StereoMode::DualMono
                            : complab::StereoMode::Linked;
    params.bypass   = bypassParam->load (std::memory_order_relaxed) >= 0.5f;

    bool anyExtSc = false;
    for (int b = 0; b < complab::mb4::kNumBands; ++b)
    {
        const auto bi = static_cast<size_t> (b);
        const auto& raw = bandParams[bi];
        auto& dst       = params.bands[bi];

        dst.thresholdDb = raw.thresh->load  (std::memory_order_relaxed);
        dst.ratio       = raw.ratio->load   (std::memory_order_relaxed);
        dst.attackMs    = raw.attack->load  (std::memory_order_relaxed);
        dst.releaseMs   = raw.release->load (std::memory_order_relaxed);
        dst.rangeDb     = raw.range->load   (std::memory_order_relaxed);
        dst.gainDb      = raw.gain->load    (std::memory_order_relaxed);
        dst.solo        = raw.solo->load    (std::memory_order_relaxed) >= 0.5f;
        dst.bypass      = raw.bypass->load  (std::memory_order_relaxed) >= 0.5f;
        dst.extSc       = raw.extSc->load   (std::memory_order_relaxed) >= 0.5f;
        anyExtSc        = anyExtSc || dst.extSc;
    }

    const juce::AudioBuffer<float>* extScPtr = nullptr;
    juce::AudioBuffer<float> scBusBuf;
    if (anyExtSc && getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        scBusBuf = getBusBuffer (buffer, true, 1);
        if (scBusBuf.getNumChannels() > 0)
            extScPtr = &scBusBuf;
    }

    const bool wantBypass = params.bypass;
    oversampler.processWithBypass (mainBuf, extScPtr, osMode, wantBypass,
                                   [this, &params] (juce::AudioBuffer<float>& osMain, const juce::AudioBuffer<float>* osSc, bool effBypass) noexcept
                                   {
                                       params.bypass = effBypass;
                                       compressor.process (osMain, osSc, params, meterData);
                                   });

    // Feed base-rate output to lock-free background spectrum ringbuffer
    if (mainBuf.getNumChannels() > 0 && mainBuf.getNumSamples() > 0)
    {
        const float* outL = mainBuf.getReadPointer (0);
        const float* outR = (mainBuf.getNumChannels() > 1) ? mainBuf.getReadPointer (1) : nullptr;
        meterData.pushSpectrumBlock (outL, outR, mainBuf.getNumSamples(), baseSampleRate);
    }

    // Mirror global levels + peak band GR into shared MeterData for REAPER MCP/TCP embedding
    float maxGrDb = 0.0f;
    for (int b = 0; b < complab::mb4::kNumBands; ++b)
        maxGrDb = std::max (maxGrDb, -meterData.getBandGainChangeDb (b));

    embedMeterData.setInputDb  (meterData.getInputDbL(),  meterData.getInputDbR());
    embedMeterData.setOutputDb (meterData.getOutputDbL(), meterData.getOutputDbR());
    embedMeterData.setGainReductionDb (maxGrDb);
    embedMeterData.updateOutputPeak (mainBuf.getMagnitude (0, mainBuf.getNumSamples()));
}

//==============================================================================
bool CompLabMB4AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* CompLabMB4AudioProcessor::createEditor()
{
    return new CompLabMB4AudioProcessorEditor (*this);
}

//==============================================================================
void CompLabMB4AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    presetManager.saveMetadataToState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabMB4AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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
    return new CompLabMB4AudioProcessor();
}
