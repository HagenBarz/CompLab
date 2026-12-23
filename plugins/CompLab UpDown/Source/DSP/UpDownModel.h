/*
  ==============================================================================

    CompLab UpDown
    Source/DSP/UpDownModel.h

    Dual-direction Upward + Downward dynamics profiles (calibrated to Waves MV2):
    - Modern Clean  (1:1 MV2: 64-smp lookahead, 0.0000% THD, seamless S-curve + Auto-Makeup)
    - Vocal Smooth  (Silky upward swell, ultra-wide soft knees, gentle tube sheen)
    - Punch Bus     (Controlled transient snap, faster bus recovery, solid-state push)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

namespace complab::updown
{

enum class UpDownModelId : int
{
    Modern_Clean = 0,
    Vocal_Smooth = 1,
    Punch_Bus    = 2,
    NumModels
};

struct UpDownModelProfile
{
    const char* name          = "Modern Clean";
    const char* caption       = "Dual-Direction Dynamics  |  MV2 Lookahead + Auto-Makeup";

    float blackmerRmsMs       = 36.0f;  // Steady-state Blackmer RMS tau (0.0000% THD, 0 dB Tilt)

    // Upward (LOW LEVEL) ballistics & MV2-calibrated continuous soft knee
    float upFastDuckMs        = 0.40f;  // Smooth duck within 1.33 ms lookahead (~0.2 dB overshoot)
    float upLiftMs            = 350.0f; // Smooth MV2-style upward recovery (Release63 ~350 ms)
    float upKneeDb            = 28.0f;  // Wide continuous knee up to -5 dBFS (no midrange gap)

    // Downward (HIGH LEVEL) ballistics & progressive soft knee (with Auto-Makeup)
    float downAttackMs        = 0.40f;  // Smooth grab within 1.33 ms lookahead (~0.2 dB overshoot)
    float downFastRelMs       = 265.0f; // Smooth MV2-style release (Release63 ~335-345 ms)
    float downSlowRelMs       = 480.0f;
    float downBuildMs         = 180.0f;
    float downMemoryWeight    = 0.15f;
    float downKneeDb          = 28.0f;  // Wide MV2 progressive knee (maxErr 0.30 dB vs MV2)
    float maxReductionDb      = 36.0f;

    // Subtle optional output stage coloration
    complab::SaturationMode saturationMode = complab::SaturationMode::Clean;
    float                   outputDrive    = 0.0f;
};

inline UpDownModelProfile getUpDownModelProfile (UpDownModelId id) noexcept
{
    switch (id)
    {
        case UpDownModelId::Vocal_Smooth:
        {
            UpDownModelProfile p;
            p.name             = "Vocal Smooth";
            p.caption          = "Silky Upward Swell  |  Ultra-Wide Knees  |  Subtle Tube Sheen";
            p.blackmerRmsMs    = 38.0f;
            p.upFastDuckMs     = 0.70f;
            p.upLiftMs         = 460.0f;
            p.upKneeDb         = 34.0f;
            p.downAttackMs     = 0.75f;
            p.downFastRelMs    = 420.0f;
            p.downSlowRelMs    = 720.0f;
            p.downBuildMs      = 220.0f;
            p.downMemoryWeight = 0.25f;
            p.downKneeDb       = 32.0f;
            p.maxReductionDb   = 34.0f;
            p.saturationMode   = complab::SaturationMode::TubeAsymmetric;
            p.outputDrive      = 0.08f;
            return p;
        }

        case UpDownModelId::Punch_Bus:
        {
            UpDownModelProfile p;
            p.name             = "Punch Bus";
            p.caption          = "Controlled Transient Snap  |  Energetic Lift  |  Solid-State Push";
            p.blackmerRmsMs    = 34.0f;
            p.upFastDuckMs     = 1.20f;
            p.upLiftMs         = 190.0f;
            p.upKneeDb         = 22.0f;
            p.downAttackMs     = 1.60f;  // Lets a crisp ~2 dB drum transient punch through
            p.downFastRelMs    = 170.0f;
            p.downSlowRelMs    = 380.0f;
            p.downBuildMs      = 140.0f;
            p.downMemoryWeight = 0.22f;
            p.downKneeDb       = 20.0f;
            p.maxReductionDb   = 36.0f;
            p.saturationMode   = complab::SaturationMode::SolidStatePush;
            p.outputDrive      = 0.11f;
            return p;
        }

        case UpDownModelId::Modern_Clean:
        case UpDownModelId::NumModels:
        default:
        {
            UpDownModelProfile p;
            p.name             = "Modern Clean";
            p.caption          = "Dual-Direction Dynamics  |  MV2 Lookahead + Auto-Makeup";
            p.blackmerRmsMs    = 36.0f;
            p.upFastDuckMs     = 0.40f;
            p.upLiftMs         = 350.0f;
            p.upKneeDb         = 28.0f;
            p.downAttackMs     = 0.40f;
            p.downFastRelMs    = 265.0f;
            p.downSlowRelMs    = 480.0f;
            p.downBuildMs      = 180.0f;
            p.downMemoryWeight = 0.15f;
            p.downKneeDb       = 28.0f;
            p.maxReductionDb   = 36.0f;
            p.saturationMode   = complab::SaturationMode::Clean;
            p.outputDrive      = 0.0f;
            return p;
        }
    }
}

inline juce::StringArray getUpDownModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (UpDownModelId::NumModels); ++i)
        names.add (getUpDownModelProfile (static_cast<UpDownModelId> (i)).name);
    return names;
}

} // namespace complab::updown
