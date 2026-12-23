/*
  ==============================================================================

    CompLab Analyzer
    Source/DSP/AnalyzerEngine.h

    Self-synchronizing, latency-immune measurement receiver for SLOT A & SLOT B.
    Automatically detects sync pilots, burst edges, and linear impulses at any
    plugin latency (native Linux VST3/LV2, yabridge, oversampling, or STFT).

  ==============================================================================
*/

#pragma once

#include "AnalyzerFft.h"
#include "AnalyzerGenerator.h"
#include "AnalyzerSharedBus.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace complab::analyzer
{

class AnalyzerEngine
{
public:
    static constexpr int kHarmonicFftSize = 16384;
    static constexpr int kLinearFftSize   = 4096;
    static constexpr int kLinearPreSmp    = 256;
    static constexpr int kMaxEnvCapture   = 131072; // ~2.7 s @ 48 kHz (power of 2)
    static constexpr int kStereoRingSize  = 4096;   // > 40 ms @ 96 kHz (power of 2)
    static constexpr int kMaxStereoCap    = 65536;  // ~1.36 s @ 48 kHz

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 48000.0;
        harmFft.prepare (kHarmonicFftSize);
        linFft.prepare  (kLinearFftSize);

        fastEnvCoeff = static_cast<float> (std::exp (-1.0 / (sampleRate * 0.0012))); // 1.2 ms fast RMS
        slowEnvCoeff = static_cast<float> (std::exp (-1.0 / (sampleRate * 0.030)));  // 30 ms baseline

        reset();
    }

    void reset() noexcept
    {
        snapshot       = SlotSnapshot {};
        snapshot.sampleRate = sampleRate;
        lastEpoch      = 0;
        sampleClock    = 0;
        resetModeState();
    }

    void process (const juce::AudioBuffer<float>& buffer,
                  int slotIndex,
                  AnalyzerSharedBus& bus) noexcept
    {
        const int numCh      = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();
        if (numCh <= 0 || numSamples <= 0)
            return;

        const uint32_t epoch = bus.controlEpoch.load (std::memory_order_acquire);
        const auto mode      = static_cast<TestMode> (std::clamp (bus.mode.load (std::memory_order_relaxed),
                                                                  0, static_cast<int> (TestMode::NumModes) - 1));
        if (epoch != lastEpoch || mode != currentMode)
        {
            lastEpoch   = epoch;
            currentMode = mode;
            resetModeState();
        }

        const float* left  = buffer.getReadPointer (0);
        const float* right = (numCh > 1) ? buffer.getReadPointer (1) : nullptr;

        if (mode == TestMode::Transfer)
            processSweepMode (left, right, numSamples, false, bus);
        else if (mode == TestMode::Sidechain)
            processSweepMode (left, right, numSamples, true, bus);
        else if (mode == TestMode::Envelope)
            processEnvelopeMode (left, right, numSamples, bus);
        else if (mode == TestMode::Harmonics)
            processHarmonicsMode (left, right, numSamples, bus);
        else if (mode == TestMode::Linear)
            processLinearMode (left, right, numSamples, bus);
        else
            processStereoMode (left, right, numSamples, bus);

        if (snapshotDirty)
        {
            snapshotDirty       = false;
            snapshot.sampleRate = sampleRate;
            ++snapshot.updateCount;
            if (slotIndex == 1)
                bus.slotB.write (snapshot);
            else
                bus.slotA.write (snapshot);
        }

        if (slotIndex == 1)
            bus.slotBHeartbeat.fetch_add (1, std::memory_order_relaxed);
        else
            bus.slotAHeartbeat.fetch_add (1, std::memory_order_relaxed);
    }

private:
    enum class SweepState { WaitQuiet, WaitPilot, VerifyGap, CaptureSteps };
    enum class EnvState   { WaitBase, CapturingBurst };
    enum class LinState   { WaitQuiet, WaitImpulse, Capturing };

    void resetModeState() noexcept
    {
        fastPower = 0.0f;
        slowPower = 0.0f;

        sweepState      = SweepState::WaitQuiet;
        quietCounter    = 0;
        quietFloorPower = 1.0e-10f;
        sweepPos        = 0;
        stepSumSq.fill (0.0);
        stepCount.fill (0);

        envState        = EnvState::WaitBase;
        envBaseCounter  = 0;
        envBasePower    = 1.0e-6f;
        envRingWrite    = 0;
        envRing.fill (0.0f);
        envCapPos       = 0;
        envCapTarget    = 0;
        envBurstEndPos  = -1;

        harmWritePos    = 0;

        linState        = LinState::WaitQuiet;
        linQuietCounter = 0;
        linRingWrite    = 0;
        linRing.fill (0.0f);
        linCapPos       = 0;
        linPeakSample   = 0;
        linNoiseSumSq   = 0.0;
        linNoiseCount   = 0;

        stState         = EnvState::WaitBase;
        stBaseCounter   = 0;
        stFastPowerL    = 0.0f;
        stFastPowerR    = 0.0f;
        stBasePowerL    = 1.0e-6f;
        stBasePowerR    = 1.0e-6f;
        stRingWrite     = 0;
        stRingL.fill (0.0f);
        stRingR.fill (0.0f);
        stCapPos        = 0;
        stCapTarget     = 0;
        stBurstEndPos   = -1;

        snapshot.syncing = true;
        snapshotDirty    = true;
    }

    static float readMonoSample (const float* left, const float* right, int i) noexcept
    {
        return (right != nullptr) ? (0.5f * (left[i] + right[i])) : left[i];
    }

    static float powerToDb (double pwr) noexcept
    {
        return 10.0f * static_cast<float> (std::log10 (std::max (pwr, 1.0e-12)));
    }

    static float deepPowerToDb (double pwr) noexcept
    {
        return 10.0f * static_cast<float> (std::log10 (std::max (pwr, 1.0e-15)));
    }

    //==========================================================================
    // 1 & 4. TRANSFER (-48..0 dBFS) and SIDECHAIN (25 Hz..18 kHz) Sweep Receiver
    void processSweepMode (const float* left, const float* right, int numSamples,
                           bool isSidechain, AnalyzerSharedBus& bus) noexcept
    {
        const bool trSlow = bus.transferSlow.load (std::memory_order_relaxed);
        const auto t      = isSidechain ? SweepTiming::makeSidechain (sampleRate)
                                        : SweepTiming::makeTransfer (sampleRate, trSlow);

        const int minQuietSmp = std::clamp (t.silencePreSmp / 2, 64, static_cast<int> (std::lround (sampleRate * 0.080)));
        const int gapCheckSmp = t.pilotSmp + (t.silencePostSmp / 2);
        const int sweepStart  = t.pilotSmp + t.silencePostSmp;
        const int sweepEnd    = sweepStart + t.stepSmp * t.numSteps;

        for (int i = 0; i < numSamples; ++i)
        {
            const float x   = readMonoSample (left, right, i);
            const float x2  = x * x;
            fastPower       = fastEnvCoeff * fastPower + (1.0f - fastEnvCoeff) * x2;
            const float rmsDb = powerToDb (fastPower);

            if (sweepState == SweepState::WaitQuiet)
            {
                if (rmsDb < -52.0f)
                {
                    quietFloorPower = 0.99f * quietFloorPower + 0.01f * fastPower;
                    if (++quietCounter >= minQuietSmp)
                        sweepState = SweepState::WaitPilot;
                }
                else
                {
                    quietCounter = 0;
                }
            }
            else if (sweepState == SweepState::WaitPilot)
            {
                const float floorDb = powerToDb (quietFloorPower);
                const float trigDb  = std::max (-50.0f, floorDb + 12.0f);
                if (rmsDb > trigDb)
                {
                    sweepState = SweepState::VerifyGap;
                    sweepPos   = 0;
                }
                else if (rmsDb < -52.0f)
                {
                    quietFloorPower = 0.995f * quietFloorPower + 0.005f * fastPower;
                }
            }
            else if (sweepState == SweepState::VerifyGap)
            {
                ++sweepPos;
                if (sweepPos == gapCheckSmp)
                {
                    const float floorDb = powerToDb (quietFloorPower);
                    if (rmsDb < std::max (-48.0f, floorDb + 8.0f))
                    {
                        sweepState = SweepState::CaptureSteps;
                        stepSumSq.fill (0.0);
                        stepCount.fill (0);
                    }
                    else
                    {
                        // False trigger (e.g. caught mid-sweep) -> wait cleanly for next silence
                        sweepState   = SweepState::WaitQuiet;
                        quietCounter = 0;
                    }
                }
            }
            else // CaptureSteps
            {
                ++sweepPos;
                if (sweepPos >= sweepStart && sweepPos < sweepEnd)
                {
                    const int rel  = sweepPos - sweepStart;
                    const int step = rel / t.stepSmp;
                    const int sOff = rel - step * t.stepSmp;
                    // Measure settled RMS over the last 45% of the step (before end fade)
                    const int mStart = (t.stepSmp * 50) / 100;
                    const int mEnd   = std::max (mStart + 1, t.stepSmp - t.fadeSmp - 4);
                    if (step >= 0 && step < t.numSteps && sOff >= mStart && sOff < mEnd)
                    {
                        stepSumSq[static_cast<size_t> (step)] += static_cast<double> (x2);
                        stepCount[static_cast<size_t> (step)] += 1;
                    }
                }

                if (sweepPos >= sweepEnd)
                {
                    if (isSidechain)
                        finalizeSidechain (bus);
                    else
                        finalizeTransfer();

                    sweepState   = SweepState::WaitQuiet;
                    quietCounter = 0;
                }
            }
            ++sampleClock;
        }
    }

    void finalizeTransfer() noexcept
    {
        auto& tr = snapshot.transfer;
        // RMS of sine is peak/sqrt(2) (-3.0103 dB), add +3.0103 dB to express in sine-peak dBFS matching input!
        constexpr float kRmsToSinePeakDb = 3.01029996f;

        for (int s = 0; s < kTransferSteps; ++s)
        {
            const auto si = static_cast<size_t> (s);
            tr.inDb[si]   = kTransferMinDb + static_cast<float> (s) * kTransferStepDb;
            const int cnt = std::max (1, stepCount[si]);
            tr.outDb[si]  = powerToDb (stepSumSq[si] / static_cast<double> (cnt)) + kRmsToSinePeakDb;
        }

        // Static makeup gain = average (out - in) in linear low-level zone (-44..-38 dBFS, indices 2..5)
        float gainSum = 0.0f;
        for (int s = 2; s <= 5; ++s)
            gainSum += tr.outDb[static_cast<size_t> (s)] - tr.inDb[static_cast<size_t> (s)];
        tr.staticGainDb = gainSum * 0.25f;

        // Index 21 = -6 dBFS, Index 24 = 0 dBFS, Index 15 = -18 dBFS
        const float expectedMinus6 = -6.0f + tr.staticGainDb;
        const float expectedZero   =  0.0f + tr.staticGainDb;
        tr.grAtMinus6Db = std::max (0.0f, expectedMinus6 - tr.outDb[21]);
        tr.grAt0Db      = std::max (0.0f, expectedZero   - tr.outDb[24]);

        const float dOutLow  = std::max (0.1f, tr.outDb[21] - tr.outDb[15]); // in delta = 12 dB
        const float dOutHigh = std::max (0.1f, tr.outDb[24] - tr.outDb[21]); // in delta = 6 dB
        tr.ratioLow          = std::clamp (12.0f / dOutLow,  1.0f, 50.0f);
        tr.ratioHigh         = std::clamp ( 6.0f / dOutHigh, 1.0f, 50.0f);

        tr.valid         = true;
        snapshot.syncing = false;
        snapshotDirty    = true;
    }

    void finalizeSidechain (AnalyzerSharedBus& bus) noexcept
    {
        auto& sc = snapshot.sidechain;
        const int scLIdx = std::clamp (bus.scLevelIdx.load (std::memory_order_relaxed), 0, 2);
        sc.testLevelDb   = kSidechainLevelsDb[static_cast<size_t> (scLIdx)];
        constexpr float kRmsToSinePeakDb = 3.01029996f;

        for (int s = 0; s < kSidechainSteps; ++s)
        {
            const auto si = static_cast<size_t> (s);
            sc.freqHz[si] = sidechainStepToFreqHz (s);
            const int cnt = std::max (1, stepCount[si]);
            sc.outDb[si]  = powerToDb (stepSumSq[si] / static_cast<double> (cnt)) + kRmsToSinePeakDb;
            sc.grDb[si]   = sc.outDb[si] - sc.testLevelDb; // Negative = reduction, positive = makeup boost
        }

        auto sampleAtFreq = [&sc] (float targetHz) noexcept -> float
        {
            for (int s = 0; s < kSidechainSteps - 1; ++s)
            {
                const auto i0 = static_cast<size_t> (s);
                const auto i1 = i0 + 1;
                if (targetHz >= sc.freqHz[i0] && targetHz <= sc.freqHz[i1])
                {
                    const float t = (targetHz - sc.freqHz[i0]) / std::max (1.0f, sc.freqHz[i1] - sc.freqHz[i0]);
                    return sc.grDb[i0] + t * (sc.grDb[i1] - sc.grDb[i0]);
                }
            }
            return sc.grDb[kSidechainSteps / 2];
        };

        sc.gr50Hz  = sampleAtFreq (50.0f);
        sc.gr200Hz = sampleAtFreq (200.0f);
        sc.gr1kHz  = sampleAtFreq (1000.0f);
        sc.gr8kHz  = sampleAtFreq (8000.0f);
        sc.tiltDb  = sc.gr8kHz - sc.gr50Hz; // Negative = more compression in highs (e.g. HPF / Thrust / Emphasis)

        sc.valid         = true;
        snapshot.syncing = false;
        snapshotDirty    = true;
    }

    //==========================================================================
    // 2. ENVELOPE (Attack / Release & Short-vs-Long Memory)
    void processEnvelopeMode (const float* left, const float* right, int numSamples,
                              AnalyzerSharedBus& bus) noexcept
    {
        const bool envMem    = bus.envelopeMemory.load (std::memory_order_relaxed);
        const int  envLvlIdx = std::clamp (bus.envelopeLvlIdx.load (std::memory_order_relaxed), 0, 1);
        const float burstLvl = kEnvelopeBurstLevelsDb[static_cast<size_t> (envLvlIdx)];

        const int preTrigSmp  = std::max (64, static_cast<int> (std::lround (sampleRate * 0.030))); // 30 ms pre-trigger
        const int lookbackSmp = std::max (32, static_cast<int> (std::lround (sampleRate * 0.010))); // 10 ms edge lookback
        const int minBaseSmp  = std::max (256, static_cast<int> (std::lround (sampleRate * 0.120)));
        const int ringMask    = kMaxEnvCapture - 1;
        const float fastA     = static_cast<float> (std::exp (-1.0 / (sampleRate * 0.00055)));

        for (int i = 0; i < numSamples; ++i)
        {
            const float x  = readMonoSample (left, right, i);
            const float x2 = x * x;

            // Fast 0.55 ms RMS tracker for crisp sub-millisecond attack visibility
            fastPower = fastA * fastPower + (1.0f - fastA) * x2;
            const float envDb = powerToDb (fastPower) + 3.01029996f;

            envRing[static_cast<size_t> (envRingWrite)] = envDb;
            const float prev10msDb = envRing[static_cast<size_t> ((envRingWrite - lookbackSmp) & ringMask)];
            const float prev25msDb = envRing[static_cast<size_t> ((envRingWrite - (preTrigSmp - 64)) & ringMask)];
            envRingWrite = (envRingWrite + 1) & ringMask;

            if (envState == EnvState::WaitBase)
            {
                if (envDb > -58.0f)
                    ++envBaseCounter;
                else
                    envBaseCounter = 0;

                // Trigger on clean upward jump (> +8 dB within 10 ms) from a stable baseline
                if (envBaseCounter >= minBaseSmp
                 && (envDb - prev10msDb) > 8.0f
                 && std::abs (prev10msDb - prev25msDb) < 2.5f
                 && envDb > -28.0f)
                {
                    envCapPos      = 0;
                    envBurstEndPos = -1;
                    envBurstLvlDb  = burstLvl;
                    envMemoryCap   = envMem;

                    // Copy pre-trigger window from circular ring into capture buffer
                    for (int p = 0; p < preTrigSmp; ++p)
                    {
                        const int rIdx = (envRingWrite - preTrigSmp + p) & ringMask;
                        envCapture[static_cast<size_t> (envCapPos++)] = envRing[static_cast<size_t> (rIdx)];
                    }

                    // Measure exact pre-trigger baseline average over [0 .. preTrigSmp - lookbackSmp]
                    double bSum = 0.0;
                    const int bEnd = std::max (1, preTrigSmp - lookbackSmp);
                    for (int p = 0; p < bEnd; ++p)
                        bSum += envCapture[static_cast<size_t> (p)];
                    envBaselineDb = static_cast<float> (bSum / static_cast<double> (bEnd));

                    const int maxSpanSmp = std::min (kMaxEnvCapture - 16,
                        preTrigSmp + static_cast<int> (std::lround (sampleRate * (envMem ? 2.250 : 1.080))));
                    envCapTarget = maxSpanSmp;
                    envState     = EnvState::CapturingBurst;
                }
            }
            else // CapturingBurst
            {
                if (envCapPos < envCapTarget)
                {
                    envCapture[static_cast<size_t> (envCapPos)] = envDb;

                    // Detect burst end (sharp downward drop > 8 dB after at least 20 ms of burst)
                    const int minBurstEnd = preTrigSmp + static_cast<int> (std::lround (sampleRate * 0.025));
                    if (envBurstEndPos < 0 && envCapPos > minBurstEnd)
                    {
                        const int prevIdx = envCapPos - std::max (8, static_cast<int> (std::lround (sampleRate * 0.003)));
                        if ((envCapture[static_cast<size_t> (prevIdx)] - envDb) > 7.5f)
                        {
                            envBurstEndPos = envCapPos;
                            // Capture fixed release window after burst end
                            const int relTail = static_cast<int> (std::lround (sampleRate * (envMemoryCap ? 1.150 : 0.800)));
                            envCapTarget = std::min (kMaxEnvCapture - 16, envBurstEndPos + relTail);
                        }
                    }

                    ++envCapPos;
                }

                if (envCapPos >= envCapTarget)
                {
                    finalizeEnvelope (preTrigSmp);
                    envState       = EnvState::WaitBase;
                    envBaseCounter = 0;
                }
            }

            ++sampleClock;
        }
    }

    void finalizeEnvelope (int preTrigSmp) noexcept
    {
        auto& ev = snapshot.envelope;
        const int totalSmp = std::max (preTrigSmp + 64, envCapPos);

        // If burst end was never cleanly detected, estimate from timing
        int burstEnd = envBurstEndPos;
        if (burstEnd <= preTrigSmp)
            burstEnd = std::min (totalSmp - 1, preTrigSmp + static_cast<int> (std::lround (sampleRate * 0.250)));

        const float burstDurMs = static_cast<float> (burstEnd - preTrigSmp) * 1000.0f / static_cast<float> (sampleRate);
        const float expectedJumpDb = envBurstLvlDb - AnalyzerGenerator::kEnvBaseDb; // +24 or +18 dB

        // Measure peak overshoot in first 25 ms of burst & steady level in last 25% of burst
        const int peakEnd = std::min (burstEnd, preTrigSmp + static_cast<int> (std::lround (sampleRate * 0.025)));
        float peakBurstDb = -100.0f;
        for (int n = preTrigSmp; n < peakEnd; ++n)
            peakBurstDb = std::max (peakBurstDb, envCapture[static_cast<size_t> (n)]);

        const int stStart = preTrigSmp + ((burstEnd - preTrigSmp) * 70) / 100;
        const int stEnd   = std::max (stStart + 1, burstEnd - static_cast<int> (std::lround (sampleRate * 0.005)));
        double stSum = 0.0;
        int    stCnt = 0;
        for (int n = stStart; n < stEnd; ++n)
        {
            stSum += envCapture[static_cast<size_t> (n)];
            ++stCnt;
        }
        const float steadyBurstDb = (stCnt > 0) ? static_cast<float> (stSum / static_cast<double> (stCnt)) : peakBurstDb;

        const float actualJumpDb = steadyBurstDb - envBaselineDb;
        const float steadyGrDb   = std::max (0.0f, expectedJumpDb - actualJumpDb);
        const float overshootDb  = std::max (0.0f, peakBurstDb - steadyBurstDb);

        // Attack time (63.2% drop from peakBurstDb toward steadyBurstDb)
        float attackMs = 0.0f;
        if (steadyGrDb > 0.4f && overshootDb > 0.35f)
        {
            const float targetAtkDb = steadyBurstDb + 0.368f * overshootDb;
            int peakIdx = preTrigSmp;
            for (int n = preTrigSmp; n < peakEnd; ++n)
                if (envCapture[static_cast<size_t> (n)] >= peakBurstDb - 0.05f) { peakIdx = n; break; }

            int hitIdx = burstEnd;
            for (int n = peakIdx; n < burstEnd; ++n)
            {
                if (envCapture[static_cast<size_t> (n)] <= targetAtkDb)
                {
                    hitIdx = n;
                    break;
                }
            }
            attackMs = static_cast<float> (std::max (0, hitIdx - preTrigSmp)) * 1000.0f / static_cast<float> (sampleRate);
        }

        // Release time (63.2% recovery from dip back toward envBaselineDb)
        const int dipEnd = std::min (totalSmp, burstEnd + static_cast<int> (std::lround (sampleRate * 0.015)));
        float minRelDb = envBaselineDb;
        int   minIdx   = burstEnd;
        for (int n = burstEnd; n < dipEnd; ++n)
        {
            if (envCapture[static_cast<size_t> (n)] < minRelDb)
            {
                minRelDb = envCapture[static_cast<size_t> (n)];
                minIdx   = n;
            }
        }

        float releaseMs = 0.0f;
        const float dipDepth = envBaselineDb - minRelDb;
        if (dipDepth > 0.4f)
        {
            const float targetRelDb = envBaselineDb - 0.368f * dipDepth;
            int hitIdx = totalSmp - 1;
            for (int n = minIdx; n < totalSmp; ++n)
            {
                if (envCapture[static_cast<size_t> (n)] >= targetRelDb)
                {
                    hitIdx = n;
                    break;
                }
            }
            releaseMs = static_cast<float> (std::max (0, hitIdx - minIdx)) * 1000.0f / static_cast<float> (sampleRate);
        }

        ev.memoryMode   = envMemoryCap;
        ev.baselineDb   = envBaselineDb;
        ev.burstLevelDb = envBurstLvlDb;
        ev.preRollMs    = static_cast<float> (preTrigSmp) * 1000.0f / static_cast<float> (sampleRate);
        ev.burstDurMs   = burstDurMs;

        if (! envMemoryCap)
        {
            ev.totalSpanMs   = static_cast<float> (totalSmp) * 1000.0f / static_cast<float> (sampleRate);
            ev.steadyGrDb    = steadyGrDb;
            ev.overshootDb   = overshootDb;
            ev.attackMs      = attackMs;
            ev.releaseMs     = releaseMs;
            ev.hasShortCurve = false;
            ev.hasLongCurve  = false;

            // Downsample capture into kEnvelopePoints (preserving peak overshoot in attack region)
            for (int p = 0; p < kEnvelopePoints; ++p)
            {
                const int i0 = (p * totalSmp) / kEnvelopePoints;
                const int i1 = std::max (i0 + 1, ((p + 1) * totalSmp) / kEnvelopePoints);
                float val = envCapture[static_cast<size_t> (i0)];
                if (i0 >= preTrigSmp && i0 < peakEnd)
                {
                    for (int n = i0; n < i1 && n < totalSmp; ++n)
                        val = std::max (val, envCapture[static_cast<size_t> (n)]);
                }
                else
                {
                    double acc = 0.0;
                    int cnt = 0;
                    for (int n = i0; n < i1 && n < totalSmp; ++n) { acc += envCapture[static_cast<size_t> (n)]; ++cnt; }
                    val = (cnt > 0) ? static_cast<float> (acc / static_cast<double> (cnt)) : val;
                }
                ev.envDb[static_cast<size_t> (p)] = val - envBaselineDb; // Relative to baseline (0 dB = baseline)
            }
        }
        else
        {
            // Memory overlay: align release tail at burstEnd (0 ms .. 1100 ms)
            const int relWindowSmp = std::min (totalSmp - burstEnd,
                                               static_cast<int> (std::lround (sampleRate * 1.100)));
            ev.releaseSpanMs = static_cast<float> (std::max (1, relWindowSmp)) * 1000.0f / static_cast<float> (sampleRate);

            const bool isShort = (burstDurMs < 200.0f);
            auto& dstCurve = isShort ? ev.releaseShortDb : ev.releaseLongDb;

            for (int p = 0; p < kEnvelopePoints; ++p)
            {
                const int i0 = burstEnd + (p * relWindowSmp) / kEnvelopePoints;
                const int i1 = burstEnd + std::max (1, ((p + 1) * relWindowSmp) / kEnvelopePoints);
                double acc = 0.0;
                int cnt = 0;
                for (int n = i0; n < i1 && n < totalSmp; ++n) { acc += envCapture[static_cast<size_t> (n)]; ++cnt; }
                const float avgDb = (cnt > 0) ? static_cast<float> (acc / static_cast<double> (cnt)) : envBaselineDb;
                dstCurve[static_cast<size_t> (p)] = avgDb - envBaselineDb; // 0 dB = fully recovered
            }

            if (isShort)
            {
                ev.hasShortCurve  = true;
                ev.releaseShortMs = releaseMs;
            }
            else
            {
                ev.hasLongCurve  = true;
                ev.releaseLongMs = releaseMs;
                ev.steadyGrDb    = steadyGrDb;
                ev.overshootDb   = overshootDb;
                ev.attackMs      = attackMs;
                ev.releaseMs     = releaseMs;
            }
        }

        ev.valid         = true;
        snapshot.syncing = false;
        snapshotDirty    = true;
    }

    //==========================================================================
    // 3. HARMONICS (16384-pt Blackman-Harris FFT: THD, H2..H5, Aliasing)
    void processHarmonicsMode (const float* left, const float* right, int numSamples,
                               AnalyzerSharedBus& bus) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            harmBuf[static_cast<size_t> (harmWritePos++)] = readMonoSample (left, right, i);
            if (harmWritePos >= kHarmonicFftSize)
            {
                finalizeHarmonics (bus);
                harmWritePos = 0;
            }
            ++sampleClock;
        }
    }

    void finalizeHarmonics (AnalyzerSharedBus& bus) noexcept
    {
        harmFft.forwardReal (harmBuf.data(), fftRe.data(), fftIm.data(), true);

        const int   numBins = harmFft.getNumBins();
        const float binHz   = static_cast<float> (sampleRate) / static_cast<float> (kHarmonicFftSize);
        const float scale   = harmFft.getBhMagScale();
        const float scaleSq = scale * scale;

        const int  fIdx    = std::clamp (bus.harmFreqIdx.load (std::memory_order_relaxed),  0, 4);
        const int  lIdx    = std::clamp (bus.harmLevelIdx.load (std::memory_order_relaxed), 0, 5);
        const bool imdMode = bus.harmImdMode.load (std::memory_order_relaxed);
        const float targetHz = kHarmonicFreqsHz[static_cast<size_t> (fIdx)];

        // Compute bin powers
        for (int k = 0; k < numBins; ++k)
        {
            const auto ki = static_cast<size_t> (k);
            binPwr[ki] = (fftRe[ki] * fftRe[ki] + fftIm[ki] * fftIm[ki]) * scaleSq;
        }

        auto findPeakBinNear = [&] (float freqHz, int radius) noexcept -> int
        {
            const int expBin = std::clamp (static_cast<int> (std::lround (freqHz / binHz)), 2, numBins - 3);
            int bestBin = expBin;
            float bestP = -1.0f;
            for (int k = std::max (2, expBin - radius); k <= std::min (numBins - 3, expBin + radius); ++k)
            {
                if (binPwr[static_cast<size_t> (k)] > bestP)
                {
                    bestP   = binPwr[static_cast<size_t> (k)];
                    bestBin = k;
                }
            }
            return bestBin;
        };

        auto measureLobePower = [&] (int centerBin) noexcept -> double
        {
            if (centerBin < 3 || centerBin >= numBins - 3)
                return 0.0;
            // Integrate power across the 4-term Blackman-Harris main lobe (+-3 bins)
            // divided by exact Blackman-Harris ENBW (2.00435293) -> 0.001 dB scallop-free accuracy!
            double sum = 0.0;
            for (int k = centerBin - 3; k <= centerBin + 3; ++k)
                sum += static_cast<double> (binPwr[static_cast<size_t> (k)]);
            return sum / 2.00435293;
        };

        auto& hr = snapshot.harmonics;
        hr.imdMode     = imdMode;
        hr.testFreqHz  = imdMode ? AnalyzerGenerator::kImdHighFreqHz : targetHz;
        hr.testLevelDb = kHarmonicLevelsDb[static_cast<size_t> (lIdx)];
        hr.sampleRate  = sampleRate;

        // Estimate unbiased broadband RMS noise floor from non-harmonic bins across 80 Hz..18 kHz
        std::array<float, 64> floorSamples {};
        int floorCount = 0;
        const int bMin = std::max (4, static_cast<int> (std::lround (80.0f / binHz)));
        const int bMax = std::min (numBins - 8, static_cast<int> (std::lround (18000.0f / binHz)));

        if (imdMode)
        {
            const int lowBin  = findPeakBinNear (AnalyzerGenerator::kImdLowFreqHz,  6);
            const int highBin = findPeakBinNear (AnalyzerGenerator::kImdHighFreqHz, 8);
            const double pLow  = std::max (1.0e-12, measureLobePower (lowBin));
            const double pHigh = std::max (1.0e-12, measureLobePower (highBin));
            const float lowDb  = powerToDb (pLow);
            const float highDb = powerToDb (pHigh);

            const float fStep = static_cast<float> (lowBin);
            auto sbPairPower = [&] (int order) noexcept -> double
            {
                const int dBin = static_cast<int> (std::lround (fStep * static_cast<float> (order)));
                return measureLobePower (highBin - dBin) + measureLobePower (highBin + dBin);
            };

            const double pSb1 = sbPairPower (1); // 7 kHz +- 60 Hz
            const double pSb2 = sbPairPower (2); // 7 kHz +- 120 Hz
            const double pSb3 = sbPairPower (3); // 7 kHz +- 180 Hz

            hr.fundFreqHz = static_cast<float> (highBin) * binHz;
            hr.fundDb     = highDb;
            hr.imdLowDb   = lowDb;
            hr.imdHighDb  = highDb;
            hr.imdPercent = static_cast<float> (100.0 * std::sqrt ((pSb1 + pSb2 + pSb3) / pHigh));
            hr.imdSb1Dbc  = std::clamp (powerToDb (0.5 * pSb1) - highDb, -120.0f, 0.0f);
            hr.imdSb2Dbc  = std::clamp (powerToDb (0.5 * pSb2) - highDb, -120.0f, 0.0f);

            // Also measure low-tone H2/H3 for completeness
            hr.h2Dbc = std::clamp (powerToDb (measureLobePower (lowBin * 2)) - lowDb, -120.0f, 0.0f);
            hr.h3Dbc = std::clamp (powerToDb (measureLobePower (lowBin * 3)) - lowDb, -120.0f, 0.0f);
            hr.h4Dbc = hr.h5Dbc = hr.h6Dbc = hr.h7Dbc = hr.h8Dbc = hr.h9Dbc = -120.0f;
            hr.harmDbc.fill (-120.0f);
            hr.harmDbc[0] = hr.h2Dbc;
            hr.harmDbc[1] = hr.h3Dbc;
            hr.thdPercent = hr.imdPercent;

            for (int s = 0; s < 64 && bMax > bMin; ++s)
            {
                const int k = bMin + ((bMax - bMin) * s) / 63;
                const bool nearHigh = std::abs (k - highBin) < (lowBin * 5 + 10);
                const bool nearLow  = k < (lowBin * 6 + 10);
                if (! nearHigh && ! nearLow)
                    floorSamples[static_cast<size_t> (floorCount++)] = binPwr[static_cast<size_t> (k)];
            }
        }
        else
        {
            const int    fundBin      = findPeakBinNear (targetHz, 8);
            const double pFund        = std::max (1.0e-12, measureLobePower (fundBin));
            const float  fundDb       = powerToDb (pFund);
            // Parabolic sub-bin refinement around fundBin (avoids integer rounding drift
            // of 4..7 bins at H12..H20 where 1000 Hz / 2.93 Hz = 341.333 bins!).
            double exactFundBin = static_cast<double> (fundBin);
            if (fundBin > 2 && fundBin < numBins - 3)
            {
                const double yL = std::log (std::max (1.0e-18, static_cast<double> (binPwr[static_cast<size_t> (fundBin - 1)])));
                const double yC = std::log (std::max (1.0e-18, static_cast<double> (binPwr[static_cast<size_t> (fundBin)])));
                const double yR = std::log (std::max (1.0e-18, static_cast<double> (binPwr[static_cast<size_t> (fundBin + 1)])));
                const double denom = (yL - 2.0 * yC + yR);
                if (std::abs (denom) > 1.0e-12)
                    exactFundBin += std::clamp (0.5 * (yL - yR) / denom, -0.5, 0.5);
            }

            double harmPowerSum = 0.0;
            hr.harmDbc.fill (-120.0f);
            for (int h = 2; h <= 20; ++h)
            {
                const int hBin = static_cast<int> (std::lround (exactFundBin * static_cast<double> (h)));
                if (hBin >= numBins - 4)
                    break;
                const double ph = measureLobePower (hBin);
                harmPowerSum += ph;
                hr.harmDbc[static_cast<size_t> (h - 2)] = std::clamp (deepPowerToDb (ph) - fundDb, -120.0f, 0.0f);
            }

            hr.fundFreqHz = static_cast<float> (exactFundBin * static_cast<double> (binHz));
            hr.fundDb     = fundDb;
            hr.thdPercent = static_cast<float> (100.0 * std::sqrt (harmPowerSum / pFund));
            hr.h2Dbc      = hr.harmDbc[0];
            hr.h3Dbc      = hr.harmDbc[1];
            hr.h4Dbc      = hr.harmDbc[2];
            hr.h5Dbc      = hr.harmDbc[3];
            hr.h6Dbc      = hr.harmDbc[4];
            hr.h7Dbc      = hr.harmDbc[5];
            hr.h8Dbc      = hr.harmDbc[6];
            hr.h9Dbc      = hr.harmDbc[7];

            for (int s = 0; s < 64 && bMax > bMin; ++s)
            {
                const int k = bMin + ((bMax - bMin) * s) / 63;
                bool isHarm = false;
                for (int h = 1; h <= 21; ++h)
                {
                    const int hCenter = static_cast<int> (std::lround (exactFundBin * static_cast<double> (h)));
                    if (std::abs (k - hCenter) <= 8)
                    {
                        isHarm = true;
                        break;
                    }
                }
                if (! isHarm)
                    floorSamples[static_cast<size_t> (floorCount++)] = binPwr[static_cast<size_t> (k)];
            }

            // Full-band non-harmonic spur / hum / sub-bass quantization scan (20 Hz..18 kHz)
            // Use +-14 bins around f0 (h=1) so the 4-term Blackman-Harris main-lobe skirt
            // does not false-trigger SpurPeak, and +-8 bins around H2..H21.
            const int b20 = std::max (3, static_cast<int> (std::lround (20.0f / binHz)));
            float bestSpurPwr = 0.0f;
            int   bestSpurBin = 0;
            for (int k = b20; k <= bMax; ++k)
            {
                bool isHarm = false;
                for (int h = 1; h <= 21; ++h)
                {
                    const int hCenter = static_cast<int> (std::lround (exactFundBin * static_cast<double> (h)));
                    const int guard   = (h == 1) ? 14 : 8;
                    if (std::abs (k - hCenter) <= guard)
                    {
                        isHarm = true;
                        break;
                    }
                }
                if (! isHarm && binPwr[static_cast<size_t> (k)] > bestSpurPwr)
                {
                    bestSpurPwr = binPwr[static_cast<size_t> (k)];
                    bestSpurBin = k;
                }
            }
            hr.spurPeakDb = std::clamp (deepPowerToDb (bestSpurPwr), -140.0f, 0.0f);
            hr.spurPeakHz = (bestSpurBin > 0) ? (static_cast<float> (bestSpurBin) * binHz) : 0.0f;
        }

        if (imdMode)
        {
            hr.spurPeakDb = -140.0f;
            hr.spurPeakHz = 0.0f;
        }

        if (floorCount > 4)
        {
            const int mid = floorCount / 2;
            std::nth_element (floorSamples.begin(), floorSamples.begin() + mid, floorSamples.begin() + floorCount);
            // Convert median Blackman-Harris bin power to broadband RMS dBFS:
            // N / (4 * ENBW * ln(2)) ~= 2948.22 for N=16384
            const double broadbandPwr = static_cast<double> (floorSamples[static_cast<size_t> (mid)]) * 2948.22;
            hr.noiseFloorDb = std::clamp (deepPowerToDb (broadbandPwr), -135.0f, 0.0f);
        }
        else
        {
            hr.noiseFloorDb = -135.0f;
        }

        // Log-compress spectrum into kHarmonicPoints (max-pooling preserves every sharp spike & alias!)
        for (int i = 0; i < kHarmonicPoints; ++i)
        {
            const float n0 = static_cast<float> (i) / static_cast<float> (kHarmonicPoints - 1);
            const float nL = std::max (0.0f, n0 - 0.5f / static_cast<float> (kHarmonicPoints - 1));
            const float nH = std::min (1.0f, n0 + 0.5f / static_cast<float> (kHarmonicPoints - 1));
            const int bLo  = std::clamp (static_cast<int> (std::floor (logDisplayNormToFreqHz (nL) / binHz)), 1, numBins - 1);
            const int bHi  = std::clamp (static_cast<int> (std::ceil  (logDisplayNormToFreqHz (nH) / binHz)), bLo, numBins - 1);

            float pMax = 0.0f;
            for (int k = bLo; k <= bHi; ++k)
                pMax = std::max (pMax, binPwr[static_cast<size_t> (k)]);

            hr.specDb[static_cast<size_t> (i)] = std::clamp (powerToDb (pMax), -125.0f, 6.0f);
        }

        hr.valid         = true;
        snapshot.syncing = false;
        snapshotDirty    = true;
    }

    //==========================================================================
    // 5. LINEAR (Low-level Impulse Magnitude, Phase & Exact Latency)
    void processLinearMode (const float* left, const float* right, int numSamples,
                            AnalyzerSharedBus& bus) noexcept
    {
        const int ringMask = kLinearFftSize - 1;
        const int minQuiet = 4096;

        for (int i = 0; i < numSamples; ++i)
        {
            const float xL = left[i];
            const float xR = (right != nullptr) ? right[i] : xL;
            const float x  = 0.5f * (xL + xR);
            const double stereoPwr = 0.5 * (static_cast<double> (xL) * static_cast<double> (xL)
                                          + static_cast<double> (xR) * static_cast<double> (xR));
            linRing[static_cast<size_t> (linRingWrite)] = x;
            linRingWrite = (linRingWrite + 1) & ringMask;

            if (linState == LinState::WaitQuiet)
            {
                if (std::abs (x) < 0.004f)
                {
                    ++linQuietCounter;
                    if (linQuietCounter > 1024)
                    {
                        linNoiseSumSq += stereoPwr;
                        ++linNoiseCount;
                    }
                    if (linQuietCounter >= minQuiet)
                        linState = LinState::WaitImpulse;
                }
                else
                {
                    linQuietCounter = 0;
                    linNoiseSumSq   = 0.0;
                    linNoiseCount   = 0;
                }
            }
            else if (linState == LinState::WaitImpulse)
            {
                if (std::abs (x) > 0.015f)
                {
                    // Copy kLinearPreSmp samples before impulse peak for clean linear-phase capture
                    linCapPos     = 0;
                    linPeakSample = sampleClock;
                    for (int p = 0; p < kLinearPreSmp; ++p)
                    {
                        const int rIdx = (linRingWrite - kLinearPreSmp + p) & ringMask;
                        linCapture[static_cast<size_t> (linCapPos++)] = linRing[static_cast<size_t> (rIdx)];
                    }
                    linState = LinState::Capturing;
                }
                else
                {
                    linNoiseSumSq += stereoPwr;
                    ++linNoiseCount;
                }
            }
            else // Capturing
            {
                linCapture[static_cast<size_t> (linCapPos++)] = x;
                if (linCapPos >= kLinearFftSize)
                {
                    finalizeLinear (bus);
                    linState        = LinState::WaitQuiet;
                    linQuietCounter = 0;
                    linNoiseSumSq   = 0.0;
                    linNoiseCount   = 0;
                }
            }
            ++sampleClock;
        }
    }

    void finalizeLinear (AnalyzerSharedBus& bus) noexcept
    {
        // Locate exact peak sample inside captured buffer to remove pure integer-sample delay from phase
        int peakIdx = kLinearPreSmp;
        float peakAbs = 0.0f;
        for (int n = 0; n < std::min (kLinearFftSize, kLinearPreSmp * 3); ++n)
        {
            const float a = std::abs (linCapture[static_cast<size_t> (n)]);
            if (a > peakAbs)
            {
                peakAbs = a;
                peakIdx = n;
            }
        }

        // Apply gentle half-Hann tail fade on the last 256 samples to avoid truncation ripple
        for (int n = kLinearFftSize - 256; n < kLinearFftSize; ++n)
        {
            const float t = static_cast<float> (kLinearFftSize - 1 - n) / 256.0f;
            const float w = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * t));
            linCapture[static_cast<size_t> (n)] *= w;
        }

        linFft.forwardReal (linCapture.data(), fftRe.data(), fftIm.data(), false);

        const int   numBins   = linFft.getNumBins();
        const float binHz     = static_cast<float> (sampleRate) / static_cast<float> (kLinearFftSize);
        const float impRefAmp = std::pow (10.0f, AnalyzerGenerator::kLinearImpDb * 0.05f);
        const float invRefSq  = 1.0f / std::max (1.0e-12f, impRefAmp * impRefAmp);

        // Normalize magnitude relative to 1 kHz (0.0 dB) so response deviation is crystal clear
        const int bin1k = std::clamp (static_cast<int> (std::lround (1000.0f / binHz)), 1, numBins - 1);
        const float p1k = (fftRe[static_cast<size_t> (bin1k)] * fftRe[static_cast<size_t> (bin1k)]
                         + fftIm[static_cast<size_t> (bin1k)] * fftIm[static_cast<size_t> (bin1k)]) * invRefSq;
        const float ref1kDb = powerToDb (p1k);

        auto& lr = snapshot.linear;
        float maxDev = 0.0f;

        for (int i = 0; i < kLinearPoints; ++i)
        {
            const float norm  = static_cast<float> (i) / static_cast<float> (kLinearPoints - 1);
            const float freq  = logDisplayNormToFreqHz (norm);
            const float exact = std::clamp (freq / binHz, 1.0f, static_cast<float> (numBins - 2));
            const int   k0    = static_cast<int> (std::floor (exact));
            const float frac  = exact - static_cast<float> (k0);

            auto sampleMagPhase = [&] (int k) noexcept -> std::pair<float, float>
            {
                const auto ki  = static_cast<size_t> (k);
                const float re = fftRe[ki];
                const float im = fftIm[ki];
                const float db = powerToDb ((re * re + im * im) * invRefSq) - ref1kDb;

                // Remove integer peakIdx linear delay phase: exp(+j * 2*pi * k * peakIdx / N)
                const float rawPh = std::atan2 (im, re);
                const float shift = 2.0f * juce::MathConstants<float>::pi
                                  * static_cast<float> (k) * static_cast<float> (peakIdx)
                                  / static_cast<float> (kLinearFftSize);
                float ph = rawPh + shift;
                ph = std::fmod (ph + juce::MathConstants<float>::pi, 2.0f * juce::MathConstants<float>::pi);
                if (ph < 0.0f) ph += 2.0f * juce::MathConstants<float>::pi;
                ph -= juce::MathConstants<float>::pi;
                return { db, ph * (180.0f / juce::MathConstants<float>::pi) };
            };

            const auto [db0, ph0] = sampleMagPhase (k0);
            const auto [db1, ph1] = sampleMagPhase (k0 + 1);
            const float magDb = db0 + frac * (db1 - db0);

            // Shortest-arc phase interpolation across +/-180 deg wrap
            float dPh = ph1 - ph0;
            if (dPh >  180.0f) dPh -= 360.0f;
            if (dPh < -180.0f) dPh += 360.0f;
            float phDeg = ph0 + frac * dPh;
            if (phDeg >  180.0f) phDeg -= 360.0f;
            if (phDeg < -180.0f) phDeg += 360.0f;

            lr.magDb[static_cast<size_t> (i)]    = std::clamp (magDb, -24.0f, 12.0f);
            lr.phaseDeg[static_cast<size_t> (i)] = phDeg;

            if (freq >= 30.0f && freq <= 18000.0f)
                maxDev = std::max (maxDev, std::abs (magDb));
        }

        auto magAt = [&lr] (float fHz) noexcept -> float
        {
            const int idx = std::clamp (static_cast<int> (std::lround (freqHzToLogDisplayNorm (fHz) * static_cast<float> (kLinearPoints - 1))),
                                        0, kLinearPoints - 1);
            return lr.magDb[static_cast<size_t> (idx)];
        };

        auto phaseAt = [&lr] (float fHz) noexcept -> float
        {
            const int idx = std::clamp (static_cast<int> (std::lround (freqHzToLogDisplayNorm (fHz) * static_cast<float> (kLinearPoints - 1))),
                                        0, kLinearPoints - 1);
            return lr.phaseDeg[static_cast<size_t> (idx)];
        };

        lr.maxDevDb      = maxDev;
        lr.mag30HzDb     = magAt (30.0f);
        lr.mag10kHzDb    = magAt (10000.0f);
        lr.mag18kHzDb    = magAt (18000.0f);
        lr.phase100HzDeg = phaseAt (100.0f);
        lr.phase10kHzDeg = phaseAt (10000.0f);

        if (linNoiseCount > 512)
        {
            const double pNoise = linNoiseSumSq / static_cast<double> (linNoiseCount);
            lr.noiseFloorDb = (pNoise <= 1.0e-14) ? -140.0f
                                                  : std::clamp (static_cast<float> (10.0 * std::log10 (pNoise)), -140.0f, 0.0f);
        }
        else
        {
            lr.noiseFloorDb = -140.0f;
        }

        const int64_t genImp = bus.genLastImpulseSample.load (std::memory_order_acquire);
        const int64_t peakAbsSample = linPeakSample + static_cast<int64_t> (peakIdx - (kLinearPreSmp - 1));
        if (genImp >= 0 && peakAbsSample >= genImp && (peakAbsSample - genImp) < 32768)
            lr.latencySamples = static_cast<int> (peakAbsSample - genImp);
        else
            lr.latencySamples = 0;

        lr.valid         = true;
        snapshot.syncing = false;
        snapshotDirty    = true;
    }

    //==========================================================================
    // 6. STEREO LINK (L-only burst vs R low-level continuous probe)
    void processStereoMode (const float* left, const float* right, int numSamples,
                            AnalyzerSharedBus& bus) noexcept
    {
        const int ringMask    = kStereoRingSize - 1;
        const int preRollSmp  = std::clamp (static_cast<int> (std::lround (sampleRate * 0.030)), 64, kStereoRingSize / 2);
        const int lookbackSmp = std::clamp (static_cast<int> (std::lround (sampleRate * 0.010)), 32, kStereoRingSize / 4);
        const int minBaseSmp  = static_cast<int> (std::lround (sampleRate * 0.140));
        const int stLvlIdx    = std::clamp (bus.stereoLvlIdx.load (std::memory_order_relaxed), 0, 1);

        const float oneMinusFast = 1.0f - fastEnvCoeff;

        for (int i = 0; i < numSamples; ++i)
        {
            const float xL = left[i];
            const float xR = (right != nullptr) ? right[i] : xL;

            stFastPowerL = fastEnvCoeff * stFastPowerL + oneMinusFast * (2.0f * xL * xL);
            stFastPowerR = fastEnvCoeff * stFastPowerR + oneMinusFast * (2.0f * xR * xR);

            const float dbL = powerToDb (stFastPowerL);
            const float dbR = powerToDb (stFastPowerR);

            stRingL[static_cast<size_t> (stRingWrite)] = dbL;
            stRingR[static_cast<size_t> (stRingWrite)] = dbR;
            const int prevIdx   = (stRingWrite - lookbackSmp) & ringMask;
            const float prevDbL = stRingL[static_cast<size_t> (prevIdx)];
            stRingWrite = (stRingWrite + 1) & ringMask;

            if (stState == EnvState::WaitBase)
            {
                if (stFastPowerL > 1.0e-7f)
                {
                    if (stBaseCounter == 0)
                    {
                        stBasePowerL = stFastPowerL;
                        stBasePowerR = stFastPowerR;
                    }
                    else
                    {
                        stBasePowerL = slowEnvCoeff * stBasePowerL + (1.0f - slowEnvCoeff) * stFastPowerL;
                        stBasePowerR = slowEnvCoeff * stBasePowerR + (1.0f - slowEnvCoeff) * stFastPowerR;
                    }

                    const float baseDbL = powerToDb (stBasePowerL);
                    const bool jumped   = (dbL - prevDbL > 8.0f) && (dbL - baseDbL > 7.0f);

                    if (stBaseCounter >= minBaseSmp && jumped)
                    {
                        stBaselineDbL = powerToDb (stBasePowerL);
                        stBaselineDbR = powerToDb (stBasePowerR);
                        stBurstLvlDb  = kEnvelopeBurstLevelsDb[static_cast<size_t> (stLvlIdx)];
                        stBurstEndPos = -1;
                        stCapTarget   = std::min (kMaxStereoCap,
                                                  static_cast<int> (std::lround (sampleRate * 1.000)));
                        stCapPos      = 0;

                        for (int p = 0; p < preRollSmp; ++p)
                        {
                            const int rIdx = (stRingWrite - preRollSmp + p) & ringMask;
                            stCapL[static_cast<size_t> (stCapPos)] = stRingL[static_cast<size_t> (rIdx)];
                            stCapR[static_cast<size_t> (stCapPos)] = stRingR[static_cast<size_t> (rIdx)];
                            ++stCapPos;
                        }
                        stState = EnvState::CapturingBurst;
                    }
                    else
                    {
                        if (std::abs (dbL - prevDbL) < 2.5f)
                            ++stBaseCounter;
                        else if (stBaseCounter < minBaseSmp)
                            stBaseCounter = 0;
                    }
                }
                else
                {
                    stBaseCounter = 0;
                }
            }
            else // CapturingBurst
            {
                if (stCapPos < stCapTarget)
                {
                    stCapL[static_cast<size_t> (stCapPos)] = dbL;
                    stCapR[static_cast<size_t> (stCapPos)] = dbR;
                    ++stCapPos;
                }

                // Detect burst end on L (sharp downward drop after >= 150 ms)
                const int minBurstEnd = preRollSmp + static_cast<int> (std::lround (sampleRate * 0.150));
                if (stBurstEndPos < 0 && stCapPos > minBurstEnd)
                {
                    const int dSmp = std::max (8, static_cast<int> (std::lround (sampleRate * 0.004)));
                    if (stCapPos > dSmp && (stCapL[static_cast<size_t> (stCapPos - 1)]
                                          - stCapL[static_cast<size_t> (stCapPos - 1 - dSmp)]) < -4.0f)
                    {
                        stBurstEndPos = stCapPos - 1 - dSmp / 2;
                    }
                }

                if (stCapPos >= stCapTarget)
                {
                    finalizeStereo (preRollSmp);
                    stState       = EnvState::WaitBase;
                    stBaseCounter = 0;
                }
            }

            ++sampleClock;
        }
    }

    void finalizeStereo (int preRollSmp) noexcept
    {
        const int totalSmp = stCapPos;
        if (totalSmp < preRollSmp + 256)
            return;

        const float stepInDb = stBurstLvlDb - AnalyzerGenerator::kEnvBaseDb; // e.g. +24 dB or +18 dB
        const int fallbackEnd = std::min (totalSmp - 1,
                                          preRollSmp + static_cast<int> (std::lround (sampleRate * 0.350)));
        const int burstEnd = (stBurstEndPos > preRollSmp) ? stBurstEndPos : fallbackEnd;
        const int burstLen = std::max (64, burstEnd - preRollSmp);

        // Steady-state L & R GR during the final 35% of the burst (well after attack settles)
        const int steadyStart = preRollSmp + (burstLen * 65) / 100;
        const int steadyEnd   = std::max (steadyStart + 1, burstEnd - static_cast<int> (std::lround (sampleRate * 0.005)));
        double sumL = 0.0, sumR = 0.0;
        int cnt = 0;
        for (int n = steadyStart; n < steadyEnd && n < totalSmp; ++n)
        {
            sumL += static_cast<double> (stCapL[static_cast<size_t> (n)]);
            sumR += static_cast<double> (stCapR[static_cast<size_t> (n)]);
            ++cnt;
        }
        const float steadyOutL = (cnt > 0) ? static_cast<float> (sumL / static_cast<double> (cnt)) : stBaselineDbL;
        const float steadyOutR = (cnt > 0) ? static_cast<float> (sumR / static_cast<double> (cnt)) : stBaselineDbR;

        const float leftGr  = std::max (0.0f, stepInDb - (steadyOutL - stBaselineDbL));
        const float rightGr = std::max (0.0f, stBaselineDbR - steadyOutR);
        const float linkPct = (leftGr > 0.25f) ? std::clamp ((rightGr / leftGr) * 100.0f, 0.0f, 150.0f) : 0.0f;
        const float shiftDb = leftGr - rightGr;
        const float lrBalDb = stBaselineDbR - stBaselineDbL;

        auto& sr = snapshot.stereo;
        sr.totalSpanMs     = static_cast<float> (totalSmp) * 1000.0f / static_cast<float> (sampleRate);
        sr.preRollMs       = static_cast<float> (preRollSmp) * 1000.0f / static_cast<float> (sampleRate);
        sr.burstDurMs      = static_cast<float> (burstLen) * 1000.0f / static_cast<float> (sampleRate);
        sr.burstLevelDb    = stBurstLvlDb;
        sr.leftSteadyGrDb  = leftGr;
        sr.rightLinkedGrDb = rightGr;
        sr.linkPercent     = linkPct;
        sr.imageShiftDb    = shiftDb;
        sr.lrBalanceDb     = lrBalDb;

        // Build matched 1.2 ms RMS-filtered input step reference so the +/-24 dB burst edges
        // cancel cleanly out of leftGrDb with zero measurement spike at burst start/end.
        const float basePwr  = std::pow (10.0f, AnalyzerGenerator::kEnvBaseDb * 0.1f);
        const float burstPwr = std::pow (10.0f, stBurstLvlDb * 0.1f);
        const float oneMinusFast = 1.0f - fastEnvCoeff;

        // Locate exact sample where L leaves baseline (+1.5 dB) and lock refEnd to exact 350 ms burst length
        int refStart = preRollSmp;
        const int searchLo = std::max (0, preRollSmp - static_cast<int> (std::lround (sampleRate * 0.008)));
        for (int n = searchLo; n <= preRollSmp && n < totalSmp; ++n)
        {
            if (stCapL[static_cast<size_t> (n)] - stBaselineDbL > 1.5f)
            {
                refStart = n;
                break;
            }
        }
        const int exactBurstSmp = std::max (64, static_cast<int> (std::lround (sampleRate * 0.350)));
        const int refEnd        = std::min (totalSmp - 1, refStart + exactBurstSmp);

        float refPwr = basePwr;
        for (int p = 0; p < kStereoPoints; ++p)
        {
            const int i0 = (p * totalSmp) / kStereoPoints;
            const int i1 = std::max (i0 + 1, ((p + 1) * totalSmp) / kStereoPoints);
            double accL = 0.0, accR = 0.0;
            int c = 0;
            for (int n = i0; n < i1 && n < totalSmp; ++n)
            {
                const float targetInPwr = (n >= refStart && n < refEnd) ? burstPwr : basePwr;
                refPwr = fastEnvCoeff * refPwr + oneMinusFast * targetInPwr;
                const float refStepDb = powerToDb (refPwr) - AnalyzerGenerator::kEnvBaseDb;

                const float gL = (stCapL[static_cast<size_t> (n)] - stBaselineDbL) - refStepDb;
                const float gR = stCapR[static_cast<size_t> (n)] - stBaselineDbR;
                accL += static_cast<double> (std::clamp (gL, -24.0f, 1.5f));
                accR += static_cast<double> (std::clamp (gR, -24.0f, 1.5f));
                ++c;
            }
            const float invC = (c > 0) ? (1.0f / static_cast<float> (c)) : 1.0f;
            sr.leftGrDb[static_cast<size_t> (p)]  = static_cast<float> (accL) * invC;
            sr.rightGrDb[static_cast<size_t> (p)] = static_cast<float> (accR) * invC;
        }

        sr.valid         = true;
        snapshot.syncing = false;
        snapshotDirty    = true;
    }

    double      sampleRate  = 48000.0;
    TestMode    currentMode = TestMode::Transfer;
    uint32_t    lastEpoch   = 0;
    int64_t     sampleClock = 0;

    AnalyzerFft harmFft;
    AnalyzerFft linFft;

    float fastEnvCoeff = 0.98f;
    float slowEnvCoeff = 0.999f;
    float fastPower    = 0.0f;
    float slowPower    = 0.0f;

    // Transfer & Sidechain sweep state
    SweepState sweepState      = SweepState::WaitQuiet;
    int        quietCounter    = 0;
    float      quietFloorPower = 1.0e-10f;
    int        sweepPos        = 0;
    std::array<double, kSidechainSteps> stepSumSq {};
    std::array<int,    kSidechainSteps> stepCount {};

    // Envelope state
    EnvState envState        = EnvState::WaitBase;
    int      envBaseCounter  = 0;
    float    envBasePower    = 1.0e-6f;
    float    envBaselineDb   = -30.0f;
    float    envBurstLvlDb   = -6.0f;
    bool     envMemoryCap    = false;
    int      envRingWrite    = 0;
    int      envCapPos       = 0;
    int      envCapTarget    = 0;
    int      envBurstEndPos  = -1;
    std::array<float, kMaxEnvCapture> envRing {};
    std::array<float, kMaxEnvCapture> envCapture {};

    // Harmonics state
    int harmWritePos = 0;
    std::array<float, kHarmonicFftSize> harmBuf {};

    // Linear impulse state
    LinState linState        = LinState::WaitQuiet;
    int      linQuietCounter = 0;
    int      linRingWrite    = 0;
    int      linCapPos       = 0;
    int64_t  linPeakSample   = 0;
    double   linNoiseSumSq   = 0.0;
    int      linNoiseCount   = 0;
    std::array<float, kLinearFftSize> linRing {};
    std::array<float, kLinearFftSize> linCapture {};

    // Stereo link capture state
    EnvState stState       = EnvState::WaitBase;
    int      stBaseCounter = 0;
    float    stFastPowerL  = 0.0f;
    float    stFastPowerR  = 0.0f;
    float    stBasePowerL  = 1.0e-6f;
    float    stBasePowerR  = 1.0e-6f;
    float    stBaselineDbL = -30.0f;
    float    stBaselineDbR = -30.0f;
    float    stBurstLvlDb  = -6.0f;
    int      stRingWrite   = 0;
    int      stCapPos      = 0;
    int      stCapTarget   = 0;
    int      stBurstEndPos = -1;
    std::array<float, kStereoRingSize> stRingL {};
    std::array<float, kStereoRingSize> stRingR {};
    std::array<float, kMaxStereoCap>   stCapL {};
    std::array<float, kMaxStereoCap>   stCapR {};

    // Shared FFT scratch
    std::array<float, AnalyzerFft::kMaxFftSize> fftRe {};
    std::array<float, AnalyzerFft::kMaxFftSize> fftIm {};
    std::array<float, AnalyzerFft::kMaxBins>    binPwr {};

    SlotSnapshot snapshot;
    bool         snapshotDirty = false;
};

} // namespace complab::analyzer
