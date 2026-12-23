/*
  ==============================================================================

    CompLab 160
    Source/DSP/Dbx160Model.h

    Dedicated 3-knob Feedforward True-RMS VCA profiles sharing the exact
    160-series signal flow (Threshold, Compression 1:1..INF:1, Output Gain,
    Hard / OverEasy knee, program-adaptive timing):
    - 160 VU [1]  (1976 discrete VCA [1]: warm H2/H3, clean above H10, subtle contour)
    - 160 VU [2]  (1976 discrete VCA [2]: punchy H2..H19 odd tail, 0.00 dB linear)
    - 160A / X    (80s/90s THAT-2150 VCA workhorse: tighter grab, OverEasy knee)
    - Modern RMS  (Ultra-clean, transparent program-adaptive True-RMS VCA)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

namespace complab::dbx160
{

enum class Dbx160ModelId : int
{
    VU_160_1   = 0,
    VU_160_2   = 1,
    AX_160     = 2,
    Modern_RMS = 3,
    NumModels
};

struct Dbx160ModelProfile
{
    const char* name         = "160 VU [1]";
    const char* caption      = "1976 True-RMS  |  Warm Discrete VCA [1]  |  120 dB/s Release";

    // Two-stage symmetric True-RMS power detector + VCA envelope
    float rmsStage1Ms        = 24.0f;  // Primary dbx-208 RMS timing integrator
    float rmsStage2Ms        = 4.5f;   // 2nd-pole ripple rejection (zero 50 Hz tilt)
    float vcaAttackMs        = 3.0f;   // VCA control-port attack smoothing
    float releaseRateDbPerS  = 118.0f; // Authentic linear dB/s release (~56.6 ms @ 9 dB GR)
    float releaseSmoothMs    = 4.0f;   // Soft-landing smoothing near target GR

    float hardKneeDb         = 0.5f;
    float overEasyKneeDb     = 11.0f;
    float maxReductionDb     = 40.0f;

    // Internal dbx RMS detector coupling filters (0.0f = disabled / flat)
    float internalScHpfHz    = 22.0f;
    float internalScLpfHz    = 0.0f;

    // Dedicated analog stage (64-bit double linear contour + Chebyshev H2..H20)
    bool  analogStageActive  = true;
    bool  hasLinearContour   = false;
    float lowHpfHz           = 0.0f;   // 1st-order coupling HPF (Hz, <= 0 = off)
    float peakHz             = 9500.0f;
    float peakGainDb         = 0.0f;
    float peakQ              = 0.9f;
    float highShelfHz        = 18000.0f;
    float highShelfGainDb    = 0.0f;
    float highShelfSlope     = 0.707f;

    float evenDrive          = 0.0f;
    float oddDrive           = 0.0f;
    std::array<float, 19> harmAmp {};  // Exact Chebyshev amplitudes for H2..H20
};

inline Dbx160ModelProfile getDbx160ModelProfile (Dbx160ModelId id) noexcept
{
    switch (id)
    {
        case Dbx160ModelId::VU_160_1:
        {
            // Reference: Waves dbx-160 (warm H2 -69.7 / H3 -67.4, THD ~0.054%,
            // clean above H10, subtle +-0.12 dB contour, 13.6 ms atk, 56.6 ms rel)
            Dbx160ModelProfile p;
            p.name              = "160 VU [1]";
            p.caption           = "1976 True-RMS  |  Warm Discrete VCA [1]  |  120 dB/s Release";
            p.rmsStage1Ms       = 18.8f;
            p.rmsStage2Ms       = 3.2f;
            p.vcaAttackMs       = 2.1f;
            p.releaseRateDbPerS = 86.0f;
            p.releaseSmoothMs   = 4.0f;
            p.hardKneeDb        = 0.5f;
            p.overEasyKneeDb    = 11.0f;
            p.maxReductionDb    = 40.0f;
            p.internalScHpfHz   = 22.5f;
            p.internalScLpfHz   = 15000.0f;

            p.analogStageActive = true;
            p.hasLinearContour  = true;
            p.lowHpfHz          = 5.4f;     // -0.11 dB @ 30 Hz, +2.6 deg @ 100 Hz
            p.peakHz            = 9800.0f;
            p.peakGainDb        = 0.145f;   // +0.12 dB @ 10 kHz
            p.peakQ             = 0.85f;
            p.highShelfHz       = 17000.0f;
            p.highShelfGainDb   = -0.22f;   // -0.04 dB @ 18 kHz, -1.0 deg @ 10 kHz
            p.highShelfSlope    = 0.707f;

            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~9 dB
            p.harmAmp = {
                3.30e-4f,  // H2: -69.7 dBc
                4.27e-4f,  // H3: -67.4 dBc
                2.21e-5f,  // H4: -94.1 dBc
                2.85e-5f,  // H5: -91.3 dBc
                2.82e-5f,  // H6: -91.3 dBc
                1.53e-5f,  // H7: -96.4 dBc
                1.28e-5f,  // H8: -98.0 dBc
                3.02e-6f,  // H9: -110.5 dBc
                2.27e-6f,  // H10: -113.0 dBc
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
            };
            return p;
        }

        case Dbx160ModelId::VU_160_2:
        {
            // Reference: NI VC 160 (punchy H2 -72.1 / H3 -74.9 + odd tail H5..H19,
            // THD ~0.033%, 0.000 dB linear, 15.9 ms atk, 56.6 ms rel)
            Dbx160ModelProfile p;
            p.name              = "160 VU [2]";
            p.caption           = "1976 True-RMS  |  Punchy Discrete VCA [2]  |  120 dB/s Release";
            p.rmsStage1Ms       = 23.2f;
            p.rmsStage2Ms       = 3.8f;
            p.vcaAttackMs       = 2.7f;
            p.releaseRateDbPerS = 96.0f;
            p.releaseSmoothMs   = 3.8f;
            p.hardKneeDb        = 0.5f;
            p.overEasyKneeDb    = 11.0f;
            p.maxReductionDb    = 40.0f;
            p.internalScHpfHz   = 25.0f;
            p.internalScLpfHz   = 0.0f;

            p.analogStageActive = true;
            p.hasLinearContour  = false;
            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // H2..H20 calibrated at Fund = -12.0 dBFS PEAK, GR ~9.7 dB (compensated for peakRef headroom)
            p.harmAmp = {
                2.54e-4f,  // H2:  -72.1 dBc
                1.95e-4f,  // H3:  -74.9 dBc
                4.85e-5f,  // H4:  -87.4 dBc
                1.12e-4f,  // H5:  -80.1 dBc
                2.92e-5f,  // H6:  -92.4 dBc
                4.36e-5f,  // H7:  -92.0 dBc
                3.59e-5f,  // H8:  -89.6 dBc
                4.26e-5f,  // H9:  -90.6 dBc
                9.02e-6f,  // H10: -103.9 dBc
                3.54e-5f,  // H11: -92.0 dBc
                7.95e-6f,  // H12: -104.2 dBc
                2.60e-5f,  // H13: -95.0 dBc
                5.75e-6f,  // H14: -106.8 dBc
                2.02e-5f,  // H15: -96.8 dBc
                3.55e-6f,  // H16: -110.9 dBc
                1.70e-5f,  // H17: -97.1 dBc
                2.29e-6f,  // H18: -114.1 dBc
                1.40e-5f,  // H19: -97.6 dBc
                1.21e-6f   // H20: -118.9 dBc
            };
            return p;
        }

        case Dbx160ModelId::AX_160:
        {
            // 80s/90s THAT-2150 VCA workhorse: tighter RMS grab, cleaner THD ~0.018%, OverEasy
            Dbx160ModelProfile p;
            p.name              = "160A / X";
            p.caption           = "THAT-2150 True-RMS  |  Tight Drum & Bass Grab  |  OverEasy";
            p.rmsStage1Ms       = 13.5f;
            p.rmsStage2Ms       = 3.0f;
            p.vcaAttackMs       = 1.8f;
            p.releaseRateDbPerS = 108.0f;
            p.releaseSmoothMs   = 3.5f;
            p.hardKneeDb        = 0.5f;
            p.overEasyKneeDb    = 11.5f;
            p.maxReductionDb    = 40.0f;
            p.internalScHpfHz   = 20.0f;
            p.internalScLpfHz   = 0.0f;

            p.analogStageActive = true;
            p.hasLinearContour  = false;
            p.evenDrive         = 1.0f;
            p.oddDrive          = 1.0f;
            // Clean solid-state THAT-2150 VCA (~0.018% THD, clean above H7)
            p.harmAmp = {
                1.12e-4f,  // H2: -79.0 dBc
                1.41e-4f,  // H3: -77.0 dBc
                7.94e-6f,  // H4: -102.0 dBc
                1.58e-5f,  // H5: -96.0 dBc
                3.98e-6f,  // H6: -108.0 dBc
                5.62e-6f,  // H7: -105.0 dBc
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
            };
            return p;
        }

        case Dbx160ModelId::Modern_RMS:
        {
            // Ultra-clean transparent mastering True-RMS VCA (< 0.0005% THD, 0.000 dB linear)
            Dbx160ModelProfile p;
            p.name              = "Modern RMS";
            p.caption           = "Transparent True-RMS  |  Program-Adaptive  |  Clean";
            p.rmsStage1Ms       = 13.5f;
            p.rmsStage2Ms       = 5.5f;
            p.vcaAttackMs       = 2.4f;
            p.releaseRateDbPerS = 94.0f;
            p.releaseSmoothMs   = 5.0f;
            p.hardKneeDb        = 0.5f;
            p.overEasyKneeDb    = 11.0f;
            p.maxReductionDb    = 42.0f;
            p.internalScHpfHz   = 0.0f;
            p.internalScLpfHz   = 0.0f;

            p.analogStageActive = false;
            p.hasLinearContour  = false;
            p.evenDrive         = 0.0f;
            p.oddDrive          = 0.0f;
            return p;
        }

        case Dbx160ModelId::NumModels:
        default:
            return getDbx160ModelProfile (Dbx160ModelId::VU_160_1);
    }
}

inline juce::StringArray getDbx160ModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (Dbx160ModelId::NumModels); ++i)
        names.add (getDbx160ModelProfile (static_cast<Dbx160ModelId> (i)).name);
    return names;
}

} // namespace complab::dbx160
