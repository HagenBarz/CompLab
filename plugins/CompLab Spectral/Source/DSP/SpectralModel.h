/*
  ==============================================================================

    CompLab Spectral
    Source/DSP/SpectralModel.h

    Operating modes, FFT resolution presets, stereo modes, and shared
    sensitivity/weighting curve math (used identically by DSP and UI).

    Modes:
      1. Resonance Smooth - Adaptive relative resonance suppression (Soothe-style)
      2. Spectral Comp    - Multi-bin spectral compression against tilt/node target
      3. Sidechain Carve  - External sidechain dynamic frequency unmasking
      4. Spectral Balance - Upward + Downward spectral OTT / target balancing
                            (optional external sidechain spectral matching)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace complab::spectral
{

static constexpr int kNumNodes          = 4;
static constexpr int kMaxSpectrumPoints = 512;
static constexpr int kMaxFftSize        = 4096;
static constexpr int kMaxNumBins        = (kMaxFftSize / 2) + 1;

enum class SpectralModeId : int
{
    Resonance_Smooth = 0,
    Spectral_Comp    = 1,
    Sidechain_Carve  = 2,
    Spectral_Balance = 3,
    NumModels
};

enum class FftResolution : int
{
    Fft_1024 = 0,
    Fft_2048 = 1,
    Fft_4096 = 2,
    NumResolutions
};

enum class SpectralStereoMode : int
{
    Linked   = 0,
    DualMono = 1,
    MidSide  = 2
};

inline int getFftSizeFromResolution (FftResolution res) noexcept
{
    switch (res)
    {
        case FftResolution::Fft_1024: return 1024;
        case FftResolution::Fft_4096: return 4096;
        case FftResolution::Fft_2048:
        default:                      return 2048;
    }
}

inline int getDisplayPointsForResolution (FftResolution res) noexcept
{
    switch (res)
    {
        case FftResolution::Fft_1024: return 128;
        case FftResolution::Fft_4096: return 512;
        case FftResolution::Fft_2048:
        default:                      return 256;
    }
}

struct SpectralModeProfile
{
    const char* name    = "Resonance Smooth";
    const char* caption = "";
};

inline SpectralModeProfile getSpectralModeProfile (SpectralModeId id) noexcept
{
    switch (id)
    {
        case SpectralModeId::Resonance_Smooth:
        default:
            return {
                "Resonance Smooth",
                "Adaptive Resonance Suppression  |  Relative Local Threshold  |  Zero-Phase STFT"
            };

        case SpectralModeId::Spectral_Comp:
            return {
                "Spectral Comp",
                "Multi-Bin Spectral Compression  |  Perceptual Tilt Target  |  Zero-Phase STFT"
            };

        case SpectralModeId::Sidechain_Carve:
            return {
                "Sidechain Carve",
                "Dynamic Spectral Unmasking  |  External Sidechain Imprint  |  Zero-Phase STFT"
            };

        case SpectralModeId::Spectral_Balance:
            return {
                "Spectral Balance",
                "Upward + Downward Spectral OTT  |  Target Curve / SC Match  |  Zero-Phase STFT"
            };
    }
}

inline juce::StringArray getSpectralModeNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (SpectralModeId::NumModels); ++i)
        names.add (getSpectralModeProfile (static_cast<SpectralModeId> (i)).name);
    return names;
}

struct SensitivityNode
{
    float freqHz = 1000.0f; // 30..16000 Hz
    float gainDb = 0.0f;    // -12..+12 dB
    float q      = 1.2f;    // 0.5..6.0
};

struct SpectralParameters
{
    SpectralModeId     mode        = SpectralModeId::Resonance_Smooth;
    FftResolution      resolution  = FftResolution::Fft_2048;
    float              depthPct    = 50.0f;    // 0..100 % (0..24 dB max cut; 0..12 dB max upward boost)
    float              thresholdDb = -18.0f;   // -48..0 dB
    float              sharpness   = 50.0f;    // 0..100 % (broad -> surgical)
    float              attackMs    = 12.0f;    // 1..100 ms
    float              releaseMs   = 120.0f;   // 20..1000 ms
    float              tiltDbOct   = 0.0f;     // -6..+6 dB/oct around 1 kHz
    float              lowFocusHz  = 20.0f;    // 20..8000 Hz
    float              highFocusHz = 20000.0f; // 200..20000 Hz
    std::array<SensitivityNode, kNumNodes> nodes {{
        {  120.0f, 0.0f, 1.2f },
        {  550.0f, 0.0f, 1.2f },
        { 2800.0f, 0.0f, 1.2f },
        { 8000.0f, 0.0f, 1.2f }
    }};
    SpectralStereoMode stereoMode   = SpectralStereoMode::Linked;
    bool               extSidechain = false;
    bool               deltaListen  = false;
    float              mix          = 100.0f;   // 0..100 %
    float              outputDb     = 0.0f;     // -18..+18 dB
    bool               bypass       = false;
};

/**
 * Evaluates the combined detector sensitivity / target curve (Tilt + 4 parametric bell nodes)
 * in dB at frequency `freqHz`.
 */
inline float evaluateWeightDb (float freqHz,
                               float tiltDbOct,
                               const std::array<SensitivityNode, kNumNodes>& nodes) noexcept
{
    const float f         = std::max (20.0f, freqHz);
    const float octFrom1k = std::log2 (f * 0.001f);
    float totalDb         = std::clamp (tiltDbOct * octFrom1k, -18.0f, 18.0f);

    for (const auto& node : nodes)
    {
        if (std::abs (node.gainDb) < 0.01f)
            continue;

        const float fc    = std::clamp (node.freqHz, 25.0f, 18000.0f);
        const float q     = std::clamp (node.q, 0.4f, 8.0f);
        const float oct   = std::log2 (f / fc);
        // Smooth Gaussian bell in log-frequency space: bandwidth ~ 1 / Q octaves
        const float sigma = 0.60f / q;
        const float z     = oct / sigma;
        totalDb += node.gainDb * std::exp (-0.5f * z * z);
    }

    return std::clamp (totalDb, -24.0f, 24.0f);
}

/**
 * Evaluates smooth band-pass focus window [0..1] defined by [lowFocusHz, highFocusHz].
 * 20 Hz disables low-cut; 20000 Hz disables high-cut.
 */
inline float evaluateFocusMask (float freqHz, float lowFocusHz, float highFocusHz) noexcept
{
    const float f = std::max (10.0f, freqHz);
    float mask = 1.0f;

    if (lowFocusHz > 21.0f)
    {
        // Smooth 12 dB/oct Linkwitz-like magnitude transition
        const float r  = f / lowFocusHz;
        const float r2 = r * r;
        const float r4 = r2 * r2;
        mask *= r4 / (1.0f + r4);
    }

    if (highFocusHz < 19800.0f)
    {
        const float r  = f / std::max (lowFocusHz * 1.15f, highFocusHz);
        const float r2 = r * r;
        const float r4 = r2 * r2;
        mask *= 1.0f / (1.0f + r4);
    }

    return std::clamp (mask, 0.0f, 1.0f);
}

/** Log-frequency mapping for the FFT-adaptive display spectrum (20 Hz .. 20 kHz). */
inline float spectrumIndexToFreqHz (int index, int numPoints) noexcept
{
    const int denom  = std::max (1, numPoints - 1);
    const float norm = static_cast<float> (std::clamp (index, 0, denom))
                     / static_cast<float> (denom);
    return 20.0f * std::pow (1000.0f, norm);
}

inline float freqHzToNormX (float freqHz) noexcept
{
    const float f = std::clamp (freqHz, 20.0f, 20000.0f);
    return std::log10 (f / 20.0f) / 3.0f; // log10(20000/20) = 3.0
}

inline float normXToFreqHz (float normX) noexcept
{
    const float x = std::clamp (normX, 0.0f, 1.0f);
    return 20.0f * std::pow (1000.0f, x);
}

} // namespace complab::spectral
