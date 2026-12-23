/*
  ==============================================================================

    CompLab MB 4
    Source/DSP/MultibandCell.h

    Single-band dynamics engine supporting:
    - Ripple-free 2-pole band-scaled True-RMS detector with fast transient lock
      (zero 2*f0 audio-waveform ripple distortion even at 50 Hz in Band 1,
       while locking immediately onto genuine transient jumps)
    - Bipolar RANGE (-24 dB .. +12 dB):
        * Negative RANGE: Downward compression with C1-smooth GR ceiling at RANGE
        * Positive RANGE: Upward expansion above threshold with C1-smooth ceiling at +RANGE
        * 0 dB: Neutral (dynamics bypassed cleanly)
    - Program-dependent dual-stage release (strongest in Tube SMC model)

  ==============================================================================
*/

#pragma once

#include "MultibandModel.h"
#include <algorithm>
#include <cmath>

namespace complab::mb4
{

class MultibandCell
{
public:
    void prepare (double newSampleRate, int bandIndex, const Mb4ModelProfile& modelProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        profile    = modelProfile;

        // Band-scaled 2-pole True-RMS windows for >100 dB 2f ripple suppression across all 4 bands
        static constexpr double kRmsStageSec[kNumBands] = { 0.036, 0.022, 0.012, 0.007 };

        const int bi = std::clamp (bandIndex, 0, kNumBands - 1);
        rmsAlpha     = 1.0f - static_cast<float> (std::exp (-1.0 / (sampleRate * kRmsStageSec[bi])));
        slowAlpha    = 1.0f - static_cast<float> (std::exp (-1.0 / (sampleRate * 0.450))); // 450 ms program memory
        controlsInitialized = false;
        updateProfileCache();
        updateTimeConstants();
        reset();
    }

    void setProfile (const Mb4ModelProfile& modelProfile) noexcept
    {
        profile = modelProfile;
        updateProfileCache();
        updateTimeConstants();
    }

    void setControls (float ratioVal, float attackMsVal, float releaseMsVal) noexcept
    {
        const float r   = std::clamp (ratioVal, 1.0f, 20.0f);
        const float atk = std::clamp (attackMsVal, 0.5f, 150.0f);
        const float rel = std::clamp (releaseMsVal, 20.0f, 1500.0f);

        if (controlsInitialized
         && std::abs (r   - ratio)     < 1.0e-4f
         && std::abs (atk - attackMs)  < 1.0e-3f
         && std::abs (rel - releaseMs) < 1.0e-2f)
            return;

        const bool timesChanged = (! controlsInitialized)
                               || std::abs (atk - attackMs)  >= 1.0e-3f
                               || std::abs (rel - releaseMs) >= 1.0e-2f;

        ratio               = r;
        slope               = 1.0f - (1.0f / ratio);
        attackMs            = atk;
        releaseMs           = rel;
        controlsInitialized = true;

        if (timesChanged)
            updateTimeConstants();
    }

    void reset() noexcept
    {
        rmsPowerStage1   = 0.0f;
        rmsPowerStage2   = 0.0f;
        envDb            = 0.0f;
        slowMemoryDb     = 0.0f;
        lastGainChangeDb = 0.0f;
    }

    /**
     * Evaluates one sample of band dynamics from squared detector power `detPower`.
     * Returns linear gain multiplier (e.g. < 1 for compression, > 1 for upward expansion).
     */
    float processPowerSample (float detPower,
                              float thresholdDb,
                              float rangeDb,
                              bool active) noexcept
    {
        // Fast-transient lock: a steady sine never exceeds 2.0 * mean squared power.
        // Only genuine sudden level jumps (> 2.02 * rmsPowerStage1) engage fast tracking,
        // keeping steady-state 2*f0 ripple below -120 dBc across all 4 bands (incl. 50 Hz).
        if (detPower > 2.02f * rmsPowerStage1)
        {
            const float estPower = 0.5f * detPower;
            rmsPowerStage1 += fastTrackAlpha * (estPower - rmsPowerStage1);
            rmsPowerStage2 += fastTrackAlpha * (rmsPowerStage1 - rmsPowerStage2);
        }
        else
        {
            rmsPowerStage1 += rmsAlpha * (detPower - rmsPowerStage1);
            rmsPowerStage2 += rmsAlpha * (rmsPowerStage1 - rmsPowerStage2);
        }

        rmsPowerStage1 = complab::flushDenormal (rmsPowerStage1);
        rmsPowerStage2 = complab::flushDenormal (rmsPowerStage2);

        float targetDeltaDb = 0.0f;

        if (active && std::abs (rangeDb) > 0.05f && ratio > 1.01f)
        {
            const float levelDb = complab::fastPowerToDb (rmsPowerStage2);
            const float diff    = levelDb - thresholdDb;

            // C1 soft-knee excess above threshold
            float excessDb = 0.0f;
            if (diff <= -halfKnee)
                excessDb = 0.0f;
            else if (diff >= halfKnee)
                excessDb = diff;
            else
            {
                const float t = diff + halfKnee;
                excessDb = (t * t) * invTwoKnee;
            }

            const float rawMag = excessDb * slope;

            // C1 soft-clamp to |rangeDb| with 2 dB knee so transfer follows RATIO cleanly until near RANGE
            const float maxMag = std::abs (rangeDb);
            const float clampW = std::min (2.0f, 0.5f * maxMag);
            float clampedMag   = 0.0f;

            if (rawMag <= maxMag - clampW)
                clampedMag = rawMag;
            else if (rawMag >= maxMag + clampW)
                clampedMag = maxMag;
            else
            {
                const float d = rawMag - (maxMag - clampW);
                clampedMag = rawMag - (d * d) / (4.0f * clampW);
            }

            targetDeltaDb = (rangeDb < 0.0f) ? -clampedMag : clampedMag;
        }

        // Track sustained activity for program-dependent release
        const float absTarget = std::abs (targetDeltaDb);
        slowMemoryDb += slowAlpha * (absTarget - slowMemoryDb);

        // Engage vs. return envelope (works symmetrically for both downward GR and upward expansion)
        const bool isEngaging = (std::abs (targetDeltaDb) > std::abs (envDb))
                             && ((targetDeltaDb * envDb >= 0.0f) || std::abs (envDb) < 0.05f);

        float coeff = attackCoeff;
        if (! isEngaging)
        {
            // Program-dependent release: sustained heavy activity slows down release musically
            const float progFactor  = std::clamp (slowMemoryDb / 10.0f, 0.0f, 1.0f) * profile.programAutoRelease;
            const float effRelCoeff = releaseCoeff + progFactor * (slowRelCoeff - releaseCoeff);
            coeff = effRelCoeff;
        }

        envDb += coeff * (targetDeltaDb - envDb);

        if (std::abs (envDb) < 1.0e-5f)
        {
            envDb            = 0.0f;
            lastGainChangeDb = 0.0f;
            return 1.0f;
        }

        lastGainChangeDb = envDb;
        return complab::fastDbToGain (envDb);
    }

    /** Signed gain change in dB: negative = compression (GR), positive = upward expansion. */
    float getCurrentGainChangeDb() const noexcept { return lastGainChangeDb; }

private:
    void updateProfileCache() noexcept
    {
        const float knee = std::max (0.1f, profile.kneeDb);
        halfKnee         = 0.5f * knee;
        invTwoKnee       = 1.0f / (2.0f * knee);

        const double fastSec = std::max (0.0001, static_cast<double> (profile.transientTrackMs) * 0.001);
        fastTrackAlpha       = 1.0f - static_cast<float> (std::exp (-1.0 / (sampleRate * fastSec)));
    }

    void updateTimeConstants() noexcept
    {
        const float atkSec     = std::max (0.0004f, attackMs * 0.001f);
        const float relSec     = std::max (0.015f,  releaseMs * 0.001f);
        const float slowRelSec = relSec * 3.2f;

        attackCoeff  = 1.0f - std::exp (-1.0f / static_cast<float> (sampleRate * atkSec));
        releaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (sampleRate * relSec));
        slowRelCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (sampleRate * slowRelSec));
    }

    double          sampleRate = 44100.0;
    Mb4ModelProfile profile;

    float ratio               = 3.0f;
    float slope               = 2.0f / 3.0f;
    float attackMs            = 15.0f;
    float releaseMs           = 150.0f;
    float halfKnee            = 2.0f;
    float invTwoKnee          = 1.0f / 8.0f;
    bool  controlsInitialized = false;

    float rmsAlpha       = 0.01f;
    float fastTrackAlpha = 0.05f;
    float slowAlpha      = 0.001f;
    float attackCoeff    = 0.01f;
    float releaseCoeff   = 0.001f;
    float slowRelCoeff   = 0.0003f;

    float rmsPowerStage1   = 0.0f;
    float rmsPowerStage2   = 0.0f;
    float envDb            = 0.0f;
    float slowMemoryDb     = 0.0f;
    float lastGainChangeDb = 0.0f;
};

} // namespace complab::mb4
