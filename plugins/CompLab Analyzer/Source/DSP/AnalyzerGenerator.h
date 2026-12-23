/*
  ==============================================================================

    CompLab Analyzer
    Source/DSP/AnalyzerGenerator.h

    Sample-accurate 64-bit-phase test-signal generator for all 5 measurement modes:
      - Transfer  : Sync pilot (-32 dBFS) + 25-step 1 kHz level ramp (-48..0 dBFS)
      - Envelope  : 2 kHz step-burst (-30 -> -6/-12 -> -30 dBFS) & Short/Long Memory
      - Harmonics : Pure 64-bit sine (50 / 100 / 1k / 5k / 10k Hz)
      - Sidechain : Sync pilot (-32 dBFS) + 32-step log frequency sweep (25 Hz..18 kHz)
      - Linear    : Periodic low-level Dirac impulse (-18 dBFS) for mag/phase/latency

  ==============================================================================
*/

#pragma once

#include "AnalyzerSharedBus.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace complab::analyzer
{

struct SweepTiming
{
    int silencePreSmp  = 5760;
    int pilotSmp       = 2880;
    int silencePostSmp = 5760;
    int stepSmp        = 2880;
    int fadeSmp        = 192;
    int numSteps       = 25;
    int totalCycleSmp  = 86400;

    static SweepTiming makeTransfer (double sr, bool slowPrecise) noexcept
    {
        SweepTiming t;
        // Generous recovery pause before pilot so slow Vari-Mu / Opto compressors settle cleanly to 0 dB GR
        t.silencePreSmp  = std::max (64, static_cast<int> (std::lround (sr * (slowPrecise ? 2.000 : 0.500))));
        t.pilotSmp       = std::max (64, static_cast<int> (std::lround (sr * 0.060)));
        t.silencePostSmp = std::max (64, static_cast<int> (std::lround (sr * 0.120)));
        t.stepSmp        = std::max (128, static_cast<int> (std::lround (sr * (slowPrecise ? 0.140 : 0.056))));
        t.fadeSmp        = std::max (16, static_cast<int> (std::lround (sr * 0.004)));
        t.numSteps       = kTransferSteps;
        t.totalCycleSmp  = t.silencePreSmp + t.pilotSmp + t.silencePostSmp + t.stepSmp * t.numSteps;
        return t;
    }

    static SweepTiming makeSidechain (double sr) noexcept
    {
        SweepTiming t;
        t.silencePreSmp  = std::max (64, static_cast<int> (std::lround (sr * 0.140)));
        t.pilotSmp       = std::max (64, static_cast<int> (std::lround (sr * 0.060)));
        t.silencePostSmp = std::max (64, static_cast<int> (std::lround (sr * 0.120)));
        t.stepSmp        = std::max (128, static_cast<int> (std::lround (sr * 0.072)));
        t.fadeSmp        = std::max (16, static_cast<int> (std::lround (sr * 0.004)));
        t.numSteps       = kSidechainSteps;
        t.totalCycleSmp  = t.silencePreSmp + t.pilotSmp + t.silencePostSmp + t.stepSmp * t.numSteps;
        return t;
    }
};

struct EnvelopeTiming
{
    int preRollSmp    = 12000;
    int burstSmp      = 12000;
    int releaseSmp    = 43200;
    int fadeSmp       = 24; // ~0.5 ms anti-click transition
    int totalCycleSmp = 67200;

    static EnvelopeTiming make (double sr, bool memoryMode, bool isLongCycle) noexcept
    {
        EnvelopeTiming t;
        t.preRollSmp = std::max (256, static_cast<int> (std::lround (sr * 0.250)));
        t.fadeSmp    = std::max (4,   static_cast<int> (std::lround (sr * 0.0004))); // 0.4 ms crisp step
        if (! memoryMode)
        {
            t.burstSmp   = std::max (256, static_cast<int> (std::lround (sr * 0.250)));
            t.releaseSmp = std::max (512, static_cast<int> (std::lround (sr * 0.900)));
        }
        else if (! isLongCycle)
        {
            t.burstSmp   = std::max (128, static_cast<int> (std::lround (sr * 0.040))); // 40 ms short burst
            t.releaseSmp = std::max (512, static_cast<int> (std::lround (sr * 1.250)));
        }
        else
        {
            t.burstSmp   = std::max (512, static_cast<int> (std::lround (sr * 1.000))); // 1000 ms long burst
            t.releaseSmp = std::max (512, static_cast<int> (std::lround (sr * 1.250)));
        }
        t.totalCycleSmp = t.preRollSmp + t.burstSmp + t.releaseSmp;
        return t;
    }
};

class AnalyzerGenerator
{
public:
    static constexpr float kPilotDb     = -32.0f; // Triggers cleanly over silence without causing GR
    static constexpr float kPilotFreqHz = 4000.0f;
    static constexpr float kEnvBaseDb   = -30.0f;
    static constexpr float kEnvFreqHz   = 2000.0f;
    static constexpr float kStereoProbeFreqHz = 1000.0f;
    static constexpr float kImdLowFreqHz      = 60.0f;
    static constexpr float kImdHighFreqHz     = 7000.0f;
    static constexpr float kLinearImpDb = -18.0f;
    static constexpr int   kLinearPeriodSmp = 16384;

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 48000.0;
        reset();
    }

    void reset() noexcept
    {
        phase        = 0.0;
        phase2       = 0.0;
        cyclePos     = 0;
        memLongPhase = false;
        sampleClock  = 0;
        lastEpoch    = 0;
    }

    void process (juce::AudioBuffer<float>& buffer, AnalyzerSharedBus& bus) noexcept
    {
        const int numCh      = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();
        if (numCh <= 0 || numSamples <= 0)
            return;

        const uint32_t epoch = bus.controlEpoch.load (std::memory_order_acquire);
        if (epoch != lastEpoch)
        {
            lastEpoch    = epoch;
            cyclePos     = 0;
            phase        = 0.0;
            phase2       = 0.0;
            memLongPhase = false;
        }

        const auto mode       = static_cast<TestMode> (std::clamp (bus.mode.load (std::memory_order_relaxed),
                                                                   0, static_cast<int> (TestMode::NumModes) - 1));
        const bool trSlow     = bus.transferSlow.load (std::memory_order_relaxed);
        const bool envMem     = bus.envelopeMemory.load (std::memory_order_relaxed);
        const int  envLvlIdx  = std::clamp (bus.envelopeLvlIdx.load (std::memory_order_relaxed), 0, 1);
        const int  harmFIdx   = std::clamp (bus.harmFreqIdx.load (std::memory_order_relaxed),    0, 4);
        const int  harmLIdx   = std::clamp (bus.harmLevelIdx.load (std::memory_order_relaxed),   0, 5);
        const bool harmImd    = bus.harmImdMode.load (std::memory_order_relaxed);
        const int  scLIdx     = std::clamp (bus.scLevelIdx.load (std::memory_order_relaxed),     0, 2);
        const int  stLIdx     = std::clamp (bus.stereoLvlIdx.load (std::memory_order_relaxed),   0, 1);

        bus.genBlockStartSample.store (sampleClock, std::memory_order_relaxed);

        auto* left  = buffer.getWritePointer (0);
        auto* right = (numCh > 1) ? buffer.getWritePointer (1) : nullptr;

        const double twoPiOverSr = 2.0 * juce::MathConstants<double>::pi / sampleRate;
        const float  pilotAmp    = std::pow (10.0f, kPilotDb * 0.05f);

        if (mode == TestMode::Transfer)
        {
            const auto t = SweepTiming::makeTransfer (sampleRate, trSlow);
            const int pilotStart = t.silencePreSmp;
            const int pilotEnd   = pilotStart + t.pilotSmp;
            const int sweepStart = pilotEnd + t.silencePostSmp;

            for (int i = 0; i < numSamples; ++i)
            {
                float s = 0.0f;
                if (cyclePos >= pilotStart && cyclePos < pilotEnd)
                {
                    const int pOff = cyclePos - pilotStart;
                    const float env = computeFade (pOff, t.pilotSmp, t.fadeSmp);
                    s = pilotAmp * env * static_cast<float> (std::sin (phase));
                    phase += twoPiOverSr * static_cast<double> (kPilotFreqHz);
                }
                else if (cyclePos >= sweepStart)
                {
                    const int rel  = cyclePos - sweepStart;
                    const int step = rel / t.stepSmp;
                    const int sOff = rel - step * t.stepSmp;
                    if (step >= 0 && step < t.numSteps)
                    {
                        const float db  = kTransferMinDb + static_cast<float> (step) * kTransferStepDb;
                        const float amp = std::pow (10.0f, db * 0.05f);
                        const float env = computeFade (sOff, t.stepSmp, t.fadeSmp);
                        s = amp * env * static_cast<float> (std::sin (phase));
                        phase += twoPiOverSr * 1000.0;
                    }
                }

                if (phase >= 2.0 * juce::MathConstants<double>::pi)
                    phase -= 2.0 * juce::MathConstants<double>::pi;

                left[i] = s;
                if (right != nullptr) right[i] = s;

                if (++cyclePos >= t.totalCycleSmp)
                    cyclePos = 0;
                ++sampleClock;
            }
        }
        else if (mode == TestMode::Envelope)
        {
            const float baseAmp  = std::pow (10.0f, kEnvBaseDb * 0.05f);
            const float burstAmp = std::pow (10.0f, kEnvelopeBurstLevelsDb[static_cast<size_t> (envLvlIdx)] * 0.05f);
            const double phInc   = twoPiOverSr * static_cast<double> (kEnvFreqHz);

            for (int i = 0; i < numSamples; ++i)
            {
                const auto t = EnvelopeTiming::make (sampleRate, envMem, memLongPhase);
                const int bStart = t.preRollSmp;
                const int bEnd   = bStart + t.burstSmp;

                float amp = baseAmp;
                if (cyclePos >= bStart && cyclePos < bEnd)
                {
                    const int off = cyclePos - bStart;
                    if (off < t.fadeSmp)
                    {
                        const float a = static_cast<float> (off) / static_cast<float> (t.fadeSmp);
                        amp = baseAmp + a * (burstAmp - baseAmp);
                    }
                    else
                        amp = burstAmp;
                }
                else if (cyclePos >= bEnd && cyclePos < bEnd + t.fadeSmp)
                {
                    const float a = static_cast<float> (cyclePos - bEnd) / static_cast<float> (t.fadeSmp);
                    amp = burstAmp + a * (baseAmp - burstAmp);
                }

                const float s = amp * static_cast<float> (std::sin (phase));
                phase += phInc;
                if (phase >= 2.0 * juce::MathConstants<double>::pi)
                    phase -= 2.0 * juce::MathConstants<double>::pi;

                left[i] = s;
                if (right != nullptr) right[i] = s;

                if (++cyclePos >= t.totalCycleSmp)
                {
                    cyclePos = 0;
                    if (envMem)
                        memLongPhase = ! memLongPhase;
                }
                ++sampleClock;
            }
        }
        else if (mode == TestMode::Harmonics)
        {
            const float amp = std::pow (10.0f, kHarmonicLevelsDb[static_cast<size_t> (harmLIdx)] * 0.05f);
            if (harmImd)
            {
                // SMPTE 4:1 Two-Tone IMD: 60 Hz (0.8 * peak) + 7000 Hz (0.2 * peak)
                const double incLo = twoPiOverSr * static_cast<double> (kImdLowFreqHz);
                const double incHi = twoPiOverSr * static_cast<double> (kImdHighFreqHz);
                const float  ampLo = 0.8f * amp;
                const float  ampHi = 0.2f * amp;

                for (int i = 0; i < numSamples; ++i)
                {
                    const float s = ampLo * static_cast<float> (std::sin (phase))
                                  + ampHi * static_cast<float> (std::sin (phase2));
                    phase  += incLo;
                    phase2 += incHi;
                    if (phase  >= 2.0 * juce::MathConstants<double>::pi) phase  -= 2.0 * juce::MathConstants<double>::pi;
                    if (phase2 >= 2.0 * juce::MathConstants<double>::pi) phase2 -= 2.0 * juce::MathConstants<double>::pi;

                    left[i] = s;
                    if (right != nullptr) right[i] = s;
                    ++sampleClock;
                }
            }
            else
            {
                const double freqHz = static_cast<double> (kHarmonicFreqsHz[static_cast<size_t> (harmFIdx)]);
                const double phInc  = twoPiOverSr * freqHz;

                for (int i = 0; i < numSamples; ++i)
                {
                    const float s = amp * static_cast<float> (std::sin (phase));
                    phase += phInc;
                    if (phase >= 2.0 * juce::MathConstants<double>::pi)
                        phase -= 2.0 * juce::MathConstants<double>::pi;

                    left[i] = s;
                    if (right != nullptr) right[i] = s;
                    ++sampleClock;
                }
            }
        }
        else if (mode == TestMode::Sidechain)
        {
            const auto t = SweepTiming::makeSidechain (sampleRate);
            const int pilotStart = t.silencePreSmp;
            const int pilotEnd   = pilotStart + t.pilotSmp;
            const int sweepStart = pilotEnd + t.silencePostSmp;
            const float scAmp    = std::pow (10.0f, kSidechainLevelsDb[static_cast<size_t> (scLIdx)] * 0.05f);

            for (int i = 0; i < numSamples; ++i)
            {
                float s = 0.0f;
                if (cyclePos >= pilotStart && cyclePos < pilotEnd)
                {
                    const int pOff = cyclePos - pilotStart;
                    const float env = computeFade (pOff, t.pilotSmp, t.fadeSmp);
                    s = pilotAmp * env * static_cast<float> (std::sin (phase));
                    phase += twoPiOverSr * static_cast<double> (kPilotFreqHz);
                }
                else if (cyclePos >= sweepStart)
                {
                    const int rel  = cyclePos - sweepStart;
                    const int step = rel / t.stepSmp;
                    const int sOff = rel - step * t.stepSmp;
                    if (step >= 0 && step < t.numSteps)
                    {
                        const float fHz = sidechainStepToFreqHz (step);
                        const float env = computeFade (sOff, t.stepSmp, t.fadeSmp);
                        s = scAmp * env * static_cast<float> (std::sin (phase));
                        phase += twoPiOverSr * static_cast<double> (fHz);
                    }
                }

                if (phase >= 2.0 * juce::MathConstants<double>::pi)
                    phase -= 2.0 * juce::MathConstants<double>::pi;

                left[i] = s;
                if (right != nullptr) right[i] = s;

                if (++cyclePos >= t.totalCycleSmp)
                    cyclePos = 0;
                ++sampleClock;
            }
        }
        else if (mode == TestMode::Linear)
        {
            const float impAmp = std::pow (10.0f, kLinearImpDb * 0.05f);
            for (int i = 0; i < numSamples; ++i)
            {
                float s = 0.0f;
                if (cyclePos == 1024)
                {
                    s = impAmp;
                    bus.genLastImpulseSample.store (sampleClock, std::memory_order_release);
                }

                left[i] = s;
                if (right != nullptr) right[i] = s;

                if (++cyclePos >= kLinearPeriodSmp)
                    cyclePos = 0;
                ++sampleClock;
            }
        }
        else // TestMode::Stereo: L-only burst (2 kHz) + R continuous low-level probe (1 kHz @ -30 dBFS)
        {
            const int preRollSmp = std::max (256, static_cast<int> (std::lround (sampleRate * 0.250)));
            const int burstSmp   = std::max (256, static_cast<int> (std::lround (sampleRate * 0.350)));
            const int releaseSmp = std::max (512, static_cast<int> (std::lround (sampleRate * 0.650)));
            const int fadeSmp    = std::max (4,   static_cast<int> (std::lround (sampleRate * 0.0004)));
            const int totalSmp   = preRollSmp + burstSmp + releaseSmp;
            const int bStart     = preRollSmp;
            const int bEnd       = bStart + burstSmp;

            const float baseAmp  = std::pow (10.0f, kEnvBaseDb * 0.05f);
            const float burstAmp = std::pow (10.0f, kEnvelopeBurstLevelsDb[static_cast<size_t> (stLIdx)] * 0.05f);
            // Same 1 kHz reference frequency on L and R (90 deg quadrature) so transformer EQ never skews L/R balance
            const double inc     = twoPiOverSr * static_cast<double> (kStereoProbeFreqHz);

            for (int i = 0; i < numSamples; ++i)
            {
                float ampL = baseAmp;
                if (cyclePos >= bStart && cyclePos < bEnd)
                {
                    const int off = cyclePos - bStart;
                    if (off < fadeSmp)
                    {
                        const float a = static_cast<float> (off) / static_cast<float> (fadeSmp);
                        ampL = baseAmp + a * (burstAmp - baseAmp);
                    }
                    else
                        ampL = burstAmp;
                }
                else if (cyclePos >= bEnd && cyclePos < bEnd + fadeSmp)
                {
                    const float a = static_cast<float> (cyclePos - bEnd) / static_cast<float> (fadeSmp);
                    ampL = burstAmp + a * (baseAmp - burstAmp);
                }

                const float sL = ampL    * static_cast<float> (std::sin (phase));
                const float sR = baseAmp * static_cast<float> (std::cos (phase));
                phase += inc;
                if (phase >= 2.0 * juce::MathConstants<double>::pi) phase -= 2.0 * juce::MathConstants<double>::pi;

                left[i] = sL;
                if (right != nullptr) right[i] = sR;

                if (++cyclePos >= totalSmp)
                    cyclePos = 0;
                ++sampleClock;
            }
        }

        bus.genHeartbeat.fetch_add (1, std::memory_order_relaxed);
    }

private:
    static float computeFade (int pos, int total, int fadeLen) noexcept
    {
        if (fadeLen <= 0)
            return 1.0f;
        if (pos < fadeLen)
            return static_cast<float> (pos) / static_cast<float> (fadeLen);
        const int rem = total - 1 - pos;
        if (rem < fadeLen)
            return static_cast<float> (std::max (0, rem)) / static_cast<float> (fadeLen);
        return 1.0f;
    }

    double   sampleRate   = 48000.0;
    double   phase        = 0.0;
    double   phase2       = 0.0;
    int      cyclePos     = 0;
    bool     memLongPhase = false;
    int64_t  sampleClock  = 0;
    uint32_t lastEpoch    = 0;
};

} // namespace complab::analyzer
