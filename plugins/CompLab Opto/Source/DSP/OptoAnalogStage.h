/*
  ==============================================================================

    CompLab Opto
    Source/DSP/OptoAnalogStage.h

    Dedicated LA-2A / LA-3A Transformer + Tube / Solid-State Stage (0 latency):
    - 64-bit double linear filters (zero 32-bit DF2T low-frequency limit-cycle noise):
        * LA-2A Tube [1] (CLA-2A): HA-100X/A-24 silky -0.64 dB @ 10 kHz, +2.4 deg @ 100 Hz
        * LA-2A Tube [2] (VC 2A):  flat 0.00 dB magnitude, +2.9 deg @ 100 Hz
        * LA-3A Solid    (CLA-3A): forward -0.53 dB @ 30 Hz, +0.46 dB @ 10 kHz, +1.32 dB @ 18 kHz
    - Band-limited Chebyshev H2..H20 harmonic bank:
        * Exact per-model harmonic profiles calibrated at -12.0 dBFS PEAK output (~5 dB GR)
        * 15 Hz 1-pole DC tracker strictly on even residual (zero DC offset,
          -140 dBFS linear noise floor, zero analog hiss or spurious tones)
        * Modern Opto: completely bypassed (< 0.0005% THD, 0.000 dB, 0.0 deg)
    - Zero heap allocations, denormal-safe, real-time audio thread safe.

  ==============================================================================
*/

#pragma once

#include "OptoModel.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace complab::opto
{

class OptoAnalogStage
{
public:
    void prepare (double newSampleRate, const OptoModelProfile& initialProfile) noexcept
    {
        sampleRate       = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        envCoeff         = complab::calcTimeCoeff (15.0f, sampleRate);
        oneMinusEnvCoeff = 1.0f - envCoeff;

        // 15 Hz 1-pole DC tracker applied strictly to the even-harmonic residual
        evenDcCoeff         = static_cast<float> (std::exp (-2.0 * static_cast<double> (complab::kPi) * 15.0 / sampleRate));
        oneMinusEvenDcCoeff = 1.0f - evenDcCoeff;

        setProfile (initialProfile);
        reset();
    }

    void reset() noexcept
    {
        envSq.fill (0.0f);
        evenDc.fill (0.0f);
        hpZ1.fill (0.0);
        lsZ1.fill (0.0);
        lsZ2.fill (0.0);
        pkZ1.fill (0.0);
        pkZ2.fill (0.0);
        hsZ1.fill (0.0);
        hsZ2.fill (0.0);
    }

    void setProfile (const OptoModelProfile& newProfile) noexcept
    {
        active           = newProfile.analogStageActive;
        hasLinearContour = newProfile.hasLinearContour;
        evenDrive        = newProfile.evenDrive;
        oddDrive         = newProfile.oddDrive;
        harmAmp          = newProfile.harmAmp;
        hasUpperHarmonics = false;
        for (size_t i = 8; i < harmAmp.size(); ++i)
            if (std::abs (harmAmp[i]) > 1.0e-9f)
                hasUpperHarmonics = true;

        if (hasLinearContour)
        {
            updateLowHpf1   (static_cast<double> (newProfile.lowHpfHz));
            updateLowShelf  (static_cast<double> (newProfile.lowShelfHz),
                             static_cast<double> (newProfile.lowShelfGainDb),
                             0.707);
            updatePeakEq    (static_cast<double> (newProfile.midPeakHz),
                             static_cast<double> (newProfile.midPeakGainDb),
                             static_cast<double> (newProfile.midPeakQ));
            updateHighShelf (static_cast<double> (newProfile.highShelfHz),
                             static_cast<double> (newProfile.highShelfGainDb),
                             static_cast<double> (newProfile.highShelfSlope));
        }
        else
        {
            hpB0 = 1.0; hpB1 = 0.0; hpA1 = 0.0;
            lsB0 = 1.0; lsB1 = 0.0; lsB2 = 0.0; lsA1 = 0.0; lsA2 = 0.0;
            pkB0 = 1.0; pkB1 = 0.0; pkB2 = 0.0; pkA1 = 0.0; pkA2 = 0.0;
            hsB0 = 1.0; hsB1 = 0.0; hsB2 = 0.0; hsA1 = 0.0; hsA2 = 0.0;
        }
    }

    bool isActive() const noexcept { return active; }

    inline float processSample (int channel, float x, float grDb) noexcept
    {
        const size_t ch = (channel == 0) ? 0u : 1u;

        const float sq = envCoeff * envSq[ch] + oneMinusEnvCoeff * (x * x);
        envSq[ch] = complab::flushDenormal (sq);

        float y = x;

        if ((evenDrive > 0.0001f || oddDrive > 0.0001f) && sq > 1.0e-12f)
        {
            const float peakRef = std::max (std::sqrt (2.015f * sq), std::abs (x));
            const float u       = x / peakRef;

            // Calibrated to unity at -12.0 dBFS PEAK output (peakRef = 0.2512) and ~5 dB GR
            const float levelDrive   = std::clamp (peakRef * (1.0f / 0.2512f), 0.05f, 2.50f);
            const float levelDriveHi = levelDrive * levelDrive;
            const float grFactor     = 0.90f + 0.10f * std::min (grDb * 0.20f, 2.5f);

            // Exact Chebyshev recurrence T_n(u) = 2*u*T_{n-1}(u) - T_{n-2}(u) on |u| <= 1
            const float twoU = 2.0f * u;
            const float t2   = twoU * u   - 1.0f;
            const float t3   = twoU * t2  - u;
            const float t4   = twoU * t3  - t2;
            const float t5   = twoU * t4  - t3;
            const float t6   = twoU * t5  - t4;
            const float t7   = twoU * t6  - t5;
            const float t8   = twoU * t7  - t6;
            const float t9   = twoU * t8  - t7;

            // Subtract T_even(0) so every basis term equals 0.0 at u = 0 (DC stripped by evenDc)
            const float evenLow = harmAmp[0] * (t2 + 1.0f);
            float evenHigh      = harmAmp[2] * (t4 - 1.0f)
                                + harmAmp[4] * (t6 + 1.0f)
                                + harmAmp[6] * (t8 - 1.0f);

            const float oddLow  = harmAmp[1] * t3
                                + harmAmp[3] * t5;
            float oddHigh       = harmAmp[5] * t7
                                + harmAmp[7] * t9;

            if (hasUpperHarmonics)
            {
                const float t10 = twoU * t9  - t8;
                const float t11 = twoU * t10 - t9;
                const float t12 = twoU * t11 - t10;
                const float t13 = twoU * t12 - t11;
                const float t14 = twoU * t13 - t12;
                const float t15 = twoU * t14 - t13;
                const float t16 = twoU * t15 - t14;
                const float t17 = twoU * t16 - t15;
                const float t18 = twoU * t17 - t16;
                const float t19 = twoU * t18 - t17;
                const float t20 = twoU * t19 - t18;

                evenHigh += harmAmp[8]  * (t10 + 1.0f)
                          + harmAmp[10] * (t12 - 1.0f)
                          + harmAmp[12] * (t14 + 1.0f)
                          + harmAmp[14] * (t16 - 1.0f)
                          + harmAmp[16] * (t18 + 1.0f)
                          + harmAmp[18] * (t20 - 1.0f);

                oddHigh  += harmAmp[9]  * t11
                          + harmAmp[11] * t13
                          + harmAmp[13] * t15
                          + harmAmp[15] * t17
                          + harmAmp[17] * t19;
            }

            const float evenRaw = peakRef * grFactor * evenDrive * (levelDrive * evenLow + levelDriveHi * evenHigh);
            evenDc[ch] = complab::flushDenormal (evenDcCoeff * evenDc[ch] + oneMinusEvenDcCoeff * evenRaw);
            const float evenAc  = evenRaw - evenDc[ch];
            const float oddOut  = peakRef * grFactor * oddDrive  * (levelDrive * oddLow  + levelDriveHi * oddHigh);

            y += evenAc + oddOut;
        }
        else
        {
            evenDc[ch] = complab::flushDenormal (evenDcCoeff * evenDc[ch]);
            y -= evenDc[ch];
        }

        if (! hasLinearContour)
            return y;

        // 1. 1st-order transformer / interstage coupling HPF (64-bit double)
        const double yd    = static_cast<double> (y);
        const double hpOut = hpB0 * yd + hpZ1[ch];
        hpZ1[ch] = hpB1 * yd - hpA1 * hpOut;
        if (std::abs (hpZ1[ch]) < 1.0e-30) hpZ1[ch] = 0.0;

        // 2. Low-end transformer contour shelf (64-bit double)
        const double lsOut = lsB0 * hpOut + lsZ1[ch];
        lsZ1[ch] = lsB1 * hpOut - lsA1 * lsOut + lsZ2[ch];
        lsZ2[ch] = lsB2 * hpOut - lsA2 * lsOut;
        if (std::abs (lsZ1[ch]) < 1.0e-30) lsZ1[ch] = 0.0;
        if (std::abs (lsZ2[ch]) < 1.0e-30) lsZ2[ch] = 0.0;

        // 3. Upper-band transformer presence / silk peak (64-bit double)
        const double pkOut = pkB0 * lsOut + pkZ1[ch];
        pkZ1[ch] = pkB1 * lsOut - pkA1 * pkOut + pkZ2[ch];
        pkZ2[ch] = pkB2 * lsOut - pkA2 * pkOut;
        if (std::abs (pkZ1[ch]) < 1.0e-30) pkZ1[ch] = 0.0;
        if (std::abs (pkZ2[ch]) < 1.0e-30) pkZ2[ch] = 0.0;

        // 4. High-frequency transformer air / rolloff shelf (64-bit double)
        const double hsOut = hsB0 * pkOut + hsZ1[ch];
        hsZ1[ch] = hsB1 * pkOut - hsA1 * hsOut + hsZ2[ch];
        hsZ2[ch] = hsB2 * pkOut - hsA2 * hsOut;
        if (std::abs (hsZ1[ch]) < 1.0e-30) hsZ1[ch] = 0.0;
        if (std::abs (hsZ2[ch]) < 1.0e-30) hsZ2[ch] = 0.0;

        return static_cast<float> (hsOut);
    }

private:
    void updateLowHpf1 (double fcHz) noexcept
    {
        if (fcHz <= 0.5)
        {
            hpB0 = 1.0; hpB1 = 0.0; hpA1 = 0.0;
            return;
        }

        const double fc = std::clamp (fcHz, 1.0, sampleRate * 0.25);
        const double k  = std::tan (static_cast<double> (complab::kPi) * fc / sampleRate);
        hpB0 = 1.0 / (1.0 + k);
        hpB1 = -hpB0;
        hpA1 = (k - 1.0) / (1.0 + k);
    }

    void updateLowShelf (double fcHz, double gainDb, double slope) noexcept
    {
        if (std::abs (gainDb) < 0.001)
        {
            lsB0 = 1.0; lsB1 = 0.0; lsB2 = 0.0; lsA1 = 0.0; lsA2 = 0.0;
            return;
        }

        const double fc    = std::clamp (fcHz, 10.0, sampleRate * 0.40);
        const double a     = std::pow (10.0, gainDb / 40.0);
        const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = (sinW0 * 0.5) * std::sqrt ((a + 1.0 / a) * (1.0 / slope - 1.0) + 2.0);
        const double t     = 2.0 * std::sqrt (a) * alpha;
        const double a0    = (a + 1.0) + (a - 1.0) * cosW0 + t;
        const double invA0 = 1.0 / a0;

        lsB0 = (a * ((a + 1.0) - (a - 1.0) * cosW0 + t)) * invA0;
        lsB1 = (2.0 * a * ((a - 1.0) - (a + 1.0) * cosW0)) * invA0;
        lsB2 = (a * ((a + 1.0) - (a - 1.0) * cosW0 - t)) * invA0;
        lsA1 = (-2.0 * ((a - 1.0) + (a + 1.0) * cosW0)) * invA0;
        lsA2 = ((a + 1.0) + (a - 1.0) * cosW0 - t) * invA0;
    }

    void updatePeakEq (double fcHz, double gainDb, double q) noexcept
    {
        if (std::abs (gainDb) < 0.001)
        {
            pkB0 = 1.0; pkB1 = 0.0; pkB2 = 0.0; pkA1 = 0.0; pkA2 = 0.0;
            return;
        }

        const double fc    = std::clamp (fcHz, 200.0, sampleRate * 0.44);
        const double a     = std::pow (10.0, gainDb / 40.0);
        const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * std::max (q, 0.2));
        const double a0    = 1.0 + alpha / a;
        const double invA0 = 1.0 / a0;

        pkB0 = (1.0 + alpha * a) * invA0;
        pkB1 = (-2.0 * cosW0)    * invA0;
        pkB2 = (1.0 - alpha * a) * invA0;
        pkA1 = (-2.0 * cosW0)    * invA0;
        pkA2 = (1.0 - alpha / a) * invA0;
    }

    void updateHighShelf (double fcHz, double gainDb, double slope) noexcept
    {
        if (std::abs (gainDb) < 0.001)
        {
            hsB0 = 1.0; hsB1 = 0.0; hsB2 = 0.0; hsA1 = 0.0; hsA2 = 0.0;
            return;
        }

        const double fc    = std::clamp (fcHz, 1000.0, sampleRate * 0.44);
        const double a     = std::pow (10.0, gainDb / 40.0);
        const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = (sinW0 * 0.5) * std::sqrt ((a + 1.0 / a) * (1.0 / slope - 1.0) + 2.0);
        const double t     = 2.0 * std::sqrt (a) * alpha;
        const double a0    = (a + 1.0) - (a - 1.0) * cosW0 + t;
        const double invA0 = 1.0 / a0;

        hsB0 = (a * ((a + 1.0) + (a - 1.0) * cosW0 + t)) * invA0;
        hsB1 = (-2.0 * a * ((a - 1.0) + (a + 1.0) * cosW0)) * invA0;
        hsB2 = (a * ((a + 1.0) + (a - 1.0) * cosW0 - t)) * invA0;
        hsA1 = (2.0 * ((a - 1.0) - (a + 1.0) * cosW0)) * invA0;
        hsA2 = ((a + 1.0) - (a - 1.0) * cosW0 - t) * invA0;
    }

    double sampleRate          = 44100.0;
    bool   active              = true;
    bool   hasLinearContour    = false;
    bool   hasUpperHarmonics   = false;
    float  envCoeff            = 0.99f;
    float  oneMinusEnvCoeff    = 0.01f;
    float  evenDrive           = 1.0f;
    float  oddDrive            = 1.0f;
    std::array<float, 19> harmAmp {};

    float  evenDcCoeff         = 0.998f;
    float  oneMinusEvenDcCoeff = 0.002f;

    double hpB0 = 1.0, hpB1 = 0.0, hpA1 = 0.0;
    double lsB0 = 1.0, lsB1 = 0.0, lsB2 = 0.0, lsA1 = 0.0, lsA2 = 0.0;
    double pkB0 = 1.0, pkB1 = 0.0, pkB2 = 0.0, pkA1 = 0.0, pkA2 = 0.0;
    double hsB0 = 1.0, hsB1 = 0.0, hsB2 = 0.0, hsA1 = 0.0, hsA2 = 0.0;

    std::array<float, 2>  envSq  { 0.0f, 0.0f };
    std::array<float, 2>  evenDc { 0.0f, 0.0f };
    std::array<double, 2> hpZ1   { 0.0, 0.0 };
    std::array<double, 2> lsZ1   { 0.0, 0.0 };
    std::array<double, 2> lsZ2   { 0.0, 0.0 };
    std::array<double, 2> pkZ1   { 0.0, 0.0 };
    std::array<double, 2> pkZ2   { 0.0, 0.0 };
    std::array<double, 2> hsZ1   { 0.0, 0.0 };
    std::array<double, 2> hsZ2   { 0.0, 0.0 };
};

} // namespace complab::opto
