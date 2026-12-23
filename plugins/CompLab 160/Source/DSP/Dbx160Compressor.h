/*
  ==============================================================================

    CompLab 160
    Source/DSP/Dbx160Compressor.h

    Complete stereo/mono 160-series True-RMS VCA compressor engine:
    - Four authentic 160-family models (160 VU [1], 160 VU [2], 160A/X, Modern RMS)
    - Switchable Hard / OverEasy knee, continuous 1:1 .. INF:1 Compression
    - Program-adaptive dbx-208 True-RMS timing & ~120 dB/s linear release
    - Internal dbx detector coupling HPF/LPF + user SC HPF + External SC
    - Peak-linked Stereo / Dual-Mono, Parallel Mix, 64-bit Analog Stage (0 latency)

  ==============================================================================
*/

#pragma once

#include "Dbx160AnalogStage.h"
#include "Dbx160Cell.h"
#include <array>
#include <cmath>

namespace complab::dbx160
{

struct Dbx160Parameters
{
    Dbx160ModelId       model       = Dbx160ModelId::VU_160_1;
    float               thresholdDb = -14.0f; // -40..0 dB
    float               compression = 4.0f;   // 1.0..50.0 (>= 49.5 = INF:1)
    float               outputDb    = 0.0f;   // -24..+24 dB
    bool                overEasy    = true;   // false = Hard, true = OverEasy
    float               scHpfHz     = 20.0f;  // <= 20.5 Hz = Off
    float               mix         = 100.0f; // 0..100 (%)
    complab::StereoMode stereoMode  = complab::StereoMode::Linked;
    bool                bypass      = false;
};

class Dbx160Compressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = Dbx160ModelId::VU_160_1;
        profile        = getDbx160ModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        analogStage.prepare (sampleRate, profile);
        dryWetMixer.prepare (sampleRate, 0.02f);

        updateInternalScFilters();

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        thresholdSmoothed.reset (sampleRate, 0.015);
        thresholdSmoothed.setCurrentAndTargetValue (-14.0f);

        outputGainSmoothed.reset (sampleRate, 0.015);
        outputGainSmoothed.setCurrentAndTargetValue (1.0f);

        reset();
    }

    void reset() noexcept
    {
        sidechainFilter.reset();
        analogStage.reset();
        dryWetMixer.reset();

        scHpZ1.fill (0.0f);
        scLpZ1.fill (0.0f);

        for (auto& cell : cells)
            cell.reset();

        lastThresholdZone = 0;
    }

    /** Returns peak threshold LED zone from the last processed block:
        0 = Off/Silent/Bypass, 1 = Below (Green), 2 = OverEasy Knee (Yellow), 3 = Above (Red). */
    int getLastThresholdZone() const noexcept { return lastThresholdZone; }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const Dbx160Parameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getDbx160ModelProfile (currentModelId);
            analogStage.setProfile (profile);
            updateInternalScFilters();
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setControls (params.compression, params.overEasy);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        thresholdSmoothed.setTargetValue  (std::clamp (params.thresholdDb, -40.0f, 0.0f));
        outputGainSmoothed.setTargetValue (complab::dbx160::Dbx160Compressor::clampOutputGain (params.outputDb));
        dryWetMixer.setMix (params.mix * 0.01f);

        auto* left  = buffer.getWritePointer (0);
        auto* right = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

        const float* extL = nullptr;
        const float* extR = nullptr;
        if (extSidechain != nullptr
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

            for (int i = 0; i < numSamples; ++i)
            {
                const float xL = left[i];
                const float xR = (right != nullptr) ? right[i] : xL;

                inSumSqL += xL * xL;
                inSumSqR += xR * xR;

                (void) thresholdSmoothed.getNextValue();
                (void) outputGainSmoothed.getNextValue();
                (void) dryWetMixer.getNextMixValue();

                (void) cells[0].processPowerSample (0.0f, 0.0f, false);
                if (right != nullptr)
                    (void) cells[1].processPowerSample (0.0f, 0.0f, false);
            }

            const float invN = 1.0f / static_cast<float> (numSamples);
            const float rmsL = complab::fastPowerToDb (inSumSqL * invN);
            const float rmsR = complab::fastPowerToDb (inSumSqR * invN);
            meterData.setInputDb (rmsL, rmsR);
            meterData.setOutputDb (rmsL, rmsR);
            meterData.setGainReductionDb (0.0f);
            lastThresholdZone = 0;
            return;
        }

        const bool isStereo = (right != nullptr);
        const bool isLinked = (! isStereo) || (params.stereoMode == complab::StereoMode::Linked);

        if (analogStage.isActive())
            processLoop<true>  (left, right, extL, extR, numSamples, isStereo, isLinked, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, isLinked, meterData);
    }

private:
    static float clampOutputGain (float outputDb) noexcept
    {
        return complab::dbToGain (std::clamp (outputDb, -24.0f, 24.0f));
    }

    void updateInternalScFilters() noexcept
    {
        hasIntScHpf = (profile.internalScHpfHz > 1.0f);
        if (hasIntScHpf)
        {
            const double fc = std::clamp (static_cast<double> (profile.internalScHpfHz), 2.0, sampleRate * 0.25);
            const double k  = std::tan (static_cast<double> (complab::kPi) * fc / sampleRate);
            scHpB0 = static_cast<float> (1.0 / (1.0 + k));
            scHpB1 = -scHpB0;
            scHpA1 = static_cast<float> ((k - 1.0) / (1.0 + k));
        }
        else
        {
            scHpB0 = 1.0f; scHpB1 = 0.0f; scHpA1 = 0.0f;
            scHpZ1.fill (0.0f);
        }

        hasIntScLpf = (profile.internalScLpfHz > 1000.0f);
        if (hasIntScLpf)
        {
            const double fc = std::clamp (static_cast<double> (profile.internalScLpfHz), 1000.0, sampleRate * 0.45);
            const double k  = std::tan (static_cast<double> (complab::kPi) * fc / sampleRate);
            scLpB0 = static_cast<float> (k / (1.0 + k));
            scLpB1 = scLpB0;
            scLpA1 = static_cast<float> ((k - 1.0) / (1.0 + k));
        }
        else
        {
            scLpB0 = 1.0f; scLpB1 = 0.0f; scLpA1 = 0.0f;
            scLpZ1.fill (0.0f);
        }
    }

    inline float filterDetectorSidechain (int ch, float x) noexcept
    {
        float y = sidechainFilter.processSample (ch, x);
        const size_t idx = (ch == 0) ? 0u : 1u;

        if (hasIntScHpf)
        {
            const float hpOut = scHpB0 * y + scHpZ1[idx];
            scHpZ1[idx] = complab::flushDenormal (scHpB1 * y - scHpA1 * hpOut);
            y = hpOut;
        }

        if (hasIntScLpf)
        {
            const float lpOut = scLpB0 * y + scLpZ1[idx];
            scLpZ1[idx] = complab::flushDenormal (scLpB1 * y - scLpA1 * lpOut);
            y = lpOut;
        }

        return y;
    }

    template <bool UseAnalogStage>
    void processLoop (float* left,
                      float* right,
                      const float* extL,
                      const float* extR,
                      int numSamples,
                      bool isStereo,
                      bool isLinked,
                      complab::MeterData& meterData) noexcept
    {
        float inSumSqL  = 0.0f;
        float inSumSqR  = 0.0f;
        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float maxGrDb   = 0.0f;
        int   peakZone  = 0;

        auto classifyZone = [] (float detDb, float threshDb, float halfKnee, bool isOverEasy) noexcept -> int
        {
            if (detDb <= -80.0f)
                return 0;
            const float overDb = detDb - threshDb;
            if (isOverEasy && halfKnee > 0.5f)
            {
                if (overDb >= halfKnee)
                    return 3;
                if (overDb > -halfKnee)
                    return 2;
                return 1;
            }
            return (overDb > 0.0f) ? 3 : 1;
        };

        auto applyAnalog = [this] (int ch, float x, float grDb) noexcept -> float
        {
            if constexpr (UseAnalogStage)
                return analogStage.processSample (ch, x, grDb);
            else
                return x;
        };

        if (isStereo && isLinked)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                const float dryR = right[i];

                inSumSqL += dryL * dryL;
                inSumSqR += dryR * dryR;

                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float outGain     = outputGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scL     = filterDetectorSidechain (0, (extL != nullptr) ? extL[i] : dryL);
                const float scR     = filterDetectorSidechain (1, (extR != nullptr) ? extR[i] : dryR);
                // Peak-linked stereo RMS (matching both Waves dbx-160 and NI VC 160)
                const float scPower = std::max (scL * scL, scR * scR);

                const float gain = cells[0].processPowerSample (scPower, thresholdDb, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb  = std::max (maxGrDb, grDb);
                peakZone = std::max (peakZone, classifyZone (cells[0].getLastDetectorDb(), thresholdDb,
                                                             cells[0].getHalfKneeDb(), cells[0].isOverEasyActive()));

                const float stageGain = gain * outGain;
                const float wetL      = applyAnalog (0, dryL * stageGain, grDb);
                const float wetR      = applyAnalog (1, dryR * stageGain, grDb);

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
                const float dryL = left[i];
                const float dryR = right[i];

                inSumSqL += dryL * dryL;
                inSumSqR += dryR * dryR;

                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float outGain     = outputGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scL = filterDetectorSidechain (0, (extL != nullptr) ? extL[i] : dryL);
                const float scR = filterDetectorSidechain (1, (extR != nullptr) ? extR[i] : dryR);

                const float gainL = cells[0].processPowerSample (scL * scL, thresholdDb, true);
                const float gainR = cells[1].processPowerSample (scR * scR, thresholdDb, true);
                const float grL   = cells[0].getCurrentGainReductionDb();
                const float grR   = cells[1].getCurrentGainReductionDb();

                maxGrDb = std::max (maxGrDb, std::max (grL, grR));
                const float peakDetDb = std::max (cells[0].getLastDetectorDb(), cells[1].getLastDetectorDb());
                peakZone = std::max (peakZone, classifyZone (peakDetDb, thresholdDb,
                                                             cells[0].getHalfKneeDb(), cells[0].isOverEasyActive()));

                const float wetL = applyAnalog (0, dryL * gainL * outGain, grL);
                const float wetR = applyAnalog (1, dryR * gainR * outGain, grR);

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
                const float dryL = left[i];
                inSumSqL += dryL * dryL;

                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float outGain     = outputGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scL  = filterDetectorSidechain (0, (extL != nullptr) ? extL[i] : dryL);
                const float gain = cells[0].processPowerSample (scL * scL, thresholdDb, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb  = std::max (maxGrDb, grDb);
                peakZone = std::max (peakZone, classifyZone (cells[0].getLastDetectorDb(), thresholdDb,
                                                             cells[0].getHalfKneeDb(), cells[0].isOverEasyActive()));

                const float wetL = applyAnalog (0, dryL * gain * outGain, grDb);
                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix);
                left[i]  = outL;
                outSumSqL += outL * outL;
            }
            inSumSqR  = inSumSqL;
            outSumSqR = outSumSqL;
        }

        const float invN = 1.0f / static_cast<float> (numSamples);
        meterData.setInputDb  (complab::fastPowerToDb (inSumSqL * invN),
                               complab::fastPowerToDb (inSumSqR * invN));
        meterData.setOutputDb (complab::fastPowerToDb (outSumSqL * invN),
                               complab::fastPowerToDb (outSumSqR * invN));
        meterData.setGainReductionDb (maxGrDb);
        lastThresholdZone = peakZone;
    }

    double             sampleRate     = 44100.0;
    Dbx160ModelId      currentModelId = Dbx160ModelId::VU_160_1;
    Dbx160ModelProfile profile;
    int                lastThresholdZone = 0;

    complab::SidechainFilter sidechainFilter;
    Dbx160AnalogStage        analogStage;
    complab::DryWetMixer     dryWetMixer;

    bool  hasIntScHpf = false;
    bool  hasIntScLpf = false;
    float scHpB0 = 1.0f, scHpB1 = 0.0f, scHpA1 = 0.0f;
    float scLpB0 = 1.0f, scLpB1 = 0.0f, scLpA1 = 0.0f;
    std::array<float, 2> scHpZ1 { 0.0f, 0.0f };
    std::array<float, 2> scLpZ1 { 0.0f, 0.0f };

    std::array<Dbx160Cell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         thresholdSmoothed  { -14.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGainSmoothed { 1.0f };
};

} // namespace complab::dbx160
