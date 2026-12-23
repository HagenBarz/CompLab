/*
  ==============================================================================

    CompLab Analyzer
    Source/DSP/AnalyzerFft.h

    Zero-allocation, real-time safe Radix-2 Cooley-Tukey FFT up to 16384 points
    with 4-term Blackman-Harris window (< -92 dB sidelobes, clean THD analysis
    down to < -115 dBFS) and rectangular window (for linear impulse response).

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace complab::analyzer
{

class AnalyzerFft
{
public:
    static constexpr int kMaxFftSize = 16384;
    static constexpr int kMaxBins    = (kMaxFftSize / 2) + 1;

    void prepare (int newSize) noexcept
    {
        int s = 1024;
        while (s < newSize && s < kMaxFftSize)
            s <<= 1;
        fftSize = std::clamp (s, 1024, kMaxFftSize);
        numBins = (fftSize / 2) + 1;
        invN    = 1.0f / static_cast<float> (fftSize);

        log2N = 0;
        for (int n = fftSize; n > 1; n >>= 1)
            ++log2N;

        for (int i = 0; i < fftSize; ++i)
        {
            int rev = 0;
            int x   = i;
            for (int b = 0; b < log2N; ++b)
            {
                rev = (rev << 1) | (x & 1);
                x >>= 1;
            }
            bitRev[static_cast<size_t> (i)] = rev;
        }

        const double twoPiOverN = 2.0 * juce::MathConstants<double>::pi / static_cast<double> (fftSize);
        for (int k = 0; k < fftSize / 2; ++k)
        {
            const double angle = twoPiOverN * static_cast<double> (k);
            twiddleCos[static_cast<size_t> (k)] = static_cast<float> (std::cos (angle));
            twiddleSin[static_cast<size_t> (k)] = static_cast<float> (std::sin (angle));
        }

        // Exact 4-term Blackman-Harris window (sidelobe suppression < -92 dB)
        double coherentGainSum = 0.0;
        for (int n = 0; n < fftSize; ++n)
        {
            const double ph = twoPiOverN * static_cast<double> (n);
            const double w  = 0.35875
                            - 0.48829 * std::cos (ph)
                            + 0.14128 * std::cos (2.0 * ph)
                            - 0.01168 * std::cos (3.0 * ph);
            bhWindow[static_cast<size_t> (n)] = static_cast<float> (w);
            coherentGainSum += w;
        }

        // Scale so a full-scale 0 dBFS sine produces 0.0 dBFS peak magnitude at its bin
        bhMagScale = (coherentGainSum > 1.0) ? static_cast<float> (2.0 / coherentGainSum) : invN;
    }

    int   getSize()       const noexcept { return fftSize; }
    int   getNumBins()    const noexcept { return numBins; }
    float getBhMagScale() const noexcept { return bhMagScale; }

    /** Forward FFT of real input buffer of length `fftSize`. If `applyBlackmanHarris` is true,
        applies the 4-term Blackman-Harris window (for harmonics/THD); otherwise rectangular (for impulse).
    */
    void forwardReal (const float* timeIn,
                      float* outRe,
                      float* outIm,
                      bool applyBlackmanHarris) const noexcept
    {
        if (applyBlackmanHarris)
        {
            for (int i = 0; i < fftSize; ++i)
            {
                const int r = bitRev[static_cast<size_t> (i)];
                outRe[r] = timeIn[i] * bhWindow[static_cast<size_t> (i)];
                outIm[r] = 0.0f;
            }
        }
        else
        {
            for (int i = 0; i < fftSize; ++i)
            {
                const int r = bitRev[static_cast<size_t> (i)];
                outRe[r] = timeIn[i];
                outIm[r] = 0.0f;
            }
        }

        transformInPlace (outRe, outIm);
    }

private:
    void transformInPlace (float* re, float* im) const noexcept
    {
        // Stage 1 (len = 2)
        for (int i = 0; i < fftSize; i += 2)
        {
            const float r0 = re[i],     i0 = im[i];
            const float r1 = re[i + 1], i1 = im[i + 1];
            re[i]     = r0 + r1; im[i]     = i0 + i1;
            re[i + 1] = r0 - r1; im[i + 1] = i0 - i1;
        }

        // Stage 2 (len = 4, sinSign = -1 for forward FFT)
        for (int i = 0; i < fftSize; i += 4)
        {
            {
                const float r0 = re[i],     i0 = im[i];
                const float r1 = re[i + 2], i1 = im[i + 2];
                re[i]     = r0 + r1; im[i]     = i0 + i1;
                re[i + 2] = r0 - r1; im[i + 2] = i0 - i1;
            }
            {
                const float r0 = re[i + 1], i0 = im[i + 1];
                const float tr =  im[i + 3];
                const float ti = -re[i + 3];
                re[i + 1] = r0 + tr; im[i + 1] = i0 + ti;
                re[i + 3] = r0 - tr; im[i + 3] = i0 - ti;
            }
        }

        const float* twCos = twiddleCos.data();
        const float* twSin = twiddleSin.data();

        for (int len = 8; len <= fftSize; len <<= 1)
        {
            const int halfLen = len >> 1;
            const int stride  = fftSize / len;

            for (int i = 0; i < fftSize; i += len)
            {
                int twIdx = 0;
                for (int j = 0; j < halfLen; ++j)
                {
                    const float wr =  twCos[twIdx];
                    const float wi = -twSin[twIdx];
                    twIdx += stride;

                    const int i0 = i + j;
                    const int i1 = i0 + halfLen;

                    const float r1  = re[i1], im1 = im[i1];
                    const float tr  = wr * r1 - wi * im1;
                    const float ti  = wr * im1 + wi * r1;
                    const float r0  = re[i0], im0 = im[i0];

                    re[i1] = r0 - tr; im[i1] = im0 - ti;
                    re[i0] = r0 + tr; im[i0] = im0 + ti;
                }
            }
        }
    }

    int   fftSize    = 16384;
    int   numBins    = 8193;
    int   log2N      = 14;
    float invN       = 1.0f / 16384.0f;
    float bhMagScale = 1.0f / 8192.0f;

    std::array<int,   kMaxFftSize>     bitRev {};
    std::array<float, kMaxFftSize / 2> twiddleCos {};
    std::array<float, kMaxFftSize / 2> twiddleSin {};
    std::array<float, kMaxFftSize>     bhWindow {};
};

} // namespace complab::analyzer
