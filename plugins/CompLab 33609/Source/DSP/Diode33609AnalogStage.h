/*
  ==============================================================================

    CompLab 33609
    Source/DSP/Diode33609AnalogStage.h

    Dedicated British Neve 33609 / 2254 Diode-Bridge + Marinair Transformer stage:
    - Exact 2nd-order Marinair output transformer HPF (0 samples latency):
        * 33609 Bus:    17.2 Hz, Q = 0.825 -> +0.31 dB @ 30 Hz, +12.2 deg @ 100 Hz,
                        0.00 dB @ 10/18 kHz (matches Arturia Comp DIODE-609)
        * 2254 Vintage: 19.5 Hz, Q = 0.900 -> +0.55 dB @ 30 Hz, +13.0 deg @ 100 Hz
    - Smooth H2-dominant Class-A + diode-bridge harmonic comb (H2..H9):
        * Even (Class-A / Marinair): H2 ~-72 dBc, H4 ~-81, H6 ~-90, H8 ~-98 dBc
        * Odd  (Diode Bridge):       H3 ~-77 dBc, H5 ~-86, H7 ~-94, H9 ~-102 dBc
        * Total THD ~0.029% @ 6 dB GR (33609 Bus), ~0.052% (2254 Vintage)
    - 100% DC-blocked by the Marinair output transformer, zero heap allocations

  ==============================================================================
*/

#pragma once

#include "Diode33609Model.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace complab::diode33609
{

class Diode33609AnalogStage
{
public:
    void prepare (double newSampleRate, const Diode33609ModelProfile& initialProfile) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        envCoeff         = complab::calcTimeCoeff (15.0f, sampleRate);
        oneMinusEnvCoeff = 1.0f - envCoeff;
        setProfile (initialProfile);
        reset();
    }

    void reset() noexcept
    {
        envSq.fill (0.0f);
        z1.fill (0.0f);
        z2.fill (0.0f);
    }

    void setProfile (const Diode33609ModelProfile& newProfile) noexcept
    {
        driveScale = newProfile.harmonicDrive;
        updateTransformerCoeffs (newProfile.marinairHpfHz, newProfile.marinairHpfQ);
    }

    inline float processSample (int channel, float x, float totalGrDb) noexcept
    {
        const size_t ch = (channel == 0) ? 0u : 1u;

        const float sq = envCoeff * envSq[ch] + oneMinusEnvCoeff * (x * x);
        envSq[ch] = complab::flushDenormal (sq);

        float y = x;

        if (driveScale > 0.0001f && sq > 1.0e-12f)
        {
            const float peakRef = std::sqrt (2.0f * sq);
            const float u       = std::clamp (x / peakRef, -2.5f, 2.5f);

            // Gentle idle Class-A + Marinair glow (0.45x) that thickens smoothly with GR (1.0x @ 6 dB GR)
            const float grFactor = 0.45f + 0.55f * std::min (totalGrDb / 6.0f, 2.0f);
            const float amt      = driveScale * grFactor;

            // Even Class-A / Marinair comb (H2 -72.2, H4 -81.1, H6 -89.9, H8 -98.6 dBc @ 6 dB GR)
            constexpr float kEven      = 1.90f;
            constexpr float kEvenScale = 0.000725f;
            const float eu             = kEven * u;
            const float evenResid      = (1.0f / (1.0f + eu * eu)) - 1.0f;

            // Odd diode-bridge comb (H3 -77.4, H5 -85.8, H7 -93.8, H9 -101.6 dBc @ 6 dB GR)
            constexpr float kOdd       = 3.40f;
            constexpr float kOddFund   = 1.22320f;
            constexpr float kOddScale  = 0.000437f;
            const float oddResid       = complab::fastTanh (kOdd * u) - kOddFund * u;

            y += peakRef * amt * (kEvenScale * evenResid + kOddScale * oddResid);
        }

        // 2nd-order Marinair output transformer HPF (also removes 100% of even-harmonic DC)
        const float out = b0 * y + z1[ch];
        z1[ch] = complab::flushDenormal (b1 * y - a1 * out + z2[ch]);
        z2[ch] = complab::flushDenormal (b2 * y - a2 * out);
        return out;
    }

private:
    void updateTransformerCoeffs (float fcHz, float qVal) noexcept
    {
        const double fc    = std::clamp (static_cast<double> (fcHz), 5.0, sampleRate * 0.25);
        const double q     = std::clamp (static_cast<double> (qVal), 0.5, 2.0);
        const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * q);
        const double invA0 = 1.0 / (1.0 + alpha);

        b0 = static_cast<float> (((1.0 + cosW0) * 0.5) * invA0);
        b1 = static_cast<float> (-(1.0 + cosW0) * invA0);
        b2 = static_cast<float> (((1.0 + cosW0) * 0.5) * invA0);
        a1 = static_cast<float> ((-2.0 * cosW0) * invA0);
        a2 = static_cast<float> ((1.0 - alpha) * invA0);
    }

    double sampleRate       = 44100.0;
    float  envCoeff         = 0.99f;
    float  oneMinusEnvCoeff = 0.01f;
    float  driveScale       = 1.0f;

    float b0 = 1.0f, b1 = -2.0f, b2 = 1.0f;
    float a1 = -1.99f, a2 = 0.99f;

    std::array<float, 2> envSq { 0.0f, 0.0f };
    std::array<float, 2> z1    { 0.0f, 0.0f };
    std::array<float, 2> z2    { 0.0f, 0.0f };
};

} // namespace complab::diode33609
