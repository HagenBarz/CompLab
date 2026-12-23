/*
  ==============================================================================

    CompLab 4000
    Source/DSP/Bus4000Compressor.h

    Complete stereo/mono 4000-series Feedforward Bus-VCA engine:
    - Three authentic bus variants (4000 G-Bus, 4000 E-Bus, Modern Bus)
    - Authentic Diode-OR / Max Linked stereo or Dual-Mono, Sidechain HPF
    - Dedicated GR-driven symmetric Quad-VCA odd-harmonic stage (0 dB linear)
    - Parallel Mix and calibrated RMS IN/OUT + Peak GR metering

  ==============================================================================
*/

#pragma once

#include "Bus4000Cell.h"
#include "Bus4000VcaStage.h"
#include <array>

namespace complab::bus4000
{

struct Bus4000Parameters
{
    Bus4000ModelId      model       = Bus4000ModelId::G_Bus;
    float               thresholdDb = -12.0f; // -40..0 dB
    float               makeupDb    = 0.0f;   // -12..+24 dB
    float               ratio       = 4.0f;   // 1.2..20.0 (continuous)
    float               attackMs    = 10.0f;  // 0.1..30.0 ms
    float               releaseMs   = 300.0f; // 50..2000 ms
    bool                autoRelease = false;
    float               scHpfHz     = 20.0f;  // <= 20.5 Hz = Off
    float               mix         = 100.0f; // 0..100 (%)
    complab::StereoMode stereoMode  = complab::StereoMode::Linked;
    bool                bypass      = false;
};

class Bus4000Compressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = Bus4000ModelId::G_Bus;
        profile        = getBus4000ModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        vcaStage.prepare (sampleRate);
        dryWetMixer.prepare (sampleRate, 0.02f);

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        thresholdSmoothed.reset (sampleRate, 0.015);
        thresholdSmoothed.setCurrentAndTargetValue (-12.0f);

        makeupGainSmoothed.reset (sampleRate, 0.015);
        makeupGainSmoothed.setCurrentAndTargetValue (1.0f);

        reset();
    }

    void reset() noexcept
    {
        sidechainFilter.reset();
        vcaStage.reset();
        dryWetMixer.reset();

        for (auto& cell : cells)
            cell.reset();
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const Bus4000Parameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getBus4000ModelProfile (currentModelId);
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setControls (params.ratio, params.attackMs, params.releaseMs, params.autoRelease);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        thresholdSmoothed.setTargetValue  (std::clamp (params.thresholdDb, -40.0f, 0.0f));
        makeupGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.makeupDb, -12.0f, 24.0f)));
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
                (void) makeupGainSmoothed.getNextValue();
                (void) dryWetMixer.getNextMixValue();

                (void) cells[0].processPowerToGrDb (0.0f, 0.0f, false);
                if (right != nullptr)
                    (void) cells[1].processPowerToGrDb (0.0f, 0.0f, false);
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

        if (profile.vcaStageActive && profile.eSeriesConsole)
            processLoop<true, true> (left, right, extL, extR, numSamples, isStereo, isLinked, meterData);
        else if (profile.vcaStageActive)
            processLoop<true, false> (left, right, extL, extR, numSamples, isStereo, isLinked, meterData);
        else
            processLoop<false, false> (left, right, extL, extR, numSamples, isStereo, isLinked, meterData);
    }

private:
    template <bool UseVcaStage, bool ESeriesConsole>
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

        const float vcaDrive = profile.vcaHarmonicDrive;

        auto applyVcaStage = [this, vcaDrive] (int ch, float x, float grDb) noexcept -> float
        {
            if constexpr (UseVcaStage)
                return vcaStage.processSample<ESeriesConsole> (ch, x, grDb, vcaDrive);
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

                const float scL = sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL);
                const float scR = sidechainFilter.processSample (1, (extR != nullptr) ? extR[i] : dryR);

                // Authentic SSL Diode-OR / Max-Link bridge (no -3 dB drop on asymmetric bursts)
                const float scPower = std::max (scL * scL, scR * scR);

                const float grDb = cells[0].processPowerToGrDb (scPower, thresholdDb, true);
                maxGrDb = std::max (maxGrDb, grDb);

                const float stageGain = complab::fastDbToGain (-grDb) * makeupGain;
                const float wetL      = applyVcaStage (0, dryL * stageGain, grDb);
                const float wetR      = applyVcaStage (1, dryR * stageGain, grDb);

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

                const float grL = cells[0].processPowerToGrDb (scL * scL, thresholdDb, true);
                const float grR = cells[1].processPowerToGrDb (scR * scR, thresholdDb, true);
                maxGrDb = std::max (maxGrDb, std::max (grL, grR));

                const float gainL = complab::fastDbToGain (-grL) * makeupGain;
                const float gainR = complab::fastDbToGain (-grR) * makeupGain;

                const float wetL = applyVcaStage (0, dryL * gainL, grL);
                const float wetR = applyVcaStage (1, dryR * gainR, grR);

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
                const float grDb = cells[0].processPowerToGrDb (scL * scL, thresholdDb, true);
                maxGrDb = std::max (maxGrDb, grDb);

                const float stageGain = complab::fastDbToGain (-grDb) * makeupGain;
                const float wetL      = applyVcaStage (0, dryL * stageGain, grDb);
                const float outL      = complab::DryWetMixer::blend (dryL, wetL, wetMix);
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

    double              sampleRate     = 44100.0;
    Bus4000ModelId      currentModelId = Bus4000ModelId::G_Bus;
    Bus4000ModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    Bus4000VcaStage          vcaStage;
    complab::DryWetMixer     dryWetMixer;

    std::array<Bus4000Cell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         thresholdSmoothed  { -12.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> makeupGainSmoothed { 1.0f };
};

} // namespace complab::bus4000
