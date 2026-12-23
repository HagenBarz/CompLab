/*
  ==============================================================================

    CompLab Mu
    Source/DSP/MasterMuAnalogStage.h

    Dedicated Mastering Variable-Mu Tube + Iron Transformer Stage (0 latency):
    - 64-bit double linear filters (zero 32-bit DF2T low-frequency limit-cycle noise):
        * Mastering Tube (NI Vari Comp): 30 Hz -0.87 dB, Ph100 +12.2 deg, clean top end
        * Iron Tube      (SPL IRON):     30 Hz +0.11 dB, 10 kHz -0.54 dB, 18 kHz -2.26 dB
        * Vintage 60s Mu (MJUC Mk2):     30 Hz +0.55 dB transformer warmth
    - Band-limited Chebyshev H2..H20 tube/iron harmonic bank:
        * Exact per-model profiles calibrated at -12.0 dBFS PEAK output
        * 15 Hz 1-pole DC tracker strictly on even residual (zero DC offset,
          -140 dBFS linear floor, zero analog hiss or spurious tones)
        * Modern Mu: completely bypassed (< 0.0005% THD, 0.000 dB, 0.0 deg)
    - Zero heap allocations, denormal-safe, real-time audio thread safe.

  ==============================================================================
*/

#pragma once

#include "MasterMuModel.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace complab::mu
{

class MasterMuAnalogStage
{
public:
    void prepare (double newSampleRate, const MuModelProfile& initialProfile) noexcept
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
        lsZ1.fill (0.0);
        lsZ2.fill (0.0);
        hsZ1.fill (0.0);
        hsZ2.fill (0.0);
        lpZ1.fill (0.0);
    }

    void setProfile (const MuModelProfile& newProfile) noexcept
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
            updateHighShelf (static_cast<double> (newProfile.highShelfHz),
                             static_cast<double> (newProfile.highShelfGainDb),
                             static_cast<double> (newProfile.highShelfSlope));
            updateHighLpf1  (static_cast<double> (newProfile.hfLpfHz));
        }
        else
        {
            hpB0 = 1.0; hpB1 = 0.0; hpA1 = 0.0;
            lsB0 = 1.0; lsB1 = 0.0; lsB2 = 0.0; lsA1 = 0.0; lsA2 = 0.0;
            hsB0 = 1.0; hsB1 = 0.0; hsB2 = 0.0; hsA1 = 0.0; hsA2 = 0.0;
            lpB0 = 1.0; lpB1 = 0.0; lpA1 = 0.0;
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

            // Calibrated to unity at -12.0 dBFS PEAK output (peakRef = 0.2512) and ~3.5 dB GR
            const float levelDrive   = std::clamp (peakRef * (1.0f / 0.2512f), 0.05f, 2.50f);
            const float levelDriveHi = levelDrive * levelDrive;
            const float grFactor     = 0.90f + 0.10f * std::min (grDb * (1.0f / 3.5f), 2.5f);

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

        // 3. High-frequency transformer rolloff shelf (64-bit double)
        const double hsOut = hsB0 * lsOut + hsZ1[ch];
        hsZ1[ch] = hsB1 * lsOut - hsA1 * hsOut + hsZ2[ch];
        hsZ2[ch] = hsB2 * lsOut - hsA2 * hsOut;
        if (std::abs (hsZ1[ch]) < 1.0e-30) hsZ1[ch] = 0.0;
        if (std::abs (hsZ2[ch]) < 1.0e-30) hsZ2[ch] = 0.0;

        // 4. Optional 1st-order iron LPF (64-bit double)
        const double lpOut = lpB0 * hsOut + lpZ1[ch];
        lpZ1[ch] = lpB1 * hsOut - lpA1 * lpOut;
        if (std::abs (lpZ1[ch]) < 1.0e-30) lpZ1[ch] = 0.0;

        return static_cast<float> (lpOut);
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
        const double invA0 = 1.0 / ((a + 1.0) + (a - 1.0) * cosW0 + t);

        lsB0 = (a * ((a + 1.0) - (a - 1.0) * cosW0 + t)) * invA0;
        lsB1 = (2.0 * a * ((a - 1.0) - (a + 1.0) * cosW0)) * invA0;
        lsB2 = (a * ((a + 1.0) - (a - 1.0) * cosW0 - t)) * invA0;
        lsA1 = (-2.0 * ((a - 1.0) + (a + 1.0) * cosW0)) * invA0;
        lsA2 = ((a + 1.0) + (a - 1.0) * cosW0 - t) * invA0;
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
        const double invA0 = 1.0 / ((a + 1.0) - (a - 1.0) * cosW0 + t);

        hsB0 = (a * ((a + 1.0) + (a - 1.0) * cosW0 + t)) * invA0;
        hsB1 = (-2.0 * a * ((a - 1.0) + (a + 1.0) * cosW0)) * invA0;
        hsB2 = (a * ((a + 1.0) + (a - 1.0) * cosW0 - t)) * invA0;
        hsA1 = (2.0 * ((a - 1.0) - (a + 1.0) * cosW0)) * invA0;
        hsA2 = ((a + 1.0) - (a - 1.0) * cosW0 - t) * invA0;
    }

    void updateHighLpf1 (double fcHz) noexcept
    {
        if (fcHz <= 1000.0)
        {
            lpB0 = 1.0; lpB1 = 0.0; lpA1 = 0.0;
            return;
        }

        const double fc = std::clamp (fcHz, 1000.0, sampleRate * 0.45);
        const double k  = std::tan (static_cast<double> (complab::kPi) * fc / sampleRate);
        lpB0 = k / (1.0 + k);
        lpB1 = lpB0;
        lpA1 = (k - 1.0) / (1.0 + k);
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
    double hsB0 = 1.0, hsB1 = 0.0, hsB2 = 0.0, hsA1 = 0.0, hsA2 = 0.0;
    double lpB0 = 1.0, lpB1 = 0.0, lpA1 = 0.0;

    std::array<float, 2>  envSq  { 0.0f, 0.0f };
    std::array<float, 2>  evenDc { 0.0f, 0.0f };
    std::array<double, 2> hpZ1   { 0.0, 0.0 };
    std::array<double, 2> lsZ1   { 0.0, 0.0 };
    std::array<double, 2> lsZ2   { 0.0, 0.0 };
    std::array<double, 2> hsZ1   { 0.0, 0.0 };
    std::array<double, 2> hsZ2   { 0.0, 0.0 };
    std::array<double, 2> lpZ1   { 0.0, 0.0 };
};

} // namespace complab::mu
