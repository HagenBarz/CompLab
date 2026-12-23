/*
  ==============================================================================

    CompLab 33609
    Source/DSP/Diode33609Cell.h

    Exact closed-form 100%-feedback ZDF Diode-Bridge Compressor cell PLUS
    independent post-compressor Diode Peak Limiter cell:
    - Blackmer / THAT-style RMS detector for flat 50 Hz..8 kHz sidechain
      response (zero 50 Hz ripple, fast transient lock-on)
    - Authentic diode-bridge soft knee & ratio curve (~2.4:1 @ 3:1 setting)
    - Authentic 6-step Neve 33609 Recovery on BOTH Compressor (100/400/800/1500/A1/A2)
      and Peak Limiter (50/100/200/800/A1/A2)

  ==============================================================================
*/

#pragma once

#include "Diode33609Model.h"
#include <algorithm>
#include <cmath>

namespace complab::diode33609
{

class Diode33609Cell
{
public:
    void prepare (double newSampleRate, const Diode33609ModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        setControls (3.0f, false, CompRecoveryStep::Ms400, false, LimRecoveryStep::Ms200);
        reset();
    }

    void reset() noexcept
    {
        compRmsAmp    = 1.0e-5f;
        compRmsSmooth = 1.0e-5f;
        compGrDb      = 0.0f;
        compMemGrDb   = 0.0f;
        limPeakEnv    = 0.0f;
        limGrDb       = 0.0f;
        limMemGrDb    = 0.0f;
    }

    void setProfile (const Diode33609ModelProfile& newProfile) noexcept
    {
        profile = newProfile;
        const float fs = static_cast<float> (sampleRate);

        const float tauSec = std::max (profile.blackmerRmsMs * 0.001f, 0.002f);
        blackmerAlpha      = 1.0f / (tauSec * fs);
        blackmerFastAlpha  = std::min (1.0f / (0.0012f * fs), 0.90f);
        rmsPostCoeff       = complab::calcTimeCoeff (1.0f, sampleRate);
        oneMinusRmsPost    = 1.0f - rmsPostCoeff;

        // Compressor A1 / A2 constants
        a1FastCoeff     = complab::calcTimeCoeff (profile.a1FastMs,  sampleRate);
        a1BuildCoeff    = complab::calcTimeCoeff (profile.a1BuildMs, sampleRate);
        oneMinusA1Build = 1.0f - a1BuildCoeff;
        a1SlowCoeff     = complab::calcTimeCoeff (profile.a1SlowMs,  sampleRate);
        oneMinusA1Slow  = 1.0f - a1SlowCoeff;

        a2FastCoeff     = complab::calcTimeCoeff (profile.a2FastMs,  sampleRate);
        a2BuildCoeff    = complab::calcTimeCoeff (profile.a2BuildMs, sampleRate);
        oneMinusA2Build = 1.0f - a2BuildCoeff;
        a2SlowCoeff     = complab::calcTimeCoeff (profile.a2SlowMs,  sampleRate);
        oneMinusA2Slow  = 1.0f - a2SlowCoeff;

        // Limiter A1 / A2 constants
        limA1FastCoeff     = complab::calcTimeCoeff (profile.limA1FastMs,  sampleRate);
        limA1BuildCoeff    = complab::calcTimeCoeff (profile.limA1BuildMs, sampleRate);
        oneMinusLimA1Build = 1.0f - limA1BuildCoeff;
        limA1SlowCoeff     = complab::calcTimeCoeff (profile.limA1SlowMs,  sampleRate);
        oneMinusLimA1Slow  = 1.0f - limA1SlowCoeff;

        limA2FastCoeff     = complab::calcTimeCoeff (profile.limA2FastMs,  sampleRate);
        limA2BuildCoeff    = complab::calcTimeCoeff (profile.limA2BuildMs, sampleRate);
        oneMinusLimA2Build = 1.0f - limA2BuildCoeff;
        limA2SlowCoeff     = complab::calcTimeCoeff (profile.limA2SlowMs,  sampleRate);
        oneMinusLimA2Slow  = 1.0f - limA2SlowCoeff;

        // Clean peak limiter smoothing (0.6 ms decay prevents 1 kHz half-wave ripple)
        limPeakDecayCoeff = complab::calcTimeCoeff (0.6f, sampleRate);

        compHalfKnee   = 0.5f * profile.compKneeDb;
        compInvTwoKnee = (profile.compKneeDb > 0.05f) ? (1.0f / (2.0f * profile.compKneeDb)) : 0.0f;
        limHalfKnee    = 0.5f * profile.limKneeDb;
        limInvTwoKnee  = (profile.limKneeDb > 0.05f) ? (1.0f / (2.0f * profile.limKneeDb)) : 0.0f;

        const float limEffSlope = 1.0f - (1.0f / std::max (profile.limRatio, 1.0f));
        limLoopSlope            = limEffSlope / std::max (1.0f - limEffSlope, 0.02f);

        controlsDirty = true;
    }

    void setControls (float            newCompRatio,
                      bool             newCompSlowAttack,
                      CompRecoveryStep newCompRecStep,
                      bool             newLimSlowAttack,
                      LimRecoveryStep  newLimRecStep) noexcept
    {
        const float clampedRatio = std::clamp (newCompRatio, 1.1f, 6.0f);

        if (std::abs (clampedRatio - compRatio) > 0.001f || controlsDirty)
        {
            compRatio = clampedRatio;
            const float effRatio = 1.0f + (compRatio - 1.0f) * profile.compRatioSoftness;
            const float effSlope = 1.0f - (1.0f / std::max (effRatio, 1.01f));
            compLoopSlope        = effSlope / std::max (1.0f - effSlope, 0.02f);
        }

        if (newCompSlowAttack != compSlowAttack || controlsDirty)
        {
            compSlowAttack = newCompSlowAttack;
            compAtkCoeff   = complab::calcTimeCoeff (compSlowAttack ? profile.compSlowAttackMs
                                                                    : profile.compFastAttackMs,
                                                     sampleRate);
        }

        if (newCompRecStep != compRecStep || controlsDirty)
        {
            compRecStep  = newCompRecStep;
            const float fixedMs = getCompRecoveryFixedMs (compRecStep);
            compRecCoeff = complab::calcTimeCoeff (fixedMs * profile.compRecoveryScale, sampleRate);
        }

        if (newLimSlowAttack != limSlowAttack || controlsDirty)
        {
            limSlowAttack = newLimSlowAttack;
            limAtkCoeff   = complab::calcTimeCoeff (limSlowAttack ? profile.limSlowAttackMs
                                                                  : profile.limFastAttackMs,
                                                    sampleRate);
        }

        if (newLimRecStep != limRecStep || controlsDirty)
        {
            limRecStep  = newLimRecStep;
            const float fixedMs = getLimRecoveryFixedMs (limRecStep);
            limRecCoeff = complab::calcTimeCoeff (fixedMs * profile.compRecoveryScale, sampleRate);
        }

        controlsDirty = false;
    }

    /** Stage 1: 100%-feedback ZDF Diode-Bridge Compressor. Returns linear gain (<= 1.0f). */
    inline float processCompPowerSample (float preGrPower, float thresholdDb, bool active) noexcept
    {
        constexpr float kMinRms = 1.0e-5f;
        const float yPrev  = std::max (compRmsAmp, kMinRms);
        const float alpha  = (preGrPower > 2.02f * yPrev * yPrev) ? blackmerFastAlpha : blackmerAlpha;
        const float step   = alpha * (preGrPower / yPrev - yPrev);
        const float maxAmp = std::max (std::sqrt (std::max (preGrPower, 0.0f)) * 1.42f, kMinRms);
        compRmsAmp    = std::clamp (yPrev + step, kMinRms, std::max (yPrev, maxAmp));
        compRmsSmooth = complab::flushDenormal (rmsPostCoeff * compRmsSmooth + oneMinusRmsPost * compRmsAmp);

        const bool isAuto = (compRecStep == CompRecoveryStep::A1 || compRecStep == CompRecoveryStep::A2);
        const bool isA2   = (compRecStep == CompRecoveryStep::A2);

        if (! active)
        {
            const float relA = isAuto ? (isA2 ? a2FastCoeff : a1FastCoeff) : compRecCoeff;
            compGrDb    = complab::flushDenormal (relA * compGrDb);
            compMemGrDb = complab::flushDenormal (a1SlowCoeff * compMemGrDb);
            return complab::fastDbToGain (-compGrDb);
        }

        const float preGrDb    = complab::fastPowerToDb (compRmsSmooth * compRmsSmooth);
        const float steadyGrDb = solveFeedbackZdf (preGrDb, thresholdDb, compLoopSlope,
                                                   compHalfKnee, compInvTwoKnee, profile.maxCompGrDb,
                                                   0.0f, 0.0f);

        if (steadyGrDb > compGrDb)
        {
            compGrDb = solveFeedbackZdf (preGrDb, thresholdDb, compLoopSlope,
                                         compHalfKnee, compInvTwoKnee, profile.maxCompGrDb,
                                         compGrDb, compAtkCoeff);
        }
        else if (isAuto)
        {
            const float fastA   = isA2 ? a2FastCoeff : a1FastCoeff;
            const float fastRel = solveFeedbackZdf (preGrDb, thresholdDb, compLoopSlope,
                                                    compHalfKnee, compInvTwoKnee, profile.maxCompGrDb,
                                                    compGrDb, fastA);
            compGrDb = std::max (fastRel, compMemGrDb);
        }
        else
        {
            compGrDb = solveFeedbackZdf (preGrDb, thresholdDb, compLoopSlope,
                                         compHalfKnee, compInvTwoKnee, profile.maxCompGrDb,
                                         compGrDb, compRecCoeff);
        }

        if (isAuto)
        {
            const float bA  = isA2 ? a2BuildCoeff    : a1BuildCoeff;
            const float b1M = isA2 ? oneMinusA2Build : oneMinusA1Build;
            const float sA  = isA2 ? a2SlowCoeff     : a1SlowCoeff;
            const float s1M = isA2 ? oneMinusA2Slow  : oneMinusA1Slow;

            if (compGrDb > compMemGrDb)
                compMemGrDb = bA * compMemGrDb + b1M * compGrDb;
            else
                compMemGrDb = sA * compMemGrDb + s1M * steadyGrDb;

            compMemGrDb = std::clamp (complab::flushDenormal (compMemGrDb), 0.0f, profile.maxCompGrDb);
        }
        else
        {
            compMemGrDb = 0.0f;
        }

        compGrDb = std::clamp (compGrDb, 0.0f, profile.maxCompGrDb);
        return complab::fastDbToGain (-compGrDb);
    }

    /** Stage 2: Post-Compressor Diode Peak Limiter (with 6-step Recovery incl. A1/A2). */
    inline float processLimPowerSample (float postCompPower, float limThresholdDb, bool limitActive) noexcept
    {
        limPeakEnv = (postCompPower > limPeakEnv)
                         ? postCompPower
                         : complab::flushDenormal (limPeakDecayCoeff * limPeakEnv + (1.0f - limPeakDecayCoeff) * postCompPower);

        const bool isAuto = (limRecStep == LimRecoveryStep::A1 || limRecStep == LimRecoveryStep::A2);
        const bool isA2   = (limRecStep == LimRecoveryStep::A2);

        if (! limitActive)
        {
            const float relA = isAuto ? (isA2 ? limA2FastCoeff : limA1FastCoeff) : limRecCoeff;
            limGrDb    = complab::flushDenormal (relA * limGrDb);
            limMemGrDb = complab::flushDenormal (limA1SlowCoeff * limMemGrDb);
            return complab::fastDbToGain (-limGrDb);
        }

        const float preLimDb   = complab::fastPowerToDb (limPeakEnv);
        const float steadyGrDb = solveFeedbackZdf (preLimDb, limThresholdDb, limLoopSlope,
                                                   limHalfKnee, limInvTwoKnee, profile.maxLimGrDb,
                                                   0.0f, 0.0f);

        if (steadyGrDb > limGrDb)
        {
            limGrDb = solveFeedbackZdf (preLimDb, limThresholdDb, limLoopSlope,
                                        limHalfKnee, limInvTwoKnee, profile.maxLimGrDb,
                                        limGrDb, limAtkCoeff);
        }
        else if (isAuto)
        {
            const float fastA   = isA2 ? limA2FastCoeff : limA1FastCoeff;
            const float fastRel = solveFeedbackZdf (preLimDb, limThresholdDb, limLoopSlope,
                                                    limHalfKnee, limInvTwoKnee, profile.maxLimGrDb,
                                                    limGrDb, fastA);
            limGrDb = std::max (fastRel, limMemGrDb);
        }
        else
        {
            limGrDb = solveFeedbackZdf (preLimDb, limThresholdDb, limLoopSlope,
                                        limHalfKnee, limInvTwoKnee, profile.maxLimGrDb,
                                        limGrDb, limRecCoeff);
        }

        if (isAuto)
        {
            const float bA  = isA2 ? limA2BuildCoeff    : limA1BuildCoeff;
            const float b1M = isA2 ? oneMinusLimA2Build : oneMinusLimA1Build;
            const float sA  = isA2 ? limA2SlowCoeff     : limA1SlowCoeff;
            const float s1M = isA2 ? oneMinusLimA2Slow  : oneMinusLimA1Slow;

            if (limGrDb > limMemGrDb)
                limMemGrDb = bA * limMemGrDb + b1M * limGrDb;
            else
                limMemGrDb = sA * limMemGrDb + s1M * steadyGrDb;

            limMemGrDb = std::clamp (complab::flushDenormal (limMemGrDb), 0.0f, profile.maxLimGrDb);
        }
        else
        {
            limMemGrDb = 0.0f;
        }

        limGrDb = std::clamp (limGrDb, 0.0f, profile.maxLimGrDb);
        return complab::fastDbToGain (-limGrDb);
    }

    float getCompGrDb() const noexcept  { return compGrDb; }
    float getLimGrDb() const noexcept   { return limGrDb; }
    float getTotalGrDb() const noexcept { return compGrDb + limGrDb; }

private:
    static float solveFeedbackZdf (float preGrDb,
                                   float thresholdDb,
                                   float loopSlope,
                                   float halfKnee,
                                   float invTwoKnee,
                                   float maxGrDb,
                                   float gPrev,
                                   float alpha) noexcept
    {
        const float oneMA   = 1.0f - alpha;
        const float g0      = alpha * gPrev;
        const float kneeLow = thresholdDb - halfKnee;

        if (preGrDb - g0 <= kneeLow)
            return g0;

        const float kneeHigh = thresholdDb + halfKnee;
        const float gLin     = (g0 + oneMA * loopSlope * (preGrDb - thresholdDb))
                               / (1.0f + oneMA * loopSlope);

        if (invTwoKnee <= 0.0f || (preGrDb - gLin >= kneeHigh))
            return std::min (gLin, maxGrDb);

        const float c    = (preGrDb - kneeLow) - g0;
        const float a    = oneMA * loopSlope * invTwoKnee;
        const float disc = std::max (0.0f, 1.0f + 4.0f * a * c);
        const float u    = (2.0f * c) / (1.0f + std::sqrt (disc));
        const float g    = g0 + oneMA * loopSlope * invTwoKnee * (u * u);
        return std::min (g, maxGrDb);
    }

    double                 sampleRate = 44100.0;
    Diode33609ModelProfile profile;

    float            compRatio      = 3.0f;
    bool             compSlowAttack = false;
    CompRecoveryStep compRecStep    = CompRecoveryStep::Ms400;
    bool             limSlowAttack  = false;
    LimRecoveryStep  limRecStep     = LimRecoveryStep::Ms200;
    bool             controlsDirty  = true;

    float blackmerAlpha     = 0.001f;
    float blackmerFastAlpha = 0.02f;
    float rmsPostCoeff      = 0.98f;
    float oneMinusRmsPost   = 0.02f;

    float compAtkCoeff      = 0.0f;
    float compRecCoeff      = 0.0f;

    float a1FastCoeff       = 0.0f;
    float a1BuildCoeff      = 0.0f;
    float oneMinusA1Build   = 1.0f;
    float a1SlowCoeff       = 0.0f;
    float oneMinusA1Slow    = 1.0f;

    float a2FastCoeff       = 0.0f;
    float a2BuildCoeff      = 0.0f;
    float oneMinusA2Build   = 1.0f;
    float a2SlowCoeff       = 0.0f;
    float oneMinusA2Slow    = 1.0f;

    float limA1FastCoeff     = 0.0f;
    float limA1BuildCoeff    = 0.0f;
    float oneMinusLimA1Build = 1.0f;
    float limA1SlowCoeff     = 0.0f;
    float oneMinusLimA1Slow  = 1.0f;

    float limA2FastCoeff     = 0.0f;
    float limA2BuildCoeff    = 0.0f;
    float oneMinusLimA2Build = 1.0f;
    float limA2SlowCoeff     = 0.0f;
    float oneMinusLimA2Slow  = 1.0f;

    float compLoopSlope     = 1.44f;
    float compHalfKnee      = 4.25f;
    float compInvTwoKnee    = 0.0588f;

    float limPeakDecayCoeff = 0.96f;
    float limAtkCoeff       = 0.0f;
    float limRecCoeff       = 0.0f;
    float limLoopSlope      = 19.0f;
    float limHalfKnee       = 0.9f;
    float limInvTwoKnee     = 0.278f;

    float compRmsAmp        = 1.0e-5f;
    float compRmsSmooth     = 1.0e-5f;
    float compGrDb          = 0.0f;
    float compMemGrDb       = 0.0f;
    float limPeakEnv        = 0.0f;
    float limGrDb           = 0.0f;
    float limMemGrDb        = 0.0f;
};

} // namespace complab::diode33609
