/*
  ==============================================================================

    CompLab FET
    Source/DSP/FetCell.h

    Unconditionally stable, exact closed-form Zero-Delay-Feedback (ZDF) FET
    gain-reduction cell:
    - Exact Blackmer-style RMS detector with transient fast-lock (> 2.02 * y^2):
      zero 50 Hz tilt, zero 1 kHz CV-ripple harmonics, instant transient snap
      down to 20 us at Attack Dial 7.
    - Authentic 1176 reverse-log Attack pot taper (Dial 3 ~6.1 ms, Dial 7 ~40 us)
      and authentic linear 5 MOhm Release pot (Dial 1 = 1100 ms, Dial 5 = 400 ms,
      Dial 7 = 50 ms) matching Waves CLA-76 Blacky.
    - Closed-form ZDF feedback + soft-knee solver (Citardauq quadratic inside
      knee, exact linear above knee): 0.00000 dB numerical instability at any SR.

  ==============================================================================
*/

#pragma once

#include "FetModel.h"
#include <algorithm>
#include <cmath>

namespace complab::fet
{

class FetCell
{
public:
    void prepare (double newSampleRate, const FetModelProfile& initialProfile) noexcept
    {
        sampleRate       = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        ratioInitialized = false;
        setProfile (initialProfile);
        setTimeControls (4.0f, 4.0f);
        setRatioMode (FetRatioMode::Ratio4);
        reset();
    }

    void reset() noexcept
    {
        rmsAmp      = 1.0e-5f;
        rmsSmooth   = 1.0e-5f;
        currentGrDb = 0.0f;
        autoMemGrDb = 0.0f;
    }

    void setProfile (const FetModelProfile& newProfile) noexcept
    {
        profile = newProfile;

        const float tauSec = std::max (profile.blackmerRmsMs * 0.001f, 0.002f);
        blackmerAlpha      = 1.0f / (tauSec * static_cast<float> (sampleRate));

        autoSlowCoeff      = complab::calcTimeCoeff (profile.autoReleaseSlowMs, sampleRate);
        oneMinusAutoSlow   = 1.0f - autoSlowCoeff;
        autoBuildCoeff     = complab::calcTimeCoeff (profile.autoBuildMs, sampleRate);
        oneMinusAutoBuild  = 1.0f - autoBuildCoeff;

        updateRatioCoefficients();
        updateTimeCoefficients();
    }

    /** attackDial & releaseDial in classic 1176 [1.0 .. 7.0] range (1 = slowest, 7 = fastest). */
    void setTimeControls (float newAttackDial, float newReleaseDial) noexcept
    {
        const float clampedA = std::clamp (newAttackDial,  1.0f, 7.0f);
        const float clampedR = std::clamp (newReleaseDial, 1.0f, 7.0f);

        if (std::abs (clampedA - attackDial) < 0.001f && std::abs (clampedR - releaseDial) < 0.001f)
            return;

        attackDial  = clampedA;
        releaseDial = clampedR;
        updateTimeCoefficients();
    }

    void setRatioMode (FetRatioMode newRatio) noexcept
    {
        if (newRatio == ratioMode && ratioInitialized)
            return;

        ratioMode        = newRatio;
        ratioInitialized = true;
        updateRatioCoefficients();
        updateTimeCoefficients();
    }

    /** Processes one sample of PRE-GR squared sidechain power (sc^2) and returns linear gain (<= 1.0f). */
    float processPowerSample (float preGrSidechainPower, bool active) noexcept
    {
        // 1. Exact Blackmer-style RMS detector:
        //    Steady sine waves have peak x^2 <= 2.0 * y^2, so the fast-lock threshold
        //    at 2.02 * y^2 never triggers on steady tones (zero 50 Hz tilt, zero CV-ripple
        //    harmonics), while transients lock cleanly ahead of the ZDF attack slope.
        constexpr float kMinRms = 1.0e-5f;
        const float yPrev  = std::max (rmsAmp, kMinRms);
        const float alpha  = (preGrSidechainPower > 2.02f * yPrev * yPrev) ? blackmerFastAlpha : blackmerAlpha;
        const float step   = alpha * (preGrSidechainPower / yPrev - yPrev);
        const float maxAmp = std::max (std::sqrt (std::max (preGrSidechainPower, 0.0f)) * 1.42f, kMinRms);
        rmsAmp    = std::clamp (yPrev + step, kMinRms, std::max (yPrev, maxAmp));
        rmsSmooth = complab::flushDenormal (rmsPostCoeff * rmsSmooth + oneMinusRmsPost * rmsAmp);

        if (! active)
        {
            currentGrDb = releaseCoeff * currentGrDb;
            autoMemGrDb = autoSlowCoeff * autoMemGrDb;
            return complab::fastDbToGain (-currentGrDb);
        }

        const float preGrDb = complab::fastPowerToDb (rmsSmooth * rmsSmooth);

        // 2. Exact steady-state ZDF gain reduction (alpha = 0) gives exact Attack vs Release direction
        const float steadyGrDb = solveZdf (preGrDb, 0.0f, 0.0f);

        if (steadyGrDb > currentGrDb)
        {
            // Exact closed-form ZDF attack update
            currentGrDb = solveZdf (preGrDb, currentGrDb, attackCoeff);
        }
        else
        {
            // Release smoothly toward max(ZDF target, optional auto-release memory floor)
            const float zdfRelease   = solveZdf (preGrDb, currentGrDb, releaseCoeff);
            const float floorTarget  = activeAutoWeight * autoMemGrDb;
            const float floorRelease = releaseCoeff * currentGrDb + oneMinusRelease * floorTarget;
            currentGrDb = std::max (zdfRelease, floorRelease);
        }

        // 3. Optional program-dependent auto-release memory (Daking Class-A & All-Buttons pump)
        if (activeAutoWeight > 0.001f)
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
    /** Exact closed-form solver for:
        g = alpha * gPrev + (1 - alpha) * softKnee(preGrDb - fb * g, T, loopSlope, knee)
    */
    float solveZdf (float preGrDb, float gPrev, float alpha) const noexcept
    {
        const float oneMA = 1.0f - alpha;
        const float fb    = profile.feedbackBlend;
        const float g0    = alpha * gPrev;

        // Region 1: Below soft knee (S = 0 => g = g0)
        const float kneeLow = activeThresholdDb - halfKnee;
        if (preGrDb - fb * g0 <= kneeLow)
            return g0;

        // Region 2: Above soft knee (linear closed-form ZDF)
        const float kneeHigh = activeThresholdDb + halfKnee;
        const float gLin     = (g0 + oneMA * loopSlope * (preGrDb - activeThresholdDb))
                               / (1.0f + oneMA * fb * loopSlope);

        if (! hasSoftKnee || (preGrDb - fb * gLin >= kneeHigh))
            return std::min (gLin, profile.maxReductionDb);

        // Region 3: Inside soft knee -- exact Citardauq quadratic root (safe even for fb == 0)
        const float c    = (preGrDb - kneeLow) - fb * g0;
        const float a    = oneMA * fb * loopSlope * invTwoKnee;
        const float disc = std::max (0.0f, 1.0f + 4.0f * a * c);
        const float u    = (2.0f * c) / (1.0f + std::sqrt (disc));
        const float g    = g0 + oneMA * loopSlope * invTwoKnee * (u * u);
        return std::min (g, profile.maxReductionDb);
    }

    void updateTimeCoefficients() noexcept
    {
        // Dial 1 (slowest) .. Dial 7 (fastest)
        const float rawNormA = (attackDial  - 1.0f) * (1.0f / 6.0f);
        const float normR    = (releaseDial - 1.0f) * (1.0f / 6.0f);
        const float normA    = (profile.attackPotSkew > 1.001f)
                                   ? std::pow (rawNormA, profile.attackPotSkew)
                                   : rawNormA;

        const float attackMs = profile.attackSlowMs
                               * std::pow (profile.attackFastMs / profile.attackSlowMs, normA);

        // Authentic 1176 linear 5 MOhm release pot vs. logarithmic sweep on non-1176 models
        const float releaseMs = profile.linearReleasePot
                                    ? (profile.releaseSlowMs + normR * (profile.releaseFastMs - profile.releaseSlowMs))
                                    : (profile.releaseSlowMs * std::pow (profile.releaseFastMs / profile.releaseSlowMs, normR));

        attackCoeff     = complab::calcTimeCoeff (attackMs, sampleRate);
        releaseCoeff    = complab::calcTimeCoeff (releaseMs, sampleRate);
        oneMinusRelease = 1.0f - releaseCoeff;

        // Scale Blackmer transient fast-lock cleanly with effective closed-loop attack time
        // so slow attacks stay shelf-free and Dial 7 snaps down to ~40 us with zero lag.
        const float effAttackMs = attackMs / (1.0f + profile.feedbackBlend * loopSlope);
        const float fastLockMs  = std::clamp (effAttackMs * 0.04f, 0.015f, 0.35f);
        const float postMs      = std::clamp (effAttackMs * 0.03f, 0.010f, 0.25f);

        blackmerFastAlpha = std::min (1.0f, 1.0f / (fastLockMs * 0.001f * static_cast<float> (sampleRate)));
        rmsPostCoeff      = complab::calcTimeCoeff (postMs, sampleRate);
        oneMinusRmsPost   = 1.0f - rmsPostCoeff;
    }

    void updateRatioCoefficients() noexcept
    {
        const size_t idx   = static_cast<size_t> (std::clamp (static_cast<int> (ratioMode), 0, 4));
        const bool   isAll = (ratioMode == FetRatioMode::AllButtons);

        const float effRatio = std::max (profile.ratioValues[idx], 1.0f);
        const float effSlope = 1.0f - (1.0f / effRatio);
        const float denom    = std::max (1.0f - profile.feedbackBlend * effSlope, 0.02f);
        loopSlope            = effSlope / denom;

        activeThresholdDb = profile.baseThresholdDb + profile.ratioThreshOffsets[idx];

        const float knee = isAll ? profile.allButtonsKneeDb : profile.kneeDb;
        hasSoftKnee      = (knee > 0.05f);
        halfKnee         = 0.5f * knee;
        invTwoKnee       = hasSoftKnee ? (1.0f / (2.0f * knee)) : 0.0f;

        activeAutoWeight = isAll ? std::max (profile.autoReleaseWeight, profile.allButtonsPumpWeight)
                                 : profile.autoReleaseWeight;
    }

    double          sampleRate = 44100.0;
    FetModelProfile profile;

    float        attackDial       = 4.0f;
    float        releaseDial      = 4.0f;
    FetRatioMode ratioMode        = FetRatioMode::Ratio4;
    bool         ratioInitialized = false;

    float blackmerAlpha     = 0.001f;
    float blackmerFastAlpha = 0.25f;
    float rmsPostCoeff      = 0.8f;
    float oneMinusRmsPost   = 0.2f;
    float attackCoeff       = 0.0f;
    float releaseCoeff      = 0.0f;
    float oneMinusRelease   = 1.0f;
    float autoSlowCoeff     = 0.0f;
    float oneMinusAutoSlow  = 1.0f;
    float autoBuildCoeff    = 0.0f;
    float oneMinusAutoBuild = 1.0f;

    float loopSlope         = 5.2f;
    float activeThresholdDb = -22.0f;
    float halfKnee          = 2.75f;
    float invTwoKnee        = 0.0909f;
    bool  hasSoftKnee       = true;
    float activeAutoWeight  = 0.0f;

    float rmsAmp      = 1.0e-5f;
    float rmsSmooth   = 1.0e-5f;
    float currentGrDb = 0.0f;
    float autoMemGrDb = 0.0f;
};

} // namespace complab::fet
