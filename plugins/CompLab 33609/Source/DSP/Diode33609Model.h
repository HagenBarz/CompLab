/*
  ==============================================================================

    CompLab 33609
    Source/DSP/Diode33609Model.h

    Authentic British 2254 / 33609 Diode-Bridge Compressor + Peak Limiter
    (chronological order):
    - 2254 Vintage  (1969 Class-A classic: richer Marinair iron + diode grit,
                     creamier knee, thicker transformer weight)
    - 33609 Bus     (1985 bus/mastering legend [default]: calibrated to
                     Neve 33609 / DIODE-609 - Marinair +0.31 dB @ 30 Hz / +12.2 deg,
                     H2-dominant diode-bridge harmonics, 6-step Recovery incl. A1/A2)
    - Modern Diode  (Identical 33609 Compressor + Limiter dynamics, clean stage)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

namespace complab::diode33609
{

enum class Diode33609ModelId : int
{
    Vintage_2254 = 0,
    Bus_33609    = 1,
    Modern_Diode = 2,
    NumModels
};

/** Authentic 6-position Neve 33609 Compressor Recovery rotary switch. */
enum class CompRecoveryStep : int
{
    Ms100  = 0,
    Ms400  = 1,
    Ms800  = 2,
    Ms1500 = 3,
    A1     = 4,
    A2     = 5
};

/** Authentic 6-position Neve 33609 Peak Limiter Recovery rotary switch. */
enum class LimRecoveryStep : int
{
    Ms50  = 0,
    Ms100 = 1,
    Ms200 = 2,
    Ms800 = 3,
    A1    = 4,
    A2    = 5
};

struct Diode33609ModelProfile
{
    const char* name           = "33609 Bus";
    const char* caption        = "Feedback Diode Bridge  |  Marinair Iron  |  Comp + Peak Limiter";

    // Blackmer RMS detector & Compressor stage
    float blackmerRmsMs        = 22.0f;
    float compFastAttackMs     = 18.0f;   // Open-loop ZDF (~8.8 ms closed-loop Attack63 @ 3:1)
    float compSlowAttackMs     = 48.0f;   // Open-loop ZDF (~22 ms closed-loop Attack63 @ 3:1)
    float compKneeDb           = 8.5f;
    float compRatioSoftness    = 0.72f;   // Diode-bridge softness (3:1 -> ~2.4:1 effective)
    float compRecoveryScale    = 0.77f;   // 400 ms setting -> ~308 ms Release63
    float maxCompGrDb          = 30.0f;

    // Compressor dual-stage Auto-Recovery A1 (Auto Fast) & A2 (Auto Slow)
    float a1FastMs             = 95.0f;
    float a1BuildMs            = 260.0f;
    float a1SlowMs             = 750.0f;

    float a2FastMs             = 65.0f;
    float a2BuildMs            = 340.0f;
    float a2SlowMs             = 1650.0f;

    // Independent post-compressor Diode Peak Limiter stage
    float limFastAttackMs      = 3.5f;    // Open-loop (~0.5 ms closed-loop @ 20:1)
    float limSlowAttackMs      = 16.0f;   // Open-loop (~2.5 ms closed-loop @ 20:1)
    float limKneeDb            = 1.8f;
    float limRatio             = 20.0f;
    float maxLimGrDb           = 24.0f;

    // Limiter dual-stage Auto-Recovery A1 & A2
    float limA1FastMs          = 55.0f;
    float limA1BuildMs         = 180.0f;
    float limA1SlowMs          = 480.0f;

    float limA2FastMs          = 45.0f;
    float limA2BuildMs         = 240.0f;
    float limA2SlowMs          = 1100.0f;

    // Marinair output transformer & Class-A / diode-bridge analog stage
    bool  analogStageActive    = true;
    float marinairHpfHz        = 17.2f;
    float marinairHpfQ         = 0.825f;
    float harmonicDrive        = 1.0f;
};

inline Diode33609ModelProfile getDiode33609ModelProfile (Diode33609ModelId id) noexcept
{
    switch (id)
    {
        case Diode33609ModelId::Vintage_2254:
        {
            Diode33609ModelProfile p;
            p.name              = "2254 Vintage";
            p.caption           = "1969 Class-A Diode Bridge  |  Thick Marinair Iron  |  Comp + Limiter";
            p.blackmerRmsMs     = 24.0f;
            p.compFastAttackMs  = 21.0f;
            p.compSlowAttackMs  = 54.0f;
            p.compKneeDb        = 9.5f;
            p.compRatioSoftness = 0.70f;
            p.compRecoveryScale = 0.80f;
            p.a1FastMs          = 105.0f;
            p.a1BuildMs         = 280.0f;
            p.a1SlowMs          = 850.0f;
            p.a2FastMs          = 75.0f;
            p.a2BuildMs         = 360.0f;
            p.a2SlowMs          = 1800.0f;
            p.limFastAttackMs   = 4.5f;
            p.limSlowAttackMs   = 18.0f;
            p.limKneeDb         = 2.2f;
            p.limA1FastMs       = 60.0f;
            p.limA1BuildMs      = 200.0f;
            p.limA1SlowMs       = 550.0f;
            p.limA2FastMs       = 50.0f;
            p.limA2BuildMs      = 260.0f;
            p.limA2SlowMs       = 1250.0f;
            p.analogStageActive = true;
            p.marinairHpfHz     = 19.5f;  // +0.55 dB @ 30 Hz, +13.0 deg @ 100 Hz
            p.marinairHpfQ      = 0.90f;
            p.harmonicDrive     = 1.75f;  // Richer 1969 Class-A + diode warmth (THD ~0.052%)
            return p;
        }

        case Diode33609ModelId::Modern_Diode:
        {
            Diode33609ModelProfile p;
            p.name              = "Modern Diode";
            p.caption           = "Feedback Diode Dynamics  |  Transparent Bus + Limiter  |  Clean";
            p.blackmerRmsMs     = 20.0f;
            p.compFastAttackMs  = 16.0f;
            p.compSlowAttackMs  = 44.0f;
            p.compKneeDb        = 5.0f;
            p.compRatioSoftness = 1.0f;   // Exact nominal ratio for modern mastering
            p.compRecoveryScale = 0.77f;
            p.a1FastMs          = 85.0f;
            p.a1BuildMs         = 240.0f;
            p.a1SlowMs          = 650.0f;
            p.a2FastMs          = 60.0f;
            p.a2BuildMs         = 300.0f;
            p.a2SlowMs          = 1400.0f;
            p.limFastAttackMs   = 2.5f;
            p.limSlowAttackMs   = 14.0f;
            p.limKneeDb         = 1.2f;
            p.limA1FastMs       = 50.0f;
            p.limA1BuildMs      = 160.0f;
            p.limA1SlowMs       = 420.0f;
            p.limA2FastMs       = 40.0f;
            p.limA2BuildMs      = 210.0f;
            p.limA2SlowMs       = 950.0f;
            p.analogStageActive = false;
            p.harmonicDrive     = 0.0f;
            return p;
        }

        case Diode33609ModelId::Bus_33609:
        case Diode33609ModelId::NumModels:
        default:
        {
            Diode33609ModelProfile p;
            p.name              = "33609 Bus";
            p.caption           = "Feedback Diode Bridge  |  Marinair Iron  |  Comp + Peak Limiter";
            p.blackmerRmsMs     = 22.0f;
            p.compFastAttackMs  = 18.0f;
            p.compSlowAttackMs  = 48.0f;
            p.compKneeDb        = 8.5f;
            p.compRatioSoftness = 0.72f;
            p.compRecoveryScale = 0.77f;
            p.a1FastMs          = 95.0f;
            p.a1BuildMs         = 260.0f;
            p.a1SlowMs          = 750.0f;
            p.a2FastMs          = 65.0f;
            p.a2BuildMs         = 340.0f;
            p.a2SlowMs          = 1650.0f;
            p.limFastAttackMs   = 3.5f;
            p.limSlowAttackMs   = 16.0f;
            p.limKneeDb         = 1.8f;
            p.limA1FastMs       = 55.0f;
            p.limA1BuildMs      = 180.0f;
            p.limA1SlowMs       = 480.0f;
            p.limA2FastMs       = 45.0f;
            p.limA2BuildMs      = 240.0f;
            p.limA2SlowMs       = 1100.0f;
            p.analogStageActive = true;
            p.marinairHpfHz     = 17.2f;  // Exact +0.31 dB @ 30 Hz, +12.2 deg @ 100 Hz
            p.marinairHpfQ      = 0.825f;
            p.harmonicDrive     = 1.0f;   // Exact H2-dominant THD ~0.029%
            return p;
        }
    }
}

inline juce::StringArray getDiode33609ModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (Diode33609ModelId::NumModels); ++i)
        names.add (getDiode33609ModelProfile (static_cast<Diode33609ModelId> (i)).name);
    return names;
}

inline juce::StringArray getCompRecoveryStepNames()
{
    return { "100 ms", "400 ms", "800 ms", "1500 ms", "A1", "A2" };
}

inline juce::StringArray getLimRecoveryStepNames()
{
    return { "50 ms", "100 ms", "200 ms", "800 ms", "A1", "A2" };
}

inline float getCompRecoveryFixedMs (CompRecoveryStep step) noexcept
{
    switch (step)
    {
        case CompRecoveryStep::Ms100:  return 100.0f;
        case CompRecoveryStep::Ms400:  return 400.0f;
        case CompRecoveryStep::Ms800:  return 800.0f;
        case CompRecoveryStep::Ms1500: return 1500.0f;
        case CompRecoveryStep::A1:
        case CompRecoveryStep::A2:
        default:                       return 400.0f;
    }
}

inline float getLimRecoveryFixedMs (LimRecoveryStep step) noexcept
{
    switch (step)
    {
        case LimRecoveryStep::Ms50:  return 50.0f;
        case LimRecoveryStep::Ms100: return 100.0f;
        case LimRecoveryStep::Ms200: return 200.0f;
        case LimRecoveryStep::Ms800: return 800.0f;
        case LimRecoveryStep::A1:
        case LimRecoveryStep::A2:
        default:                     return 200.0f;
    }
}

} // namespace complab::diode33609
