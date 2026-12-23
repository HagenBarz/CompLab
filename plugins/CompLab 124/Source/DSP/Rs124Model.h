/*
  ==============================================================================

    CompLab 124
    Source/DSP/Rs124Model.h

    Authentic EMI RS124 / Altec 436B 6BC8 Variable-Mu topology calibrated
    directly against Abbey Road RS124 measurements:
    - RS124 Studio : Open ~3.3:1 Vari-Mu, GR-coupled H2-dominant 6BC8 tube
                     warmth (0.02% clean -> 0.20% deep GR, H3 ~20 dB below H2),
                     subtle input-transformer SC roll-off & silky HF air
    - 436B Vintage : Slightly firmer 1958 Altec 436B knee & warmer tube grit
    - 124 Clean    : Identical Hold & 6-step Recovery dynamics, flat & clean

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace complab::rs124
{

enum class Rs124ModelId : int
{
    RS124_Studio = 0,
    Altec_436B   = 1,
    Clean_124    = 2,
    NumModels
};

struct Rs124ModelProfile
{
    const char* name           = "RS124 Studio";
    float       detectorRmsMs  = 2.6f;
    float       fixedThreshDb  = -38.5f; // Calibrated to match RS124 working point at INPUT = 5.0
    float       k1             = 2.28f;  // Open ~3.30:1 .. 3.35:1 Abbey Road Vari-Mu slope
    float       k2             = 0.002f; // Subtle Vari-Mu curvature without clamping hard at 0 dBFS
    float       maxReductionDb = 34.0f;
    float       internalGainDb = 10.5f;  // Fixed 6BC8/6CG7 internal gain (+8.5 dB net linear @ INPUT=5)

    bool        analogColor    = true;   // 6BC8 GR-dependent H2 tube + transformer contour + 30 Hz SC roll-off
    float       tubeDriveScale = 1.0f;   // 1.0 = calibrated RS124 Studio, 1.5 = warmer 436B Vintage
};

// Authentic 6 stepped RS124 Recovery positions (ms, calibrated to Pos. 3 ~ 615 ms @ 13 dB GR)
inline constexpr std::array<float, 6> kRs124RecoveryMs = {
    210.0f,  // 1: Snappy / drums
    490.0f,  // 2: Punchy bass / guitar
    1020.0f, // 3: Classic Abbey vocal glue
    1950.0f, // 4: Smooth sustain
    3500.0f, // 5: Slow creamy leveling
    5400.0f  // 6: Lush ambient hold
};

/** Maps authentic 0..10 INPUT CONTROL dial to linear pre-tube gain.
    - 0.0 : fully attenuated (silence, like hardware input potentiometer)
    - 1.0 : -16.4 dB (clean/no GR on low-level signals)
    - 5.0 : -2.0 dB  (+8.5 dB linear makeup, ~19 dB GR @ -6 dBFS -> matches Abbey Road RS124)
    - 10.0: +16.0 dB (full open drive / heavy squash)
*/
inline float inputDialToLinearGain (float inputDial) noexcept
{
    const float d = std::clamp (inputDial, 0.0f, 10.0f);
    if (d <= 0.001f)
        return 0.0f;

    const float db = -20.0f + d * 3.6f; // 1.0 -> -16.4 dB .. 5.0 -> -2.0 dB .. 10.0 -> +16.0 dB
    float gain = complab::dbToGain (db);

    if (d < 0.35f)
    {
        const float t = d / 0.35f;
        gain *= t * t;
    }
    return gain;
}

inline Rs124ModelProfile getRs124ModelProfile (Rs124ModelId id) noexcept
{
    switch (id)
    {
        case Rs124ModelId::Altec_436B:
        {
            Rs124ModelProfile p;
            p.name           = "436B Vintage";
            p.detectorRmsMs  = 2.0f;
            p.fixedThreshDb  = -37.5f;
            p.k1             = 2.45f;
            p.k2             = 0.014f; // Slightly firmer vintage 436B knee/bite
            p.maxReductionDb = 34.0f;
            p.internalGainDb = 10.5f;
            p.analogColor    = true;
            p.tubeDriveScale = 1.55f;
            return p;
        }

        case Rs124ModelId::Clean_124:
        {
            Rs124ModelProfile p;
            p.name           = "124 Clean";
            p.detectorRmsMs  = 2.6f;
            p.fixedThreshDb  = -38.5f;
            p.k1             = 2.28f;
            p.k2             = 0.002f;
            p.maxReductionDb = 36.0f;
            p.internalGainDb = 10.5f;
            p.analogColor    = false; // Completely flat & transparent
            p.tubeDriveScale = 0.0f;
            return p;
        }

        case Rs124ModelId::RS124_Studio:
        case Rs124ModelId::NumModels:
        default:
        {
            Rs124ModelProfile p;
            p.name           = "RS124 Studio";
            p.detectorRmsMs  = 2.6f;
            p.fixedThreshDb  = -38.5f;
            p.k1             = 2.28f;
            p.k2             = 0.002f;
            p.maxReductionDb = 34.0f;
            p.internalGainDb = 10.5f;
            p.analogColor    = true;
            p.tubeDriveScale = 1.0f;
            return p;
        }
    }
}

inline juce::StringArray getRs124ModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (Rs124ModelId::NumModels); ++i)
        names.add (getRs124ModelProfile (static_cast<Rs124ModelId> (i)).name);
    return names;
}

} // namespace complab::rs124
