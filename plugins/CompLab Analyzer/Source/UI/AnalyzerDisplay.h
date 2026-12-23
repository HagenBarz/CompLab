/*
  ==============================================================================

    CompLab Analyzer
    Source/UI/AnalyzerDisplay.h

    High-contrast, screenshot-friendly laboratory scope for all 5 measurement
    modes (Transfer, Envelope/Memory, Harmonics/THD, Sidechain, Linear/Phase),
    overlaying Slot A (Cyan), Slot B (Amber), and Frozen Reference (White dash).

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "../DSP/AnalyzerSharedBus.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace complab::analyzer
{

class AnalyzerDisplay : public juce::Component
{
public:
    static inline const juce::Colour kColA   { 0xff38d9f5 }; // Slot A: Lab Cyan
    static inline const juce::Colour kColB   { 0xfff5a638 }; // Slot B: Lab Amber
    static inline const juce::Colour kColRef { 0xd8eef4fa }; // Frozen Ref: Soft White

    explicit AnalyzerDisplay (const complab::ui::CompLabTheme& themeToUse)
        : theme (themeToUse)
    {
    }

    void setDisplayOptions (TestMode newMode,
                            bool newAlignGain,
                            bool newShowPhase,
                            bool newShowA,
                            bool newShowB,
                            bool newShowRef) noexcept
    {
        if (mode != newMode || alignGain != newAlignGain || showPhase != newShowPhase
         || showA != newShowA || showB != newShowB || showRef != newShowRef)
        {
            mode      = newMode;
            alignGain = newAlignGain;
            showPhase = newShowPhase;
            showA     = newShowA;
            showB     = newShowB;
            showRef   = newShowRef;
            repaint();
        }
    }

    void updateSnapshots (const SlotSnapshot& a, bool activeA,
                          const SlotSnapshot& b, bool activeB,
                          const SlotSnapshot& r, bool activeRef,
                          bool generatorPresent) noexcept
    {
        const bool changed = (a.updateCount != snapA.updateCount)
                          || (b.updateCount != snapB.updateCount)
                          || (activeA != hasA)
                          || (activeB != hasB)
                          || (activeRef != hasRef)
                          || (activeRef && r.updateCount != snapRef.updateCount)
                          || (generatorPresent != genActive);

        snapA     = a;
        snapB     = b;
        snapRef   = r;
        hasA      = activeA;
        hasB      = activeB;
        hasRef    = activeRef;
        genActive = generatorPresent;

        if (changed)
            repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto outer = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (juce::Colour (0xff101318));
        g.fillRoundedRectangle (outer, 6.0f);
        g.setColour (theme.border);
        g.drawRoundedRectangle (outer, 6.0f, 1.0f);

        const auto plot = getPlotArea();

        // Draw active measurement mode inside plot clip
        {
            juce::Graphics::ScopedSaveState clip (g);
            g.reduceClipRegion (plot.toNearestInt());

            if (mode == TestMode::Transfer)
                paintTransfer (g, plot);
            else if (mode == TestMode::Envelope)
                paintEnvelope (g, plot);
            else if (mode == TestMode::Harmonics)
                paintHarmonics (g, plot);
            else if (mode == TestMode::Sidechain)
                paintSidechain (g, plot);
            else if (mode == TestMode::Linear)
                paintLinear (g, plot);
            else
                paintStereo (g, plot);
        }

        // Draw crisp header legend (outside plot!), status banner, and axes
        paintLegendAndStatus (g, plot);
        paintAxes (g, plot);
    }

private:
    juce::Rectangle<float> getPlotArea() const noexcept
    {
        return getLocalBounds().toFloat()
            .withTrimmedLeft   (44.0f)
            .withTrimmedRight  (mode == TestMode::Linear && showPhase ? 38.0f : 14.0f)
            .withTrimmedTop    (28.0f)
            .withTrimmedBottom (22.0f);
    }

    static void strokeDashedPath (juce::Graphics& g,
                                  const juce::Path& path,
                                  juce::Colour col,
                                  float thickness,
                                  float dashOn = 5.0f,
                                  float dashOff = 4.0f)
    {
        juce::Path dashed;
        const float lengths[2] = { dashOn, dashOff };
        juce::PathStrokeType stroke (thickness, juce::PathStrokeType::beveled, juce::PathStrokeType::butt);
        stroke.createDashedStroke (dashed, path, lengths, 2);
        g.setColour (col);
        g.fillPath (dashed);
    }

    //==========================================================================
    // 1. TRANSFER CURVE (-48..0 dBFS In vs -48..+6 dBFS Out)
    void paintTransfer (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        auto inToX = [&plot] (float db) noexcept
        {
            return plot.getX() + std::clamp ((db + 48.0f) / 48.0f, 0.0f, 1.0f) * plot.getWidth();
        };
        auto outToY = [&plot] (float db) noexcept
        {
            return plot.getBottom() - std::clamp ((db + 48.0f) / 54.0f, 0.0f, 1.0f) * plot.getHeight();
        };

        // Grid
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        for (float db = -42.0f; db <= 0.0f; db += 6.0f)
            g.drawVerticalLine (juce::roundToInt (inToX (db)), plot.getY(), plot.getBottom());
        for (float db = -42.0f; db <= 6.0f; db += 6.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (std::abs (db) < 0.1f ? 0.18f : 0.06f));
            g.drawHorizontalLine (juce::roundToInt (outToY (db)), plot.getX(), plot.getRight());
        }

        // 1:1 Unity reference diagonal
        juce::Path unity;
        unity.startNewSubPath (inToX (-48.0f), outToY (-48.0f));
        unity.lineTo          (inToX (0.0f),   outToY (0.0f));
        strokeDashedPath (g, unity, juce::Colours::white.withAlpha (0.24f), 1.1f, 4.0f, 4.0f);

        auto drawTrace = [&] (const TransferResult& tr, juce::Colour col, bool dashed, bool fillGr)
        {
            if (! tr.valid)
                return;
            const float offset = alignGain ? -tr.staticGainDb : 0.0f;

            juce::Path p;
            for (int i = 0; i < kTransferSteps; ++i)
            {
                const auto ii = static_cast<size_t> (i);
                const float x = inToX  (tr.inDb[ii]);
                const float y = outToY (tr.outDb[ii] + offset);
                if (i == 0) p.startNewSubPath (x, y);
                else        p.lineTo (x, y);
            }

            if (fillGr)
            {
                juce::Path grArea (p);
                grArea.lineTo (inToX (0.0f),   outToY (0.0f));
                grArea.lineTo (inToX (-48.0f), outToY (-48.0f));
                grArea.closeSubPath();
                g.setColour (col.withAlpha (0.08f));
                g.fillPath (grArea);
            }

            if (dashed)
                strokeDashedPath (g, p, col, 1.5f);
            else
            {
                g.setColour (col);
                g.strokePath (p, juce::PathStrokeType (2.1f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
            }
        };

        if (showRef && hasRef) drawTrace (snapRef.transfer, kColRef, true,  false);
        if (showB   && hasB)   drawTrace (snapB.transfer,   kColB,   false, false);
        if (showA   && hasA)   drawTrace (snapA.transfer,   kColA,   false, true);
    }

    //==========================================================================
    // 2. ENVELOPE (Step Burst OR Memory Short-vs-Long Release Overlay)
    void paintEnvelope (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        const bool isMemory = (hasA && snapA.envelope.valid && snapA.envelope.memoryMode)
                           || (hasB && snapB.envelope.valid && snapB.envelope.memoryMode)
                           || (hasRef && snapRef.envelope.valid && snapRef.envelope.memoryMode);

        if (! isMemory)
        {
            // Normal Step Burst: Y = -18..+26 dB rel. baseline, X = 0..1080 ms
            auto dbToY = [&plot] (float db) noexcept
            {
                return plot.getBottom() - std::clamp ((db + 18.0f) / 44.0f, 0.0f, 1.0f) * plot.getHeight();
            };

            // Grid
            for (int i = 1; i < 10; ++i)
            {
                const float x = plot.getX() + (static_cast<float> (i) / 10.0f) * plot.getWidth();
                g.setColour (juce::Colours::white.withAlpha (0.06f));
                g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
            }
            for (float db : { 24.0f, 18.0f, 12.0f, 6.0f, 0.0f, -6.0f, -12.0f })
            {
                g.setColour (juce::Colours::white.withAlpha (std::abs (db) < 0.1f ? 0.22f : 0.06f));
                g.drawHorizontalLine (juce::roundToInt (dbToY (db)), plot.getX(), plot.getRight());
            }

            // Dry reference step guide
            const EnvelopeResult* refEv = (hasA && snapA.envelope.valid) ? &snapA.envelope
                                        : (hasB && snapB.envelope.valid) ? &snapB.envelope
                                        : (hasRef && snapRef.envelope.valid) ? &snapRef.envelope : nullptr;
            if (refEv != nullptr && refEv->totalSpanMs > 10.0f)
            {
                const float xStart = plot.getX() + (refEv->preRollMs / refEv->totalSpanMs) * plot.getWidth();
                const float xEnd   = plot.getX() + ((refEv->preRollMs + refEv->burstDurMs) / refEv->totalSpanMs) * plot.getWidth();
                const float jumpDb = refEv->burstLevelDb - AnalyzerGenerator::kEnvBaseDb;

                juce::Path dry;
                dry.startNewSubPath (plot.getX(), dbToY (0.0f));
                dry.lineTo (xStart, dbToY (0.0f));
                dry.lineTo (xStart, dbToY (jumpDb));
                dry.lineTo (xEnd,   dbToY (jumpDb));
                dry.lineTo (xEnd,   dbToY (0.0f));
                dry.lineTo (plot.getRight(), dbToY (0.0f));
                strokeDashedPath (g, dry, juce::Colours::white.withAlpha (0.20f), 1.0f, 3.0f, 4.0f);
            }

            auto drawStep = [&] (const EnvelopeResult& ev, juce::Colour col, bool dashed)
            {
                if (! ev.valid || ev.memoryMode)
                    return;
                juce::Path p;
                constexpr float invN = 1.0f / static_cast<float> (kEnvelopePoints - 1);
                for (int i = 0; i < kEnvelopePoints; ++i)
                {
                    const float x = plot.getX() + (static_cast<float> (i) * invN) * plot.getWidth();
                    const float y = dbToY (ev.envDb[static_cast<size_t> (i)]);
                    if (i == 0) p.startNewSubPath (x, y);
                    else        p.lineTo (x, y);
                }
                if (dashed)
                    strokeDashedPath (g, p, col, 1.5f);
                else
                {
                    g.setColour (col);
                    g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
                }
            };

            if (showRef && hasRef) drawStep (snapRef.envelope, kColRef, true);
            if (showB   && hasB)   drawStep (snapB.envelope,   kColB,   false);
            if (showA   && hasA)   drawStep (snapA.envelope,   kColA,   false);
        }
        else
        {
            // Memory Release Overlay: Y = -20..+2 dB (0 dB = fully recovered), X = 0..1100 ms
            auto dbToY = [&plot] (float db) noexcept
            {
                return plot.getBottom() - std::clamp ((db + 20.0f) / 22.0f, 0.0f, 1.0f) * plot.getHeight();
            };

            for (int i = 1; i < 11; ++i)
            {
                const float x = plot.getX() + (static_cast<float> (i) / 11.0f) * plot.getWidth();
                g.setColour (juce::Colours::white.withAlpha (0.06f));
                g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
            }
            for (float db : { 0.0f, -3.0f, -6.0f, -9.0f, -12.0f, -15.0f, -18.0f })
            {
                g.setColour (juce::Colours::white.withAlpha (std::abs (db) < 0.1f ? 0.24f : 0.06f));
                g.drawHorizontalLine (juce::roundToInt (dbToY (db)), plot.getX(), plot.getRight());
            }

            auto drawMem = [&] (const EnvelopeResult& ev, juce::Colour col, bool isRef)
            {
                if (! ev.valid || ! ev.memoryMode)
                    return;
                constexpr float invN = 1.0f / static_cast<float> (kEnvelopePoints - 1);

                auto plotArr = [&] (const std::array<float, kEnvelopePoints>& arr, bool dashed, float alpha)
                {
                    juce::Path p;
                    for (int i = 0; i < kEnvelopePoints; ++i)
                    {
                        const float x = plot.getX() + (static_cast<float> (i) * invN) * plot.getWidth();
                        const float y = dbToY (arr[static_cast<size_t> (i)]);
                        if (i == 0) p.startNewSubPath (x, y);
                        else        p.lineTo (x, y);
                    }
                    if (dashed)
                        strokeDashedPath (g, p, col.withAlpha (alpha), isRef ? 1.3f : 1.9f, 6.0f, 3.0f);
                    else
                    {
                        g.setColour (col.withAlpha (alpha));
                        g.strokePath (p, juce::PathStrokeType (isRef ? 1.4f : 2.0f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
                    }
                };

                if (ev.hasShortCurve) plotArr (ev.releaseShortDb, false, isRef ? 0.65f : 0.95f); // Solid = 40 ms Short
                if (ev.hasLongCurve)  plotArr (ev.releaseLongDb,  true,  isRef ? 0.55f : 0.90f); // Dashed = 1000 ms Long
            };

            if (showRef && hasRef) drawMem (snapRef.envelope, kColRef, true);
            if (showB   && hasB)   drawMem (snapB.envelope,   kColB,   false);
            if (showA   && hasA)   drawMem (snapA.envelope,   kColA,   false);
        }
    }

    //==========================================================================
    // 3. HARMONICS (16K Blackman-Harris FFT, 20 Hz..20 kHz, -120..0 dBFS)
    void paintHarmonics (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        auto dbToY = [&plot] (float db) noexcept
        {
            return plot.getBottom() - std::clamp ((db + 120.0f) / 120.0f, 0.0f, 1.0f) * plot.getHeight();
        };

        drawLogFreqGrid (g, plot);
        for (float db = -110.0f; db <= 0.0f; db += 10.0f)
        {
            const bool isMajor = (juce::roundToInt (std::abs (db)) % 20 == 0);
            g.setColour (juce::Colours::white.withAlpha (std::abs (db) < 0.1f ? 0.18f : (isMajor ? 0.075f : 0.035f)));
            g.drawHorizontalLine (juce::roundToInt (dbToY (db)), plot.getX(), plot.getRight());
        }

        // Subtle H1..H9 markers (or 60 Hz / 7 kHz carrier markers in SMPTE IMD mode)
        const HarmonicsResult* refH = (hasA && snapA.harmonics.valid) ? &snapA.harmonics
                                    : (hasB && snapB.harmonics.valid) ? &snapB.harmonics : nullptr;
        if (refH != nullptr)
        {
            if (refH->imdMode)
            {
                static constexpr struct { float f; const char* lbl; bool major; } kImdMarks[] = {
                    { 60.0f,   "60Hz", true  },
                    { 120.0f,  "H2",   false },
                    { 180.0f,  "H3",   false },
                    { 7000.0f, "7kHz", true  }
                };
                for (const auto& m : kImdMarks)
                {
                    const float hx = plot.getX() + freqHzToLogDisplayNorm (m.f) * plot.getWidth();
                    g.setColour (juce::Colours::white.withAlpha (m.major ? 0.24f : 0.12f));
                    g.drawVerticalLine (juce::roundToInt (hx), plot.getY() + 16.0f, plot.getBottom());
                    g.setColour (juce::Colours::white.withAlpha (m.major ? 0.62f : 0.38f));
                    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
                    g.drawText (m.lbl, juce::Rectangle<float> (hx - 16.0f, plot.getY() + 3.0f, 32.0f, 12.0f),
                                juce::Justification::centred, false);
                }
            }
            else if (refH->fundFreqHz > 20.0f)
            {
                static const char* kHLabels[9] = { "f0", "H2", "H3", "H4", "H5", "H6", "H7", "H8", "H9" };
                float lastLabelX = -1000.0f;
                for (int h = 1; h <= 9; ++h)
                {
                    const float fh = refH->fundFreqHz * static_cast<float> (h);
                    if (fh >= 20000.0f) break;
                    const float hx = plot.getX() + freqHzToLogDisplayNorm (fh) * plot.getWidth();
                    g.setColour (juce::Colours::white.withAlpha (h == 1 ? 0.22f : (h <= 5 ? 0.12f : 0.08f)));
                    g.drawVerticalLine (juce::roundToInt (hx), plot.getY() + 16.0f, plot.getBottom());
                    if (hx - lastLabelX >= 22.0f)
                    {
                        g.setColour (juce::Colours::white.withAlpha (h == 1 ? 0.55f : 0.38f));
                        g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
                        g.drawText (kHLabels[h - 1], juce::Rectangle<float> (hx - 12.0f, plot.getY() + 3.0f, 24.0f, 12.0f),
                                    juce::Justification::centred, false);
                        lastLabelX = hx;
                    }
                }
            }
        }

        auto drawSpec = [&] (const HarmonicsResult& hr, juce::Colour col, bool dashed, bool fill)
        {
            if (! hr.valid)
                return;
            juce::Path p;
            constexpr float invN = 1.0f / static_cast<float> (kHarmonicPoints - 1);
            for (int i = 0; i < kHarmonicPoints; ++i)
            {
                const float x = plot.getX() + (static_cast<float> (i) * invN) * plot.getWidth();
                const float y = dbToY (hr.specDb[static_cast<size_t> (i)]);
                if (i == 0) p.startNewSubPath (x, y);
                else        p.lineTo (x, y);
            }
            if (fill)
            {
                juce::Path f (p);
                f.lineTo (plot.getRight(), plot.getBottom());
                f.lineTo (plot.getX(),     plot.getBottom());
                f.closeSubPath();
                g.setColour (col.withAlpha (0.09f));
                g.fillPath (f);
            }
            if (dashed)
                strokeDashedPath (g, p, col, 1.4f);
            else
            {
                g.setColour (col);
                g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
            }
        };

        if (showRef && hasRef) drawSpec (snapRef.harmonics, kColRef, true,  false);
        if (showB   && hasB)   drawSpec (snapB.harmonics,   kColB,   false, false);
        if (showA   && hasA)   drawSpec (snapA.harmonics,   kColA,   false, true);
    }

    //==========================================================================
    // 4. SIDECHAIN (Gain Change vs Frequency 20 Hz..20 kHz, -24..+6 dB)
    void paintSidechain (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        auto dbToY = [&plot] (float db) noexcept
        {
            return plot.getBottom() - std::clamp ((db + 24.0f) / 30.0f, 0.0f, 1.0f) * plot.getHeight();
        };

        drawLogFreqGrid (g, plot);
        for (float db : { 6.0f, 0.0f, -6.0f, -12.0f, -18.0f })
        {
            g.setColour (juce::Colours::white.withAlpha (std::abs (db) < 0.1f ? 0.24f : 0.06f));
            g.drawHorizontalLine (juce::roundToInt (dbToY (db)), plot.getX(), plot.getRight());
        }

        auto drawSc = [&] (const SidechainResult& sc, juce::Colour col, bool dashed, bool fill)
        {
            if (! sc.valid)
                return;
            juce::Path p;
            for (int i = 0; i < kSidechainSteps; ++i)
            {
                const auto ii = static_cast<size_t> (i);
                const float x = plot.getX() + freqHzToLogDisplayNorm (sc.freqHz[ii]) * plot.getWidth();
                const float y = dbToY (sc.grDb[ii]);
                if (i == 0) p.startNewSubPath (x, y);
                else        p.lineTo (x, y);
            }
            if (fill)
            {
                const float zeroY = dbToY (0.0f);
                juce::Path f (p);
                f.lineTo (plot.getX() + freqHzToLogDisplayNorm (sc.freqHz[kSidechainSteps - 1]) * plot.getWidth(), zeroY);
                f.lineTo (plot.getX() + freqHzToLogDisplayNorm (sc.freqHz[0]) * plot.getWidth(), zeroY);
                f.closeSubPath();
                g.setColour (col.withAlpha (0.09f));
                g.fillPath (f);
            }
            if (dashed)
                strokeDashedPath (g, p, col, 1.5f);
            else
            {
                g.setColour (col);
                g.strokePath (p, juce::PathStrokeType (2.1f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
            }
        };

        if (showRef && hasRef) drawSc (snapRef.sidechain, kColRef, true,  false);
        if (showB   && hasB)   drawSc (snapB.sidechain,   kColB,   false, false);
        if (showA   && hasA)   drawSc (snapA.sidechain,   kColA,   false, true);
    }

    //==========================================================================
    // 5. LINEAR (Magnitude -6..+6 dB & Optional Phase -180..+180 deg)
    void paintLinear (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        auto dbToY = [&plot] (float db) noexcept
        {
            return plot.getBottom() - std::clamp ((db + 6.0f) / 12.0f, 0.0f, 1.0f) * plot.getHeight();
        };
        auto phToY = [&plot] (float deg) noexcept
        {
            return plot.getBottom() - std::clamp ((deg + 180.0f) / 360.0f, 0.0f, 1.0f) * plot.getHeight();
        };

        drawLogFreqGrid (g, plot);
        for (float db : { 4.0f, 2.0f, 0.0f, -2.0f, -4.0f })
        {
            g.setColour (juce::Colours::white.withAlpha (std::abs (db) < 0.1f ? 0.24f : 0.06f));
            g.drawHorizontalLine (juce::roundToInt (dbToY (db)), plot.getX(), plot.getRight());
        }

        auto drawLin = [&] (const LinearResult& lr, juce::Colour col, bool dashed)
        {
            if (! lr.valid)
                return;
            constexpr float invN = 1.0f / static_cast<float> (kLinearPoints - 1);

            if (showPhase)
            {
                juce::Path ph;
                bool started = false;
                float prevDeg = 0.0f;
                for (int i = 0; i < kLinearPoints; ++i)
                {
                    const float x   = plot.getX() + (static_cast<float> (i) * invN) * plot.getWidth();
                    const float deg = lr.phaseDeg[static_cast<size_t> (i)];
                    const float y   = phToY (deg);
                    // Break line across +-180 deg wrap
                    if (! started || std::abs (deg - prevDeg) > 160.0f)
                    {
                        ph.startNewSubPath (x, y);
                        started = true;
                    }
                    else
                    {
                        ph.lineTo (x, y);
                    }
                    prevDeg = deg;
                }
                g.setColour (col.withAlpha (0.38f));
                g.strokePath (ph, juce::PathStrokeType (1.15f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
            }

            juce::Path mag;
            for (int i = 0; i < kLinearPoints; ++i)
            {
                const float x = plot.getX() + (static_cast<float> (i) * invN) * plot.getWidth();
                const float y = dbToY (lr.magDb[static_cast<size_t> (i)]);
                if (i == 0) mag.startNewSubPath (x, y);
                else        mag.lineTo (x, y);
            }
            if (dashed)
                strokeDashedPath (g, mag, col, 1.5f);
            else
            {
                g.setColour (col);
                g.strokePath (mag, juce::PathStrokeType (2.0f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
            }
        };

        if (showRef && hasRef) drawLin (snapRef.linear, kColRef, true);
        if (showB   && hasB)   drawLin (snapB.linear,   kColB,   false);
        if (showA   && hasA)   drawLin (snapA.linear,   kColA,   false);
    }

    //==========================================================================
    // 6. STEREO LINK (Solid = Driven Left GR, Dashed = Linked Right Probe GR)
    void paintStereo (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        auto dbToY = [&plot] (float db) noexcept
        {
            return plot.getBottom() - std::clamp ((db + 24.0f) / 28.0f, 0.0f, 1.0f) * plot.getHeight();
        };

        // Grid (-24..+4 dB vs 0..1000 ms)
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        for (int i = 1; i < 5; ++i)
            g.drawVerticalLine (juce::roundToInt (plot.getX() + (static_cast<float> (i) / 5.0f) * plot.getWidth()),
                                plot.getY(), plot.getBottom());

        for (float db : { 0.0f, -6.0f, -12.0f, -18.0f, -24.0f })
        {
            g.setColour (juce::Colours::white.withAlpha (std::abs (db) < 0.1f ? 0.24f : 0.06f));
            g.drawHorizontalLine (juce::roundToInt (dbToY (db)), plot.getX(), plot.getRight());
        }

        auto drawPair = [&] (const StereoResult& sr, juce::Colour col, bool isRef)
        {
            if (! sr.valid)
                return;

            juce::Path pL, pR;
            constexpr float invN = 1.0f / static_cast<float> (kStereoPoints - 1);
            for (int i = 0; i < kStereoPoints; ++i)
            {
                const float x = plot.getX() + (static_cast<float> (i) * invN) * plot.getWidth();
                const float yL = dbToY (sr.leftGrDb[static_cast<size_t> (i)]);
                const float yR = dbToY (sr.rightGrDb[static_cast<size_t> (i)]);
                if (i == 0)
                {
                    pL.startNewSubPath (x, yL);
                    pR.startNewSubPath (x, yR);
                }
                else
                {
                    pL.lineTo (x, yL);
                    pR.lineTo (x, yR);
                }
            }

            if (isRef)
            {
                strokeDashedPath (g, pL, col.withAlpha (0.75f), 1.4f, 6.0f, 4.0f);
                strokeDashedPath (g, pR, col.withAlpha (0.45f), 1.2f, 2.5f, 3.5f);
            }
            else
            {
                g.setColour (col);
                g.strokePath (pL, juce::PathStrokeType (2.1f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
                strokeDashedPath (g, pR, col.withAlpha (0.85f), 1.8f, 6.0f, 4.0f);
            }
        };

        if (showRef && hasRef) drawPair (snapRef.stereo, kColRef, true);
        if (showB   && hasB)   drawPair (snapB.stereo,   kColB,   false);
        if (showA   && hasA)   drawPair (snapA.stereo,   kColA,   false);
    }

    void drawLogFreqGrid (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        static constexpr float kFreqs[] = { 30.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        for (float f : kFreqs)
        {
            const float x = plot.getX() + freqHzToLogDisplayNorm (f) * plot.getWidth();
            g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
        }
    }

    void paintLegendAndStatus (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        const bool anyValid = (hasA && isCurrentModeValid (snapA))
                           || (hasB && isCurrentModeValid (snapB))
                           || (hasRef && isCurrentModeValid (snapRef));

        // Dedicated top header bar ABOVE the plot (never overlaps H4..H9 or curves!)
        const juce::Rectangle<float> headerBar (plot.getX(), 4.0f, plot.getWidth(), 20.0f);

        // Subtle left-aligned mode subtitle
        juce::String subtitle;
        if (mode == TestMode::Transfer)
            subtitle = alignGain ? "TRANSFER CURVE  |  ALIGNED 1:1 (MAKEUP REMOVED)" : "TRANSFER CURVE  |  INPUT vs OUTPUT (dBFS)";
        else if (mode == TestMode::Envelope)
        {
            const bool isMem = (hasA && snapA.envelope.valid && snapA.envelope.memoryMode)
                            || (hasB && snapB.envelope.valid && snapB.envelope.memoryMode);
            subtitle = isMem ? "MEMORY RELEASE  |  SOLID = SHORT (40 ms)   DASHED = LONG (1 s)"
                             : "STEP ENVELOPE  |  ATTACK / OVERSHOOT / RELEASE";
        }
        else if (mode == TestMode::Harmonics)
        {
            const bool isImd = (hasA && snapA.harmonics.valid && snapA.harmonics.imdMode)
                            || (hasB && snapB.harmonics.valid && snapB.harmonics.imdMode);
            subtitle = isImd ? "SMPTE 4:1 TWO-TONE IMD (60 Hz + 7 kHz)  |  16K FFT"
                             : "HARMONIC SPECTRUM (H2..H20)  |  16K BLACKMAN-HARRIS FFT";
        }
        else if (mode == TestMode::Sidechain)
            subtitle = "SIDECHAIN FREQUENCY RESPONSE  |  NET GAIN CHANGE (dB)";
        else if (mode == TestMode::Linear)
            subtitle = showPhase ? "LINEAR IMPULSE  |  MAGNITUDE (dB) & PHASE (deg)"
                                 : "LINEAR IMPULSE  |  MAGNITUDE RESPONSE (dB)";
        else
            subtitle = "STEREO LINK  |  SOLID = L (DRIVEN)   DASHED = R (LINKED PROBE)";

        g.setColour (theme.textMuted.withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText (subtitle, headerBar.withTrimmedRight (188.0f), juce::Justification::centredLeft, false);

        // Top-right legend pill sitting cleanly in the dedicated header strip
        const juce::Rectangle<float> leg (plot.getRight() - 180.0f, 4.0f, 180.0f, 20.0f);
        g.setColour (juce::Colour (0xd4141820));
        g.fillRoundedRectangle (leg, 4.0f);
        g.setColour (theme.border.withAlpha (0.8f));
        g.drawRoundedRectangle (leg, 4.0f, 0.8f);

        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        auto row = leg.reduced (7.0f, 2.0f);

        auto drawBadge = [&] (const char* txt, juce::Colour col, bool active)
        {
            auto part = row.removeFromLeft (55.0f);
            g.setColour (active ? col : theme.textMuted.withAlpha (0.45f));
            g.fillEllipse (part.getX(), part.getCentreY() - 3.0f, 6.0f, 6.0f);
            g.drawText (txt, part.withTrimmedLeft (9.0f), juce::Justification::centredLeft, false);
        };

        drawBadge ("SLOT A", kColA,   hasA && showA);
        drawBadge ("SLOT B", kColB,   hasB && showB);
        drawBadge ("REF",    kColRef, hasRef && showRef);

        // Helpful centered status banner while waiting / syncing
        if (! anyValid)
        {
            juce::String msg;
            if (! genActive)
                msg = "Insert a CompLab Analyzer BEFORE your compressor and set it to GEN";
            else if (! hasA && ! hasB)
                msg = "Insert a CompLab Analyzer AFTER your compressor and set it to SLOT A";
            else
                msg = "Synchronizing measurement cycle...";

            const juce::Rectangle<float> box (plot.getCentreX() - 220.0f, plot.getCentreY() - 16.0f, 440.0f, 32.0f);
            g.setColour (juce::Colour (0xe0141820));
            g.fillRoundedRectangle (box, 6.0f);
            g.setColour (theme.accent.withAlpha (0.55f));
            g.drawRoundedRectangle (box, 6.0f, 1.0f);
            g.setColour (theme.textPrimary);
            g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
            g.drawText (msg, box, juce::Justification::centred, false);
        }
    }

    bool isCurrentModeValid (const SlotSnapshot& s) const noexcept
    {
        switch (mode)
        {
            case TestMode::Transfer:  return s.transfer.valid;
            case TestMode::Envelope:  return s.envelope.valid;
            case TestMode::Harmonics: return s.harmonics.valid;
            case TestMode::Sidechain: return s.sidechain.valid;
            case TestMode::Linear:    return s.linear.valid;
            case TestMode::Stereo:    return s.stereo.valid;
            case TestMode::NumModes:
            default:                  return false;
        }
    }

    void paintAxes (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        g.setColour (theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (9.5f)));

        if (mode == TestMode::Transfer)
        {
            for (float db = -48.0f; db <= 0.0f; db += 6.0f)
            {
                const float x = plot.getX() + ((db + 48.0f) / 48.0f) * plot.getWidth();
                g.drawText (juce::String (juce::roundToInt (db)),
                            juce::Rectangle<float> (x - 16.0f, plot.getBottom() + 3.0f, 32.0f, 14.0f),
                            juce::Justification::centred, false);
            }
            for (float db = -48.0f; db <= 6.0f; db += 6.0f)
            {
                const float y = plot.getBottom() - ((db + 48.0f) / 54.0f) * plot.getHeight();
                g.drawText (juce::String (juce::roundToInt (db)) + "dB",
                            juce::Rectangle<float> (2.0f, y - 6.0f, 38.0f, 12.0f),
                            juce::Justification::centredRight, false);
            }
        }
        else if (mode == TestMode::Envelope)
        {
            const bool isMemory = (hasA && snapA.envelope.valid && snapA.envelope.memoryMode)
                               || (hasB && snapB.envelope.valid && snapB.envelope.memoryMode);
            if (! isMemory)
            {
                const float span = (hasA && snapA.envelope.valid) ? snapA.envelope.totalSpanMs : 1080.0f;
                for (int i = 0; i <= 5; ++i)
                {
                    const float norm = static_cast<float> (i) / 5.0f;
                    const float x    = plot.getX() + norm * plot.getWidth();
                    g.drawText (juce::String (juce::roundToInt (norm * span)) + "ms",
                                juce::Rectangle<float> (x - 22.0f, plot.getBottom() + 3.0f, 44.0f, 14.0f),
                                juce::Justification::centred, false);
                }
                for (float db : { 24.0f, 18.0f, 12.0f, 6.0f, 0.0f, -6.0f, -12.0f })
                {
                    const float y = plot.getBottom() - ((db + 18.0f) / 44.0f) * plot.getHeight();
                    const juce::String s = (db > 0.0f ? "+" : "") + juce::String (juce::roundToInt (db));
                    g.drawText (s + "dB", juce::Rectangle<float> (2.0f, y - 6.0f, 38.0f, 12.0f),
                                juce::Justification::centredRight, false);
                }
            }
            else
            {
                for (int ms = 0; ms <= 1000; ms += 200)
                {
                    const float x = plot.getX() + (static_cast<float> (ms) / 1100.0f) * plot.getWidth();
                    g.drawText (juce::String (ms) + "ms",
                                juce::Rectangle<float> (x - 22.0f, plot.getBottom() + 3.0f, 44.0f, 14.0f),
                                juce::Justification::centred, false);
                }
                for (float db : { 0.0f, -6.0f, -12.0f, -18.0f })
                {
                    const float y = plot.getBottom() - ((db + 20.0f) / 22.0f) * plot.getHeight();
                    g.drawText (juce::String (juce::roundToInt (db)) + "dB",
                                juce::Rectangle<float> (2.0f, y - 6.0f, 38.0f, 12.0f),
                                juce::Justification::centredRight, false);
                }
            }
        }
        else if (mode == TestMode::Stereo)
        {
            const float span = (hasA && snapA.stereo.valid) ? snapA.stereo.totalSpanMs
                             : (hasB && snapB.stereo.valid) ? snapB.stereo.totalSpanMs : 1000.0f;
            for (int i = 0; i <= 5; ++i)
            {
                const float norm = static_cast<float> (i) / 5.0f;
                const float x    = plot.getX() + norm * plot.getWidth();
                g.drawText (juce::String (juce::roundToInt (norm * span)) + "ms",
                            juce::Rectangle<float> (x - 22.0f, plot.getBottom() + 3.0f, 44.0f, 14.0f),
                            juce::Justification::centred, false);
            }
            for (float db : { 0.0f, -6.0f, -12.0f, -18.0f, -24.0f })
            {
                const float y = plot.getBottom() - ((db + 24.0f) / 28.0f) * plot.getHeight();
                g.drawText (juce::String (juce::roundToInt (db)) + "dB",
                            juce::Rectangle<float> (2.0f, y - 6.0f, 38.0f, 12.0f),
                            juce::Justification::centredRight, false);
            }
        }
        else
        {
            // Log-frequency X axis (Harmonics, Sidechain, Linear)
            static constexpr struct { float f; const char* lbl; } kF[] = {
                { 30.0f, "30" }, { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" },
                { 500.0f, "500" }, { 1000.0f, "1k" }, { 2000.0f, "2k" }, { 5000.0f, "5k" }, { 10000.0f, "10k" }
            };
            for (const auto& item : kF)
            {
                const float x = plot.getX() + freqHzToLogDisplayNorm (item.f) * plot.getWidth();
                g.drawText (item.lbl,
                            juce::Rectangle<float> (x - 16.0f, plot.getBottom() + 3.0f, 32.0f, 14.0f),
                            juce::Justification::centred, false);
            }

            if (mode == TestMode::Harmonics)
            {
                for (float db = -120.0f; db <= 0.0f; db += 20.0f)
                {
                    const float y = plot.getBottom() - ((db + 120.0f) / 120.0f) * plot.getHeight();
                    g.drawText (juce::String (juce::roundToInt (db)),
                                juce::Rectangle<float> (2.0f, y - 6.0f, 38.0f, 12.0f),
                                juce::Justification::centredRight, false);
                }
            }
            else if (mode == TestMode::Sidechain)
            {
                for (float db : { 6.0f, 0.0f, -6.0f, -12.0f, -18.0f, -24.0f })
                {
                    const float y = plot.getBottom() - ((db + 24.0f) / 30.0f) * plot.getHeight();
                    g.drawText (juce::String (juce::roundToInt (db)) + "dB",
                                juce::Rectangle<float> (2.0f, y - 6.0f, 38.0f, 12.0f),
                                juce::Justification::centredRight, false);
                }
            }
            else // Linear
            {
                for (float db : { 6.0f, 4.0f, 2.0f, 0.0f, -2.0f, -4.0f, -6.0f })
                {
                    const float y = plot.getBottom() - ((db + 6.0f) / 12.0f) * plot.getHeight();
                    const juce::String s = (db > 0.0f ? "+" : "") + juce::String (juce::roundToInt (db)) + "dB";
                    g.drawText (s, juce::Rectangle<float> (2.0f, y - 6.0f, 38.0f, 12.0f),
                                juce::Justification::centredRight, false);
                }

                if (showPhase)
                {
                    for (float deg : { 180.0f, 90.0f, 0.0f, -90.0f, -180.0f })
                    {
                        const float y = plot.getBottom() - ((deg + 180.0f) / 360.0f) * plot.getHeight();
                        g.drawText (juce::String (juce::roundToInt (deg)),
                                    juce::Rectangle<float> (plot.getRight() + 3.0f, y - 6.0f, 32.0f, 12.0f),
                                    juce::Justification::centredLeft, false);
                    }
                }
            }
        }
    }

    complab::ui::CompLabTheme theme;
    TestMode mode      = TestMode::Transfer;
    bool     alignGain = true;
    bool     showPhase = true;
    bool     showA     = true;
    bool     showB     = true;
    bool     showRef   = true;

    SlotSnapshot snapA;
    SlotSnapshot snapB;
    SlotSnapshot snapRef;
    bool         hasA      = false;
    bool         hasB      = false;
    bool         hasRef    = false;
    bool         genActive = false;
};

} // namespace complab::analyzer
