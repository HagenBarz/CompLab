/*
  ==============================================================================

    CompLab 4000
    Source/DSP/Bus4000Model.h

    Dedicated Feedforward Console Bus-VCA profiles sharing the exact same
    4000-series signal flow:
    - 4000 G-Bus  (Classic late-80s G-series mix-bus glue + dual-stage Auto)
    - 4000 E-Bus  (Earlier E-series punch: firmer knee, snappier attack, more VCA grit)
    - Modern Bus  (Ultra-clean, transparent precision bus/mastering VCA)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

namespace complab::bus4000
{

enum class Bus4000ModelId : int
{
    E_Bus      = 0,
    G_Bus      = 1,
    Modern_Bus = 2,
    NumModels
};

struct Bus4000ModelProfile
{
    const char* name        = "4000 G-Bus";
    const char* caption     = "Blackmer RMS  |  Classic G-Bus Glue  |  Dual-Stage Auto";

    // Blackmer/THAT RMS detector integration time constant (ms)
    float blackmerRmsMs     = 22.0f;
    float kneeDb            = 2.6f;
    float maxReductionDb    = 36.0f;

    // SSL 82E26 ballistics scaling
    float attackRangeDb     = 5.8f;   // Nominal dB swing per front-panel Attack time
    float releaseTauDivisor = 5.4f;   // Front-panel Release ~ 99% recovery (~5.4*tau)

    // Dual-stage RC Auto-Release (fast transient recovery + slow memory cap)
    float autoFastRateDbPerSec = 250.0f; // Fast cap (~18 ms @ 7 dB GR on short 40 ms bursts)
    float autoBuildMs          = 310.0f; // Slow cap charging time constant
    float autoSlowReleaseMs    = 380.0f; // Slow cap decay time constant (~325 ms on 1 s bursts)

    // Symmetric Quad-VCA odd-order core harmonic drive (scales linearly with GR)
    float vcaHarmonicDrive  = 1.0f;
    bool  vcaStageActive    = true;
    bool  eSeriesConsole    = false; // Early 4000E dbx-202 Black-Can H2 + console iron body
};

inline Bus4000ModelProfile getBus4000ModelProfile (Bus4000ModelId id) noexcept
{
    switch (id)
    {
        case Bus4000ModelId::G_Bus:
        {
            Bus4000ModelProfile p;
            p.name                 = "4000 G-Bus";
            p.caption              = "Blackmer RMS  |  Classic G-Bus Glue  |  Dual-Stage Auto";
            p.blackmerRmsMs        = 18.0f;
            p.kneeDb               = 2.6f;
            p.maxReductionDb       = 36.0f;
            p.attackRangeDb        = 5.8f;
            p.releaseTauDivisor    = 5.4f;
            p.autoFastRateDbPerSec = 450.0f;
            p.autoBuildMs          = 340.0f;
            p.autoSlowReleaseMs    = 315.0f;
            p.vcaHarmonicDrive     = 1.0f;
            p.vcaStageActive       = true;
            p.eSeriesConsole       = false;
            return p;
        }

        case Bus4000ModelId::E_Bus:
        {
            Bus4000ModelProfile p;
            p.name                 = "4000 E-Bus";
            p.caption              = "Blackmer RMS  |  dbx-202 Black-Can Punch  |  Firm Knee";
            p.blackmerRmsMs        = 15.0f;
            p.kneeDb               = 1.1f;
            p.maxReductionDb       = 36.0f;
            p.attackRangeDb        = 7.0f;
            p.releaseTauDivisor    = 6.0f;
            p.autoFastRateDbPerSec = 520.0f;
            p.autoBuildMs          = 240.0f;
            p.autoSlowReleaseMs    = 240.0f;
            p.vcaHarmonicDrive     = 1.45f;
            p.vcaStageActive       = true;
            p.eSeriesConsole       = true;
            return p;
        }

        case Bus4000ModelId::Modern_Bus:
        {
            Bus4000ModelProfile p;
            p.name                 = "Modern Bus";
            p.caption              = "Blackmer RMS  |  Transparent Mastering Bus  |  Clean";
            p.blackmerRmsMs        = 18.0f;
            p.kneeDb               = 3.0f;
            p.maxReductionDb       = 40.0f;
            p.attackRangeDb        = 5.8f;
            p.releaseTauDivisor    = 5.4f;
            p.autoFastRateDbPerSec = 450.0f;
            p.autoBuildMs          = 290.0f;
            p.autoSlowReleaseMs    = 260.0f;
            p.vcaHarmonicDrive     = 0.0f;
            p.vcaStageActive       = false;
            p.eSeriesConsole       = false;
            return p;
        }

        case Bus4000ModelId::NumModels:
        default:
            return getBus4000ModelProfile (Bus4000ModelId::G_Bus);
    }
}

inline juce::StringArray getBus4000ModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (Bus4000ModelId::NumModels); ++i)
        names.add (getBus4000ModelProfile (static_cast<Bus4000ModelId> (i)).name);
    return names;
}

} // namespace complab::bus4000
