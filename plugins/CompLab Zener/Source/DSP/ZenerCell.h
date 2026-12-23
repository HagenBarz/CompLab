/*
  ==============================================================================

    CompLab Zener
    Source/DSP/ZenerCell.h

    Exact closed-form 100%-feedback ZDF Zener Diode-Bridge cell supporting:
    - Exact Blackmer True-RMS detector with transient fast-lock (> 2.02 * y^2):
      zero 50 Hz bass ripple tilt, zero 2*f0 H3 detector bleed, agile 1..50 ms attack
    - COMP  (~2.1:1 classic British punch)
    - LIMIT (~20:1 aggressive Zener limiting)
    - THD   (0 dB GR - pure Zener harmonic coloration stage!)
    - Feedback-compensated Attack (1..50 ms) & 6 stepped EMI TG12413 Recovery speeds

  ==============================================================================
*/

#pragma once

#include "ZenerModel.h"
#include <algorithm>
#include <cmath>

namespace complab::zener
{

class ZenerCell
{
public:
    void prepare (double newSampleRate, const ZenerModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        setControls (ZenerMode::Comp, 8.0f, 2);
        reset();
    }

    void reset() noexcept
    {
        rmsAmp      = 1.0e-5f;
        rmsSmooth   = 1.0e-5f;
        currentGrDb = 0.0f;
    }

    void setProfile (const ZenerModelProfile& newProfile) noexcept
    {
        profile = newProfile;

        const float tauSec = std::max (profile.blackmerRmsMs * 0.001f, 0.010f);
        blackmerAlpha      = 1.0f / (tauSec * static_cast<float> (sampleRate));
        blackmerFastAlpha  = std::min (1.0f, 1.0f / (0.00035f * static_cast<float> (sampleRate)));
        rmsPostCoeff       = complab::calcTimeCoeff (0.35f, sampleRate);
        oneMinusRmsPost    = 1.0f - rmsPostCoeff;

        controlsDirty = true;
    }

    void setControls (ZenerMode newMode, float newAttackMs, int newRecoveryIdx) noexcept
    {
        const float clampedAtk = std::clamp (newAttackMs, 1.0f, 50.0f);
        const int   clampedRec = std::clamp (newRecoveryIdx, 0, 5);

        if (newMode != mode || controlsDirty)
        {
            mode = newMode;
            const bool isLim   = (mode == ZenerMode::Limit);
            const float ratio  = isLim ? profile.limitRatio : profile.compRatio;
            const float kneeDb = isLim ? profile.limitKneeDb : profile.compKneeDb;
            const float eff    = 1.0f - (1.0f / std::max (ratio, 1.0f));
            loopSlope          = eff / std::max (1.0f - eff, 0.02f); // 100% feedback
            halfKnee           = 0.5f * kneeDb;
            invTwoKnee         = (kneeDb > 0.05f) ? (1.0f / (2.0f * kneeDb)) : 0.0f;
        }

        if (std::abs (clampedAtk - attackMs) > 0.005f || controlsDirty)
        {
            attackMs    = clampedAtk;
            attackCoeff = complab::calcTimeCoeff (attackMs * profile.attackScale, sampleRate);
        }

        if (clampedRec != recoveryIdx || controlsDirty)
        {
            recoveryIdx  = clampedRec;
            const float recMs = kZenerRecoveryMs[static_cast<size_t> (recoveryIdx)] * profile.releaseScale;
            releaseCoeff = complab::calcTimeCoeff (recMs, sampleRate);
        }

        controlsDirty = false;
    }

    /** Processes one sample of PRE-GR squared sidechain power (sc^2) and returns linear gain (<= 1.0f). */
    float processPowerSample (float preGrPower, bool active) noexcept
    {
        // Exact Blackmer RMS detector (zero steady-state ripple, instant transient fast-lock)
        constexpr float kMinRms = 1.0e-5f;
        const float yPrev  = std::max (rmsAmp, kMinRms);
        const float alpha  = (preGrPower > 2.02f * yPrev * yPrev) ? blackmerFastAlpha : blackmerAlpha;
        const float step   = alpha * (preGrPower / yPrev - yPrev);
        const float maxAmp = std::max (std::sqrt (std::max (preGrPower, 0.0f)), kMinRms);
        rmsAmp    = std::clamp (yPrev + step, kMinRms, std::max (yPrev, maxAmp));
        rmsSmooth = complab::flushDenormal (rmsPostCoeff * rmsSmooth + oneMinusRmsPost * rmsAmp);

        // In THD mode (or when bypassed), smoothly release any residual GR back to 0 dB
        if (! active || mode == ZenerMode::Thd)
        {
            currentGrDb = releaseCoeff * currentGrDb;
            return complab::fastDbToGain (-currentGrDb);
        }

        const float preGrDb    = complab::fastPowerToDb (rmsSmooth * rmsSmooth);
        const float steadyGrDb = solveFeedbackZdf (preGrDb, 0.0f, 0.0f);
        const float coeff      = (steadyGrDb > currentGrDb) ? attackCoeff : releaseCoeff;

        currentGrDb = std::clamp (solveFeedbackZdf (preGrDb, currentGrDb, coeff),
                                  0.0f,
                                  profile.maxReductionDb);

        return complab::fastDbToGain (-currentGrDb);
    }

    float getCurrentGainReductionDb() const noexcept { return currentGrDb; }

private:
    float solveFeedbackZdf (float preGrDb, float gPrev, float alpha) const noexcept
    {
        const float oneMA   = 1.0f - alpha;
        const float g0      = alpha * gPrev;
        const float kneeLow = profile.fixedThreshDb - halfKnee;

        if (preGrDb - g0 <= kneeLow)
            return g0;

        const float kneeHigh = profile.fixedThreshDb + halfKnee;
        const float gLin     = (g0 + oneMA * loopSlope * (preGrDb - profile.fixedThreshDb))
                               / (1.0f + oneMA * loopSlope);

        if (invTwoKnee <= 0.0f || (preGrDb - gLin >= kneeHigh))
            return std::min (gLin, profile.maxReductionDb);

        const float c    = (preGrDb - kneeLow) - g0;
        const float a    = oneMA * loopSlope * invTwoKnee;
        const float disc = std::max (0.0f, 1.0f + 4.0f * a * c);
        const float u    = (2.0f * c) / (1.0f + std::sqrt (disc));
        const float g    = g0 + oneMA * loopSlope * invTwoKnee * (u * u);
        return std::min (g, profile.maxReductionDb);
    }

    double            sampleRate = 44100.0;
    ZenerModelProfile profile;

    ZenerMode mode          = ZenerMode::Comp;
    float     attackMs      = 8.0f;
    int       recoveryIdx   = 2;
    bool      controlsDirty = true;

    float blackmerAlpha     = 0.0006f;
    float blackmerFastAlpha = 0.06f;
    float rmsPostCoeff      = 0.94f;
    float oneMinusRmsPost   = 0.06f;

    float attackCoeff       = 0.0f;
    float releaseCoeff      = 0.0f;
    float loopSlope         = 1.1f;
    float halfKnee          = 1.75f;
    float invTwoKnee        = 1.0f / 7.0f;

    float rmsAmp            = 1.0e-5f;
    float rmsSmooth         = 1.0e-5f;
    float currentGrDb       = 0.0f;
};

} // namespace complab::zener
