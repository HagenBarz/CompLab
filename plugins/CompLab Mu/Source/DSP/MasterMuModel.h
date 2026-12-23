/*
  ==============================================================================

    CompLab Mu
    Source/DSP/MasterMuModel.h

    Dedicated Mastering Variable-Mu topology profiles:
    - Mastering Tube (Classic 6386/5670 tube glue: gentle 1.9:1, pure Even H2 warmth, slow 25-70 ms)
    - Iron Tube      (Dual-tube push-pull iron: 2.1:1, rich Odd H3 core, silky 18 kHz rolloff, agile)
    - Vintage 60s Mu (60s studio Vari-Mu: 2.4:1, balanced H2/H3 warmth, subtle 30 Hz transformer lift)
    - Modern Mu      (Ultra-transparent progressive mastering dynamics, 1-50 ms attack, 0.000% THD)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace complab::mu
{

enum class MuModelId : int
{
    Mastering_Tube = 0,
    Iron_Tube      = 1,
    Vintage_60s    = 2,
    Modern_Mu      = 3,
    NumModels
};

enum class MuStereoMode : int
{
    Linked   = 0,
    DualMono = 1,
    MidSide  = 2
};

struct MuModelProfile
{
    const char* name           = "Mastering Tube";
    const char* caption        = "Lush 6386 Tube  |  Even-Harmonic Glue  |  Slow Attack 25-70 ms";

    float feedbackBlend        = 1.0f;
    float rmsStage1Ms          = 8.5f;
    float rmsStage2Ms          = 4.2f;
    float maxReductionDb       = 28.0f;

    float compK1               = 0.16f;
    float compK2               = 0.055f;
    float limitK1              = 0.85f;
    float limitK2              = 0.42f;

    float attackMinMs          = 25.0f;
    float attackMaxMs          = 70.0f;
    float recoveryMinMs        = 200.0f;
    float recoveryMaxMs        = 4000.0f;

    // Feedback loop time-constant compensation so knob ms matches real closed-loop Attack63/Release63
    float attackScale          = 2.1f;
    float releaseScale         = 0.60f;

    float baseAutoWeight       = 0.18f;
    float baseSlowTailMs       = 1400.0f;
    float baseBuildMs          = 220.0f;

    // Internal sidechain contour (64-bit double: bass-preserving SC coupling + optional HF tilt)
    float scLowShelfHz         = 180.0f;
    float scLowShelfGainDb     = 0.0f;
    float scHighShelfHz        = 4500.0f;
    float scHighShelfGainDb    = 0.0f;

    // Dedicated 64-bit analog stage (linear transformer contour + Chebyshev H2..H20)
    bool  analogStageActive    = true;
    bool  hasLinearContour     = false;
    float lowHpfHz             = 0.0f;     // 1st-order transformer HPF (<= 0 = off)
    float lowShelfHz           = 45.0f;
    float lowShelfGainDb       = 0.0f;
    float highShelfHz          = 14000.0f;
    float highShelfGainDb      = 0.0f;
    float highShelfSlope       = 0.707f;
    float hfLpfHz              = 0.0f;     // Optional gentle 1st-order iron LPF (<= 0 = off)

    float evenDrive            = 0.0f;
    float oddDrive             = 0.0f;
    std::array<float, 19> harmAmp {};      // Exact Chebyshev amplitudes for H2..H20
};

inline MuModelProfile getMuModelProfile (MuModelId id) noexcept
{
    switch (id)
    {
        case MuModelId::Iron_Tube:
        {
            // Reference: PA SPL IRON (2.08:1 Comp, agile 10.6 ms atk / 70 ms rel at mid,
            // THD 0.75% push-pull H3 -43.0 / H2 -53.4, silky 18 kHz -2.26 dB rolloff, -2.0 dB SC)
            MuModelProfile p;
            p.name              = "Iron Tube";
            p.caption           = "Dual-Tube Push-Pull Iron  |  Silky HF Rolloff  |  Agile 5-50 ms";
            p.feedbackBlend     = 1.0f;
            p.rmsStage1Ms       = 6.5f;
            p.rmsStage2Ms       = 3.2f;
            p.maxReductionDb    = 30.0f;
            p.compK1            = 0.24f;
            p.compK2            = 0.050f;
            p.limitK1           = 0.95f;
            p.limitK2           = 0.45f;
            p.attackMinMs       = 5.0f;
            p.attackMaxMs       = 50.0f;
            p.recoveryMinMs     = 40.0f;
            p.recoveryMaxMs     = 2000.0f;
            p.attackScale       = 0.95f;
            p.releaseScale      = 0.56f;
            p.baseAutoWeight    = 0.10f;
            p.baseSlowTailMs    = 700.0f;
            p.baseBuildMs       = 160.0f;

            p.scLowShelfHz      = 240.0f;
            p.scLowShelfGainDb  = -3.0f;   // 50Hz -4.3, 200Hz -4.9 vs 1kHz -5.8
            p.scHighShelfHz     = 4800.0f;
            p.scHighShelfGainDb = 0.85f;   // 8kHz -6.3 (Tilt ~ -2.0 dB)

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 4.8f;    // +2.3 deg @ 100 Hz
            p.lowShelfHz        = 55.0f;
            p.lowShelfGainDb    = 0.22f;   // +0.11 dB @ 30 Hz
            p.highShelfHz       = 12800.0f;
            p.highShelfGainDb   = -2.75f;  // -0.54 dB @ 10 kHz, -2.26 dB @ 18 kHz, -8.3 deg @ 10 kHz
            p.highShelfSlope    = 0.65f;
            p.hfLpfHz           = 0.0f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~4-5 dB (push-pull H3 dominant)
            p.harmAmp = {
                2.15e-3f,  // H2:  -53.4 dBc
                7.12e-3f,  // H3:  -43.0 dBc
                3.45e-4f,  // H4:  -69.5 dBc
                8.40e-4f,  // H5:  -61.8 dBc
                1.25e-5f,  // H6:  -98.7 dBc
                6.50e-4f,  // H7:  -64.5 dBc
                3.40e-5f,  // H8:  -90.6 dBc
                3.45e-4f,  // H9:  -70.7 dBc
                1.55e-5f,  // H10: -98.3 dBc
                2.65e-4f,  // H11: -73.7 dBc
                8.00e-6f,  // H12: -104.6 dBc
                2.10e-4f,  // H13: -76.4 dBc
                3.20e-6f,  // H14: -113.1 dBc
                1.65e-4f,  // H15: -78.8 dBc
                1.05e-5f,  // H16: -103.0 dBc
                1.25e-4f,  // H17: -81.0 dBc
                4.50e-6f,  // H18: -109.9 dBc
                9.80e-5f,  // H19: -82.3 dBc
                7.20e-6f   // H20: -104.8 dBc
            };
            return p;
        }

        case MuModelId::Vintage_60s:
        {
            // Reference: Klanghelm MJUC Mk2 (2.42:1 Comp, 15.9 ms atk / 510 ms rel,
            // THD 0.30% H2 -50.9 / H3 -66.1, warm +0.55 dB @ 30 Hz, -1.1 dB SC tilt)
            MuModelProfile p;
            p.name              = "Vintage 60s Mu";
            p.caption           = "60s Studio Vari-Mu  |  Warm Low-End Bump  |  Balanced Tube";
            p.feedbackBlend     = 1.0f;
            p.rmsStage1Ms       = 8.0f;
            p.rmsStage2Ms       = 4.0f;
            p.maxReductionDb    = 28.0f;
            p.compK1            = 0.27f;
            p.compK2            = 0.080f;
            p.limitK1           = 1.05f;
            p.limitK2           = 0.50f;
            p.attackMinMs       = 8.0f;
            p.attackMaxMs       = 60.0f;
            p.recoveryMinMs     = 180.0f;
            p.recoveryMaxMs     = 4000.0f;
            p.attackScale       = 1.38f;
            p.releaseScale      = 1.12f;
            p.baseAutoWeight    = 0.22f;
            p.baseSlowTailMs    = 1500.0f;
            p.baseBuildMs       = 240.0f;

            p.scLowShelfHz      = 170.0f;
            p.scLowShelfGainDb  = -1.85f;  // 50Hz -4.9, 200Hz -5.5 vs 1kHz -6.0 (Tilt -1.1 dB)
            p.scHighShelfHz     = 4500.0f;
            p.scHighShelfGainDb = 0.0f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 6.8f;    // +2.3 deg @ 100 Hz after low shelf
            p.lowShelfHz        = 55.0f;
            p.lowShelfGainDb    = 0.85f;   // +0.55 dB @ 30 Hz warm transformer resonance
            p.highShelfHz       = 8000.0f;
            p.highShelfGainDb   = -0.12f;  // -0.11 dB @ 10 kHz & 18 kHz
            p.highShelfSlope    = 0.707f;
            p.hfLpfHz           = 0.0f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~4-5 dB (clean floor, zero spurs)
            p.harmAmp = {
                2.88e-3f,  // H2:  -50.9 dBc
                4.98e-4f,  // H3:  -66.1 dBc
                6.20e-4f,  // H4:  -64.4 dBc
                4.05e-4f,  // H5:  -68.1 dBc
                1.78e-4f,  // H6:  -75.7 dBc
                1.85e-4f,  // H7:  -75.5 dBc
                2.40e-4f,  // H8:  -73.6 dBc
                1.02e-4f,  // H9:  -81.3 dBc
                2.60e-5f,  // H10: -93.8 dBc
                7.90e-5f,  // H11: -84.2 dBc
                1.48e-4f,  // H12: -79.0 dBc
                6.00e-5f,  // H13: -87.1 dBc
                4.10e-5f,  // H14: -90.5 dBc
                4.90e-5f,  // H15: -89.3 dBc
                1.25e-4f,  // H16: -81.0 dBc
                3.80e-5f,  // H17: -91.2 dBc
                7.50e-5f,  // H18: -84.9 dBc
                2.20e-5f,  // H19: -95.1 dBc
                9.80e-5f   // H20: -81.7 dBc
            };
            return p;
        }

        case MuModelId::Modern_Mu:
        {
            // Ultra-transparent progressive mastering Vari-Mu (< 0.0005% THD, 0.000 dB linear)
            MuModelProfile p;
            p.name              = "Modern Mu";
            p.caption           = "Clean Progressive Mastering  |  Attack 1-50 ms  |  Transparent M/S";
            p.feedbackBlend     = 0.85f;
            p.rmsStage1Ms       = 9.0f;
            p.rmsStage2Ms       = 4.5f;
            p.maxReductionDb    = 34.0f;
            p.compK1            = 0.20f;
            p.compK2            = 0.055f;
            p.limitK1           = 0.95f;
            p.limitK2           = 0.45f;
            p.attackMinMs       = 1.0f;
            p.attackMaxMs       = 50.0f;
            p.recoveryMinMs     = 100.0f;
            p.recoveryMaxMs     = 3000.0f;
            p.attackScale       = 1.45f;
            p.releaseScale      = 0.72f;
            p.baseAutoWeight    = 0.0f;

            p.scLowShelfHz      = 180.0f;
            p.scLowShelfGainDb  = 0.0f;
            p.scHighShelfHz     = 4500.0f;
            p.scHighShelfGainDb = 0.0f;

            p.analogStageActive = false;
            p.hasLinearContour  = false;
            p.evenDrive         = 0.0f;
            p.oddDrive          = 0.0f;
            return p;
        }

        case MuModelId::Mastering_Tube:
        case MuModelId::NumModels:
        default:
        {
            // Reference: NI Vari Comp (Manley-style: gentle 1.88:1 Comp, lush 53.9 ms atk / 296 ms rel,
            // THD 0.683% pure Class-A Even H2 -43.6 / H3 -73.4, 30 Hz -0.87 dB, Ph100 +12.2 deg)
            MuModelProfile p;
            p.name              = "Mastering Tube";
            p.caption           = "Lush 6386 Tube  |  Even-Harmonic Glue  |  Slow Attack 25-70 ms";
            p.feedbackBlend     = 1.0f;
            p.rmsStage1Ms       = 9.0f;
            p.rmsStage2Ms       = 4.5f;
            p.maxReductionDb    = 28.0f;
            p.compK1            = 0.14f;
            p.compK2            = 0.052f;
            p.limitK1           = 0.88f;
            p.limitK2           = 0.44f;
            p.attackMinMs       = 25.0f;
            p.attackMaxMs       = 70.0f;
            p.recoveryMinMs     = 200.0f;
            p.recoveryMaxMs     = 4000.0f;
            p.attackScale       = 2.35f;
            p.releaseScale      = 0.98f;
            p.baseAutoWeight    = 0.16f;
            p.baseSlowTailMs    = 1200.0f;
            p.baseBuildMs       = 220.0f;

            p.scLowShelfHz      = 120.0f;
            p.scLowShelfGainDb  = -1.55f;  // compensates linear 30 Hz rolloff -> 50Hz -6.0 vs 1kHz -6.2 (Tilt -0.2 dB)
            p.scHighShelfHz     = 4500.0f;
            p.scHighShelfGainDb = 0.0f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 26.5f;   // +12.2 deg @ 100 Hz
            p.lowShelfHz        = 45.0f;
            p.lowShelfGainDb    = 1.25f;   // shapes 30 Hz to -0.87 dB while preserving +12.2 deg @ 100 Hz
            p.highShelfHz       = 7000.0f;
            p.highShelfGainDb   = -0.11f;  // -0.12 dB @ 10 kHz, -0.09 dB @ 18 kHz
            p.highShelfSlope    = 0.707f;
            p.hfLpfHz           = 0.0f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~2.5-3.5 dB (pure Class-A Even tube)
            p.harmAmp = {
                6.98e-3f,  // H2:  -43.6 dBc
                2.55e-4f,  // H3:  -73.4 dBc
                1.58e-3f,  // H4:  -56.8 dBc
                1.42e-4f,  // H5:  -77.2 dBc
                5.95e-4f,  // H6:  -65.2 dBc
                1.32e-4f,  // H7:  -78.4 dBc
                3.15e-4f,  // H8:  -71.2 dBc
                1.00e-4f,  // H9:  -81.4 dBc
                2.05e-4f,  // H10: -75.7 dBc
                5.30e-5f,  // H11: -87.7 dBc
                1.82e-4f,  // H12: -77.3 dBc
                5.00e-5f,  // H13: -88.7 dBc
                1.38e-4f,  // H14: -80.3 dBc
                2.55e-5f,  // H15: -95.0 dBc
                1.14e-4f,  // H16: -82.2 dBc
                4.20e-5f,  // H17: -90.7 dBc
                7.80e-5f,  // H18: -85.1 dBc
                2.25e-5f,  // H19: -95.1 dBc
                5.20e-5f   // H20: -87.7 dBc
            };
            return p;
        }
    }
}

inline float attackNormToMs (const MuModelProfile& p, float norm01) noexcept
{
    const float n = std::clamp (norm01, 0.0f, 1.0f);
    return p.attackMinMs * std::pow (p.attackMaxMs / p.attackMinMs, n);
}

inline float attackMsToNorm (const MuModelProfile& p, float ms) noexcept
{
    const float clamped = std::clamp (ms, p.attackMinMs, p.attackMaxMs);
    const float denom   = std::log (p.attackMaxMs / p.attackMinMs);
    return (denom > 1.0e-6f) ? std::clamp (std::log (clamped / p.attackMinMs) / denom, 0.0f, 1.0f) : 0.0f;
}

inline float recoveryNormToMs (const MuModelProfile& p, float norm01) noexcept
{
    const float n = std::clamp (norm01, 0.0f, 1.0f);
    return p.recoveryMinMs * std::pow (p.recoveryMaxMs / p.recoveryMinMs, n);
}

inline float recoveryMsToNorm (const MuModelProfile& p, float ms) noexcept
{
    const float clamped = std::clamp (ms, p.recoveryMinMs, p.recoveryMaxMs);
    const float denom   = std::log (p.recoveryMaxMs / p.recoveryMinMs);
    return (denom > 1.0e-6f) ? std::clamp (std::log (clamped / p.recoveryMinMs) / denom, 0.0f, 1.0f) : 0.0f;
}

inline juce::StringArray getMuModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (MuModelId::NumModels); ++i)
        names.add (getMuModelProfile (static_cast<MuModelId> (i)).name);
    return names;
}

} // namespace complab::mu
