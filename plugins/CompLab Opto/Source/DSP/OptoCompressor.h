/*
  ==============================================================================

    CompLab Opto
    Source/DSP/OptoCompressor.h

    Complete stereo/mono multi-model Opto compressor engine combining:
    - 4 calibrated optical models (LA-2A Tube [1], LA-2A Tube [2], LA-3A Solid, Modern Opto)
    - Authentic internal EL-panel HF & interstage sidechain contour + user SC HPF + R37 Emphasis
    - Feedback / Feedforward topology blend per model
    - Peak-linked / Dual-Mono stereo operation (zero L-burst image shift)
    - Makeup gain, 64-bit OptoAnalogStage (0 latency), parallel mix, trim, metering

  ==============================================================================
*/

#pragma once

#include "OptoAnalogStage.h"
#include "OptoCell.h"
#include <array>
#include <cmath>

namespace complab::opto
{

struct OptoParameters
{
    OptoModelId         model          = OptoModelId::VintageTube1;
    float               peakReduction  = 0.0f;   // 0..100 (%)
    float               makeupGainDb   = 0.0f;   // -51..+40 dB
    bool                limitMode      = false;  // false = Comp, true = Limit
    float               emphasis       = 0.0f;   // 0..100 (%)
    float               scHpfHz        = 20.0f;  // <= 20.5 Hz = Off
    float               mix            = 100.0f; // 0..100 (%)
    float               outTrimDb      = 0.0f;   // -18..+18 dB clean output trim
    complab::StereoMode stereoMode     = complab::StereoMode::Linked;
    bool                bypass         = false;
};

class OptoCompressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = OptoModelId::VintageTube1;
        profile        = getOptoModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        analogStage.prepare (sampleRate, profile);
        dryWetMixer.prepare (sampleRate, 0.02f);

        updateInternalScFilters();

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        makeupGainSmoothed.reset (sampleRate, 0.02);
        makeupGainSmoothed.setCurrentAndTargetValue (1.0f);

        trimGainSmoothed.reset (sampleRate, 0.02);
        trimGainSmoothed.setCurrentAndTargetValue (1.0f);

        thresholdSmoothed.reset (sampleRate, 0.02);
        thresholdSmoothed.setCurrentAndTargetValue (6.0f);

        prevGainLinear.fill (1.0f);
        reset();
    }

    void reset() noexcept
    {
        sidechainFilter.reset();
        analogStage.reset();
        dryWetMixer.reset();

        scLsZ1.fill (0.0);
        scLsZ2.fill (0.0);
        scHsZ1.fill (0.0);
        scHsZ2.fill (0.0);

        for (auto& cell : cells)
            cell.reset();

        prevGainLinear.fill (1.0f);
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const OptoParameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        // Update model profile if switched (without resetting cell state -> click-free)
        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getOptoModelProfile (currentModelId);
            analogStage.setProfile (profile);
            updateInternalScFilters();
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        // Update user sidechain HPF & R37 Emphasis
        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (std::clamp (params.emphasis * 0.01f, 0.0f, 1.0f), profile.emphasisShelfHz);

        // Smooth monotonic S-curve matched to LA-2A Peak Reduction taper (0..10 dial)
        const float prDial            = std::clamp (params.peakReduction * 0.1f, 0.0f, 10.0f);
        const bool  compActive        = (! params.bypass) && (prDial > 0.01f);
        const float targetThresholdDb = -1.9875f - 3.1489f * prDial
                                        - 7.6096f * std::tanh (0.75f * (prDial - 5.40f));

        thresholdSmoothed.setTargetValue (targetThresholdDb);
        makeupGainSmoothed.setTargetValue (complab::dbToGain (params.makeupGainDb));
        trimGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.outTrimDb, -18.0f, 18.0f)));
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
                (void) trimGainSmoothed.getNextValue();
                (void) dryWetMixer.getNextMixValue();

                prevGainLinear[0] = cells[0].processPowerSample (0.0f, 6.0f, false, false);
                if (right != nullptr)
                    prevGainLinear[1] = cells[1].processPowerSample (0.0f, 6.0f, false, false);
            }

            const float invN  = 1.0f / static_cast<float> (numSamples);
            const float rmsL  = complab::fastPowerToDb (inSumSqL * invN);
            const float rmsR  = complab::fastPowerToDb (inSumSqR * invN);
            meterData.setInputDb (rmsL, rmsR);
            meterData.setOutputDb (rmsL, rmsR);
            meterData.setGainReductionDb (0.0f);
            return;
        }

        const bool isStereo = (right != nullptr);
        const bool isLinked = (! isStereo) || (params.stereoMode == complab::StereoMode::Linked);

        if (analogStage.isActive())
            processLoop<true>  (left, right, extL, extR, numSamples, isStereo, isLinked, params.limitMode, compActive, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, isLinked, params.limitMode, compActive, meterData);
    }

private:
    void updateInternalScFilters() noexcept
    {
        hasIntScLow = (std::abs (profile.scLowShelfGainDb) >= 0.05f);
        if (hasIntScLow)
        {
            const double fc    = std::clamp (static_cast<double> (profile.scLowShelfHz), 20.0, sampleRate * 0.40);
            const double a     = std::pow (10.0, static_cast<double> (profile.scLowShelfGainDb) / 40.0);
            const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
            const double cosW0 = std::cos (w0);
            const double sinW0 = std::sin (w0);
            const double alpha = (sinW0 * 0.5) * std::sqrt ((a + 1.0 / a) * (1.0 / 0.707 - 1.0) + 2.0);
            const double t     = 2.0 * std::sqrt (a) * alpha;
            const double invA0 = 1.0 / ((a + 1.0) + (a - 1.0) * cosW0 + t);

            scLsB0 = (a * ((a + 1.0) - (a - 1.0) * cosW0 + t)) * invA0;
            scLsB1 = (2.0 * a * ((a - 1.0) - (a + 1.0) * cosW0)) * invA0;
            scLsB2 = (a * ((a + 1.0) - (a - 1.0) * cosW0 - t)) * invA0;
            scLsA1 = (-2.0 * ((a - 1.0) + (a + 1.0) * cosW0)) * invA0;
            scLsA2 = ((a + 1.0) + (a - 1.0) * cosW0 - t) * invA0;
        }
        else
        {
            scLsB0 = 1.0; scLsB1 = 0.0; scLsB2 = 0.0; scLsA1 = 0.0; scLsA2 = 0.0;
            scLsZ1.fill (0.0);
            scLsZ2.fill (0.0);
        }

        hasIntScHigh = (std::abs (profile.scHighShelfGainDb) >= 0.05f);
        if (hasIntScHigh)
        {
            const double fc    = std::clamp (static_cast<double> (profile.scHighShelfHz), 500.0, sampleRate * 0.44);
            const double a     = std::pow (10.0, static_cast<double> (profile.scHighShelfGainDb) / 40.0);
            const double w0    = 2.0 * static_cast<double> (complab::kPi) * fc / sampleRate;
            const double cosW0 = std::cos (w0);
            const double sinW0 = std::sin (w0);
            const double alpha = (sinW0 * 0.5) * std::sqrt ((a + 1.0 / a) * (1.0 / 0.707 - 1.0) + 2.0);
            const double t     = 2.0 * std::sqrt (a) * alpha;
            const double invA0 = 1.0 / ((a + 1.0) - (a - 1.0) * cosW0 + t);

            scHsB0 = (a * ((a + 1.0) + (a - 1.0) * cosW0 + t)) * invA0;
            scHsB1 = (-2.0 * a * ((a - 1.0) + (a + 1.0) * cosW0)) * invA0;
            scHsB2 = (a * ((a + 1.0) + (a - 1.0) * cosW0 - t)) * invA0;
            scHsA1 = (2.0 * ((a - 1.0) - (a + 1.0) * cosW0)) * invA0;
            scHsA2 = ((a + 1.0) - (a - 1.0) * cosW0 - t) * invA0;
        }
        else
        {
            scHsB0 = 1.0; scHsB1 = 0.0; scHsB2 = 0.0; scHsA1 = 0.0; scHsA2 = 0.0;
            scHsZ1.fill (0.0);
            scHsZ2.fill (0.0);
        }
    }

    inline float filterDetectorSidechain (int ch, float x) noexcept
    {
        float y = sidechainFilter.processSample (ch, x);
        if (! hasIntScLow && ! hasIntScHigh)
            return y;

        const size_t idx = (ch == 0) ? 0u : 1u;
        double d = static_cast<double> (y);

        if (hasIntScLow)
        {
            const double out = scLsB0 * d + scLsZ1[idx];
            scLsZ1[idx] = scLsB1 * d - scLsA1 * out + scLsZ2[idx];
            scLsZ2[idx] = scLsB2 * d - scLsA2 * out;
            if (std::abs (scLsZ1[idx]) < 1.0e-30) scLsZ1[idx] = 0.0;
            if (std::abs (scLsZ2[idx]) < 1.0e-30) scLsZ2[idx] = 0.0;
            d = out;
        }

        if (hasIntScHigh)
        {
            const double out = scHsB0 * d + scHsZ1[idx];
            scHsZ1[idx] = scHsB1 * d - scHsA1 * out + scHsZ2[idx];
            scHsZ2[idx] = scHsB2 * d - scHsA2 * out;
            if (std::abs (scHsZ1[idx]) < 1.0e-30) scHsZ1[idx] = 0.0;
            if (std::abs (scHsZ2[idx]) < 1.0e-30) scHsZ2[idx] = 0.0;
            d = out;
        }

        return static_cast<float> (d);
    }

    template <bool UseAnalogStage>
    void processLoop (float* left,
                      float* right,
                      const float* extL,
                      const float* extR,
                      int numSamples,
                      bool isStereo,
                      bool isLinked,
                      bool isLimitMode,
                      bool compActive,
                      complab::MeterData& meterData) noexcept
    {
        const float fbBlend     = profile.feedbackBlend;
        const float ffBlend     = 1.0f - fbBlend;
        float       prevGainL   = prevGainLinear[0];
        float       prevGainR   = prevGainLinear[1];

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
                const float trimGain    = trimGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float detScale = ffBlend + fbBlend * prevGainL;
                const float scInL    = (extL != nullptr) ? extL[i] : (dryL * detScale);
                const float scInR    = (extR != nullptr) ? extR[i] : (dryR * detScale);
                const float scL      = filterDetectorSidechain (0, scInL);
                const float scR      = filterDetectorSidechain (1, scInR);
                // Peak-linked stereo optical detector (zero image shift on L/R bursts)
                const float scPower  = std::max (scL * scL, scR * scR);

                const float gain = cells[0].processPowerSample (scPower, thresholdDb, isLimitMode, compActive);
                const float grDb = cells[0].getCurrentGainReductionDb();
                prevGainL = gain;
                prevGainR = gain;

                maxGrDb = std::max (maxGrDb, grDb);

                const float totalGain = gain * makeupGain;
                const float wetL      = applyAnalog (0, dryL * totalGain, grDb);
                const float wetR      = applyAnalog (1, dryR * totalGain, grDb);

                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix) * trimGain;
                const float outR = complab::DryWetMixer::blend (dryR, wetR, wetMix) * trimGain;

                left[i]  = outL;
                right[i] = outR;

                outSumSqL += outL * outL;
                outSumSqR += outR * outR;
            }
        }
        else if (isStereo)
        {
            // Dual-Mono Stereo
            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                const float dryR = right[i];

                inSumSqL += dryL * dryL;
                inSumSqR += dryR * dryR;

                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float makeupGain  = makeupGainSmoothed.getNextValue();
                const float trimGain    = trimGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scInL = (extL != nullptr) ? extL[i] : (dryL * (ffBlend + fbBlend * prevGainL));
                const float scInR = (extR != nullptr) ? extR[i] : (dryR * (ffBlend + fbBlend * prevGainR));
                const float scL   = filterDetectorSidechain (0, scInL);
                const float scR   = filterDetectorSidechain (1, scInR);

                const float gainL = cells[0].processPowerSample (scL * scL, thresholdDb, isLimitMode, compActive);
                const float gainR = cells[1].processPowerSample (scR * scR, thresholdDb, isLimitMode, compActive);
                const float grL   = cells[0].getCurrentGainReductionDb();
                const float grR   = cells[1].getCurrentGainReductionDb();
                prevGainL = gainL;
                prevGainR = gainR;

                maxGrDb = std::max (maxGrDb, std::max (grL, grR));

                const float wetL = applyAnalog (0, dryL * gainL * makeupGain, grL);
                const float wetR = applyAnalog (1, dryR * gainR * makeupGain, grR);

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
            // Mono
            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                inSumSqL += dryL * dryL;

                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float makeupGain  = makeupGainSmoothed.getNextValue();
                const float trimGain    = trimGainSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float scInL = (extL != nullptr) ? extL[i] : (dryL * (ffBlend + fbBlend * prevGainL));
                const float scL   = filterDetectorSidechain (0, scInL);
                const float gain  = cells[0].processPowerSample (scL * scL, thresholdDb, isLimitMode, compActive);
                const float grDb  = cells[0].getCurrentGainReductionDb();
                prevGainL = gain;

                maxGrDb = std::max (maxGrDb, grDb);

                const float wetL = applyAnalog (0, dryL * gain * makeupGain, grDb);
                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix) * trimGain;
                left[i]  = outL;
                outSumSqL += outL * outL;
            }
            inSumSqR  = inSumSqL;
            outSumSqR = outSumSqL;
        }

        prevGainLinear[0] = prevGainL;
        prevGainLinear[1] = prevGainR;

        const float invN = 1.0f / static_cast<float> (numSamples);
        meterData.setInputDb (complab::fastPowerToDb (inSumSqL * invN),
                              complab::fastPowerToDb (inSumSqR * invN));
        meterData.setOutputDb (complab::fastPowerToDb (outSumSqL * invN),
                               complab::fastPowerToDb (outSumSqR * invN));
        meterData.setGainReductionDb (maxGrDb);
    }

    double sampleRate = 44100.0;

    OptoModelId      currentModelId = OptoModelId::VintageTube1;
    OptoModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    OptoAnalogStage          analogStage;
    complab::DryWetMixer     dryWetMixer;

    bool   hasIntScLow  = false;
    bool   hasIntScHigh = false;
    double scLsB0 = 1.0, scLsB1 = 0.0, scLsB2 = 0.0, scLsA1 = 0.0, scLsA2 = 0.0;
    double scHsB0 = 1.0, scHsB1 = 0.0, scHsB2 = 0.0, scHsA1 = 0.0, scHsA2 = 0.0;
    std::array<double, 2> scLsZ1 { 0.0, 0.0 };
    std::array<double, 2> scLsZ2 { 0.0, 0.0 };
    std::array<double, 2> scHsZ1 { 0.0, 0.0 };
    std::array<double, 2> scHsZ2 { 0.0, 0.0 };

    std::array<OptoCell, 2> cells;
    std::array<float, 2>    prevGainLinear { 1.0f, 1.0f };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> makeupGainSmoothed { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> trimGainSmoothed   { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         thresholdSmoothed  { 6.0f };
};

} // namespace complab::opto
