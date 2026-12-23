/*
  ==============================================================================

    CompLab Shared Core
    DSP/OutputSaturation.h

    Subtle analog-inspired output stage coloration with built-in DC blocker
    for asymmetric tube waveshaping. Uses compact L1-cache-friendly 2048-point
    lookup tables with linear interpolation for ultra-low CPU usage while
    preserving exact harmonic spectra down to < -140 dBc.

  ==============================================================================
*/

#pragma once

#include "../CompLab_Core.h"
#include <array>

namespace complab
{

enum class SaturationMode : int
{
    Clean = 0,
    TubeAsymmetric,     // Even + odd harmonics (e.g. LA-2A / Vari-Mu tube stage)
    SolidStatePush,     // Pure odd harmonics (e.g. LA-3A / 1176 Rev G)
    FetClassA           // Tight punchy Class-A FET + transformer (e.g. 1176 Rev A/D, Compex, Daking)
};

class OutputSaturation
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
        // ~10 Hz DC blocker for asymmetric residual
        dcCoeff = static_cast<float> (std::exp (-2.0 * static_cast<double> (kPi) * 10.0 / sampleRate));
        // Gentle ~10 kHz 1-pole LPF on saturator input (transformer core roll-off & anti-aliasing)
        satLpCoeff         = static_cast<float> (std::exp (-2.0 * static_cast<double> (kPi) * 10000.0 / sampleRate));
        oneMinusSatLpCoeff = 1.0f - satLpCoeff;
        // Ensure static LUTs are initialized off the audio hot path
        (void) getTables();
        reset();
    }

    void reset() noexcept
    {
        dcPrevIn.fill (0.0f);
        dcPrevOut.fill (0.0f);
        satLpState.fill (0.0f);
    }

    void setMode (SaturationMode newMode) noexcept { mode = newMode; }

    /** driveAmount in [0.0, 1.0]. 0.0 bypasses coloration completely. */
    void setDrive (float driveAmount) noexcept
    {
        drive           = std::clamp (driveAmount, 0.0f, 1.0f);
        tubeDriveScale  = drive * (1.0f / 0.14f);
        solidDriveScale = drive * (1.0f / 0.12f);
        fetDriveScale   = drive * (1.0f / 0.20f);
    }

    SaturationMode getMode() const noexcept { return mode; }
    bool isActive() const noexcept          { return mode != SaturationMode::Clean && drive > 0.001f; }

    float processSample (int channel, float x) noexcept
    {
        if (! isActive())
            return x;

        const int ch = (channel == 0) ? 0 : 1;

        if (mode == SaturationMode::TubeAsymmetric)
            return processTubeSample (ch, x);

        if (mode == SaturationMode::SolidStatePush)
            return processSolidStateSample (ch, x);

        if (mode == SaturationMode::FetClassA)
            return processFetClassASample (ch, x);

        return x;
    }

    /** Direct fast-path for TubeAsymmetric (avoids per-sample mode branch). */
    float processTubeSample (int ch, float x) noexcept
    {
        satLpState[ch] = satLpCoeff * satLpState[ch] + oneMinusSatLpCoeff * x;
        const float u  = satLpState[ch];

        const float dist = tubeDriveScale * lookupTable (getTables().tube, u);

        // DC-block only the tiny asymmetric harmonic residual so the dry path stays phase-pure
        const float dcFreeDist = dist - dcPrevIn[ch] + dcCoeff * dcPrevOut[ch];
        dcPrevIn[ch]  = dist;
        dcPrevOut[ch] = dcFreeDist;
        return x + dcFreeDist;
    }

    /** Direct fast-path for SolidStatePush (avoids per-sample mode branch). */
    float processSolidStateSample (int ch, float x) noexcept
    {
        satLpState[ch] = satLpCoeff * satLpState[ch] + oneMinusSatLpCoeff * x;
        const float u  = satLpState[ch];

        return x + solidDriveScale * lookupTable (getTables().solidState, u);
    }

    /** Direct fast-path for FetClassA (tight Class-A FET + transformer, DC-blocked residual). */
    float processFetClassASample (int ch, float x) noexcept
    {
        satLpState[ch] = satLpCoeff * satLpState[ch] + oneMinusSatLpCoeff * x;
        const float u  = satLpState[ch];

        const float dist       = fetDriveScale * lookupTable (getTables().fetClassA, u);
        const float dcFreeDist = dist - dcPrevIn[ch] + dcCoeff * dcPrevOut[ch];
        dcPrevIn[ch]  = dist;
        dcPrevOut[ch] = dcFreeDist;
        return x + dcFreeDist;
    }

private:
    static constexpr int   kTableSize    = 2048;
    static constexpr float kTableMax     = 2.0f; // Covers [-2.0, +2.0] (+6 dBFS)
    static constexpr float kTableScale   = static_cast<float> (kTableSize) / (2.0f * kTableMax);

    struct LookupTables
    {
        std::array<float, kTableSize + 1> tube {};
        std::array<float, kTableSize + 1> solidState {};
        std::array<float, kTableSize + 1> fetClassA {};

        LookupTables() noexcept
        {
            for (int i = 0; i <= kTableSize; ++i)
            {
                const double u = -static_cast<double> (kTableMax)
                                 + (2.0 * static_cast<double> (kTableMax) * static_cast<double> (i))
                                   / static_cast<double> (kTableSize);

                // LA-2A Tube: 12AX7 even staircase + 12BH7/UTC odd staircase
                // with realistic level-dependent headroom growth toward 0 dBFS
                constexpr double betaEven = 9.2;
                const double absUe        = std::abs (betaEven * u);
                const double logCosh      = absUe + std::log (0.5 * (1.0 + std::exp (-2.0 * absUe)));
                const double evenCore     = -logCosh / betaEven;

                constexpr double betaOddTube = 18.0;
                const double oddCoreTube     = (std::tanh (betaOddTube * u) / betaOddTube) - u;

                const double u2           = u * u;
                const double growthEven   = 1.0 + 2.2 * u2 / (1.0 + 0.5 * u2);
                const double growthOdd    = 1.0 + 3.8 * u2 / (1.0 + 0.5 * u2);
                const double headroomEven = -0.0035 * (u2 / (1.0 + 0.8 * u2));
                const double headroomOdd  =  0.0065 * ((std::tanh (1.15 * u) / 1.15) - u);

                tube[static_cast<size_t> (i)] = static_cast<float> (
                    0.0065 * evenCore * growthEven
                    + 0.0102 * oddCoreTube * growthOdd
                    + headroomEven + headroomOdd);

                // LA-3A Solid-State: pure odd staircase (~ -88 dBc @ -18 dBFS, rising smoothly with level)
                constexpr double betaOddSolid = 16.0;
                const double oddCoreSolid     = (std::tanh (betaOddSolid * u) / betaOddSolid) - u;
                const double growthSolid      = 1.0 + 3.2 * u2 / (1.0 + 0.5 * u2);
                const double headroomSolid    = 0.00030 * ((std::tanh (1.25 * u) / 1.25) - u);

                solidState[static_cast<size_t> (i)] = static_cast<float> (
                    0.00040 * oddCoreSolid * growthSolid + headroomSolid);

                // Class-A FET + Transformer (1176 Rev A/D, Compex, Daking):
                // Tighter odd-anchored bite + warm 2nd harmonic body, rising smoothly with drive
                const double fetOdd  = 0.016 * ((std::tanh (1.65 * u) / 1.65) - u)
                                       + 0.0045 * ((std::tanh (10.0 * u) / 10.0) - u);
                const double fetEven = -0.0055 * (u2 / (1.0 + 0.65 * u2));
                fetClassA[static_cast<size_t> (i)] = static_cast<float> (fetOdd + fetEven);
            }
        }
    };

    static const LookupTables& getTables() noexcept
    {
        static const LookupTables tables;
        return tables;
    }

    static float lookupTable (const std::array<float, kTableSize + 1>& table, float u) noexcept
    {
        const float clamped = std::clamp (u, -kTableMax, kTableMax);
        const float pos     = (clamped + kTableMax) * kTableScale;
        const int   idx     = std::min (static_cast<int> (pos), kTableSize - 1);
        const float frac    = pos - static_cast<float> (idx);
        const float a       = table[static_cast<size_t> (idx)];
        const float b       = table[static_cast<size_t> (idx + 1)];
        return a + frac * (b - a);
    }

    double sampleRate         = 44100.0;
    float  dcCoeff            = 0.9985f;
    float  satLpCoeff         = 0.25f;
    float  oneMinusSatLpCoeff = 0.75f;

    SaturationMode mode     = SaturationMode::Clean;
    float drive             = 0.0f;
    float tubeDriveScale    = 0.0f;
    float solidDriveScale   = 0.0f;
    float fetDriveScale     = 0.0f;

    std::array<float, 2> dcPrevIn   { 0.0f, 0.0f };
    std::array<float, 2> dcPrevOut  { 0.0f, 0.0f };
    std::array<float, 2> satLpState { 0.0f, 0.0f };
};

} // namespace complab
