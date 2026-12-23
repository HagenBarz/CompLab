/*
  ==============================================================================

    CompLab FET
    Source/DSP/FetModel.h

    Data-driven FET compressor model profiles covering six studio classics:
    - 1176 Rev A ("Bluestripe")
    - 1176 Rev D ("Blackface")  [Default - calibrated 1:1 to Waves CLA-76 Blacky]
    - 1176 Rev G ("Silverface" / 1178)
    - ADR Compex (F760X compressor section)
    - Daking FET (Class-A discrete)
    - Modern FET (transparent / ultra-fast)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

namespace complab::fet
{

enum class FetModelId : int
{
    RevA_Bluestripe = 0,
    RevD_Blackface  = 1,
    RevG_Silverface = 2,
    ADR_Compex      = 3,
    Daking_ClassA   = 4,
    Modern_Clean    = 5,
    NumModels
};

enum class FetRatioMode : int
{
    Ratio4     = 0,
    Ratio8     = 1,
    Ratio12    = 2,
    Ratio20    = 3,
    AllButtons = 4,
    NumRatios
};

struct FetModelProfile
{
    const char* name        = "1176 Rev D";
    const char* caption     = "Blackface FET  |  20-800 us  |  Feedback";

    // Topology: 1.0 = pure feedback (1176 / Compex), lower = hybrid/feedforward
    float feedbackBlend     = 1.0f;

    // Open-loop Attack & Release windows mapped onto the classic 1..7 dial (1 = slowest, 7 = fastest)
    // Note: in pure feedback (feedbackBlend = 1.0), closed-loop Attack is faster by ~Ratio.
    float attackSlowMs      = 124.0f;   // Dial 1 open-loop (~19 ms closed-loop @ 4:1)
    float attackFastMs      = 0.24f;    // Dial 7 open-loop (~40 us closed-loop @ 4:1)
    float attackPotSkew     = 1.60f;    // Reverse-log 1176 Attack pot taper (Dial 3 ~6.1 ms)
    float releaseSlowMs     = 1100.0f;  // Dial 1 (1100 ms on 1176)
    float releaseFastMs     = 50.0f;    // Dial 7 (50 ms on 1176)
    bool  linearReleasePot  = true;     // Authentic 1176 5 MOhm linear release pot (Dial 5 = 400 ms)
    float blackmerRmsMs     = 34.0f;    // Steady-state RMS detector tau (minimal 50 Hz ripple)
    float scSubHpfHz        = 11.0f;    // Internal 1176 sidechain amp coupling HPF (0 = flat)
    float scHighLpfHz       = 19500.0f; // Internal 1176 sidechain amp HF rolloff (0 = flat)

    // Optional program-dependent auto-release tail (Daking Class-A & 1176 All-Buttons pump)
    float autoReleaseWeight = 0.0f;     // [0..0.45]
    float autoReleaseSlowMs = 450.0f;
    float autoBuildMs       = 140.0f;

    // Transfer curve & authentic ratio-dependent threshold calibration (at 4:1 base)
    // Calibrated so Input = 0 dB, Output = 0 dB produces ~5 dB GR at -6 dBFS (Fund ~ -11.5 dBFS,
    // matching Waves CLA-76 Blacky gain staging without needing -11 dB input attenuation).
    float baseThresholdDb   = -13.5f;
    std::array<float, 5> ratioValues        { 6.6f, 10.0f, 14.0f, 22.0f, 24.0f };
    std::array<float, 5> ratioThreshOffsets { 0.0f, 3.5f,  6.5f,  9.5f, -3.0f };
    float kneeDb            = 1.8f;     // Feedback-scaled soft knee (~6 dB effective input knee @ 4:1)
    float maxReductionDb    = 36.0f;

    // All-Buttons ("British Mode") character modifiers
    float allButtonsDriveBoost = 1.65f;
    float allButtonsPumpWeight = 0.24f;
    float allButtonsKneeDb     = 2.0f;

    // Dedicated FetAnalogStage transformer contour & band-limited Chebyshev H2..H17 bank
    bool  analogStageActive = true;
    float lowHpfHz          = 0.0f;     // Optional 1st-order coupling HPF (> 1 Hz overrides lowShelf)
    float lowShelfGainDb    = -0.48f;   // 38 Hz transformer contour (-0.30 dB @ 30 Hz, +1.0 deg @ 100 Hz)
    float highShelfGainDb   = -1.35f;   // Transformer HF rolloff (-0.57 dB @ 18 kHz on Rev D)
    float highShelfHz       = 18500.0f; // Transformer HF corner frequency
    float highShelfSlope    = 0.780f;   // Transformer HF shelf slope
    float evenDrive         = 1.00f;    // Even harmonic multiplier (H2, H4, H6, H8, H10, H12, H14, H16)
    float oddDrive          = 1.00f;    // Odd harmonic multiplier  (H3, H5, H7, H9, H11, H13, H15)
    // Optional per-model Chebyshev amplitudes [H2..H17] at -12.0 dBFS peak output (1.0x):
    // Index 0 = H2, 1 = H3, ..., 15 = H17. Default matches Waves CLA-76 Blacky (Rev D).
    std::array<float, 16> harmAmp {
        0.003000f,  // H2:  -50.6 dBc @ -12.0 dBFS
        0.001090f,  // H3:  -59.6 dBc @ -12.0 dBFS
        0.0000330f, // H4:  -91.1 dBc
        0.0001200f, // H5:  -79.3 dBc
        0.0000245f, // H6:  -93.7 dBc
        0.0000865f, // H7:  -82.3 dBc
        0.0000158f, // H8:  -97.5 dBc
        0.0000042f, // H9: -111.8 dBc
        0.0000120f, // H10:-100.0 dBc
        0.0000330f, // H11: -92.2 dBc (signature CLA-76 11 kHz spike)
        0.0000080f, // H12:-102.8 dBc
        0.0000122f, // H13:-102.4 dBc
        0.0000060f, // H14:-105.3 dBc
        0.0000108f, // H15:-101.2 dBc
        0.0000047f, // H16:-107.7 dBc
        0.0000068f  // H17:-105.5 dBc
    };
};

inline FetModelProfile getFetModelProfile (FetModelId id) noexcept
{
    switch (id)
    {
        case FetModelId::RevA_Bluestripe:
        {
            FetModelProfile p;
            p.name                 = "1176 Rev A";
            p.caption              = "Bluestripe Class-A  |  UTC O-12 Iron  |  Feedback";
            p.feedbackBlend        = 1.0f;
            p.attackSlowMs         = 152.0f;   // Slightly rounder Bluestripe attack (~9.5 ms @ Dial 3)
            p.attackFastMs         = 0.24f;
            p.attackPotSkew        = 1.60f;
            p.releaseSlowMs        = 1100.0f;
            p.releaseFastMs        = 50.0f;
            p.linearReleasePot     = true;
            p.blackmerRmsMs        = 34.0f;
            p.scSubHpfHz           = 10.0f;    // Flat Bluestripe sidechain (Tilt ~0.0 dB)
            p.scHighLpfHz          = 0.0f;
            p.autoReleaseWeight    = 0.0f;
            p.baseThresholdDb      = -14.0f;
            p.ratioValues          = { 6.2f, 10.0f, 14.5f, 22.0f, 24.0f };
            p.ratioThreshOffsets   = { 0.0f, 3.5f,  6.5f,  9.5f, -3.5f };
            p.kneeDb               = 2.2f;
            p.allButtonsDriveBoost = 1.85f;
            p.allButtonsPumpWeight = 0.28f;
            p.allButtonsKneeDb     = 2.0f;
            p.analogStageActive    = true;
            p.lowShelfGainDb       = 0.0f;     // Full open sub-bass (0.00 dB @ 30 Hz, matches CLA-76 Bluey)
            p.highShelfGainDb      = -14.5f;   // Vintage UTC O-12 HF rolloff (-0.58 dB @ 10k, -4.82 dB @ 18k)
            p.highShelfHz          = 19400.0f;
            p.highShelfSlope       = 0.700f;
            p.evenDrive            = 1.00f;
            p.oddDrive             = 1.00f;
            // Authentic Waves CLA-76 Bluey (Rev A) profile @ -12.0 dBFS peak output:
            // Pre-compensated for the UTC O-12 HF rolloff above 10 kHz so post-transformer
            // H11=-92.6, H13=-104.6, H15=-104.8, H17=-114.7 dBc match CLA-76 Bluey 1:1.
            p.harmAmp = {
                0.001820f,  // H2:  -55.0 dBc
                0.000705f,  // H3:  -63.3 dBc
                0.0000180f, // H4:  -95.4 dBc
                0.0001050f, // H5:  -80.2 dBc
                0.0000102f, // H6: -100.5 dBc
                0.0000790f, // H7:  -82.7 dBc
                0.0000049f, // H8: -107.0 dBc
                0.0000305f, // H9:  -91.8 dBc (+10 dB grittier than Blacky)
                0.0000026f, // H10:-113.0 dBc
                0.0000285f, // H11: -92.6 dBc (after -0.9 dB UTC rolloff)
                0.000000f,  // H12: off
                0.0000078f, // H13:-104.6 dBc (after -1.8 dB UTC rolloff)
                0.000000f,  // H14: off
                0.0000090f, // H15:-104.8 dBc (after -3.1 dB UTC rolloff)
                0.000000f,  // H16: off
                0.0000034f  // H17:-114.7 dBc (after -4.3 dB UTC rolloff)
            };
            return p;
        }

        case FetModelId::RevD_Blackface:
        {
            FetModelProfile p;
            p.name                 = "1176 Rev D";
            p.caption              = "Blackface Class-A  |  LN FET  |  Feedback";
            p.feedbackBlend        = 1.0f;
            p.attackSlowMs         = 124.0f;   // Dial 3 ~6.1 ms, Dial 7 ~40 us @ 4:1
            p.attackFastMs         = 0.24f;
            p.attackPotSkew        = 1.60f;
            p.releaseSlowMs        = 1100.0f;  // Linear 5 MOhm pot: Dial 5 ~403 ms
            p.releaseFastMs        = 50.0f;
            p.linearReleasePot     = true;
            p.blackmerRmsMs        = 34.0f;
            p.scSubHpfHz           = 11.0f;    // Matches CLA-76 Blacky 50 Hz / 8 kHz sidechain tilt (+0.2 dB)
            p.scHighLpfHz          = 19500.0f;
            p.autoReleaseWeight    = 0.0f;
            p.baseThresholdDb      = -13.5f;
            p.ratioValues          = { 6.6f, 10.0f, 14.0f, 22.0f, 24.0f };
            p.ratioThreshOffsets   = { 0.0f, 3.5f,  6.5f,  9.5f, -3.0f };
            p.kneeDb               = 1.8f;     // Feedback-scaled soft knee (~6 dB input transition)
            p.allButtonsDriveBoost = 1.65f;
            p.allButtonsPumpWeight = 0.25f;
            p.allButtonsKneeDb     = 2.0f;
            p.analogStageActive    = true;
            p.lowShelfGainDb       = -0.48f;   // Exact CLA-76 Blacky -0.30 dB @ 30 Hz, +1.0 deg @ 100 Hz
            p.highShelfGainDb      = -1.35f;   // Exact CLA-76 Blacky -0.58 dB @ 18 kHz
            p.evenDrive            = 1.00f;    // H2 -50.3 dBc, THD ~0.32% @ ~5 dB GR
            p.oddDrive             = 1.00f;    // H3 -59.0 dBc
            return p;
        }

        case FetModelId::RevG_Silverface:
        {
            FetModelProfile p;
            p.name                 = "1176 Rev G";
            p.caption              = "Silverface / MC77 Push-Pull  |  IC Input  |  Feedback";
            p.feedbackBlend        = 1.0f;
            p.attackSlowMs         = 96.0f;    // Snappy ~5.1 ms @ Dial 3 (matches PA Purple MC77)
            p.attackFastMs         = 0.20f;
            p.attackPotSkew        = 1.60f;
            p.releaseSlowMs        = 1100.0f;
            p.releaseFastMs        = 50.0f;
            p.linearReleasePot     = true;     // Consistent 1176 release dial across Rev A / D / G
            p.blackmerRmsMs        = 34.0f;
            p.scSubHpfHz           = 12.0f;    // Flat 0.0 dB tilt sidechain (matches MC77)
            p.scHighLpfHz          = 0.0f;
            p.autoReleaseWeight    = 0.0f;
            p.baseThresholdDb      = -13.5f;
            p.ratioValues          = { 6.4f, 9.8f, 14.0f, 22.0f, 24.0f }; // Authentic 1176/MC77 6.4:1 grip
            p.ratioThreshOffsets   = { 0.0f, 3.5f,  6.5f,  9.5f, -2.5f };
            p.kneeDb               = 1.8f;
            p.allButtonsDriveBoost = 1.65f;
            p.allButtonsPumpWeight = 0.22f;
            p.allButtonsKneeDb     = 1.8f;
            p.analogStageActive    = true;
            p.lowHpfHz             = 7.8f;     // Clean coupling cap (-0.25 dB @ 30 Hz, +4.4 deg @ 100 Hz)
            p.lowShelfGainDb       = 0.0f;
            p.highShelfGainDb      = +0.28f;   // Open MC77 top-end air (+0.03 dB @ 10k, +0.12 dB @ 18k)
            p.highShelfHz          = 18500.0f;
            p.highShelfSlope       = 0.780f;
            p.evenDrive            = 1.00f;
            p.oddDrive             = 1.00f;
            // Authentic Silverface / MC77 Class-AB push-pull spectrum @ -12.0 dBFS peak:
            // THD ~0.053%, odd-dominant (H3 -66.5 > H5 -75.1 > H2 -76.1 > H7 -83.7 > H4 -86.9 > H9 -94.0).
            p.harmAmp = {
                0.000162f,  // H2:  -76.1 dBc (push-pull H2 suppression)
                0.000490f,  // H3:  -66.5 dBc (dominant odd harmonic)
                0.000046f,  // H4:  -86.9 dBc
                0.000182f,  // H5:  -75.1 dBc (second strongest harmonic!)
                0.0000168f, // H6:  -95.8 dBc
                0.0000675f, // H7:  -83.7 dBc
                0.0000050f, // H8: -106.4 dBc
                0.0000205f, // H9:  -94.0 dBc
                0.000000f,  // H10: off
                0.0000039f, // H11:-108.5 dBc
                0.000000f,  // H12: off
                0.000000f,  // H13: off
                0.000000f,  // H14: off
                0.000000f,  // H15: off
                0.000000f,  // H16: off
                0.000000f   // H17: off
            };
            return p;
        }

        case FetModelId::ADR_Compex:
        {
            FetModelProfile p;
            p.name                 = "ADR Compex";
            p.caption              = "UK Discrete FET  |  0.25-22 ms  |  Punchy Feedback";
            p.feedbackBlend        = 1.0f;
            p.attackSlowMs         = 92.0f;    // ~22 ms closed-loop @ 4:1 (matches F760X-RS 25 ms max)
            p.attackFastMs         = 1.05f;    // ~0.25 ms closed-loop
            p.attackPotSkew        = 1.0f;
            p.releaseSlowMs        = 1500.0f;
            p.releaseFastMs        = 25.0f;    // Explosive UK room pump (25..1600 ms log steps)
            p.linearReleasePot     = false;
            p.blackmerRmsMs        = 34.0f;
            p.scSubHpfHz           = 10.0f;    // Flat UK discrete sidechain
            p.scHighLpfHz          = 0.0f;
            p.autoReleaseWeight    = 0.0f;
            p.baseThresholdDb      = -15.5f;
            p.ratioValues          = { 4.2f, 8.0f, 12.0f, 20.0f, 25.0f };
            p.ratioThreshOffsets   = { 0.0f, 2.0f,  4.0f,  6.0f, -4.0f };
            p.kneeDb               = 1.2f;     // Firm, aggressive F760X knee
            p.allButtonsDriveBoost = 1.90f;
            p.allButtonsPumpWeight = 0.30f;
            p.allButtonsKneeDb     = 1.0f;
            p.analogStageActive    = true;
            p.lowHpfHz             = 9.0f;     // Belclere/Gardners UK transformer (-0.34 dB @ 30 Hz)
            p.lowShelfGainDb       = 0.0f;
            p.highShelfGainDb      = -1.10f;   // Gentle British iron HF silk (-0.65 dB @ 18 kHz)
            p.highShelfHz          = 16500.0f;
            p.highShelfSlope       = 0.750f;
            p.evenDrive            = 1.00f;
            p.oddDrive             = 1.00f;
            // Authentic ADR F760X-RS 2N3819 FET + Belclere iron + discrete Class-AB punch:
            // Bold H2 (-50 dBc) + strong H3 (-52 dBc) -> THD ~0.40%, smooth decay to H9.
            p.harmAmp = {
                0.003150f,  // H2:  -50.0 dBc
                0.002500f,  // H3:  -52.0 dBc (assertive UK discrete punch)
                0.000240f,  // H4:  -72.4 dBc
                0.000280f,  // H5:  -71.1 dBc
                0.000045f,  // H6:  -86.9 dBc
                0.000060f,  // H7:  -84.4 dBc
                0.000010f,  // H8: -100.0 dBc
                0.000015f,  // H9:  -96.5 dBc
                0.000000f,  // H10: off
                0.000000f,  // H11: off
                0.000000f,  // H12: off
                0.000000f,  // H13: off
                0.000000f,  // H14: off
                0.000000f,  // H15: off
                0.000000f,  // H16: off
                0.000000f   // H17: off
            };
            return p;
        }

        case FetModelId::Daking_ClassA:
        {
            FetModelProfile p;
            p.name                 = "Daking FET";
            p.caption              = "Class-A Discrete  |  0.3-12 ms  |  Auto-Release Glue";
            p.feedbackBlend        = 0.85f;
            p.attackSlowMs         = 34.0f;    // Musical bus / guitar attack range (~12 ms @ 3:1)
            p.attackFastMs         = 0.85f;    // ~0.30 ms
            p.attackPotSkew        = 1.0f;
            p.releaseSlowMs        = 1200.0f;
            p.releaseFastMs        = 80.0f;
            p.linearReleasePot     = false;
            p.blackmerRmsMs        = 34.0f;    // Smooth Class-A bus detector
            p.scSubHpfHz           = 10.0f;    // Flat Class-A sidechain
            p.scHighLpfHz          = 0.0f;
            p.autoReleaseWeight    = 0.34f;    // Musical Daking FET II auto-release tail
            p.autoReleaseSlowMs    = 520.0f;
            p.autoBuildMs          = 160.0f;
            p.baseThresholdDb      = -12.5f;
            p.ratioValues          = { 3.0f, 6.0f, 10.0f, 18.0f, 20.0f };
            p.ratioThreshOffsets   = { 0.0f, 2.5f,  4.5f,  7.0f,  1.0f };
            p.kneeDb               = 4.0f;     // Smoother, rounder Class-A knee
            p.allButtonsDriveBoost = 1.35f;
            p.allButtonsPumpWeight = 0.38f;
            p.allButtonsKneeDb     = 3.5f;
            p.analogStageActive    = true;
            p.lowShelfGainDb       = -0.25f;   // Wideband Jensen input + Class-A output iron
            p.highShelfGainDb      = -0.75f;
            p.evenDrive            = 1.00f;
            p.oddDrive             = 1.00f;
            // Authentic Daking FET II (91579) Trident-derived all-discrete Class-A spectrum:
            // Pure, silky H2 dominance (-53 dBc), very low H3 (-67 dBc), clean above H7 (THD ~0.23%).
            p.harmAmp = {
                0.002250f,  // H2:  -53.0 dBc (warm Class-A asymmetry)
                0.000450f,  // H3:  -66.9 dBc (gentle odd undertone)
                0.000095f,  // H4:  -80.4 dBc
                0.000040f,  // H5:  -88.0 dBc
                0.000012f,  // H6:  -98.4 dBc
                0.000008f,  // H7: -101.9 dBc
                0.000000f,  // H8:  off
                0.000000f,  // H9:  off
                0.000000f,  // H10: off
                0.000000f,  // H11: off
                0.000000f,  // H12: off
                0.000000f,  // H13: off
                0.000000f,  // H14: off
                0.000000f,  // H15: off
                0.000000f,  // H16: off
                0.000000f   // H17: off
            };
            return p;
        }

        case FetModelId::Modern_Clean:
        {
            FetModelProfile p;
            p.name                 = "Modern FET";
            p.caption              = "Modern Clean FET  |  0.02-5 ms  |  Feedforward";
            p.feedbackBlend        = 0.20f;
            p.attackSlowMs         = 6.0f;
            p.attackFastMs         = 0.025f;
            p.attackPotSkew        = 1.0f;
            p.releaseSlowMs        = 1000.0f;
            p.releaseFastMs        = 25.0f;
            p.linearReleasePot     = false;
            p.blackmerRmsMs        = 34.0f;
            p.scSubHpfHz           = 0.0f;
            p.scHighLpfHz          = 0.0f;
            p.autoReleaseWeight    = 0.0f;
            p.baseThresholdDb      = -12.0f;
            p.ratioValues          = { 4.0f, 8.0f, 12.0f, 20.0f, 30.0f };
            p.ratioThreshOffsets   = { 0.0f, 2.0f,  4.0f,  6.0f,  0.0f };
            p.kneeDb               = 3.0f;
            p.allButtonsDriveBoost = 1.0f;
            p.allButtonsPumpWeight = 0.0f;
            p.allButtonsKneeDb     = 1.5f;
            p.analogStageActive    = false;    // Pure transparent mastering FET (0.000 dB, <0.002% THD)
            p.lowShelfGainDb       = 0.0f;
            p.highShelfGainDb      = 0.0f;
            p.evenDrive            = 0.0f;
            p.oddDrive             = 0.0f;
            return p;
        }

        case FetModelId::NumModels:
        default:
            return getFetModelProfile (FetModelId::RevD_Blackface);
    }
}

inline juce::StringArray getFetModelNames()
{
    juce::StringArray names;
    for (int i = 0; i < static_cast<int> (FetModelId::NumModels); ++i)
        names.add (getFetModelProfile (static_cast<FetModelId> (i)).name);
    return names;
}

inline juce::StringArray getFetRatioNames()
{
    return { "4:1", "8:1", "12:1", "20:1", "ALL" };
}

} // namespace complab::fet
