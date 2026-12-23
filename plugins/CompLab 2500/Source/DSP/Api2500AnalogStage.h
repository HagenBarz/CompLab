/*
  ==============================================================================

    CompLab 2500
    Source/DSP/Api2500AnalogStage.h

    Dedicated 2500-series analog modeling components:
    1. Api2500AnalogStage:
       - Discrete 2520 Op-Amp + 2503 Nickel/Steel Output Transformer stage
       - High-headroom studio precision at nominal levels (THD ~0.02% @ -6 dBFS,
         H2 ~-75 dBc, H3 ~-78 dBc, near-flat 30 Hz..18 kHz within 0.2 dB)
       - Musically blooms into warm H2 + punchy 2503 H3 iron saturation when
         driven hot via positive MAKEUP (+6..+24 dB)
       - 0 samples latency, DC-blocked via 6.5 Hz transformer HPF

    2. Api2500LinkShapeFilter:
       - Stereo cross-channel control-voltage filter for API LINK SHAPE:
         * OFF: Full-band cross-link (bypassed, zero CPU)
         * HP:  2nd-order Butterworth HPF @ 450 Hz (only highs link L<->R)
         * LP:  2nd-order Butterworth LPF @ 450 Hz (only lows link L<->R)
         * BP:  2nd-order Bandpass @ 900 Hz, Q=0.707 (only mids link L<->R)

  ==============================================================================
*/

#pragma once

#include "Api2500Model.h"
#include <array>
#include <cmath>

namespace complab::api2500
{

class Api2500AnalogStage
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        updateCoefficients();
        reset();
    }

    void reset() noexcept
    {
        hpfZ1.fill (0.0f);
        fluxLpZ1.fill (0.0f);
    }

    inline float processSample (int channel, float x) noexcept
    {
        const size_t ch = (channel == 0) ? 0u : 1u;

        // Low-frequency 2503 transformer core flux tracker (~160 Hz)
        const float flux = fluxLpZ1[ch] + fluxAlpha * (x - fluxLpZ1[ch]);
        fluxLpZ1[ch] = complab::flushDenormal (flux);

        // Discrete 2520 Class-AB op-amp + 2503 output iron soft headroom curve
        // Headroom rail H = 14.5 (+23 dBFS): ultra-clean at nominal, rich punch when driven
        constexpr float kInvRail   = 1.0f / 14.5f;
        constexpr float kRail      = 14.5f;
        constexpr float kAsymH2    = 0.00042f;
        constexpr float kFluxIron  = 0.0010f;

        const float u  = x * kInvRail;
        // Soft headroom compression (inline fastTanh, < -121 dB error)
        const float yMain = kRail * complab::fastTanh (u);

        // Subtle 2520 even-order warmth + frequency-dependent 2503 core hysteresis
        const float xClamped = std::clamp (x, -6.0f, 6.0f);
        const float yStage   = yMain
                             + kAsymH2 * (xClamped * xClamped)
                             - kFluxIron * (flux * flux * flux);

        // 2503 output transformer DC-blocking / subsonic 6.5 Hz HPF (also strips H2 DC)
        const float out = hpfB0 * yStage + hpfZ1[ch];
        hpfZ1[ch] = complab::flushDenormal (hpfB1 * yStage - hpfA1 * out);
        return out;
    }

private:
    void updateCoefficients() noexcept
    {
        // 1st-order bilinear HPF at 6.5 Hz (-0.20 dB @ 30 Hz, +3.7 deg @ 100 Hz, 0.00 dB @ 10 kHz)
        constexpr double kHpfHz = 6.5;
        const double k = std::tan (static_cast<double> (complab::kPi) * kHpfHz / sampleRate);
        const double invA0 = 1.0 / (1.0 + k);
        hpfB0 = static_cast<float> (invA0);
        hpfB1 = static_cast<float> (-invA0);
        hpfA1 = static_cast<float> ((k - 1.0) * invA0);

        // 1-pole flux tracker at 160 Hz for subtle 2503 LF transformer iron warmth
        constexpr double kFluxHz = 160.0;
        fluxAlpha = static_cast<float> (1.0 - std::exp (-2.0 * static_cast<double> (complab::kPi) * kFluxHz / sampleRate));
    }

    double sampleRate = 44100.0;

    float hpfB0     = 1.0f;
    float hpfB1     = -1.0f;
    float hpfA1     = -0.999f;
    float fluxAlpha = 0.02f;

    std::array<float, 2> hpfZ1    { 0.0f, 0.0f };
    std::array<float, 2> fluxLpZ1 { 0.0f, 0.0f };
};

class Api2500LinkShapeFilter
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
        z1.fill (0.0f);
        z2.fill (0.0f);
    }

    void setShape (Api2500LinkShape newShape) noexcept
    {
        if (newShape == shape && initialized)
            return;

        shape       = newShape;
        initialized = true;
        updateCoefficients();
    }

    Api2500LinkShape getShape() const noexcept { return shape; }

    inline float processSample (int channel, float x) noexcept
    {
        if (shape == Api2500LinkShape::Off)
            return x;

        const size_t ch = (channel == 0) ? 0u : 1u;
        const float y = b0 * x + z1[ch];
        z1[ch] = complab::flushDenormal (b1 * x - a1 * y + z2[ch]);
        z2[ch] = complab::flushDenormal (b2 * x - a2 * y);
        return y;
    }

private:
    void updateCoefficients() noexcept
    {
        if (shape == Api2500LinkShape::Off)
        {
            b0 = 1.0f; b1 = 0.0f; b2 = 0.0f;
            a1 = 0.0f; a2 = 0.0f;
            return;
        }

        const double maxF = sampleRate * 0.45;
        double fc = 450.0;
        double q  = 0.7071067811865475;

        if (shape == Api2500LinkShape::Bp)
        {
            fc = 900.0;
            q  = 0.7071067811865475;
        }

        fc = std::min (fc, maxF);
        const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * q);
        const double invA0 = 1.0 / (1.0 + alpha);

        if (shape == Api2500LinkShape::Hp)
        {
            b0 = static_cast<float> (((1.0 + cosW0) * 0.5) * invA0);
            b1 = static_cast<float> (-(1.0 + cosW0) * invA0);
            b2 = static_cast<float> (((1.0 + cosW0) * 0.5) * invA0);
        }
        else if (shape == Api2500LinkShape::Lp)
        {
            b0 = static_cast<float> (((1.0 - cosW0) * 0.5) * invA0);
            b1 = static_cast<float> ((1.0 - cosW0) * invA0);
            b2 = static_cast<float> (((1.0 - cosW0) * 0.5) * invA0);
        }
        else // Api2500LinkShape::Bp (constant 0 dB peak gain at fc)
        {
            b0 = static_cast<float> (alpha * invA0);
            b1 = 0.0f;
            b2 = static_cast<float> (-alpha * invA0);
        }

        a1 = static_cast<float> ((-2.0 * cosW0) * invA0);
        a2 = static_cast<float> ((1.0 - alpha) * invA0);
    }

    double           sampleRate  = 44100.0;
    Api2500LinkShape shape       = Api2500LinkShape::Off;
    bool             initialized = false;

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;

    std::array<float, 2> z1 { 0.0f, 0.0f };
    std::array<float, 2> z2 { 0.0f, 0.0f };
};

} // namespace complab::api2500
