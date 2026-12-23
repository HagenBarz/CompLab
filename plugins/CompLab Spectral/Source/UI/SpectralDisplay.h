/*
  ==============================================================================

    CompLab Spectral
    Source/UI/SpectralDisplay.h

    Interactive real-time spectral analyzer & dynamic gain-reduction scope:
    - Live pre/post FFT spectrum traces (+ amber sidechain trace in Carve mode)
    - Glowing real-time per-frequency Gain Reduction curtain hanging from 0 dB
    - Draggable Low-Cut & High-Cut focus curtains (double-click to reset)
    - 4 interactive Sensitivity/Weighting nodes:
        * Drag X = frequency (30 Hz..16 kHz)
        * Drag Y = detector sensitivity (-12..+12 dB)
        * Mouse wheel over node = Q bandwidth (0.5..6.0)
        * Double-click node = reset sensitivity to 0.0 dB
    - Combined Sensitivity curve (Tilt + 4 nodes) drawn live across the plot
    - SPEC toggle button + DELTA LISTEN indicator

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "../DSP/SpectralModel.h"
#include "../DSP/SpectralMeterData.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace complab::spectral
{

class SpectralDisplay : public juce::Component
{
public:
    struct ParamBindings
    {
        juce::String modeId;
        juce::String tiltId;
        juce::String lowFocusId;
        juce::String highFocusId;
        juce::String deltaId;
        juce::String extScId;
        std::array<juce::String, kNumNodes> nodeFreqIds;
        std::array<juce::String, kNumNodes> nodeGainIds;
        std::array<juce::String, kNumNodes> nodeQIds;
    };

    SpectralDisplay (juce::AudioProcessorValueTreeState& apvtsRef,
                     const ParamBindings& bindingsToUse,
                     const complab::ui::CompLabTheme& themeToUse)
        : apvts (apvtsRef),
          bindings (bindingsToUse),
          theme (themeToUse)
    {
        smoothPreDb.fill  (-95.0f);
        smoothPostDb.fill (-95.0f);
        smoothScDb.fill   (-95.0f);
        smoothGrDb.fill   (0.0f);

        for (int i = 0; i <= kSensCurveSteps; ++i)
        {
            const float norm = static_cast<float> (i) / static_cast<float> (kSensCurveSteps);
            sensCurveFreqs[static_cast<size_t> (i)] = normXToFreqHz (norm);
        }

        specToggle.setClickingTogglesState (true);
        specToggle.setToggleState (true, juce::dontSendNotification);
        specToggle.setColour (juce::TextButton::buttonOnColourId, theme.accent);
        specToggle.setColour (juce::TextButton::textColourOnId,   juce::Colour (0xff0c0e12));
        specToggle.setColour (juce::TextButton::textColourOffId,  theme.textMuted);
        specToggle.onClick = [this] { showSpectrum = specToggle.getToggleState(); repaint(); };
        addAndMakeVisible (specToggle);
    }

    void updateFromMeterData (const SpectralMeterData& meter, bool audioActive) noexcept
    {
        const bool newExtSc = meter.isExtScActive();
        bool needsRepaint = audioActive || (newExtSc != extScConnected);
        extScConnected = newExtSc;

        // Check if any displayed parameter changed (e.g. preset load, knob turn, DAW automation while idle)
        const uint32_t paramSig = computeVisualParamSignature();
        if (paramSig != lastVisualParamSig)
        {
            lastVisualParamSig = paramSig;
            needsRepaint       = true;
        }

        int nPts = activePoints;
        if (audioActive)
        {
            nPts = meter.readCurves (rawPreDb, rawPostDb, rawScDb, rawGrDb);
        }
        else
        {
            nPts = std::clamp (meter.getActivePoints(), 16, kMaxSpectrumPoints);
            for (int i = 0; i < nPts; ++i)
            {
                const auto ii = static_cast<size_t> (i);
                rawPreDb[ii]  = -95.0f;
                rawPostDb[ii] = -95.0f;
                rawScDb[ii]   = -95.0f;
                rawGrDb[ii]   = 0.0f;
            }
        }

        const bool resChanged = (nPts != activePoints);
        activePoints = nPts;

        if (resChanged)
        {
            for (int i = 0; i < activePoints; ++i)
            {
                const auto ii = static_cast<size_t> (i);
                smoothPreDb[ii]  = rawPreDb[ii];
                smoothPostDb[ii] = rawPostDb[ii];
                smoothScDb[ii]   = rawScDb[ii];
                smoothGrDb[ii]   = rawGrDb[ii];
            }
            needsRepaint = true;
        }
        else if (audioActive || ! curvesSettled)
        {
            bool anyMoving = false;
            for (int i = 0; i < activePoints; ++i)
            {
                const auto ii = static_cast<size_t> (i);
                smoothPreDb[ii]  += ((rawPreDb[ii]  > smoothPreDb[ii])  ? 0.45f : 0.14f) * (rawPreDb[ii]  - smoothPreDb[ii]);
                smoothPostDb[ii] += ((rawPostDb[ii] > smoothPostDb[ii]) ? 0.45f : 0.14f) * (rawPostDb[ii] - smoothPostDb[ii]);
                smoothScDb[ii]   += ((rawScDb[ii]   > smoothScDb[ii])   ? 0.45f : 0.14f) * (rawScDb[ii]   - smoothScDb[ii]);
                const float grAlpha = (std::abs (rawGrDb[ii]) > std::abs (smoothGrDb[ii])) ? 0.55f : 0.16f;
                smoothGrDb[ii] += grAlpha * (rawGrDb[ii] - smoothGrDb[ii]);

                if (! audioActive)
                {
                    if (smoothPreDb[ii]  < -94.6f) smoothPreDb[ii]  = -95.0f;
                    if (smoothPostDb[ii] < -94.6f) smoothPostDb[ii] = -95.0f;
                    if (smoothScDb[ii]   < -94.6f) smoothScDb[ii]   = -95.0f;
                    if (std::abs (smoothGrDb[ii]) < 0.02f) smoothGrDb[ii] = 0.0f;

                    if (smoothPreDb[ii] > -95.0f || smoothPostDb[ii] > -95.0f
                     || smoothScDb[ii] > -95.0f  || std::abs (smoothGrDb[ii]) > 0.0f)
                        anyMoving = true;
                }
            }
            curvesSettled = (! audioActive) && (! anyMoving);
            needsRepaint  = true;
        }

        if (needsRepaint)
            repaint();
    }

    void resized() override
    {
        const auto plot = getPlotArea();
        specToggle.setBounds (juce::roundToInt (plot.getRight() - 46.0f),
                              juce::roundToInt (plot.getY() + 6.0f),
                              40,
                              18);
    }

    void paint (juce::Graphics& g) override
    {
        const auto outer = getLocalBounds().toFloat().reduced (0.5f);

        g.setColour (juce::Colour (0xff12151a));
        g.fillRoundedRectangle (outer, 6.0f);
        g.setColour (theme.border);
        g.drawRoundedRectangle (outer, 6.0f, 1.0f);

        const auto plot = getPlotArea();
        g.saveState();
        g.reduceClipRegion (plot.toNearestInt());

        // 1. Grid lines (log frequency + dB)
        drawGrid (g, plot);

        // Read live parameters
        const int   modeIdx    = juce::roundToInt (readParam (bindings.modeId, 0.0f));
        const float tiltDbOct  = readParam (bindings.tiltId, 0.0f);
        const float lowFocus   = readParam (bindings.lowFocusId, 20.0f);
        const float highFocus  = readParam (bindings.highFocusId, 20000.0f);
        const bool  isDelta    = readParam (bindings.deltaId, 0.0f) >= 0.5f;
        const bool  isCarve    = (modeIdx == static_cast<int> (SpectralModeId::Sidechain_Carve));
        const bool  useExtSc   = (readParam (bindings.extScId, 0.0f) >= 0.5f) || isCarve;

        std::array<SensitivityNode, kNumNodes> nodes {};
        for (int n = 0; n < kNumNodes; ++n)
        {
            const auto ni = static_cast<size_t> (n);
            nodes[ni].freqHz = readParam (bindings.nodeFreqIds[ni], 1000.0f);
            nodes[ni].gainDb = readParam (bindings.nodeGainIds[ni], 0.0f);
            nodes[ni].q      = readParam (bindings.nodeQIds[ni],    1.2f);
        }

        // 2. Live Pre / Post / Sidechain Spectrum
        if (showSpectrum)
        {
            drawSpectrumTrace (g, plot, smoothPreDb,  juce::Colours::white.withAlpha (0.07f), juce::Colours::white.withAlpha (0.18f), 1.0f);
            if (useExtSc && extScConnected)
                drawSpectrumTrace (g, plot, smoothScDb, juce::Colour (0xffe8a33a).withAlpha (0.10f), juce::Colour (0xffe8a33a).withAlpha (0.55f), 1.2f);
            drawSpectrumTrace (g, plot, smoothPostDb, theme.accent.withAlpha (0.06f), juce::Colour (0xffd8eef2).withAlpha (0.65f), 1.25f);
        }

        // 3. Spectral Gain Reduction Curtain hanging from 0 dB line
        drawGrCurtain (g, plot, isDelta);

        // 4. Shaded Focus Cut regions (outside Low/High Focus)
        const float lowX  = freqToX (lowFocus, plot);
        const float highX = freqToX (highFocus, plot);

        if (lowFocus > 21.0f)
        {
            g.setColour (juce::Colour (0xff0b0d10).withAlpha (0.62f));
            g.fillRect (plot.getX(), plot.getY(), std::max (0.0f, lowX - plot.getX()), plot.getHeight());
        }
        if (highFocus < 19800.0f)
        {
            g.setColour (juce::Colour (0xff0b0d10).withAlpha (0.62f));
            g.fillRect (highX, plot.getY(), std::max (0.0f, plot.getRight() - highX), plot.getHeight());
        }

        // 5. Combined Sensitivity / Weighting Curve (Tilt + 4 nodes)
        drawSensitivityCurve (g, plot, tiltDbOct, nodes, lowFocus, highFocus);

        // 6. Focus Boundary Handles (Low / High Cut)
        drawFocusHandle (g, plot, lowX,  lowFocus,  true,  hoverTarget == DragTarget::LowFocus  || activeDrag == DragTarget::LowFocus);
        drawFocusHandle (g, plot, highX, highFocus, false, hoverTarget == DragTarget::HighFocus || activeDrag == DragTarget::HighFocus);

        // 7. Four Interactive Sensitivity Nodes
        for (int n = 0; n < kNumNodes; ++n)
        {
            const auto ni   = static_cast<size_t> (n);
            const float nx  = freqToX (nodes[ni].freqHz, plot);
            const float ny  = sensitivityDbToY (nodes[ni].gainDb, plot);
            const bool hot  = (hoverTarget == DragTarget::Node && hoverNodeIdx == n)
                           || (activeDrag  == DragTarget::Node && dragNodeIdx  == n);
            drawNodeHandle (g, n, nx, ny, nodes[ni], hot, plot);
        }

        // 8. Status badges (DELTA / Carve hint)
        if (isDelta)
        {
            const juce::Rectangle<float> pill (plot.getX() + 8.0f, plot.getY() + 6.0f, 92.0f, 18.0f);
            g.setColour (juce::Colour (0xffe59b32).withAlpha (0.24f));
            g.fillRoundedRectangle (pill, 4.0f);
            g.setColour (juce::Colour (0xffe59b32));
            g.drawRoundedRectangle (pill, 4.0f, 1.0f);
            g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
            g.drawText ("DELTA LISTEN", pill, juce::Justification::centred, false);
        }
        else if (isCarve && ! extScConnected)
        {
            const juce::Rectangle<float> pill (plot.getX() + 8.0f, plot.getY() + 6.0f, 206.0f, 18.0f);
            g.setColour (juce::Colour (0xffe59b32).withAlpha (0.16f));
            g.fillRoundedRectangle (pill, 4.0f);
            g.setColour (juce::Colour (0xffe59b32).withAlpha (0.80f));
            g.drawRoundedRectangle (pill, 4.0f, 1.0f);
            g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
            g.drawText ("ROUTE EXTERNAL SIDECHAIN (EXT)", pill, juce::Justification::centred, false);
        }

        g.restoreState();

        // Axis labels outside clip
        drawAxisLabels (g, plot);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        updateHover (e.position);
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        if (activeDrag == DragTarget::None)
        {
            hoverTarget  = DragTarget::None;
            hoverNodeIdx = -1;
            setMouseCursor (juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        updateHover (e.position);
        activeDrag  = hoverTarget;
        dragNodeIdx = hoverNodeIdx;

        if (activeDrag == DragTarget::Node && dragNodeIdx >= 0)
        {
            beginParamGesture (bindings.nodeFreqIds[static_cast<size_t> (dragNodeIdx)]);
            beginParamGesture (bindings.nodeGainIds[static_cast<size_t> (dragNodeIdx)]);
        }
        else if (activeDrag == DragTarget::LowFocus)
        {
            beginParamGesture (bindings.lowFocusId);
        }
        else if (activeDrag == DragTarget::HighFocus)
        {
            beginParamGesture (bindings.highFocusId);
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto plot = getPlotArea();

        if (activeDrag == DragTarget::Node && dragNodeIdx >= 0)
        {
            const auto ni   = static_cast<size_t> (dragNodeIdx);
            const float fx  = std::clamp (xToFreq (e.position.x, plot), 30.0f, 16000.0f);
            const float gdb = std::clamp (yToSensitivityDb (e.position.y, plot), -12.0f, 12.0f);
            setParamValue (bindings.nodeFreqIds[ni], fx);
            setParamValue (bindings.nodeGainIds[ni], gdb);
            repaint();
        }
        else if (activeDrag == DragTarget::LowFocus)
        {
            const float highF = readParam (bindings.highFocusId, 20000.0f);
            const float fx    = std::clamp (xToFreq (e.position.x, plot), 20.0f, std::min (8000.0f, highF * 0.75f));
            setParamValue (bindings.lowFocusId, fx);
            repaint();
        }
        else if (activeDrag == DragTarget::HighFocus)
        {
            const float lowF = readParam (bindings.lowFocusId, 20.0f);
            const float fx   = std::clamp (xToFreq (e.position.x, plot), std::max (200.0f, lowF * 1.35f), 20000.0f);
            setParamValue (bindings.highFocusId, fx);
            repaint();
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (activeDrag == DragTarget::Node && dragNodeIdx >= 0)
        {
            endParamGesture (bindings.nodeFreqIds[static_cast<size_t> (dragNodeIdx)]);
            endParamGesture (bindings.nodeGainIds[static_cast<size_t> (dragNodeIdx)]);
        }
        else if (activeDrag == DragTarget::LowFocus)
        {
            endParamGesture (bindings.lowFocusId);
        }
        else if (activeDrag == DragTarget::HighFocus)
        {
            endParamGesture (bindings.highFocusId);
        }

        activeDrag  = DragTarget::None;
        dragNodeIdx = -1;
        updateHover (e.position);
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        updateHover (e.position);
        if (hoverTarget == DragTarget::Node && hoverNodeIdx >= 0)
        {
            const auto ni = static_cast<size_t> (hoverNodeIdx);
            setParamAsCompleteGesture (bindings.nodeGainIds[ni], 0.0f);
            setParamAsCompleteGesture (bindings.nodeQIds[ni],    1.2f);
            repaint();
        }
        else if (hoverTarget == DragTarget::LowFocus)
        {
            setParamAsCompleteGesture (bindings.lowFocusId, 20.0f);
            repaint();
        }
        else if (hoverTarget == DragTarget::HighFocus)
        {
            setParamAsCompleteGesture (bindings.highFocusId, 20000.0f);
            repaint();
        }
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        updateHover (e.position);
        if (hoverTarget == DragTarget::Node && hoverNodeIdx >= 0)
        {
            const auto ni = static_cast<size_t> (hoverNodeIdx);
            const float curQ = readParam (bindings.nodeQIds[ni], 1.2f);
            const float nextQ = std::clamp (curQ * std::pow (1.18f, wheel.deltaY * 3.0f), 0.5f, 6.0f);
            setParamAsCompleteGesture (bindings.nodeQIds[ni], nextQ);
            repaint();
        }
    }

private:
    enum class DragTarget { None, Node, LowFocus, HighFocus };

    juce::Rectangle<float> getPlotArea() const noexcept
    {
        return getLocalBounds().toFloat().withTrimmedLeft (34.0f).withTrimmedRight (12.0f)
                                         .withTrimmedTop (8.0f).withTrimmedBottom (20.0f);
    }

    static float freqToX (float freqHz, const juce::Rectangle<float>& plot) noexcept
    {
        return plot.getX() + freqHzToNormX (freqHz) * plot.getWidth();
    }

    static float xToFreq (float x, const juce::Rectangle<float>& plot) noexcept
    {
        const float norm = (x - plot.getX()) / std::max (1.0f, plot.getWidth());
        return normXToFreqHz (norm);
    }

    // Sensitivity curve Y mapping: +12 dB at top, 0 dB at 36% down, -12 dB at 72% down (matches GR space cleanly)
    static float sensitivityDbToY (float db, const juce::Rectangle<float>& plot) noexcept
    {
        const float zeroY = plot.getY() + plot.getHeight() * 0.38f;
        const float pxPerDb = (plot.getHeight() * 0.34f) / 12.0f;
        return zeroY - db * pxPerDb;
    }

    static float yToSensitivityDb (float y, const juce::Rectangle<float>& plot) noexcept
    {
        const float zeroY = plot.getY() + plot.getHeight() * 0.38f;
        const float pxPerDb = (plot.getHeight() * 0.34f) / 12.0f;
        return (zeroY - y) / std::max (0.1f, pxPerDb);
    }

    // Bipolar gain curtain: cuts hang from 0 dB (38% down) to -24 dB at bottom;
    // upward boosts rise from 0 dB up to +12 dB on the sensitivity scale
    static float grDbToY (float grDb, const juce::Rectangle<float>& plot) noexcept
    {
        if (grDb > 0.0f)
            return sensitivityDbToY (std::clamp (grDb, 0.0f, 12.0f), plot);

        const float zeroY = plot.getY() + plot.getHeight() * 0.38f;
        const float depth = std::clamp (-grDb, 0.0f, 24.0f) / 24.0f;
        return zeroY + depth * (plot.getBottom() - zeroY);
    }

    // Spectrum trace Y mapping: 0 dBFS at top, -72 dBFS at bottom
    static float specDbToY (float db, const juce::Rectangle<float>& plot) noexcept
    {
        const float norm = std::clamp ((db + 72.0f) / 72.0f, 0.0f, 1.0f);
        return plot.getBottom() - norm * plot.getHeight();
    }

    float readParam (const juce::String& id, float fallback) const noexcept
    {
        if (auto* p = apvts.getRawParameterValue (id))
            return p->load (std::memory_order_relaxed);
        return fallback;
    }

    void beginParamGesture (const juce::String& id)
    {
        if (auto* p = apvts.getParameter (id))
            p->beginChangeGesture();
    }

    void endParamGesture (const juce::String& id)
    {
        if (auto* p = apvts.getParameter (id))
            p->endChangeGesture();
    }

    void setParamValue (const juce::String& id, float rawVal)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (rawVal));
    }

    void setParamAsCompleteGesture (const juce::String& id, float rawVal)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (rawVal));
            p->endChangeGesture();
        }
    }

    void updateHover (juce::Point<float> pos)
    {
        const auto plot = getPlotArea();
        DragTarget nextTarget = DragTarget::None;
        int nextNode = -1;

        // 1. Check 4 Sensitivity Nodes first
        float bestDist = 14.0f;
        for (int n = 0; n < kNumNodes; ++n)
        {
            const auto ni = static_cast<size_t> (n);
            const float nx = freqToX (readParam (bindings.nodeFreqIds[ni], 1000.0f), plot);
            const float ny = sensitivityDbToY (readParam (bindings.nodeGainIds[ni], 0.0f), plot);
            const float d  = pos.getDistanceFrom ({ nx, ny });
            if (d < bestDist)
            {
                bestDist   = d;
                nextTarget = DragTarget::Node;
                nextNode   = n;
            }
        }

        // 2. Check Focus Cut lines
        if (nextTarget == DragTarget::None && plot.expanded (10.0f, 0.0f).contains (pos))
        {
            const float lowX  = freqToX (readParam (bindings.lowFocusId, 20.0f), plot);
            const float highX = freqToX (readParam (bindings.highFocusId, 20000.0f), plot);

            if (std::abs (pos.x - lowX) < 9.0f)
                nextTarget = DragTarget::LowFocus;
            else if (std::abs (pos.x - highX) < 9.0f)
                nextTarget = DragTarget::HighFocus;
        }

        if (nextTarget != hoverTarget || nextNode != hoverNodeIdx)
        {
            hoverTarget  = nextTarget;
            hoverNodeIdx = nextNode;

            if (hoverTarget == DragTarget::Node)
                setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            else if (hoverTarget == DragTarget::LowFocus || hoverTarget == DragTarget::HighFocus)
                setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
            else
                setMouseCursor (juce::MouseCursor::NormalCursor);

            repaint();
        }
    }

    void drawGrid (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        static constexpr float kFreqs[] = { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        for (float f : kFreqs)
        {
            const float x = freqToX (f, plot);
            g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
        }

        // Horizontal reference lines (+12, +6, 0, -6, -12, -18 dB)
        for (float db : { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f, -18.0f })
        {
            const float y = (db >= 0.0f) ? sensitivityDbToY (db, plot) : grDbToY (db, plot);
            const bool isZero = (std::abs (db) < 0.1f);
            g.setColour (juce::Colours::white.withAlpha (isZero ? 0.22f : 0.06f));
            g.drawHorizontalLine (juce::roundToInt (y), plot.getX(), plot.getRight());
        }
    }

    void drawAxisLabels (juce::Graphics& g, const juce::Rectangle<float>& plot) const
    {
        g.setColour (theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (9.5f)));

        static constexpr struct { float f; const char* lbl; } kFreqLabels[] = {
            { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" }, { 500.0f, "500" },
            { 1000.0f, "1k" }, { 2000.0f, "2k" }, { 5000.0f, "5k" }, { 10000.0f, "10k" }
        };

        for (const auto& item : kFreqLabels)
        {
            const float x = freqToX (item.f, plot);
            g.drawText (item.lbl,
                        juce::Rectangle<float> (x - 16.0f, plot.getBottom() + 2.0f, 32.0f, 14.0f),
                        juce::Justification::centred, false);
        }

        static constexpr struct { float db; const char* lbl; bool isSens; } kDbLabels[] = {
            {  12.0f, "+12", true  },
            {   0.0f, "0dB", true  },
            {  -6.0f, "-6",  false },
            { -12.0f, "-12", false },
            { -18.0f, "-18", false }
        };

        for (const auto& item : kDbLabels)
        {
            const float y = item.isSens ? sensitivityDbToY (item.db, plot) : grDbToY (item.db, plot);
            g.drawText (item.lbl,
                        juce::Rectangle<float> (2.0f, y - 6.0f, 29.0f, 12.0f),
                        juce::Justification::centredRight, false);
        }
    }

    void drawSpectrumTrace (juce::Graphics& g,
                            const juce::Rectangle<float>& plot,
                            const std::array<float, kMaxSpectrumPoints>& dbArr,
                            juce::Colour fillCol,
                            juce::Colour strokeCol,
                            float strokeWidth) const
    {
        const int nPts = std::clamp (activePoints, 16, kMaxSpectrumPoints);
        const float invDenom = 1.0f / static_cast<float> (nPts - 1);

        juce::Path linePath;
        for (int i = 0; i < nPts; ++i)
        {
            const float x = plot.getX() + (static_cast<float> (i) * invDenom) * plot.getWidth();
            const float y = specDbToY (dbArr[static_cast<size_t> (i)], plot);
            if (i == 0)
                linePath.startNewSubPath (x, y);
            else
                linePath.lineTo (x, y);
        }

        juce::Path fillPath (linePath);
        fillPath.lineTo (plot.getRight(), plot.getBottom());
        fillPath.lineTo (plot.getX(),     plot.getBottom());
        fillPath.closeSubPath();

        g.setColour (fillCol);
        g.fillPath (fillPath);

        g.setColour (strokeCol);
        g.strokePath (linePath, juce::PathStrokeType (strokeWidth, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
    }

    void drawGrCurtain (juce::Graphics& g, const juce::Rectangle<float>& plot, bool isDelta) const
    {
        const int nPts = std::clamp (activePoints, 16, kMaxSpectrumPoints);
        const float invDenom = 1.0f / static_cast<float> (nPts - 1);
        const float zeroY = sensitivityDbToY (0.0f, plot);
        const juce::Colour cutCol   = isDelta ? juce::Colour (0xffe59b32) : theme.accent;
        const juce::Colour boostCol = isDelta ? juce::Colour (0xffe59b32) : juce::Colour (0xff3fd48a);

        juce::Path cutLine;
        juce::Path boostLine;
        bool hasCut   = false;
        bool hasBoost = false;

        for (int i = 0; i < nPts; ++i)
        {
            const float x  = plot.getX() + (static_cast<float> (i) * invDenom) * plot.getWidth();
            const float db = smoothGrDb[static_cast<size_t> (i)];
            const float yCut   = (db < 0.0f) ? grDbToY (db, plot) : zeroY;
            const float yBoost = (db > 0.0f) ? grDbToY (db, plot) : zeroY;

            if (db < -0.02f) hasCut   = true;
            if (db >  0.02f) hasBoost = true;

            if (i == 0)
            {
                cutLine.startNewSubPath   (x, yCut);
                boostLine.startNewSubPath (x, yBoost);
            }
            else
            {
                cutLine.lineTo   (x, yCut);
                boostLine.lineTo (x, yBoost);
            }
        }

        if (hasCut)
        {
            juce::Path cutCurtain (cutLine);
            cutCurtain.lineTo (plot.getRight(), zeroY);
            cutCurtain.lineTo (plot.getX(),     zeroY);
            cutCurtain.closeSubPath();

            juce::ColourGradient grad (cutCol.withAlpha (0.34f), 0.0f, zeroY,
                                       cutCol.withAlpha (0.08f), 0.0f, plot.getBottom(), false);
            g.setGradientFill (grad);
            g.fillPath (cutCurtain);

            g.setColour (cutCol.withAlpha (0.92f));
            g.strokePath (cutLine, juce::PathStrokeType (1.8f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
        }

        if (hasBoost)
        {
            juce::Path boostCurtain (boostLine);
            boostCurtain.lineTo (plot.getRight(), zeroY);
            boostCurtain.lineTo (plot.getX(),     zeroY);
            boostCurtain.closeSubPath();

            juce::ColourGradient grad (boostCol.withAlpha (0.34f), 0.0f, zeroY,
                                       boostCol.withAlpha (0.08f), 0.0f, plot.getY(), false);
            g.setGradientFill (grad);
            g.fillPath (boostCurtain);

            g.setColour (boostCol.withAlpha (0.92f));
            g.strokePath (boostLine, juce::PathStrokeType (1.8f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
        }
    }

    void drawSensitivityCurve (juce::Graphics& g,
                               const juce::Rectangle<float>& plot,
                               float tiltDbOct,
                               const std::array<SensitivityNode, kNumNodes>& nodes,
                               float lowFocusHz,
                               float highFocusHz) const
    {
        bool dirty = (! sensCacheValid)
                  || (plot != cachedSensPlot)
                  || (std::abs (tiltDbOct   - cachedSensTilt)   > 1.0e-4f)
                  || (std::abs (lowFocusHz  - cachedSensLowF)   > 1.0e-2f)
                  || (std::abs (highFocusHz - cachedSensHighF)  > 1.0e-1f);

        if (! dirty)
        {
            for (size_t n = 0; n < static_cast<size_t> (kNumNodes); ++n)
            {
                if (std::abs (nodes[n].freqHz - cachedSensNodes[n].freqHz) > 1.0e-2f
                 || std::abs (nodes[n].gainDb - cachedSensNodes[n].gainDb) > 1.0e-4f
                 || std::abs (nodes[n].q      - cachedSensNodes[n].q)      > 1.0e-4f)
                {
                    dirty = true;
                    break;
                }
            }
        }

        if (dirty)
        {
            cachedSensPath.clear();
            const float invSteps = 1.0f / static_cast<float> (kSensCurveSteps);
            for (int i = 0; i <= kSensCurveSteps; ++i)
            {
                const float norm = static_cast<float> (i) * invSteps;
                const float f    = sensCurveFreqs[static_cast<size_t> (i)];
                const float wDb  = evaluateWeightDb (f, tiltDbOct, nodes);
                const float mask = evaluateFocusMask (f, lowFocusHz, highFocusHz);
                const float x    = plot.getX() + norm * plot.getWidth();
                const float y    = sensitivityDbToY (wDb * mask, plot);

                if (i == 0)
                    cachedSensPath.startNewSubPath (x, y);
                else
                    cachedSensPath.lineTo (x, y);
            }

            cachedSensPlot  = plot;
            cachedSensTilt  = tiltDbOct;
            cachedSensLowF  = lowFocusHz;
            cachedSensHighF = highFocusHz;
            cachedSensNodes = nodes;
            sensCacheValid  = true;
        }

        g.setColour (juce::Colour (0xfff2c96b).withAlpha (0.78f));
        g.strokePath (cachedSensPath, juce::PathStrokeType (1.4f, juce::PathStrokeType::beveled, juce::PathStrokeType::butt));
    }

    void drawFocusHandle (juce::Graphics& g,
                          const juce::Rectangle<float>& plot,
                          float x,
                          float freqHz,
                          bool isLow,
                          bool hot) const
    {
        const bool active = isLow ? (freqHz > 21.0f) : (freqHz < 19800.0f);
        const juce::Colour lineCol = hot ? theme.accent
                                         : (active ? theme.textSecondary.withAlpha (0.75f)
                                                   : theme.textMuted.withAlpha (0.35f));

        g.setColour (lineCol);
        g.drawLine (x, plot.getY(), x, plot.getBottom(), hot ? 1.8f : 1.1f);

        // Small discoverable drag tab at the bottom of the focus curtain
        juce::Path tab;
        const float ty = plot.getBottom() - 2.0f;
        if (isLow)
        {
            tab.addTriangle (x, ty - 10.0f, x + 7.0f, ty - 5.0f, x, ty);
        }
        else
        {
            tab.addTriangle (x, ty - 10.0f, x - 7.0f, ty - 5.0f, x, ty);
        }
        g.setColour (lineCol.withAlpha (hot ? 0.95f : (active ? 0.75f : 0.45f)));
        g.fillPath (tab);

        if (active || hot)
        {
            const juce::String txt = (freqHz >= 1000.0f)
                                         ? (juce::String (freqHz * 0.001f, 1) + "k")
                                         : (juce::String (juce::roundToInt (freqHz)) + "Hz");
            const float bx = isLow ? (x + 4.0f) : (x - 42.0f);
            const juce::Rectangle<float> badge (std::clamp (bx, plot.getX() + 2.0f, plot.getRight() - 40.0f),
                                                plot.getBottom() - 20.0f, 38.0f, 15.0f);
            g.setColour (theme.barBg.withAlpha (0.88f));
            g.fillRoundedRectangle (badge, 3.0f);
            g.setColour (lineCol);
            g.drawRoundedRectangle (badge, 3.0f, 1.0f);
            g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
            g.drawText (txt, badge, juce::Justification::centred, false);
        }
    }

    void drawNodeHandle (juce::Graphics& g,
                         int idx,
                         float x,
                         float y,
                         const SensitivityNode& node,
                         bool hot,
                         const juce::Rectangle<float>& plot) const
    {
        const bool moved = std::abs (node.gainDb) >= 0.1f;
        const float r    = hot ? 8.5f : 7.0f;
        const juce::Colour col = hot ? juce::Colour (0xffffde8a)
                                     : (moved ? juce::Colour (0xfff2c96b)
                                              : juce::Colour (0xff8a96a6));

        g.setColour (juce::Colour (0xff12151a).withAlpha (0.92f));
        g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);

        g.setColour (col);
        g.drawEllipse (x - r, y - r, r * 2.0f, r * 2.0f, hot ? 2.0f : 1.4f);

        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText (juce::String (idx + 1),
                    juce::Rectangle<float> (x - r, y - r, r * 2.0f, r * 2.0f),
                    juce::Justification::centred, false);

        if (hot)
        {
            const juce::String fStr = (node.freqHz >= 1000.0f)
                                          ? (juce::String (node.freqHz * 0.001f, 2) + " kHz")
                                          : (juce::String (juce::roundToInt (node.freqHz)) + " Hz");
            const juce::String gStr = (node.gainDb >= 0.0f ? "+" : "") + juce::String (node.gainDb, 1) + " dB";
            const juce::String info = fStr + "  " + gStr + "  Q " + juce::String (node.q, 1);

            const float tw = 128.0f;
            const float tx = std::clamp (x - tw * 0.5f, plot.getX() + 4.0f, plot.getRight() - tw - 4.0f);
            const float ty = (y > plot.getY() + 28.0f) ? (y - 26.0f) : (y + 13.0f);
            const juce::Rectangle<float> tip (tx, ty, tw, 17.0f);

            g.setColour (theme.barBg.withAlpha (0.94f));
            g.fillRoundedRectangle (tip, 4.0f);
            g.setColour (col.withAlpha (0.85f));
            g.drawRoundedRectangle (tip, 4.0f, 1.0f);
            g.setColour (theme.textPrimary);
            g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
            g.drawText (info, tip, juce::Justification::centred, false);
        }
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
        mixFloat (readParam (bindings.modeId,      0.0f));
        mixFloat (readParam (bindings.tiltId,      0.0f));
        mixFloat (readParam (bindings.lowFocusId,  20.0f));
        mixFloat (readParam (bindings.highFocusId, 20000.0f));
        mixFloat (readParam (bindings.deltaId,     0.0f));
        mixFloat (readParam (bindings.extScId,     0.0f));
        for (int n = 0; n < kNumNodes; ++n)
        {
            const auto ni = static_cast<size_t> (n);
            mixFloat (readParam (bindings.nodeFreqIds[ni], 1000.0f));
            mixFloat (readParam (bindings.nodeGainIds[ni], 0.0f));
            mixFloat (readParam (bindings.nodeQIds[ni],    1.2f));
        }
        return h;
    }

    static constexpr int kSensCurveSteps = 200;

    juce::AudioProcessorValueTreeState& apvts;
    ParamBindings                       bindings;
    complab::ui::CompLabTheme           theme;

    juce::TextButton                       specToggle { "SPEC" };
    bool                                   showSpectrum       = true;
    bool                                   extScConnected     = false;
    bool                                   curvesSettled      = true;
    int                                    activePoints       = 256;
    uint32_t                               lastVisualParamSig = 0;

    std::array<float, kSensCurveSteps + 1> sensCurveFreqs {};
    mutable bool                           sensCacheValid  = false;
    mutable juce::Rectangle<float>         cachedSensPlot {};
    mutable float                          cachedSensTilt  = 0.0f;
    mutable float                          cachedSensLowF  = 20.0f;
    mutable float                          cachedSensHighF = 20000.0f;
    mutable std::array<SensitivityNode, kNumNodes> cachedSensNodes {};
    mutable juce::Path                     cachedSensPath;

    std::array<float, kMaxSpectrumPoints>  rawPreDb {};
    std::array<float, kMaxSpectrumPoints>  rawPostDb {};
    std::array<float, kMaxSpectrumPoints>  rawScDb {};
    std::array<float, kMaxSpectrumPoints>  rawGrDb {};

    std::array<float, kMaxSpectrumPoints>  smoothPreDb {};
    std::array<float, kMaxSpectrumPoints>  smoothPostDb {};
    std::array<float, kMaxSpectrumPoints>  smoothScDb {};
    std::array<float, kMaxSpectrumPoints>  smoothGrDb {};

    DragTarget hoverTarget  = DragTarget::None;
    int        hoverNodeIdx = -1;
    DragTarget activeDrag   = DragTarget::None;
    int        dragNodeIdx  = -1;
};

} // namespace complab::spectral
