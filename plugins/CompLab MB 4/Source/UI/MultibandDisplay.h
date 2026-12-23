/*
  ==============================================================================

    CompLab MB 4
    Source/UI/MultibandDisplay.h

    Interactive Crossover & Dynamics Scope for CompLab MB 4:
    - Logarithmic frequency axis (20 Hz .. 20 kHz) x dB axis (+12 .. -24 dB)
    - Optional real-time 2048-point radix-2 FFT background spectrum (UI-thread, zero audio CPU)
    - 3 draggable crossover lines with frequency pill badges (Shift = fine, double-click = type Hz)
    - Vertical band GAIN dragging directly inside each band region (Shift = fine, double-click = 0 dB)
    - Live GR (downward) / Upward-Expansion (upward) dynamic curtains per band
    - Dashed RANGE floor/ceiling indicator per band
    - Real-time analytical composite LR2/LR4 transfer curve across all 4 bands

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "../DSP/MultibandCrossover.h"
#include "../DSP/MultibandMeterData.h"
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <algorithm>

namespace complab::mb4
{

class MultibandDisplay : public juce::Component
{
public:
    static constexpr float kMinFreqHz = 20.0f;
    static constexpr float kMaxFreqHz = 20000.0f;
    static constexpr float kMaxDb     = 12.0f;
    static constexpr float kMinDb     = -24.0f;

    MultibandDisplay (juce::AudioProcessorValueTreeState& apvtsRef,
                      const std::array<juce::String, 3>& xoverParamIDs,
                      const std::array<juce::String, kNumBands>& gainParamIDs,
                      const std::array<juce::String, kNumBands>& rangeParamIDs,
                      const std::array<juce::String, kNumBands>& soloParamIDs,
                      const std::array<juce::String, kNumBands>& bypassParamIDs,
                      const juce::String& slopeParamID,
                      const complab::ui::CompLabTheme& themeToUse,
                      const std::array<juce::Colour, kNumBands>& bandColoursToUse)
        : apvts (apvtsRef),
          theme (themeToUse),
          bandColours (bandColoursToUse)
    {
        for (int i = 0; i < 3; ++i)
        {
            xoverParams[static_cast<size_t> (i)] = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (xoverParamIDs[static_cast<size_t> (i)]));
            xoverRaw[static_cast<size_t> (i)]    = apvts.getRawParameterValue (xoverParamIDs[static_cast<size_t> (i)]);
        }

        for (int b = 0; b < kNumBands; ++b)
        {
            const auto bi = static_cast<size_t> (b);
            gainParams[bi]  = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (gainParamIDs[bi]));
            gainRaw[bi]     = apvts.getRawParameterValue (gainParamIDs[bi]);
            rangeRaw[bi]    = apvts.getRawParameterValue (rangeParamIDs[bi]);
            soloRaw[bi]     = apvts.getRawParameterValue (soloParamIDs[bi]);
            bypassRaw[bi]   = apvts.getRawParameterValue (bypassParamIDs[bi]);
        }

        slopeRaw = apvts.getRawParameterValue (slopeParamID);

        // Precompute Hann window for background FFT
        constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
        for (int i = 0; i < MultibandMeterData::kFftSize; ++i)
            hannWindow[static_cast<size_t> (i)] = 0.5f * (1.0f - std::cos (kTwoPi * static_cast<float> (i)
                                                                           / static_cast<float> (MultibandMeterData::kFftSize - 1)));

        spectrumDbSmoothed.fill (-96.0f);

        // Precompute log-spaced frequency tables for transfer curve & spectrum (zero std::pow in paint!)
        for (int s = 0; s <= kCurveSteps; ++s)
        {
            const float t = static_cast<float> (s) / static_cast<float> (kCurveSteps);
            transferCurveFreqs[static_cast<size_t> (s)] = kMinFreqHz * std::pow (kMaxFreqHz / kMinFreqHz, t);
        }
        for (int p = 0; p <= kSpecPoints; ++p)
        {
            const float t = static_cast<float> (p) / static_cast<float> (kSpecPoints);
            specCurveFreqs[static_cast<size_t> (p)] = kMinFreqHz * std::pow (kMaxFreqHz / kMinFreqHz, t);
        }

        // Compact SPEC toggle in top-right corner of scope
        specToggleButton.setButtonText ("SPEC");
        specToggleButton.setClickingTogglesState (true);
        specToggleButton.setToggleState (true, juce::dontSendNotification);
        specToggleButton.setColour (juce::TextButton::buttonOnColourId, theme.accent);
        specToggleButton.setColour (juce::TextButton::buttonColourId,   theme.barBg.withAlpha (0.75f));
        specToggleButton.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
        specToggleButton.setColour (juce::TextButton::textColourOffId,  theme.textMuted);
        specToggleButton.onClick = [this] { showSpectrum = specToggleButton.getToggleState(); repaint(); };
        addAndMakeVisible (specToggleButton);
    }

    void setHighlightedBand (int bandIdx) noexcept
    {
        if (externalHighlightBand != bandIdx)
        {
            externalHighlightBand = bandIdx;
            repaint();
        }
    }

    void updateFromMeterData (const MultibandMeterData& meterData, bool audioActive)
    {
        bool needsRepaint = audioActive;

        const uint32_t sig = computeVisualParamSignature();
        if (sig != lastVisualParamSig)
        {
            lastVisualParamSig = sig;
            needsRepaint       = true;
        }

        for (int b = 0; b < kNumBands; ++b)
        {
            const auto bi  = static_cast<size_t> (b);
            const bool byp = (bypassRaw[bi] != nullptr && bypassRaw[bi]->load (std::memory_order_relaxed) >= 0.5f);
            const float tgt = (audioActive && ! byp) ? meterData.getBandGainChangeDb (b) : 0.0f;
            const float prev = dispGainChange[bi];
            const float c   = (std::abs (tgt) > std::abs (prev)) ? 0.50f : 0.16f;
            dispGainChange[bi] += c * (tgt - prev);
            if (std::abs (dispGainChange[bi] - tgt) < 0.03f)
                dispGainChange[bi] = tgt;
            if (std::abs (dispGainChange[bi] - prev) > 0.005f)
                needsRepaint = true;
        }

        if (showSpectrum)
        {
            ++fftFrameSkip;
            if ((fftFrameSkip & 1) == 0) // ~30 Hz FFT refresh
            {
                if (audioActive)
                {
                    meterData.copyLatestSpectrum (fftTimeBuf);
                    lastSampleRate = meterData.getSampleRate();
                    computeSpectrum();
                    spectrumSettled = false;
                    needsRepaint    = true;
                }
                else if (! spectrumSettled)
                {
                    bool anyAbove = false;
                    for (auto& v : spectrumDbSmoothed)
                    {
                        v = std::max (-96.0f, v - 1.8f);
                        if (v > -96.0f)
                            anyAbove = true;
                    }
                    spectrumSettled = ! anyAbove;
                    needsRepaint    = true;
                }
            }
        }

        if (needsRepaint)
            repaint();
    }

    void resized() override
    {
        auto b = getLocalBounds();
        specToggleButton.setBounds (b.getRight() - 48, b.getY() + 6, 40, 17);
    }

    //==============================================================================
    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const auto plot   = getPlotBounds();

        // 1. Dark recessed studio scope frame
        g.setColour (juce::Colour (0xff101216));
        g.fillRoundedRectangle (bounds.reduced (0.5f), 6.0f);
        g.setColour (theme.border);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

        const float f1 = getXoverFreq (0);
        const float f2 = getXoverFreq (1);
        const float f3 = getXoverFreq (2);
        const auto slope = (slopeRaw != nullptr && slopeRaw->load (std::memory_order_relaxed) < 0.5f)
                               ? CrossoverSlope::LR2_12dB
                               : CrossoverSlope::LR4_24dB;

        std::array<float, kNumBands> gains {}, ranges {};
        std::array<bool, kNumBands>  solos {}, bypasses {};
        bool anySolo = false;

        for (int b = 0; b < kNumBands; ++b)
        {
            const auto bi = static_cast<size_t> (b);
            gains[bi]    = (gainRaw[bi]   != nullptr) ? gainRaw[bi]->load (std::memory_order_relaxed) : 0.0f;
            ranges[bi]   = (rangeRaw[bi]  != nullptr) ? rangeRaw[bi]->load (std::memory_order_relaxed) : -12.0f;
            solos[bi]    = (soloRaw[bi]   != nullptr) && (soloRaw[bi]->load (std::memory_order_relaxed) >= 0.5f);
            bypasses[bi] = (bypassRaw[bi] != nullptr) && (bypassRaw[bi]->load (std::memory_order_relaxed) >= 0.5f);
            anySolo      = anySolo || solos[bi];
        }

        const std::array<float, 5> bandEdgesX {
            plot.getX(),
            freqToX (f1, plot),
            freqToX (f2, plot),
            freqToX (f3, plot),
            plot.getRight()
        };

        // 2. Band background zones (highlight hovered / soloed, dim bypassed/unsoloed)
        {
            juce::Graphics::ScopedSaveState clipState (g);
            g.reduceClipRegion (plot.toNearestInt());

            for (int b = 0; b < kNumBands; ++b)
            {
                const auto bi = static_cast<size_t> (b);
                const float x0 = bandEdgesX[bi];
                const float x1 = bandEdgesX[bi + 1];
                const juce::Rectangle<float> zone (x0, plot.getY(), x1 - x0, plot.getHeight());

                const bool activeBand = (! anySolo || solos[bi]) && ! bypasses[bi];
                const bool isHovered  = (hoverBand == b) || (dragBandGain == b) || (externalHighlightBand == b);

                float alpha = activeBand ? 0.065f : 0.015f;
                if (solos[bi])
                    alpha = 0.13f;
                else if (isHovered)
                    alpha += 0.055f;

                g.setColour (bandColours[bi].withAlpha (alpha));
                g.fillRect (zone);
            }

            // 3. Frequency & dB grid
            g.setColour (theme.divider.withAlpha (0.55f));
            for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
            {
                const float x = freqToX (f, plot);
                g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
            }

            for (float db : { 6.0f, -6.0f, -12.0f, -18.0f })
            {
                const float y = dbToY (db, plot);
                g.drawHorizontalLine (juce::roundToInt (y), plot.getX(), plot.getRight());
            }

            // Crisp 0 dB reference line
            g.setColour (theme.textSecondary.withAlpha (0.45f));
            g.drawHorizontalLine (juce::roundToInt (dbToY (0.0f, plot)), plot.getX(), plot.getRight());

            // 4. Subtle real-time FFT spectrum silhouette
            if (showSpectrum)
                paintSpectrum (g, plot);

            // 5. Per-band GAIN handle line, dashed RANGE target line, and live GR/Expansion curtain
            for (int b = 0; b < kNumBands; ++b)
            {
                const auto bi  = static_cast<size_t> (b);
                const float x0 = bandEdgesX[bi] + 1.0f;
                const float x1 = bandEdgesX[bi + 1] - 1.0f;
                if (x1 <= x0 + 2.0f)
                    continue;

                const bool isMuted = anySolo && ! solos[bi];
                const bool isByp   = bypasses[bi];
                const float effGain = isByp ? 0.0f : gains[bi];
                const float gainY   = dbToY (effGain, plot);

                // Live GR / Expansion curtain from gainY to gainY + dispGainChange
                const float gc = isByp ? 0.0f : dispGainChange[bi];
                if (! isMuted && std::abs (gc) > 0.06f)
                {
                    const float dynY = dbToY (std::clamp (effGain + gc, kMinDb, kMaxDb), plot);
                    const float topY = std::min (gainY, dynY);
                    const float botY = std::max (gainY, dynY);

                    const auto curtainCol = (gc < 0.0f) ? bandColours[bi] : juce::Colour (0xff56d496);
                    g.setColour (curtainCol.withAlpha (0.28f));
                    g.fillRect (x0, topY, x1 - x0, botY - topY);

                    g.setColour (curtainCol.withAlpha (0.75f));
                    g.drawHorizontalLine (juce::roundToInt (dynY), x0, x1);
                }

                // Dashed RANGE floor/ceiling line (relative to static band GAIN)
                if (! isByp && ! isMuted && std::abs (ranges[bi]) > 0.1f)
                {
                    const float rngY = dbToY (std::clamp (effGain + ranges[bi], kMinDb, kMaxDb), plot);
                    const float dashes[2] = { 4.0f, 4.0f };
                    g.setColour (bandColours[bi].withAlpha (0.45f));
                    g.drawDashedLine (juce::Line<float> (x0 + 3.0f, rngY, x1 - 3.0f, rngY), dashes, 2, 1.0f);
                }

                // Draggable static GAIN line inside band
                const bool gainFocused = (dragBandGain == b) || (hoverBand == b && hoverXover < 0);
                g.setColour (bandColours[bi].withAlpha (isByp ? 0.25f : (gainFocused ? 0.95f : 0.55f)));
                g.drawLine (x0 + 2.0f, gainY, x1 - 2.0f, gainY, gainFocused ? 2.0f : 1.25f);

                // Small Gain badge while hovering or dragging gain
                if (gainFocused && ! isByp && (x1 - x0) > 46.0f)
                {
                    const float cx = 0.5f * (x0 + x1);
                    const juce::String gStr = (std::abs (effGain) < 0.05f)
                                                  ? "0.0 dB"
                                                  : ((effGain > 0.0f ? "+" : "") + juce::String (effGain, 1) + " dB");
                    const juce::Rectangle<float> pill (cx - 26.0f, std::clamp (gainY - 19.0f, plot.getY() + 20.0f, plot.getBottom() - 20.0f), 52.0f, 15.0f);
                    g.setColour (juce::Colour (0xdd14161a));
                    g.fillRoundedRectangle (pill, 3.0f);
                    g.setColour (bandColours[bi].withAlpha (0.85f));
                    g.drawRoundedRectangle (pill, 3.0f, 1.0f);
                    g.setColour (theme.textPrimary);
                    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
                    g.drawText (gStr, pill, juce::Justification::centred, false);
                }
            }

            // 6. Analytical composite LR2/LR4 transfer curve (total GAIN + live dynamics)
            {
                // Precompute per-band linear gain once per paint (4 calls instead of 640!)
                std::array<float, kNumBands> bandLinGain {};
                for (int b = 0; b < kNumBands; ++b)
                {
                    const auto bi = static_cast<size_t> (b);
                    if (anySolo && ! solos[bi])
                        bandLinGain[bi] = 0.0f;
                    else
                        bandLinGain[bi] = complab::fastDbToGain (bypasses[bi] ? 0.0f : (gains[bi] + dispGainChange[bi]));
                }

                juce::Path curve;
                constexpr float invSteps = 1.0f / static_cast<float> (kCurveSteps);
                for (int s = 0; s <= kCurveSteps; ++s)
                {
                    const float x    = plot.getX() + (static_cast<float> (s) * invSteps) * plot.getWidth();
                    const float freq = transferCurveFreqs[static_cast<size_t> (s)];
                    const auto  w    = MultibandCrossover::computeBandWeights (freq, f1, f2, f3, slope);

                    const float linGain = w[0] * bandLinGain[0] + w[1] * bandLinGain[1]
                                        + w[2] * bandLinGain[2] + w[3] * bandLinGain[3];

                    const float totalDb = (linGain > 1.0e-5f)
                                              ? (complab::kLog10Of2Times20 * complab::fastLog2 (linGain))
                                              : kMinDb;
                    const float y       = dbToY (std::clamp (totalDb, kMinDb, kMaxDb), plot);

                    if (s == 0)
                        curve.startNewSubPath (x, y);
                    else
                        curve.lineTo (x, y);
                }

                g.setColour (theme.textPrimary.withAlpha (0.88f));
                g.strokePath (curve, juce::PathStrokeType (1.8f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
            }

            // 7. Three interactive crossover lines
            for (int c = 0; c < 3; ++c)
            {
                const float cx = bandEdgesX[static_cast<size_t> (c + 1)];
                const bool hot = (dragXover == c) || (hoverXover == c);

                g.setColour (hot ? theme.accent : theme.textSecondary.withAlpha (0.65f));
                g.drawLine (cx, plot.getY(), cx, plot.getBottom(), hot ? 2.0f : 1.2f);

                // Small frequency pill badge near top of line
                const float freq = getXoverFreq (c);
                const juce::String fTxt = formatFreq (freq);
                const juce::Rectangle<float> badge (cx - 26.0f, plot.getY() + 3.0f, 52.0f, 16.0f);

                g.setColour (hot ? theme.accent : juce::Colour (0xe6181b21));
                g.fillRoundedRectangle (badge, 3.5f);
                g.setColour (hot ? theme.accent.brighter (0.2f) : theme.border);
                g.drawRoundedRectangle (badge, 3.5f, 1.0f);
                g.setColour (hot ? theme.barBg : theme.textPrimary);
                g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
                g.drawText (fTxt, badge, juce::Justification::centred, false);
            }

            // 8. Per-band corner label + live numeric GR readout
            static const char* kShortNames[kNumBands] = { "1 LOW", "2 LO-MID", "3 HI-MID", "4 HIGH" };
            for (int b = 0; b < kNumBands; ++b)
            {
                const auto bi  = static_cast<size_t> (b);
                const float x0 = bandEdgesX[bi];
                const float x1 = bandEdgesX[bi + 1];
                const float w  = x1 - x0;
                if (w < 46.0f)
                    continue;

                const float labelY = plot.getBottom() - 16.0f;
                g.setColour (bandColours[bi].withAlpha (bypasses[bi] ? 0.35f : 0.90f));
                g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
                g.drawText (kShortNames[b], juce::Rectangle<float> (x0 + 5.0f, labelY, std::min (62.0f, w - 10.0f), 14.0f),
                            juce::Justification::centredLeft, false);

                if (w >= 96.0f)
                {
                    const float gc = bypasses[bi] ? 0.0f : dispGainChange[bi];
                    juce::String gcStr = "0.0";
                    if (gc <= -0.05f)
                        gcStr = juce::String (gc, 1) + " dB";
                    else if (gc >= 0.05f)
                        gcStr = "+" + juce::String (gc, 1) + " dB";
                    else
                        gcStr = "0.0 dB";

                    g.setColour (theme.textSecondary.withAlpha (bypasses[bi] ? 0.35f : 0.85f));
                    g.setFont (juce::Font (juce::FontOptions (9.5f)));
                    g.drawText (gcStr, juce::Rectangle<float> (x1 - 52.0f, labelY, 47.0f, 14.0f),
                                juce::Justification::centredRight, false);
                }
            }
        }

        // 9. Axis labels outside plot area (dB on left, Hz on bottom)
        g.setColour (theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (9.0f)));
        for (float db : { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f, -18.0f, -24.0f })
        {
            const float y = dbToY (db, plot);
            const juce::String lbl = (db > 0.0f ? "+" : "") + juce::String (juce::roundToInt (db));
            g.drawText (lbl, juce::Rectangle<float> (2.0f, y - 6.0f, plot.getX() - 6.0f, 12.0f),
                        juce::Justification::centredRight, false);
        }

        for (float f : { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f })
        {
            const float x = freqToX (f, plot);
            const juce::String lbl = (f >= 1000.0f) ? (juce::String (juce::roundToInt (f * 0.001f)) + "k")
                                                    : juce::String (juce::roundToInt (f));
            g.drawText (lbl, juce::Rectangle<float> (x - 16.0f, plot.getBottom() + 1.0f, 32.0f, 13.0f),
                        juce::Justification::centred, false);
        }
    }

    //==============================================================================
    void mouseMove (const juce::MouseEvent& e) override
    {
        updateHoverState (e.position);
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        if (dragXover < 0 && dragBandGain < 0)
        {
            hoverXover = -1;
            hoverBand  = -1;
            setMouseCursor (juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dismissInlineEditor();
        const auto plot = getPlotBounds();
        if (! plot.contains (e.position))
            return;

        updateHoverState (e.position);

        if (hoverXover >= 0)
        {
            dragXover       = hoverXover;
            dragStartX      = e.position.x;
            dragStartFreqHz = getXoverFreq (dragXover);
            if (auto* p = xoverParams[static_cast<size_t> (dragXover)])
                p->beginChangeGesture();
        }
        else if (hoverBand >= 0)
        {
            dragBandGain      = hoverBand;
            dragStartY        = e.position.y;
            dragStartGainDb   = (gainRaw[static_cast<size_t> (dragBandGain)] != nullptr)
                                    ? gainRaw[static_cast<size_t> (dragBandGain)]->load (std::memory_order_relaxed)
                                    : 0.0f;
            if (auto* p = gainParams[static_cast<size_t> (dragBandGain)])
                p->beginChangeGesture();
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto plot = getPlotBounds();
        const bool fine = e.mods.isShiftDown();

        if (dragXover >= 0)
        {
            float targetHz = xToFreq (e.position.x, plot);
            if (fine)
            {
                // Fine mode: 20% sensitivity around drag start
                const float startX = freqToX (dragStartFreqHz, plot);
                const float fineX  = startX + (e.position.x - dragStartX) * 0.22f;
                targetHz = xToFreq (fineX, plot);
            }
            setXoverFreqClamped (dragXover, targetHz);
            repaint();
        }
        else if (dragBandGain >= 0)
        {
            const float deltaY  = dragStartY - e.position.y; // up = positive dB
            const float dbPerPx = (kMaxDb - kMinDb) / std::max (40.0f, plot.getHeight());
            const float scale   = fine ? 0.20f : 1.0f;
            const float newGain = std::clamp (dragStartGainDb + deltaY * dbPerPx * scale, -12.0f, 12.0f);

            if (auto* p = gainParams[static_cast<size_t> (dragBandGain)])
                p->setValueNotifyingHost (p->convertTo0to1 (newGain));
            repaint();
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (dragXover >= 0)
        {
            if (auto* p = xoverParams[static_cast<size_t> (dragXover)])
                p->endChangeGesture();
            dragXover = -1;
        }
        if (dragBandGain >= 0)
        {
            if (auto* p = gainParams[static_cast<size_t> (dragBandGain)])
                p->endChangeGesture();
            dragBandGain = -1;
        }
        updateHoverState (e.position);
        repaint();
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const auto plot = getPlotBounds();
        if (! plot.contains (e.position))
            return;

        updateHoverState (e.position);

        if (hoverXover >= 0)
        {
            openInlineFreqEditor (hoverXover);
        }
        else if (hoverBand >= 0)
        {
            // Double-click inside band resets its static GAIN to 0.0 dB
            if (auto* p = gainParams[static_cast<size_t> (hoverBand)])
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
                p->endChangeGesture();
                repaint();
            }
        }
    }

private:
    juce::Rectangle<float> getPlotBounds() const noexcept
    {
        auto b = getLocalBounds().toFloat();
        return b.withTrimmedLeft (30.0f).withTrimmedRight (10.0f).withTrimmedTop (6.0f).withTrimmedBottom (16.0f);
    }

    static float freqToX (float freqHz, const juce::Rectangle<float>& plot) noexcept
    {
        const float f    = std::clamp (freqHz, kMinFreqHz, kMaxFreqHz);
        const float norm = std::log (f / kMinFreqHz) / std::log (kMaxFreqHz / kMinFreqHz);
        return plot.getX() + norm * plot.getWidth();
    }

    static float xToFreq (float x, const juce::Rectangle<float>& plot) noexcept
    {
        const float norm = std::clamp ((x - plot.getX()) / std::max (1.0f, plot.getWidth()), 0.0f, 1.0f);
        return kMinFreqHz * std::pow (kMaxFreqHz / kMinFreqHz, norm);
    }

    static float dbToY (float db, const juce::Rectangle<float>& plot) noexcept
    {
        const float clamped = std::clamp (db, kMinDb, kMaxDb);
        const float norm    = (kMaxDb - clamped) / (kMaxDb - kMinDb);
        return plot.getY() + norm * plot.getHeight();
    }

    static juce::String formatFreq (float hz)
    {
        if (hz >= 1000.0f)
            return juce::String (hz * 0.001f, (hz >= 10000.0f) ? 1 : 2) + "k";
        return juce::String (juce::roundToInt (hz)) + "Hz";
    }

    float getXoverFreq (int idx) const noexcept
    {
        static constexpr float kDefaults[3] = { 120.0f, 850.0f, 4200.0f };
        auto* raw = xoverRaw[static_cast<size_t> (idx)];
        return (raw != nullptr) ? raw->load (std::memory_order_relaxed) : kDefaults[idx];
    }

    void setXoverFreqClamped (int idx, float freqHz)
    {
        auto* p = xoverParams[static_cast<size_t> (idx)];
        if (p == nullptr)
            return;

        float minHz = 40.0f;
        float maxHz = 14000.0f;

        if (idx == 0)
        {
            minHz = 35.0f;
            maxHz = std::min (1000.0f, getXoverFreq (1) / 1.35f);
        }
        else if (idx == 1)
        {
            minHz = std::max (100.0f, getXoverFreq (0) * 1.35f);
            maxHz = std::min (5000.0f, getXoverFreq (2) / 1.35f);
        }
        else
        {
            minHz = std::max (400.0f, getXoverFreq (1) * 1.35f);
            maxHz = 15000.0f;
        }

        const float clamped = std::clamp (freqHz, minHz, std::max (minHz, maxHz));
        p->setValueNotifyingHost (p->convertTo0to1 (clamped));
    }

    void updateHoverState (juce::Point<float> pos)
    {
        const auto plot = getPlotBounds();
        int newXover = -1;
        int newBand  = -1;

        if (plot.contains (pos))
        {
            float bestDist = 11.0f;
            for (int c = 0; c < 3; ++c)
            {
                const float cx = freqToX (getXoverFreq (c), plot);
                const float d  = std::abs (pos.x - cx);
                if (d < bestDist)
                {
                    bestDist = d;
                    newXover = c;
                }
            }

            if (newXover < 0)
            {
                const float f = xToFreq (pos.x, plot);
                if (f < getXoverFreq (0))      newBand = 0;
                else if (f < getXoverFreq (1)) newBand = 1;
                else if (f < getXoverFreq (2)) newBand = 2;
                else                           newBand = 3;
            }
        }

        if (newXover != hoverXover || newBand != hoverBand)
        {
            hoverXover = newXover;
            hoverBand  = newBand;
            if (hoverXover >= 0)
                setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
            else if (hoverBand >= 0)
                setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
            else
                setMouseCursor (juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void openInlineFreqEditor (int xoverIdx)
    {
        dismissInlineEditor();
        const auto plot = getPlotBounds();
        const float cx  = freqToX (getXoverFreq (xoverIdx), plot);

        inlineEditor = std::make_unique<juce::TextEditor>();
        inlineEditor->setBounds (juce::roundToInt (cx - 32.0f), juce::roundToInt (plot.getY() + 2.0f), 64, 20);
        inlineEditor->setJustification (juce::Justification::centred);
        inlineEditor->setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        inlineEditor->setColour (juce::TextEditor::backgroundColourId, theme.controlBg);
        inlineEditor->setColour (juce::TextEditor::outlineColourId,    theme.accent);
        inlineEditor->setColour (juce::TextEditor::textColourId,       theme.textPrimary);
        inlineEditor->setText (juce::String (juce::roundToInt (getXoverFreq (xoverIdx))), false);
        inlineEditor->selectAll();

        editingXoverIdx = xoverIdx;
        inlineEditor->onReturnKey = [this] { commitInlineFreq(); };
        inlineEditor->onEscapeKey = [this] { dismissInlineEditor(); };
        inlineEditor->onFocusLost = [this] { commitInlineFreq(); };

        addAndMakeVisible (*inlineEditor);
        inlineEditor->grabKeyboardFocus();
    }

    void commitInlineFreq()
    {
        if (inlineEditor == nullptr || editingXoverIdx < 0)
            return;

        const auto raw = inlineEditor->getText().trim().toLowerCase();
        const bool isK = raw.containsChar ('k');
        auto cleaned   = raw.replaceCharacter (',', '.').retainCharacters ("0123456789.");

        if (cleaned.containsAnyOf ("0123456789"))
        {
            float hz = static_cast<float> (cleaned.getDoubleValue());
            if (isK)
                hz *= 1000.0f;

            if (auto* p = xoverParams[static_cast<size_t> (editingXoverIdx)])
            {
                p->beginChangeGesture();
                setXoverFreqClamped (editingXoverIdx, hz);
                p->endChangeGesture();
            }
        }

        dismissInlineEditor();
        repaint();
    }

    void dismissInlineEditor()
    {
        editingXoverIdx = -1;
        inlineEditor.reset();
    }

    //==============================================================================
    // Self-contained UI-thread radix-2 FFT (2048-pt) for subtle background spectrum
    void computeSpectrum() noexcept
    {
        constexpr int N    = MultibandMeterData::kFftSize;
        constexpr int half = N / 2;

        // Bit-reversal copy with Hann window
        for (int i = 0; i < N; ++i)
        {
            int j = 0;
            int x = i;
            for (int b = 0; b < 11; ++b)
            {
                j = (j << 1) | (x & 1);
                x >>= 1;
            }
            fftWork[static_cast<size_t> (j)] = std::complex<float> (fftTimeBuf[static_cast<size_t> (i)] * hannWindow[static_cast<size_t> (i)], 0.0f);
        }

        // Cooley-Tukey iterative radix-2 FFT
        for (int len = 2; len <= N; len <<= 1)
        {
            const float ang = -juce::MathConstants<float>::twoPi / static_cast<float> (len);
            const std::complex<float> wlen (std::cos (ang), std::sin (ang));

            for (int i = 0; i < N; i += len)
            {
                std::complex<float> w (1.0f, 0.0f);
                const int halfLen = len >> 1;
                for (int j = 0; j < halfLen; ++j)
                {
                    const auto u = fftWork[static_cast<size_t> (i + j)];
                    const auto v = fftWork[static_cast<size_t> (i + j + halfLen)] * w;
                    fftWork[static_cast<size_t> (i + j)]           = u + v;
                    fftWork[static_cast<size_t> (i + j + halfLen)] = u - v;
                    w *= wlen;
                }
            }
        }

        const float scale = 2.0f / (static_cast<float> (N) * 0.5f); // Hann coherent gain compensation
        for (int k = 0; k < half; ++k)
        {
            const float mag = std::abs (fftWork[static_cast<size_t> (k)]) * scale;
            const float db  = (mag > 1.0e-5f) ? (20.0f * std::log10 (mag)) : -100.0f;
            float& sm       = spectrumDbSmoothed[static_cast<size_t> (k)];
            const float c   = (db > sm) ? 0.40f : 0.14f;
            sm += c * (db - sm);
        }
    }

    void paintSpectrum (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        constexpr int N    = MultibandMeterData::kFftSize;
        constexpr int half = N / 2;
        const float binHz  = static_cast<float> (lastSampleRate) / static_cast<float> (N);
        if (binHz <= 0.0f)
            return;

        juce::Path specPath;
        specPath.startNewSubPath (plot.getX(), plot.getBottom());

        constexpr float invPts = 1.0f / static_cast<float> (kSpecPoints);
        const float invBinHz   = 1.0f / binHz;

        for (int p = 0; p <= kSpecPoints; ++p)
        {
            const float x    = plot.getX() + (static_cast<float> (p) * invPts) * plot.getWidth();
            const float freq = specCurveFreqs[static_cast<size_t> (p)];

            // 1/6-octave bin averaging around `freq`
            const int kLo = std::clamp (static_cast<int> (std::floor (freq * 0.94f * invBinHz)), 1, half - 1);
            const int kHi = std::clamp (static_cast<int> (std::ceil  (freq * 1.06f * invBinHz)), kLo, half - 1);

            float sumDb = 0.0f;
            for (int k = kLo; k <= kHi; ++k)
                sumDb += spectrumDbSmoothed[static_cast<size_t> (k)];
            const float avgDb = sumDb / static_cast<float> (kHi - kLo + 1);

            // Map -78..0 dBFS onto plot bottom..top
            const float norm = std::clamp ((avgDb + 78.0f) * (1.0f / 78.0f), 0.0f, 1.0f);
            const float y    = plot.getBottom() - norm * plot.getHeight();
            specPath.lineTo (x, y);
        }

        specPath.lineTo (plot.getRight(), plot.getBottom());
        specPath.closeSubPath();

        g.setColour (theme.textSecondary.withAlpha (0.12f));
        g.fillPath (specPath);
        g.setColour (theme.textSecondary.withAlpha (0.24f));
        g.strokePath (specPath, juce::PathStrokeType (1.0f));
    }

    uint32_t computeVisualParamSignature() const noexcept
    {
        uint32_t h = 2166136261u;
        auto mixFloat = [&h] (float v) noexcept
        {
            uint32_t bits = 0;
            std::memcpy (&bits, &v, sizeof (bits));
            h ^= bits;
            h *= 16777619u;
        };
        for (size_t i = 0; i < 3; ++i)
            mixFloat (xoverRaw[i] != nullptr ? xoverRaw[i]->load (std::memory_order_relaxed) : 0.0f);
        mixFloat (slopeRaw != nullptr ? slopeRaw->load (std::memory_order_relaxed) : 1.0f);
        for (size_t b = 0; b < static_cast<size_t> (kNumBands); ++b)
        {
            mixFloat (gainRaw[b]   != nullptr ? gainRaw[b]->load   (std::memory_order_relaxed) : 0.0f);
            mixFloat (rangeRaw[b]  != nullptr ? rangeRaw[b]->load  (std::memory_order_relaxed) : -12.0f);
            mixFloat (soloRaw[b]   != nullptr ? soloRaw[b]->load   (std::memory_order_relaxed) : 0.0f);
            mixFloat (bypassRaw[b] != nullptr ? bypassRaw[b]->load (std::memory_order_relaxed) : 0.0f);
        }
        return h;
    }

    static constexpr int kCurveSteps = 160;
    static constexpr int kSpecPoints = 140;

    juce::AudioProcessorValueTreeState& apvts;
    complab::ui::CompLabTheme           theme;
    std::array<juce::Colour, kNumBands> bandColours;

    std::array<juce::RangedAudioParameter*, 3>         xoverParams {};
    std::array<std::atomic<float>*, 3>                 xoverRaw {};
    std::array<juce::RangedAudioParameter*, kNumBands> gainParams {};
    std::array<std::atomic<float>*, kNumBands>         gainRaw {};
    std::array<std::atomic<float>*, kNumBands>         rangeRaw {};
    std::array<std::atomic<float>*, kNumBands>         soloRaw {};
    std::array<std::atomic<float>*, kNumBands>         bypassRaw {};
    std::atomic<float>*                                slopeRaw = nullptr;

    std::array<float, kNumBands>       dispGainChange {};
    std::array<float, kCurveSteps + 1> transferCurveFreqs {};
    std::array<float, kSpecPoints + 1> specCurveFreqs {};
    uint32_t                           lastVisualParamSig = 0;
    bool                               spectrumSettled    = true;

    juce::TextButton                  specToggleButton;
    bool                              showSpectrum = true;
    int                               fftFrameSkip = 0;
    double                            lastSampleRate = 48000.0;
    std::array<float, MultibandMeterData::kFftSize>               hannWindow {};
    std::array<float, MultibandMeterData::kFftSize>               fftTimeBuf {};
    std::array<std::complex<float>, MultibandMeterData::kFftSize> fftWork {};
    std::array<float, MultibandMeterData::kFftSize / 2>           spectrumDbSmoothed {};

    int   hoverXover            = -1;
    int   hoverBand             = -1;
    int   externalHighlightBand = -1;
    int   dragXover             = -1;
    int   dragBandGain          = -1;
    float dragStartX            = 0.0f;
    float dragStartY            = 0.0f;
    float dragStartFreqHz       = 120.0f;
    float dragStartGainDb       = 0.0f;

    std::unique_ptr<juce::TextEditor> inlineEditor;
    int                               editingXoverIdx = -1;
};

} // namespace complab::mb4
