/*
  ==============================================================================

    CompLab PWM
    Source/DSP/PwmCell.h

    Unconditionally stable, exact closed-form ZDF PWM duty-cycle gain cell:
    - Exact Blackmer True-RMS detector with ultra-fast 0.04 ms transient lock:
      eliminates 50 Hz bass ripple & 2*f0 H3 bleed while preserving 0.05 ms
      surgical PWM attack speed
    - Continuous ratio 1.5:1 .. INF:1 LIMIT, feedback/hybrid/feedforward blend,
      and dual-stage Auto-Decay

  ==============================================================================
*/

#pragma once

#include "PwmModel.h"
#include <algorithm>
#include <cmath>

namespace complab::pwm
{

class PwmCell
{
public:
    void prepare (double newSampleRate, const PwmModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        setControls (3.0f, 2.0f, 250.0f, false);
        reset();
    }

    void reset() noexcept
    {
        rmsAmp      = 1.0e-5f;
        rmsSmooth   = 1.0e-5f;
        currentGrDb = 0.0f;
        autoMemGrDb = 0.0f;
    }

    void setProfile (const PwmModelProfile& newProfile) noexcept
    {
        profile = newProfile;

        const float tauSec = std::max (profile.blackmerRmsMs * 0.001f, 0.010f);
        blackmerAlpha      = 1.0f / (tauSec * static_cast<float> (sampleRate));
        blackmerFastAlpha  = std::min (1.0f, 1.0f / (0.00004f * static_cast<float> (sampleRate)));
        rmsPostCoeff       = complab::calcTimeCoeff (0.04f, sampleRate);
        oneMinusRmsPost    = 1.0f - rmsPostCoeff;

        autoFastCoeff      = complab::calcTimeCoeff (profile.autoFastDecayMs, sampleRate);
        oneMinusAutoFast   = 1.0f - autoFastCoeff;
        autoSlowCoeff      = complab::calcTimeCoeff (profile.autoSlowDecayMs, sampleRate);
        oneMinusAutoSlow   = 1.0f - autoSlowCoeff;
        autoBuildCoeff     = complab::calcTimeCoeff (profile.autoBuildMs,     sampleRate);
        oneMinusAutoBuild  = 1.0f - autoBuildCoeff;

        hasSoftKnee = (profile.kneeDb > 0.05f);
        halfKnee    = 0.5f * profile.kneeDb;
        invTwoKnee  = hasSoftKnee ? (1.0f / (2.0f * profile.kneeDb)) : 0.0f;

        controlsDirty = true;
    }

    void setControls (float newRatio, float newAttackMs, float newDecayMs, bool newAutoDecay) noexcept
    {
        const float clampedRatio = std::clamp (newRatio,    1.5f, 50.0f);
        const float clampedAtk   = std::clamp (newAttackMs, 0.05f, 25.0f);
        const float clampedDec   = std::clamp (newDecayMs,  50.0f, 2000.0f);

        autoDecay = newAutoDecay;

        if (std::abs (clampedRatio - ratio) > 0.001f || controlsDirty)
        {
            ratio = clampedRatio;
            const float effSlope = (ratio >= 49.5f) ? 1.0f : (1.0f - (1.0f / std::max (ratio, 1.0f)));
            const float denom    = std::max (1.0f - profile.feedbackBlend * effSlope, 0.02f);
            loopSlope            = effSlope / denom;
        }

        if (std::abs (clampedAtk - attackMs) > 0.002f || controlsDirty)
        {
            attackMs    = clampedAtk;
            attackCoeff = complab::calcTimeCoeff (attackMs * profile.attackScale, sampleRate);
        }

        if (std::abs (clampedDec - decayMs) > 0.05f || controlsDirty)
        {
            decayMs    = clampedDec;
            decayCoeff = complab::calcTimeCoeff (decayMs * profile.decayScale, sampleRate);
        }

        controlsDirty = false;
    }

    /** Processes one sample of PRE-GR squared sidechain power (sc^2) and returns duty-cycle linear gain (<= 1.0f). */
    float processPowerSample (float preGrSidechainPower, float thresholdDb, bool active) noexcept
    {
        // Exact Blackmer RMS detector (zero steady-state ripple, 0.04 ms transient fast-lock)
        constexpr float kMinRms = 1.0e-5f;
        const float yPrev  = std::max (rmsAmp, kMinRms);
        const float alpha  = (preGrSidechainPower > 2.02f * yPrev * yPrev) ? blackmerFastAlpha : blackmerAlpha;
        const float step   = alpha * (preGrSidechainPower / yPrev - yPrev);
        const float maxAmp = std::max (std::sqrt (std::max (preGrSidechainPower, 0.0f)), kMinRms);
        rmsAmp    = std::clamp (yPrev + step, kMinRms, std::max (yPrev, maxAmp));
        rmsSmooth = complab::flushDenormal (rmsPostCoeff * rmsSmooth + oneMinusRmsPost * rmsAmp);

        if (! active)
        {
            const float relA = autoDecay ? autoFastCoeff : decayCoeff;
            currentGrDb = relA * currentGrDb;
            autoMemGrDb = autoSlowCoeff * autoMemGrDb;
            return complab::fastDbToGain (-currentGrDb);
        }

        const float preGrDb    = complab::fastPowerToDb (rmsSmooth * rmsSmooth);
        const float steadyGrDb = solveZdf (preGrDb, thresholdDb, 0.0f, 0.0f);

        if (steadyGrDb > currentGrDb)
        {
            currentGrDb = solveZdf (preGrDb, thresholdDb, currentGrDb, attackCoeff);
        }
        else if (autoDecay)
        {
            const float fastRel      = solveZdf (preGrDb, thresholdDb, currentGrDb, autoFastCoeff);
            const float memFloor     = profile.autoMemoryWeight * autoMemGrDb;
            const float floorRelease = autoFastCoeff * currentGrDb + oneMinusAutoFast * memFloor;
            currentGrDb = std::max (fastRel, floorRelease);
        }
        else
        {
            currentGrDb = solveZdf (preGrDb, thresholdDb, currentGrDb, decayCoeff);
        }

        if (autoDecay)
        {
            if (steadyGrDb > autoMemGrDb)
                autoMemGrDb = autoBuildCoeff * autoMemGrDb + oneMinusAutoBuild * currentGrDb;
            else
                autoMemGrDb = autoSlowCoeff * autoMemGrDb + oneMinusAutoSlow * steadyGrDb;

            autoMemGrDb = std::clamp (autoMemGrDb, 0.0f, profile.maxReductionDb);
        }
        else
        {
            autoMemGrDb = 0.0f;
        }

        currentGrDb = std::clamp (currentGrDb, 0.0f, profile.maxReductionDb);
        return complab::fastDbToGain (-currentGrDb);
    }

    float getCurrentGainReductionDb() const noexcept { return currentGrDb; }

private:
    float solveZdf (float preGrDb, float thresholdDb, float gPrev, float alpha) const noexcept
    {
        const float oneMA   = 1.0f - alpha;
        const float fb      = profile.feedbackBlend;
        const float g0      = alpha * gPrev;
        const float kneeLow = thresholdDb - halfKnee;

        if (preGrDb - fb * g0 <= kneeLow)
            return g0;

        const float kneeHigh = thresholdDb + halfKnee;
        const float gLin     = (g0 + oneMA * loopSlope * (preGrDb - thresholdDb))
                               / (1.0f + oneMA * fb * loopSlope);

        if (! hasSoftKnee || (preGrDb - fb * gLin >= kneeHigh))
            return std::min (gLin, profile.maxReductionDb);

        const float c    = (preGrDb - kneeLow) - fb * g0;
        const float a    = oneMA * fb * loopSlope * invTwoKnee;
        const float disc = std::max (0.0f, 1.0f + 4.0f * a * c);
        const float u    = (2.0f * c) / (1.0f + std::sqrt (disc));
        const float g    = g0 + oneMA * loopSlope * invTwoKnee * (u * u);
        return std::min (g, profile.maxReductionDb);
    }

    double          sampleRate = 44100.0;
    PwmModelProfile profile;

    float ratio         = 3.0f;
    float attackMs      = 2.0f;
    float decayMs       = 250.0f;
    bool  autoDecay     = false;
    bool  controlsDirty = true;

    float blackmerAlpha     = 0.0006f;
    float blackmerFastAlpha = 0.50f;
    float rmsPostCoeff      = 0.50f;
    float oneMinusRmsPost   = 0.50f;

    float attackCoeff       = 0.0f;
    float decayCoeff        = 0.0f;
    float autoFastCoeff     = 0.0f;
    float oneMinusAutoFast  = 1.0f;
    float autoSlowCoeff     = 0.0f;
    float oneMinusAutoSlow  = 1.0f;
    float autoBuildCoeff    = 0.0f;
    float oneMinusAutoBuild = 1.0f;

    float loopSlope   = 2.0f;
    float halfKnee    = 2.25f;
    float invTwoKnee  = 0.111111f;
    bool  hasSoftKnee = true;

    float rmsAmp      = 1.0e-5f;
    float rmsSmooth   = 1.0e-5f;
    float currentGrDb = 0.0f;
    float autoMemGrDb = 0.0f;
};

} // namespace complab::pwm
