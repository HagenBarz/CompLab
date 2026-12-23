/*
  ==============================================================================

    CompLab 160
    Source/DSP/Dbx160Cell.h

    Pure Feedforward True-RMS VCA cell for the 160-series:
    - Two-stage symmetric True-RMS power detector (authentic dbx-208 program-
      dependent attack, unbiased RMS integration, 12 dB/oct ripple suppression)
    - Switchable Hard Knee (0.5 dB) vs. signature wide OverEasy Knee (11 dB)
    - Continuous Compression ratio from 1.0:1 up to true INF:1 brickwall limit
    - Authentic ~120 dB/s linear release rate (~56.6 ms @ 9 dB GR)

  ==============================================================================
*/

#pragma once

#include "Dbx160Model.h"
#include <algorithm>
#include <cmath>

namespace complab::dbx160
{

class Dbx160Cell
{
public:
    void prepare (double newSampleRate, const Dbx160ModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        setProfile (initialProfile);
        setControls (4.0f, true);
        reset();
    }

    void reset() noexcept
    {
        rmsSq1         = 0.0f;
        rmsSq2         = 0.0f;
        currentGrDb    = 0.0f;
        lastDetectorDb = -120.0f;
    }

    void setProfile (const Dbx160ModelProfile& newProfile) noexcept
    {
        profile        = newProfile;
        rms1Coeff      = complab::calcTimeCoeff (profile.rmsStage1Ms,     sampleRate);
        oneMinusRms1   = 1.0f - rms1Coeff;
        rms2Coeff      = complab::calcTimeCoeff (profile.rmsStage2Ms,     sampleRate);
        oneMinusRms2   = 1.0f - rms2Coeff;
        atkCoeff       = complab::calcTimeCoeff (profile.vcaAttackMs,     sampleRate);
        oneMinusAtk    = 1.0f - atkCoeff;
        relSmoothCoeff = complab::calcTimeCoeff (profile.releaseSmoothMs, sampleRate);
        oneMinusRelSm  = 1.0f - relSmoothCoeff;
        maxRelStepDb   = profile.releaseRateDbPerS / static_cast<float> (sampleRate);

        updateKnee();
    }

    void setControls (float newRatio, bool newOverEasy) noexcept
    {
        const float clampedRatio = std::clamp (newRatio, 1.0f, 50.0f);

        if (std::abs (clampedRatio - ratio) > 0.001f || ! initialized)
        {
            ratio      = clampedRatio;
            // >= 49.5 acts as true INF:1 brickwall limiting (matching the "INF : 1" readout)
            ratioSlope = (ratio >= 49.5f) ? 1.0f : (1.0f - (1.0f / std::max (ratio, 1.0f)));
        }

        if (newOverEasy != overEasy || ! initialized)
        {
            overEasy = newOverEasy;
            updateKnee();
        }

        initialized = true;
    }

    /** Processes one sample of squared sidechain power (sc^2) and returns linear gain (<= 1.0f). */
    float processPowerSample (float sidechainPower, float thresholdDb, bool active) noexcept
    {
        // 1. Symmetric two-stage True-RMS detector:
        //    Unbiased E[rmsSq2] == E[x^2], naturally program-dependent dbx-208 attack,
        //    and 12 dB/oct 2*f0 ripple suppression with zero 50 Hz bass tilt.
        rmsSq1 = complab::flushDenormal (rms1Coeff * rmsSq1 + oneMinusRms1 * sidechainPower);
        rmsSq2 = complab::flushDenormal (rms2Coeff * rmsSq2 + oneMinusRms2 * rmsSq1);

        const float levelDb = complab::fastPowerToDb (rmsSq2);
        lastDetectorDb      = levelDb;

        if (! active)
        {
            currentGrDb = std::max (0.0f, currentGrDb - maxRelStepDb);
            return complab::fastDbToGain (-currentGrDb);
        }

        const float targetGrDb = computeFeedforwardGrDb (levelDb, thresholdDb);

        if (targetGrDb > currentGrDb)
        {
            currentGrDb = atkCoeff * currentGrDb + oneMinusAtk * targetGrDb;
        }
        else
        {
            // Authentic dbx 160 constant-rate linear release (~120 dB/s) with C1-smooth
            // landing near targetGrDb so steady-state ripple stays thoroughly damped.
            const float smoothed = relSmoothCoeff * currentGrDb + oneMinusRelSm * targetGrDb;
            const float linear   = std::max (targetGrDb, currentGrDb - maxRelStepDb);
            currentGrDb          = std::max (smoothed, linear);
        }

        currentGrDb = std::clamp (currentGrDb, 0.0f, profile.maxReductionDb);
        return complab::fastDbToGain (-currentGrDb);
    }

    float getCurrentGainReductionDb() const noexcept { return currentGrDb; }
    float getLastDetectorDb() const noexcept         { return lastDetectorDb; }
    float getHalfKneeDb() const noexcept             { return hasSoftKnee ? halfKnee : 0.0f; }
    bool  isOverEasyActive() const noexcept          { return overEasy; }

private:
    void updateKnee() noexcept
    {
        const float kneeDb = overEasy ? profile.overEasyKneeDb : profile.hardKneeDb;
        hasSoftKnee        = (kneeDb > 0.05f);
        halfKnee           = 0.5f * kneeDb;
        invTwoKnee         = hasSoftKnee ? (1.0f / (2.0f * kneeDb)) : 0.0f;
    }

    float computeFeedforwardGrDb (float levelDb, float thresholdDb) const noexcept
    {
        const float overDb = levelDb - thresholdDb;

        if (! hasSoftKnee)
            return (overDb > 0.0f) ? std::min (overDb * ratioSlope, profile.maxReductionDb) : 0.0f;

        if (overDb <= -halfKnee)
            return 0.0f;

        if (overDb >= halfKnee)
            return std::min (overDb * ratioSlope, profile.maxReductionDb);

        const float u = overDb + halfKnee;
        return std::min (ratioSlope * invTwoKnee * (u * u), profile.maxReductionDb);
    }

    double             sampleRate = 44100.0;
    Dbx160ModelProfile profile;

    float ratio          = 4.0f;
    float ratioSlope     = 0.75f;
    bool  overEasy       = true;
    bool  initialized    = false;

    float rms1Coeff      = 0.0f;
    float oneMinusRms1   = 1.0f;
    float rms2Coeff      = 0.0f;
    float oneMinusRms2   = 1.0f;
    float atkCoeff       = 0.0f;
    float oneMinusAtk    = 1.0f;
    float relSmoothCoeff = 0.0f;
    float oneMinusRelSm  = 1.0f;
    float maxRelStepDb   = 0.0025f;

    float halfKnee       = 5.5f;
    float invTwoKnee     = 0.0454545f;
    bool  hasSoftKnee    = true;

    float rmsSq1         = 0.0f;
    float rmsSq2         = 0.0f;
    float currentGrDb    = 0.0f;
    float lastDetectorDb = -120.0f;
};

} // namespace complab::dbx160
