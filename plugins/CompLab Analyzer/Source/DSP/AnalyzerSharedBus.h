/*
  ==============================================================================

    CompLab Analyzer
    Source/DSP/AnalyzerSharedBus.h

    Shared definitions, measurement results, and lock-free in-process bus
    connecting Generator (GEN), Slot A (Cyan), and Slot B (Amber) instances
    inside the DAW (works identically with native Linux plugins & yabridge).

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace complab::analyzer
{

enum class InstanceRole : int
{
    Generator = 0,
    SlotA     = 1,
    SlotB     = 2
};

enum class TestMode : int
{
    Transfer  = 0, // Static Input vs Output / GR curve (-48..0 dBFS)
    Envelope  = 1, // Attack / Release step-burst & Short-vs-Long Memory
    Harmonics = 2, // 16K Blackman-Harris FFT for THD, H2..H20, IMD (60Hz+7kHz) & Aliasing
    Sidechain = 3, // GR vs Frequency sweep (25 Hz..18 kHz)
    Linear    = 4, // Low-level impulse magnitude, phase, idle noise floor & exact latency
    Stereo    = 5, // L-only burst vs R probe: Stereo Link %, Image Shift & L/R Balance
    NumModes
};

static constexpr int   kTransferSteps    = 25;   // -48 .. 0 dBFS in 2 dB steps
static constexpr float kTransferMinDb    = -48.0f;
static constexpr float kTransferStepDb   = 2.0f;

static constexpr int   kEnvelopePoints   = 320;  // Time-domain envelope curve resolution
static constexpr int   kHarmonicPoints   = 320;  // Log-frequency spectrum display points
static constexpr int   kSidechainSteps   = 32;   // Log-spaced frequencies 25 Hz .. 18 kHz
static constexpr int   kLinearPoints     = 256;  // Log-frequency linear mag/phase points
static constexpr int   kStereoPoints     = 240;  // Time-domain L/R GR stereo link curve points

static constexpr std::array<float, 5> kHarmonicFreqsHz { 50.0f, 100.0f, 1000.0f, 5000.0f, 10000.0f };
static constexpr std::array<float, 6> kHarmonicLevelsDb { -24.0f, -18.0f, -12.0f, -6.0f, -3.0f, 0.0f };
static constexpr std::array<float, 3> kSidechainLevelsDb { -18.0f, -12.0f, -6.0f };
static constexpr std::array<float, 2> kEnvelopeBurstLevelsDb { -12.0f, -6.0f };

inline float sidechainStepToFreqHz (int step) noexcept
{
    const float t = static_cast<float> (std::clamp (step, 0, kSidechainSteps - 1))
                  / static_cast<float> (kSidechainSteps - 1);
    return 25.0f * std::pow (18000.0f / 25.0f, t);
}

inline float logDisplayNormToFreqHz (float norm01) noexcept
{
    const float x = std::clamp (norm01, 0.0f, 1.0f);
    return 20.0f * std::pow (1000.0f, x); // 20 Hz .. 20 kHz
}

inline float freqHzToLogDisplayNorm (float freqHz) noexcept
{
    const float f = std::clamp (freqHz, 20.0f, 20000.0f);
    return std::log10 (f / 20.0f) / 3.0f;
}

//==============================================================================
// Per-mode measurement result structs (plain trivially copyable PODs)

struct TransferResult
{
    bool  valid        = false;
    std::array<float, kTransferSteps> inDb {};
    std::array<float, kTransferSteps> outDb {};
    float staticGainDb = 0.0f; // Makeup offset measured in linear low-level zone
    float grAtMinus6Db = 0.0f; // Positive GR in dB at -6 dBFS input
    float grAt0Db      = 0.0f; // Positive GR in dB at 0 dBFS input
    float ratioLow     = 1.0f; // Effective slope ratio in [-18..-6 dBFS]
    float ratioHigh    = 1.0f; // Effective slope ratio in [-6..0 dBFS] (reveals Vari-Mu progression!)
};

struct EnvelopeResult
{
    bool  valid         = false;
    bool  memoryMode    = false;
    bool  hasShortCurve = false;
    bool  hasLongCurve  = false;
    float totalSpanMs   = 1100.0f; // X-axis time span (e.g. -30 ms .. +1070 ms)
    float preRollMs     = 30.0f;
    float burstDurMs    = 250.0f;
    float baselineDb    = -30.0f;
    float burstLevelDb  = -6.0f;

    // Main step curve (dB relative to baselineDb, or absolute dBFS)
    std::array<float, kEnvelopePoints> envDb {};
    // Memory overlay curves (aligned at burst END = 0 ms, showing release tail)
    std::array<float, kEnvelopePoints> releaseShortDb {};
    std::array<float, kEnvelopePoints> releaseLongDb {};
    float releaseSpanMs = 1200.0f;

    float steadyGrDb     = 0.0f;
    float overshootDb    = 0.0f;
    float attackMs       = 0.0f; // 63% attack time in ms
    float releaseMs      = 0.0f; // 63% release time in ms
    float releaseShortMs = 0.0f;
    float releaseLongMs  = 0.0f;
};

struct HarmonicsResult
{
    bool  valid        = false;
    bool  imdMode      = false;
    float testFreqHz   = 1000.0f;
    float testLevelDb  = -6.0f;
    double sampleRate  = 48000.0;
    std::array<float, kHarmonicPoints> specDb {};

    float fundFreqHz   = 1000.0f;
    float fundDb       = -100.0f;
    float thdPercent   = 0.0f;
    float h2Dbc        = -120.0f;
    float h3Dbc        = -120.0f;
    float h4Dbc        = -120.0f;
    float h5Dbc        = -120.0f;
    float h6Dbc        = -120.0f;
    float h7Dbc        = -120.0f;
    float h8Dbc        = -120.0f;
    float h9Dbc        = -120.0f;
    std::array<float, 19> harmDbc {
        -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f,
        -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f, -120.0f
    }; // H2..H20 (index 0 = H2, ..., 18 = H20)
    float noiseFloorDb = -120.0f;
    float spurPeakDb   = -140.0f; // Highest non-harmonic spur/hum/noise peak across 20 Hz..18 kHz
    float spurPeakHz   = 0.0f;

    // SMPTE 4:1 IMD (60 Hz + 7 kHz) metrics
    float imdPercent   = 0.0f;
    float imdLowDb     = -100.0f;
    float imdHighDb    = -100.0f;
    float imdSb1Dbc    = -120.0f; // 7 kHz +- 60 Hz sideband level relative to 7 kHz
    float imdSb2Dbc    = -120.0f; // 7 kHz +- 120 Hz sideband level relative to 7 kHz
};

struct SidechainResult
{
    bool  valid       = false;
    float testLevelDb = -6.0f;
    std::array<float, kSidechainSteps> freqHz {};
    std::array<float, kSidechainSteps> outDb {}; // Output dBFS at each frequency
    std::array<float, kSidechainSteps> grDb {};  // Gain change relative to input level (negative = GR)

    float gr50Hz   = 0.0f;
    float gr200Hz  = 0.0f;
    float gr1kHz   = 0.0f;
    float gr8kHz   = 0.0f;
    float tiltDb   = 0.0f; // gr8kHz - gr50Hz (positive = more GR in highs, e.g. HPF/Emphasis/Thrust)
};

struct LinearResult
{
    bool  valid          = false;
    std::array<float, kLinearPoints> magDb {};
    std::array<float, kLinearPoints> phaseDeg {};

    float maxDevDb       = 0.0f;
    float mag30HzDb      = 0.0f;
    float mag10kHzDb     = 0.0f;
    float mag18kHzDb     = 0.0f;
    float phase100HzDeg  = 0.0f;
    float phase10kHzDeg  = 0.0f;
    float noiseFloorDb   = -140.0f;
    int   latencySamples = 0;
};

struct StereoResult
{
    bool  valid           = false;
    float totalSpanMs     = 1000.0f;
    float preRollMs       = 30.0f;
    float burstDurMs      = 350.0f;
    float burstLevelDb    = -6.0f;

    std::array<float, kStereoPoints> leftGrDb {};  // Gain change on driven Left channel (negative = GR)
    std::array<float, kStereoPoints> rightGrDb {}; // Linked gain change on quiet Right probe (negative = GR)

    float leftSteadyGrDb  = 0.0f; // Positive steady GR on L
    float rightLinkedGrDb = 0.0f; // Positive linked GR on R
    float linkPercent     = 0.0f; // 100% = full link, 0% = dual mono
    float imageShiftDb    = 0.0f; // L_GR - R_GR (stereo pull toward R during L transient)
    float lrBalanceDb     = 0.0f; // Static baseline OutR - OutL mismatch (dB)
};

struct SlotSnapshot
{
    TransferResult  transfer;
    EnvelopeResult  envelope;
    HarmonicsResult harmonics;
    SidechainResult sidechain;
    LinearResult    linear;
    StereoResult    stereo;
    double          sampleRate   = 48000.0;
    uint32_t        updateCount  = 0;
    bool            syncing      = false;
};

//==============================================================================
/** Wait-free single-writer, multi-reader SeqLock for transferring SlotSnapshots
    without ever blocking the real-time audio thread.
*/
template <typename T>
class WaitFreeSlotBox
{
public:
    void write (const T& value) noexcept
    {
        const uint32_t s = seq.load (std::memory_order_relaxed);
        seq.store (s + 1, std::memory_order_release); // odd = write in progress
        data = value;
        seq.store (s + 2, std::memory_order_release); // even = stable
    }

    bool read (T& out) const noexcept
    {
        for (int tries = 0; tries < 8; ++tries)
        {
            const uint32_t s1 = seq.load (std::memory_order_acquire);
            if ((s1 & 1u) != 0u)
                continue;
            const T copy = data;
            const uint32_t s2 = seq.load (std::memory_order_acquire);
            if (s1 == s2)
            {
                out = copy;
                return true;
            }
        }
        return false;
    }

    uint32_t getSequence() const noexcept { return seq.load (std::memory_order_acquire); }

private:
    std::atomic<uint32_t> seq { 0 };
    T                     data {};
};

//==============================================================================
/** Process-wide shared bus (accessed via juce::SharedResourcePointer<AnalyzerSharedBus>).
    All GEN, SLOT A, and SLOT B instances share measurement settings and display results.
*/
struct AnalyzerSharedBus
{
    // Shared measurement control state (can be changed from any open Analyzer window!)
    std::atomic<int>      mode           { static_cast<int> (TestMode::Transfer) };
    std::atomic<bool>     transferSlow   { false }; // false = Fast (~1.5s), true = Precise (~3.6s)
    std::atomic<bool>     envelopeMemory { false }; // false = Step, true = Short (40ms) vs Long (1s) Memory
    std::atomic<int>      envelopeLvlIdx { 1 };     // 0 = -12 dBFS, 1 = -6 dBFS
    std::atomic<int>      harmFreqIdx    { 2 };     // 2 = 1000 Hz
    std::atomic<int>      harmLevelIdx   { 3 };     // 3 = -6 dBFS
    std::atomic<bool>     harmImdMode    { false }; // false = Single Tone THD, true = SMPTE 4:1 IMD (60Hz + 7kHz)
    std::atomic<int>      scLevelIdx     { 2 };     // 2 = -6 dBFS
    std::atomic<int>      stereoLvlIdx   { 1 };     // 0 = -12 dBFS, 1 = -6 dBFS
    std::atomic<uint32_t> controlEpoch   { 1 };

    // Live presence timestamps (juce::Time::getMillisecondCounterHiRes, or steady counter)
    std::atomic<uint64_t> genHeartbeat   { 0 };
    std::atomic<uint64_t> slotAHeartbeat { 0 };
    std::atomic<uint64_t> slotBHeartbeat { 0 };

    // Sample clock & impulse emission timestamp for exact latency measurement in Linear mode
    std::atomic<int64_t>  genLastImpulseSample { -1 };
    std::atomic<int64_t>  genBlockStartSample  { 0 };

    // Live measurement results for Slot A (0), Slot B (1), and Frozen Reference (2)
    WaitFreeSlotBox<SlotSnapshot> slotA;
    WaitFreeSlotBox<SlotSnapshot> slotB;
    WaitFreeSlotBox<SlotSnapshot> frozenRef;
    std::atomic<bool>             hasFrozenRef { false };

    void bumpControlEpoch() noexcept
    {
        controlEpoch.fetch_add (1, std::memory_order_release);
    }

    void freezeFromSlot (int slotIndex) noexcept
    {
        SlotSnapshot snap;
        const bool ok = (slotIndex == 1) ? slotB.read (snap) : slotA.read (snap);
        if (ok)
        {
            frozenRef.write (snap);
            hasFrozenRef.store (true, std::memory_order_release);
        }
    }

    void clearFrozenRef() noexcept
    {
        hasFrozenRef.store (false, std::memory_order_release);
    }
};

} // namespace complab::analyzer
