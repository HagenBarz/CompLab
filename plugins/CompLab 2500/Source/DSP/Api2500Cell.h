/*
  ==============================================================================

    CompLab 2500
    Source/DSP/Api2500Cell.h

    Authentic 2500-series ZDF VCA detector & envelope cell:
    - True 2-pole THAT-2252-style RMS power detector (eliminates 50 Hz ripple
      in NORM Thrust while preserving < 0.6 ms snap at 0.03 ms Attack)
    - Authentic TYPE switching:
        * NEW (Feedforward): exact nominal Ratio (1.5:1 .. Inf:1)
        * OLD (Feedback):    uncompensated feedback loop (Ratio = 1 + s, e.g.
                             1.75:1 at 4:1 setting) with faster closed-loop attack
    - KNEE: HARD (0.5 dB), MED (10.0 dB), SOFT (20.0 dB)
    - Authentic constant-dB/s linear release (30 dB per Release time setting)
      producing proportional Release63 vs. GR just like the API 2500 VCA

  ==============================================================================
*/

#pragma once

#include "Api2500Model.h"

namespace complab::api2500
{

class Api2500Cell
{
public:
    void prepare (double newSampleRate, const Api2500ModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        initialized = false;
        setControls (4.0f, 3.0f, 300.0f, Api2500Type::Old_Feedback, Api2500Knee::Med);
        reset();
    }

    void reset() noexcept
    {
        rmsStage1   = 0.0f;
        rmsStage2   = 0.0f;
        currentGrDb = 0.0f;
    }

    void setProfile (const Api2500ModelProfile& newProfile) noexcept
    {
        profile = newProfile;
    }

    void setControls (float newRatio,
                      float newAttackMs,
                      float newReleaseMs,
                      Api2500Type newType,
                      Api2500Knee newKnee) noexcept
    {
        const float clampedRatio = std::clamp (newRatio,     1.5f, 20.0f);
        const float clampedAtk   = std::clamp (newAttackMs,  0.03f, 30.0f);
        const float clampedRel   = std::clamp (newReleaseMs, 50.0f, 3000.0f);
        const float newFb        = (newType == Api2500Type::Old_Feedback) ? 1.0f : 0.0f;

        if (std::abs (clampedRatio - ratio) > 0.001f || ! initialized)
        {
            ratio     = clampedRatio;
            loopSlope = getApi2500FeedforwardSlope (ratio);
        }

        if (std::abs (newFb - feedbackBlend) > 0.001f || ! initialized)
        {
            feedbackBlend = newFb;
        }

        if (newKnee != knee || ! initialized)
        {
            knee = newKnee;
            const float kneeDb = getApi2500KneeDb (knee);
            hasSoftKnee = (kneeDb > 0.05f);
            halfKnee    = 0.5f * kneeDb;
            invTwoKnee  = hasSoftKnee ? (1.0f / (2.0f * kneeDb)) : 0.0f;
        }

        if (std::abs (clampedAtk - attackMs) > 0.002f || ! initialized)
        {
            attackMs = clampedAtk;

            // Adaptive 2-pole RMS window: fast (< 0.35 ms) at 0.03 ms attack for
            // drum snap, wide enough (~6.6 ms per pole) at 3 ms+ to kill 50 Hz ripple
            const float rmsPoleMs = std::clamp (attackMs * 2.2f, 0.25f, 16.0f);
            rmsCoeff         = complab::calcTimeCoeff (rmsPoleMs, sampleRate);
            oneMinusRmsCoeff = 1.0f - rmsCoeff;

            // Effective VCA attack constant matching API 2500 hardware/Waves ballistics
            const float effAtkMs = attackMs * 2.4f;
            attackCoeff = complab::calcTimeCoeff (effAtkMs, sampleRate);
        }

        if (std::abs (clampedRel - releaseMs) > 0.05f || ! initialized)
        {
            releaseMs = clampedRel;
            // Constant-dB/s linear release: 24 dB per configured Release time
            // (e.g. 200 ms -> 120 dB/s -> ~20 ms @ 3.5 dB GR, ~53 ms @ 10 dB GR)
            constexpr float kNominalReleaseRangeDb = 24.0f;
            releaseDropPerSample = (kNominalReleaseRangeDb / (releaseMs * 0.001f))
                                   / static_cast<float> (sampleRate);
        }

        initialized = true;
    }

    /** Processes one sample of PRE-GR squared sidechain power (sc^2) and returns GR in dB (>= 0). */
    inline float processPowerToGrDb (float preGrSidechainPower, float thresholdDb, bool active) noexcept
    {
        rmsStage1 = complab::flushDenormal (rmsCoeff * rmsStage1 + oneMinusRmsCoeff * preGrSidechainPower);
        rmsStage2 = complab::flushDenormal (rmsCoeff * rmsStage2 + oneMinusRmsCoeff * rmsStage1);

        if (! active)
        {
            currentGrDb = std::max (0.0f, currentGrDb - releaseDropPerSample);
            return currentGrDb;
        }

        const float preGrDb    = complab::fastPowerToDb (rmsStage2);
        const float steadyGrDb = solveZdf (preGrDb, thresholdDb, 0.0f, 0.0f);

        if (steadyGrDb > currentGrDb)
        {
            currentGrDb = std::clamp (solveZdf (preGrDb, thresholdDb, currentGrDb, attackCoeff),
                                      0.0f,
                                      profile.maxReductionDb);
        }
        else
        {
            currentGrDb = std::max (steadyGrDb, currentGrDb - releaseDropPerSample);
        }

        return currentGrDb;
    }

    float getCurrentGainReductionDb() const noexcept { return currentGrDb; }

private:
    float solveZdf (float preGrDb, float thresholdDb, float gPrev, float alpha) const noexcept
    {
        const float oneMA = 1.0f - alpha;
        const float fb    = feedbackBlend;
        const float g0    = alpha * gPrev;

        // Region 1: Below soft knee
        const float kneeLow = thresholdDb - halfKnee;
        if (preGrDb - fb * g0 <= kneeLow)
            return g0;

        // Region 2: Above soft knee (exact linear closed-form ZDF)
        // With uncompensated loopSlope = s_FF:
        //   NEW (fb=0): g = s_FF * (x - T)              -> Ratio = 1 / (1 - s_FF) = R
        //   OLD (fb=1): g = s_FF/(1+s_FF) * (x - T)     -> Ratio = 1 + s_FF (1.75:1 @ R=4)
        const float kneeHigh = thresholdDb + halfKnee;
        const float gLin     = (g0 + oneMA * loopSlope * (preGrDb - thresholdDb))
                               / (1.0f + oneMA * fb * loopSlope);

        if (! hasSoftKnee || (preGrDb - fb * gLin >= kneeHigh))
            return std::min (gLin, profile.maxReductionDb);

        // Region 3: Inside soft knee (exact Citardauq quadratic root, safe for fb == 0 and fb == 1)
        const float c    = (preGrDb - kneeLow) - fb * g0;
        const float a    = oneMA * fb * loopSlope * invTwoKnee;
        const float disc = std::max (0.0f, 1.0f + 4.0f * a * c);
        const float u    = (2.0f * c) / (1.0f + std::sqrt (disc));
        const float g    = g0 + oneMA * loopSlope * invTwoKnee * (u * u);
        return std::min (g, profile.maxReductionDb);
    }

    double              sampleRate = 44100.0;
    Api2500ModelProfile profile;

    float       ratio         = 4.0f;
    float       attackMs      = 3.0f;
    float       releaseMs     = 300.0f;
    float       feedbackBlend = 1.0f;
    Api2500Knee knee          = Api2500Knee::Med;
    bool        initialized   = false;

    float rmsCoeff             = 0.0f;
    float oneMinusRmsCoeff     = 1.0f;
    float attackCoeff          = 0.0f;
    float releaseDropPerSample = 0.001f;

    float loopSlope   = 0.75f;
    float halfKnee    = 5.0f;
    float invTwoKnee  = 0.05f;
    bool  hasSoftKnee = true;

    float rmsStage1   = 0.0f;
    float rmsStage2   = 0.0f;
    float currentGrDb = 0.0f;
};

} // namespace complab::api2500
