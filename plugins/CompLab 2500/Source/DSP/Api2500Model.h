/*
  ==============================================================================

    CompLab 2500
    Source/DSP/Api2500Model.h

    Dedicated 2500-series Bus VCA topology definitions:
    - 2500 Classic (Discrete 2520 Op-Amp + 2503 output transformer iron)
    - 2500 Clean   (Identical Tone/Thrust/Type/Link dynamics, clean output stage)

    Full Tone, Link & Output signal flow:
    - TYPE:       OLD (Uncompensated Feedback, Ratio = 1 + s) / NEW (Feedforward)
    - KNEE:       HARD (0.5 dB) / MED (10.0 dB) / SOFT (20.0 dB)
    - THRUST:     NORM (Flat) / MED (Gentle LF cut + HF lift) / LOUD (+10 dB/dec)
    - LINK:       Max/Cross-CV L/R Link (0% IND .. 100%) + SHAPE (OFF/HP/LP/BP)
    - OUTPUT:     MANUAL (-24..+24 dB) / AUTO makeup BEFORE 2520+2503 + OUT TRIM

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <algorithm>

namespace complab::api2500
{

enum class Api2500ModelId : int
{
    Classic = 0,
    Clean   = 1,
    NumModels
};

enum class Api2500Type : int
{
    Old_Feedback    = 0,
    New_Feedforward = 1
};

enum class Api2500Knee : int
{
    Hard = 0,
    Med  = 1,
    Soft = 2
};

enum class Api2500Thrust : int
{
    Norm = 0,
    Med  = 1,
    Loud = 2
};

enum class Api2500LinkShape : int
{
    Off = 0,
    Hp  = 1,
    Lp  = 2,
    Bp  = 3
};

struct Api2500ModelProfile
{
    const char* name             = "2500 Classic";
    float       maxReductionDb   = 36.0f;
    bool        analogStage      = true;
};

inline Api2500ModelProfile getApi2500ModelProfile (Api2500ModelId id) noexcept
{
    switch (id)
    {
        case Api2500ModelId::Clean:
        {
            Api2500ModelProfile p;
            p.name           = "2500 Clean";
            p.maxReductionDb = 40.0f;
            p.analogStage    = false;
            return p;
        }

        case Api2500ModelId::Classic:
        case Api2500ModelId::NumModels:
        default:
        {
            Api2500ModelProfile p;
            p.name           = "2500 Classic";
            p.maxReductionDb = 36.0f;
            p.analogStage    = true;
            return p;
        }
    }
}

inline bool isApi2500InfinityRatio (float ratio) noexcept
{
    return ratio >= 19.8f;
}

inline float getApi2500FeedforwardSlope (float ratio) noexcept
{
    if (isApi2500InfinityRatio (ratio))
        return 1.0f;
    return 1.0f - (1.0f / std::max (ratio, 1.0f));
}

inline float getApi2500KneeDb (Api2500Knee knee) noexcept
{
    switch (knee)
    {
        case Api2500Knee::Hard: return 0.5f;
        case Api2500Knee::Soft: return 20.0f;
        case Api2500Knee::Med:
        default:                return 10.0f;
    }
}

/** Authentic Threshold/Ratio/Type-coupled Auto-Makeup gain (applied BEFORE 2520/2503 stage). */
inline float computeApi2500AutoMakeupDb (float thresholdDb, float ratio, Api2500Type type) noexcept
{
    constexpr float kNominalRefDb = -6.0f;
    const float overRef = std::max (0.0f, kNominalRefDb - thresholdDb);
    const float ffSlope = getApi2500FeedforwardSlope (ratio);
    const float effSlope = (type == Api2500Type::Old_Feedback)
                               ? (ffSlope / (1.0f + ffSlope))
                               : ffSlope;
    return std::clamp (overRef * effSlope * 0.65f, 0.0f, 24.0f);
}

inline juce::StringArray getApi2500ModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (Api2500ModelId::NumModels); ++i)
        names.add (getApi2500ModelProfile (static_cast<Api2500ModelId> (i)).name);
    return names;
}

inline juce::StringArray getApi2500LinkShapeNames()
{
    return { "Off", "HP", "LP", "BP" };
}

} // namespace complab::api2500
