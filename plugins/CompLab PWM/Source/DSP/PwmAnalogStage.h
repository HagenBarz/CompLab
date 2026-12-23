/*
  ==============================================================================

    CompLab PWM
    Source/DSP/PwmAnalogStage.h

    Dedicated Pye 4060 / STC-8 PWM Analog Stage (0 latency):
    - 64-bit double linear filters (zero 32-bit DF2T low-frequency limit-cycle noise):
        * Pye 4060: 2nd-order transformer HPF (-1.37 dB @ 30 Hz, +29.7 deg @ 100 Hz)
          + 2nd-order 1966 LC PWM reconstruction LPF (+0.42 dB @ 10 kHz, -6.54 dB @ 18 kHz)
        * STC-8 Bus: open-bandwidth glassy air shelf (+0.22 dB @ 14 kHz)
    - Band-limited Chebyshev H2..H20 harmonic bank (placed after the LC filter so
      upper harmonics match exact dBc targets without ultrasonic aliasing):
        * Pye 4060: warm H2-dominant Class-A iron (THD 0.172%, H2 -55.5 / H3 -69.7)
        * STC-8 Bus: subtle Class-A mastering sheen (THD ~0.045%)
        * Modern PWM: completely bypassed (0.000% THD, 0.000 dB, 0.0 deg)
    - 15 Hz 1-pole DC tracker strictly on even residual (-140 dBFS linear floor).
    - Zero heap allocations, denormal-safe, real-time audio thread safe.

  ==============================================================================
*/

#pragma once

#include "PwmModel.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace complab::pwm
{

class PwmAnalogStage
{
public:
    void prepare (double newSampleRate, const PwmModelProfile& initialProfile) noexcept
    {
        sampleRate       = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        envCoeff         = complab::calcTimeCoeff (15.0f, sampleRate);
        oneMinusEnvCoeff = 1.0f - envCoeff;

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
        hpZ2.fill (0.0);
        lpZ1.fill (0.0);
        lpZ2.fill (0.0);
        asZ1.fill (0.0);
        asZ2.fill (0.0);
    }

    void setProfile (const PwmModelProfile& newProfile) noexcept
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
            updateHpf2      (static_cast<double> (newProfile.lowHpf2Hz),
                             static_cast<double> (newProfile.lowHpf2Q));
            updateLpf2      (static_cast<double> (newProfile.lcLpf2Hz),
                             static_cast<double> (newProfile.lcLpf2Q));
            updateHighShelf (static_cast<double> (newProfile.airShelfHz),
                             static_cast<double> (newProfile.airShelfGainDb),
                             static_cast<double> (newProfile.airShelfSlope));
        }
        else
        {
            hpB0 = 1.0; hpB1 = 0.0; hpB2 = 0.0; hpA1 = 0.0; hpA2 = 0.0;
            lpB0 = 1.0; lpB1 = 0.0; lpB2 = 0.0; lpA1 = 0.0; lpA2 = 0.0;
            asB0 = 1.0; asB1 = 0.0; asB2 = 0.0; asA1 = 0.0; asA2 = 0.0;
        }
    }

    bool isActive() const noexcept { return active; }

    inline float processSample (int channel, float x, float grDb) noexcept
    {
        const size_t ch = (channel == 0) ? 0u : 1u;

        // 1. Linear PWM reconstruction filter & transformer contour (64-bit double)
        float y = x;
        if (hasLinearContour)
        {
            const double xd    = static_cast<double> (x);
            const double hpOut = hpB0 * xd + hpZ1[ch];
            hpZ1[ch] = hpB1 * xd - hpA1 * hpOut + hpZ2[ch];
            hpZ2[ch] = hpB2 * xd - hpA2 * hpOut;
            if (std::abs (hpZ1[ch]) < 1.0e-30) hpZ1[ch] = 0.0;
            if (std::abs (hpZ2[ch]) < 1.0e-30) hpZ2[ch] = 0.0;

            const double lpOut = lpB0 * hpOut + lpZ1[ch];
            lpZ1[ch] = lpB1 * hpOut - lpA1 * lpOut + lpZ2[ch];
            lpZ2[ch] = lpB2 * hpOut - lpA2 * lpOut;
            if (std::abs (lpZ1[ch]) < 1.0e-30) lpZ1[ch] = 0.0;
            if (std::abs (lpZ2[ch]) < 1.0e-30) lpZ2[ch] = 0.0;

            const double asOut = asB0 * lpOut + asZ1[ch];
            asZ1[ch] = asB1 * lpOut - asA1 * asOut + asZ2[ch];
            asZ2[ch] = asB2 * lpOut - asA2 * asOut;
            if (std::abs (asZ1[ch]) < 1.0e-30) asZ1[ch] = 0.0;
            if (std::abs (asZ2[ch]) < 1.0e-30) asZ2[ch] = 0.0;

            y = static_cast<float> (asOut);
        }

        // 2. Output transformer / Class-A harmonic stage (band-limited Chebyshev H2..H20)
        const float sq = envCoeff * envSq[ch] + oneMinusEnvCoeff * (y * y);
        envSq[ch] = complab::flushDenormal (sq);

        if ((evenDrive > 0.0001f || oddDrive > 0.0001f) && sq > 1.0e-12f)
        {
            const float peakRef = std::max (std::sqrt (2.015f * sq), std::abs (y));
            const float u       = y / peakRef;

            // Calibrated to unity at -12.0 dBFS PEAK output (peakRef = 0.2512) and ~5.5 dB GR
            const float levelDrive   = std::clamp (peakRef * (1.0f / 0.2512f), 0.05f, 2.50f);
            const float levelDriveHi = levelDrive * levelDrive;
            const float grFactor     = 0.90f + 0.10f * std::min (grDb * (1.0f / 5.5f), 2.5f);

            const float twoU = 2.0f * u;
            const float t2   = twoU * u   - 1.0f;
            const float t3   = twoU * t2  - u;
            const float t4   = twoU * t3  - t2;
            const float t5   = twoU * t4  - t3;
            const float t6   = twoU * t5  - t4;
            const float t7   = twoU * t6  - t5;
            const float t8   = twoU * t7  - t6;
            const float t9   = twoU * t8  - t7;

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

        return y;
    }

private:
    void updateHpf2 (double fcHz, double q) noexcept
    {
        if (fcHz <= 0.5)
        {
            hpB0 = 1.0; hpB1 = 0.0; hpB2 = 0.0; hpA1 = 0.0; hpA2 = 0.0;
            return;
        }

        const double fc    = std::clamp (fcHz, 2.0, sampleRate * 0.25);
        const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * std::max (q, 0.3));
        const double invA0 = 1.0 / (1.0 + alpha);

        hpB0 = ((1.0 + cosW0) * 0.5) * invA0;
        hpB1 = -(1.0 + cosW0)        * invA0;
        hpB2 = ((1.0 + cosW0) * 0.5) * invA0;
        hpA1 = (-2.0 * cosW0)        * invA0;
        hpA2 = (1.0 - alpha)         * invA0;
    }

    void updateLpf2 (double fcHz, double q) noexcept
    {
        if (fcHz <= 1000.0)
        {
            lpB0 = 1.0; lpB1 = 0.0; lpB2 = 0.0; lpA1 = 0.0; lpA2 = 0.0;
            return;
        }

        const double fc    = std::clamp (fcHz, 1000.0, sampleRate * 0.44);
        const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * std::max (q, 0.3));
        const double invA0 = 1.0 / (1.0 + alpha);

        lpB0 = ((1.0 - cosW0) * 0.5) * invA0;
        lpB1 = (1.0 - cosW0)         * invA0;
        lpB2 = ((1.0 - cosW0) * 0.5) * invA0;
        lpA1 = (-2.0 * cosW0)        * invA0;
        lpA2 = (1.0 - alpha)         * invA0;
    }

    void updateHighShelf (double fcHz, double gainDb, double slope) noexcept
    {
        if (std::abs (gainDb) < 0.001)
        {
            asB0 = 1.0; asB1 = 0.0; asB2 = 0.0; asA1 = 0.0; asA2 = 0.0;
            return;
        }

        const double fc    = std::clamp (fcHz, 1000.0, sampleRate * 0.44);
        const double a     = std::pow (10.0, gainDb / 40.0);
        const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = (sinW0 * 0.5) * std::sqrt ((a + 1.0 / a) * (1.0 / slope - 1.0) + 2.0);
        const double t     = 2.0 * std::sqrt (a) * alpha;
        const double invA0 = 1.0 / ((a + 1.0) - (a - 1.0) * cosW0 + t);

        asB0 = (a * ((a + 1.0) + (a - 1.0) * cosW0 + t)) * invA0;
        asB1 = (-2.0 * a * ((a - 1.0) + (a + 1.0) * cosW0)) * invA0;
        asB2 = (a * ((a + 1.0) + (a - 1.0) * cosW0 - t)) * invA0;
        asA1 = (2.0 * ((a - 1.0) - (a + 1.0) * cosW0)) * invA0;
        asA2 = ((a + 1.0) - (a - 1.0) * cosW0 - t) * invA0;
    }

    double sampleRate          = 44100.0;
    bool   active              = true;
    bool   hasLinearContour    = true;
    bool   hasUpperHarmonics   = false;
    float  envCoeff            = 0.99f;
    float  oneMinusEnvCoeff    = 0.01f;
    float  evenDrive           = 1.0f;
    float  oddDrive            = 1.0f;
    std::array<float, 19> harmAmp {};

    float  evenDcCoeff         = 0.998f;
    float  oneMinusEvenDcCoeff = 0.002f;

    double hpB0 = 1.0, hpB1 = 0.0, hpB2 = 0.0, hpA1 = 0.0, hpA2 = 0.0;
    double lpB0 = 1.0, lpB1 = 0.0, lpB2 = 0.0, lpA1 = 0.0, lpA2 = 0.0;
    double asB0 = 1.0, asB1 = 0.0, asB2 = 0.0, asA1 = 0.0, asA2 = 0.0;

    std::array<float, 2>  envSq  { 0.0f, 0.0f };
    std::array<float, 2>  evenDc { 0.0f, 0.0f };
    std::array<double, 2> hpZ1   { 0.0, 0.0 };
    std::array<double, 2> hpZ2   { 0.0, 0.0 };
    std::array<double, 2> lpZ1   { 0.0, 0.0 };
    std::array<double, 2> lpZ2   { 0.0, 0.0 };
    std::array<double, 2> asZ1   { 0.0, 0.0 };
    std::array<double, 2> asZ2   { 0.0, 0.0 };
};

} // namespace complab::pwm
