/*
  ==============================================================================

    CompLab PWM
    Source/DSP/PwmModel.h

    Pulse-Width-Modulation (PWM) compressor model profiles:
    - Pye 4060    (1966 British broadcast/studio legend: 100% feedback PWM,
                   warm H2-dominant iron stage THD 0.17%, authentic 1966 LC PWM
                   reconstruction filter + transformer contour)
    - STC-8 Bus   (Crane Song style mastering PWM: hybrid feedback/feedforward,
                   open top end +0.20 dB glassy air sheen, subtle 0.045% THD)
    - Modern PWM  (Pure feedforward surgical PWM, 0.05 ms attack, 0.000% THD)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

namespace complab::pwm
{

enum class PwmModelId : int
{
    Pye_4060   = 0,
    STC8_Bus   = 1,
    Modern_PWM = 2,
    NumModels
};

struct PwmModelProfile
{
    const char* name          = "Pye 4060";
    const char* caption       = "1966 British PWM  |  Feedback Pye Iron  |  LC Reconstruction Filter";

    // Topology: 1.0 = pure feedback (Pye 4060), 0.5 = hybrid (STC-8), 0.0 = feedforward (Modern)
    float feedbackBlend       = 1.0f;
    float blackmerRmsMs       = 35.0f; // Zero 50 Hz ripple & zero 2*f0 H3 bleed
    float kneeDb              = 4.5f;
    float maxReductionDb      = 36.0f;

    // Feedback-compensated Attack & Decay scaling
    float attackScale         = 3.0f;
    float decayScale          = 0.62f;

    // Dual-stage Auto-Decay constants
    float autoFastDecayMs     = 65.0f;
    float autoSlowDecayMs     = 950.0f;
    float autoBuildMs         = 150.0f;
    float autoMemoryWeight    = 0.44f;

    // Dedicated 64-bit analog stage (LC reconstruction filter / air shelf + Chebyshev H2..H20)
    bool  analogStageActive   = true;
    bool  hasLinearContour    = true;
    float lowHpf2Hz           = 23.5f;  // 2nd-order transformer HPF (<= 0 = off)
    float lowHpf2Q            = 0.72f;
    float lcLpf2Hz            = 14800.0f; // 2nd-order PWM LC reconstruction LPF (<= 0 = off)
    float lcLpf2Q             = 1.02f;
    float airShelfHz          = 14000.0f;
    float airShelfGainDb      = 0.0f;
    float airShelfSlope       = 0.707f;

    float evenDrive           = 1.0f;
    float oddDrive            = 1.0f;
    std::array<float, 19> harmAmp {};   // Exact Chebyshev amplitudes for H2..H20
};

inline PwmModelProfile getPwmModelProfile (PwmModelId id) noexcept
{
    switch (id)
    {
        case PwmModelId::STC8_Bus:
        {
            // Crane Song STC-8 style mastering PWM: hybrid 50% feedback, open air sheen, subtle Class-A THD
            PwmModelProfile p;
            p.name              = "STC-8 Bus";
            p.caption           = "Hybrid Mastering PWM  |  Glassy Precision  |  Silky Knee";
            p.feedbackBlend     = 0.5f;
            p.blackmerRmsMs     = 38.0f;
            p.kneeDb            = 6.5f;
            p.maxReductionDb    = 36.0f;
            p.attackScale       = 1.50f;
            p.decayScale        = 1.00f;
            p.autoFastDecayMs   = 80.0f;
            p.autoSlowDecayMs   = 1100.0f;
            p.autoBuildMs       = 170.0f;
            p.autoMemoryWeight  = 0.40f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpf2Hz         = 0.0f;
            p.lowHpf2Q          = 0.707f;
            p.lcLpf2Hz          = 0.0f;
            p.lcLpf2Q           = 0.707f;
            p.airShelfHz        = 14000.0f;
            p.airShelfGainDb    = 0.22f;    // Subtle glassy mastering sheen (+0.20 dB @ 18 kHz)
            p.airShelfSlope     = 0.707f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // Subtle Class-A mastering sheen (~0.045% THD, H2 -68 / H3 -76, clean above H7)
            p.harmAmp = {
                4.00e-4f,  // H2: -68.0 dBc
                1.60e-4f,  // H3: -76.0 dBc
                2.50e-5f,  // H4: -92.0 dBc
                3.50e-5f,  // H5: -89.0 dBc
                6.00e-6f,  // H6: -104.0 dBc
                1.20e-5f,  // H7: -98.0 dBc
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
            };
            return p;
        }

        case PwmModelId::Modern_PWM:
        {
            // Pure feedforward surgical PWM: 0.05 ms attack, 0.000% THD, 0.000 dB linear
            PwmModelProfile p;
            p.name              = "Modern PWM";
            p.caption           = "Pure Feedforward PWM  |  0.05 ms Surgical  |  Transparent";
            p.feedbackBlend     = 0.0f;
            p.blackmerRmsMs     = 40.0f;
            p.kneeDb            = 3.5f;
            p.maxReductionDb    = 40.0f;
            p.attackScale       = 1.0f;
            p.decayScale        = 1.0f;
            p.autoFastDecayMs   = 60.0f;
            p.autoSlowDecayMs   = 700.0f;
            p.autoBuildMs       = 140.0f;
            p.autoMemoryWeight  = 0.34f;

            p.analogStageActive = false;
            p.hasLinearContour  = false;
            p.evenDrive         = 0.0f;
            p.oddDrive          = 0.0f;
            return p;
        }

        case PwmModelId::Pye_4060:
        case PwmModelId::NumModels:
        default:
        {
            // Reference: Waves Kramer PIE / Pye 4060 (2.9:1 @ 3:1, 3.85 ms atk, 157 ms rel @ 400 ms,
            // THD 0.172% H2 -55.5 / H3 -69.7 / H5 -76.0 / H7 -81.1 / H9 -86.3,
            // 1966 LC reconstruction filter: 30Hz -1.37 dB, 10kHz +0.42 dB, 18kHz -6.54 dB)
            PwmModelProfile p;
            p.name              = "Pye 4060";
            p.caption           = "1966 British PWM  |  Feedback Pye Iron  |  LC Reconstruction Filter";
            p.feedbackBlend     = 1.0f;
            p.blackmerRmsMs     = 35.0f;
            p.kneeDb            = 4.5f;
            p.maxReductionDb    = 36.0f;
            p.attackScale       = 3.85f;
            p.decayScale        = 0.53f;
            p.autoFastDecayMs   = 65.0f;
            p.autoSlowDecayMs   = 950.0f;
            p.autoBuildMs       = 150.0f;
            p.autoMemoryWeight  = 0.44f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpf2Hz         = 23.4f;    // -1.37 dB @ 30 Hz, -0.20 dB @ 50 Hz (zero bass bump)
            p.lowHpf2Q          = 0.707f;
            p.lcLpf2Hz          = 15550.0f; // +0.42 dB @ 10 kHz, -6.54 dB @ 18 kHz (1966 LC PWM filter)
            p.lcLpf2Q           = 0.855f;
            p.airShelfHz        = 14000.0f;
            p.airShelfGainDb    = 0.0f;
            p.airShelfSlope     = 0.707f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~5.5 dB (warm H2-dominant Pye iron)
            p.harmAmp = {
                1.67e-3f,  // H2:  -55.5 dBc
                3.48e-4f,  // H3:  -69.7 dBc
                1.78e-5f,  // H4:  -95.0 dBc
                1.75e-4f,  // H5:  -76.0 dBc
                2.82e-6f,  // H6:  -111.1 dBc
                9.75e-5f,  // H7:  -81.1 dBc
                0.0f,      // H8:  -120.0 dBc
                5.35e-5f,  // H9:  -86.3 dBc
                0.0f,      // H10: -120.0 dBc
                2.58e-5f,  // H11: -92.6 dBc
                0.0f,      // H12: -120.0 dBc
                9.35e-6f,  // H13: -101.7 dBc
                0.0f,      // H14: -120.0 dBc
                1.75e-6f,  // H15: -119.6 dBc
                0.0f,      // H16: -120.0 dBc
                2.72e-6f,  // H17: -112.5 dBc
                0.0f,      // H18: -120.0 dBc
                1.48e-6f,  // H19: -117.2 dBc
                0.0f       // H20: -120.0 dBc
            };
            return p;
        }
    }
}

inline juce::StringArray getPwmModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (PwmModelId::NumModels); ++i)
        names.add (getPwmModelProfile (static_cast<PwmModelId> (i)).name);
    return names;
}

} // namespace complab::pwm
