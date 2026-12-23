/*
  ==============================================================================

    CompLab MB 4
    Source/DSP/MultibandModel.h

    Model profiles for the 4-band phase-aligned multiband compressor:
      1. Clean Mastering - Transparent 4 dB soft knee, 0.000% THD, 0.000 dB linear
      2. Tube SMC        - Tube-Tech SMC-2B inspired optical-tube multiband
                           (8 dB soft knee, program release, warm H2-dominant tube stage)
      3. VCA Console     - Console Bus VCA multiband
                           (2 dB punch knee, fast transient grab, subtle push-pull VCA stage)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

namespace complab::mb4
{

static constexpr int kNumBands = 4;

enum class Mb4ModelId : int
{
    Clean_Mastering = 0,
    Tube_SMC        = 1,
    VCA_Console     = 2,
    NumModels
};

enum class CrossoverSlope : int
{
    LR2_12dB = 0,
    LR4_24dB = 1
};

struct Mb4ModelProfile
{
    const char* name               = "Clean Mastering";
    const char* caption            = "Transparent Mastering  |  4 dB Soft Knee  |  Phase-Aligned LR  |  Clean Stage";

    float       kneeDb             = 4.0f;
    float       transientTrackMs   = 0.50f; // Fast RMS lock on genuine transient jumps (> 2.02 * steady sq)
    float       programAutoRelease = 0.20f; // 0..1 program-dependent dual release weight

    // Dedicated 64-bit analog output stage (0 latency)
    bool        analogStageActive  = false;
    bool        hasLinearContour   = false;
    float       lowHpf2Hz          = 0.0f;  // 2nd-order transformer HPF (<= 0 = off)
    float       lowHpf2Q           = 0.707f;
    float       highShelfHz        = 12000.0f;
    float       highShelfGainDb    = 0.0f;
    float       highShelfSlope     = 0.707f;

    float       evenDrive          = 0.0f;
    float       oddDrive           = 0.0f;
    std::array<float, 19> harmAmp {}; // Chebyshev amplitudes for H2..H20
};

inline Mb4ModelProfile getMb4ModelProfile (Mb4ModelId id) noexcept
{
    switch (id)
    {
        case Mb4ModelId::Tube_SMC:
        {
            // Tube-Tech SMC-2B inspired: 8 dB soft opto knee, musical program release,
            // warm H2-dominant Class-A tube stage (~0.18% THD) + subtle transformer contour
            Mb4ModelProfile p;
            p.name               = "Tube SMC";
            p.caption            = "Optical-Tube Multiband  |  8 dB Soft Knee  |  Program Release  |  Tube Stage";
            p.kneeDb             = 8.0f;
            p.transientTrackMs   = 1.20f;
            p.programAutoRelease = 0.65f;

            p.analogStageActive  = true;
            p.hasLinearContour   = true;
            p.lowHpf2Hz          = 16.2f;     // -0.35 dB @ 30 Hz
            p.lowHpf2Q           = 0.707f;
            p.highShelfHz        = 11500.0f;
            p.highShelfGainDb    = -0.68f;    // -0.55 dB @ 18 kHz (silky transformer rolloff)
            p.highShelfSlope     = 0.707f;

            p.evenDrive          = 1.0f;
            p.oddDrive           = 1.0f;
            // Warm H2-dominant tube harmonics (THD ~0.18%, H2 -56 / H3 -64 / H4 -82 / H5 -80 dBc)
            p.harmAmp = {
                1.60e-3f,  // H2: -56.0 dBc
                6.35e-4f,  // H3: -64.0 dBc
                8.00e-5f,  // H4: -82.0 dBc
                1.00e-4f,  // H5: -80.0 dBc
                1.25e-5f,  // H6: -98.0 dBc
                2.00e-5f,  // H7: -94.0 dBc
                3.00e-6f,  // H8: -110.0 dBc
                5.50e-6f,  // H9: -105.0 dBc
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
            };
            return p;
        }

        case Mb4ModelId::VCA_Console:
        {
            // Console Bus VCA: tight 2 dB punch knee, fast transient grab,
            // clean push-pull VCA bus coloration (~0.045% THD, H3 -68 / H2 -78 dBc)
            Mb4ModelProfile p;
            p.name               = "VCA Console";
            p.caption            = "Console Bus VCA  |  2 dB Punch Knee  |  Transient Grab  |  Console Stage";
            p.kneeDb             = 2.0f;
            p.transientTrackMs   = 0.25f;
            p.programAutoRelease = 0.15f;

            p.analogStageActive  = true;
            p.hasLinearContour   = true;
            p.lowHpf2Hz          = 14.0f;     // -0.20 dB @ 30 Hz
            p.lowHpf2Q           = 0.707f;
            p.highShelfHz        = 11500.0f;
            p.highShelfGainDb    = 0.19f;     // +0.15 dB @ 14..18 kHz (subtle console air sheen)
            p.highShelfSlope     = 0.707f;

            p.evenDrive          = 1.0f;
            p.oddDrive           = 1.0f;
            // Subtle push-pull VCA console bus (THD ~0.045%, H3 -68 / H2 -78 / H5 -86 / H7 -98 dBc)
            p.harmAmp = {
                1.28e-4f,  // H2: -78.0 dBc
                4.05e-4f,  // H3: -68.0 dBc
                1.40e-5f,  // H4: -97.0 dBc
                5.10e-5f,  // H5: -86.0 dBc
                0.0f,      // H6: -120.0 dBc
                1.25e-5f,  // H7: -98.0 dBc
                0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
            };
            return p;
        }

        case Mb4ModelId::Clean_Mastering:
        case Mb4ModelId::NumModels:
        default:
        {
            Mb4ModelProfile p;
            p.name               = "Clean Mastering";
            p.caption            = "Transparent Mastering  |  4 dB Soft Knee  |  Phase-Aligned LR  |  Clean Stage";
            p.kneeDb             = 4.0f;
            p.transientTrackMs   = 0.45f;
            p.programAutoRelease = 0.20f;
            p.analogStageActive  = false;
            p.hasLinearContour   = false;
            p.evenDrive          = 0.0f;
            p.oddDrive           = 0.0f;
            return p;
        }
    }
}

inline juce::StringArray getMb4ModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (Mb4ModelId::NumModels); ++i)
        names.add (getMb4ModelProfile (static_cast<Mb4ModelId> (i)).name);
    return names;
}

} // namespace complab::mb4
