/*
  ==============================================================================

    CompLab PWM
    Source/DSP/PwmCompressor.h

    Complete stereo/mono PWM compressor engine with optional external sidechain,
    dedicated 64-bit PwmAnalogStage (0 latency), and 1x / 2x / 4x oversampling.

  ==============================================================================
*/

#pragma once

#include "PwmAnalogStage.h"
#include "PwmCell.h"
#include <array>

namespace complab::pwm
{

struct PwmParameters
{
    PwmModelId          model       = PwmModelId::Pye_4060;
    float               thresholdDb = -14.0f; // -40..0 dB
    float               makeupDb    = 0.0f;   // -12..+24 dB
    float               ratio       = 3.0f;   // 1.5..50.0 (>= 49.5 = LIMIT)
    float               attackMs    = 2.0f;   // 0.05..25.0 ms
    float               decayMs     = 250.0f; // 50..2000 ms
    bool                autoDecay   = false;
    float               scHpfHz     = 20.0f;  // <= 20.5 Hz = Off
    float               mix         = 100.0f;
    complab::StereoMode stereoMode  = complab::StereoMode::Linked;
    bool                bypass      = false;
};

class PwmCompressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = PwmModelId::Pye_4060;
        profile        = getPwmModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        analogStage.prepare (sampleRate, profile);
        dryWetMixer.prepare (sampleRate, 0.02f);

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        thresholdSmoothed.reset (sampleRate, 0.015);
        thresholdSmoothed.setCurrentAndTargetValue (-14.0f);

        makeupGainSmoothed.reset (sampleRate, 0.015);
        makeupGainSmoothed.setCurrentAndTargetValue (1.0f);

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
                  const PwmParameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getPwmModelProfile (currentModelId);
            analogStage.setProfile (profile);
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setControls (params.ratio, params.attackMs, params.decayMs, params.autoDecay);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        thresholdSmoothed.setTargetValue  (std::clamp (params.thresholdDb, -40.0f, 0.0f));
        makeupGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.makeupDb, -12.0f, 24.0f)));
        dryWetMixer.setMix                (params.mix * 0.01f);

        auto* left  = buffer.getWritePointer (0);
        auto* right = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

        const bool useExtSc = (extSidechain != nullptr
                               && extSidechain->getNumChannels() > 0
                               && extSidechain->getNumSamples() >= numSamples);
        const float* extL = useExtSc ? extSidechain->getReadPointer (0) : nullptr;
        const float* extR = useExtSc ? extSidechain->getReadPointer (extSidechain->getNumChannels() > 1 ? 1 : 0) : nullptr;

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
                (void) makeupGainSmoothed.getNextValue();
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
                const float makeupGain  = makeupGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scSrcL  = (extL != nullptr) ? extL[i] : dryL;
                const float scSrcR  = (extR != nullptr) ? extR[i] : dryR;
                const float scL     = sidechainFilter.processSample (0, scSrcL);
                const float scR     = sidechainFilter.processSample (1, scSrcR);
                const float scPower = std::max (scL * scL, scR * scR); // Peak-responsive PWM stereo link

                const float gain = cells[0].processPowerSample (scPower, thresholdDb, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float stageGain = gain * makeupGain;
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
                const float makeupGain  = makeupGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scL = sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL);
                const float scR = sidechainFilter.processSample (1, (extR != nullptr) ? extR[i] : dryR);

                const float gainL = cells[0].processPowerSample (scL * scL, thresholdDb, true);
                const float gainR = cells[1].processPowerSample (scR * scR, thresholdDb, true);
                const float grL   = cells[0].getCurrentGainReductionDb();
                const float grR   = cells[1].getCurrentGainReductionDb();

                maxGrDb = std::max (maxGrDb, std::max (grL, grR));

                const float wetL = applyAnalog (0, dryL * gainL * makeupGain, grL);
                const float wetR = applyAnalog (1, dryR * gainR * makeupGain, grR);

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
                const float makeupGain  = makeupGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scL  = sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL);
                const float gain = cells[0].processPowerSample (scL * scL, thresholdDb, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float wetL = applyAnalog (0, dryL * gain * makeupGain, grDb);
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

    double          sampleRate     = 44100.0;
    PwmModelId      currentModelId = PwmModelId::Pye_4060;
    PwmModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    PwmAnalogStage           analogStage;
    complab::DryWetMixer     dryWetMixer;

    std::array<PwmCell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         thresholdSmoothed  { -14.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> makeupGainSmoothed { 1.0f };
};

} // namespace complab::pwm
