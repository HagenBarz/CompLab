/*
  ==============================================================================

    CompLab Shared Core
    Utils/TransportSeekDetector.h

    Lightweight, real-time safe DAW playhead jump / seek detector that flushes
    buffered DSP engines on manual seeks and Stop->Play transitions while
    preserving seamless DAW loop wraps (including projects with tempo maps).

  ==============================================================================
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace complab
{

class TransportSeekDetector
{
public:
    void reset() noexcept
    {
        hasLastPlayhead    = false;
        lastWasPlaying     = false;
        lastPlayheadSample = 0;
        lastBlockSamples   = 0;
        hasLastPpq         = false;
        lastPpqPos         = 0.0;
    }

    /** Call once per processBlock() with `getPlayHead()`, current sample rate, and block size.
        Returns true when playback started from stop or jumped manually (excluding loop wraps).
    */
    bool checkForSeek (juce::AudioPlayHead* playHead, double sampleRate, int numSamples) noexcept
    {
        if (playHead == nullptr || sampleRate <= 0.0 || numSamples <= 0)
            return false;

        const auto pos = playHead->getPosition();
        if (! pos.hasValue())
            return false;

        const bool isPlaying  = pos->getIsPlaying();
        const auto timeSmpOpt = pos->getTimeInSamples();
        const auto ppqOpt     = pos->getPpqPosition();

        bool shouldFlush = false;

        if (timeSmpOpt.hasValue())
        {
            const std::int64_t curSmp = *timeSmpOpt;

            if (hasLastPlayhead)
            {
                if (isPlaying && ! lastWasPlaying)
                {
                    shouldFlush = true;
                }
                else if (isPlaying && lastWasPlaying)
                {
                    const std::int64_t expectedSmp = lastPlayheadSample + static_cast<std::int64_t> (lastBlockSamples);
                    const std::int64_t deltaSmp    = std::abs (curSmp - expectedSmp);

                    if (deltaSmp > 4)
                    {
                        bool isLoopWrap = false;
                        if (pos->getIsLooping())
                        {
                            if (const auto loopPts = pos->getLoopPoints())
                            {
                                const double bpm = pos->getBpm().orFallback (120.0);
                                if (ppqOpt.hasValue() && hasLastPpq && bpm > 1.0)
                                {
                                    const double blockPpq = (static_cast<double> (lastBlockSamples) / sampleRate) * (bpm / 60.0);
                                    const double tolPpq   = std::max (0.125, 2.5 * blockPpq);
                                    if (std::abs ((lastPpqPos + blockPpq) - loopPts->ppqEnd) <= tolPpq
                                     && std::abs (*ppqOpt - loopPts->ppqStart) <= tolPpq)
                                    {
                                        isLoopWrap = true;
                                    }
                                }
                                else if (bpm > 1.0)
                                {
                                    const double       smpPerPpq = sampleRate * 60.0 / bpm;
                                    const std::int64_t loopStart = static_cast<std::int64_t> (std::llround (loopPts->ppqStart * smpPerPpq));
                                    const std::int64_t loopEnd   = static_cast<std::int64_t> (std::llround (loopPts->ppqEnd   * smpPerPpq));
                                    const std::int64_t tol       = std::max<std::int64_t> (512, 2 * static_cast<std::int64_t> (lastBlockSamples));
                                    if (std::abs (expectedSmp - loopEnd) <= tol
                                     && std::abs (curSmp - loopStart) <= tol)
                                    {
                                        isLoopWrap = true;
                                    }
                                }
                            }
                        }

                        if (! isLoopWrap)
                            shouldFlush = true;
                    }
                }
            }

            lastPlayheadSample = curSmp;
            lastBlockSamples   = numSamples;
            lastWasPlaying     = isPlaying;
            hasLastPlayhead    = true;
        }

        if (ppqOpt.hasValue())
        {
            lastPpqPos = *ppqOpt;
            hasLastPpq = true;
        }
        else
        {
            hasLastPpq = false;
        }

        return shouldFlush;
    }

private:
    bool         hasLastPlayhead    = false;
    bool         lastWasPlaying     = false;
    std::int64_t lastPlayheadSample = 0;
    int          lastBlockSamples   = 0;
    bool         hasLastPpq         = false;
    double       lastPpqPos         = 0.0;
};

} // namespace complab
