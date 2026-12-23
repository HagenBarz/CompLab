/*
  ==============================================================================

    CompLab UpDown
    Source/DSP/UpDownCompressor.h

    Complete stereo/mono Dual-Direction (Upward + Downward) compressor engine
    with dedicated lock-free bidirectional meter data (both Downward GR and
    Upward Boost + calibrated RMS IN/OUT + 110 ms stale detection).

  ==============================================================================
*/

#pragma once

#include "UpDownCell.h"
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>

namespace complab::updown
{

class UpDownMeterData
{
public:
    void reset() noexcept
    {
        inputDbL.store (complab::kMinusInfinityDb, std::memory_order_relaxed);
        inputDbR.store (complab::kMinusInfinityDb, std::memory_order_relaxed);
        outputDbL.store (complab::kMinusInfinityDb, std::memory_order_relaxed);
        outputDbR.store (complab::kMinusInfinityDb, std::memory_order_relaxed);
        downGrDb.store (0.0f, std::memory_order_relaxed);
        upBoostDb.store (0.0f, std::memory_order_relaxed);
        updateCounter.fetch_add (1u, std::memory_order_relaxed);
    }

    void setLevels (float inL, float inR, float outL, float outR, float grDb, float boostDb) noexcept
    {
        inputDbL.store (inL, std::memory_order_relaxed);
        inputDbR.store (inR, std::memory_order_relaxed);
        outputDbL.store (outL, std::memory_order_relaxed);
        outputDbR.store (outR, std::memory_order_relaxed);
        downGrDb.store (std::max (0.0f, grDb), std::memory_order_relaxed);
        upBoostDb.store (std::max (0.0f, boostDb), std::memory_order_relaxed);
        updateCounter.fetch_add (1u, std::memory_order_relaxed);
    }

    float getInputDbL() const noexcept      { return isStale() ? complab::kMinusInfinityDb : inputDbL.load (std::memory_order_relaxed); }
    float getInputDbR() const noexcept      { return isStale() ? complab::kMinusInfinityDb : inputDbR.load (std::memory_order_relaxed); }
    float getOutputDbL() const noexcept     { return isStale() ? complab::kMinusInfinityDb : outputDbL.load (std::memory_order_relaxed); }
    float getOutputDbR() const noexcept     { return isStale() ? complab::kMinusInfinityDb : outputDbR.load (std::memory_order_relaxed); }
    float getDownGrDb() const noexcept      { return isStale() ? 0.0f : downGrDb.load (std::memory_order_relaxed); }
    float getUpBoostDb() const noexcept     { return isStale() ? 0.0f : upBoostDb.load (std::memory_order_relaxed); }

    /** Audio-thread-safe snapshot copy into shared complab::MeterData for REAPER MCP/TCP embedding. */
    void copyRawTo (complab::MeterData& dst, float outPeakLin) const noexcept
    {
        dst.setInputDb  (inputDbL.load  (std::memory_order_relaxed), inputDbR.load  (std::memory_order_relaxed));
        dst.setOutputDb (outputDbL.load (std::memory_order_relaxed), outputDbR.load (std::memory_order_relaxed));
        dst.setGainReductionDb (downGrDb.load (std::memory_order_relaxed));
        dst.updateOutputPeak (outPeakLin);
    }

private:
    bool isStale() const noexcept
    {
        const auto count = updateCounter.load (std::memory_order_relaxed);
        const auto now   = std::chrono::steady_clock::now();

        if (count != lastSeenCounter)
        {
            lastSeenCounter = count;
            lastUpdateTime  = now;
            hasSeenUpdate   = true;
            return false;
        }

        if (! hasSeenUpdate)
            return true;

        return (now - lastUpdateTime) > std::chrono::milliseconds (110);
    }

    std::atomic<float>         inputDbL      { complab::kMinusInfinityDb };
    std::atomic<float>         inputDbR      { complab::kMinusInfinityDb };
    std::atomic<float>         outputDbL     { complab::kMinusInfinityDb };
    std::atomic<float>         outputDbR     { complab::kMinusInfinityDb };
    std::atomic<float>         downGrDb      { 0.0f };
    std::atomic<float>         upBoostDb     { 0.0f };
    std::atomic<std::uint32_t> updateCounter { 0u };

    mutable std::uint32_t                         lastSeenCounter = 0u;
    mutable bool                                  hasSeenUpdate   = false;
    mutable std::chrono::steady_clock::time_point lastUpdateTime {};
};

struct UpDownParameters
{
    UpDownModelId       model      = UpDownModelId::Modern_Clean;
    float               lowLevel   = 0.0f;   // 0..10 (Upward Compression)
    float               highLevel  = 0.0f;   // 0..10 (Downward Compression)
    float               outputDb   = 0.0f;   // -24..+24 dB
    float               floorDb    = -64.0f; // -80..-36 dBFS upward noise-floor guard
    float               mix        = 100.0f; // 0..100 (%)
    complab::StereoMode stereoMode = complab::StereoMode::Linked;
    bool                bypass     = false;
};

class UpDownCompressor
{
public:
    static constexpr double kLookaheadSeconds    = 64.0 / 48000.0; // Exact 64 samples @ 48 kHz (1.333 ms, matches MV2)
    static constexpr int    kLookaheadBufSize    = 2048;           // Power of 2 (safe up to 4x @ 192 kHz)
    static constexpr int    kLookaheadBufMask    = kLookaheadBufSize - 1;

    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate       = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        lookaheadSamples = std::clamp (static_cast<int> (std::lround (sampleRate * kLookaheadSeconds)),
                                       1, kLookaheadBufSize - 2);
        currentModelId   = UpDownModelId::Modern_Clean;
        profile          = getUpDownModelProfile (currentModelId);

        outputSaturation.prepare (sampleRate);
        dryWetMixer.prepare (sampleRate, 0.02f);

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        lowLevelSmoothed.reset (sampleRate, 0.015);
        lowLevelSmoothed.setCurrentAndTargetValue (0.0f);

        highLevelSmoothed.reset (sampleRate, 0.015);
        highLevelSmoothed.setCurrentAndTargetValue (0.0f);

        outputGainSmoothed.reset (sampleRate, 0.015);
        outputGainSmoothed.setCurrentAndTargetValue (1.0f);

        floorSmoothed.reset (sampleRate, 0.015);
        floorSmoothed.setCurrentAndTargetValue (-64.0f);

        bypassStep = 1.0f / static_cast<float> (std::max (16.0, 0.006 * sampleRate)); // 6 ms S-curve crossfade
        bypassInit = false;
        bypassWet  = 1.0f;

        reset();
    }

    int getLatencySamples() const noexcept { return lookaheadSamples; }

    void reset() noexcept
    {
        outputSaturation.reset();
        dryWetMixer.reset();

        delayBuf[0].fill (0.0f);
        delayBuf[1].fill (0.0f);
        delayWriteIdx = 0;
        bypassInit    = false;

        for (auto& cell : cells)
            cell.reset();
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const UpDownParameters& params,
                  UpDownMeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getUpDownModelProfile (currentModelId);
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        outputSaturation.setMode (profile.saturationMode);
        outputSaturation.setDrive (profile.outputDrive);

        lowLevelSmoothed.setTargetValue   (std::clamp (params.lowLevel,  0.0f, 10.0f));
        highLevelSmoothed.setTargetValue  (std::clamp (params.highLevel, 0.0f, 10.0f));
        outputGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.outputDb, -24.0f, 24.0f)));
        floorSmoothed.setTargetValue      (std::clamp (params.floorDb, -80.0f, -36.0f));
        dryWetMixer.setMix                (params.mix * 0.01f);

        auto* left  = buffer.getWritePointer (0);
        auto* right = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

        if (! bypassInit)
        {
            bypassWet  = params.bypass ? 0.0f : 1.0f;
            bypassInit = true;
        }

        if (params.bypass && bypassWet <= 0.0f)
        {
            float inSumSqL = 0.0f;
            float inSumSqR = 0.0f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float xL = left[i];
                const float xR = (right != nullptr) ? right[i] : xL;

                inSumSqL += xL * xL;
                inSumSqR += xR * xR;

                // Keep lookahead delay aligned with reported DAW latency even in bypass
                const int readIdx = (delayWriteIdx - lookaheadSamples) & kLookaheadBufMask;
                const float dL    = delayBuf[0][static_cast<size_t> (readIdx)];
                const float dR    = delayBuf[1][static_cast<size_t> (readIdx)];
                delayBuf[0][static_cast<size_t> (delayWriteIdx)] = xL;
                delayBuf[1][static_cast<size_t> (delayWriteIdx)] = xR;
                delayWriteIdx = (delayWriteIdx + 1) & kLookaheadBufMask;

                left[i] = dL;
                if (right != nullptr)
                    right[i] = dR;

                (void) lowLevelSmoothed.getNextValue();
                (void) highLevelSmoothed.getNextValue();
                (void) outputGainSmoothed.getNextValue();
                (void) floorSmoothed.getNextValue();
                (void) dryWetMixer.getNextMixValue();

                (void) cells[0].processPowerSample (0.0f, 0.0f, 0.0f, -64.0f, false);
                if (right != nullptr)
                    (void) cells[1].processPowerSample (0.0f, 0.0f, 0.0f, -64.0f, false);
            }

            const float invN = 1.0f / static_cast<float> (numSamples);
            const float rmsL = complab::fastPowerToDb (inSumSqL * invN);
            const float rmsR = complab::fastPowerToDb (inSumSqR * invN);
            meterData.setLevels (rmsL, rmsR, rmsL, rmsR, 0.0f, 0.0f);
            return;
        }

        const bool  isStereo      = (right != nullptr);
        const bool  isLinked      = (! isStereo) || (params.stereoMode == complab::StereoMode::Linked);
        const bool  bypassFading  = params.bypass || (bypassWet < 1.0f);
        const float bypassTarget  = params.bypass ? 0.0f : 1.0f;
        const auto  satMode       = outputSaturation.isActive() ? outputSaturation.getMode()
                                                                : complab::SaturationMode::Clean;

        if (satMode == complab::SaturationMode::TubeAsymmetric)
            processLoop<complab::SaturationMode::TubeAsymmetric> (left, right, numSamples, isStereo, isLinked, bypassFading, bypassTarget, meterData);
        else if (satMode == complab::SaturationMode::SolidStatePush)
            processLoop<complab::SaturationMode::SolidStatePush> (left, right, numSamples, isStereo, isLinked, bypassFading, bypassTarget, meterData);
        else
            processLoop<complab::SaturationMode::Clean> (left, right, numSamples, isStereo, isLinked, bypassFading, bypassTarget, meterData);
    }

private:
    template <complab::SaturationMode SatMode>
    void processLoop (float* left,
                      float* right,
                      int numSamples,
                      bool isStereo,
                      bool isLinked,
                      bool bypassFading,
                      float bypassTarget,
                      UpDownMeterData& meterData) noexcept
    {
        float inSumSqL   = 0.0f;
        float inSumSqR   = 0.0f;
        float outSumSqL  = 0.0f;
        float outSumSqR  = 0.0f;
        float maxGrDb    = 0.0f;
        float maxBoostDb = 0.0f;

        auto applySat = [this] (int ch, float x) noexcept -> float
        {
            if constexpr (SatMode == complab::SaturationMode::TubeAsymmetric)
                return outputSaturation.processTubeSample (ch, x);
            else if constexpr (SatMode == complab::SaturationMode::SolidStatePush)
                return outputSaturation.processSolidStateSample (ch, x);
            else
                return x;
        };

        auto nextBypassScale = [this, bypassFading, bypassTarget]() noexcept -> float
        {
            if (! bypassFading)
                return 1.0f;

            if (bypassWet < bypassTarget)
                bypassWet = std::min (bypassTarget, bypassWet + bypassStep);
            else if (bypassWet > bypassTarget)
                bypassWet = std::max (bypassTarget, bypassWet - bypassStep);

            return bypassWet * bypassWet * (3.0f - 2.0f * bypassWet);
        };

        if (isStereo && isLinked)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = left[i];
                const float inR = right[i];

                inSumSqL += inL * inL;
                inSumSqR += inR * inR;

                const int readIdx = (delayWriteIdx - lookaheadSamples) & kLookaheadBufMask;
                const float dryL  = delayBuf[0][static_cast<size_t> (readIdx)];
                const float dryR  = delayBuf[1][static_cast<size_t> (readIdx)];
                delayBuf[0][static_cast<size_t> (delayWriteIdx)] = inL;
                delayBuf[1][static_cast<size_t> (delayWriteIdx)] = inR;
                delayWriteIdx = (delayWriteIdx + 1) & kLookaheadBufMask;

                const float lowDial  = lowLevelSmoothed.getNextValue();
                const float highDial = highLevelSmoothed.getNextValue();
                const float outGain  = outputGainSmoothed.getNextValue();
                const float floorDb  = floorSmoothed.getNextValue();
                const float wetMix   = dryWetMixer.getNextMixValue() * nextBypassScale();

                // Peak-linked undelayed sidechain drives gain 1.33 ms ahead of delayed audio
                const float scPower = std::max (inL * inL, inR * inR);

                const float gain = cells[0].processPowerSample (scPower, lowDial, highDial, floorDb, true);
                maxGrDb    = std::max (maxGrDb,    cells[0].getCurrentGainReductionDb());
                maxBoostDb = std::max (maxBoostDb, cells[0].getCurrentUpwardBoostDb());

                const float stageGain = gain * outGain;
                const float wetL      = applySat (0, dryL * stageGain);
                const float wetR      = applySat (1, dryR * stageGain);

                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix);
                const float outR = complab::DryWetMixer::blend (dryR, wetR, wetMix);

                left[i]  = outL;
                right[i] = outR;

                outSumSqL += outL * outL;
                outSumSqR += outR * outR;
            }
        }
        else if (isStereo)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = left[i];
                const float inR = right[i];

                inSumSqL += inL * inL;
                inSumSqR += inR * inR;

                const int readIdx = (delayWriteIdx - lookaheadSamples) & kLookaheadBufMask;
                const float dryL  = delayBuf[0][static_cast<size_t> (readIdx)];
                const float dryR  = delayBuf[1][static_cast<size_t> (readIdx)];
                delayBuf[0][static_cast<size_t> (delayWriteIdx)] = inL;
                delayBuf[1][static_cast<size_t> (delayWriteIdx)] = inR;
                delayWriteIdx = (delayWriteIdx + 1) & kLookaheadBufMask;

                const float lowDial  = lowLevelSmoothed.getNextValue();
                const float highDial = highLevelSmoothed.getNextValue();
                const float outGain  = outputGainSmoothed.getNextValue();
                const float floorDb  = floorSmoothed.getNextValue();
                const float wetMix   = dryWetMixer.getNextMixValue() * nextBypassScale();

                const float gainL = cells[0].processPowerSample (inL * inL, lowDial, highDial, floorDb, true);
                const float gainR = cells[1].processPowerSample (inR * inR, lowDial, highDial, floorDb, true);

                maxGrDb    = std::max (maxGrDb,    std::max (cells[0].getCurrentGainReductionDb(), cells[1].getCurrentGainReductionDb()));
                maxBoostDb = std::max (maxBoostDb, std::max (cells[0].getCurrentUpwardBoostDb(),   cells[1].getCurrentUpwardBoostDb()));

                const float wetL = applySat (0, dryL * gainL * outGain);
                const float wetR = applySat (1, dryR * gainR * outGain);

                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix);
                const float outR = complab::DryWetMixer::blend (dryR, wetR, wetMix);

                left[i]  = outL;
                right[i] = outR;

                outSumSqL += outL * outL;
                outSumSqR += outR * outR;
            }
        }
        else
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = left[i];
                inSumSqL += inL * inL;

                const int readIdx = (delayWriteIdx - lookaheadSamples) & kLookaheadBufMask;
                const float dryL  = delayBuf[0][static_cast<size_t> (readIdx)];
                delayBuf[0][static_cast<size_t> (delayWriteIdx)] = inL;
                delayWriteIdx = (delayWriteIdx + 1) & kLookaheadBufMask;

                const float lowDial  = lowLevelSmoothed.getNextValue();
                const float highDial = highLevelSmoothed.getNextValue();
                const float outGain  = outputGainSmoothed.getNextValue();
                const float floorDb  = floorSmoothed.getNextValue();
                const float wetMix   = dryWetMixer.getNextMixValue() * nextBypassScale();

                const float gain = cells[0].processPowerSample (inL * inL, lowDial, highDial, floorDb, true);
                maxGrDb    = std::max (maxGrDb,    cells[0].getCurrentGainReductionDb());
                maxBoostDb = std::max (maxBoostDb, cells[0].getCurrentUpwardBoostDb());

                const float wetL = applySat (0, dryL * gain * outGain);
                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix);
                left[i]  = outL;
                outSumSqL += outL * outL;
            }
            inSumSqR  = inSumSqL;
            outSumSqR = outSumSqL;
        }

        const float invN = 1.0f / static_cast<float> (numSamples);
        meterData.setLevels (complab::fastPowerToDb (inSumSqL * invN),
                             complab::fastPowerToDb (inSumSqR * invN),
                             complab::fastPowerToDb (outSumSqL * invN),
                             complab::fastPowerToDb (outSumSqR * invN),
                             maxGrDb,
                             maxBoostDb);
    }

    double             sampleRate       = 44100.0;
    int                lookaheadSamples = 64;
    int                delayWriteIdx    = 0;
    float              bypassStep       = 1.0f / 288.0f;
    float              bypassWet        = 1.0f;
    bool               bypassInit       = false;
    UpDownModelId      currentModelId   = UpDownModelId::Modern_Clean;
    UpDownModelProfile profile;

    std::array<std::array<float, kLookaheadBufSize>, 2> delayBuf {};

    complab::OutputSaturation outputSaturation;
    complab::DryWetMixer      dryWetMixer;

    std::array<UpDownCell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         lowLevelSmoothed   { 0.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         highLevelSmoothed  { 0.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGainSmoothed { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         floorSmoothed      { -64.0f };
};

} // namespace complab::updown
