/*
  ==============================================================================

    CompLab Mu
    Source/DSP/MasterMuCell.h

    Exact closed-form ZDF progressive-ratio Mastering Variable-Mu tube cell:
    - Two-stage symmetric True-RMS detector (12 dB/oct ripple rejection,
      eliminates 50 Hz ripple tilt & 2*f0 detector H3 bleed)
    - Comp / Limit modes with feedback-compensated log-mapped Attack & Recovery
    - Gentle warm program-dependent tube memory tail

  ==============================================================================
*/

#pragma once

#include "MasterMuModel.h"

namespace complab::mu
{

class MasterMuCell
{
public:
    void prepare (double newSampleRate, const MuModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        setControls (false, 0.35f, 0.35f);
        reset();
    }

    void reset() noexcept
    {
        rmsSq1      = 0.0f;
        rmsSq2      = 0.0f;
        currentGrDb = 0.0f;
        memoryGrDb  = 0.0f;
    }

    void setProfile (const MuModelProfile& newProfile) noexcept
    {
        profile      = newProfile;
        rms1Coeff    = complab::calcTimeCoeff (profile.rmsStage1Ms, sampleRate);
        oneMinusRms1 = 1.0f - rms1Coeff;
        rms2Coeff    = complab::calcTimeCoeff (profile.rmsStage2Ms, sampleRate);
        oneMinusRms2 = 1.0f - rms2Coeff;
        timeDirty    = true;
        updateTimeCoefficients();
    }

    void setControls (bool newLimitMode, float newAttackNorm01, float newRecoveryNorm01) noexcept
    {
        const float clampedAtk = std::clamp (newAttackNorm01,   0.0f, 1.0f);
        const float clampedRec = std::clamp (newRecoveryNorm01, 0.0f, 1.0f);

        limitMode = newLimitMode;

        if (std::abs (clampedAtk - attackNorm) > 0.0005f
            || std::abs (clampedRec - recoveryNorm) > 0.0005f
            || timeDirty)
        {
            attackNorm   = clampedAtk;
            recoveryNorm = clampedRec;
            timeDirty    = false;
            updateTimeCoefficients();
        }
    }

    /** Processes one sample of PRE-GR squared sidechain power (sc^2) and returns linear gain (<= 1.0f). */
    float processPowerSample (float preGrSidechainPower, float thresholdDb, bool active) noexcept
    {
        // Symmetric two-stage True-RMS detector (zero 50 Hz ripple tilt, zero 2*f0 H3 bleed)
        rmsSq1 = complab::flushDenormal (rms1Coeff * rmsSq1 + oneMinusRms1 * preGrSidechainPower);
        rmsSq2 = complab::flushDenormal (rms2Coeff * rmsSq2 + oneMinusRms2 * rmsSq1);
        const float preGrDb = complab::fastPowerToDb (rmsSq2);

        if (! active)
        {
            currentGrDb = releaseCoeff * currentGrDb;
            memoryGrDb  = slowTailCoeff * memoryGrDb;
            return complab::fastDbToGain (-currentGrDb);
        }

        const float k1 = limitMode ? profile.limitK1 : profile.compK1;
        const float k2 = limitMode ? profile.limitK2 : profile.compK2;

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
        const float fb = profile.feedbackBlend;
        const float g0 = alpha * gPrev;
        const float c  = (preGrDb - thresholdDb) - fb * g0;

        if (c <= 0.0f)
            return g0;

        const float oneMA = 1.0f - alpha;
        const float a     = oneMA * fb * k2;
        const float b     = 1.0f + oneMA * fb * k1;
        const float disc  = std::max (0.0f, b * b + 4.0f * a * c);
        const float u     = (2.0f * c) / (b + std::sqrt (disc));
        const float g     = g0 + oneMA * (k1 * u + k2 * u * u);

        return std::min (g, profile.maxReductionDb);
    }

    void updateTimeCoefficients() noexcept
    {
        const float atkMs  = attackNormToMs   (profile, attackNorm)   * profile.attackScale;
        const float recMs  = recoveryNormToMs (profile, recoveryNorm) * profile.releaseScale;

        attackCoeff        = complab::calcTimeCoeff (atkMs, sampleRate);
        releaseCoeff       = complab::calcTimeCoeff (recMs, sampleRate);
        oneMinusRelease    = 1.0f - releaseCoeff;
        activeMemoryWeight = profile.baseAutoWeight;
        slowTailCoeff      = (profile.baseAutoWeight > 0.001f)
                                 ? complab::calcTimeCoeff (profile.baseSlowTailMs, sampleRate)
                                 : 0.0f;
        oneMinusSlowTail   = 1.0f - slowTailCoeff;
        buildCoeff         = complab::calcTimeCoeff (profile.baseBuildMs, sampleRate);
        oneMinusBuild      = 1.0f - buildCoeff;
    }

    double         sampleRate = 44100.0;
    MuModelProfile profile;

    bool  limitMode    = false;
    float attackNorm   = 0.35f;
    float recoveryNorm = 0.35f;
    bool  timeDirty    = true;

    float rms1Coeff          = 0.0f;
    float oneMinusRms1       = 1.0f;
    float rms2Coeff          = 0.0f;
    float oneMinusRms2       = 1.0f;
    float attackCoeff        = 0.0f;
    float releaseCoeff       = 0.0f;
    float oneMinusRelease    = 1.0f;
    float activeMemoryWeight = 0.0f;
    float slowTailCoeff      = 0.0f;
    float oneMinusSlowTail   = 1.0f;
    float buildCoeff         = 0.0f;
    float oneMinusBuild      = 1.0f;

    float rmsSq1      = 0.0f;
    float rmsSq2      = 0.0f;
    float currentGrDb = 0.0f;
    float memoryGrDb  = 0.0f;
};

} // namespace complab::mu
