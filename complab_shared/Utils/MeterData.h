/*
  ==============================================================================

    CompLab Shared Core
    Utils/MeterData.h

    Lock-free metering bridge between audio thread and UI thread.

  ==============================================================================
*/

#pragma once

#include "../CompLab_Core.h"
#include <atomic>
#include <chrono>
#include <cstdint>

namespace complab
{

class MeterData
{
public:
    void reset() noexcept
    {
        inputDbL.store (kMinusInfinityDb, std::memory_order_relaxed);
        inputDbR.store (kMinusInfinityDb, std::memory_order_relaxed);
        outputDbL.store (kMinusInfinityDb, std::memory_order_relaxed);
        outputDbR.store (kMinusInfinityDb, std::memory_order_relaxed);
        outputPeakLin.store (0.0f, std::memory_order_relaxed);
        outputClipped.store (false, std::memory_order_relaxed);
        gainReductionDb.store (0.0f, std::memory_order_relaxed);
        updateCounter.fetch_add (1u, std::memory_order_relaxed);
    }

    void setInputDb (float leftDb, float rightDb) noexcept
    {
        inputDbL.store (leftDb, std::memory_order_relaxed);
        inputDbR.store (rightDb, std::memory_order_relaxed);
    }

    void setOutputDb (float leftDb, float rightDb) noexcept
    {
        outputDbL.store (leftDb, std::memory_order_relaxed);
        outputDbR.store (rightDb, std::memory_order_relaxed);
    }

    /** Wait-free atomic peak & clip accumulator so 1-sample overs are never missed. */
    void updateOutputPeak (float peakLin) noexcept
    {
        if (peakLin >= 0.9995f)
            outputClipped.store (true, std::memory_order_relaxed);

        float prev = outputPeakLin.load (std::memory_order_relaxed);
        while (peakLin > prev
            && ! outputPeakLin.compare_exchange_weak (prev, peakLin, std::memory_order_relaxed))
        {
        }
    }

    /** Consumes and resets accumulated linear output peak on the UI thread. */
    float consumeOutputPeak() const noexcept
    {
        return outputPeakLin.exchange (0.0f, std::memory_order_acq_rel);
    }

    /** Latched output clip state shared across full editor and embedded channel meters. */
    bool isOutputClipped() const noexcept
    {
        return outputClipped.load (std::memory_order_relaxed);
    }

    void clearOutputClip() const noexcept
    {
        outputClipped.store (false, std::memory_order_relaxed);
    }

    /** Shared VU meter mode (0 = GR, 1 = OUT, 2 = IN) synchronized between editor and REAPER MCP/TCP. */
    int getMeterMode() const noexcept
    {
        return meterMode.load (std::memory_order_relaxed);
    }

    void setMeterMode (int modeIndex) const noexcept
    {
        meterMode.store (std::clamp (modeIndex, 0, 2), std::memory_order_relaxed);
    }

    /** Positive value in dB (0.0 = no reduction, 6.0 = 6 dB reduction). */
    void setGainReductionDb (float grDb) noexcept
    {
        gainReductionDb.store (std::max (0.0f, grDb), std::memory_order_relaxed);
        updateCounter.fetch_add (1u, std::memory_order_relaxed);
    }

    float getInputDbL() const noexcept
    {
        return isAudioStreamStale() ? kMinusInfinityDb : inputDbL.load (std::memory_order_relaxed);
    }

    float getInputDbR() const noexcept
    {
        return isAudioStreamStale() ? kMinusInfinityDb : inputDbR.load (std::memory_order_relaxed);
    }

    float getOutputDbL() const noexcept
    {
        return isAudioStreamStale() ? kMinusInfinityDb : outputDbL.load (std::memory_order_relaxed);
    }

    float getOutputDbR() const noexcept
    {
        return isAudioStreamStale() ? kMinusInfinityDb : outputDbR.load (std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept
    {
        return isAudioStreamStale() ? 0.0f : gainReductionDb.load (std::memory_order_relaxed);
    }

private:
    /** UI-thread staleness check: if the host stops calling processBlock()
        (e.g. transport stop, track mute, or auto-suspend), return silent/zero
        meter readings after 110 ms so the VU needle returns cleanly to rest.
        Audio thread only performs a single wait-free atomic increment.
    */
    bool isAudioStreamStale() const noexcept
    {
        const auto currentCount = updateCounter.load (std::memory_order_relaxed);
        const auto now          = std::chrono::steady_clock::now();

        if (currentCount != lastSeenCounter)
        {
            lastSeenCounter = currentCount;
            lastUpdateTime  = now;
            hasSeenUpdate   = true;
            return false;
        }

        if (! hasSeenUpdate)
            return true;

        return (now - lastUpdateTime) > std::chrono::milliseconds (110);
    }

    std::atomic<float>         inputDbL        { kMinusInfinityDb };
    std::atomic<float>         inputDbR        { kMinusInfinityDb };
    std::atomic<float>         outputDbL       { kMinusInfinityDb };
    std::atomic<float>         outputDbR       { kMinusInfinityDb };
    mutable std::atomic<float> outputPeakLin   { 0.0f };
    mutable std::atomic<bool>  outputClipped   { false };
    mutable std::atomic<int>   meterMode       { 0 };
    std::atomic<float>         gainReductionDb { 0.0f };
    std::atomic<std::uint32_t> updateCounter   { 0u };

    // UI-thread only state (never touched by audio thread)
    mutable std::uint32_t                         lastSeenCounter = 0u;
    mutable bool                                  hasSeenUpdate   = false;
    mutable std::chrono::steady_clock::time_point lastUpdateTime {};
};

} // namespace complab
