/*
  ==============================================================================

    CompLab 670
    Source/DSP/Fc670Cell.h

    Exact closed-form ZDF 6386 Push-Pull Variable-Mu tube cell:
    - DC THRESHOLD (0..10) couples onset threshold (-10..-26 dB) AND progressive
      curve steepness (k1, k2) from gentle soft glue to firm tube limiting
    - 100% feedback solved in closed form via Citardauq quadratic (zero ripple)
    - Authentic Time Constants 1-6 (including dual-stage auto on TC 5 & TC 6)

  ==============================================================================
*/

#pragma once

#include "Fc670Model.h"

namespace complab::fc670
{

class Fc670Cell
{
public:
    void prepare (double newSampleRate, const Fc670ModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        setTimeConstant (1);
        reset();
    }

    void reset() noexcept
    {
        detectorSqEnv = 0.0f;
        currentGrDb   = 0.0f;
        memoryGrDb    = 0.0f;
    }

    void setProfile (const Fc670ModelProfile& newProfile) noexcept
    {
        profile               = newProfile;
        detectorCoeff         = complab::calcTimeCoeff (profile.detectorRmsMs, sampleRate);
        oneMinusDetectorCoeff = 1.0f - detectorCoeff;
        tcDirty               = true;
        updateTimeCoefficients();
    }

    void setTimeConstant (int newTcIndex) noexcept
    {
        const int clamped = std::clamp (newTcIndex, 0, 5);
        if (clamped != tcIndex || tcDirty)
        {
            tcIndex = clamped;
            tcDirty = false;
            updateTimeCoefficients();
        }
    }

    /** Processes one sample of PRE-GR squared sidechain power (sc^2) with the
        authentic coupled DC Threshold dial (0..10) and returns linear gain (<= 1.0f).
    */
    float processPowerSample (float preGrSidechainPower, float dcThresholdDial, bool active) noexcept
    {
        detectorSqEnv = detectorCoeff * detectorSqEnv + oneMinusDetectorCoeff * preGrSidechainPower;
        const float preGrDb = complab::fastPowerToDb (detectorSqEnv);

        if (! active)
        {
            currentGrDb = releaseCoeff * currentGrDb;
            memoryGrDb  = slowTailCoeff * memoryGrDb;
            return complab::fastDbToGain (-currentGrDb);
        }

        // Authentic 670 DC Threshold coupling:
        // t in [0..1] simultaneously lowers threshold AND sharpens progressive knee/ratio
        const float t           = std::clamp (dcThresholdDial * 0.1f, 0.0f, 1.0f);
        const float tSq         = t * t;
        const float thresholdDb = -10.0f - 16.0f * t;                 // -10 dB (gentle) -> -26 dB (deep)
        const float k1          = 0.25f + 0.55f * t + 1.10f * tSq;    // ~1.25:1 -> ~2.9:1 onset slope
        const float k2          = 0.09f + 0.25f * t + 0.76f * tSq;    // soft glue -> firm 16:1+ limiting

        const float steadyGrDb = solveProgressiveZdf (preGrDb, thresholdDb, k1, k2, 0.0f, 0.0f);

        if (steadyGrDb > currentGrDb)
        {
            currentGrDb = solveProgressiveZdf (preGrDb, thresholdDb, k1, k2, currentGrDb, attackCoeff);
        }
        else if (activeMemoryWeight > 0.001f)
        {
            const float fastRel      = solveProgressiveZdf (preGrDb, thresholdDb, k1, k2, currentGrDb, releaseCoeff);
            const float memFloor     = activeMemoryWeight * memoryGrDb;
            const float floorRelease = releaseCoeff * currentGrDb + oneMinusRelease * memFloor;
            currentGrDb = std::max (fastRel, floorRelease);
        }
        else
        {
            currentGrDb = solveProgressiveZdf (preGrDb, thresholdDb, k1, k2, currentGrDb, releaseCoeff);
        }

        if (activeMemoryWeight > 0.001f)
        {
            if (steadyGrDb > memoryGrDb)
                memoryGrDb = buildCoeff * memoryGrDb + oneMinusBuild * currentGrDb;
            else
                memoryGrDb = slowTailCoeff * memoryGrDb + oneMinusSlowTail * steadyGrDb;

            memoryGrDb = std::clamp (memoryGrDb, 0.0f, profile.maxReductionDb);
        }
        else
        {
            memoryGrDb = 0.0f;
        }

        currentGrDb = std::clamp (currentGrDb, 0.0f, profile.maxReductionDb);
        return complab::fastDbToGain (-currentGrDb);
    }

    float getCurrentGainReductionDb() const noexcept { return currentGrDb; }

private:
    float solveProgressiveZdf (float preGrDb,
                               float thresholdDb,
                               float k1,
                               float k2,
                               float gPrev,
                               float alpha) const noexcept
    {
        const float g0 = alpha * gPrev;
        const float c  = (preGrDb - thresholdDb) - g0; // 100% feedback (fb = 1.0)

        if (c <= 0.0f)
            return g0;

        const float oneMA = 1.0f - alpha;
        const float a     = oneMA * k2;
        const float b     = 1.0f + oneMA * k1;
        const float disc  = std::max (0.0f, b * b + 4.0f * a * c);
        const float u     = (2.0f * c) / (b + std::sqrt (disc));
        const float g     = g0 + oneMA * (k1 * u + k2 * u * u);

        return std::min (g, profile.maxReductionDb);
    }

    void updateTimeCoefficients() noexcept
    {
        const auto& tc     = kFc670TimeConstants[static_cast<size_t> (tcIndex)];
        attackCoeff        = complab::calcTimeCoeff (tc.attackMs,  sampleRate);
        releaseCoeff       = complab::calcTimeCoeff (tc.releaseMs, sampleRate);
        oneMinusRelease    = 1.0f - releaseCoeff;
        activeMemoryWeight = tc.memoryWeight;
        slowTailCoeff      = (tc.slowTailMs > 0.0f) ? complab::calcTimeCoeff (tc.slowTailMs, sampleRate) : 0.0f;
        oneMinusSlowTail   = 1.0f - slowTailCoeff;
        buildCoeff         = complab::calcTimeCoeff (tc.buildMs, sampleRate);
        oneMinusBuild      = 1.0f - buildCoeff;
    }

    double            sampleRate = 44100.0;
    Fc670ModelProfile profile;

    int  tcIndex = 1;
    bool tcDirty = true;

    float detectorCoeff         = 0.0f;
    float oneMinusDetectorCoeff = 1.0f;
    float attackCoeff           = 0.0f;
    float releaseCoeff          = 0.0f;
    float oneMinusRelease       = 1.0f;
    float activeMemoryWeight    = 0.0f;
    float slowTailCoeff         = 0.0f;
    float oneMinusSlowTail      = 1.0f;
    float buildCoeff            = 0.0f;
    float oneMinusBuild         = 1.0f;

    float detectorSqEnv = 0.0f;
    float currentGrDb   = 0.0f;
    float memoryGrDb    = 0.0f;
};

} // namespace complab::fc670
