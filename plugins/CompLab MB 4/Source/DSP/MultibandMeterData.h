/*
  ==============================================================================

    CompLab MB 4
    Source/DSP/MultibandMeterData.h

    Lock-free audio-to-UI metering & spectrum ringbuffer for CompLab MB 4:
    - Per-band signed gain change (dB: negative = GR, positive = expansion)
    - Per-band RMS level (dBFS)
    - Global stereo IN/OUT RMS (dBFS) + peak clip detection
    - Lock-free 2048-sample mono ringbuffer for real-time background FFT spectrum
    - Stale-counter detection so meters smoothly return to idle when DAW stops

  ==============================================================================
*/

#pragma once

#include "MultibandModel.h"
#include <array>
#include <atomic>
#include <cstdint>

namespace complab::mb4
{

struct MultibandMeterData
{
    static constexpr int kFftSize = 2048;
    static constexpr int kFftMask = kFftSize - 1;

    std::array<std::atomic<float>, kNumBands> bandGainChangeDb;
    std::array<std::atomic<float>, kNumBands> bandLevelDb;

    std::atomic<float>    inputDbL     { -100.0f };
    std::atomic<float>    inputDbR     { -100.0f };
    std::atomic<float>    outputDbL    { -100.0f };
    std::atomic<float>    outputDbR    { -100.0f };
    std::atomic<float>    outputPeak   { 0.0f };
    std::atomic<uint32_t> updateCounter { 0 };
    std::atomic<double>   sampleRate   { 48000.0 };

    // Lock-free SPSC ringbuffer for subtle UI background spectrum (downsampled to base rate)
    std::array<float, kFftSize> spectrumRing {};
    std::atomic<uint32_t>       spectrumWritePos { 0 };

    MultibandMeterData() noexcept
    {
        reset();
    }

    void reset() noexcept
    {
        for (int b = 0; b < kNumBands; ++b)
        {
            bandGainChangeDb[static_cast<size_t> (b)].store (0.0f,    std::memory_order_relaxed);
            bandLevelDb[static_cast<size_t> (b)].store      (-100.0f, std::memory_order_relaxed);
        }
        inputDbL.store      (-100.0f, std::memory_order_relaxed);
        inputDbR.store      (-100.0f, std::memory_order_relaxed);
        outputDbL.store     (-100.0f, std::memory_order_relaxed);
        outputDbR.store     (-100.0f, std::memory_order_relaxed);
        outputPeak.store    (0.0f,    std::memory_order_relaxed);
        updateCounter.store (0,       std::memory_order_relaxed);
        spectrumRing.fill   (0.0f);
        spectrumWritePos.store (0, std::memory_order_relaxed);
    }

    void pushSpectrumBlock (const float* left, const float* right, int numSamples, double sr) noexcept
    {
        sampleRate.store (sr, std::memory_order_relaxed);
        uint32_t wp = spectrumWritePos.load (std::memory_order_relaxed);

        if (right != nullptr)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                spectrumRing[wp & kFftMask] = 0.5f * (left[i] + right[i]);
                ++wp;
            }
        }
        else
        {
            for (int i = 0; i < numSamples; ++i)
            {
                spectrumRing[wp & kFftMask] = left[i];
                ++wp;
            }
        }

        spectrumWritePos.store (wp, std::memory_order_release);
    }

    void copyLatestSpectrum (std::array<float, kFftSize>& dest) const noexcept
    {
        const uint32_t wp = spectrumWritePos.load (std::memory_order_acquire);
        const uint32_t start = (wp - static_cast<uint32_t> (kFftSize)) & kFftMask;
        for (int i = 0; i < kFftSize; ++i)
            dest[static_cast<size_t> (i)] = spectrumRing[(start + static_cast<uint32_t> (i)) & kFftMask];
    }

    void setBandStats (int band, float gainChangeDb, float levelDb) noexcept
    {
        bandGainChangeDb[static_cast<size_t> (band)].store (gainChangeDb, std::memory_order_relaxed);
        bandLevelDb[static_cast<size_t> (band)].store      (levelDb,      std::memory_order_relaxed);
    }

    void setGlobalLevels (float inL, float inR, float outL, float outR, float peakLin) noexcept
    {
        inputDbL.store   (inL,     std::memory_order_relaxed);
        inputDbR.store   (inR,     std::memory_order_relaxed);
        outputDbL.store  (outL,    std::memory_order_relaxed);
        outputDbR.store  (outR,    std::memory_order_relaxed);
        outputPeak.store (peakLin, std::memory_order_relaxed);
        updateCounter.fetch_add (1, std::memory_order_release);
    }

    float    getBandGainChangeDb (int band) const noexcept { return bandGainChangeDb[static_cast<size_t> (band)].load (std::memory_order_relaxed); }
    float    getBandLevelDb (int band) const noexcept      { return bandLevelDb[static_cast<size_t> (band)].load (std::memory_order_relaxed); }
    float    getInputDbL() const noexcept                  { return inputDbL.load (std::memory_order_relaxed); }
    float    getInputDbR() const noexcept                  { return inputDbR.load (std::memory_order_relaxed); }
    float    getOutputDbL() const noexcept                 { return outputDbL.load (std::memory_order_relaxed); }
    float    getOutputDbR() const noexcept                 { return outputDbR.load (std::memory_order_relaxed); }
    float    getOutputPeak() const noexcept                { return outputPeak.load (std::memory_order_relaxed); }
    uint32_t getUpdateCounter() const noexcept             { return updateCounter.load (std::memory_order_acquire); }
    double   getSampleRate() const noexcept                { return sampleRate.load (std::memory_order_relaxed); }
};

} // namespace complab::mb4
