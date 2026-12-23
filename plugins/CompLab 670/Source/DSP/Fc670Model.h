/*
  ==============================================================================

    CompLab 670
    Source/DSP/Fc670Model.h

    Authentic 670 Push-Pull Variable-Mu topology:
    - 670 Vintage (6386 tube + UTC transformer coloration)
    - 670 Clean   (Identical 670 DC-Threshold & TC 1-6 dynamics, clean stage)

    Key architectural truth of the 670:
    - INPUT drives the 6386 push-pull stage into compression & transformer iron
    - DC THRESHOLD (0..10) simultaneously shifts bias threshold AND morphs the
      remote-cutoff curve from soft gentle glue (~1.3:1..3:1) to firm limiting
      (~3:1..16:1+) - no separate Comp/Limit switch!
    - Authentic Time Constants 1-6 (TC 5 & TC 6 = dual-stage auto release)
    - Authentic Lat/Vert (Mid/Side) stereo mode + clean digital OUT TRIM

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

namespace complab::fc670
{

enum class Fc670ModelId : int
{
    Vintage = 0,
    Clean   = 1,
    NumModels
};

enum class Fc670StereoMode : int
{
    Linked   = 0,
    DualMono = 1,
    LatVert  = 2 // Authentic 670 Mid/Side (Lateral / Vertical)
};

struct TimeConstantPreset
{
    float attackMs     = 0.2f;
    float releaseMs    = 300.0f;
    float slowTailMs   = 0.0f;
    float memoryWeight = 0.0f;
    float buildMs      = 220.0f;
};

struct Fc670ModelProfile
{
    const char* name           = "670 Vintage";
    float       detectorRmsMs  = 1.0f;
    float       maxReductionDb = 30.0f;

    bool        analogColor    = true; // 6386 push-pull tube + UTC transformer contour + 32 Hz SC driver roll-off
    float       tubeDriveScale = 1.0f;
};

// Authentic 670 Time Constants 1-6 calibrated to real hardware 1-tau (63%) recovery so
// 90% recovery lands directly on the 1959 Fairchild manual specs (0.3 / 0.8 / 2.0 / 5.0 s):
inline constexpr std::array<TimeConstantPreset, 6> kFc670TimeConstants = {{
    { 0.2f,  125.0f,    0.0f, 0.00f, 180.0f }, // TC 1: ~98 ms Rel63 (~0.3 s to 90%) - Fast / snappy
    { 0.2f,  375.0f,    0.0f, 0.00f, 200.0f }, // TC 2: ~295 ms Rel63 (~0.8 s to 90%) - Classic mix glue
    { 0.4f,  980.0f,    0.0f, 0.00f, 200.0f }, // TC 3: ~780 ms Rel63 (~2.0 s to 90%) - Smooth vocals/strings
    { 0.8f, 2350.0f,    0.0f, 0.00f, 220.0f }, // TC 4: ~1.85 s Rel63 (~4.8 s to 90%) - Slow leveling
    { 0.4f,  260.0f, 2400.0f, 0.48f, 220.0f }, // TC 5: Program-dependent dual-stage
    { 0.2f,  125.0f, 3400.0f, 0.56f, 240.0f }  // TC 6: Famous Abbey dual-stage (fast peaks, lush sustain)
}};

inline Fc670ModelProfile getFc670ModelProfile (Fc670ModelId id) noexcept
{
    switch (id)
    {
        case Fc670ModelId::Clean:
        {
            Fc670ModelProfile p;
            p.name           = "670 Clean";
            p.detectorRmsMs  = 1.0f;
            p.maxReductionDb = 34.0f;
            p.analogColor    = false; // Completely flat & transparent
            p.tubeDriveScale = 0.0f;
            return p;
        }

        case Fc670ModelId::Vintage:
        case Fc670ModelId::NumModels:
        default:
        {
            Fc670ModelProfile p;
            p.name           = "670 Vintage";
            p.detectorRmsMs  = 1.0f;
            p.maxReductionDb = 30.0f;
            p.analogColor    = true;
            p.tubeDriveScale = 1.0f;
            return p;
        }
    }
}

inline juce::StringArray getFc670ModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (Fc670ModelId::NumModels); ++i)
        names.add (getFc670ModelProfile (static_cast<Fc670ModelId> (i)).name);
    return names;
}

} // namespace complab::fc670
