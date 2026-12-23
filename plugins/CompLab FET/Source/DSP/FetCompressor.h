/*
  ==============================================================================

    CompLab FET
    Source/DSP/FetCompressor.h

    Complete stereo/mono multi-model FET compressor engine combining:
    - Six selectable studio FET models (1176 Rev A/D/G, ADR Compex, Daking, Modern)
    - Input drive -> ZDF FET gain reduction -> Output makeup -> FetAnalogStage
    - Sidechain HPF, Peak-Linked / Dual-Mono stereo, Parallel Mix
    - True RMS IN/OUT metering (0 VU = -18 dBFS RMS) and Peak GR metering

  ==============================================================================
*/

#pragma once

#include "FetAnalogStage.h"
#include "FetCell.h"
#include <array>

namespace complab::fet
{

struct FetParameters
{
    FetModelId          model      = FetModelId::RevD_Blackface;
    float               inputDb    = 0.0f;   // -24..+24 dB
    float               outputDb   = 0.0f;   // -24..+24 dB
    float               attackDial = 4.0f;   // 1..7 (1 = slowest, 7 = fastest)
    float               releaseDial = 4.0f;  // 1..7 (1 = slowest, 7 = fastest)
    FetRatioMode        ratioMode  = FetRatioMode::Ratio4;
    float               scHpfHz    = 20.0f;  // <= 20.5 Hz = Off
    float               mix        = 100.0f; // 0..100 (%)
    complab::StereoMode stereoMode = complab::StereoMode::Linked;
    bool                bypass     = false;
};

class FetCompressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = FetModelId::RevD_Blackface;
        profile        = getFetModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        analogStage.prepare (sampleRate, profile);
        dryWetMixer.prepare (sampleRate, 0.02f);
        updateInternalScFilters();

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
        scHpfX1.fill (0.0f);
        scHpfY1.fill (0.0f);
        scLpfX1.fill (0.0f);
        scLpfY1.fill (0.0f);

        for (auto& cell : cells)
            cell.reset();
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const FetParameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getFetModelProfile (currentModelId);
            analogStage.setProfile (profile);
            updateInternalScFilters();
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
        {
            cell.setTimeControls (params.attackDial, params.releaseDial);
            cell.setRatioMode (params.ratioMode);
        }

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        const bool  isAllButtons   = (params.ratioMode == FetRatioMode::AllButtons);
        const float allButtonsMult = isAllButtons ? profile.allButtonsDriveBoost : 1.0f;

        inputGainSmoothed.setTargetValue  (complab::dbToGain (std::clamp (params.inputDb,  -24.0f, 24.0f)));
        outputGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.outputDb, -24.0f, 24.0f)));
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

        const bool isStereo = (right != nullptr);
        const bool isLinked = (! isStereo) || (params.stereoMode == complab::StereoMode::Linked);

        if (analogStage.isActive())
            processLoop<true>  (left, right, extL, extR, numSamples, isStereo, isLinked, allButtonsMult, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, isLinked, allButtonsMult, meterData);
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
                      float allButtonsMult,
                      complab::MeterData& meterData) noexcept
    {
        float inSumSqL  = 0.0f;
        float inSumSqR  = 0.0f;
        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float maxGrDb   = 0.0f;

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

                const float scInL   = (extL != nullptr) ? (extL[i] * inGain) : drivenL;
                const float scInR   = (extR != nullptr) ? (extR[i] * inGain) : drivenR;
                const float scL     = shapeInternalSidechain (0, sidechainFilter.processSample (0, scInL));
                const float scR     = shapeInternalSidechain (1, sidechainFilter.processSample (1, scInR));
                const float scPower = std::max (scL * scL, scR * scR); // Peak-linked stereo keeps center rock-solid

                const float gain = cells[0].processPowerSample (scPower, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float stageGain = gain * outGain;
                float wetL = drivenL * stageGain;
                float wetR = drivenR * stageGain;

                if constexpr (UseAnalogStage)
                {
                    wetL = analogStage.processSample (0, wetL, grDb, allButtonsMult);
                    wetR = analogStage.processSample (1, wetR, grDb, allButtonsMult);
                }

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

                const float scInL = (extL != nullptr) ? (extL[i] * inGain) : drivenL;
                const float scInR = (extR != nullptr) ? (extR[i] * inGain) : drivenR;
                const float scL   = shapeInternalSidechain (0, sidechainFilter.processSample (0, scInL));
                const float scR   = shapeInternalSidechain (1, sidechainFilter.processSample (1, scInR));

                const float gainL = cells[0].processPowerSample (scL * scL, true);
                const float gainR = cells[1].processPowerSample (scR * scR, true);
                const float grL   = cells[0].getCurrentGainReductionDb();
                const float grR   = cells[1].getCurrentGainReductionDb();

                maxGrDb = std::max (maxGrDb, std::max (grL, grR));

                float wetL = drivenL * gainL * outGain;
                float wetR = drivenR * gainR * outGain;

                if constexpr (UseAnalogStage)
                {
                    wetL = analogStage.processSample (0, wetL, grL, allButtonsMult);
                    wetR = analogStage.processSample (1, wetR, grR, allButtonsMult);
                }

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
                const float scInL   = (extL != nullptr) ? (extL[i] * inGain) : drivenL;
                const float scL     = shapeInternalSidechain (0, sidechainFilter.processSample (0, scInL));

                const float gain = cells[0].processPowerSample (scL * scL, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                float wetL = drivenL * gain * outGain;
                if constexpr (UseAnalogStage)
                    wetL = analogStage.processSample (0, wetL, grDb, allButtonsMult);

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

    void updateInternalScFilters() noexcept
    {
        scSubHpfActive = (profile.scSubHpfHz > 1.0f);
        if (scSubHpfActive)
        {
            const double fc = std::clamp (static_cast<double> (profile.scSubHpfHz), 2.0, sampleRate * 0.25);
            const double k  = std::tan (static_cast<double> (complab::kPi) * fc / sampleRate);
            scHpfB0 = static_cast<float> (1.0 / (1.0 + k));
            scHpfB1 = -scHpfB0;
            scHpfA1 = static_cast<float> ((k - 1.0) / (1.0 + k));
        }

        scHighLpfActive = (profile.scHighLpfHz > 1000.0f);
        if (scHighLpfActive)
        {
            const double fc = std::clamp (static_cast<double> (profile.scHighLpfHz), 4000.0, sampleRate * 0.43);
            const double k  = std::tan (static_cast<double> (complab::kPi) * fc / sampleRate);
            scLpfB0 = static_cast<float> (k / (1.0 + k));
            scLpfB1 = scLpfB0;
            scLpfA1 = static_cast<float> ((k - 1.0) / (1.0 + k));
        }
    }

    inline float shapeInternalSidechain (int channel, float x) noexcept
    {
        const size_t ch = (channel == 0) ? 0u : 1u;
        float y = x;
        if (scSubHpfActive)
        {
            const float o = complab::flushDenormal (scHpfB0 * y + scHpfB1 * scHpfX1[ch] - scHpfA1 * scHpfY1[ch]);
            scHpfX1[ch] = y;
            scHpfY1[ch] = o;
            y = o;
        }
        if (scHighLpfActive)
        {
            const float o = complab::flushDenormal (scLpfB0 * y + scLpfB1 * scLpfX1[ch] - scLpfA1 * scLpfY1[ch]);
            scLpfX1[ch] = y;
            scLpfY1[ch] = o;
            y = o;
        }
        return y;
    }

    double          sampleRate     = 44100.0;
    FetModelId      currentModelId = FetModelId::RevD_Blackface;
    FetModelProfile profile;

    bool  scSubHpfActive  = false;
    bool  scHighLpfActive = false;
    float scHpfB0 = 1.0f, scHpfB1 = 0.0f, scHpfA1 = 0.0f;
    float scLpfB0 = 1.0f, scLpfB1 = 0.0f, scLpfA1 = 0.0f;
    std::array<float, 2> scHpfX1 { 0.0f, 0.0f };
    std::array<float, 2> scHpfY1 { 0.0f, 0.0f };
    std::array<float, 2> scLpfX1 { 0.0f, 0.0f };
    std::array<float, 2> scLpfY1 { 0.0f, 0.0f };

    complab::SidechainFilter sidechainFilter;
    FetAnalogStage           analogStage;
    complab::DryWetMixer     dryWetMixer;

    std::array<FetCell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inputGainSmoothed  { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGainSmoothed { 1.0f };
};

} // namespace complab::fet
