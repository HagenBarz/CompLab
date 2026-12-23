/*
  ==============================================================================

    CompLab MB 4
    Source/DSP/MultibandCompressor.h

    Complete 4-band phase-aligned stereo/mono multiband compressor engine:
    - Phase-aligned Linkwitz-Riley 4-band crossover (LR2 12 dB / LR4 24 dB)
    - Smooth real-time crossover modulation (16-sample sub-block updates while dragging)
    - Per-band bipolar RANGE (-24..+12 dB) downward compression / upward expansion
    - Per-band SOLO, BYPASS, and EXT (band-split external sidechain key)
    - Peak-linked stereo detection (preserves full GR & stereo image on unilateral bursts)
    - Zero-comb-filter phase-aligned parallel MIX
    - Dedicated 0-latency 64-bit MultibandAnalogStage (Clean / Tube SMC / VCA Console)
    - Lock-free per-band & global metering

  ==============================================================================
*/

#pragma once

#include "MultibandAnalogStage.h"
#include "MultibandCrossover.h"
#include "MultibandCell.h"
#include "MultibandMeterData.h"
#include <array>

namespace complab::mb4
{

struct BandParameters
{
    float thresholdDb = -18.0f; // -48..0 dB
    float ratio       = 3.0f;   // 1.0..20.0
    float attackMs    = 15.0f;  // 0.5..150 ms
    float releaseMs   = 150.0f; // 20..1500 ms
    float rangeDb     = -12.0f; // -24..+12 dB (negative = GR cap, positive = upward expansion)
    float gainDb      = 0.0f;   // -12..+12 dB
    bool  solo        = false;
    bool  bypass      = false;
    bool  extSc       = false;
};

struct MultibandParameters
{
    Mb4ModelId          model      = Mb4ModelId::Clean_Mastering;
    CrossoverSlope      slope      = CrossoverSlope::LR4_24dB;
    float               xover1Hz   = 120.0f;
    float               xover2Hz   = 850.0f;
    float               xover3Hz   = 4200.0f;
    std::array<BandParameters, kNumBands> bands;
    float               mix        = 100.0f; // 0..100 %
    float               outputDb   = 0.0f;   // -18..+18 dB
    complab::StereoMode stereoMode = complab::StereoMode::Linked;
    bool                bypass     = false;
};

class MultibandCompressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = Mb4ModelId::Clean_Mastering;
        profile        = getMb4ModelProfile (currentModelId);

        mainCrossover.prepare (sampleRate);
        scCrossover.prepare   (sampleRate);
        analogStage.prepare   (sampleRate, profile);
        dryWetMixer.prepare   (sampleRate, 0.02f);

        xover1Smoothed.reset (sampleRate, 0.025);
        xover1Smoothed.setCurrentAndTargetValue (120.0f);
        xover2Smoothed.reset (sampleRate, 0.025);
        xover2Smoothed.setCurrentAndTargetValue (850.0f);
        xover3Smoothed.reset (sampleRate, 0.025);
        xover3Smoothed.setCurrentAndTargetValue (4200.0f);

        outputGainSmoothed.reset (sampleRate, 0.015);
        outputGainSmoothed.setCurrentAndTargetValue (1.0f);

        for (int b = 0; b < kNumBands; ++b)
        {
            const auto bi = static_cast<size_t> (b);
            cells[bi][0].prepare (sampleRate, b, profile);
            cells[bi][1].prepare (sampleRate, b, profile);

            threshSmoothed[bi].reset (sampleRate, 0.015);
            threshSmoothed[bi].setCurrentAndTargetValue (-18.0f);

            rangeSmoothed[bi].reset (sampleRate, 0.015);
            rangeSmoothed[bi].setCurrentAndTargetValue (-12.0f);

            bandGainSmoothed[bi].reset (sampleRate, 0.015);
            bandGainSmoothed[bi].setCurrentAndTargetValue (1.0f);
        }

        reset();
    }

    void reset() noexcept
    {
        mainCrossover.reset();
        scCrossover.reset();
        analogStage.reset();
        dryWetMixer.reset();

        for (int b = 0; b < kNumBands; ++b)
        {
            const auto bi = static_cast<size_t> (b);
            cells[bi][0].reset();
            cells[bi][1].reset();
        }
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const MultibandParameters& params,
                  MultibandMeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getMb4ModelProfile (currentModelId);
            analogStage.setProfile (profile);
            for (int b = 0; b < kNumBands; ++b)
            {
                const auto bi = static_cast<size_t> (b);
                cells[bi][0].setProfile (profile);
                cells[bi][1].setProfile (profile);
            }
        }

        // Enforce monotonic crossover targets
        const float targetF1 = std::clamp (params.xover1Hz, 30.0f, 1200.0f);
        const float targetF2 = std::clamp (params.xover2Hz, std::max (80.0f,  targetF1 * 1.25f), 6000.0f);
        const float targetF3 = std::clamp (params.xover3Hz, std::max (250.0f, targetF2 * 1.25f), 16000.0f);

        xover1Smoothed.setTargetValue (targetF1);
        xover2Smoothed.setTargetValue (targetF2);
        xover3Smoothed.setTargetValue (targetF3);

        outputGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.outputDb, -18.0f, 18.0f)));
        dryWetMixer.setMix (params.mix * 0.01f);

        bool anySolo  = false;
        bool anyExtSc = false;
        for (int b = 0; b < kNumBands; ++b)
        {
            const auto bi  = static_cast<size_t> (b);
            const auto& bp = params.bands[bi];
            anySolo  = anySolo  || bp.solo;
            anyExtSc = anyExtSc || bp.extSc;

            cells[bi][0].setControls (bp.ratio, bp.attackMs, bp.releaseMs);
            cells[bi][1].setControls (bp.ratio, bp.attackMs, bp.releaseMs);

            threshSmoothed[bi].setTargetValue   (std::clamp (bp.thresholdDb, -48.0f, 0.0f));
            rangeSmoothed[bi].setTargetValue    (std::clamp (bp.rangeDb, -24.0f, 12.0f));
            bandGainSmoothed[bi].setTargetValue (bp.bypass ? 1.0f : complab::dbToGain (std::clamp (bp.gainDb, -12.0f, 12.0f)));
        }

        auto* left  = buffer.getWritePointer (0);
        auto* right = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

        const float* extL = nullptr;
        const float* extR = nullptr;
        if (anyExtSc && extSidechain != nullptr
         && extSidechain->getNumChannels() > 0
         && extSidechain->getNumSamples() >= numSamples)
        {
            extL = extSidechain->getReadPointer (0);
            extR = (extSidechain->getNumChannels() > 1) ? extSidechain->getReadPointer (1) : extL;
        }

        if (params.bypass)
        {
            float inSumSqL = 0.0f;
            float inSumSqR = 0.0f;
            float peakLin  = 0.0f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float xL = left[i];
                const float xR = (right != nullptr) ? right[i] : xL;

                inSumSqL += xL * xL;
                inSumSqR += xR * xR;
                peakLin   = std::max (peakLin, std::max (std::abs (xL), std::abs (xR)));

                (void) xover1Smoothed.getNextValue();
                (void) xover2Smoothed.getNextValue();
                (void) xover3Smoothed.getNextValue();
                (void) outputGainSmoothed.getNextValue();
                (void) dryWetMixer.getNextMixValue();

                for (int b = 0; b < kNumBands; ++b)
                {
                    const auto bi = static_cast<size_t> (b);
                    (void) threshSmoothed[bi].getNextValue();
                    (void) rangeSmoothed[bi].getNextValue();
                    (void) bandGainSmoothed[bi].getNextValue();
                    (void) cells[bi][0].processPowerSample (0.0f, 0.0f, 0.0f, false);
                    if (right != nullptr)
                        (void) cells[bi][1].processPowerSample (0.0f, 0.0f, 0.0f, false);
                }
            }

            const float invN = 1.0f / static_cast<float> (numSamples);
            const float rmsL = complab::fastPowerToDb (inSumSqL * invN);
            const float rmsR = complab::fastPowerToDb (inSumSqR * invN);
            for (int b = 0; b < kNumBands; ++b)
                meterData.setBandStats (b, 0.0f, -100.0f);
            meterData.setGlobalLevels (rmsL, rmsR, rmsL, rmsR, peakLin);
            return;
        }

        const bool isStereo = (right != nullptr);
        const bool isLinked = (! isStereo) || (params.stereoMode == complab::StereoMode::Linked);

        // If crossover frequencies aren't smoothing, update once for the whole block
        const bool xoverSmoothing = xover1Smoothed.isSmoothing()
                                 || xover2Smoothed.isSmoothing()
                                 || xover3Smoothed.isSmoothing();
        if (! xoverSmoothing)
        {
            const float f1 = xover1Smoothed.getTargetValue();
            const float f2 = xover2Smoothed.getTargetValue();
            const float f3 = xover3Smoothed.getTargetValue();
            mainCrossover.updateFrequencies (f1, f2, f3, params.slope);
            if (extL != nullptr)
                scCrossover.updateFrequencies (f1, f2, f3, params.slope);
        }

        if (analogStage.isActive())
            processLoop<true>  (left, right, extL, extR, numSamples, isStereo, isLinked, anySolo, xoverSmoothing, params, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, isLinked, anySolo, xoverSmoothing, params, meterData);
    }

private:
    template <bool UseAnalogStage>
    void processLoop (float* left,
                      float* right,
                      const float* extL,
                      const float* extR,
                      int numSamples,
                      bool isStereo,
                      bool isLinked,
                      bool anySolo,
                      bool xoverSmoothing,
                      const MultibandParameters& params,
                      MultibandMeterData& meterData) noexcept
    {
        float inSumSqL  = 0.0f;
        float inSumSqR  = 0.0f;
        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float outPeak   = 0.0f;

        std::array<float, kNumBands> bandSumSq {};
        std::array<float, kNumBands> bandMaxGainChange {}; // signed with max abs magnitude

        auto applyAnalog = [this] (int ch, float x, float maxGrDb) noexcept -> float
        {
            if constexpr (UseAnalogStage)
                return analogStage.processSample (ch, x, maxGrDb);
            else
                return x;
        };

        std::array<float, kNumBands> bL {}, bR {}, scBL {}, scBR {};
        std::array<bool, kNumBands>  bandActive {};
        std::array<bool, kNumBands>  bandAudible {};
        std::array<bool, kNumBands>  bandUseExt {};

        for (int b = 0; b < kNumBands; ++b)
        {
            const auto bi   = static_cast<size_t> (b);
            bandActive[bi]  = ! params.bands[bi].bypass;
            bandAudible[bi] = (! anySolo) || params.bands[bi].solo;
            bandUseExt[bi]  = (extL != nullptr) && params.bands[bi].extSc;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            // Smooth crossover modulation every 16 samples only while dragging
            if (xoverSmoothing && ((i & 15) == 0))
            {
                const float f1 = xover1Smoothed.getNextValue();
                const float f2 = xover2Smoothed.getNextValue();
                const float f3 = xover3Smoothed.getNextValue();
                mainCrossover.updateFrequencies (f1, f2, f3, params.slope);
                if (extL != nullptr)
                    scCrossover.updateFrequencies (f1, f2, f3, params.slope);
            }
            else if (xoverSmoothing)
            {
                (void) xover1Smoothed.getNextValue();
                (void) xover2Smoothed.getNextValue();
                (void) xover3Smoothed.getNextValue();
            }

            const float dryL = left[i];
            const float dryR = isStereo ? right[i] : dryL;

            inSumSqL += dryL * dryL;
            inSumSqR += dryR * dryR;

            const float outGain = outputGainSmoothed.getNextValue();
            const float wetMix  = dryWetMixer.getNextMixValue();

            // 1. Phase-aligned 4-band split of main audio
            mainCrossover.processSample (0, dryL, bL);
            if (isStereo)
                mainCrossover.processSample (1, dryR, bR);

            // 2. Matching 4-band split of external sidechain if any band uses EXT
            if (extL != nullptr)
            {
                scCrossover.processSample (0, extL[i], scBL);
                if (isStereo)
                    scCrossover.processSample (1, extR[i], scBR);
            }

            // 3. Per-band dynamics & phase-aligned dry/wet accumulation
            float wetSumL       = 0.0f;
            float wetSumR       = 0.0f;
            float drySumL       = 0.0f;
            float drySumR       = 0.0f;
            float sampleMaxGrDb = 0.0f;

            for (int b = 0; b < kNumBands; ++b)
            {
                const auto bi       = static_cast<size_t> (b);
                const float thrDb   = threshSmoothed[bi].getNextValue();
                const float rngDb   = rangeSmoothed[bi].getNextValue();
                const float bGain   = bandGainSmoothed[bi].getNextValue();
                const bool  active  = bandActive[bi];
                const bool  audible = bandAudible[bi];
                const bool  useExt  = bandUseExt[bi];

                const float sigL = bL[bi];
                const float sigR = isStereo ? bR[bi] : sigL;

                bandSumSq[bi] += 0.5f * (sigL * sigL + sigR * sigR);

                const float detL = useExt ? scBL[bi] : sigL;
                const float detR = useExt ? (isStereo ? scBR[bi] : scBL[bi]) : sigR;

                float gL   = 1.0f;
                float gR   = 1.0f;
                float gcDb = 0.0f;

                if (isStereo && isLinked)
                {
                    // Peak-linked stereo detection preserves full GR on unilateral bursts
                    const float pwr = std::max (detL * detL, detR * detR);
                    gL   = cells[bi][0].processPowerSample (pwr, thrDb, rngDb, active);
                    gR   = gL;
                    gcDb = cells[bi][0].getCurrentGainChangeDb();
                }
                else if (isStereo)
                {
                    gL = cells[bi][0].processPowerSample (detL * detL, thrDb, rngDb, active);
                    gR = cells[bi][1].processPowerSample (detR * detR, thrDb, rngDb, active);
                    const float gcL = cells[bi][0].getCurrentGainChangeDb();
                    const float gcR = cells[bi][1].getCurrentGainChangeDb();
                    gcDb = (std::abs (gcL) >= std::abs (gcR)) ? gcL : gcR;
                }
                else
                {
                    gL   = cells[bi][0].processPowerSample (detL * detL, thrDb, rngDb, active);
                    gR   = gL;
                    gcDb = cells[bi][0].getCurrentGainChangeDb();
                }

                if (gcDb < 0.0f)
                    sampleMaxGrDb = std::max (sampleMaxGrDb, -gcDb);

                if (std::abs (gcDb) > std::abs (bandMaxGainChange[bi]))
                    bandMaxGainChange[bi] = gcDb;

                if (audible)
                {
                    drySumL += sigL;
                    drySumR += sigR;
                    wetSumL += sigL * gL * bGain;
                    wetSumR += sigR * gR * bGain;
                }
            }

            // 4. Dedicated model output stage + zero-comb phase-aligned parallel blend + master output
            const float satL = applyAnalog (0, wetSumL * outGain, sampleMaxGrDb);
            const float outL = complab::DryWetMixer::blend (drySumL * outGain, satL, wetMix);
            left[i] = outL;
            outSumSqL += outL * outL;
            outPeak    = std::max (outPeak, std::abs (outL));

            if (isStereo)
            {
                const float satR = applyAnalog (1, wetSumR * outGain, sampleMaxGrDb);
                const float outR = complab::DryWetMixer::blend (drySumR * outGain, satR, wetMix);
                right[i] = outR;
                outSumSqR += outR * outR;
                outPeak    = std::max (outPeak, std::abs (outR));
            }
            else
            {
                outSumSqR += outL * outL;
            }
        }

        const float invN = 1.0f / static_cast<float> (numSamples);
        for (int b = 0; b < kNumBands; ++b)
        {
            const auto bi = static_cast<size_t> (b);
            meterData.setBandStats (b,
                                    bandMaxGainChange[bi],
                                    complab::fastPowerToDb (bandSumSq[bi] * invN));
        }

        meterData.setGlobalLevels (complab::fastPowerToDb (inSumSqL * invN),
                                   complab::fastPowerToDb (inSumSqR * invN),
                                   complab::fastPowerToDb (outSumSqL * invN),
                                   complab::fastPowerToDb (outSumSqR * invN),
                                   outPeak);
    }

    double          sampleRate     = 44100.0;
    Mb4ModelId      currentModelId = Mb4ModelId::Clean_Mastering;
    Mb4ModelProfile profile;

    MultibandCrossover   mainCrossover;
    MultibandCrossover   scCrossover;
    MultibandAnalogStage analogStage;
    complab::DryWetMixer dryWetMixer;

    std::array<std::array<MultibandCell, 2>, kNumBands> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         xover1Smoothed     { 120.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         xover2Smoothed     { 850.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         xover3Smoothed     { 4200.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGainSmoothed { 1.0f };

    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, kNumBands>         threshSmoothed;
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, kNumBands>         rangeSmoothed;
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>, kNumBands> bandGainSmoothed;
};

} // namespace complab::mb4
