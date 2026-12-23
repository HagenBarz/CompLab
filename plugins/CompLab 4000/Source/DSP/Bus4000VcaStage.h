/*
  ==============================================================================

    CompLab 4000
    Source/DSP/Bus4000VcaStage.h

    Dedicated 4000-series VCA core & console harmonic stage:
    - 4000 G-Bus (eSeriesConsole = false):
        * 100% linear (0.000 dB, 0.0 deg phase, 0 samples latency) when GR = 0 dB
        * Pure odd-symmetric Quad-VCA comb (H3..H15+; zero even harmonics)
          calibrated directly to SSL Native Bus Compressor 2
    - 4000 E-Bus (eSeriesConsole = true):
        * Early-80s dbx-202 Black-Can VCA asymmetry (warm H2 ~-66..-69 dBc)
          plus stronger odd VCA bite and subtle 14 Hz console transformer HPF
          (-0.85 dB @ 30 Hz, 0.00 dB @ 10/18 kHz, DC-blocked)
    - Zero fundamental level shift, zero heap allocations, denormal-safe

  ==============================================================================
*/

#pragma once

#include "Bus4000Model.h"
#include <array>
#include <cmath>

namespace complab::bus4000
{

class Bus4000VcaStage
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;

        // 15 ms RMS envelope tracker to normalize VCA core excursion cleanly
        envCoeff         = complab::calcTimeCoeff (15.0f, sampleRate);
        oneMinusEnvCoeff = 1.0f - envCoeff;

        // Early 4000E console transformer 1st-order HPF @ 14 Hz
        // (-0.85 dB @ 30 Hz, +8.0 deg @ 100 Hz, 0.00 dB @ 10/18 kHz, strips H2 DC)
        constexpr double kEHpfHz = 14.0;
        const double k     = std::tan (static_cast<double> (complab::kPi) * kEHpfHz / sampleRate);
        const double invA0 = 1.0 / (1.0 + k);
        eHpfB0 = static_cast<float> (invA0);
        eHpfB1 = static_cast<float> (-invA0);
        eHpfA1 = static_cast<float> ((k - 1.0) * invA0);

        reset();
    }

    void reset() noexcept
    {
        envSq.fill (0.0f);
        eHpfZ1.fill (0.0f);
    }

    template <bool ESeriesConsole>
    inline float processSample (int channel, float x, float grDb, float driveScale) noexcept
    {
        const size_t ch = (channel == 0) ? 0u : 1u;

        // Track post-VCA RMS level smoothly so VCA core harmonics track GR accurately
        const float sq = envCoeff * envSq[ch] + oneMinusEnvCoeff * (x * x);
        envSq[ch] = complab::flushDenormal (sq);

        float y = x;

        if (grDb > 0.01f && driveScale > 0.0001f && sq > 1.0e-12f)
        {
            const float peakRef = std::sqrt (2.0f * sq);
            const float u       = std::clamp (x / peakRef, -2.5f, 2.5f);

            // Pure odd-symmetric Quad-VCA core crossover nonlinearity minus exact linear fundamental
            // At k = 6.5: rich odd comb H3..H15+ matching SSL Native Bus Compressor 2:
            //   c1 = 1.26056, H3 = 0 dB, H5 = -5.7 dB, H7 = -10.4 dB, H9 = -14.8 dB
            constexpr float kShape     = 6.5f;
            constexpr float kFundSlope = 1.26056f;

            const float oddResidual = complab::fastTanh (kShape * u) - kFundSlope * u;
            const float grFactor    = std::min (grDb, 24.0f) * 0.000345f * driveScale;

            y += peakRef * grFactor * oddResidual;

            if constexpr (ESeriesConsole)
            {
                // Discrete dbx-202 Black-Can even-order warmth (H2 ~-66..-68 dBc @ 8 dB GR)
                const float h2Amt = (0.00035f + std::min (grDb, 24.0f) * 0.000085f);
                y += peakRef * h2Amt * (u * u);
            }
        }
        else if constexpr (ESeriesConsole)
        {
            // Subtle idle 4000E discrete op-amp/console warmth even at 0 dB GR
            if (sq > 1.0e-12f)
            {
                const float peakRef = std::sqrt (2.0f * sq);
                const float u       = std::clamp (x / peakRef, -2.5f, 2.5f);
                y += peakRef * 0.00035f * (u * u);
            }
        }

        if constexpr (ESeriesConsole)
        {
            // 14 Hz console transformer HPF (also removes all DC from H2 asymmetry)
            const float out = eHpfB0 * y + eHpfZ1[ch];
            eHpfZ1[ch] = complab::flushDenormal (eHpfB1 * y - eHpfA1 * out);
            return out;
        }

        return y;
    }

private:
    double sampleRate       = 44100.0;
    float  envCoeff         = 0.99f;
    float  oneMinusEnvCoeff = 0.01f;

    float eHpfB0 = 1.0f;
    float eHpfB1 = -1.0f;
    float eHpfA1 = -0.998f;

    std::array<float, 2> envSq  { 0.0f, 0.0f };
    std::array<float, 2> eHpfZ1 { 0.0f, 0.0f };
};

} // namespace complab::bus4000
