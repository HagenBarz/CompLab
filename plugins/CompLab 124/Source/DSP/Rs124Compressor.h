/*
  ==============================================================================

    CompLab 124
    Source/DSP/Rs124Compressor.h

    Complete stereo/mono EMI RS124 / Altec 436B 6BC8 Variable-Mu engine:
    - Passive Input Control (0..10) -> 6BC8 Feedback Vari-Mu ZDF
      (fixed threshold, HOLD 0..10, calibrated Attack 5..60 ms, 6-step Recovery)
      -> GR-coupled 6BC8 Tube Stage (pure H2 bias shift + subtle H3/H5)
      -> Zero-Latency RS124 Transformer Contour (-0.38 dB @ 30 Hz, silky HF air)
      -> Clean Passive Output Attenuator (-24..+24 dB) -> Parallel Mix -> VU

  ==============================================================================
*/

#pragma once

#include "Rs124Cell.h"
#include <array>
#include <algorithm>
#include <cmath>

namespace complab::rs124
{

struct Rs124Parameters
{
    Rs124ModelId        model       = Rs124ModelId::RS124_Studio;
    float               inputDial   = 5.0f;  // Authentic 0.0..10.0 input control
    float               outputDb    = 0.0f;  // -24..+24 dB clean passive attenuator
    float               holdDial    = 0.0f;  // 0..10
    float               attackMs    = 14.5f; // 5..60 ms effective attack
    int                 recoveryIdx = 2;     // 0..5 -> Recovery 1..6
    bool                superFuse   = false; // Abbey Road 250 mA Super Fuse mod
    float               scHpfHz     = 20.0f; // <= 20.5 Hz = Off
    float               mix         = 100.0f;
    complab::StereoMode stereoMode  = complab::StereoMode::Linked;
    bool                bypass      = false;
};

/** Authentic 6BC8 Variable-Mu tube & transformer stage calibrated against Abbey Road RS124:
    - Normal: GR-coupled H2-dominant 6BC8 warmth (~0.02% clean -> ~0.21% @ 19 dB GR:
      H2 ~ -53.8 dBc, H3 ~ -73.7 dBc, H4 ~ -89.8 dBc, H5 ~ -82.5 dBc).
    - Super Fuse: Rich odd-harmonic tube bite (~0.37% @ 19.7 dB GR:
      H2 ~ -54.7 dBc, H3 ~ -50.1 dBc, H4 ~ -75.4 dBc, H5 ~ -61.3 dBc).
    - Zero-latency output transformer contour: -0.38 dB @ 30 Hz, +1.3 dB @ 10 kHz, +4.7 dB @ 18 kHz.
*/
class Rs124AnalogStage
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 48000.0;

        // 10 Hz DC blocker for asymmetric even (H2/H4) residual
        dcCoeff = static_cast<float> (std::exp (-2.0 * juce::MathConstants<double>::pi * 10.0 / sampleRate));

        // Subtle ~12 kHz LPF on harmonic residual generator (anti-aliasing & core softness)
        satLpCoeff    = static_cast<float> (std::exp (-2.0 * juce::MathConstants<double>::pi * 12000.0 / sampleRate));
        oneMinusSatLp = 1.0f - satLpCoeff;

        // 1-pole transformer sub-bass roll-off at 9.0 Hz (-0.38 dB @ 30 Hz, 0.00 dB @ 1 kHz)
        const double hpAlpha = std::exp (-2.0 * juce::MathConstants<double>::pi * 9.0 / sampleRate);
        hpA1 = hpAlpha;
        hpB0 = 0.5 * (1.0 + hpAlpha);
        hpB1 = -hpB0;

        // Silky HF transformer air resonance (~19.8 kHz, Q = 0.44, +5.1 dB -> +1.3 dB @ 10 kHz, +4.7 dB @ 18 kHz)
        const double f0    = std::min (19800.0, sampleRate * 0.435);
        const double A     = std::pow (10.0, 5.10 / 40.0);
        const double w0    = 2.0 * juce::MathConstants<double>::pi * f0 / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * 0.44);

        const double invA0 = 1.0 / (1.0 + alpha / A);
        pkB0 = (1.0 + alpha * A) * invA0;
        pkB1 = (-2.0 * cosW0) * invA0;
        pkB2 = (1.0 - alpha * A) * invA0;
        pkA1 = (-2.0 * cosW0) * invA0;
        pkA2 = (1.0 - alpha / A) * invA0;

        reset();
    }

    void reset() noexcept
    {
        satLpState.fill (0.0f);
        dcPrevIn.fill   (0.0f);
        dcPrevOut.fill  (0.0f);
        hpX1.fill (0.0);
        hpY1.fill (0.0);
        pkZ1.fill (0.0);
        pkZ2.fill (0.0);
    }

    /** Processes one sample through the 6BC8 Vari-Mu tube stage + output transformer.
        `grDb` is the current positive gain reduction in dB (drives authentic Vari-Mu bias shift).
    */
    float processSample (int ch, float xIn, float grDb, float driveScale, bool superFuse) noexcept
    {
        const auto c = static_cast<size_t> (ch & 1);

        // 1. Soft-compressed bounded variable w in (-1, +1) so H2..H5 stay well-conditioned at all levels
        satLpState[c] = satLpCoeff * satLpState[c] + oneMinusSatLp * xIn;
        const float u  = satLpState[c];
        constexpr float kBeta = 3.2f;
        const float bu = kBeta * u;
        const float w  = bu / std::sqrt (1.0f + bu * bu);
        const float w2 = w * w;
        const float w3 = w2 * w;
        const float w4 = w2 * w2;
        const float w5 = w4 * w;

        // 6BC8 Vari-Mu bias shift: smooth bloom with deeper GR
        const float grNorm = std::clamp (grDb * (1.0f / 19.3f), 0.0f, 1.4f);
        const float grSq   = grNorm * grNorm;

        float c2 = 0.0f;
        float c3 = 0.0f;
        float c4 = 0.0f;
        float c5 = 0.0f;
        float upperComb = 0.0f;

        if (superFuse)
        {
            // Smash mod: strong odd-order (H3 ~ -50.1 dBc > H2 ~ -54.7 dBc, H4 ~ -75.4, H5 ~ -61.3)
            // plus asymmetric tube grid-current conduction comb generating upper odd/even harmonics
            // (H7 > H6, H9 > H8, H11, H13) across the upper spectrum.
            const float sfScale = driveScale * (0.18f + 0.82f * grNorm);
            c2 = driveScale * (0.00034f + 0.00222f * grSq);
            c4 = -sfScale * 0.00045f;
            c3 = sfScale * 0.02580f;
            c5 = sfScale * 0.03550f;

            // Sharper asymmetric grid-current saturation residual (DC-blocked together with evenRes)
            constexpr float kTanh014 = 0.13909245f; // tanh(0.14)
            const float gIn     = 16.5f * u;
            const float asymSat = complab::fastTanh (gIn - 0.14f) + kTanh014;
            upperComb = sfScale * 0.00062f * asymSat;
        }
        else
        {
            // Normal RS124: H2-dominant warmth (~-53.8 dBc), H3 (~-73.7), H4 (~-89.8), H5 (~-82.5)
            // with subtle upper tube-core harmonic tail (H6..H9).
            c2 = driveScale * (0.00029f + 0.00246f * grSq);
            c4 = driveScale * (0.00024f + 0.00238f * grSq);
            c3 = driveScale * (0.00040f + 0.00295f * grSq);
            c5 = driveScale * (0.00038f + 0.00960f * grSq);

            constexpr float kTanh016 = 0.15864850f; // tanh(0.16)
            const float gIn = 12.5f * u;
            upperComb = driveScale * (0.00012f * grSq) * (complab::fastTanh (gIn - 0.16f) + kTanh016);
        }

        // Even residual + asymmetric grid-current comb (DC-blocked) + Odd residual (H3 + H5)
        const float evenRes = c2 * w2 + c4 * w4 + upperComb;
        const float oddRes  = -c3 * w3 + c5 * w5;

        const float dcFreeEven = evenRes - dcPrevIn[c] + dcCoeff * dcPrevOut[c];
        dcPrevIn[c]  = evenRes;
        dcPrevOut[c] = dcFreeEven;

        const double x = static_cast<double> (xIn + dcFreeEven + oddRes);

        // 2. Output transformer low roll-off & silky HF air contour (double precision)
        const double hp = hpB0 * x + hpB1 * hpX1[c] + hpA1 * hpY1[c];
        hpX1[c] = x;
        hpY1[c] = hp;

        const double y = pkB0 * hp + pkZ1[c];
        pkZ1[c] = pkB1 * hp - pkA1 * y + pkZ2[c];
        pkZ2[c] = pkB2 * hp - pkA2 * y;

        return static_cast<float> (y);
    }

private:
    double sampleRate    = 48000.0;
    float  dcCoeff       = 0.9987f;
    float  satLpCoeff    = 0.20f;
    float  oneMinusSatLp = 0.80f;

    double hpB0 = 1.0, hpB1 = 0.0, hpA1 = 0.0;
    double pkB0 = 1.0, pkB1 = 0.0, pkB2 = 0.0, pkA1 = 0.0, pkA2 = 0.0;

    std::array<float,  2> satLpState {};
    std::array<float,  2> dcPrevIn {};
    std::array<float,  2> dcPrevOut {};
    std::array<double, 2> hpX1 {};
    std::array<double, 2> hpY1 {};
    std::array<double, 2> pkZ1 {};
    std::array<double, 2> pkZ2 {};
};

/** Subtle 1-pole 62 Hz intrinsic input-transformer roll-off in the RS124 sidechain detector. */
class IntrinsicScHpf
{
public:
    void prepare (double sr) noexcept
    {
        const double alpha = std::exp (-2.0 * juce::MathConstants<double>::pi * 62.0 / std::max (8000.0, sr));
        a1 = static_cast<float> (alpha);
        b0 = static_cast<float> (0.5 * (1.0 + alpha));
        reset();
    }

    void reset() noexcept
    {
        x1.fill (0.0f);
        y1.fill (0.0f);
    }

    float processSample (int ch, float x) noexcept
    {
        const auto c = static_cast<size_t> (ch & 1);
        const float y = b0 * (x - x1[c]) + a1 * y1[c];
        x1[c] = x;
        y1[c] = y;
        return y;
    }

private:
    float b0 = 1.0f, a1 = 0.0f;
    std::array<float, 2> x1 {};
    std::array<float, 2> y1 {};
};

class Rs124Compressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = Rs124ModelId::RS124_Studio;
        profile        = getRs124ModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        intrinsicScHpf.prepare  (sampleRate);
        analogStage.prepare     (sampleRate);
        dryWetMixer.prepare     (sampleRate, 0.02f);

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        inputGainSmoothed.reset (sampleRate, 0.015);
        inputGainSmoothed.setCurrentAndTargetValue (inputDialToLinearGain (5.0f));

        internalGainSmoothed.reset (sampleRate, 0.015);
        internalGainSmoothed.setCurrentAndTargetValue (complab::dbToGain (profile.internalGainDb));

        outputGainSmoothed.reset (sampleRate, 0.015);
        outputGainSmoothed.setCurrentAndTargetValue (1.0f);

        reset();
    }

    void reset() noexcept
    {
        sidechainFilter.reset();
        intrinsicScHpf.reset();
        analogStage.reset();
        dryWetMixer.reset();

        for (auto& cell : cells)
            cell.reset();
    }

    void process (juce::AudioBuffer<float>& buffer,
                  const juce::AudioBuffer<float>* extSidechain,
                  const Rs124Parameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getRs124ModelProfile (currentModelId);
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setControls (params.attackMs, params.recoveryIdx, params.holdDial, params.superFuse);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        const float stageGainDb = profile.internalGainDb + (params.superFuse ? 1.92f : 0.0f);
        inputGainSmoothed.setTargetValue    (inputDialToLinearGain (params.inputDial));
        internalGainSmoothed.setTargetValue (complab::dbToGain (stageGainDb));
        outputGainSmoothed.setTargetValue   (complab::dbToGain (std::clamp (params.outputDb, -24.0f, 24.0f)));
        dryWetMixer.setMix                  (params.mix * 0.01f);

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
            float outPeak  = 0.0f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float xL = left[i];
                const float xR = (right != nullptr) ? right[i] : xL;

                inSumSqL += xL * xL;
                inSumSqR += xR * xR;
                outPeak   = std::max (outPeak, std::max (std::abs (xL), std::abs (xR)));

                (void) inputGainSmoothed.getNextValue();
                (void) internalGainSmoothed.getNextValue();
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
            meterData.updateOutputPeak (outPeak);
            return;
        }

        const bool isStereo = (right != nullptr);
        const bool isLinked = (! isStereo) || (params.stereoMode == complab::StereoMode::Linked);

        if (profile.analogColor)
            processLoop<true> (left, right, extL, extR, numSamples, isStereo, isLinked, params.superFuse, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, isLinked, params.superFuse, meterData);
    }

private:
    template <bool AnalogColor>
    void processLoop (float* left,
                      float* right,
                      const float* extL,
                      const float* extR,
                      int numSamples,
                      bool isStereo,
                      bool isLinked,
                      bool superFuse,
                      complab::MeterData& meterData) noexcept
    {
        float inSumSqL  = 0.0f;
        float inSumSqR  = 0.0f;
        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float outPeak   = 0.0f;
        float maxGrDb   = 0.0f;

        const float driveScale = profile.tubeDriveScale;

        auto conditionSc = [this] (int ch, float x) noexcept -> float
        {
            float y = sidechainFilter.processSample (ch, x);
            if constexpr (AnalogColor)
                y = intrinsicScHpf.processSample (ch, y);
            return y;
        };

        auto applyAnalogStage = [this, driveScale, superFuse] (int ch, float x, float grDb) noexcept -> float
        {
            if constexpr (AnalogColor)
                return analogStage.processSample (ch, x, grDb, driveScale, superFuse);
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

                const float inGain       = inputGainSmoothed.getNextValue();
                const float internalGain = internalGainSmoothed.getNextValue();
                const float outGain      = outputGainSmoothed.getNextValue();
                const float wetMix       = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float drivenR = dryR * inGain;

                const float scL     = conditionSc (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);
                const float scR     = conditionSc (1, (extR != nullptr) ? (extR[i] * inGain) : drivenR);
                const float scPower = 0.5f * (scL * scL + scR * scR);

                const float gain = cells[0].processPowerSample (scPower, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float preOutGain = gain * internalGain;
                const float wetL       = applyAnalogStage (0, drivenL * preOutGain, grDb) * outGain;
                const float wetR       = applyAnalogStage (1, drivenR * preOutGain, grDb) * outGain;

                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix);
                const float outR = complab::DryWetMixer::blend (dryR, wetR, wetMix);

                left[i]  = outL;
                right[i] = outR;

                outSumSqL += outL * outL;
                outSumSqR += outR * outR;
                outPeak    = std::max (outPeak, std::max (std::abs (outL), std::abs (outR)));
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

                const float inGain       = inputGainSmoothed.getNextValue();
                const float internalGain = internalGainSmoothed.getNextValue();
                const float outGain      = outputGainSmoothed.getNextValue();
                const float wetMix       = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float drivenR = dryR * inGain;

                const float scL = conditionSc (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);
                const float scR = conditionSc (1, (extR != nullptr) ? (extR[i] * inGain) : drivenR);

                const float gainL = cells[0].processPowerSample (scL * scL, true);
                const float gainR = cells[1].processPowerSample (scR * scR, true);
                const float grL   = cells[0].getCurrentGainReductionDb();
                const float grR   = cells[1].getCurrentGainReductionDb();

                maxGrDb = std::max (maxGrDb, std::max (grL, grR));

                const float wetL = applyAnalogStage (0, drivenL * gainL * internalGain, grL) * outGain;
                const float wetR = applyAnalogStage (1, drivenR * gainR * internalGain, grR) * outGain;

                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix);
                const float outR = complab::DryWetMixer::blend (dryR, wetR, wetMix);

                left[i]  = outL;
                right[i] = outR;

                outSumSqL += outL * outL;
                outSumSqR += outR * outR;
                outPeak    = std::max (outPeak, std::max (std::abs (outL), std::abs (outR)));
            }
        }
        else
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                inSumSqL += dryL * dryL;

                const float inGain       = inputGainSmoothed.getNextValue();
                const float internalGain = internalGainSmoothed.getNextValue();
                const float outGain      = outputGainSmoothed.getNextValue();
                const float wetMix       = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float scL     = conditionSc (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);

                const float gain = cells[0].processPowerSample (scL * scL, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float wetL = applyAnalogStage (0, drivenL * gain * internalGain, grDb) * outGain;
                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix);
                left[i]  = outL;
                outSumSqL += outL * outL;
                outPeak    = std::max (outPeak, std::abs (outL));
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
        meterData.updateOutputPeak (outPeak);
    }

    double            sampleRate     = 44100.0;
    Rs124ModelId      currentModelId = Rs124ModelId::RS124_Studio;
    Rs124ModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    IntrinsicScHpf           intrinsicScHpf;
    Rs124AnalogStage         analogStage;
    complab::DryWetMixer     dryWetMixer;

    std::array<Rs124Cell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         inputGainSmoothed    { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> internalGainSmoothed { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGainSmoothed   { 1.0f };
};

} // namespace complab::rs124
