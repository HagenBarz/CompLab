/*
  ==============================================================================

    CompLab 33609
    Source/DSP/Diode33609Compressor.h

    Complete stereo/mono British 2254 / 33609 Diode-Bridge engine:
    Input -> Sidechain HPF -> Independent COMP IN Feedback Diode-Bridge
             Compressor (Max/Diode-OR Stereo Link, A1/A2 Auto Recovery)
          -> Makeup Gain -> Post-Comp Diode Peak Limiter (LIMIT IN)
          -> Dedicated Marinair Transformer + Class-A/Diode Stage
          -> Parallel Mix -> VU Metering

  ==============================================================================
*/

#pragma once

#include "Diode33609AnalogStage.h"
#include "Diode33609Cell.h"
#include <array>

namespace complab::diode33609
{

struct Diode33609Parameters
{
    Diode33609ModelId   model          = Diode33609ModelId::Bus_33609;
    bool                compIn         = true;   // Independent compressor enable
    float               compThreshDb   = -14.0f; // -36..0 dB
    float               makeupDb       = 0.0f;   // -6..+24 dB
    float               compRatio      = 3.0f;   // 1.1..6.0
    bool                compSlowAttack = false;  // false = FAST, true = SLOW
    CompRecoveryStep    compRecovery   = CompRecoveryStep::Ms400;
    bool                limitIn        = false;  // Independent peak limiter enable
    float               limThreshDb    = -4.0f;  // -24..0 dB
    bool                limSlowAttack  = false;  // false = FAST, true = SLOW
    LimRecoveryStep     limRecovery    = LimRecoveryStep::Ms200;
    float               scHpfHz        = 20.0f;  // <= 20.5 Hz = Off
    float               mix            = 100.0f;
    complab::StereoMode stereoMode     = complab::StereoMode::Linked;
    bool                bypass         = false;
};

class Diode33609Compressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = Diode33609ModelId::Bus_33609;
        profile        = getDiode33609ModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        analogStage.prepare (sampleRate, profile);
        dryWetMixer.prepare (sampleRate, 0.02f);

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        compThreshSmoothed.reset (sampleRate, 0.015);
        compThreshSmoothed.setCurrentAndTargetValue (-14.0f);

        limThreshSmoothed.reset (sampleRate, 0.015);
        limThreshSmoothed.setCurrentAndTargetValue (-4.0f);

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
                  const Diode33609Parameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getDiode33609ModelProfile (currentModelId);
            analogStage.setProfile (profile);
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setControls (params.compRatio,
                              params.compSlowAttack,
                              params.compRecovery,
                              params.limSlowAttack,
                              params.limRecovery);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        compThreshSmoothed.setTargetValue (std::clamp (params.compThreshDb, -36.0f, 0.0f));
        limThreshSmoothed.setTargetValue  (std::clamp (params.limThreshDb,  -24.0f, 0.0f));
        makeupGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.makeupDb, -6.0f, 24.0f)));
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

                (void) compThreshSmoothed.getNextValue();
                (void) limThreshSmoothed.getNextValue();
                (void) makeupGainSmoothed.getNextValue();
                (void) dryWetMixer.getNextMixValue();

                (void) cells[0].processCompPowerSample (0.0f, 0.0f, false);
                (void) cells[0].processLimPowerSample  (0.0f, 0.0f, false);
                if (right != nullptr)
                {
                    (void) cells[1].processCompPowerSample (0.0f, 0.0f, false);
                    (void) cells[1].processLimPowerSample  (0.0f, 0.0f, false);
                }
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

        if (profile.analogStageActive)
            processLoop<true> (left, right, extL, extR, numSamples, isStereo, isLinked, params.compIn, params.limitIn, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, isLinked, params.compIn, params.limitIn, meterData);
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
                      bool compActive,
                      bool limitActive,
                      complab::MeterData& meterData) noexcept
    {
        float inSumSqL  = 0.0f;
        float inSumSqR  = 0.0f;
        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float maxGrDb   = 0.0f;

        auto applyStage = [this] (int ch, float x, float totalGrDb) noexcept -> float
        {
            if constexpr (UseAnalogStage)
                return analogStage.processSample (ch, x, totalGrDb);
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

                const float compThr    = compThreshSmoothed.getNextValue();
                const float limThr     = limThreshSmoothed.getNextValue();
                const float makeupGain = makeupGainSmoothed.getNextValue();
                const float wetMix     = dryWetMixer.getNextMixValue();

                const float scL = sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL);
                const float scR = sidechainFilter.processSample (1, (extR != nullptr) ? extR[i] : dryR);

                // Authentic Diode-OR / Max stereo link (no -3 dB mono-burst drop)
                const float scPower  = std::max (scL * scL, scR * scR);
                const float compGain = cells[0].processCompPowerSample (scPower, compThr, compActive);

                const float postCompGain = compGain * makeupGain;
                const float postL        = dryL * postCompGain;
                const float postR        = dryR * postCompGain;
                const float peakPower    = std::max (postL * postL, postR * postR);

                const float limGain = cells[0].processLimPowerSample (peakPower, limThr, limitActive);
                const float totalGr = cells[0].getTotalGrDb();
                maxGrDb = std::max (maxGrDb, totalGr);

                const float wetL = applyStage (0, postL * limGain, totalGr);
                const float wetR = applyStage (1, postR * limGain, totalGr);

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

                const float compThr    = compThreshSmoothed.getNextValue();
                const float limThr     = limThreshSmoothed.getNextValue();
                const float makeupGain = makeupGainSmoothed.getNextValue();
                const float wetMix     = dryWetMixer.getNextMixValue();

                const float scL = sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL);
                const float scR = sidechainFilter.processSample (1, (extR != nullptr) ? extR[i] : dryR);

                const float compGainL = cells[0].processCompPowerSample (scL * scL, compThr, compActive);
                const float compGainR = cells[1].processCompPowerSample (scR * scR, compThr, compActive);

                const float postL = dryL * compGainL * makeupGain;
                const float postR = dryR * compGainR * makeupGain;

                const float limGainL = cells[0].processLimPowerSample (postL * postL, limThr, limitActive);
                const float limGainR = cells[1].processLimPowerSample (postR * postR, limThr, limitActive);

                const float grL = cells[0].getTotalGrDb();
                const float grR = cells[1].getTotalGrDb();
                maxGrDb = std::max (maxGrDb, std::max (grL, grR));

                const float wetL = applyStage (0, postL * limGainL, grL);
                const float wetR = applyStage (1, postR * limGainR, grR);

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

                const float compThr    = compThreshSmoothed.getNextValue();
                const float limThr     = limThreshSmoothed.getNextValue();
                const float makeupGain = makeupGainSmoothed.getNextValue();
                const float wetMix     = dryWetMixer.getNextMixValue();

                const float scL      = sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL);
                const float compGain = cells[0].processCompPowerSample (scL * scL, compThr, compActive);
                const float postL    = dryL * compGain * makeupGain;
                const float limGain  = cells[0].processLimPowerSample (postL * postL, limThr, limitActive);
                const float totalGr  = cells[0].getTotalGrDb();
                maxGrDb = std::max (maxGrDb, totalGr);

                const float wetL = applyStage (0, postL * limGain, totalGr);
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

    double                 sampleRate     = 44100.0;
    Diode33609ModelId      currentModelId = Diode33609ModelId::Bus_33609;
    Diode33609ModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    Diode33609AnalogStage    analogStage;
    complab::DryWetMixer     dryWetMixer;

    std::array<Diode33609Cell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         compThreshSmoothed { -14.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         limThreshSmoothed  { -4.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> makeupGainSmoothed { 1.0f };
};

} // namespace complab::diode33609
