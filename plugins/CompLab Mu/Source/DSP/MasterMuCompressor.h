/*
  ==============================================================================

    CompLab Mu
    Source/DSP/MasterMuCompressor.h

    Complete stereo/mono Mastering Variable-Mu compressor engine:
    - 4 calibrated models (Mastering Tube, Iron Tube, Vintage 60s Mu, Modern Mu)
    - Input -> Internal SC Contour + Threshold + Comp/Limit + Attack/Recovery ->
      Output -> 64-bit MasterMuAnalogStage (0 latency)
    - Peak-linked Stereo, Dual-Mono, and Mid/Side (M/S) mastering modes

  ==============================================================================
*/

#pragma once

#include "MasterMuAnalogStage.h"
#include "MasterMuCell.h"
#include <array>
#include <cmath>

namespace complab::mu
{

struct MasterMuParameters
{
    MuModelId    model        = MuModelId::Mastering_Tube;
    float        inputDb      = 0.0f;   // -12..+24 dB
    float        outputDb     = 0.0f;   // -24..+24 dB
    float        thresholdDb  = -16.0f; // -30..0 dB
    bool         limitMode    = false;
    float        attackNorm   = 0.35f;  // 0..1 mapped to model's attack ms range
    float        recoveryNorm = 0.35f;  // 0..1 mapped to model's recovery ms range
    float        scHpfHz      = 20.0f;
    float        mix          = 100.0f;
    MuStereoMode stereoMode   = MuStereoMode::Linked;
    bool         bypass       = false;
};

class MasterMuCompressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = MuModelId::Mastering_Tube;
        profile        = getMuModelProfile (currentModelId);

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

        thresholdSmoothed.reset (sampleRate, 0.015);
        thresholdSmoothed.setCurrentAndTargetValue (-16.0f);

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
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const MasterMuParameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getMuModelProfile (currentModelId);
            analogStage.setProfile (profile);
            updateInternalScFilters();
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setControls (params.limitMode, params.attackNorm, params.recoveryNorm);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        inputGainSmoothed.setTargetValue  (complab::dbToGain (std::clamp (params.inputDb,     -12.0f, 24.0f)));
        outputGainSmoothed.setTargetValue (complab::dbToGain (std::clamp (params.outputDb,    -24.0f, 24.0f)));
        thresholdSmoothed.setTargetValue  (std::clamp (params.thresholdDb, -30.0f, 0.0f));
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
                (void) thresholdSmoothed.getNextValue();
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

        if (analogStage.isActive())
            processLoop<true>  (left, right, extL, extR, numSamples, isStereo, params.stereoMode, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, params.stereoMode, meterData);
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
                      MuStereoMode stereoMode,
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

        if (isStereo && stereoMode == MuStereoMode::Linked)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                const float dryR = right[i];

                inSumSqL += dryL * dryL;
                inSumSqR += dryR * dryR;

                const float inGain      = inputGainSmoothed.getNextValue();
                const float outGain     = outputGainSmoothed.getNextValue();
                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float drivenR = dryR * inGain;

                const float scL     = filterDetectorSidechain (0, (extL != nullptr) ? extL[i] : drivenL);
                const float scR     = filterDetectorSidechain (1, (extR != nullptr) ? extR[i] : drivenR);
                // Peak-linked mastering stereo bus (zero image shift on single-sided bursts)
                const float scPower = std::max (scL * scL, scR * scR);

                const float gain = cells[0].processPowerSample (scPower, thresholdDb, true);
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
        else if (isStereo && stereoMode == MuStereoMode::MidSide)
        {
            constexpr float kInvSqrt2 = 0.7071067811865475f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                const float dryR = right[i];

                inSumSqL += dryL * dryL;
                inSumSqR += dryR * dryR;

                const float inGain      = inputGainSmoothed.getNextValue();
                const float outGain     = outputGainSmoothed.getNextValue();
                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float midIn  = kInvSqrt2 * (dryL + dryR) * inGain;
                const float sideIn = kInvSqrt2 * (dryL - dryR) * inGain;

                const float scMidIn  = (extL != nullptr) ? (kInvSqrt2 * (extL[i] + extR[i])) : midIn;
                const float scSideIn = (extL != nullptr) ? (kInvSqrt2 * (extL[i] - extR[i])) : sideIn;

                const float scMid  = filterDetectorSidechain (0, scMidIn);
                const float scSide = filterDetectorSidechain (1, scSideIn);

                const float gainMid  = cells[0].processPowerSample (scMid * scMid,   thresholdDb, true);
                const float gainSide = cells[1].processPowerSample (scSide * scSide, thresholdDb, true);
                const float grMid    = cells[0].getCurrentGainReductionDb();
                const float grSide   = cells[1].getCurrentGainReductionDb();

                maxGrDb = std::max (maxGrDb, std::max (grMid, grSide));

                const float midWet  = applyAnalog (0, midIn  * gainMid  * outGain, grMid);
                const float sideWet = applyAnalog (1, sideIn * gainSide * outGain, grSide);

                const float wetL = kInvSqrt2 * (midWet + sideWet);
                const float wetR = kInvSqrt2 * (midWet - sideWet);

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

                const float inGain      = inputGainSmoothed.getNextValue();
                const float outGain     = outputGainSmoothed.getNextValue();
                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float drivenR = dryR * inGain;

                const float scL = filterDetectorSidechain (0, (extL != nullptr) ? extL[i] : drivenL);
                const float scR = filterDetectorSidechain (1, (extR != nullptr) ? extR[i] : drivenR);

                const float gainL = cells[0].processPowerSample (scL * scL, thresholdDb, true);
                const float gainR = cells[1].processPowerSample (scR * scR, thresholdDb, true);
                const float grL   = cells[0].getCurrentGainReductionDb();
                const float grR   = cells[1].getCurrentGainReductionDb();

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

                const float inGain      = inputGainSmoothed.getNextValue();
                const float outGain     = outputGainSmoothed.getNextValue();
                const float thresholdDb = thresholdSmoothed.getNextValue();
                const float wetMix      = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float scL     = filterDetectorSidechain (0, (extL != nullptr) ? extL[i] : drivenL);

                const float gain = cells[0].processPowerSample (scL * scL, thresholdDb, true);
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

    double         sampleRate     = 44100.0;
    MuModelId      currentModelId = MuModelId::Mastering_Tube;
    MuModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    MasterMuAnalogStage      analogStage;
    complab::DryWetMixer     dryWetMixer;

    bool   hasIntScLow  = false;
    bool   hasIntScHigh = false;
    double scLsB0 = 1.0, scLsB1 = 0.0, scLsB2 = 0.0, scLsA1 = 0.0, scLsA2 = 0.0;
    double scHsB0 = 1.0, scHsB1 = 0.0, scHsB2 = 0.0, scHsA1 = 0.0, scHsA2 = 0.0;
    std::array<double, 2> scLsZ1 { 0.0, 0.0 };
    std::array<double, 2> scLsZ2 { 0.0, 0.0 };
    std::array<double, 2> scHsZ1 { 0.0, 0.0 };
    std::array<double, 2> scHsZ2 { 0.0, 0.0 };

    std::array<MasterMuCell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inputGainSmoothed  { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGainSmoothed { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         thresholdSmoothed  { -16.0f };
};

} // namespace complab::mu
