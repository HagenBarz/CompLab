/*
  ==============================================================================

    CompLab Zener
    Source/DSP/ZenerModel.h

    Authentic EMI TG12413 / Chandler Zener Diode-Bridge Limiter topology:
    - TG12413     (1969 Abbey Road TG12345/TG12413 limiter: symmetrical odd-dominant
                   Zener bridge THD ~0.05%, 2.1:1 Comp / 20:1 Limit / THD color,
                   subtle Abbey Road -0.58 dB @ 30 Hz / +0.31 dB @ 18 kHz contour)
    - Zener Hot   (Pushed studio modded Chandler Zener: richer ~0.28% grit & tighter knee)
    - Zener Clean (Identical TG12413 dynamics & 6-step recovery, 0.000% THD clean stage)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

namespace complab::zener
{

enum class ZenerModelId : int
{
    TG12413     = 0,
    Zener_Hot   = 1,
    Zener_Clean = 2,
    NumModels
};

enum class ZenerMode : int
{
    Comp  = 0, // ~2.1:1 classic British diode-bridge punch
    Limit = 1, // ~20:1 aggressive Zener limiting
    Thd   = 2  // Gain reduction bypassed - pure Zener + transformer color stage!
};

struct ZenerModelProfile
{
    const char* name           = "TG12413";
    float       blackmerRmsMs  = 34.0f; // Zero 50 Hz tilt & zero 2*f0 ripple, fast transient lock
    float       fixedThreshDb  = -16.0f;
    float       compRatio      = 2.10f;
    float       limitRatio     = 20.0f;
    float       compKneeDb     = 22.0f;
    float       limitKneeDb    = 1.5f;
    float       maxReductionDb = 36.0f;

    // Feedback-loop time compensation (at 8 ms Attack -> ~4.9 ms, at Rec 3 250 ms -> ~257 ms)
    float       attackScale    = 0.96f;
    float       releaseScale   = 1.28f;

    // Dedicated 64-bit analog stage (Abbey Road TG contour + Chebyshev H2..H20)
    bool        analogStageActive = true;
    bool        hasLinearContour  = true;
    float       lowHpfHz          = 10.5f;
    float       highShelfHz       = 10500.0f;
    float       highShelfGainDb   = 0.34f;
    float       highShelfSlope    = 0.707f;

    float       evenDrive         = 1.0f;
    float       oddDrive          = 1.0f;
    float       thdModeBoost      = 2.6f;  // Extra harmonic drive when in pure THD mode
    std::array<float, 19> harmAmp {};      // Exact Chebyshev amplitudes for H2..H20
};

// Classic 6 stepped EMI TG12413 Recovery speeds (ms)
inline constexpr std::array<float, 6> kZenerRecoveryMs = {
    50.0f,   // 1: Ultra-fast aggressive drum crush
    120.0f,  // 2: Punchy rock drums / guitars
    250.0f,  // 3: Classic Abbey Road snare / room (~257 ms closed-loop)
    500.0f,  // 4: Smooth vocal / bus glue
    1200.0f, // 5: Thick sustain
    2500.0f  // 6: Slow leveling
};

inline ZenerModelProfile getZenerModelProfile (ZenerModelId id) noexcept
{
    switch (id)
    {
        case ZenerModelId::Zener_Hot:
        {
            // Pushed Chandler / modded TG Zener with drive (~0.28% THD in Comp, ~0.55% in THD mode)
            ZenerModelProfile p;
            p.name              = "Zener Hot";
            p.blackmerRmsMs     = 32.0f;
            p.fixedThreshDb     = -15.0f;
            p.compRatio         = 2.40f;
            p.limitRatio        = 24.0f;
            p.compKneeDb        = 14.0f;
            p.limitKneeDb       = 1.0f;
            p.attackScale       = 0.92f;
            p.releaseScale      = 1.30f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 10.5f;
            p.highShelfHz       = 10500.0f;
            p.highShelfGainDb   = 0.34f;
            p.highShelfSlope    = 0.707f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            p.thdModeBoost      = 2.0f;
            p.harmAmp = {
                1.58e-3f,  // H2:  -56.0 dBc
                2.38e-3f,  // H3:  -52.5 dBc
                2.55e-4f,  // H4:  -72.0 dBc
                5.65e-4f,  // H5:  -65.0 dBc
                5.60e-5f,  // H6:  -85.0 dBc
                2.15e-4f,  // H7:  -74.0 dBc
                2.00e-5f,  // H8:  -94.0 dBc
                8.80e-5f,  // H9:  -82.0 dBc
                8.00e-6f,  // H10: -102.0 dBc
                4.50e-5f,  // H11: -88.0 dBc
                4.00e-6f,  // H12: -108.0 dBc
                2.20e-5f,  // H13: -94.0 dBc
                0.0f,
                1.10e-5f,  // H15: -100.0 dBc
                0.0f,
                5.50e-6f,  // H17: -106.0 dBc
                0.0f,
                2.80e-6f,  // H19: -112.0 dBc
                0.0f
            };
            return p;
        }

        case ZenerModelId::Zener_Clean:
        {
            // Identical TG12413 dynamics & 6-step recovery, completely clean linear & harmonic path
            ZenerModelProfile p;
            p.name              = "Zener Clean";
            p.blackmerRmsMs     = 34.0f;
            p.fixedThreshDb     = -16.0f;
            p.compRatio         = 2.10f;
            p.limitRatio        = 20.0f;
            p.compKneeDb        = 22.0f;
            p.limitKneeDb       = 1.5f;
            p.attackScale       = 0.96f;
            p.releaseScale      = 1.28f;

            p.analogStageActive = false;
            p.hasLinearContour  = false;
            p.evenDrive         = 0.0f;
            p.oddDrive          = 0.0f;
            p.thdModeBoost      = 1.0f;
            return p;
        }

        case ZenerModelId::TG12413:
        case ZenerModelId::NumModels:
        default:
        {
            // Reference: Waves EMI TG12345 / TG12413 (2.10:1 Comp, 4.90 ms atk, 257 ms Rec 3,
            // symmetrical odd-dominant Zener bridge THD 0.050% H3 -66.5 / H5 -78.8 / H2 -79.9,
            // Abbey Road linear contour: 30Hz -0.58 dB, 10kHz +0.19 dB, 18kHz +0.31 dB)
            ZenerModelProfile p;
            p.name              = "TG12413";
            p.blackmerRmsMs     = 34.0f;
            p.fixedThreshDb     = -16.0f;
            p.compRatio         = 2.10f;
            p.limitRatio        = 20.0f;
            p.compKneeDb        = 22.0f;
            p.limitKneeDb       = 1.5f;
            p.attackScale       = 0.96f;
            p.releaseScale      = 1.28f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 10.5f;   // -0.55 dB @ 30 Hz
            p.highShelfHz       = 10500.0f;
            p.highShelfGainDb   = 0.34f;   // +0.19 dB @ 10 kHz, +0.31 dB @ 18 kHz
            p.highShelfSlope    = 0.707f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            p.thdModeBoost      = 2.6f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, Comp mode (~5-11 dB GR)
            p.harmAmp = {
                1.05e-4f,  // H2:  -79.9 dBc
                4.92e-4f,  // H3:  -66.5 dBc
                3.18e-5f,  // H4:  -90.3 dBc
                1.20e-4f,  // H5:  -78.8 dBc
                5.40e-6f,  // H6:  -106.0 dBc
                3.92e-5f,  // H7:  -89.0 dBc
                3.10e-6f,  // H8:  -111.5 dBc
                1.00e-5f,  // H9:  -101.6 dBc
                4.10e-6f,  // H10: -109.7 dBc
                1.14e-5f,  // H11: -101.1 dBc
                2.60e-6f,  // H12: -114.1 dBc
                7.20e-6f,  // H13: -105.9 dBc
                0.0f,      // H14: -120.0 dBc
                2.95e-6f,  // H15: -113.9 dBc
                1.95e-6f,  // H16: -117.6 dBc
                3.35e-6f,  // H17: -112.8 dBc
                0.0f,      // H18: -120.0 dBc
                1.80e-6f,  // H19: -118.3 dBc
                0.0f       // H20: -120.0 dBc
            };
            return p;
        }
    }
}

inline juce::StringArray getZenerModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (ZenerModelId::NumModels); ++i)
        names.add (getZenerModelProfile (static_cast<ZenerModelId> (i)).name);
    return names;
}

} // namespace complab::zener
