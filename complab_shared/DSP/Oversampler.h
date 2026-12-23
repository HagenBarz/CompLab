/*
  ==============================================================================

    CompLab Shared Core
    DSP/Oversampler.h

    Real-time safe, zero-allocation HIIR Polyphase Allpass Halfband Oversampler
    supporting 1x (bypass, 0 latency), 2x, and 4x stereo/mono oversampling
    for both main audio and optional external sidechain buffers.

    - Stage 1 (2x): 6-section elliptic halfband (> 80 dB stopband, 0.00 dB to 21.6 kHz @ 48 kHz)
    - Stage 2 (4x): 4-section elliptic halfband (> 107 dB stopband in aliasing band)

  ==============================================================================
*/

#pragma once

#include "../CompLab_Core.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <algorithm>

namespace complab
{

enum class OversamplingFactor : int
{
    x1 = 0,
    x2 = 1,
    x4 = 2
};

inline int getOversamplingMultiplier (OversamplingFactor f) noexcept
{
    switch (f)
    {
        case OversamplingFactor::x2: return 2;
        case OversamplingFactor::x4: return 4;
        case OversamplingFactor::x1:
        default:                     return 1;
    }
}

class StereoOversampler
{
public:
    void prepare (int maxBlockSize, double newBaseSampleRate = 48000.0)
    {
        chunkSize      = std::max (64, maxBlockSize);
        baseSampleRate = (newBaseSampleRate > 0.0) ? newBaseSampleRate : 48000.0;
        bypassStepBase = 1.0f / static_cast<float> (std::max (16.0, 0.006 * baseSampleRate)); // 6 ms S-curve crossfade
        bypassInit     = false;
        bypassWet      = 1.0f;

        buf2x.setSize        (2, chunkSize * 2, false, true, true);
        buf4x.setSize        (2, chunkSize * 4, false, true, true);
        scBuf2x.setSize      (2, chunkSize * 2, false, true, true);
        scBuf4x.setSize      (2, chunkSize * 4, false, true, true);
        bypassDryBuf.setSize (2, chunkSize * 4, false, true, true);

        reset();
    }

    void reset() noexcept
    {
        for (auto& s : mainUp1)   s.reset();
        for (auto& s : mainDown1) s.reset();
        for (auto& s : mainUp2)   s.reset();
        for (auto& s : mainDown2) s.reset();
        for (auto& s : scUp1)     s.reset();
        for (auto& s : scUp2)     s.reset();
        bypassInit = false;
    }

    /** Approximate group delay in base-rate samples for host latency compensation. */
    static int getLatencySamples (OversamplingFactor factor) noexcept
    {
        switch (factor)
        {
            case OversamplingFactor::x2: return 2;
            case OversamplingFactor::x4: return 3;
            case OversamplingFactor::x1:
            default:                     return 0;
        }
    }

    /** Processes `mainBuffer` (and optional `extSidechain`) at 1x, 2x, or 4x with a
        zero-overhead 6 ms C1 smoothstep bypass crossfade (0% extra CPU when steady active
        or steady bypassed; click-free across level, GR, saturation, and crossover phase changes).
        Callback signature:
        `fn (juce::AudioBuffer<float>& osMain, const juce::AudioBuffer<float>* osExtSc, bool effectiveBypass)`
    */
    template <typename ProcessFn>
    void processWithBypass (juce::AudioBuffer<float>& mainBuffer,
                            const juce::AudioBuffer<float>* extSidechain,
                            OversamplingFactor factor,
                            bool wantBypass,
                            ProcessFn&& fn) noexcept
    {
        const int numCh      = std::min (mainBuffer.getNumChannels(), 2);
        const int numSamples = mainBuffer.getNumSamples();

        if (numCh <= 0 || numSamples <= 0)
            return;

        if (! bypassInit)
        {
            bypassWet  = wantBypass ? 0.0f : 1.0f;
            bypassInit = true;
        }

        // Fastpath 1: steady active (bit-identical, zero copy, zero overhead)
        if (! wantBypass && bypassWet >= 1.0f)
        {
            process (mainBuffer, extSidechain, factor,
                     [&fn] (juce::AudioBuffer<float>& osMain, const juce::AudioBuffer<float>* osSc) noexcept
                     {
                         fn (osMain, osSc, false);
                     });
            return;
        }

        // Fastpath 2: steady bypassed (runs compressor's lightweight bypass path, zero copy)
        if (wantBypass && bypassWet <= 0.0f)
        {
            process (mainBuffer, extSidechain, factor,
                     [&fn] (juce::AudioBuffer<float>& osMain, const juce::AudioBuffer<float>* osSc) noexcept
                     {
                         fn (osMain, osSc, true);
                     });
            return;
        }

        // Transition (~6 ms): smooth S-curve crossfade between dry and wet inside the OS domain
        const int   osFactor = getOversamplingMultiplier (factor);
        const float target   = wantBypass ? 0.0f : 1.0f;
        const float step     = bypassStepBase / static_cast<float> (osFactor);

        auto fadeChunk = [this, &fn, target, step] (juce::AudioBuffer<float>& osMain,
                                                    const juce::AudioBuffer<float>* osSc) noexcept
        {
            const int chCount  = std::min (osMain.getNumChannels(), 2);
            const int nOs      = osMain.getNumSamples();
            const int maxDry   = bypassDryBuf.getNumSamples();
            int       chunkOff = 0;

            while (chunkOff < nOs)
            {
                const int n = std::min (maxDry, nOs - chunkOff);

                float* mainPtrs[2] = { osMain.getWritePointer (0) + chunkOff,
                                       (chCount > 1) ? (osMain.getWritePointer (1) + chunkOff) : nullptr };
                juce::AudioBuffer<float> subMain (mainPtrs, chCount, n);

                const juce::AudioBuffer<float>* subScPtr = nullptr;
                juce::AudioBuffer<float> subSc;
                float* scPtrs[2] = { nullptr, nullptr };
                if (osSc != nullptr && osSc->getNumChannels() > 0 && osSc->getNumSamples() >= chunkOff + n)
                {
                    const int scCh = std::min (osSc->getNumChannels(), 2);
                    scPtrs[0] = const_cast<float*> (osSc->getReadPointer (0) + chunkOff);
                    if (scCh > 1)
                        scPtrs[1] = const_cast<float*> (osSc->getReadPointer (1) + chunkOff);
                    subSc.setDataToReferTo (scPtrs, scCh, n);
                    subScPtr = &subSc;
                }

                for (int ch = 0; ch < chCount; ++ch)
                    std::copy_n (subMain.getReadPointer (ch), n, bypassDryBuf.getWritePointer (ch));

                fn (subMain, subScPtr, false);

                auto* w0 = subMain.getWritePointer (0);
                auto* w1 = (chCount > 1) ? subMain.getWritePointer (1) : nullptr;
                const auto* d0 = bypassDryBuf.getReadPointer (0);
                const auto* d1 = (chCount > 1) ? bypassDryBuf.getReadPointer (1) : nullptr;

                float t = bypassWet;
                for (int i = 0; i < n; ++i)
                {
                    if (t < target)
                        t = std::min (target, t + step);
                    else if (t > target)
                        t = std::max (target, t - step);

                    const float w = t * t * (3.0f - 2.0f * t);
                    w0[i] = d0[i] + w * (w0[i] - d0[i]);
                    if (w1 != nullptr)
                        w1[i] = d1[i] + w * (w1[i] - d1[i]);
                }
                bypassWet = t;

                chunkOff += n;
            }
        };

        process (mainBuffer, extSidechain, factor, fadeChunk);
    }

    /** Processes `mainBuffer` (and optional `extSidechain`) at 1x, 2x, or 4x via callback:
        `fn (juce::AudioBuffer<float>& osMain, const juce::AudioBuffer<float>* osExtSc)`
    */
    template <typename ProcessFn>
    void process (juce::AudioBuffer<float>& mainBuffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  OversamplingFactor factor,
                  ProcessFn&& fn) noexcept
    {
        const int numCh      = std::min (mainBuffer.getNumChannels(), 2);
        const int numSamples = mainBuffer.getNumSamples();

        if (numCh <= 0 || numSamples <= 0)
            return;

        if (factor == OversamplingFactor::x1)
        {
            fn (mainBuffer, extSidechain);
            return;
        }

        const bool hasExtSc = (extSidechain != nullptr
                               && extSidechain->getNumChannels() > 0
                               && extSidechain->getNumSamples() >= numSamples);
        const int scCh      = hasExtSc ? std::min (extSidechain->getNumChannels(), 2) : 0;

        int offset = 0;
        while (offset < numSamples)
        {
            const int n = std::min (chunkSize, numSamples - offset);

            if (factor == OversamplingFactor::x2)
            {
                const int n2 = n * 2;
                for (int ch = 0; ch < numCh; ++ch)
                    mainUp1[static_cast<size_t> (ch)].upsample (mainBuffer.getReadPointer (ch) + offset,
                                                                buf2x.getWritePointer (ch), n);

                const juce::AudioBuffer<float>* scPtr = nullptr;
                juce::AudioBuffer<float> scView;
                if (hasExtSc)
                {
                    for (int ch = 0; ch < scCh; ++ch)
                        scUp1[static_cast<size_t> (ch)].upsample (extSidechain->getReadPointer (ch) + offset,
                                                                  scBuf2x.getWritePointer (ch), n);
                    scView.setDataToReferTo (scBuf2x.getArrayOfWritePointers(), scCh, n2);
                    scPtr = &scView;
                }

                juce::AudioBuffer<float> mainView (buf2x.getArrayOfWritePointers(), numCh, n2);
                fn (mainView, scPtr);

                for (int ch = 0; ch < numCh; ++ch)
                    mainDown1[static_cast<size_t> (ch)].downsample (buf2x.getReadPointer (ch),
                                                                    mainBuffer.getWritePointer (ch) + offset, n);
            }
            else // OversamplingFactor::x4
            {
                const int n2 = n * 2;
                const int n4 = n * 4;
                for (int ch = 0; ch < numCh; ++ch)
                {
                    mainUp1[static_cast<size_t> (ch)].upsample (mainBuffer.getReadPointer (ch) + offset,
                                                                buf2x.getWritePointer (ch), n);
                    mainUp2[static_cast<size_t> (ch)].upsample (buf2x.getReadPointer (ch),
                                                                buf4x.getWritePointer (ch), n2);
                }

                const juce::AudioBuffer<float>* scPtr = nullptr;
                juce::AudioBuffer<float> scView;
                if (hasExtSc)
                {
                    for (int ch = 0; ch < scCh; ++ch)
                    {
                        scUp1[static_cast<size_t> (ch)].upsample (extSidechain->getReadPointer (ch) + offset,
                                                                  scBuf2x.getWritePointer (ch), n);
                        scUp2[static_cast<size_t> (ch)].upsample (scBuf2x.getReadPointer (ch),
                                                                  scBuf4x.getWritePointer (ch), n2);
                    }
                    scView.setDataToReferTo (scBuf4x.getArrayOfWritePointers(), scCh, n4);
                    scPtr = &scView;
                }

                juce::AudioBuffer<float> mainView (buf4x.getArrayOfWritePointers(), numCh, n4);
                fn (mainView, scPtr);

                for (int ch = 0; ch < numCh; ++ch)
                {
                    mainDown2[static_cast<size_t> (ch)].downsample (buf4x.getReadPointer (ch),
                                                                    buf2x.getWritePointer (ch), n2);
                    mainDown1[static_cast<size_t> (ch)].downsample (buf2x.getReadPointer (ch),
                                                                    mainBuffer.getWritePointer (ch) + offset, n);
                }
            }

            offset += n;
        }
    }

private:
    template <size_t HalfOrder>
    struct HalfbandStage
    {
        std::array<float, HalfOrder> coefA {};
        std::array<float, HalfOrder> coefB {};
        std::array<float, HalfOrder> stateA {};
        std::array<float, HalfOrder> stateB {};

        HalfbandStage (const std::array<float, HalfOrder>& a,
                       const std::array<float, HalfOrder>& b) noexcept
            : coefA (a), coefB (b)
        {
        }

        void reset() noexcept
        {
            stateA.fill (0.0f);
            stateB.fill (0.0f);
        }

        void upsample (const float* src, float* dst, int numIn) noexcept
        {
            // Keep coefficients & filter states in registers across the entire block
            const auto cA = coefA;
            const auto cB = coefB;
            auto       sA = stateA;
            auto       sB = stateB;

            for (int i = 0; i < numIn; ++i)
            {
                const float x = src[i];

                float a = x;
                for (size_t k = 0; k < HalfOrder; ++k)
                {
                    const float y = cA[k] * a + sA[k];
                    sA[k]         = a - cA[k] * y;
                    a             = y;
                }

                float b = x;
                for (size_t k = 0; k < HalfOrder; ++k)
                {
                    const float y = cB[k] * b + sB[k];
                    sB[k]         = b - cB[k] * y;
                    b             = y;
                }

                dst[2 * i]     = a;
                dst[2 * i + 1] = b;
            }

            for (size_t k = 0; k < HalfOrder; ++k)
            {
                stateA[k] = flushDenormal (sA[k]);
                stateB[k] = flushDenormal (sB[k]);
            }
        }

        void downsample (const float* src, float* dst, int numOut) noexcept
        {
            const auto cA = coefA;
            const auto cB = coefB;
            auto       sA = stateA;
            auto       sB = stateB;

            for (int i = 0; i < numOut; ++i)
            {
                // Older sample src[2*i] carries the z^-1 delay -> Branch B; newer src[2*i+1] -> Branch A
                float b = src[2 * i];
                for (size_t k = 0; k < HalfOrder; ++k)
                {
                    const float y = cB[k] * b + sB[k];
                    sB[k]         = b - cB[k] * y;
                    b             = y;
                }

                float a = src[2 * i + 1];
                for (size_t k = 0; k < HalfOrder; ++k)
                {
                    const float y = cA[k] * a + sA[k];
                    sA[k]         = a - cA[k] * y;
                    a             = y;
                }

                dst[i] = 0.5f * (a + b);
            }

            for (size_t k = 0; k < HalfOrder; ++k)
            {
                stateA[k] = flushDenormal (sA[k]);
                stateB[k] = flushDenormal (sB[k]);
            }
        }
    };

    // Exact elliptic HIIR halfband coefficients:
    // Stage 1 (6th halfband: > 80 dB stopband, flat 0.00 dB up to 0.45*fs)
    static constexpr std::array<float, 3> kStage1A { 0.0602974f, 0.4125907f, 0.7727157f };
    static constexpr std::array<float, 3> kStage1B { 0.2159714f, 0.6043586f, 0.9238861f };

    // Stage 2 (4th halfband: > 107 dB stopband in aliasing region at 4x)
    static constexpr std::array<float, 2> kStage2A { 0.0463483f, 0.4119865f };
    static constexpr std::array<float, 2> kStage2B { 0.1833582f, 0.7577900f };

    std::array<HalfbandStage<3>, 2> mainUp1   { HalfbandStage<3> (kStage1A, kStage1B), HalfbandStage<3> (kStage1A, kStage1B) };
    std::array<HalfbandStage<3>, 2> mainDown1 { HalfbandStage<3> (kStage1A, kStage1B), HalfbandStage<3> (kStage1A, kStage1B) };
    std::array<HalfbandStage<2>, 2> mainUp2   { HalfbandStage<2> (kStage2A, kStage2B), HalfbandStage<2> (kStage2A, kStage2B) };
    std::array<HalfbandStage<2>, 2> mainDown2 { HalfbandStage<2> (kStage2A, kStage2B), HalfbandStage<2> (kStage2A, kStage2B) };

    std::array<HalfbandStage<3>, 2> scUp1     { HalfbandStage<3> (kStage1A, kStage1B), HalfbandStage<3> (kStage1A, kStage1B) };
    std::array<HalfbandStage<2>, 2> scUp2     { HalfbandStage<2> (kStage2A, kStage2B), HalfbandStage<2> (kStage2A, kStage2B) };

    int                      chunkSize      = 512;
    double                   baseSampleRate = 48000.0;
    float                    bypassStepBase = 1.0f / 288.0f;
    float                    bypassWet      = 1.0f;
    bool                     bypassInit     = false;
    juce::AudioBuffer<float> buf2x;
    juce::AudioBuffer<float> buf4x;
    juce::AudioBuffer<float> scBuf2x;
    juce::AudioBuffer<float> scBuf4x;
    juce::AudioBuffer<float> bypassDryBuf;
};

} // namespace complab
