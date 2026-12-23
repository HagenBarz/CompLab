/*
  ==============================================================================

    CompLab Opto
    Source/DSP/OptoModel.h

    Data-driven Opto compressor model profiles:
    - LA-2A Tube [1]  (Classic T4B + tube stage [1]: silky 177 ms release, H2-dominant)
    - LA-2A Tube [2]  (Classic T4B + tube stage [2]: tighter 6.4:1, fast 64 ms release, H3-dominant)
    - LA-3A Solid     (Solid-state T4B: ultra-clean 0.017% THD, forward presence/air contour)
    - Modern Opto     (Transparent feedforward LED optical: < 0.0005% THD, 0.000 dB linear)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

namespace complab::opto
{

enum class OptoModelId : int
{
    VintageTube1 = 0, // Classic LA-2A / T4B tube [1] (silky CLA-2A voice)
    VintageTube2 = 1, // Classic LA-2A / T4B tube [2] (tight NI VC 2A voice)
    SolidState   = 2, // LA-3A / T4B solid-state (forward CLA-3A voice)
    ModernClean  = 3, // Transparent modern feedforward optical circuit
    NumModels
};

struct OptoModelProfile
{
    const char* name        = "LA-2A Tube [1]";
    const char* shortLabel  = "Vintage Tube [1]";
    const char* caption     = "T4B Optical  |  Tube Stage [1]  |  Silky Release";

    // Topology: 1.0 = pure feedback (classic LA-2A/3A), 0.0 = pure feedforward
    float feedbackBlend     = 1.0f;

    // Two-stage symmetric True-RMS EL-panel detector + CdS ballistics
    float rmsStage1Ms       = 6.5f;    // Primary EL panel excitation smoother
    float rmsStage2Ms       = 3.5f;    // 2nd-pole ripple rejection (zero 2*f0 H3 bleed)
    float attackMs          = 36.0f;   // Open-loop CdS attack time constant
    float attackSpeedup     = 0.35f;   // Level-dependent attack acceleration [0..0.7]
    float fastReleaseMs     = 145.0f;  // Stage-1 CdS release
    float slowReleaseMs     = 900.0f;  // Stage-2 slow CdS memory decay
    float memoryBuildMs     = 260.0f;  // Time constant for CdS memory buildup
    float memoryWeight      = 0.40f;   // Portion of GR held by slow memory stage [0..0.75]

    // Transfer curve
    float compRatio         = 4.1f;    // Effective ratio in Comp mode
    float limitRatio        = 14.0f;   // Effective ratio in Limit mode
    float kneeDb            = 6.5f;    // Soft knee width in dB
    float maxReductionDb    = 32.0f;   // Physical cell attenuation ceiling

    // Internal sidechain contour (EL panel HF capacitance + interstage coupling)
    float scLowShelfHz      = 220.0f;
    float scLowShelfGainDb  = 0.0f;    // Positive = more bass GR, negative = SC bass rolloff
    float scHighShelfHz     = 4500.0f;
    float scHighShelfGainDb = 0.0f;    // Positive = T4B EL-panel HF sensitivity
    float emphasisShelfHz   = 1800.0f; // User R37 Emphasis corner frequency

    // Dedicated analog stage (64-bit double linear contour + Chebyshev H2..H20)
    bool  analogStageActive = true;
    bool  hasLinearContour  = false;
    float lowHpfHz          = 0.0f;    // 1st-order coupling HPF (<= 0 = off)
    float lowShelfHz        = 45.0f;
    float lowShelfGainDb    = 0.0f;
    float midPeakHz         = 10000.0f;
    float midPeakGainDb     = 0.0f;
    float midPeakQ          = 0.7f;
    float highShelfHz       = 14000.0f;
    float highShelfGainDb   = 0.0f;
    float highShelfSlope    = 0.707f;

    float evenDrive         = 0.0f;
    float oddDrive          = 0.0f;
    std::array<float, 19> harmAmp {};  // Exact Chebyshev amplitudes for H2..H20
};

inline OptoModelProfile getOptoModelProfile (OptoModelId id) noexcept
{
    switch (id)
    {
        case OptoModelId::VintageTube1:
        {
            // Reference: Waves CLA-2A (4.05:1 Comp, 11.4 ms atk, 177 ms rel,
            // THD 0.219% H2 -54.1 / H3 -60.8, silky -0.64 dB @ 10 kHz, T4B HF SC)
            OptoModelProfile p;
            p.name              = "LA-2A Tube [1]";
            p.shortLabel        = "Vintage Tube [1]";
            p.caption           = "T4B Optical  |  Tube Stage [1]  |  Silky Release";
            p.feedbackBlend     = 1.0f;
            p.rmsStage1Ms       = 4.5f;
            p.rmsStage2Ms       = 2.5f;
            p.attackMs          = 31.5f;
            p.attackSpeedup     = 0.35f;
            p.fastReleaseMs     = 162.0f;
            p.slowReleaseMs     = 950.0f;
            p.memoryBuildMs     = 260.0f;
            p.memoryWeight      = 0.44f;
            p.compRatio         = 4.45f;
            p.limitRatio        = 14.0f;
            p.kneeDb            = 4.0f;
            p.maxReductionDb    = 32.0f;

            p.scLowShelfHz      = 260.0f;
            p.scLowShelfGainDb  = 2.2f;    // 50Hz -7.9, 200Hz -7.3 vs 1kHz -6.2
            p.scHighShelfHz     = 5200.0f;
            p.scHighShelfGainDb = 7.8f;    // 8kHz ~-11.2 dB (+5 dB EL-panel HF grab)
            p.emphasisShelfHz   = 1800.0f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 5.5f;    // +2.4 deg @ 100 Hz
            p.lowShelfHz        = 55.0f;
            p.lowShelfGainDb    = 0.16f;   // 30 Hz -> +0.02 dB
            p.midPeakHz         = 10000.0f;
            p.midPeakGainDb     = -0.24f;  // subtle dip @ 10 kHz (-0.64 dB)
            p.midPeakQ          = 0.90f;
            p.highShelfHz       = 7800.0f;
            p.highShelfGainDb   = -0.58f;  // -0.64 dB @ 10 kHz, -0.56 dB @ 18 kHz, -1.6 deg @ 10 kHz
            p.highShelfSlope    = 0.707f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~5.0 dB
            p.harmAmp = {
                1.98e-3f,  // H2:  -54.1 dBc
                9.12e-4f,  // H3:  -60.8 dBc
                1.03e-4f,  // H4:  -79.9 dBc
                2.28e-4f,  // H5:  -73.1 dBc
                1.95e-5f,  // H6:  -94.8 dBc
                7.60e-5f,  // H7:  -83.2 dBc
                6.40e-6f,  // H8:  -105.1 dBc
                4.35e-5f,  // H9:  -88.7 dBc
                2.70e-6f,  // H10: -113.3 dBc
                2.40e-5f,  // H11: -94.5 dBc
                1.40e-6f,  // H12: -119.6 dBc
                1.55e-5f,  // H13: -99.0 dBc
                0.0f,      // H14: -120.0 dBc
                1.05e-5f,  // H15: -102.6 dBc
                0.0f,      // H16: -120.0 dBc
                7.80e-6f,  // H17: -104.4 dBc
                0.0f,      // H18: -120.0 dBc
                4.30e-6f,  // H19: -108.3 dBc
                0.0f       // H20: -120.0 dBc
            };
            return p;
        }

        case OptoModelId::VintageTube2:
        {
            // Reference: NI VC 2A (6.45:1 Comp, 14.4 ms atk, 64.1 ms rel,
            // THD 0.157% H3 -57.3 > H2 -62.6, 0.00 dB linear, bass-preserving SC HPF)
            OptoModelProfile p;
            p.name              = "LA-2A Tube [2]";
            p.shortLabel        = "Vintage Tube [2]";
            p.caption           = "T4B Optical  |  Tube Stage [2]  |  Tight & Fast";
            p.feedbackBlend     = 1.0f;
            p.rmsStage1Ms       = 5.0f;
            p.rmsStage2Ms       = 2.8f;
            p.attackMs          = 69.0f;
            p.attackSpeedup     = 0.30f;
            p.fastReleaseMs     = 66.0f;
            p.slowReleaseMs     = 440.0f;
            p.memoryBuildMs     = 220.0f;
            p.memoryWeight      = 0.30f;
            p.compRatio         = 7.0f;
            p.limitRatio        = 20.0f;
            p.kneeDb            = 3.0f;
            p.maxReductionDb    = 34.0f;

            p.scLowShelfHz      = 180.0f;
            p.scLowShelfGainDb  = -5.4f;   // 50Hz ~-2.6, 200Hz ~-4.9 vs 1kHz -6.3
            p.scHighShelfHz     = 4500.0f;
            p.scHighShelfGainDb = 0.85f;   // 8kHz ~-6.9 dB
            p.emphasisShelfHz   = 1800.0f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 6.4f;    // +2.9 deg @ 100 Hz
            p.lowShelfHz        = 55.0f;
            p.lowShelfGainDb    = 0.21f;   // flat 30 Hz (-0.01 dB), 0.00 dB @ 10k/18k
            p.midPeakHz         = 10000.0f;
            p.midPeakGainDb     = 0.0f;
            p.midPeakQ          = 0.7f;
            p.highShelfHz       = 18000.0f;
            p.highShelfGainDb   = 0.0f;
            p.highShelfSlope    = 0.707f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~5.5 dB (clean, zero spur)
            p.harmAmp = {
                7.45e-4f,  // H2:  -62.6 dBc
                1.37e-3f,  // H3:  -57.3 dBc
                1.53e-4f,  // H4:  -76.5 dBc
                1.08e-4f,  // H5:  -79.7 dBc
                3.05e-5f,  // H6:  -91.0 dBc
                6.20e-5f,  // H7:  -85.1 dBc
                2.88e-5f,  // H8:  -92.0 dBc
                3.65e-5f,  // H9:  -90.3 dBc
                2.55e-5f,  // H10: -93.7 dBc
                1.55e-5f,  // H11: -98.4 dBc
                2.70e-6f,  // H12: -113.8 dBc
                8.50e-6f,  // H13: -104.3 dBc
                3.10e-6f,  // H14: -112.9 dBc
                7.40e-6f,  // H15: -105.6 dBc
                8.60e-6f,  // H16: -103.8 dBc
                8.00e-6f,  // H17: -104.2 dBc
                1.18e-5f,  // H18: -100.4 dBc
                0.0f,      // H19: -120.0 dBc
                0.0f       // H20: -120.0 dBc
            };
            return p;
        }

        case OptoModelId::SolidState:
        {
            // Reference: Waves CLA-3A (4.45:1 Comp, 17.6 ms atk, 101.6 ms rel,
            // ultra-clean solid-state THD 0.0172% H3 -75.4 / H2 -98.7,
            // signature LA-3A contour: 30Hz -0.53 dB, 10kHz +0.46 dB, 18kHz +1.32 dB)
            OptoModelProfile p;
            p.name              = "LA-3A Solid";
            p.shortLabel        = "Solid-State";
            p.caption           = "T4B Optical  |  Solid-State  |  Forward Presence";
            p.feedbackBlend     = 1.0f;
            p.rmsStage1Ms       = 5.5f;
            p.rmsStage2Ms       = 3.0f;
            p.attackMs          = 70.0f;
            p.attackSpeedup     = 0.30f;
            p.fastReleaseMs     = 106.0f;
            p.slowReleaseMs     = 600.0f;
            p.memoryBuildMs     = 220.0f;
            p.memoryWeight      = 0.34f;
            p.compRatio         = 4.9f;
            p.limitRatio        = 16.0f;
            p.kneeDb            = 3.6f;
            p.maxReductionDb    = 32.0f;

            p.scLowShelfHz      = 320.0f;
            p.scLowShelfGainDb  = 1.9f;    // 50Hz -7.7, 200Hz -7.6 vs 1kHz -6.4
            p.scHighShelfHz     = 5200.0f;
            p.scHighShelfGainDb = 8.4f;    // 8kHz ~-11.5 dB (+5.1 dB EL-panel HF grab)
            p.emphasisShelfHz   = 2200.0f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 22.0f;   // +9.6 deg @ 100 Hz
            p.lowShelfHz        = 48.0f;
            p.lowShelfGainDb    = 1.15f;   // shapes 30 Hz to -0.53 dB while keeping +9.6 deg @ 100 Hz
            p.midPeakHz         = 10000.0f;
            p.midPeakGainDb     = 0.0f;
            p.midPeakQ          = 0.7f;
            p.highShelfHz       = 12500.0f;
            p.highShelfGainDb   = 1.50f;   // +0.46 dB @ 10 kHz, +1.32 dB @ 18 kHz, +5.2 deg @ 10 kHz
            p.highShelfSlope    = 0.65f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~4.5 dB
            p.harmAmp = {
                1.18e-5f,  // H2:  -98.7 dBc
                1.71e-4f,  // H3:  -75.4 dBc
                0.0f,      // H4:  -120.0 dBc
                1.85e-5f,  // H5:  -95.0 dBc
                0.0f,      // H6:  -120.0 dBc
                5.15e-6f,  // H7:  -106.6 dBc
                0.0f,      // H8:  -120.0 dBc
                7.20e-6f,  // H9:  -104.3 dBc
                0.0f,      // H10: -120.0 dBc
                1.60e-6f,  // H11: -118.0 dBc
                0.0f,      // H12: -120.0 dBc
                2.20e-6f,  // H13: -116.0 dBc
                0.0f,      // H14: -120.0 dBc
                2.25e-6f,  // H15: -115.9 dBc
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f
            };
            return p;
        }

        case OptoModelId::ModernClean:
        {
            // Ultra-transparent modern optical leveler (< 0.0005% THD, 0.000 dB linear)
            OptoModelProfile p;
            p.name              = "Modern Opto";
            p.shortLabel        = "Modern Clean";
            p.caption           = "LED Optical  |  Feedforward  |  Transparent";
            p.feedbackBlend     = 0.0f;
            p.rmsStage1Ms       = 8.5f;
            p.rmsStage2Ms       = 4.2f;
            p.attackMs          = 2.2f;
            p.attackSpeedup     = 0.25f;
            p.fastReleaseMs     = 72.0f;
            p.slowReleaseMs     = 280.0f;
            p.memoryBuildMs     = 160.0f;
            p.memoryWeight      = 0.16f;
            p.compRatio         = 3.5f;
            p.limitRatio        = 12.0f;
            p.kneeDb            = 6.0f;
            p.maxReductionDb    = 36.0f;

            p.scLowShelfHz      = 220.0f;
            p.scLowShelfGainDb  = 0.0f;
            p.scHighShelfHz     = 4500.0f;
            p.scHighShelfGainDb = 0.0f;
            p.emphasisShelfHz   = 2500.0f;

            p.analogStageActive = false;
            p.hasLinearContour  = false;
            p.evenDrive         = 0.0f;
            p.oddDrive          = 0.0f;
            return p;
        }

        case OptoModelId::NumModels:
        default:
            return getOptoModelProfile (OptoModelId::VintageTube1);
    }
}

inline juce::StringArray getOptoModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (OptoModelId::NumModels); ++i)
        names.add (getOptoModelProfile (static_cast<OptoModelId> (i)).name);
    return names;
}

} // namespace complab::opto
