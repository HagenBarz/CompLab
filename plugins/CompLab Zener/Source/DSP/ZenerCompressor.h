/*
  ==============================================================================

    CompLab Zener
    Source/DSP/ZenerCompressor.h

    Complete stereo/mono EMI TG12413 / Chandler Zener Diode-Bridge engine:
    Input -> Peak-Linked Zener Diode Bridge (COMP / LIMIT / THD, Attack, 6-step Recovery)
          -> Output Gain -> 64-bit ZenerAnalogStage (0 latency) -> Parallel Mix -> VU

  ==============================================================================
*/

#pragma once

#include "ZenerAnalogStage.h"
#include "ZenerCell.h"
#include <array>

namespace complab::zener
{

struct ZenerParameters
{
    ZenerModelId        model       = ZenerModelId::TG12413;
    float               inputDb     = 0.0f;  // -12..+24 dB
    float               outputDb    = 0.0f;  // -24..+24 dB
    ZenerMode           mode        = ZenerMode::Comp;
    float               attackMs    = 8.0f;  // 1..50 ms
    int                 recoveryIdx = 2;     // 0..5 -> Recovery 1..6
    float               scHpfHz     = 20.0f; // <= 20.5 Hz = Off
    float               mix         = 100.0f;
    complab::StereoMode stereoMode  = complab::StereoMode::Linked;
    bool                bypass      = false;
};

class ZenerCompressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = ZenerModelId::TG12413;
        profile        = getZenerModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        analogStage.prepare (sampleRate, profile);
        dryWetMixer.prepare (sampleRate, 0.02f);

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        inputGainSmoothed.reset (sampleRate, 0.015);
        inputGainSmoothed.setCurrentAndTargetValue (1.0f);

        outputGainSmoothed.reset (sampleRate, 0.015);
        outputGainSmoothed.setCurrentAndTargetValue (1.0f);

        reset();
    }

    void reset() noexcept
    {
        sidechainFilter.reset();
        analogStage.reset();
        dryWetMixer.reset();

        for (auto& cell : cells)
            cell.reset();
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const ZenerParameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getZenerModelProfile (currentModelId);
            analogStage.setProfile (profile);
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setControls (params.mode, params.attackMs, params.recoveryIdx);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        inputGainSmoothed.setTargetValue  (complab::dbToGain (std::clamp (params.inputDb,  -12.0f, 24.0f)));
        outputGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.outputDb, -24.0f, 24.0f)));
        dryWetMixer.setMix                (params.mix * 0.01f);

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

                (void) inputGainSmoothed.getNextValue();
                (void) outputGainSmoothed.getNextValue();
                (void) dryWetMixer.getNextMixValue();

                (void) cells[0].processPowerSample (0.0f, false);
                if (right != nullptr)
                    (void) cells[1].processPowerSample (0.0f, false);
            }

            const float invN = 1.0f / static_cast<float> (numSamples);
            const float rmsL = complab::fastPowerToDb (inSumSqL * invN);
            const float rmsR = complab::fastPowerToDb (inSumSqR * invN);
            meterData.setInputDb (rmsL, rmsR);
            meterData.setOutputDb (rmsL, rmsR);
            meterData.setGainReductionDb (0.0f);
            return;
        }

        const bool isStereo  = (right != nullptr);
        const bool isLinked  = (! isStereo) || (params.stereoMode == complab::StereoMode::Linked);
        const bool isThdMode = (params.mode == ZenerMode::Thd);

        if (analogStage.isActive())
            processLoop<true>  (left, right, extL, extR, numSamples, isStereo, isLinked, isThdMode, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, isLinked, isThdMode, meterData);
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
                      bool isThdMode,
                      complab::MeterData& meterData) noexcept
    {
        float inSumSqL  = 0.0f;
        float inSumSqR  = 0.0f;
        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float maxGrDb   = 0.0f;

        auto applyAnalog = [this, isThdMode] (int ch, float x, float grDb) noexcept -> float
        {
            if constexpr (UseAnalogStage)
                return analogStage.processSample (ch, x, grDb, isThdMode);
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

                const float inGain  = inputGainSmoothed.getNextValue();
                const float outGain = outputGainSmoothed.getNextValue();
                const float wetMix  = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float drivenR = dryR * inGain;

                const float scL     = sidechainFilter.processSample (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);
                const float scR     = sidechainFilter.processSample (1, (extR != nullptr) ? (extR[i] * inGain) : drivenR);
                // Peak-linked stereo Zener bridge (matching Waves EMI TG12345)
                const float scPower = std::max (scL * scL, scR * scR);

                const float gain = cells[0].processPowerSample (scPower, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float stageGain = gain * outGain;
                const float wetL      = applyAnalog (0, drivenL * stageGain, grDb);
                const float wetR      = applyAnalog (1, drivenR * stageGain, grDb);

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

                const float inGain  = inputGainSmoothed.getNextValue();
                const float outGain = outputGainSmoothed.getNextValue();
                const float wetMix  = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float drivenR = dryR * inGain;

                const float scL = sidechainFilter.processSample (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);
                const float scR = sidechainFilter.processSample (1, (extR != nullptr) ? (extR[i] * inGain) : drivenR);

                const float gainL = cells[0].processPowerSample (scL * scL, true);
                const float gainR = cells[1].processPowerSample (scR * scR, true);

                const float grL = cells[0].getCurrentGainReductionDb();
                const float grR = cells[1].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, std::max (grL, grR));

                const float wetL = applyAnalog (0, drivenL * gainL * outGain, grL);
                const float wetR = applyAnalog (1, drivenR * gainR * outGain, grR);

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

                const float inGain  = inputGainSmoothed.getNextValue();
                const float outGain = outputGainSmoothed.getNextValue();
                const float wetMix  = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float scL     = sidechainFilter.processSample (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);

                const float gain = cells[0].processPowerSample (scL * scL, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float wetL = applyAnalog (0, drivenL * gain * outGain, grDb);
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
    }

    double            sampleRate     = 44100.0;
    ZenerModelId      currentModelId = ZenerModelId::TG12413;
    ZenerModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    ZenerAnalogStage         analogStage;
    complab::DryWetMixer     dryWetMixer;

    std::array<ZenerCell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inputGainSmoothed  { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGainSmoothed { 1.0f };
};

} // namespace complab::zener
