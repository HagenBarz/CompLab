/*
  ==============================================================================

    CompLab 670
    Source/DSP/Fc670Compressor.h

    Complete stereo/mono 670 Push-Pull Variable-Mu engine:
    - Input Gain -> 6386 Push-Pull Feedback ZDF (coupled DC Threshold 0..10)
                 -> Time Constants 1-6 (TC 5/6 Dual-Stage Auto)
                 -> Linked / Dual-Mono / Lat-Vert (Mid/Side)
                 -> LUT 6386/UTC Saturation -> Parallel Mix -> Clean Out Trim

  ==============================================================================
*/

#pragma once

#include "Fc670Cell.h"
#include <array>

namespace complab::fc670
{

struct Fc670Parameters
{
    Fc670ModelId    model        = Fc670ModelId::Vintage;
    float           inputDb      = 0.0f;  // -12..+24 dB
    float           dcThreshold  = 3.5f;  // 0..10 (coupled bias + curve steepness)
    int             timeConstant = 1;     // 0..5 -> TC 1..6
    float           scHpfHz      = 20.0f; // <= 20.5 Hz = Off
    Fc670StereoMode stereoMode   = Fc670StereoMode::Linked;
    float           mix          = 100.0f;
    float           outTrimDb    = 0.0f;  // -24..+24 dB clean post-stage trim
    bool            bypass       = false;
};

/** Authentic 6386 Push-Pull Variable-Mu Tube & UTC Transformer stage calibrated against Fairchild 670:
    - Level- & GR-responsive 6386/UTC harmonic comb (H2 leading H3 by ~5.5 dB, H5 ~10 dB below H3,
      plus rich vintage H6..H9 iron/tube tail: ~0.27% THD @ -16 dBFS -> ~0.52% THD @ -8 dBFS).
    - Zero-latency UTC transformer contour: -4.65 dB @ 30 Hz (Ph100 ~ +21.7 deg), flat mids/highs
      (+0.05 dB @ 10 kHz, +0.52 dB @ 18 kHz).
*/
class Fc670AnalogStage
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 48000.0;

        // 10 Hz DC blocker for asymmetric even (H2/H4/H6/H8) residual
        dcCoeff = static_cast<float> (std::exp (-2.0 * juce::MathConstants<double>::pi * 10.0 / sampleRate));

        // Subtle ~12 kHz LPF on harmonic residual generator (core softness & anti-aliasing)
        satLpCoeff    = static_cast<float> (std::exp (-2.0 * juce::MathConstants<double>::pi * 12000.0 / sampleRate));
        oneMinusSatLp = 1.0f - satLpCoeff;

        // 1-pole UTC transformer low-end roll-off at 39.0 Hz (-4.45 dB @ 30 Hz, Ph100 ~ +21.2 deg, 0.00 dB @ 1 kHz)
        const double hpAlpha = std::exp (-2.0 * juce::MathConstants<double>::pi * 39.0 / sampleRate);
        hpA1 = hpAlpha;
        hpB0 = 0.5 * (1.0 + hpAlpha);
        hpB1 = -hpB0;

        // Subtle UTC transformer top-end air (~20.5 kHz, Q = 0.65, +0.86 dB -> +0.06 dB @ 10 kHz, +0.52 dB @ 18 kHz)
        const double f0    = std::min (20500.0, sampleRate * 0.435);
        const double A     = std::pow (10.0, 0.86 / 40.0);
        const double w0    = 2.0 * juce::MathConstants<double>::pi * f0 / sampleRate;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * 0.65);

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

    float processSample (int ch, float xIn, float grDb, float driveScale) noexcept
    {
        const auto c = static_cast<size_t> (ch & 1);

        // 1. Bounded soft-compressed variable w in (-1, +1) for smooth H2..H5 + asymmetric iron comb H6..H9
        satLpState[c] = satLpCoeff * satLpState[c] + oneMinusSatLp * xIn;
        const float u  = satLpState[c];
        constexpr float kBeta = 2.4f;
        const float bu = kBeta * u;
        const float w  = bu / std::sqrt (1.0f + bu * bu);
        const float w2 = w * w;
        const float w3 = w2 * w;
        const float w4 = w2 * w2;
        const float w5 = w4 * w;

        // Gentle GR-coupled bias warmth on top of natural level-dependent UTC iron/tube bloom
        const float grBoost = 1.0f + 0.16f * std::clamp (grDb * 0.1f, 0.0f, 1.5f);
        const float sc      = driveScale * grBoost;

        const float c2 = sc * 0.00605f;
        const float c4 = sc * 0.00400f;
        const float c3 = sc * 0.00540f;
        const float c5 = sc * 0.00940f;

        // Asymmetric 6386/UTC iron saturation tail for authentic vintage H6..H9 presence
        constexpr float kTanh041 = 0.38847268f; // tanh(0.41)
        const float gIn      = 17.8f * u;
        const float asymSat  = complab::fastTanh (gIn - 0.41f) + kTanh041;
        const float ironComb = sc * 0.00105f * asymSat;

        const float evenRes = c2 * w2 + c4 * w4 + ironComb;
        const float oddRes  = -c3 * w3 + c5 * w5;

        const float dcFreeEven = evenRes - dcPrevIn[c] + dcCoeff * dcPrevOut[c];
        dcPrevIn[c]  = evenRes;
        dcPrevOut[c] = dcFreeEven;

        const double x = static_cast<double> (xIn + dcFreeEven + oddRes);

        // 2. UTC transformer sub-bass roll-off & subtle HF air contour (double precision, 0 smp latency)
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

/** Subtle 1-pole 74 Hz intrinsic sidechain driver-transformer roll-off in 670 Vintage
    (compensates the 40 Hz audio transformer HPF so net 50 Hz..8 kHz compression stays balanced).
*/
class IntrinsicScHpf670
{
public:
    void prepare (double sr) noexcept
    {
        const double alpha = std::exp (-2.0 * juce::MathConstants<double>::pi * 74.0 / std::max (8000.0, sr));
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

class Fc670Compressor
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/) noexcept
    {
        sampleRate     = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        currentModelId = Fc670ModelId::Vintage;
        profile        = getFc670ModelProfile (currentModelId);

        sidechainFilter.prepare (sampleRate);
        intrinsicScHpf.prepare  (sampleRate);
        analogStage.prepare     (sampleRate);
        dryWetMixer.prepare     (sampleRate, 0.02f);

        for (auto& cell : cells)
            cell.prepare (sampleRate, profile);

        inputGainSmoothed.reset (sampleRate, 0.015);
        inputGainSmoothed.setCurrentAndTargetValue (1.0f);

        dcThresholdSmoothed.reset (sampleRate, 0.015);
        dcThresholdSmoothed.setCurrentAndTargetValue (3.5f);

        trimGainSmoothed.reset (sampleRate, 0.015);
        trimGainSmoothed.setCurrentAndTargetValue (1.0f);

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
                  const Fc670Parameters& params,
                  complab::MeterData& meterData) noexcept
    {
        const int numChannels = std::min (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (params.model != currentModelId)
        {
            currentModelId = params.model;
            profile        = getFc670ModelProfile (currentModelId);
            for (auto& cell : cells)
                cell.setProfile (profile);
        }

        for (auto& cell : cells)
            cell.setTimeConstant (params.timeConstant);

        sidechainFilter.setHighPassFrequency (params.scHpfHz);
        sidechainFilter.setEmphasis (0.0f);

        inputGainSmoothed.setTargetValue   (complab::dbToGain (std::clamp (params.inputDb,   -12.0f, 24.0f)));
        dcThresholdSmoothed.setTargetValue (std::clamp (params.dcThreshold, 0.0f, 10.0f));
        trimGainSmoothed.setTargetValue    (complab::dbToGain (std::clamp (params.outTrimDb, -24.0f, 24.0f)));
        dryWetMixer.setMix                 (params.mix * 0.01f);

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
                (void) dcThresholdSmoothed.getNextValue();
                (void) trimGainSmoothed.getNextValue();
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

        if (profile.analogColor)
            processLoop<true> (left, right, extL, extR, numSamples, isStereo, params.stereoMode, meterData);
        else
            processLoop<false> (left, right, extL, extR, numSamples, isStereo, params.stereoMode, meterData);
    }

private:
    template <bool AnalogColor>
    void processLoop (float* left,
                      float* right,
                      const float* extL,
                      const float* extR,
                      int numSamples,
                      bool isStereo,
                      Fc670StereoMode stereoMode,
                      complab::MeterData& meterData) noexcept
    {
        float inSumSqL  = 0.0f;
        float inSumSqR  = 0.0f;
        float outSumSqL = 0.0f;
        float outSumSqR = 0.0f;
        float maxGrDb   = 0.0f;

        const float driveScale = profile.tubeDriveScale;

        auto conditionSc = [this] (int ch, float x) noexcept -> float
        {
            float y = sidechainFilter.processSample (ch, x);
            if constexpr (AnalogColor)
                y = intrinsicScHpf.processSample (ch, y);
            return y;
        };

        auto applyAnalog = [this, driveScale] (int ch, float x, float grDb) noexcept -> float
        {
            if constexpr (AnalogColor)
                return analogStage.processSample (ch, x, grDb, driveScale);
            else
                return x;
        };

        if (isStereo && stereoMode == Fc670StereoMode::Linked)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                const float dryR = right[i];

                inSumSqL += dryL * dryL;
                inSumSqR += dryR * dryR;

                const float inGain   = inputGainSmoothed.getNextValue();
                const float dcThr    = dcThresholdSmoothed.getNextValue();
                const float trimGain = trimGainSmoothed.getNextValue();
                const float wetMix   = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float drivenR = dryR * inGain;

                const float scL     = conditionSc (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);
                const float scR     = conditionSc (1, (extR != nullptr) ? (extR[i] * inGain) : drivenR);
                // Authentic 670 diode-OR control-bus Stereo Link (hard-panned hits trigger full GR)
                const float scPower = std::max (scL * scL, scR * scR);

                const float gain = cells[0].processPowerSample (scPower, dcThr, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float wetL = applyAnalog (0, drivenL * gain, grDb);
                const float wetR = applyAnalog (1, drivenR * gain, grDb);

                const float outL = complab::DryWetMixer::blend (dryL, wetL, wetMix) * trimGain;
                const float outR = complab::DryWetMixer::blend (dryR, wetR, wetMix) * trimGain;

                left[i]  = outL;
                right[i] = outR;

                outSumSqL += outL * outL;
                outSumSqR += outR * outR;
            }
        }
        else if (isStereo && stereoMode == Fc670StereoMode::LatVert)
        {
            constexpr float kInvSqrt2 = 0.7071067811865475f;

            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                const float dryR = right[i];

                inSumSqL += dryL * dryL;
                inSumSqR += dryR * dryR;

                const float inGain   = inputGainSmoothed.getNextValue();
                const float dcThr    = dcThresholdSmoothed.getNextValue();
                const float trimGain = trimGainSmoothed.getNextValue();
                const float wetMix   = dryWetMixer.getNextMixValue();

                const float midIn  = kInvSqrt2 * (dryL + dryR) * inGain;
                const float sideIn = kInvSqrt2 * (dryL - dryR) * inGain;

                const float scMidIn  = (extL != nullptr) ? (kInvSqrt2 * (extL[i] + extR[i]) * inGain) : midIn;
                const float scSideIn = (extL != nullptr) ? (kInvSqrt2 * (extL[i] - extR[i]) * inGain) : sideIn;

                const float scMid  = conditionSc (0, scMidIn);
                const float scSide = conditionSc (1, scSideIn);

                const float gainMid  = cells[0].processPowerSample (scMid * scMid,   dcThr, true);
                const float gainSide = cells[1].processPowerSample (scSide * scSide, dcThr, true);
                const float grMid    = cells[0].getCurrentGainReductionDb();
                const float grSide   = cells[1].getCurrentGainReductionDb();

                maxGrDb = std::max (maxGrDb, std::max (grMid, grSide));

                const float midWet  = applyAnalog (0, midIn  * gainMid,  grMid);
                const float sideWet = applyAnalog (1, sideIn * gainSide, grSide);

                const float wetL = kInvSqrt2 * (midWet + sideWet);
                const float wetR = kInvSqrt2 * (midWet - sideWet);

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
            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                const float dryR = right[i];

                inSumSqL += dryL * dryL;
                inSumSqR += dryR * dryR;

                const float inGain   = inputGainSmoothed.getNextValue();
                const float dcThr    = dcThresholdSmoothed.getNextValue();
                const float trimGain = trimGainSmoothed.getNextValue();
                const float wetMix   = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float drivenR = dryR * inGain;

                const float scL = conditionSc (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);
                const float scR = conditionSc (1, (extR != nullptr) ? (extR[i] * inGain) : drivenR);

                const float gainL = cells[0].processPowerSample (scL * scL, dcThr, true);
                const float gainR = cells[1].processPowerSample (scR * scR, dcThr, true);
                const float grL   = cells[0].getCurrentGainReductionDb();
                const float grR   = cells[1].getCurrentGainReductionDb();

                maxGrDb = std::max (maxGrDb, std::max (grL, grR));

                const float wetL = applyAnalog (0, drivenL * gainL, grL);
                const float wetR = applyAnalog (1, drivenR * gainR, grR);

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
            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                inSumSqL += dryL * dryL;

                const float inGain   = inputGainSmoothed.getNextValue();
                const float dcThr    = dcThresholdSmoothed.getNextValue();
                const float trimGain = trimGainSmoothed.getNextValue();
                const float wetMix   = dryWetMixer.getNextMixValue();

                const float drivenL = dryL * inGain;
                const float scL     = conditionSc (0, (extL != nullptr) ? (extL[i] * inGain) : drivenL);

                const float gain = cells[0].processPowerSample (scL * scL, dcThr, true);
                const float grDb = cells[0].getCurrentGainReductionDb();
                maxGrDb = std::max (maxGrDb, grDb);

                const float wetL = applyAnalog (0, drivenL * gain, grDb);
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

    double            sampleRate     = 44100.0;
    Fc670ModelId      currentModelId = Fc670ModelId::Vintage;
    Fc670ModelProfile profile;

    complab::SidechainFilter sidechainFilter;
    IntrinsicScHpf670        intrinsicScHpf;
    Fc670AnalogStage         analogStage;
    complab::DryWetMixer     dryWetMixer;

    std::array<Fc670Cell, 2> cells;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inputGainSmoothed   { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         dcThresholdSmoothed { 3.5f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> trimGainSmoothed    { 1.0f };
};

} // namespace complab::fc670
