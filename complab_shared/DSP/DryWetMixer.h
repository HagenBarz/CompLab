/*
  ==============================================================================

    CompLab Shared Core
    DSP/DryWetMixer.h

    Smoothed linear dry/wet mixer for parallel compression.

  ==============================================================================
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>

namespace complab
{

class DryWetMixer
{
public:
    void prepare (double sampleRate, float smoothingSeconds = 0.02f) noexcept
    {
        mixSmoothed.reset (sampleRate, static_cast<double> (smoothingSeconds));
        mixSmoothed.setCurrentAndTargetValue (1.0f);
    }

    void reset() noexcept
    {
        mixSmoothed.setCurrentAndTargetValue (mixSmoothed.getTargetValue());
    }

    /** wetAmount in [0.0, 1.0] (0 = 100% dry, 1 = 100% wet). */
    void setMix (float wetAmount) noexcept
    {
        mixSmoothed.setTargetValue (std::clamp (wetAmount, 0.0f, 1.0f));
    }

    float getNextMixValue() noexcept
    {
        return mixSmoothed.getNextValue();
    }

    static float blend (float dry, float wet, float wetMix) noexcept
    {
        return dry + wetMix * (wet - dry);
    }

private:
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSmoothed { 1.0f };
};

} // namespace complab
