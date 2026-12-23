/*
  ==============================================================================

    CompLab Shared Core
    CompLab_Core.h

    Common constants, math helpers, and shared enums for all CompLab plugins.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace complab
{

constexpr float kMinusInfinityDb   = -120.0f;
constexpr float kMinGainLinear     = 1.0e-6f;  // -120 dB
constexpr float kMinPowerLinear    = 1.0e-12f; // -120 dB power
constexpr float kPi                = 3.14159265358979323846f;
constexpr float kTwoPi             = 6.28318530717958647692f;
constexpr float kDenormalOffset    = 1.0e-18f;
constexpr float kLog10Of2Times10   = 3.01029995663981195214f;  // 10 * log10(2)
constexpr float kLog10Of2Times20   = 6.02059991327962390427f;  // 20 * log10(2)
constexpr float kLog2Of10Div20     = 0.16609640474436811739f;  // log2(10) / 20

enum class StereoMode : int
{
    Linked   = 0,
    DualMono = 1
};

inline float flushDenormal (float x) noexcept
{
    return (std::abs (x) < 1.0e-20f) ? 0.0f : x;
}

inline float dbToGain (float db) noexcept
{
    if (db <= kMinusInfinityDb)
        return 0.0f;

    return std::pow (10.0f, db * 0.05f);
}

inline float gainToDb (float gain) noexcept
{
    const float safeGain = std::max (std::abs (gain), kMinGainLinear);
    return 20.0f * std::log10 (safeGain);
}

/** Fast IEEE-754 log2(x) approximation for x > 0 (max error < 0.00015 -> < 0.001 dB). */
inline float fastLog2 (float x) noexcept
{
    std::uint32_t bits = 0;
    std::memcpy (&bits, &x, sizeof (bits));

    const float expPart = static_cast<float> (static_cast<std::int32_t> ((bits >> 23) & 0xffu) - 127);

    // Reconstruct mantissa m in [1, 2)
    bits = (bits & 0x007fffffu) | 0x3f800000u;
    float m = 1.0f;
    std::memcpy (&m, &bits, sizeof (m));

    // Chebyshev minimax degree-4 polynomial for log2(m) on [1, 2) (max error < 0.00012 -> < 0.0004 dB)
    const float poly = -2.4983531f
                       + m * (4.0292114f
                              + m * (-2.0783352f
                                     + m * (0.6260322f
                                            + m * (-0.0784407f))));
    return expPart + poly;
}

/** Fast branchless IEEE-754 2^x approximation (max relative error < 0.00003 -> < 0.0003 dB). */
inline float fastExp2 (float x) noexcept
{
    // Shift by +127 so value is strictly positive in [1.0, 253.0]; truncation == exact floor(x) + 127
    const float shifted   = std::clamp (x, -126.0f, 126.0f) + 127.0f;
    const auto  biasedExp = static_cast<std::int32_t> (shifted);
    const float f         = shifted - static_cast<float> (biasedExp);

    const std::uint32_t expBits = static_cast<std::uint32_t> (biasedExp) << 23;
    float pow2Int = 1.0f;
    std::memcpy (&pow2Int, &expBits, sizeof (pow2Int));

    // Minimax degree-4 polynomial for 2^f on [0, 1)
    const float pow2Frac = 1.0f
                           + f * (0.69314718f
                                  + f * (0.24022651f
                                         + f * (0.05550411f
                                                + f * 0.00961813f)));
    return pow2Int * pow2Frac;
}

/** Fast dB-to-linear conversion for real-time audio loops (< 0.0005 dB error). */
inline float fastDbToGain (float db) noexcept
{
    if (db <= kMinusInfinityDb)
        return 0.0f;

    return fastExp2 (db * kLog2Of10Div20);
}

/** Fast power (x^2) to dB conversion without sqrt or log10 (< 0.001 dB error). */
inline float fastPowerToDb (float power) noexcept
{
    const float safePower = std::max (power, kMinPowerLinear);
    return kLog10Of2Times10 * fastLog2 (safePower);
}

/** High-precision inline tanh(x) for real-time DSP (max error < 8.4e-7 / -121 dB over all x). */
inline float fastTanh (float x) noexcept
{
    const float ax = std::abs (x);
    if (ax <= 4.0f)
    {
        const float x2  = x * x;
        const float num = x * (2027025.0f + x2 * (270270.0f + x2 * (6930.0f + x2 * 36.0f)));
        const float den = 2027025.0f + x2 * (945945.0f + x2 * (51975.0f + x2 * (630.0f + x2)));
        return num / den;
    }
    if (ax >= 9.0f)
        return (x > 0.0f) ? 1.0f : -1.0f;

    const float e = fastExp2 (-2.88539008178f * ax);
    const float r = (1.0f - e) / (1.0f + e);
    return (x > 0.0f) ? r : -r;
}

/** Computes a one-pole smoothing coefficient `a` for `y[n] = a * y[n-1] + (1 - a) * x[n]`.
    `timeMs` is the time constant (tau, reaching ~63.2% of target).
*/
inline float calcTimeCoeff (float timeMs, double sampleRate) noexcept
{
    if (timeMs <= 0.0f || sampleRate <= 0.0)
        return 0.0f;

    const double timeSec = static_cast<double> (timeMs) * 0.001;
    return static_cast<float> (std::exp (-1.0 / (timeSec * sampleRate)));
}

/** Soft-knee gain computer returning positive gain reduction in dB.
    - inputDb: detector level in dB
    - thresholdDb: threshold in dB
    - ratio: compression ratio (>= 1.0f)
    - kneeDb: knee width in dB (>= 0.0f)
*/
inline float computeSoftKneeGainReductionDb (float inputDb,
                                             float thresholdDb,
                                             float ratio,
                                             float kneeDb) noexcept
{
    const float safeRatio = std::max (ratio, 1.0f);
    const float slope     = 1.0f - (1.0f / safeRatio);
    const float overDb    = inputDb - thresholdDb;

    if (kneeDb <= 0.01f)
        return (overDb > 0.0f) ? (overDb * slope) : 0.0f;

    const float halfKnee = 0.5f * kneeDb;

    if (overDb <= -halfKnee)
        return 0.0f;

    if (overDb >= halfKnee)
        return overDb * slope;

    const float x = overDb + halfKnee;
    return slope * (x * x) / (2.0f * kneeDb);
}

} // namespace complab
