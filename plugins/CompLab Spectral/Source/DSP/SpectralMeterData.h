/*
  ==============================================================================

    CompLab Spectral
    Source/DSP/SpectralMeterData.h

    Lock-free real-time meter and FFT-adaptive log-frequency spectrum transfer
    (128 / 256 / 512 points) between the STFT audio engine and the 60 Hz UI.

  ==============================================================================
*/

#pragma once

#include "SpectralModel.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>

namespace complab::spectral
{

class SpectralMeterData
{
public:
    void reset() noexcept
    {
        outputDbL.store (-100.0f, std::memory_order_relaxed);
        outputDbR.store (-100.0f, std::memory_order_relaxed);
        outputPeak.store (0.0f,   std::memory_order_relaxed);
        maxGrDb.store (0.0f,      std::memory_order_relaxed);
        extScActive.store (false, std::memory_order_relaxed);

        for (int i = 0; i < kMaxSpectrumPoints; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            preSpecDb[idx].store  (-90.0f, std::memory_order_relaxed);
            postSpecDb[idx].store (-90.0f, std::memory_order_relaxed);
            scSpecDb[idx].store   (-90.0f, std::memory_order_relaxed);
            grCurveDb[idx].store  (0.0f,   std::memory_order_relaxed);
        }

        updateCounter.store (0, std::memory_order_relaxed);
    }

    void publishFrame (const std::array<float, kMaxSpectrumPoints>& preDb,
                       const std::array<float, kMaxSpectrumPoints>& postDb,
                       const std::array<float, kMaxSpectrumPoints>& scDb,
                       const std::array<float, kMaxSpectrumPoints>& grDb,
                       int numPoints,
                       float maxReductionDb,
                       bool hasExtSc) noexcept
    {
        const int count = std::clamp (numPoints, 16, kMaxSpectrumPoints);
        for (int i = 0; i < count; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            preSpecDb[idx].store  (preDb[idx],  std::memory_order_relaxed);
            postSpecDb[idx].store (postDb[idx], std::memory_order_relaxed);
            scSpecDb[idx].store   (scDb[idx],   std::memory_order_relaxed);
            grCurveDb[idx].store  (grDb[idx],   std::memory_order_relaxed);
        }

        activePoints.store (count, std::memory_order_release);
        maxGrDb.store (maxReductionDb, std::memory_order_relaxed);
        extScActive.store (hasExtSc, std::memory_order_relaxed);
    }

    void publishGlobalLevels (float outL, float outR, float peakLin) noexcept
    {
        outputDbL.store (outL, std::memory_order_relaxed);
        outputDbR.store (outR, std::memory_order_relaxed);

        // Lock-free atomic max so short overshooting peaks between UI frames are never missed
        float prevPeak = outputPeak.load (std::memory_order_relaxed);
        while (peakLin > prevPeak
            && ! outputPeak.compare_exchange_weak (prevPeak, peakLin, std::memory_order_relaxed))
        {
        }

        updateCounter.fetch_add (1, std::memory_order_release);
    }

    int readCurves (std::array<float, kMaxSpectrumPoints>& preDbOut,
                    std::array<float, kMaxSpectrumPoints>& postDbOut,
                    std::array<float, kMaxSpectrumPoints>& scDbOut,
                    std::array<float, kMaxSpectrumPoints>& grDbOut) const noexcept
    {
        const int count = std::clamp (activePoints.load (std::memory_order_acquire), 16, kMaxSpectrumPoints);
        for (int i = 0; i < count; ++i)
        {
            const auto idx = static_cast<size_t> (i);
            preDbOut[idx]  = preSpecDb[idx].load  (std::memory_order_relaxed);
            postDbOut[idx] = postSpecDb[idx].load (std::memory_order_relaxed);
            scDbOut[idx]   = scSpecDb[idx].load   (std::memory_order_relaxed);
            grDbOut[idx]   = grCurveDb[idx].load  (std::memory_order_relaxed);
        }
        return count;
    }

    float    getOutputDbL()      const noexcept { return outputDbL.load  (std::memory_order_relaxed); }
    float    getOutputDbR()      const noexcept { return outputDbR.load  (std::memory_order_relaxed); }
    float    getOutputPeak()     const noexcept { return outputPeak.load (std::memory_order_relaxed); }
    float    consumeOutputPeak()       noexcept { return outputPeak.exchange (0.0f, std::memory_order_acq_rel); }
    float    getMaxGrDb()        const noexcept { return maxGrDb.load    (std::memory_order_relaxed); }
    bool     isExtScActive()     const noexcept { return extScActive.load (std::memory_order_relaxed); }
    int      getActivePoints()   const noexcept { return activePoints.load (std::memory_order_acquire); }
    uint32_t getUpdateCounter()  const noexcept { return updateCounter.load (std::memory_order_acquire); }

private:
    std::array<std::atomic<float>, kMaxSpectrumPoints> preSpecDb {};
    std::array<std::atomic<float>, kMaxSpectrumPoints> postSpecDb {};
    std::array<std::atomic<float>, kMaxSpectrumPoints> scSpecDb {};
    std::array<std::atomic<float>, kMaxSpectrumPoints> grCurveDb {};

    std::atomic<int>      activePoints  { 256 };
    std::atomic<float>    outputDbL     { -100.0f };
    std::atomic<float>    outputDbR     { -100.0f };
    std::atomic<float>    outputPeak    { 0.0f };
    std::atomic<float>    maxGrDb       { 0.0f };
    std::atomic<bool>     extScActive   { false };
    std::atomic<uint32_t> updateCounter { 0 };
};

} // namespace complab::spectral
