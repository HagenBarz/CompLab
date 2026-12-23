/*
  ==============================================================================

    CompLab Shared Core
    DSP/SidechainFilter.h

    Real-time safe stereo sidechain conditioning:
    - 12 dB/oct Butterworth High-Pass Filter (Off / 20..250 Hz)
    - Optional High-Shelf Pre-Emphasis (e.g. LA-2A R37 HF sensitivity)

  ==============================================================================
*/

#pragma once

#include "../CompLab_Core.h"
#include <array>

namespace complab
{

class SidechainFilter
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        reset();
        updateHpfCoefficients();
        updateEmphasisCoefficients();
    }

    void reset() noexcept
    {
        hpfZ1.fill (0.0f);
        hpfZ2.fill (0.0f);
        empZ1.fill (0.0f);
        empZ2.fill (0.0f);
    }

    /** Sets HPF cutoff in Hz. Values <= 20.5 Hz bypass the HPF cleanly. */
    void setHighPassFrequency (float freqHz) noexcept
    {
        const float clamped = std::clamp (freqHz, 0.0f, static_cast<float> (sampleRate * 0.45));
        const bool shouldEnable = (clamped > 20.5f);

        if (shouldEnable == hpfEnabled && std::abs (clamped - hpfFreqHz) < 0.05f)
            return;

        hpfEnabled = shouldEnable;
        hpfFreqHz  = clamped;
        updateHpfCoefficients();
    }

    /** Sets high-shelf pre-emphasis amount in [0.0, 1.0] (up to +12 dB at ~1.8 kHz). */
    void setEmphasis (float normalizedAmount, float shelfFreqHz = 1800.0f) noexcept
    {
        const float clampedAmt  = std::clamp (normalizedAmount, 0.0f, 1.0f);
        const float clampedFreq = std::clamp (shelfFreqHz, 400.0f, static_cast<float> (sampleRate * 0.4));
        const bool shouldEnable = (clampedAmt > 0.001f);

        if (shouldEnable == emphasisEnabled
            && std::abs (clampedAmt - emphasisAmount) < 0.0005f
            && std::abs (clampedFreq - emphasisFreqHz) < 1.0f)
            return;

        emphasisEnabled = shouldEnable;
        emphasisAmount  = clampedAmt;
        emphasisFreqHz  = clampedFreq;
        updateEmphasisCoefficients();
    }

    float processSample (int channel, float input) noexcept
    {
        const int ch = (channel == 0) ? 0 : 1;
        float x = input;

        if (hpfEnabled)
        {
            const float y = hpfB0 * x + hpfZ1[ch];
            hpfZ1[ch]     = flushDenormal (hpfB1 * x - hpfA1 * y + hpfZ2[ch]);
            hpfZ2[ch]     = flushDenormal (hpfB2 * x - hpfA2 * y);
            x = y;
        }

        if (emphasisEnabled)
        {
            const float y = empB0 * x + empZ1[ch];
            empZ1[ch]     = flushDenormal (empB1 * x - empA1 * y + empZ2[ch]);
            empZ2[ch]     = flushDenormal (empB2 * x - empA2 * y);
            x = y;
        }

        return x;
    }

private:
    void updateHpfCoefficients() noexcept
    {
        if (! hpfEnabled)
        {
            hpfB0 = 1.0f; hpfB1 = 0.0f; hpfB2 = 0.0f;
            hpfA1 = 0.0f; hpfA2 = 0.0f;
            return;
        }

        const double w0    = 2.0 * static_cast<double> (kPi) * static_cast<double> (hpfFreqHz) / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        constexpr double q = 0.7071067811865476; // Butterworth
        const double alpha = sinW0 / (2.0 * q);
        const double invA0 = 1.0 / (1.0 + alpha);

        hpfB0 = static_cast<float> ((1.0 + cosW0) * 0.5 * invA0);
        hpfB1 = static_cast<float> (-(1.0 + cosW0) * invA0);
        hpfB2 = hpfB0;
        hpfA1 = static_cast<float> (-2.0 * cosW0 * invA0);
        hpfA2 = static_cast<float> ((1.0 - alpha) * invA0);
    }

    void updateEmphasisCoefficients() noexcept
    {
        if (! emphasisEnabled)
        {
            empB0 = 1.0f; empB1 = 0.0f; empB2 = 0.0f;
            empA1 = 0.0f; empA2 = 0.0f;
            return;
        }

        // Gentle high-shelf boost up to +12 dB (RBJ Audio EQ Cookbook)
        const double gainDb = static_cast<double> (emphasisAmount) * 12.0;
        const double A      = std::pow (10.0, gainDb / 40.0);
        const double w0     = 2.0 * static_cast<double> (kPi) * static_cast<double> (emphasisFreqHz) / sampleRate;
        const double cosW0  = std::cos (w0);
        const double sinW0  = std::sin (w0);
        constexpr double S  = 0.7;
        const double alpha  = (sinW0 * 0.5) * std::sqrt ((A + 1.0 / A) * (1.0 / S - 1.0) + 2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

        const double a0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha;
        const double invA0 = 1.0 / a0;

        empB0 = static_cast<float> (A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha) * invA0);
        empB1 = static_cast<float> (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0) * invA0);
        empB2 = static_cast<float> (A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha) * invA0);
        empA1 = static_cast<float> (2.0 * ((A - 1.0) - (A + 1.0) * cosW0) * invA0);
        empA2 = static_cast<float> (((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha) * invA0);
    }

    double sampleRate = 44100.0;

    bool  hpfEnabled = false;
    float hpfFreqHz  = 20.0f;
    float hpfB0 = 1.0f, hpfB1 = 0.0f, hpfB2 = 0.0f, hpfA1 = 0.0f, hpfA2 = 0.0f;
    std::array<float, 2> hpfZ1 { 0.0f, 0.0f };
    std::array<float, 2> hpfZ2 { 0.0f, 0.0f };

    bool  emphasisEnabled = false;
    float emphasisAmount  = 0.0f;
    float emphasisFreqHz  = 1800.0f;
    float empB0 = 1.0f, empB1 = 0.0f, empB2 = 0.0f, empA1 = 0.0f, empA2 = 0.0f;
    std::array<float, 2> empZ1 { 0.0f, 0.0f };
    std::array<float, 2> empZ2 { 0.0f, 0.0f };
};

} // namespace complab
