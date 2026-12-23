/*
  ==============================================================================

    CompLab Opto
    Source/DSP/OptoCell.h

    Electro-optical (EL panel + CdS photoresistor) gain-reduction cell model:
    - Two-stage symmetric True-RMS EL panel excitation (12 dB/oct ripple rejection,
      zero 2*f0 H3 detector bleed, unbiased RMS integration)
    - Feedback-calibrated level-dependent attack + authentic dual-stage CdS
      illumination memory release

  ==============================================================================
*/

#pragma once

#include "OptoModel.h"
#include <algorithm>
#include <cmath>

namespace complab::opto
{

class OptoCell
{
public:
    void prepare (double newSampleRate, const OptoModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        reset();
    }

    void reset() noexcept
    {
        rmsSq1      = 0.0f;
        rmsSq2      = 0.0f;
        currentGrDb = 0.0f;
        memoryGrDb  = 0.0f;
    }

    void setProfile (const OptoModelProfile& newProfile) noexcept
    {
        profile             = newProfile;
        rms1Coeff           = complab::calcTimeCoeff (profile.rmsStage1Ms,   sampleRate);
        oneMinusRms1        = 1.0f - rms1Coeff;
        rms2Coeff           = complab::calcTimeCoeff (profile.rmsStage2Ms,   sampleRate);
        oneMinusRms2        = 1.0f - rms2Coeff;

        attackCoeff         = complab::calcTimeCoeff (profile.attackMs,      sampleRate);
        logAttackCoeff      = (attackCoeff > 1.0e-6f) ? std::log (attackCoeff) : -12.0f;

        fastReleaseCoeff    = complab::calcTimeCoeff (profile.fastReleaseMs, sampleRate);
        oneMinusFastRelease = 1.0f - fastReleaseCoeff;

        slowReleaseCoeff    = complab::calcTimeCoeff (profile.slowReleaseMs, sampleRate);
        oneMinusSlowRelease = 1.0f - slowReleaseCoeff;

        memoryBuildCoeff    = complab::calcTimeCoeff (profile.memoryBuildMs, sampleRate);
        oneMinusMemoryBuild = 1.0f - memoryBuildCoeff;

        // Precompute feedback-compensated open-loop slopes (zero divisions in hot loop)
        const float compEffSlope  = 1.0f - (1.0f / std::max (profile.compRatio, 1.0f));
        const float compDenom     = std::max (1.0f - profile.feedbackBlend * compEffSlope, 0.05f);
        compLoopSlope             = compEffSlope / compDenom;

        const float limitEffSlope = 1.0f - (1.0f / std::max (profile.limitRatio, 1.0f));
        const float limitDenom    = std::max (1.0f - profile.feedbackBlend * limitEffSlope, 0.05f);
        limitLoopSlope            = limitEffSlope / limitDenom;

        hasSoftKnee = (profile.kneeDb > 0.01f);
        halfKnee    = 0.5f * profile.kneeDb;
        invTwoKnee  = hasSoftKnee ? (1.0f / (2.0f * profile.kneeDb)) : 0.0f;
    }

    /** Processes one sample of squared sidechain power (sc^2) and returns linear gain (<= 1.0f). */
    float processPowerSample (float sidechainPower,
                              float thresholdDb,
                              bool isLimitMode,
                              bool active) noexcept
    {
        // 1. Two-stage symmetric True-RMS EL panel excitation (12 dB/oct ripple suppression)
        rmsSq1 = complab::flushDenormal (rms1Coeff * rmsSq1 + oneMinusRms1 * sidechainPower);
        rmsSq2 = complab::flushDenormal (rms2Coeff * rmsSq2 + oneMinusRms2 * rmsSq1);
        const float detectorDb = complab::fastPowerToDb (rmsSq2);

        // 2. Target gain reduction (precomputed feedback-compensated open-loop slope)
        float targetGrDb = 0.0f;
        if (active)
        {
            const float loopSlope = isLimitMode ? limitLoopSlope : compLoopSlope;
            targetGrDb = computeOpenLoopSoftKnee (detectorDb, thresholdDb, loopSlope);
            targetGrDb = std::min (targetGrDb, profile.maxReductionDb);
        }

        // 3. Opto cell ballistics: level-dependent attack + dual-stage memory release
        if (targetGrDb > currentGrDb)
        {
            const float delta      = targetGrDb - currentGrDb;
            const float speedup    = 1.0f + profile.attackSpeedup * std::min (delta * (1.0f / 12.0f), 1.0f);
            const float x          = logAttackCoeff * speedup;
            const float effAttackA = std::max (0.0f, 1.0f + x * (1.0f + 0.5f * x));
            currentGrDb = effAttackA * currentGrDb + (1.0f - effAttackA) * targetGrDb;
        }
        else
        {
            const float memoryFloor   = profile.memoryWeight * memoryGrDb;
            const float releaseTarget = std::max (targetGrDb, memoryFloor);
            currentGrDb = fastReleaseCoeff * currentGrDb + oneMinusFastRelease * releaseTarget;
        }

        // 4. Update CdS illumination memory state (decoupled decay toward targetGrDb)
        if (targetGrDb > memoryGrDb)
            memoryGrDb = memoryBuildCoeff * memoryGrDb + oneMinusMemoryBuild * currentGrDb;
        else
            memoryGrDb = slowReleaseCoeff * memoryGrDb + oneMinusSlowRelease * targetGrDb;

        currentGrDb = std::clamp (currentGrDb, 0.0f, profile.maxReductionDb);
        memoryGrDb  = std::clamp (memoryGrDb,  0.0f, profile.maxReductionDb);

        return complab::fastDbToGain (-currentGrDb);
    }

    /** Convenience overload accepting linear sidechain amplitude. */
    float processSample (float sidechainLinear,
                         float thresholdDb,
                         bool isLimitMode,
                         bool active) noexcept
    {
        return processPowerSample (sidechainLinear * sidechainLinear, thresholdDb, isLimitMode, active);
    }

    float getCurrentGainReductionDb() const noexcept { return currentGrDb; }

private:
    float computeOpenLoopSoftKnee (float inputDb,
                                   float thresholdDb,
                                   float openLoopSlope) const noexcept
    {
        const float overDb = inputDb - thresholdDb;

        if (! hasSoftKnee)
            return (overDb > 0.0f) ? (overDb * openLoopSlope) : 0.0f;

        if (overDb <= -halfKnee)
            return 0.0f;

        if (overDb >= halfKnee)
            return overDb * openLoopSlope;

        const float x = overDb + halfKnee;
        return openLoopSlope * (x * x) * invTwoKnee;
    }

    double sampleRate = 44100.0;
    OptoModelProfile profile;

    float rms1Coeff           = 0.0f;
    float oneMinusRms1        = 1.0f;
    float rms2Coeff           = 0.0f;
    float oneMinusRms2        = 1.0f;
    float attackCoeff         = 0.0f;
    float logAttackCoeff      = -1.0f;
    float fastReleaseCoeff    = 0.0f;
    float oneMinusFastRelease = 1.0f;
    float slowReleaseCoeff    = 0.0f;
    float oneMinusSlowRelease = 1.0f;
    float memoryBuildCoeff    = 0.0f;
    float oneMinusMemoryBuild = 1.0f;

    float compLoopSlope  = 1.0f;
    float limitLoopSlope = 1.0f;
    float halfKnee       = 3.0f;
    float invTwoKnee     = 1.0f / 12.0f;
    bool  hasSoftKnee    = true;

    float rmsSq1        = 0.0f;
    float rmsSq2        = 0.0f;
    float currentGrDb   = 0.0f;
    float memoryGrDb    = 0.0f;
};

} // namespace complab::opto
