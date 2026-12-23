/*
  ==============================================================================

    CompLab 2500
    Source/DSP/Api2500ThrustFilter.h

    Authentic stereo RC-ladder bilinear implementation of the patented API
    Thrust sidechain filter:
    - NORM: Flat (bypassed, 0 dB across entire spectrum)
    - MED:  Gentle LF cut (~-2.6 dB) and HF lift (~+2.6 dB), flat midrange
    - LOUD: True +10 dB/decade linear tilt across ~50 Hz..15 kHz, 0 dB @ 1 kHz

  ==============================================================================
*/

#pragma once

#include "Api2500Model.h"
#include <array>
#include <cmath>
#include <complex>

namespace complab::api2500
{

class Api2500ThrustFilter
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        reset();
        updateCoefficients();
    }

    void reset() noexcept
    {
        for (auto& ch : z1)
            ch.fill (0.0f);
    }

    void setMode (Api2500Thrust newMode) noexcept
    {
        if (newMode == mode && initialized)
            return;

        mode        = newMode;
        initialized = true;
        updateCoefficients();
    }

    float processSample (int channel, float x) noexcept
    {
        if (numStages <= 0)
            return x;

        const int ch = (channel == 0) ? 0 : 1;
        float y = x * normGain;

        for (int s = 0; s < numStages; ++s)
        {
            const auto& st = stages[static_cast<size_t> (s)];
            const float out = st.b0 * y + z1[static_cast<size_t> (ch)][static_cast<size_t> (s)];
            z1[static_cast<size_t> (ch)][static_cast<size_t> (s)] = complab::flushDenormal (st.b1 * y - st.a1 * out);
            y = out;
        }

        return y;
    }

private:
    struct FirstOrderStage
    {
        float b0 = 1.0f;
        float b1 = 0.0f;
        float a1 = 0.0f;
    };

    static FirstOrderStage makeZeroPole (double fZeroHz, double fPoleHz, double fs) noexcept
    {
        // Analog H(s) = (1 + s / wz) / (1 + s / wp) via bilinear transform with prewarping
        const double maxF = fs * 0.46;
        const double fz   = std::min (fZeroHz, maxF);
        const double fp   = std::min (fPoleHz, maxF);

        const double kz = std::tan (static_cast<double> (complab::kPi) * fz / fs);
        const double kp = std::tan (static_cast<double> (complab::kPi) * fp / fs);

        const double invWz = 1.0 / kz;
        const double invWp = 1.0 / kp;
        const double a0    = 1.0 + invWp;
        const double invA0 = 1.0 / a0;

        FirstOrderStage st;
        st.b0 = static_cast<float> ((1.0 + invWz) * invA0);
        st.b1 = static_cast<float> ((1.0 - invWz) * invA0);
        st.a1 = static_cast<float> ((1.0 - invWp) * invA0);
        return st;
    }

    static double evalStageMag (const FirstOrderStage& st, double freqHz, double fs) noexcept
    {
        const double w = 2.0 * static_cast<double> (complab::kPi) * freqHz / fs;
        const std::complex<double> zInv (std::cos (-w), std::sin (-w));
        const std::complex<double> num = static_cast<double> (st.b0) + static_cast<double> (st.b1) * zInv;
        const std::complex<double> den = 1.0 + static_cast<double> (st.a1) * zInv;
        return std::abs (num / den);
    }

    void updateCoefficients() noexcept
    {
        if (mode == Api2500Thrust::Norm)
        {
            numStages = 0;
            normGain  = 1.0f;
            return;
        }

        if (mode == Api2500Thrust::Med)
        {
            // Gentle LF attenuation (~-2.6 dB) and HF lift (~+2.6 dB), flat across midrange
            numStages = 2;
            stages[0] = makeZeroPole (75.0,   105.0,  sampleRate);
            stages[1] = makeZeroPole (4200.0, 5900.0, sampleRate);
        }
        else // Api2500Thrust::Loud
        {
            // Authentic 3-stage RC ladder: +10.0 dB/decade linear tilt pivoted at 1 kHz
            numStages = 3;
            stages[0] = makeZeroPole (45.0,   122.0,  sampleRate);
            stages[1] = makeZeroPole (330.0,  895.0,  sampleRate);
            stages[2] = makeZeroPole (2430.0, 6600.0, sampleRate);
        }

        // Normalize gain to exact 0.0 dB at 1000 Hz
        double mag1k = 1.0;
        for (int s = 0; s < numStages; ++s)
            mag1k *= evalStageMag (stages[static_cast<size_t> (s)], 1000.0, sampleRate);

        normGain = static_cast<float> ((mag1k > 1.0e-9) ? (1.0 / mag1k) : 1.0);
    }

    double        sampleRate  = 44100.0;
    Api2500Thrust mode        = Api2500Thrust::Norm;
    bool          initialized = false;
    int           numStages   = 0;
    float         normGain    = 1.0f;

    std::array<FirstOrderStage, 3>        stages {};
    std::array<std::array<float, 3>, 2>   z1 {};
};

} // namespace complab::api2500
