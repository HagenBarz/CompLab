/*
  ==============================================================================

    CompLab Spectral
    Source/DSP/SpectralEngine.h

    Zero-phase, artefact-free STFT Spectral Compressor (87.5% / 8x overlap-add,
    matched periodic Hann^2 COLA analysis/synthesis windows: sum = 3.0, scale = 1/3).

    Supports:
      - 4 Modes:
          1. Resonance Smooth - Adaptive relative resonance suppression
          2. Spectral Comp    - Multi-bin downward spectral compression
          3. Sidechain Carve  - External sidechain dynamic frequency unmasking
          4. Spectral Balance - Upward + Downward spectral OTT / target balancing
                                (plus optional EXT sidechain spectral matching)
      - 3 FFT Resolutions: 1024 / 2048 / 4096 (exact latency = fftSize samples)
      - 3 Stereo Modes: Peak-Linked (100% link), Dual Mono, Mid/Side (M/S)
      - Exact zero-comb frequency-domain parallel Mix & Delta Listen
      - Peak-preserving main-lobe spectral smoother (full depth + <-105 dBFS spurs)
      - Bipolar per-bin attack/release dB ballistics + 4-node curve & focus mask

  ==============================================================================
*/

#pragma once

#include "SpectralFft.h"
#include "SpectralMeterData.h"
#include <array>
#include <algorithm>
#include <cmath>

namespace complab::spectral
{

class SpectralEngine
{
public:
    void prepare (double newSampleRate, FftResolution resolution) noexcept
    {
        sampleRate       = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentRes       = resolution;
        fftSize          = getFftSizeFromResolution (resolution);
        hopSize          = fftSize / 8; // 87.5% (8x) COLA overlap for ultra-clean sidebands & smooth ballistics
        numBins          = (fftSize / 2) + 1;
        numDisplayPoints = getDisplayPointsForResolution (resolution);

        fft.prepare (fftSize);
        precomputeBinTables();
        weightsValid = false;

        // Throttle expensive UI spectrum publish to ~65 Hz (UI renders at 60 Hz)
        displayHopStride = std::max (1, static_cast<int> (std::floor (sampleRate / (static_cast<double> (hopSize) * 65.0))));
        displayHopCounter = 0;

        // Smooth ~0.6 ms time constant for click-free seek flushes and bypass transitions (-80 dB in ~5.5 ms)
        declickDecay = static_cast<float> (std::exp (-1.0 / (0.0006 * sampleRate)));

        outputGainSmoothed.reset (sampleRate, 0.015);
        outputGainSmoothed.setCurrentAndTargetValue (1.0f);

        mixSmoothed.reset (sampleRate, 0.015);
        mixSmoothed.setCurrentAndTargetValue (1.0f);

        reset();
    }

    int getLatencySamples() const noexcept
    {
        return fftSize;
    }

    void reset() noexcept
    {
        clearBuffers();
        wasBypassed = false;
        lastOutL    = 0.0f;
        lastOutR    = 0.0f;
        declickL    = 0.0f;
        declickR    = 0.0f;
    }

    /** Clears all STFT ring/overlap/FIFO buffers on DAW seek or transport reset while
        smoothly decaying the last output sample (~3 ms) to prevent cut-off clicks. */
    void flushForSeek() noexcept
    {
        clearBuffers();
        declickL = lastOutL;
        declickR = lastOutR;
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const SpectralParameters& params,
                  SpectralMeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.resolution != currentRes)
            prepare (sampleRate, params.resolution);

        auto* left  = buffer.getWritePointer (0);
        auto* right = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;
        const bool isStereo = (right != nullptr);

        const float* extL = nullptr;
        const float* extR = nullptr;
        if (extSidechain != nullptr
         && extSidechain->getNumChannels() > 0
         && extSidechain->getNumSamples() >= numSamples)
        {
            extL = extSidechain->getReadPointer (0);
            extR = (extSidechain->getNumChannels() > 1) ? extSidechain->getReadPointer (1) : extL;
        }
        const bool hasExtSc = (extL != nullptr);

        outputGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.outputDb, -18.0f, 18.0f)));
        mixSmoothed.setTargetValue        (std::clamp (params.mix * 0.01f, 0.0f, 1.0f));

        // Frame-rate ballistics coefficients
        const double hopSec = static_cast<double> (hopSize) / sampleRate;
        const double atkSec = std::max (0.001, static_cast<double> (params.attackMs)  * 0.001);
        const double relSec = std::max (0.015, static_cast<double> (params.releaseMs) * 0.001);
        frameAtkCoeff = 1.0f - static_cast<float> (std::exp (-hopSec / atkSec));
        frameRelCoeff = 1.0f - static_cast<float> (std::exp (-hopSec / relSec));

        // Precompute per-bin sensitivity weight & focus mask once per block
        updateBinWeights (params);

        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float outPeak   = 0.0f;

        const int ringMask = fftSize - 1;
        const int fifoMask = kOutFifoSize - 1;

        // Zero-CPU bypass fastpath: reads directly from the fftSize-sample input ring buffer
        // so PDC latency remains bit-exact (1024/2048/4096 smp) without running any STFT frames.
        if (params.bypass)
        {
            if (! wasBypassed)
            {
                wasBypassed = true;
                for (int ch = 0; ch < 2; ++ch)
                    envGrDb[ch].fill (0.0f);

                // Smoothly bridge any level/gain jump from the last active sample to the dry ring sample
                const float firstDryL = inRing[0][static_cast<size_t> (inWritePos)];
                const float firstDryR = inRing[1][static_cast<size_t> (inWritePos)];
                declickL = lastOutL - firstDryL;
                declickR = lastOutR - firstDryR;
            }

            // Hold output gain at unity while bypassed so un-bypass ramps smoothly from 1.0 -> target
            outputGainSmoothed.setCurrentAndTargetValue (1.0f);

            for (int i = 0; i < numSamples; ++i)
            {
                const float xL = left[i];
                const float xR = isStereo ? right[i] : xL;
                const float sL = hasExtSc ? extL[i] : 0.0f;
                const float sR = hasExtSc ? extR[i] : 0.0f;

                float yL = inRing[0][static_cast<size_t> (inWritePos)];
                float yR = inRing[1][static_cast<size_t> (inWritePos)];

                inRing[0][static_cast<size_t> (inWritePos)] = xL;
                inRing[1][static_cast<size_t> (inWritePos)] = xR;
                scRing[0][static_cast<size_t> (inWritePos)] = sL;
                scRing[1][static_cast<size_t> (inWritePos)] = sR;
                inWritePos = (inWritePos + 1) & ringMask;

                if (declickL != 0.0f || declickR != 0.0f)
                {
                    yL += declickL;
                    yR += declickR;
                    declickL *= declickDecay;
                    declickR *= declickDecay;
                    if (std::abs (declickL) < 1.0e-6f && std::abs (declickR) < 1.0e-6f)
                    {
                        declickL = 0.0f;
                        declickR = 0.0f;
                    }
                }

                (void) mixSmoothed.getNextValue();

                left[i] = yL;
                outSumSqL += yL * yL;
                outPeak    = std::max (outPeak, std::abs (yL));

                if (isStereo)
                {
                    right[i] = yR;
                    outSumSqR += yR * yR;
                    outPeak    = std::max (outPeak, std::abs (yR));
                    lastOutL   = yL;
                    lastOutR   = yR;
                }
                else
                {
                    outSumSqR += yL * yL;
                    lastOutL   = yL;
                    lastOutR   = yL;
                }
            }

            const float invN = 1.0f / static_cast<float> (numSamples);
            meterData.publishGlobalLevels (complab::fastPowerToDb (outSumSqL * invN),
                                           complab::fastPowerToDb (outSumSqR * invN),
                                           outPeak);
            return;
        }

        if (wasBypassed)
        {
            wasBypassed = false;
            outOverlap[0].fill (0.0f);
            outOverlap[1].fill (0.0f);
            outFifo[0].fill (0.0f);
            outFifo[1].fill (0.0f);
            hopCounter  = 0;
            outReadPos  = 0;
            outWritePos = hopSize % kOutFifoSize;

            // 1. Seed the initial 1-hop FIFO cushion with delayed dry ring samples
            for (int n = 0; n < hopSize; ++n)
            {
                const int rIdx = (inWritePos + n) & ringMask;
                outFifo[0][static_cast<size_t> (n)] = inRing[0][static_cast<size_t> (rIdx)];
                outFifo[1][static_cast<size_t> (n)] = inRing[1][static_cast<size_t> (rIdx)];
            }

            // 2. Seed outOverlap with the exact complementary Hann^2 COLA tail from inRing so
            //    un-bypass has 0.000 dB level dip and zero discontinuity across all subsequent hops.
            const int preLen = fftSize - hopSize;
            for (int n = 0; n < preLen; ++n)
            {
                const int   rIdx = (inWritePos + hopSize + n) & ringMask;
                const float pw   = preColaWeight[static_cast<size_t> (n)];
                outOverlap[0][static_cast<size_t> (n)] = inRing[0][static_cast<size_t> (rIdx)] * pw;
                outOverlap[1][static_cast<size_t> (n)] = inRing[1][static_cast<size_t> (rIdx)] * pw;
            }
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const float xL = left[i];
            const float xR = isStereo ? right[i] : xL;

            const float sL = hasExtSc ? extL[i] : 0.0f;
            const float sR = hasExtSc ? extR[i] : 0.0f;

            inRing[0][static_cast<size_t> (inWritePos)] = xL;
            inRing[1][static_cast<size_t> (inWritePos)] = xR;
            scRing[0][static_cast<size_t> (inWritePos)] = sL;
            scRing[1][static_cast<size_t> (inWritePos)] = sR;

            inWritePos = (inWritePos + 1) & ringMask;

            const float outGain = outputGainSmoothed.getNextValue();
            const float wetMix  = mixSmoothed.getNextValue();

            // Read latency-aligned output sample (exact `fftSize` PDC alignment even in Bypass for click-free A/B)
            float yL = outFifo[0][static_cast<size_t> (outReadPos)] * outGain;
            float yR = outFifo[1][static_cast<size_t> (outReadPos)] * outGain;
            outReadPos = (outReadPos + 1) & fifoMask;

            if (declickL != 0.0f || declickR != 0.0f)
            {
                yL += declickL;
                yR += declickR;
                declickL *= declickDecay;
                declickR *= declickDecay;
                if (std::abs (declickL) < 1.0e-6f && std::abs (declickR) < 1.0e-6f)
                {
                    declickL = 0.0f;
                    declickR = 0.0f;
                }
            }

            left[i] = yL;
            outSumSqL += yL * yL;
            outPeak    = std::max (outPeak, std::abs (yL));

            if (isStereo)
            {
                right[i] = yR;
                outSumSqR += yR * yR;
                outPeak    = std::max (outPeak, std::abs (yR));
                lastOutL   = yL;
                lastOutR   = yR;
            }
            else
            {
                outSumSqR += yL * yL;
                lastOutL   = yL;
                lastOutR   = yL;
            }

            if (++hopCounter >= hopSize)
            {
                hopCounter = 0;
                processSpectralFrame (isStereo, hasExtSc, wetMix, params, meterData);
            }
        }

        const float invN = 1.0f / static_cast<float> (numSamples);
        meterData.publishGlobalLevels (complab::fastPowerToDb (outSumSqL * invN),
                                       complab::fastPowerToDb (outSumSqR * invN),
                                       outPeak);
    }

private:
    static constexpr int kOutFifoSize = 8192; // Power of 2, strictly > kMaxFftSize + maxHop

    void clearBuffers() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            inRing[ch].fill (0.0f);
            scRing[ch].fill (0.0f);
            outOverlap[ch].fill (0.0f);
            outFifo[ch].fill (0.0f);
            envGrDb[ch].fill (0.0f);
        }

        inWritePos        = 0;
        hopCounter        = 0;
        displayHopCounter = 0;
        outReadPos        = 0;
        // 1-hop FIFO cushion gives exact total latency = fftSize samples (1024 / 2048 / 4096)
        outWritePos = hopSize % kOutFifoSize;
    }

    void precomputeBinTables() noexcept
    {
        const float binHz = static_cast<float> (sampleRate) / static_cast<float> (fftSize);

        // Exact coherent gain normalization for periodic Hann: a 0 dBFS peak sine produces amplitude 0.5 * sum(w[n])
        const float* win = fft.getWindow();
        double winSum = 0.0;
        for (int n = 0; n < fftSize; ++n)
            winSum += static_cast<double> (win[n]);
        fftMagOffsetDb = -20.0f * std::log10 (static_cast<float> (std::max (1.0, 0.5 * winSum)));

        // Exact complementary Hann^2 COLA tail weights for seamless un-bypass overlap seeding
        constexpr float kColaScale = 1.0f / 3.0f;
        for (int n = 0; n < fftSize; ++n)
        {
            float futureW = 0.0f;
            for (int k = n; k >= 0; k -= hopSize)
                futureW += win[k] * win[k] * kColaScale;
            preColaWeight[static_cast<size_t> (n)] = std::clamp (1.0f - futureW, 0.0f, 1.0f);
        }

        // Exact broadband-to-bin calibration for Pink Noise (20 Hz..20 kHz, ln(1000) = 6.907755)
        // with periodic Hann window (ENBW = 1.5 bins):
        // Ensures a -16 dBFS RMS broadband mix reads ~ -16 dBFS across all FFT sizes (1K / 2K / 4K).
        const float bandNormDb = 10.0f * std::log10 (6.907755f * 1000.0f / (1.5f * binHz));

        for (int k = 0; k < numBins; ++k)
        {
            const auto ki = static_cast<size_t> (k);
            const float f = std::max (1.0f, static_cast<float> (k) * binHz);
            binFreqHz[ki] = f;

            // Pink-noise perceptual density offset + FFT-size-invariant broadband calibration
            pinkOffsetDb[ki] = 10.0f * std::log10 (std::max (20.0f, f) * 0.001f) + bandNormDb;

            // Precompute log-frequency smoothing window indices (half-octave around bin k)
            const float loF = f * 0.68f;
            const float hiF = f * 1.47f;
            localWinLo[ki]  = std::clamp (static_cast<int> (std::floor (loF / binHz)), 1, std::max (1, numBins - 1));
            localWinHi[ki]  = std::clamp (static_cast<int> (std::ceil  (hiF / binHz)), localWinLo[ki], numBins - 1);

            // Precompute per-bin spectral smoothing weight (used in forward-backward smoother)
            const float freqFactor = std::min (1.0f, static_cast<float> (k) * (1.0f / 36.0f));
            binSmoothScale[ki]     = 0.65f + 0.35f * freqFactor;
        }
        localWinLo[0]     = 0;
        localWinHi[0]     = 1;
        binSmoothScale[0] = 0.65f;

        // Precompute mapping from FFT-adaptive display points (128 / 256 / 512) -> FFT bins
        for (int i = 0; i < numDisplayPoints; ++i)
        {
            const auto ii = static_cast<size_t> (i);
            const float fCenter = spectrumIndexToFreqHz (i, numDisplayPoints);
            const float fLo     = (i > 0) ? std::sqrt (spectrumIndexToFreqHz (i - 1, numDisplayPoints) * fCenter) : fCenter * 0.9f;
            const float fHi     = (i < numDisplayPoints - 1) ? std::sqrt (fCenter * spectrumIndexToFreqHz (i + 1, numDisplayPoints)) : fCenter * 1.1f;

            const int bLo = std::clamp (static_cast<int> (std::floor (fLo / binHz)), 1, numBins - 1);
            const int bHi = std::clamp (static_cast<int> (std::ceil  (fHi / binHz)), bLo, numBins - 1);

            dispBinLo[ii]     = bLo;
            dispBinHi[ii]     = bHi;
            dispPinkVisDb[ii] = 10.0f * std::log10 (std::max (20.0f, fCenter) * 0.001f) + bandNormDb;

            const float exactBin = std::clamp (fCenter / binHz, 1.0f, static_cast<float> (numBins - 1));
            const int   idx0     = std::clamp (static_cast<int> (std::floor (exactBin)), 1, std::max (1, numBins - 2));
            dispInterpIdx[ii]    = idx0;
            dispInterpFrac[ii]   = std::clamp (exactBin - static_cast<float> (idx0), 0.0f, 1.0f);
            dispUseInterp[ii]    = ((fHi - fLo) < binHz) ? 1 : 0;
        }
    }

    void updateBinWeights (const SpectralParameters& params) noexcept
    {
        if (weightsValid
         && std::abs (params.tiltDbOct   - cachedTiltDbOct)   < 1.0e-4f
         && std::abs (params.lowFocusHz  - cachedLowFocusHz)  < 1.0e-2f
         && std::abs (params.highFocusHz - cachedHighFocusHz) < 1.0e-1f)
        {
            bool nodesSame = true;
            for (size_t n = 0; n < static_cast<size_t> (kNumNodes); ++n)
            {
                if (std::abs (params.nodes[n].freqHz - cachedNodes[n].freqHz) > 1.0e-2f
                 || std::abs (params.nodes[n].gainDb - cachedNodes[n].gainDb) > 1.0e-4f
                 || std::abs (params.nodes[n].q      - cachedNodes[n].q)      > 1.0e-4f)
                {
                    nodesSame = false;
                    break;
                }
            }
            if (nodesSame)
                return;
        }

        cachedTiltDbOct   = params.tiltDbOct;
        cachedLowFocusHz  = params.lowFocusHz;
        cachedHighFocusHz = params.highFocusHz;
        cachedNodes       = params.nodes;
        weightsValid      = true;

        for (int k = 0; k < numBins; ++k)
        {
            const auto ki = static_cast<size_t> (k);
            const float f = binFreqHz[ki];
            binWeightDb[ki]  = evaluateWeightDb  (f, params.tiltDbOct, params.nodes);
            binFocusMask[ki] = evaluateFocusMask (f, params.lowFocusHz, params.highFocusHz);
        }
    }

    void processSpectralFrame (bool isStereo,
                               bool hasExtSc,
                               float wetMix,
                               const SpectralParameters& params,
                               SpectralMeterData& meterData) noexcept
    {
        const float* win      = fft.getWindow();
        const int    ringMask = fftSize - 1;
        const bool   isMS     = isStereo && (params.stereoMode == SpectralStereoMode::MidSide);
        const bool   isLinked = (! isStereo) || (params.stereoMode == SpectralStereoMode::Linked);
        const bool   useExtSc = hasExtSc && (params.extSidechain || params.mode == SpectralModeId::Sidechain_Carve);
        const bool   isBalanceMatch = (params.mode == SpectralModeId::Spectral_Balance) && useExtSc;

        // 1. Extract windowed time-domain frames for main (and optional external sidechain)
        for (int n = 0; n < fftSize; ++n)
        {
            const int   rIdx = (inWritePos + n) & ringMask;
            const float w    = win[n];
            const float aL   = inRing[0][static_cast<size_t> (rIdx)] * w;
            const float aR   = inRing[1][static_cast<size_t> (rIdx)] * w;

            if (isMS)
            {
                constexpr float kInvSqrt2 = 0.70710678f;
                timeBuf[0][static_cast<size_t> (n)] = (aL + aR) * kInvSqrt2; // Mid
                timeBuf[1][static_cast<size_t> (n)] = (aL - aR) * kInvSqrt2; // Side
            }
            else
            {
                timeBuf[0][static_cast<size_t> (n)] = aL;
                timeBuf[1][static_cast<size_t> (n)] = aR;
            }

            if (useExtSc)
            {
                const float sL = scRing[0][static_cast<size_t> (rIdx)] * w;
                const float sR = scRing[1][static_cast<size_t> (rIdx)] * w;
                if (isMS)
                {
                    constexpr float kInvSqrt2 = 0.70710678f;
                    scTimeBuf[0][static_cast<size_t> (n)] = (sL + sR) * kInvSqrt2;
                    scTimeBuf[1][static_cast<size_t> (n)] = (sL - sR) * kInvSqrt2;
                }
                else
                {
                    scTimeBuf[0][static_cast<size_t> (n)] = sL;
                    scTimeBuf[1][static_cast<size_t> (n)] = sR;
                }
            }
        }

        // 2. Forward FFT (dual-real packing computes stereo L/R in ONE complex FFT)
        if (isStereo)
            fft.forwardStereo (timeBuf[0].data(), timeBuf[1].data(),
                               specRe[0].data(), specIm[0].data(),
                               specRe[1].data(), specIm[1].data());
        else
            fft.forward (timeBuf[0].data(), specRe[0].data(), specIm[0].data());

        if (useExtSc)
        {
            if (isStereo)
                fft.forwardStereo (scTimeBuf[0].data(), scTimeBuf[1].data(),
                                   scSpecRe[0].data(), scSpecIm[0].data(),
                                   scSpecRe[1].data(), scSpecIm[1].data());
            else
                fft.forward (scTimeBuf[0].data(), scSpecRe[0].data(), scSpecIm[0].data());
        }

        // 3. Compute detector magnitude spectra (dB) with Peak-Linked stereo (preserves full GR on unilateral bursts)
        const int numProcCh = (isStereo && ! isLinked) ? 2 : 1;

        for (int ch = 0; ch < numProcCh; ++ch)
        {
            for (int k = 0; k < numBins; ++k)
            {
                const auto ki = static_cast<size_t> (k);

                // Main bus spectrum power (needed in all modes except pure Sidechain Carve)
                float mainPwr = 0.0f;
                {
                    const float p0 = specRe[0][ki] * specRe[0][ki] + specIm[0][ki] * specIm[0][ki];
                    if (isLinked && isStereo)
                    {
                        const float p1 = specRe[1][ki] * specRe[1][ki] + specIm[1][ki] * specIm[1][ki];
                        mainPwr = std::max (p0, p1);
                    }
                    else
                    {
                        mainPwr = specRe[ch][ki] * specRe[ch][ki] + specIm[ch][ki] * specIm[ch][ki];
                    }
                }

                float scPwr = 0.0f;
                if (useExtSc)
                {
                    const float s0 = scSpecRe[0][ki] * scSpecRe[0][ki] + scSpecIm[0][ki] * scSpecIm[0][ki];
                    if (isLinked && isStereo)
                    {
                        const float s1 = scSpecRe[1][ki] * scSpecRe[1][ki] + scSpecIm[1][ki] * scSpecIm[1][ki];
                        scPwr = std::max (s0, s1);
                    }
                    else
                    {
                        scPwr = scSpecRe[ch][ki] * scSpecRe[ch][ki] + scSpecIm[ch][ki] * scSpecIm[ch][ki];
                    }
                }

                // In Spectral Balance with EXT sidechain: detBinDb holds Main, scTargetBinDb holds Sidechain reference
                if (isBalanceMatch)
                {
                    detBinDb[ch][ki]      = complab::fastPowerToDb (mainPwr) + fftMagOffsetDb;
                    scTargetBinDb[ch][ki] = complab::fastPowerToDb (scPwr)   + fftMagOffsetDb;
                }
                else
                {
                    const float pwr  = useExtSc ? scPwr : mainPwr;
                    detBinDb[ch][ki] = complab::fastPowerToDb (pwr) + fftMagOffsetDb;
                }
            }
        }

        // 4. Compute target per-bin gain change (negative = cut, positive = upward boost)
        const float depthNorm      = std::clamp (params.depthPct * 0.01f, 0.0f, 1.0f);
        const float maxReductionDb = depthNorm * 24.0f; // 0..24 dB max cut
        const float maxBoostDb     = depthNorm * 12.0f; // 0..12 dB max upward boost in Spectral Balance
        const float sharpNorm      = std::clamp (params.sharpness * 0.01f, 0.0f, 1.0f);
        const bool  isActive       = (! params.bypass) && (maxReductionDb > 0.01f);

        for (int ch = 0; ch < numProcCh; ++ch)
        {
            const auto& dDb = detBinDb[ch];
            bool hasPositiveTarget = false;

            if (! isActive || (params.mode == SpectralModeId::Sidechain_Carve && ! hasExtSc))
            {
                rawTargetGrDb[ch].fill (0.0f);
            }
            else if (params.mode == SpectralModeId::Resonance_Smooth)
            {
                // Prefix sum for O(N) local spectral average in log-frequency windows
                prefixSum[0] = dDb[0];
                for (int k = 1; k < numBins; ++k)
                    prefixSum[static_cast<size_t> (k)] = prefixSum[static_cast<size_t> (k - 1)] + dDb[static_cast<size_t> (k)];

                // Selectivity: thresholdDb in [-48..0..+18] maps to prominence threshold [-2..+15..+24 dB]
                const float clampedThr      = std::clamp (params.thresholdDb, -48.0f, 0.0f);
                const float promThresholdDb = 15.0f + (clampedThr / 48.0f) * 17.0f
                                            + std::max (0.0f, params.thresholdDb) * 0.5f;
                const float kneeDb          = 6.0f - 3.5f * sharpNorm;
                const float slope           = 0.55f + 0.40f * sharpNorm;

                rawTargetGrDb[ch][0] = 0.0f; // Never compress DC
                for (int k = 1; k < numBins; ++k)
                {
                    const auto ki = static_cast<size_t> (k);
                    const int lo  = localWinLo[ki];
                    const int hi  = localWinHi[ki];
                    const int cnt = std::max (1, hi - lo + 1);
                    const float sum = prefixSum[static_cast<size_t> (hi)]
                                    - (lo > 0 ? prefixSum[static_cast<size_t> (lo - 1)] : 0.0f);
                    const float localMeanDb = sum / static_cast<float> (cnt);

                    // Ignore pure noise floor below -85 dBFS
                    if (dDb[ki] < -85.0f)
                    {
                        rawTargetGrDb[ch][ki] = 0.0f;
                        continue;
                    }

                    const float prominenceDb = (dDb[ki] - localMeanDb) + binWeightDb[ki];
                    const float grMag        = computeSoftClampedGr (prominenceDb, promThresholdDb, kneeDb, slope, maxReductionDb);
                    rawTargetGrDb[ch][ki]    = -grMag * binFocusMask[ki];
                }
            }
            else if (params.mode == SpectralModeId::Spectral_Comp)
            {
                // Multi-bin absolute downward compression against perceptual pink-balanced target
                const float kneeDb = 8.0f - 4.0f * sharpNorm;
                const float slope  = 0.50f + 0.38f * sharpNorm;

                rawTargetGrDb[ch][0] = 0.0f;
                for (int k = 1; k < numBins; ++k)
                {
                    const auto ki = static_cast<size_t> (k);
                    const float perceptualDb = dDb[ki] + pinkOffsetDb[ki] + binWeightDb[ki];
                    const float grMag        = computeSoftClampedGr (perceptualDb, params.thresholdDb, kneeDb, slope, maxReductionDb);
                    rawTargetGrDb[ch][ki]    = -grMag * binFocusMask[ki];
                }
            }
            else if (params.mode == SpectralModeId::Sidechain_Carve)
            {
                // External sidechain spectral imprint carves dynamically out of main bus
                const float kneeDb = 6.0f - 3.0f * sharpNorm;
                const float slope  = 0.65f + 0.30f * sharpNorm;

                rawTargetGrDb[ch][0] = 0.0f;
                for (int k = 1; k < numBins; ++k)
                {
                    const auto ki = static_cast<size_t> (k);
                    const float scPerceptualDb = dDb[ki] + pinkOffsetDb[ki] + binWeightDb[ki];
                    const float grMag          = computeSoftClampedGr (scPerceptualDb, params.thresholdDb, kneeDb, slope, maxReductionDb);
                    rawTargetGrDb[ch][ki]      = -grMag * binFocusMask[ki];
                }
            }
            else // SpectralModeId::Spectral_Balance (Upward + Downward OTT / optional Sidechain Match)
            {
                const float kneeDb    = 8.0f - 4.0f * sharpNorm;
                const float downSlope = 0.48f + 0.38f * sharpNorm; // 1.9:1 .. 7.1:1
                const float upSlope   = 0.35f + 0.33f * sharpNorm; // 1.5:1 .. 3.1:1 (musical upward density)
                hasPositiveTarget     = true;

                // Optional gentle smoothing of external sidechain target spectrum for Spectral Matching
                if (isBalanceMatch)
                {
                    float s = scTargetBinDb[ch][0];
                    scSmoothDb[0] = s;
                    for (int k = 1; k < numBins; ++k)
                    {
                        const auto ki = static_cast<size_t> (k);
                        s = 0.75f * s + 0.25f * scTargetBinDb[ch][ki];
                        scSmoothDb[ki] = s;
                    }
                    s = scSmoothDb[static_cast<size_t> (numBins - 1)];
                    for (int k = numBins - 2; k >= 0; --k)
                    {
                        const auto ki = static_cast<size_t> (k);
                        s = 0.75f * s + 0.25f * scSmoothDb[ki];
                        scSmoothDb[ki] = s;
                    }
                }

                rawTargetGrDb[ch][0] = 0.0f;
                for (int k = 1; k < numBins; ++k)
                {
                    const auto ki = static_cast<size_t> (k);
                    const float percMainDb = dDb[ki] + pinkOffsetDb[ki];

                    // Target curve: Tilt & 4 Nodes directly shape the desired target contour (+dB = brighter/higher target)
                    float targetDb = params.thresholdDb + binWeightDb[ki];
                    if (isBalanceMatch)
                    {
                        // Sidechain spectral match: thresholdDb acts as +/- target offset around -18 dB reference
                        const float scRef = scSmoothDb[ki] + pinkOffsetDb[ki];
                        if (scRef < -68.0f)
                        {
                            rawTargetGrDb[ch][ki] = 0.0f;
                            continue;
                        }
                        targetDb = scRef + (params.thresholdDb + 18.0f) + binWeightDb[ki];
                    }

                    // Downward compression above target
                    const float downMag = computeSoftClampedGr (percMainDb, targetDb, kneeDb, downSlope, maxReductionDb);

                    // Upward compression below target with smooth noise-floor gate (-68 .. -54 dBFS broadband)
                    float upMag = 0.0f;
                    if (percMainDb > -68.0f && maxBoostDb > 0.01f)
                    {
                        const float floorTaper = std::clamp ((percMainDb + 68.0f) * (1.0f / 14.0f), 0.0f, 1.0f);
                        const float rawUp      = computeSoftClampedGr (-percMainDb, -targetDb, kneeDb, upSlope, maxBoostDb);
                        upMag = rawUp * floorTaper;
                    }

                    rawTargetGrDb[ch][ki] = (upMag - downMag) * binFocusMask[ki];
                }
            }

            // 5. Peak-preserving main-lobe spectral smoother (preserves full depth & suppresses hop sidebands)
            smoothGainCurveAcrossBins (rawTargetGrDb[ch], smoothTargetGrDb[ch], sharpNorm, hasPositiveTarget);

            // 6. Bipolar temporal Attack / Release ballistics per bin in dB domain
            for (int k = 0; k < numBins; ++k)
            {
                const auto ki  = static_cast<size_t> (k);
                const float tg = smoothTargetGrDb[ch][ki];
                const float ev = envGrDb[ch][ki];

                const bool isEngaging = (std::abs (tg) > std::abs (ev))
                                     && ((tg * ev >= 0.0f) || std::abs (ev) < 0.05f);
                const float coeff = isEngaging ? frameAtkCoeff : frameRelCoeff;

                float next = ev + coeff * (tg - ev);
                if (std::abs (next) < 1.0e-4f)
                    next = 0.0f;
                envGrDb[ch][ki] = next;
            }
        }

        // 7. Apply zero-phase gains in frequency domain (exact phase-matched Mix & Delta)
        const bool isDelta = params.deltaListen && (! params.bypass);
        const bool publishDisplay = (++displayHopCounter >= displayHopStride);
        if (publishDisplay)
            displayHopCounter = 0;

        float frameMaxAbsGrDb = 0.0f;

        if (publishDisplay)
        {
            for (int k = 0; k < numBins; ++k)
            {
                const auto ki   = static_cast<size_t> (k);
                const float gr0 = envGrDb[0][ki];
                const float gr1 = (numProcCh > 1) ? envGrDb[1][ki] : gr0;

                const float gLin0 = (std::abs (gr0) > 1.0e-4f) ? complab::fastDbToGain (gr0) : 1.0f;
                const float gLin1 = (std::abs (gr1) > 1.0e-4f) ? complab::fastDbToGain (gr1) : 1.0f;

                const float preP0 = specRe[0][ki] * specRe[0][ki] + specIm[0][ki] * specIm[0][ki];
                const float preP1 = isStereo ? (specRe[1][ki] * specRe[1][ki] + specIm[1][ki] * specIm[1][ki]) : preP0;
                preMagSq[ki] = 0.5f * (preP0 + preP1);

                if (useExtSc)
                {
                    const float scP0 = scSpecRe[0][ki] * scSpecRe[0][ki] + scSpecIm[0][ki] * scSpecIm[0][ki];
                    const float scP1 = isStereo ? (scSpecRe[1][ki] * scSpecRe[1][ki] + scSpecIm[1][ki] * scSpecIm[1][ki]) : scP0;
                    scMagSq[ki] = 0.5f * (scP0 + scP1);
                }
                else
                {
                    scMagSq[ki] = 0.0f;
                }

                const float eff0 = isDelta ? (1.0f - gLin0) : ((1.0f - wetMix) + wetMix * gLin0);
                const float eff1 = isDelta ? (1.0f - gLin1) : ((1.0f - wetMix) + wetMix * gLin1);

                specRe[0][ki] *= eff0;
                specIm[0][ki] *= eff0;
                if (isStereo)
                {
                    specRe[1][ki] *= eff1;
                    specIm[1][ki] *= eff1;
                }

                const float postP0 = specRe[0][ki] * specRe[0][ki] + specIm[0][ki] * specIm[0][ki];
                const float postP1 = isStereo ? (specRe[1][ki] * specRe[1][ki] + specIm[1][ki] * specIm[1][ki]) : postP0;
                postMagSq[ki] = 0.5f * (postP0 + postP1);

                const float visGr = (std::abs (gr0) >= std::abs (gr1)) ? gr0 : gr1;
                visGrBinDb[ki]    = visGr;
                frameMaxAbsGrDb   = std::max (frameMaxAbsGrDb, std::abs (visGr));
            }

            // Bin-map into FFT-adaptive log-spaced display points (128 / 256 / 512)
            const float grVisScale = isDelta ? 1.0f : wetMix;
            for (int i = 0; i < numDisplayPoints; ++i)
            {
                const auto ii = static_cast<size_t> (i);
                float preP  = 0.0f;
                float postP = 0.0f;
                float scP   = 0.0f;
                float grVal = 0.0f;

                if (dispUseInterp[ii] != 0)
                {
                    const auto k0 = static_cast<size_t> (dispInterpIdx[ii]);
                    const auto k1 = k0 + 1;
                    const float f = dispInterpFrac[ii];
                    preP  = preMagSq[k0]   + f * (preMagSq[k1]   - preMagSq[k0]);
                    postP = postMagSq[k0]  + f * (postMagSq[k1]  - postMagSq[k0]);
                    scP   = scMagSq[k0]    + f * (scMagSq[k1]    - scMagSq[k0]);
                    grVal = visGrBinDb[k0] + f * (visGrBinDb[k1] - visGrBinDb[k0]);
                }
                else
                {
                    const int bLo = dispBinLo[ii];
                    const int bHi = dispBinHi[ii];

                    for (int k = bLo; k <= bHi; ++k)
                    {
                        const auto ki = static_cast<size_t> (k);
                        preP  = std::max (preP,  preMagSq[ki]);
                        postP = std::max (postP, postMagSq[ki]);
                        scP   = std::max (scP,   scMagSq[ki]);
                        const float g = visGrBinDb[ki];
                        if (std::abs (g) > std::abs (grVal))
                            grVal = g;
                    }
                }

                const float visOff = fftMagOffsetDb + dispPinkVisDb[ii];
                preDispDb[ii]  = complab::fastPowerToDb (preP)  + visOff;
                postDispDb[ii] = complab::fastPowerToDb (postP) + visOff;
                scDispDb[ii]   = useExtSc ? (complab::fastPowerToDb (scP) + visOff) : -120.0f;
                grDispDb[ii]   = grVal * grVisScale;
            }

            meterData.publishFrame (preDispDb, postDispDb, scDispDb, grDispDb,
                                    numDisplayPoints, frameMaxAbsGrDb, hasExtSc);
        }
        else
        {
            const float dryMix = 1.0f - wetMix;
            for (int k = 0; k < numBins; ++k)
            {
                const auto ki   = static_cast<size_t> (k);
                const float gr0 = envGrDb[0][ki];
                const float gr1 = (numProcCh > 1) ? envGrDb[1][ki] : gr0;

                const float gLin0 = (std::abs (gr0) > 1.0e-4f) ? complab::fastDbToGain (gr0) : 1.0f;
                const float gLin1 = (std::abs (gr1) > 1.0e-4f) ? complab::fastDbToGain (gr1) : 1.0f;

                const float eff0 = isDelta ? (1.0f - gLin0) : (dryMix + wetMix * gLin0);
                const float eff1 = isDelta ? (1.0f - gLin1) : (dryMix + wetMix * gLin1);

                specRe[0][ki] *= eff0;
                specIm[0][ki] *= eff0;
                if (isStereo)
                {
                    specRe[1][ki] *= eff1;
                    specIm[1][ki] *= eff1;
                }
            }
        }

        // 8. Inverse FFT & matched Hann^2 8x COLA Overlap-Add (sum = 3.0 -> scale = 1/3)
        if (isStereo)
            fft.inverseStereo (specRe[0].data(), specIm[0].data(),
                               specRe[1].data(), specIm[1].data(),
                               timeBuf[0].data(), timeBuf[1].data());
        else
            fft.inverse (specRe[0].data(), specIm[0].data(), timeBuf[0].data());

        constexpr float kColaScale = 1.0f / 3.0f;
        for (int n = 0; n < fftSize; ++n)
        {
            const float w = win[n] * kColaScale;
            float s0 = timeBuf[0][static_cast<size_t> (n)] * w;
            float s1 = isStereo ? (timeBuf[1][static_cast<size_t> (n)] * w) : s0;

            if (isMS)
            {
                constexpr float kInvSqrt2 = 0.70710678f;
                const float oL = (s0 + s1) * kInvSqrt2;
                const float oR = (s0 - s1) * kInvSqrt2;
                s0 = oL;
                s1 = oR;
            }

            outOverlap[0][static_cast<size_t> (n)] += s0;
            outOverlap[1][static_cast<size_t> (n)] += s1;
        }

        // 9. Emit ready `hopSize` samples into output FIFO and shift overlap accumulator
        const int fifoMask = kOutFifoSize - 1;
        for (int n = 0; n < hopSize; ++n)
        {
            outFifo[0][static_cast<size_t> (outWritePos)] = outOverlap[0][static_cast<size_t> (n)];
            outFifo[1][static_cast<size_t> (outWritePos)] = outOverlap[1][static_cast<size_t> (n)];
            outWritePos = (outWritePos + 1) & fifoMask;
        }

        const int remain = fftSize - hopSize;
        for (int n = 0; n < remain; ++n)
        {
            outOverlap[0][static_cast<size_t> (n)] = outOverlap[0][static_cast<size_t> (n + hopSize)];
            outOverlap[1][static_cast<size_t> (n)] = outOverlap[1][static_cast<size_t> (n + hopSize)];
        }
        for (int n = remain; n < fftSize; ++n)
        {
            outOverlap[0][static_cast<size_t> (n)] = 0.0f;
            outOverlap[1][static_cast<size_t> (n)] = 0.0f;
        }
    }

    static float computeSoftClampedGr (float levelDb,
                                       float threshDb,
                                       float kneeDb,
                                       float slope,
                                       float maxGrDb) noexcept
    {
        if (maxGrDb <= 0.001f)
            return 0.0f;

        const float halfK = 0.5f * std::max (0.1f, kneeDb);
        const float diff  = levelDb - threshDb;

        float excess = 0.0f;
        if (diff <= -halfK)
            return 0.0f;
        if (diff >= halfK)
            excess = diff;
        else
        {
            const float t = diff + halfK;
            excess = (t * t) / (2.0f * std::max (0.1f, kneeDb));
        }

        const float rawMag = excess * slope;
        const float clampW = std::min (2.5f, 0.5f * maxGrDb);

        if (rawMag <= maxGrDb - clampW)
            return rawMag;
        if (rawMag >= maxGrDb + clampW)
            return maxGrDb;

        const float d = rawMag - (maxGrDb - clampW);
        return rawMag - (d * d) / (4.0f * clampW);
    }

    void smoothZeroPhaseIir (const std::array<float, kMaxNumBins>& src,
                             std::array<float, kMaxNumBins>& dst,
                             float baseSmooth) const noexcept
    {
        float s = src[0];
        dst[0] = s;
        for (int k = 1; k < numBins; ++k)
        {
            const auto ki = static_cast<size_t> (k);
            const float a = std::clamp (baseSmooth * binSmoothScale[ki], 0.10f, 0.92f);
            s = a * s + (1.0f - a) * src[ki];
            dst[ki] = s;
        }

        s = dst[static_cast<size_t> (numBins - 1)];
        for (int k = numBins - 2; k >= 0; --k)
        {
            const auto ki = static_cast<size_t> (k);
            const float a = std::clamp (baseSmooth * binSmoothScale[ki], 0.10f, 0.92f);
            s = a * s + (1.0f - a) * dst[ki];
            dst[ki] = s;
        }
    }

    /** O(N) Van Herk / Gil-Werman sliding-window min (IsMin=true) or max (IsMin=false) filter.
        Bit-identical to naive [k-r .. k+r] scan with only 3 comparisons per bin regardless of radius.
    */
    template <bool IsMin>
    void slidingWindowExtremum (const std::array<float, kMaxNumBins>& src,
                                std::array<float, kMaxNumBins>& dst,
                                int radius) noexcept
    {
        const int n = numBins;
        const int w = 2 * radius + 1;

        for (int blk = 0; blk < n; blk += w)
        {
            const int blkEnd = std::min (n, blk + w);
            float acc = IsMin ? std::min (0.0f, src[static_cast<size_t> (blk)])
                              : std::max (0.0f, src[static_cast<size_t> (blk)]);
            vhPref[static_cast<size_t> (blk)] = acc;
            for (int k = blk + 1; k < blkEnd; ++k)
            {
                const float v = IsMin ? std::min (0.0f, src[static_cast<size_t> (k)])
                                      : std::max (0.0f, src[static_cast<size_t> (k)]);
                acc = IsMin ? std::min (acc, v) : std::max (acc, v);
                vhPref[static_cast<size_t> (k)] = acc;
            }

            acc = IsMin ? std::min (0.0f, src[static_cast<size_t> (blkEnd - 1)])
                        : std::max (0.0f, src[static_cast<size_t> (blkEnd - 1)]);
            vhSuff[static_cast<size_t> (blkEnd - 1)] = acc;
            for (int k = blkEnd - 2; k >= blk; --k)
            {
                const float v = IsMin ? std::min (0.0f, src[static_cast<size_t> (k)])
                                      : std::max (0.0f, src[static_cast<size_t> (k)]);
                acc = IsMin ? std::min (acc, v) : std::max (acc, v);
                vhSuff[static_cast<size_t> (k)] = acc;
            }
        }

        for (int k = 0; k < n; ++k)
        {
            const int lo = std::max (0, k - radius);
            const int hi = std::min (n - 1, k + radius);
            const float a = vhSuff[static_cast<size_t> (lo)];
            const float b = vhPref[static_cast<size_t> (hi)];
            dst[static_cast<size_t> (k)] = IsMin ? std::min (a, b) : std::max (a, b);
        }
    }

    /**
     * Peak-preserving main-lobe spectral smoother (works cleanly for cuts and bipolar boosts).
     * 1. O(N) main-lobe dilation spreads narrow tonal targets across the Hann main lobe so
     *    pure tones retain full configured depth AND see a flat gain plateau (killing hop sidebands).
     * 2. Smooth zero-phase forward-backward IIR tapers transition skirts without pre-ringing.
     */
    void smoothGainCurveAcrossBins (const std::array<float, kMaxNumBins>& inDb,
                                    std::array<float, kMaxNumBins>& outDb,
                                    float sharpNorm,
                                    bool includePositive) noexcept
    {
        // Main-lobe radius: widens slightly for broader sharpness so gain slopes stay ultra-clean
        const int baseR = (fftSize >= 4096) ? 4 : ((fftSize >= 2048) ? 3 : 2);
        const int dilR  = std::max (2, baseR + static_cast<int> (std::lround ((1.0f - sharpNorm) * 2.0f)));
        const float baseSmooth = 0.78f - 0.36f * sharpNorm; // 0.78 (broad) .. 0.42 (surgical)

        // 1. Negative (cut) branch: O(N) local min dilation across main lobe + smooth zero-phase taper
        slidingWindowExtremum<true> (inDb, dilatedNeg, dilR);
        smoothZeroPhaseIir (dilatedNeg, smoothNeg, baseSmooth);

        if (! includePositive)
        {
            for (int k = 0; k < numBins; ++k)
                outDb[static_cast<size_t> (k)] = smoothNeg[static_cast<size_t> (k)];
            return;
        }

        // 2. Positive (upward boost) branch for Spectral Balance mode
        slidingWindowExtremum<false> (inDb, dilatedPos, dilR);
        smoothZeroPhaseIir (dilatedPos, smoothPos, baseSmooth);

        for (int k = 0; k < numBins; ++k)
        {
            const auto ki = static_cast<size_t> (k);
            // Cut wins cleanly on hot tonal peaks; boost fills quiet spectral valleys
            const float neg = smoothNeg[ki];
            const float pos = smoothPos[ki];
            outDb[ki] = (neg < -0.05f) ? neg : (neg + pos);
        }
    }

    double        sampleRate       = 44100.0;
    FftResolution currentRes       = FftResolution::Fft_2048;
    int           fftSize          = 2048;
    int           hopSize          = 256;
    int           numBins          = 1025;
    int           numDisplayPoints = 256;
    float         fftMagOffsetDb   = -56.28f;

    float         frameAtkCoeff  = 0.3f;
    float         frameRelCoeff  = 0.08f;

    RealFft       fft;

    std::array<std::array<float, kMaxFftSize>,  2> inRing {};
    std::array<std::array<float, kMaxFftSize>,  2> scRing {};
    std::array<std::array<float, kMaxFftSize>,  2> outOverlap {};
    std::array<std::array<float, kOutFifoSize>, 2> outFifo {};

    int   inWritePos        = 0;
    int   hopCounter        = 0;
    int   displayHopStride  = 1;
    int   displayHopCounter = 0;
    bool  wasBypassed       = false;
    int   outReadPos        = 0;
    int   outWritePos       = 256;
    float lastOutL          = 0.0f;
    float lastOutR          = 0.0f;
    float declickL          = 0.0f;
    float declickR          = 0.0f;
    float declickDecay      = 0.965f;

    std::array<float, kMaxFftSize> preColaWeight {};

    std::array<std::array<float, kMaxFftSize>, 2> timeBuf {};
    std::array<std::array<float, kMaxFftSize>, 2> scTimeBuf {};
    std::array<std::array<float, kMaxFftSize>, 2> specRe {};
    std::array<std::array<float, kMaxFftSize>, 2> specIm {};
    std::array<std::array<float, kMaxFftSize>, 2> scSpecRe {};
    std::array<std::array<float, kMaxFftSize>, 2> scSpecIm {};

    std::array<std::array<float, kMaxNumBins>, 2> detBinDb {};
    std::array<std::array<float, kMaxNumBins>, 2> scTargetBinDb {};
    std::array<std::array<float, kMaxNumBins>, 2> rawTargetGrDb {};
    std::array<std::array<float, kMaxNumBins>, 2> smoothTargetGrDb {};
    std::array<std::array<float, kMaxNumBins>, 2> envGrDb {};

    std::array<float, kMaxNumBins> dilatedNeg {};
    std::array<float, kMaxNumBins> smoothNeg {};
    std::array<float, kMaxNumBins> dilatedPos {};
    std::array<float, kMaxNumBins> smoothPos {};
    std::array<float, kMaxNumBins> vhPref {};
    std::array<float, kMaxNumBins> vhSuff {};
    std::array<float, kMaxNumBins> scSmoothDb {};

    std::array<float, kMaxNumBins> binFreqHz {};
    std::array<float, kMaxNumBins> pinkOffsetDb {};
    std::array<float, kMaxNumBins> binWeightDb {};
    std::array<float, kMaxNumBins> binFocusMask {};
    std::array<float, kMaxNumBins> binSmoothScale {};
    std::array<float, kMaxNumBins> prefixSum {};
    std::array<int,   kMaxNumBins> localWinLo {};
    std::array<int,   kMaxNumBins> localWinHi {};

    bool                                   weightsValid      = false;
    float                                  cachedTiltDbOct   = 0.0f;
    float                                  cachedLowFocusHz  = 20.0f;
    float                                  cachedHighFocusHz = 20000.0f;
    std::array<SensitivityNode, kNumNodes> cachedNodes {};

    std::array<float, kMaxNumBins> preMagSq {};
    std::array<float, kMaxNumBins> postMagSq {};
    std::array<float, kMaxNumBins> scMagSq {};
    std::array<float, kMaxNumBins> visGrBinDb {};

    std::array<int,     kMaxSpectrumPoints> dispBinLo {};
    std::array<int,     kMaxSpectrumPoints> dispBinHi {};
    std::array<int,     kMaxSpectrumPoints> dispInterpIdx {};
    std::array<float,   kMaxSpectrumPoints> dispInterpFrac {};
    std::array<float,   kMaxSpectrumPoints> dispPinkVisDb {};
    std::array<uint8_t, kMaxSpectrumPoints> dispUseInterp {};

    std::array<float,   kMaxSpectrumPoints> preDispDb {};
    std::array<float,   kMaxSpectrumPoints> postDispDb {};
    std::array<float,   kMaxSpectrumPoints> scDispDb {};
    std::array<float,   kMaxSpectrumPoints> grDispDb {};

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGainSmoothed { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         mixSmoothed        { 1.0f };
};

} // namespace complab::spectral
