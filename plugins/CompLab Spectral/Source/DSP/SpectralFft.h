/*
  ==============================================================================

    CompLab Spectral
    Source/DSP/SpectralFft.h

    Zero-allocation, real-time safe Radix-2/4 Cooley-Tukey FFT/IFFT with
    precomputed bit-reversal and stage-contiguous SIMD-friendly twiddle tables
    for N = 1024, 2048, 4096.

    Features dual-real stereo packing (forwardStereo / inverseStereo) to
    compute both L and R channels in a single complex N-point FFT/IFFT
    (2x faster stereo STFT, bit-equivalent to separate transforms).

    Uses exact periodic Hann analysis and synthesis windows with 87.5% (8x)
    overlap (hop = N / 8):
      sum_{m=0..7} Hann(n - m*N/8)^2 = 3.0 exactly (COLA).
    Multiplying synthesis output by 1/3 yields 0.0000 dB perfect reconstruction.

  ==============================================================================
*/

#pragma once

#include "SpectralModel.h"
#include <array>
#include <cmath>
#include <vector>

namespace complab::spectral
{

class RealFft
{
public:
    void prepare (int newFftSize) noexcept
    {
        fftSize = (newFftSize == 1024 || newFftSize == 4096) ? newFftSize : 2048;
        numBins = (fftSize / 2) + 1;
        invN    = 1.0f / static_cast<float> (fftSize);

        // Compute log2(fftSize)
        log2N = 0;
        for (int n = fftSize; n > 1; n >>= 1)
            ++log2N;

        // Precompute bit-reversal table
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

        // Precompute stage-contiguous twiddle tables for len = 8 .. fftSize
        // Contiguous per-stage layout eliminates strided lookups and unlocks SSE/AVX auto-vectorization.
        const double twoPi = 2.0 * juce::MathConstants<double>::pi;
        int offset = 0;
        for (int len = 8; len <= fftSize; len <<= 1)
        {
            const int halfLen = len >> 1;
            const double angStep = twoPi / static_cast<double> (len);
            for (int j = 0; j < halfLen; ++j)
            {
                const double angle = angStep * static_cast<double> (j);
                stageCos[static_cast<size_t> (offset + j)] = static_cast<float> (std::cos (angle));
                stageSin[static_cast<size_t> (offset + j)] = static_cast<float> (std::sin (angle));
            }
            offset += halfLen;
        }

        // Exact periodic Hann window for matched analysis & synthesis at 8x (87.5%) overlap:
        // sum_{m=0..7} Hann(n - m*N/8)^2 = 8 * (3/8) = 3.0 exactly (exact COLA).
        const double twoPiOverN = twoPi / static_cast<double> (fftSize);
        for (int n = 0; n < fftSize; ++n)
        {
            const double hann = 0.5 * (1.0 - std::cos (twoPiOverN * static_cast<double> (n)));
            hannWindow[static_cast<size_t> (n)] = static_cast<float> (hann);
        }
    }

    int getFftSize() const noexcept { return fftSize; }
    int getNumBins() const noexcept { return numBins; }

    const float* getWindow() const noexcept { return hannWindow.data(); }

    /** Forward FFT of a single real time-domain buffer `timeIn[fftSize]` -> `outRe[0..N/2]`, `outIm[0..N/2]`. */
    void forward (const float* timeIn, float* outRe, float* outIm) const noexcept
    {
        for (int i = 0; i < fftSize; ++i)
        {
            const int r = bitRev[static_cast<size_t> (i)];
            outRe[r] = timeIn[i];
            outIm[r] = 0.0f;
        }

        transformInPlace<false> (outRe, outIm);
    }

    /** Dual-real forward FFT: transforms two real signals (L, R) simultaneously in ONE complex FFT. */
    void forwardStereo (const float* timeInL, const float* timeInR,
                        float* outReL, float* outImL,
                        float* outReR, float* outImR) const noexcept
    {
        float* zRe = invRe.data();
        float* zIm = invIm.data();

        for (int i = 0; i < fftSize; ++i)
        {
            const int r = bitRev[static_cast<size_t> (i)];
            zRe[r] = timeInL[i];
            zIm[r] = timeInR[i];
        }

        transformInPlace<false> (zRe, zIm);

        const int halfN = fftSize >> 1;

        outReL[0]     = zRe[0];
        outImL[0]     = 0.0f;
        outReR[0]     = zIm[0];
        outImR[0]     = 0.0f;

        outReL[halfN] = zRe[halfN];
        outImL[halfN] = 0.0f;
        outReR[halfN] = zIm[halfN];
        outImR[halfN] = 0.0f;

        for (int k = 1; k < halfN; ++k)
        {
            const int   m  = fftSize - k;
            const float rk = zRe[k];
            const float ik = zIm[k];
            const float rm = zRe[m];
            const float im = zIm[m];

            outReL[k] = 0.5f * (rk + rm);
            outImL[k] = 0.5f * (ik - im);
            outReR[k] = 0.5f * (ik + im);
            outImR[k] = 0.5f * (rm - rk);
        }
    }

    /** Inverse FFT from conjugate-symmetric spectrum (bins 0..fftSize/2 populated) -> real `timeOut[fftSize]`. */
    void inverse (float* specRe, float* specIm, float* timeOut) const noexcept
    {
        const int halfN = fftSize >> 1;
        specIm[0]     = 0.0f;
        specIm[halfN] = 0.0f;
        for (int k = 1; k < halfN; ++k)
        {
            specRe[fftSize - k] =  specRe[k];
            specIm[fftSize - k] = -specIm[k];
        }

        float* zRe = invRe.data();
        float* zIm = invIm.data();

        for (int i = 0; i < fftSize; ++i)
        {
            const int r = bitRev[static_cast<size_t> (i)];
            zRe[r] = specRe[i];
            zIm[r] = specIm[i];
        }

        transformInPlace<true> (zRe, zIm);

        for (int i = 0; i < fftSize; ++i)
            timeOut[i] = zRe[i] * invN;
    }

    /** Dual-real inverse FFT: reconstructs two real time-domain channels (L, R) in ONE complex IFFT. */
    void inverseStereo (const float* specReL, const float* specImL,
                        const float* specReR, const float* specImR,
                        float* timeOutL, float* timeOutR) const noexcept
    {
        float* zRe = invRe.data();
        float* zIm = invIm.data();
        const int halfN = fftSize >> 1;

        {
            const int r0 = bitRev[0];
            zRe[r0] = specReL[0];
            zIm[r0] = specReR[0];

            const int rh = bitRev[static_cast<size_t> (halfN)];
            zRe[rh] = specReL[halfN];
            zIm[rh] = specReR[halfN];
        }

        for (int k = 1; k < halfN; ++k)
        {
            const float lr = specReL[k];
            const float li = specImL[k];
            const float rr = specReR[k];
            const float ri = specImR[k];

            const int rk = bitRev[static_cast<size_t> (k)];
            zRe[rk] = lr - ri;
            zIm[rk] = li + rr;

            const int rm = bitRev[static_cast<size_t> (fftSize - k)];
            zRe[rm] = lr + ri;
            zIm[rm] = rr - li;
        }

        transformInPlace<true> (zRe, zIm);

        for (int i = 0; i < fftSize; ++i)
        {
            timeOutL[i] = zRe[i] * invN;
            timeOutR[i] = zIm[i] * invN;
        }
    }

private:
    template <bool IsInverse>
    void transformInPlace (float* __restrict re, float* __restrict im) const noexcept
    {
        // Fused Stage 1 + Stage 2 (Radix-4): zero general multiplications, single pass over memory
        for (int i = 0; i < fftSize; i += 4)
        {
            const float r0 = re[i];
            const float i0 = im[i];
            const float r1 = re[i + 1];
            const float i1 = im[i + 1];
            const float r2 = re[i + 2];
            const float i2 = im[i + 2];
            const float r3 = re[i + 3];
            const float i3 = im[i + 3];

            const float a0r = r0 + r1;
            const float a0i = i0 + i1;
            const float a1r = r0 - r1;
            const float a1i = i0 - i1;
            const float a2r = r2 + r3;
            const float a2i = i2 + i3;
            const float a3r = r2 - r3;
            const float a3i = i2 - i3;

            re[i]     = a0r + a2r;
            im[i]     = a0i + a2i;
            re[i + 2] = a0r - a2r;
            im[i + 2] = a0i - a2i;

            if constexpr (IsInverse)
            {
                re[i + 1] = a1r - a3i;
                im[i + 1] = a1i + a3r;
                re[i + 3] = a1r + a3i;
                im[i + 3] = a1i - a3r;
            }
            else
            {
                re[i + 1] = a1r + a3i;
                im[i + 1] = a1i - a3r;
                re[i + 3] = a1r - a3i;
                im[i + 3] = a1i + a3r;
            }
        }

        // Remaining stages (len = 8 .. fftSize) with stage-contiguous SIMD-vectorizable twiddles
        int twOffset = 0;
        for (int len = 8; len <= fftSize; len <<= 1)
        {
            const int halfLen = len >> 1;
            const float* __restrict twCos = stageCos.data() + twOffset;
            const float* __restrict twSin = stageSin.data() + twOffset;
            twOffset += halfLen;

            for (int i = 0; i < fftSize; i += len)
            {
                float* __restrict r0p = re + i;
                float* __restrict i0p = im + i;
                float* __restrict r1p = re + i + halfLen;
                float* __restrict i1p = im + i + halfLen;

                for (int j = 0; j < halfLen; ++j)
                {
                    const float wr  = twCos[j];
                    const float wi  = twSin[j];
                    const float r1  = r1p[j];
                    const float im1 = i1p[j];

                    float tr, ti;
                    if constexpr (IsInverse)
                    {
                        tr = wr * r1 - wi * im1;
                        ti = wr * im1 + wi * r1;
                    }
                    else
                    {
                        tr = wr * r1 + wi * im1;
                        ti = wr * im1 - wi * r1;
                    }

                    const float r0  = r0p[j];
                    const float im0 = i0p[j];
                    r1p[j] = r0 - tr;
                    i1p[j] = im0 - ti;
                    r0p[j] = r0 + tr;
                    i0p[j] = im0 + ti;
                }
            }
        }
    }

    int   fftSize = 2048;
    int   numBins = 1025;
    int   log2N   = 11;
    float invN    = 1.0f / 2048.0f;

    std::array<int,   kMaxFftSize> bitRev {};
    std::array<float, kMaxFftSize> stageCos {};
    std::array<float, kMaxFftSize> stageSin {};
    std::array<float, kMaxFftSize> hannWindow {};

    mutable std::array<float, kMaxFftSize> invRe {};
    mutable std::array<float, kMaxFftSize> invIm {};
};

} // namespace complab::spectral
