/*
  ==============================================================================

    CompLab MB 4
    Source/DSP/MultibandCrossover.h

    Zero-latency, phase-aligned 4-band Linkwitz-Riley crossover using
    Topology-Preserving Transform (TPT) SVF filters for glitch-free modulation.

    Balanced 2-level tree (split at f2 -> then low half at f1, high half at f3):
      - LR2 (12 dB/oct): single Q=0.5 SVF (LP - HP = exact 1st-order allpass A1)
      - LR4 (24 dB/oct): cascaded Butterworth SVFs (LP4 + HP4 = exact 2nd-order allpass A2)
      - Allpass phase compensation:
          L12 passes through A(f3) before splitting at f1;
          H34 passes through A(f1) before splitting at f3.
      - Result: B0 + B1 + B2 + B3 = A(f1) * A(f2) * A(f3) * x
        => Exact 0.0000 dB flat magnitude sum from DC to Nyquist!
        => Also provides exact phase-matched dry sum (B0+B1+B2+B3) for zero-comb parallel mix!

  ==============================================================================
*/

#pragma once

#include "MultibandModel.h"
#include <array>
#include <cmath>
#include <algorithm>

namespace complab::mb4
{

class TptSvf
{
public:
    void setCoefficients (double gVal, double kVal) noexcept
    {
        g  = gVal;
        k  = kVal;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void reset() noexcept
    {
        ic1eq = 0.0;
        ic2eq = 0.0;
    }

    void process (float xIn, float& lpOut, float& bpOut, float& hpOut) noexcept
    {
        const double x  = static_cast<double> (xIn);
        const double v3 = x - ic2eq;
        const double v1 = a1 * ic1eq + a2 * v3;
        const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0 * v1 - ic1eq;
        ic2eq = 2.0 * v2 - ic2eq;

        lpOut = static_cast<float> (v2);
        bpOut = static_cast<float> (v1);
        hpOut = static_cast<float> (x - k * v1 - v2);
    }

    float processAllpass2 (float x) noexcept
    {
        float lp, bp, hp;
        process (x, lp, bp, hp);
        return x - static_cast<float> (2.0 * k) * bp; // (s^2 - k*s + 1) / (s^2 + k*s + 1)
    }

private:
    double g = 0.1, k = 1.4142135623730951;
    double a1 = 1.0, a2 = 0.0, a3 = 0.0;
    double ic1eq = 0.0, ic2eq = 0.0;
};

class TptAllpass1
{
public:
    void setG (double gVal) noexcept
    {
        alpha = gVal / (1.0 + gVal);
    }

    void reset() noexcept { s1 = 0.0; }

    float process (float xIn) noexcept
    {
        const double x  = static_cast<double> (xIn);
        const double v  = (x - s1) * alpha;
        const double lp = v + s1;
        s1 = lp + v;
        return static_cast<float> (2.0 * lp - x); // (1 - s) / (1 + s)
    }

private:
    double alpha = 0.1;
    double s1    = 0.0;
};

/** Single-channel 2-way Linkwitz-Riley split (LR2 or LR4) + matching allpass. */
class LinkwitzRileySplit
{
public:
    void setG (double g, CrossoverSlope slopeToUse) noexcept
    {
        slope = slopeToUse;

        if (slope == CrossoverSlope::LR2_12dB)
        {
            // Q = 0.5 => k = 2.0
            lpStage1.setCoefficients (g, 2.0);
            ap1.setG (g);
        }
        else
        {
            // Cascaded Butterworth: Q = 1/sqrt(2) => k = sqrt(2)
            constexpr double kButt = 1.4142135623730951;
            lpStage1.setCoefficients (g, kButt);
            lpStage2.setCoefficients (g, kButt);
            hpStage2.setCoefficients (g, kButt);
            ap2.setCoefficients      (g, kButt);
        }
    }

    void setParams (float freqHz, double sampleRate, CrossoverSlope slopeToUse) noexcept
    {
        const double nyqLimit = sampleRate * 0.45;
        const double fc       = std::clamp (static_cast<double> (freqHz), 20.0, std::max (25.0, nyqLimit));
        const double g        = std::tan (juce::MathConstants<double>::pi * fc / sampleRate);
        setG (g, slopeToUse);
    }

    void reset() noexcept
    {
        lpStage1.reset();
        lpStage2.reset();
        hpStage2.reset();
        ap1.reset();
        ap2.reset();
    }

    void split (float x, float& lowOut, float& highOut) noexcept
    {
        float lp1, bp1, hp1;
        lpStage1.process (x, lp1, bp1, hp1);

        if (slope == CrossoverSlope::LR2_12dB)
        {
            lowOut  = lp1;
            highOut = -hp1; // Polarity inversion makes LP2 + (-HP2) = A1(s) exactly flat!
        }
        else
        {
            float lp2, bp2, hp2;
            lpStage2.process (lp1, lp2, bp2, hp2);
            float lp3, bp3, hp3;
            hpStage2.process (hp1, lp3, bp3, hp3);

            lowOut  = lp2;
            highOut = hp3;
        }
    }

    float processMatchingAllpass (float x) noexcept
    {
        if (slope == CrossoverSlope::LR2_12dB)
            return ap1.process (x);
        return ap2.processAllpass2 (x);
    }

private:
    CrossoverSlope slope = CrossoverSlope::LR4_24dB;
    TptSvf         lpStage1;
    TptSvf         lpStage2;
    TptSvf         hpStage2;
    TptAllpass1    ap1;
    TptSvf         ap2;
};

/** Stereo 4-band phase-aligned Linkwitz-Riley crossover. */
class MultibandCrossover
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate  = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        initialized = false;
        reset();
        updateFrequencies (120.0f, 850.0f, 4200.0f, CrossoverSlope::LR4_24dB);
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            splitMid[ch].reset();
            splitLow[ch].reset();
            splitHigh[ch].reset();
            apForLowHalf[ch].reset();
            apForHighHalf[ch].reset();
        }
    }

    void updateFrequencies (float f1Hz, float f2Hz, float f3Hz, CrossoverSlope slopeToUse) noexcept
    {
        // Enforce safe monotonic separation
        const float f1 = std::clamp (f1Hz, 30.0f, 1200.0f);
        const float f2 = std::clamp (f2Hz, std::max (80.0f,  f1 * 1.25f), 6000.0f);
        const float f3 = std::clamp (f3Hz, std::max (250.0f, f2 * 1.25f), 16000.0f);

        if (initialized
         && slopeToUse == currentSlope
         && std::abs (f1 - cachedF1) < 1.0e-3f
         && std::abs (f2 - cachedF2) < 1.0e-3f
         && std::abs (f3 - cachedF3) < 1.0e-3f)
            return;

        if (slopeToUse != currentSlope)
        {
            currentSlope = slopeToUse;
            reset();
        }

        cachedF1    = f1;
        cachedF2    = f2;
        cachedF3    = f3;
        initialized = true;

        // Compute only 3 std::tan() calls instead of 10 (shared across L/R and matching allpasses)
        const double nyqLimit = std::max (25.0, sampleRate * 0.45);
        const double piOverFs = juce::MathConstants<double>::pi / sampleRate;
        const double g1       = std::tan (piOverFs * std::clamp (static_cast<double> (f1), 20.0, nyqLimit));
        const double g2       = std::tan (piOverFs * std::clamp (static_cast<double> (f2), 20.0, nyqLimit));
        const double g3       = std::tan (piOverFs * std::clamp (static_cast<double> (f3), 20.0, nyqLimit));

        for (int ch = 0; ch < 2; ++ch)
        {
            splitMid[ch].setG      (g2, currentSlope);
            splitLow[ch].setG      (g1, currentSlope);
            splitHigh[ch].setG     (g3, currentSlope);
            apForLowHalf[ch].setG  (g3, currentSlope);
            apForHighHalf[ch].setG (g1, currentSlope);
        }
    }

    /** Splits one sample on channel `ch` (0 or 1) into 4 strictly phase-aligned bands. */
    void processSample (int ch, float x, std::array<float, kNumBands>& bandsOut) noexcept
    {
        float lowHalf  = 0.0f;
        float highHalf = 0.0f;
        splitMid[ch].split (x, lowHalf, highHalf);

        // Phase-align the two halves before their respective secondary splits
        const float alignedLowHalf  = apForLowHalf[ch].processMatchingAllpass  (lowHalf);
        const float alignedHighHalf = apForHighHalf[ch].processMatchingAllpass (highHalf);

        splitLow[ch].split  (alignedLowHalf,  bandsOut[0], bandsOut[1]);
        splitHigh[ch].split (alignedHighHalf, bandsOut[2], bandsOut[3]);
    }

    /** Computes exact analytical magnitude weights of the 4 bands at frequency `freqHz` (for UI transfer curve). */
    static std::array<float, kNumBands> computeBandWeights (float freqHz,
                                                            float f1Hz,
                                                            float f2Hz,
                                                            float f3Hz,
                                                            CrossoverSlope slope) noexcept
    {
        auto lrWeight = [slope] (float f, float fc) noexcept -> std::pair<float, float>
        {
            const float r  = f / std::max (1.0f, fc);
            const float r2 = r * r;
            if (slope == CrossoverSlope::LR2_12dB)
            {
                // |LP2| = 1 / (1 + r^2), |HP2| = r^2 / (1 + r^2), sum = 1.0 exactly!
                const float inv = 1.0f / (1.0f + r2);
                return { inv, r2 * inv };
            }
            // |LP4| = 1 / (1 + r^4), |HP4| = r^4 / (1 + r^4), sum = 1.0 exactly!
            const float r4  = r2 * r2;
            const float inv = 1.0f / (1.0f + r4);
            return { inv, r4 * inv };
        };

        const auto [wLowHalf, wHighHalf] = lrWeight (freqHz, f2Hz);
        const auto [wB0, wB1]            = lrWeight (freqHz, f1Hz);
        const auto [wB2, wB3]            = lrWeight (freqHz, f3Hz);

        return { wLowHalf * wB0, wLowHalf * wB1, wHighHalf * wB2, wHighHalf * wB3 };
    }

private:
    double         sampleRate   = 44100.0;
    CrossoverSlope currentSlope = CrossoverSlope::LR4_24dB;
    float          cachedF1     = 0.0f;
    float          cachedF2     = 0.0f;
    float          cachedF3     = 0.0f;
    bool           initialized  = false;

    std::array<LinkwitzRileySplit, 2> splitMid;
    std::array<LinkwitzRileySplit, 2> splitLow;
    std::array<LinkwitzRileySplit, 2> splitHigh;
    std::array<LinkwitzRileySplit, 2> apForLowHalf;
    std::array<LinkwitzRileySplit, 2> apForHighHalf;
};

} // namespace complab::mb4
