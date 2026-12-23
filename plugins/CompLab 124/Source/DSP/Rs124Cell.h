/*
  ==============================================================================

    CompLab 124
    Source/DSP/Rs124Cell.h

    Exact closed-form ZDF 6BC8 Variable-Mu cell with authentic RS124 HOLD
    recovery-capacitor memory and 6 stepped recovery positions.

  ==============================================================================
*/

#pragma once

#include "Rs124Model.h"

namespace complab::rs124
{

class Rs124Cell
{
public:
    void prepare (double newSampleRate, const Rs124ModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        setControls (14.5f, 2, 0.0f, false);
        reset();
    }

    void reset() noexcept
    {
        detectorSqEnv = 0.0f;
        currentGrDb   = 0.0f;
        holdMemGrDb   = 0.0f;
    }

    void setProfile (const Rs124ModelProfile& newProfile) noexcept
    {
        profile               = newProfile;
        detectorCoeff         = complab::calcTimeCoeff (profile.detectorRmsMs, sampleRate);
        oneMinusDetectorCoeff = 1.0f - detectorCoeff;
        recomputeTimeCoeffs();
    }

    void setControls (float newAttackMs, int newRecoveryIdx, float newHoldDial, bool newSuperFuse = false) noexcept
    {
        const float clampedAtk  = std::clamp (newAttackMs, 5.0f, 60.0f);
        const int   clampedRec  = std::clamp (newRecoveryIdx, 0, 5);
        const float clampedHold = std::clamp (newHoldDial, 0.0f, 10.0f);

        const bool sfChanged   = (newSuperFuse != superFuse);
        const bool atkChanged  = (std::abs (clampedAtk - attackMs) > 0.01f);
        const bool recChanged  = (clampedRec != recoveryIdx);
        const bool holdChanged = (std::abs (clampedHold - holdDial) > 0.005f);

        if (sfChanged || atkChanged || recChanged || holdChanged || ! initialized)
        {
            superFuse   = newSuperFuse;
            attackMs    = clampedAtk;
            recoveryIdx = clampedRec;
            holdDial    = clampedHold;
            recomputeTimeCoeffs();
        }

        initialized = true;
    }

    /** Processes one sample of PRE-GR squared sidechain power (sc^2) and returns linear gain (<= 1.0f). */
    float processPowerSample (float preGrSidechainPower, bool active) noexcept
    {
        detectorSqEnv = detectorCoeff * detectorSqEnv + oneMinusDetectorCoeff * preGrSidechainPower;
        const float preGrDb = complab::fastPowerToDb (detectorSqEnv);

        if (! active)
        {
            currentGrDb = releaseCoeff * currentGrDb;
            holdMemGrDb = holdDecayCoeff * holdMemGrDb;
            return complab::fastDbToGain (-currentGrDb);
        }

        const float steadyGrDb = solveProgressiveZdf (preGrDb, 0.0f, 0.0f);

        if (steadyGrDb > currentGrDb)
        {
            currentGrDb = solveProgressiveZdf (preGrDb, currentGrDb, attackCoeff);
        }
        else
        {
            const float fastRel      = solveProgressiveZdf (preGrDb, currentGrDb, releaseCoeff);
            const float holdFloor    = holdWeight * holdMemGrDb;
            const float floorRelease = releaseCoeff * currentGrDb + oneMinusRelease * holdFloor;
            currentGrDb = std::max (fastRel, floorRelease);
        }

        if (steadyGrDb > holdMemGrDb)
            holdMemGrDb = holdBuildCoeff * holdMemGrDb + oneMinusHoldBld * currentGrDb;
        else
            holdMemGrDb = holdDecayCoeff * holdMemGrDb + oneMinusHoldDec * steadyGrDb;

        holdMemGrDb = std::clamp (holdMemGrDb, 0.0f, profile.maxReductionDb);
        currentGrDb = std::clamp (currentGrDb, 0.0f, profile.maxReductionDb);
        return complab::fastDbToGain (-currentGrDb);
    }

    float getCurrentGainReductionDb() const noexcept { return currentGrDb; }

private:
    void recomputeTimeCoeffs() noexcept
    {
        const float h = holdDial * 0.1f; // [0..1]

        if (superFuse)
        {
            // Abbey Road 250 mA "Smash" mod: fast peak-assisted detector (~0.45 ms) + coupled
            // ultra-fast Attack (~4.6 ms) & Release (~24 ms), taming initial transient overshoot
            // (~7.6 dB) while easing high-level ratio (~3.21:1 -> ~2.95:1).
            detectorCoeff         = complab::calcTimeCoeff (0.45f, sampleRate);
            oneMinusDetectorCoeff = 1.0f - detectorCoeff;

            activeK1       = profile.k1 + 0.34f;
            activeK2       = 0.0f;
            activeSoftSat  = 0.0175f;
            activeThreshDb = profile.fixedThreshDb - 0.55f;

            constexpr float kSfAttackMs  = 2.55f;
            constexpr float kSfReleaseMs = 41.5f;
            attackCoeff     = complab::calcTimeCoeff (kSfAttackMs * (1.0f + activeK1 * 1.12f), sampleRate);
            releaseCoeff    = complab::calcTimeCoeff (kSfReleaseMs, sampleRate);
            oneMinusRelease = 1.0f - releaseCoeff;

            // Keep HOLD clean/off at dial 0 so Smash snaps back in ~24 ms
            holdWeight      = 0.55f * h;
            const float holdDecayMs = 400.0f * std::pow (10.0f, h);
            const float holdBuildMs = 90.0f - 40.0f * h;
            holdDecayCoeff  = complab::calcTimeCoeff (holdDecayMs, sampleRate);
            oneMinusHoldDec = 1.0f - holdDecayCoeff;
            holdBuildCoeff  = complab::calcTimeCoeff (holdBuildMs, sampleRate);
            oneMinusHoldBld = 1.0f - holdBuildCoeff;
        }
        else
        {
            detectorCoeff         = complab::calcTimeCoeff (profile.detectorRmsMs, sampleRate);
            oneMinusDetectorCoeff = 1.0f - detectorCoeff;

            activeK1       = profile.k1;
            activeK2       = profile.k2;
            activeSoftSat  = 0.0f;
            activeThreshDb = profile.fixedThreshDb;

            // Compensate 100%-feedback loop speedup (~1 + 1.12*k1) so Attack dial reflects true effective ms
            attackCoeff     = complab::calcTimeCoeff (attackMs * (1.0f + activeK1 * 1.12f), sampleRate);
            releaseCoeff    = complab::calcTimeCoeff (kRs124RecoveryMs[static_cast<size_t> (recoveryIdx)], sampleRate);
            oneMinusRelease = 1.0f - releaseCoeff;

            // RS124 HOLD: clean recovery at HOLD=0, expanding smoothly into classic hold plateau (0.06 -> 0.82)
            holdWeight      = 0.06f + 0.76f * h;
            const float holdDecayMs = 1100.0f * std::pow (10.0f, h); // 1.1 s .. 11.0 s
            const float holdBuildMs = 220.0f - 120.0f * h;           // 220 ms -> 100 ms
            holdDecayCoeff  = complab::calcTimeCoeff (holdDecayMs, sampleRate);
            oneMinusHoldDec = 1.0f - holdDecayCoeff;
            holdBuildCoeff  = complab::calcTimeCoeff (holdBuildMs, sampleRate);
            oneMinusHoldBld = 1.0f - holdBuildCoeff;
        }
    }

    float solveProgressiveZdf (float preGrDb, float gPrev, float alpha) const noexcept
    {
        const float g0 = alpha * gPrev;
        const float c  = (preGrDb - activeThreshDb) - g0; // 100% feedback

        if (c <= 0.0f)
            return g0;

        const float oneMA = 1.0f - alpha;

        if (activeSoftSat > 0.0f)
        {
            // Exact closed-form ZDF for gTarget(u) = (k1 * u) / (1 + s * u):
            // s * u^2 + (1 + oneMA * k1 - s * c) * u - c = 0  =>  g = g0 + (c - u)
            const float s    = activeSoftSat;
            const float b    = 1.0f + oneMA * activeK1 - s * c;
            const float disc = std::sqrt (b * b + 4.0f * s * c);
            const float u    = (b >= 0.0f) ? ((2.0f * c) / (b + disc))
                                           : ((-b + disc) / (2.0f * s));
            const float g    = g0 + (c - u);
            return std::min (g, profile.maxReductionDb);
        }

        const float a     = oneMA * activeK2;
        const float b     = 1.0f + oneMA * activeK1;
        const float disc  = std::max (0.0f, b * b + 4.0f * a * c);
        const float u     = (2.0f * c) / (b + std::sqrt (disc));
        const float g     = g0 + oneMA * (activeK1 * u + activeK2 * u * u);

        return std::min (g, profile.maxReductionDb);
    }

    double            sampleRate = 44100.0;
    Rs124ModelProfile profile;

    float attackMs    = 14.5f;
    int   recoveryIdx = 2;
    float holdDial    = 0.0f;
    bool  superFuse   = false;
    bool  initialized = false;

    float activeK1       = 2.28f;
    float activeK2       = 0.002f;
    float activeSoftSat  = 0.0f;
    float activeThreshDb = -38.5f;

    float detectorCoeff         = 0.0f;
    float oneMinusDetectorCoeff = 1.0f;
    float attackCoeff           = 0.0f;
    float releaseCoeff          = 0.0f;
    float oneMinusRelease       = 1.0f;
    float holdWeight            = 0.22f;
    float holdDecayCoeff        = 0.0f;
    float oneMinusHoldDec       = 1.0f;
    float holdBuildCoeff        = 0.0f;
    float oneMinusHoldBld       = 1.0f;

    float detectorSqEnv = 0.0f;
    float currentGrDb   = 0.0f;
    float holdMemGrDb   = 0.0f;
};

} // namespace complab::rs124
