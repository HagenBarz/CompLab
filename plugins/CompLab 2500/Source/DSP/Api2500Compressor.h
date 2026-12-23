/*
  ==============================================================================

    CompLab 2500
    Source/DSP/Api2500Compressor.h

    Complete stereo/mono 2500-series VCA bus compressor engine:
    - True API-style signal flow:
      Input -> Sidechain (HPF + NORM/MED/LOUD Thrust)
            -> Independent L/R ZDF VCA Cells (OLD Feedback / NEW Feedforward,
               HARD/MED/SOFT Knee, linear dB/s Release)
            -> Max/Cross-CV L/R Link (0% IND .. 100%) + LINK SHAPE (OFF/HP/LP/BP)
            -> MANUAL (-24..+24 dB) / AUTO Makeup Gain
            -> Discrete 2520 Op-Amp + 2503 Output Transformer Stage (Classic)
            -> Parallel Mix -> Clean Digital Out Trim -> RMS VU Metering

  ==============================================================================
*/

#pragma once

#include "Api2500AnalogStage.h"
#include "Api2500Cell.h"
#include "Api2500ThrustFilter.h"
#include <array>

namespace complab::api2500
{

struct Api2500Parameters
{
    Api2500ModelId   model       = Api2500ModelId::Classic;
    float            thresholdDb = -12.0f; // -40..0 dB
    float            makeupDb    = 0.0f;   // -24..+24 dB (manual mode, pre-2520/2503)
    bool             autoMakeup  = false;  // true = Auto-Makeup coupled to Threshold, Ratio & Type
    float            ratio       = 4.0f;   // 1.5..20.0 (>= 19.8 = Inf:1 limiting)
    float            attackMs    = 3.0f;   // 0.03..30.0 ms
    float            releaseMs   = 300.0f; // 50..3000 ms
    Api2500Type      type        = Api2500Type::Old_Feedback;
    Api2500Knee      knee        = Api2500Knee::Med;
    Api2500Thrust    thrust      = Api2500Thrust::Med;
    float            scHpfHz     = 20.0f;  // <= 20.5 Hz = Off
    float            linkPercent = 100.0f; // 0 (IND) .. 100 (%) variable L/R link
    Api2500LinkShape linkShape   = Api2500LinkShape::Off;
    float            mix         = 100.0f; // 0..100 (%)
    float            outTrimDb   = 0.0f;   // -18..+18 dB clean post-stage trim
    bool             bypass      = false;
};

class Api2500Compressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = Api2500ModelId::Classic;
        profile        = getApi2500ModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        thrustFilter.prepare (sampleRate);
        linkShapeFilter.prepare (sampleRate);
        analogStage.prepare (sampleRate);
        dryWetMixer.prepare (sampleRate, 0.02f);

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);
        for (auto& cell : crossCells)
            cell.prepare (sampleRate, profile);

        thresholdSmoothed.reset (sampleRate, 0.015);
        thresholdSmoothed.setCurrentAndTargetValue (-12.0f);

        makeupGainSmoothed.reset (sampleRate, 0.015);
        makeupGainSmoothed.setCurrentAndTargetValue (1.0f);

        trimGainSmoothed.reset (sampleRate, 0.015);
        trimGainSmoothed.setCurrentAndTargetValue (1.0f);

        linkSmoothed.reset (sampleRate, 0.015);
        linkSmoothed.setCurrentAndTargetValue (1.0f);

        reset();
    }

    void reset() noexcept
    {
        sidechainFilter.reset();
        thrustFilter.reset();
        linkShapeFilter.reset();
        analogStage.reset();
        dryWetMixer.reset();

        for (auto& cell : cells)
            cell.reset();
        for (auto& cell : crossCells)
            cell.reset();
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const Api2500Parameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getApi2500ModelProfile (currentModelId);
            for (auto& cell : cells)
                cell.setProfile (profile);
            for (auto& cell : crossCells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setControls (params.ratio, params.attackMs, params.releaseMs, params.type, params.knee);
        for (auto& cell : crossCells)
            cell.setControls (params.ratio, params.attackMs, params.releaseMs, params.type, params.knee);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);
        thrustFilter.setMode (params.thrust);

        if (params.linkShape != linkShapeFilter.getShape())
        {
            linkShapeFilter.setShape (params.linkShape);
            linkShapeFilter.reset();
            for (auto& cell : crossCells)
                cell.reset();
        }

        const float clampedThr = std::clamp (params.thresholdDb, -40.0f, 0.0f);
        const float targetMakeupDb = params.autoMakeup
                                         ? computeApi2500AutoMakeupDb (clampedThr, params.ratio, params.type)
                                         : std::clamp (params.makeupDb, -24.0f, 24.0f);

        thresholdSmoothed.setTargetValue  (clampedThr);
        makeupGainSmoothed.setTargetValue (complab::dbToGain (targetMakeupDb));
        trimGainSmoothed.setTargetValue   (complab::dbToGain (std::clamp (params.outTrimDb, -18.0f, 18.0f)));
        linkSmoothed.setTargetValue       (std::clamp (params.linkPercent * 0.01f, 0.0f, 1.0f));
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

                (void) thresholdSmoothed.getNextValue();
                (void) makeupGainSmoothed.getNextValue();
                (void) trimGainSmoothed.getNextValue();
                (void) linkSmoothed.getNextValue();
                (void) dryWetMixer.getNextMixValue();

                (void) cells[0].processPowerToGrDb (0.0f, 0.0f, false);
                if (right != nullptr)
                {
                    (void) cells[1].processPowerToGrDb (0.0f, 0.0f, false);
                    (void) crossCells[0].processPowerToGrDb (0.0f, 0.0f, false);
                    (void) crossCells[1].processPowerToGrDb (0.0f, 0.0f, false);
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
        const bool shapedLink = (params.linkShape != Api2500LinkShape::Off);

        if (profile.analogStage)
            processLoop<true> (left, right, extL, extR, numSamples, isStereo, shapedLink, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, shapedLink, meterData);
    }

private:
    template <bool UseAnalogStage>
    void processLoop (float* left,
                      float* right,
                      const float* extL,
                      const float* extR,
                      int numSamples,
                      bool isStereo,
                      bool shapedLink,
                      complab::MeterData& meterData) noexcept
    {
        float inSumSqL  = 0.0f;
        float inSumSqR  = 0.0f;
        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float maxGrDb   = 0.0f;

        auto applyStage = [this] (int ch, float x) noexcept -> float
        {
            if constexpr (UseAnalogStage)
                return analogStage.processSample (ch, x);
            else
                return x;
        };

        if (isStereo)
        {
            const bool linkActive = linkSmoothed.isSmoothing() || (linkSmoothed.getTargetValue() > 0.0005f);

            if (! shapedLink || ! linkActive)
            {
                // Full-band Max/Cross-CV L/R Link (0% IND .. 100% FULL)
                // Preserves full active-channel GR without -3 dB mono-burst drop
                for (int i = 0; i < numSamples; ++i)
                {
                    const float dryL = left[i];
                    const float dryR = right[i];

                    inSumSqL += dryL * dryL;
                    inSumSqR += dryR * dryR;

                    const float thresholdDb = thresholdSmoothed.getNextValue();
                    const float makeupGain  = makeupGainSmoothed.getNextValue();
                    const float trimGain    = trimGainSmoothed.getNextValue();
                    const float link        = linkSmoothed.getNextValue();
                    const float wetMix      = dryWetMixer.getNextMixValue();

                    const float scL = thrustFilter.processSample (0, sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL));
                    const float scR = thrustFilter.processSample (1, sidechainFilter.processSample (1, (extR != nullptr) ? extR[i] : dryR));

                    const float ownGrL = cells[0].processPowerToGrDb (scL * scL, thresholdDb, true);
                    const float ownGrR = cells[1].processPowerToGrDb (scR * scR, thresholdDb, true);

                    const float effGrL = std::max (ownGrL, link * ownGrR);
                    const float effGrR = std::max (ownGrR, link * ownGrL);

                    maxGrDb = std::max (maxGrDb, std::max (effGrL, effGrR));

                    const float gainL = complab::fastDbToGain (-effGrL);
                    const float gainR = complab::fastDbToGain (-effGrR);

                    const float wetL = applyStage (0, dryL * gainL * makeupGain);
                    const float wetR = applyStage (1, dryR * gainR * makeupGain);

                    const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix) * trimGain;
                    const float outR = complab::DryWetMixer::blend (dryR, wetR, wetMix) * trimGain;

                    left[i]  = outL;
                    right[i] = outR;

                    outSumSqL += outL * outL;
                    outSumSqR += outR * outR;
                }
            }
            else
            {
                // Shaped Cross-CV L/R Link (HP / LP / BP applied exclusively to L<->R crossfeed bus)
                for (int i = 0; i < numSamples; ++i)
                {
                    const float dryL = left[i];
                    const float dryR = right[i];

                    inSumSqL += dryL * dryL;
                    inSumSqR += dryR * dryR;

                    const float thresholdDb = thresholdSmoothed.getNextValue();
                    const float makeupGain  = makeupGainSmoothed.getNextValue();
                    const float trimGain    = trimGainSmoothed.getNextValue();
                    const float link        = linkSmoothed.getNextValue();
                    const float wetMix      = dryWetMixer.getNextMixValue();

                    const float scL = thrustFilter.processSample (0, sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL));
                    const float scR = thrustFilter.processSample (1, sidechainFilter.processSample (1, (extR != nullptr) ? extR[i] : dryR));

                    const float crossScL = linkShapeFilter.processSample (0, scL);
                    const float crossScR = linkShapeFilter.processSample (1, scR);

                    const float ownGrL   = cells[0].processPowerToGrDb (scL * scL, thresholdDb, true);
                    const float ownGrR   = cells[1].processPowerToGrDb (scR * scR, thresholdDb, true);
                    const float crossGrL = crossCells[0].processPowerToGrDb (crossScL * crossScL, thresholdDb, true);
                    const float crossGrR = crossCells[1].processPowerToGrDb (crossScR * crossScR, thresholdDb, true);

                    const float effGrL = std::max (ownGrL, link * crossGrR);
                    const float effGrR = std::max (ownGrR, link * crossGrL);

                    maxGrDb = std::max (maxGrDb, std::max (effGrL, effGrR));

                    const float gainL = complab::fastDbToGain (-effGrL);
                    const float gainR = complab::fastDbToGain (-effGrR);

                    const float wetL = applyStage (0, dryL * gainL * makeupGain);
                    const float wetR = applyStage (1, dryR * gainR * makeupGain);

                    const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix) * trimGain;
                    const float outR = complab::DryWetMixer::blend (dryR, wetR, wetMix) * trimGain;

                    left[i]  = outL;
                    right[i] = outR;

                    outSumSqL += outL * outL;
                    outSumSqR += outR * outR;
                }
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
                const float trimGain    = trimGainSmoothed.getNextValue();
                (void) linkSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scL  = thrustFilter.processSample (0, sidechainFilter.processSample (0, (extL != nullptr) ? extL[i] : dryL));
                const float grDb = cells[0].processPowerToGrDb (scL * scL, thresholdDb, true);
                maxGrDb = std::max (maxGrDb, grDb);

                const float gain = complab::fastDbToGain (-grDb);
                const float wetL = applyStage (0, dryL * gain * makeupGain);
                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix) * trimGain;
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
    Api2500ModelId      currentModelId = Api2500ModelId::Classic;
    Api2500ModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    Api2500ThrustFilter      thrustFilter;
    Api2500LinkShapeFilter   linkShapeFilter;
    Api2500AnalogStage       analogStage;
    complab::DryWetMixer     dryWetMixer;

    std::array<Api2500Cell, 2> cells;
    std::array<Api2500Cell, 2> crossCells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         thresholdSmoothed  { -12.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> makeupGainSmoothed { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> trimGainSmoothed   { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         linkSmoothed       { 1.0f };
};

} // namespace complab::api2500
