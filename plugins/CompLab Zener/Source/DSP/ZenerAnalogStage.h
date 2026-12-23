/*
  ==============================================================================

    CompLab Zener
    Source/DSP/ZenerAnalogStage.h

    Dedicated EMI TG12413 / Chandler Zener Diode-Bridge Analog Stage (0 latency):
    - 64-bit double linear filters (zero 32-bit DF2T low-frequency limit-cycle noise):
        * Abbey Road TG12345 contour: 11.4 Hz 1st-order HPF (-0.58 dB @ 30 Hz)
          + 10.5 kHz high-shelf (+0.19 dB @ 10 kHz, +0.31 dB @ 18 kHz)
    - Band-limited Chebyshev H2..H20 Zener diode-bridge harmonic bank:
        * TG12413: symmetrical odd-dominant Zener bridge (H3 -66.5 > H5 -78.8 > H2 -79.9,
          THD ~0.050% in Comp, scales musically in Limit & pure THD mode)
        * Zener Hot: pushed modded Chandler Zener (~0.28% THD in Comp, ~0.55% in THD)
        * Zener Clean: completely bypassed (0.000% THD, 0.000 dB, 0.0 deg)
        * 15 Hz 1-pole DC tracker strictly on even residual (-140 dBFS linear floor,
          zero -73 dBFS analog hiss)
    - Zero heap allocations, denormal-safe, real-time audio thread safe.

  ==============================================================================
*/

#pragma once

#include "ZenerModel.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace complab::zener
{

class ZenerAnalogStage
{
public:
    void prepare (double newSampleRate, const ZenerModelProfile& initialProfile) noexcept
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
        hsZ1.fill (0.0);
        hsZ2.fill (0.0);
    }

    void setProfile (const ZenerModelProfile& newProfile) noexcept
    {
        active           = newProfile.analogStageActive;
        hasLinearContour = newProfile.hasLinearContour;
        evenDrive        = newProfile.evenDrive;
        oddDrive         = newProfile.oddDrive;
        thdModeBoost     = newProfile.thdModeBoost;
        harmAmp          = newProfile.harmAmp;
        hasUpperHarmonics = false;
        for (size_t i = 8; i < harmAmp.size(); ++i)
            if (std::abs (harmAmp[i]) > 1.0e-9f)
                hasUpperHarmonics = true;

        if (hasLinearContour)
        {
            updateLowHpf1   (static_cast<double> (newProfile.lowHpfHz));
            updateHighShelf (static_cast<double> (newProfile.highShelfHz),
                             static_cast<double> (newProfile.highShelfGainDb),
                             static_cast<double> (newProfile.highShelfSlope));
        }
        else
        {
            hpB0 = 1.0; hpB1 = 0.0; hpA1 = 0.0;
            hsB0 = 1.0; hsB1 = 0.0; hsB2 = 0.0; hsA1 = 0.0; hsA2 = 0.0;
        }
    }

    bool isActive() const noexcept { return active; }

    inline float processSample (int channel, float x, float grDb, bool isThdMode) noexcept
    {
        const size_t ch = (channel == 0) ? 0u : 1u;

        const float sq = envCoeff * envSq[ch] + oneMinusEnvCoeff * (x * x);
        envSq[ch] = complab::flushDenormal (sq);

        float y = x;

        if ((evenDrive > 0.0001f || oddDrive > 0.0001f) && sq > 1.0e-12f)
        {
            const float peakRef = std::max (std::sqrt (2.015f * sq), std::abs (x));
            const float u       = x / peakRef;

            // Calibrated to unity at -12.0 dBFS PEAK output (peakRef = 0.2512) and ~5-6 dB GR
            const float levelDrive   = std::clamp (peakRef * (1.0f / 0.2512f), 0.05f, 2.50f);
            const float levelDriveHi = levelDrive * levelDrive;
            const float modeFactor   = isThdMode
                                           ? thdModeBoost
                                           : (0.86f + 0.14f * std::min (grDb * 0.18f, 2.5f));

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

            const float evenRaw = peakRef * modeFactor * evenDrive * (levelDrive * evenLow + levelDriveHi * evenHigh);
            evenDc[ch] = complab::flushDenormal (evenDcCoeff * evenDc[ch] + oneMinusEvenDcCoeff * evenRaw);
            const float evenAc  = evenRaw - evenDc[ch];
            const float oddOut  = peakRef * modeFactor * oddDrive  * (levelDrive * oddLow  + levelDriveHi * oddHigh);

            y += evenAc + oddOut;
        }
        else
        {
            evenDc[ch] = complab::flushDenormal (evenDcCoeff * evenDc[ch]);
            y -= evenDc[ch];
        }

        if (! hasLinearContour)
            return y;

        // 1. 1st-order British console coupling HPF (64-bit double)
        const double yd    = static_cast<double> (y);
        const double hpOut = hpB0 * yd + hpZ1[ch];
        hpZ1[ch] = hpB1 * yd - hpA1 * hpOut;
        if (std::abs (hpZ1[ch]) < 1.0e-30) hpZ1[ch] = 0.0;

        // 2. Abbey Road TG subtle top-end sheen shelf (64-bit double)
        const double hsOut = hsB0 * hpOut + hsZ1[ch];
        hsZ1[ch] = hsB1 * hpOut - hsA1 * hsOut + hsZ2[ch];
        hsZ2[ch] = hsB2 * hpOut - hsA2 * hsOut;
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

    double sampleRate          = 44100.0;
    bool   active              = true;
    bool   hasLinearContour    = true;
    bool   hasUpperHarmonics   = false;
    float  envCoeff            = 0.99f;
    float  oneMinusEnvCoeff    = 0.01f;
    float  evenDrive           = 1.0f;
    float  oddDrive            = 1.0f;
    float  thdModeBoost        = 2.6f;
    std::array<float, 19> harmAmp {};

    float  evenDcCoeff         = 0.998f;
    float  oneMinusEvenDcCoeff = 0.002f;

    double hpB0 = 1.0, hpB1 = 0.0, hpA1 = 0.0;
    double hsB0 = 1.0, hsB1 = 0.0, hsB2 = 0.0, hsA1 = 0.0, hsA2 = 0.0;

    std::array<float, 2>  envSq  { 0.0f, 0.0f };
    std::array<float, 2>  evenDc { 0.0f, 0.0f };
    std::array<double, 2> hpZ1   { 0.0, 0.0 };
    std::array<double, 2> hsZ1   { 0.0, 0.0 };
    std::array<double, 2> hsZ2   { 0.0, 0.0 };
};

} // namespace complab::zener
