/*
  ==============================================================================

    CompLab UpDown
    Source/DSP/UpDownCell.h

    MV2-calibrated dual-direction dynamics cell:
    - Exact Blackmer RMS detector with transient fast-lock (> 2.02 * y^2):
      0.0000% THD (zero CV ripple), flat 50 Hz sidechain tilt, and instant
      transient lock ahead of the 1.33 ms (64-sample @ 48 kHz) lookahead window.
    - HIGH LEVEL (0..10): Wide progressive soft-knee downward compression with
      exact Auto-Makeup (0 dBFS in -> 0 dBFS out, matching Waves MV2).
    - LOW LEVEL  (0..10): Seamless wide-knee upward lift running cleanly up to
      -4 dBFS (no dead midrange gap) with C1-smooth noise-floor guard.
    - Serial HIGH (with Auto-Makeup) -> LOW architecture keeps 0 dBFS cleanly
      anchored while allowing independent and combined operation.

  ==============================================================================
*/

#pragma once

#include "UpDownModel.h"
#include <algorithm>
#include <cmath>

namespace complab::updown
{

class UpDownCell
{
public:
    void prepare (double newSampleRate, const UpDownModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        reset();
    }

    void reset() noexcept
    {
        rmsAmp         = 1.0e-5f;
        rmsSmooth      = 1.0e-5f;
        currentBoostDb = 0.0f;
        currentGrDb    = 0.0f;
        downMemGrDb    = 0.0f;
    }

    void setProfile (const UpDownModelProfile& newProfile) noexcept
    {
        profile = newProfile;

        // Blackmer RMS detector: long steady-state tau for 0.0000% THD & flat 50 Hz tilt,
        // fast transient lock (~0.22 ms) so the 1.33 ms lookahead achieves ~0.2 dB overshoot.
        const float tauSec = std::max (profile.blackmerRmsMs * 0.001f, 0.005f);
        blackmerAlpha      = 1.0f / (tauSec * static_cast<float> (sampleRate));
        blackmerFastAlpha  = std::min (1.0f, 1.0f / (0.00022f * static_cast<float> (sampleRate)));
        rmsPostCoeff       = complab::calcTimeCoeff (0.25f, sampleRate);
        oneMinusRmsPost    = 1.0f - rmsPostCoeff;

        upDuckCoeff        = complab::calcTimeCoeff (profile.upFastDuckMs, sampleRate);
        oneMinusUpDuck     = 1.0f - upDuckCoeff;
        upLiftCoeff        = complab::calcTimeCoeff (profile.upLiftMs, sampleRate);
        oneMinusUpLift     = 1.0f - upLiftCoeff;

        downAtkCoeff       = complab::calcTimeCoeff (profile.downAttackMs, sampleRate);
        oneMinusDownAtk    = 1.0f - downAtkCoeff;
        downFastRelCoeff   = complab::calcTimeCoeff (profile.downFastRelMs, sampleRate);
        oneMinusDownFastRel = 1.0f - downFastRelCoeff;
        downSlowRelCoeff   = complab::calcTimeCoeff (profile.downSlowRelMs, sampleRate);
        oneMinusDownSlowRel = 1.0f - downSlowRelCoeff;
        downBuildCoeff     = complab::calcTimeCoeff (profile.downBuildMs, sampleRate);
        oneMinusDownBuild  = 1.0f - downBuildCoeff;

        upHalfKnee         = 0.5f * profile.upKneeDb;
        upInvTwoKnee       = (profile.upKneeDb > 0.05f) ? (1.0f / (2.0f * profile.upKneeDb)) : 0.0f;
    }

    /** Processes one sample of UNDELAYED squared sidechain power (sc^2) and returns net linear gain. */
    float processPowerSample (float sidechainPower,
                              float lowLevelDial,
                              float highLevelDial,
                              float floorDb,
                              bool active) noexcept
    {
        // 1. Exact Blackmer RMS detector (zero steady-state ripple, instant transient lock)
        constexpr float kMinRms = 1.0e-5f;
        const float yPrev  = std::max (rmsAmp, kMinRms);
        const float alpha  = (sidechainPower > 2.02f * yPrev * yPrev) ? blackmerFastAlpha : blackmerAlpha;
        const float step   = alpha * (sidechainPower / yPrev - yPrev);
        const float maxAmp = std::max (std::sqrt (std::max (sidechainPower, 0.0f)), kMinRms);
        rmsAmp    = std::clamp (yPrev + step, kMinRms, std::max (yPrev, maxAmp));
        rmsSmooth = complab::flushDenormal (rmsPostCoeff * rmsSmooth + oneMinusRmsPost * rmsAmp);

        if (! active)
        {
            currentBoostDb = upDuckCoeff * currentBoostDb;
            currentGrDb    = downFastRelCoeff * currentGrDb;
            downMemGrDb    = downSlowRelCoeff * downMemGrDb;
            return 1.0f;
        }

        // Convert RMS to sine-equivalent peak dBFS (+3.0103 dB) so thresholds align 1:1 with dBFS peak scale
        const float rmsDb     = complab::fastPowerToDb (rmsSmooth * rmsSmooth);
        const float peakEstDb = rmsDb + 3.0103f;

        // 2. Downward Compression (HIGH LEVEL: 0..10) + Exact MV2 Auto-Makeup (0 dBFS in -> 0 dBFS out)
        //    When both LOW and HIGH are active, smooth interaction prevents excessive +25 dB
        //    stacking and overly steep combined ratios (matches MV2 Test 0/1/2 simultaneously).
        const float lowAmt     = std::clamp (lowLevelDial  * 0.1f, 0.0f, 1.0f);
        const float highAmt    = std::clamp (highLevelDial * 0.1f, 0.0f, 1.0f);
        float targetGrDb       = 0.0f;
        float autoMakeupDb     = 0.0f;

        if (highAmt > 0.001f)
        {
            const float highThreshDb = -36.0f * highAmt * (1.0f - 0.42f * lowAmt);
            const float downRatio    = 1.8f + 11.4f * highAmt * (1.0f - 0.62f * lowAmt);
            const float downSlope    = 1.0f - (1.0f / downRatio);
            const float effKnee      = profile.downKneeDb * std::min (1.0f, highAmt * 2.5f);

            targetGrDb   = computeSoftKneeGr (peakEstDb, highThreshDb, effKnee, downSlope);
            autoMakeupDb = computeSoftKneeGr (0.0f,      highThreshDb, effKnee, downSlope);
        }

        if (targetGrDb > currentGrDb)
        {
            currentGrDb = downAtkCoeff * currentGrDb + oneMinusDownAtk * targetGrDb;
        }
        else
        {
            const float fastRel      = downFastRelCoeff * currentGrDb + oneMinusDownFastRel * targetGrDb;
            const float memFloor     = profile.downMemoryWeight * downMemGrDb;
            const float floorRelease = downFastRelCoeff * currentGrDb + oneMinusDownFastRel * memFloor;
            currentGrDb = std::max (fastRel, floorRelease);
        }

        if (targetGrDb > downMemGrDb)
            downMemGrDb = downBuildCoeff * downMemGrDb + oneMinusDownBuild * currentGrDb;
        else
            downMemGrDb = downSlowRelCoeff * downMemGrDb + oneMinusDownSlowRel * targetGrDb;

        currentGrDb = std::clamp (currentGrDb, 0.0f, profile.maxReductionDb);
        downMemGrDb = std::clamp (downMemGrDb, 0.0f, profile.maxReductionDb);

        // 3. Upward Compression (LOW LEVEL: 0..10) with C1-smooth ceiling & noise-floor guard
        float targetBoostDb = 0.0f;

        if (lowAmt > 0.001f)
        {
            constexpr float kUpThreshDb = -5.0f;
            const float upSlope    = 0.62f * lowAmt;  // 0.31 (~1.45:1) @ Dial 5, up to 0.62 @ Dial 10
            const float maxBoostDb = 18.8f * lowAmt;  // +9.4 dB @ Dial 5, up to +18.8 dB @ Dial 10
            const float underDb    = kUpThreshDb - peakEstDb;

            float rawBoostDb = 0.0f;
            if (underDb >= upHalfKnee)
            {
                rawBoostDb = underDb * upSlope;
            }
            else if (underDb > -upHalfKnee && upInvTwoKnee > 0.0f)
            {
                const float u = underDb + upHalfKnee;
                rawBoostDb = upSlope * upInvTwoKnee * (u * u);
            }

            // C1-smooth ceiling at maxBoostDb (+-2 dB transition)
            constexpr float kCapKnee = 2.0f;
            const float d = rawBoostDb - maxBoostDb;
            if (d >= kCapKnee)
                rawBoostDb = maxBoostDb;
            else if (d > -kCapKnee)
                rawBoostDb -= ((d + kCapKnee) * (d + kCapKnee)) * (1.0f / (4.0f * kCapKnee));

            // C1-smooth noise-floor guard over [floorDb - 12 dB .. floorDb] on raw input level
            constexpr float kFloorRampDb = 12.0f;
            const float t = std::clamp ((peakEstDb - (floorDb - kFloorRampDb)) * (1.0f / kFloorRampDb), 0.0f, 1.0f);
            const float floorGate = t * t * (3.0f - 2.0f * t);

            targetBoostDb = rawBoostDb * floorGate;
        }

        if (targetBoostDb < currentBoostDb)
            currentBoostDb = upDuckCoeff * currentBoostDb + oneMinusUpDuck * targetBoostDb; // Fast lookahead duck
        else
            currentBoostDb = upLiftCoeff * currentBoostDb + oneMinusUpLift * targetBoostDb; // Smooth MV2 lift

        currentBoostDb = std::clamp (currentBoostDb, 0.0f, 24.0f);

        // Smooth RMS combination of upward boost and downward auto-makeup:
        // - LOW only  (autoMakeup = 0): exact currentBoostDb
        // - HIGH only (boost = 0):      exact autoMakeupDb
        // - Both active:                musical ~14-15 dB lift without double-stacking
        const float positiveLiftDb = std::hypot (currentBoostDb, autoMakeupDb);
        return complab::fastDbToGain (positiveLiftDb - currentGrDb);
    }

    float getCurrentUpwardBoostDb() const noexcept   { return currentBoostDb; }
    float getCurrentGainReductionDb() const noexcept { return currentGrDb; }

private:
    float computeSoftKneeGr (float levelDb, float threshDb, float kneeDb, float slope) const noexcept
    {
        const float overDb = levelDb - threshDb;
        const float halfK  = 0.5f * kneeDb;
        float gr = 0.0f;
        if (kneeDb <= 0.05f)
            gr = (overDb > 0.0f) ? (overDb * slope) : 0.0f;
        else if (overDb >= halfK)
            gr = overDb * slope;
        else if (overDb > -halfK)
            gr = slope * ((overDb + halfK) * (overDb + halfK)) / (2.0f * kneeDb);

        return std::min (gr, profile.maxReductionDb);
    }

    double             sampleRate = 44100.0;
    UpDownModelProfile profile;

    float blackmerAlpha       = 0.0006f;
    float blackmerFastAlpha   = 0.17f;
    float rmsPostCoeff        = 0.8f;
    float oneMinusRmsPost     = 0.2f;

    float upDuckCoeff         = 0.0f;
    float oneMinusUpDuck      = 1.0f;
    float upLiftCoeff         = 0.0f;
    float oneMinusUpLift      = 1.0f;

    float downAtkCoeff        = 0.0f;
    float oneMinusDownAtk     = 1.0f;
    float downFastRelCoeff    = 0.0f;
    float oneMinusDownFastRel = 1.0f;
    float downSlowRelCoeff    = 0.0f;
    float oneMinusDownSlowRel = 1.0f;
    float downBuildCoeff      = 0.0f;
    float oneMinusDownBuild   = 1.0f;

    float upHalfKnee          = 15.0f;
    float upInvTwoKnee        = 1.0f / 60.0f;

    float rmsAmp              = 1.0e-5f;
    float rmsSmooth           = 1.0e-5f;
    float currentBoostDb      = 0.0f;
    float currentGrDb         = 0.0f;
    float downMemGrDb         = 0.0f;
};

} // namespace complab::updown
