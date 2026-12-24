/*
  ==============================================================================

    CompLab Shared UI
    UI/AnalogVuMeter.h

    Classic backlit analog VU / Gain Reduction meter with smooth ballistics,
    red zone, glass highlight, and crisp numeric readout.

  ==============================================================================
*/

#pragma once

#include "CompLabTheme.h"
#include "../CompLab_Core.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>
#include <functional>

namespace complab::ui
{

enum class VuMeterMode : int
{
    GainReduction = 0,
    Output        = 1,
    Input         = 2
};

class AnalogVuMeter : public juce::Component,
                      public juce::SettableTooltipClient
{
public:
    explicit AnalogVuMeter (CompLabTheme themeToUse = CompLabTheme::makeOpto())
        : theme (themeToUse)
    {
    }

    void setShowClipLed (bool shouldShow) noexcept
    {
        if (showClipLed != shouldShow)
        {
            showClipLed = shouldShow;
            setMouseCursor (showClipLed ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
            setTooltip (showClipLed ? "Click VU meter to clear latched CLIP LED" : "");
            repaint();
        }
    }

    std::function<void()> onClipReset;

    void setClippedState (bool isClippedNow) noexcept
    {
        if (clipped != isClippedNow)
        {
            clipped = isClippedNow;
            lastPaintedClipped = isClippedNow;
            repaint();
        }
    }

    void resetClip() noexcept
    {
        if (clipped)
        {
            clipped = false;
            lastPaintedClipped = false;
            repaint();
        }

        if (onClipReset != nullptr)
            onClipReset();
    }

    bool isClipped() const noexcept { return clipped; }

    void mouseDown (const juce::MouseEvent&) override
    {
        if (showClipLed && clipped)
            resetClip();
    }

    void setMode (VuMeterMode newMode) noexcept
    {
        if (mode != newMode)
        {
            mode = newMode;
            lastPaintedNeedleNorm = -1.0f;
            lastPaintedDisplayDb  = -999.0f;
            repaint();
        }
    }

    VuMeterMode getMode() const noexcept { return mode; }

    /** Call periodically from the editor timer (e.g. 60 Hz).
        - grDb: positive gain reduction in dB (0 = none, 6 = 6 dB GR)
        - inputDb: input level in dBFS
        - outputDb: output level in dBFS
        - outputPeakLin: optional linear output peak (latches red CLIP LED if >= 0.9995)
    */
    void updateLevels (float grDb, float inputDb, float outputDb, float outputPeakLin = 0.0f) noexcept
    {
        if (outputPeakLin >= 0.9995f)
            clipped = true;

        float targetNorm = 0.0f;

        if (mode == VuMeterMode::GainReduction)
        {
            // Authentic hardware VU meter: needle rests at 0 VU (just left of red zone)
            // and swings leftward across -1, -2, -3, -5, -7, -10, -20 as GR increases.
            const float clampedGr = std::clamp (grDb, 0.0f, 20.0f);
            targetNorm = vuDbToNormalized (-clampedGr);
            targetDisplayDb = -clampedGr;
        }
        else
        {
            // Standard VU calibration: -18 dBFS == 0 VU, range -20 VU .. +3 VU
            const float levelDb = (mode == VuMeterMode::Input) ? inputDb : outputDb;
            const float vuDb    = std::clamp (levelDb + 18.0f, -20.0f, 3.0f);
            targetNorm = vuDbToNormalized (vuDb);
            targetDisplayDb = std::max (levelDb, -65.0f);
        }

        // Authentic analog VU ballistics (~300 ms ANSI C16.5 return at 60 Hz).
        // Ensures a smooth, natural needle return both on fast compressor releases
        // and when audio stops abruptly / DAW transport pauses.
        const bool movingTowardSignal = (mode == VuMeterMode::GainReduction)
                                            ? (targetNorm < currentNeedleNorm)
                                            : (targetNorm > currentNeedleNorm);
        constexpr float attackCoeff = 0.34f;
        constexpr float returnCoeff = 0.12f;
        const float     coeff       = movingTowardSignal ? attackCoeff : returnCoeff;

        currentNeedleNorm += coeff * (targetNorm - currentNeedleNorm);
        currentDisplayDb  += coeff * (targetDisplayDb - currentDisplayDb);

        // Snap cleanly to exact target once visually indistinguishable so the needle
        // always reaches exact 0 VU / 0.0 dB instead of stalling slightly short.
        if (std::abs (targetNorm - currentNeedleNorm) < 0.00025f)
            currentNeedleNorm = targetNorm;

        if (std::abs (targetDisplayDb - currentDisplayDb) < 0.01f)
            currentDisplayDb = targetDisplayDb;

        // Compare against the LAST PAINTED state (not the previous frame) so very slow
        // release tails (e.g. LA-2A opto memory, Fairchild TC 4, Auto-Release) keep
        // repainting smoothly all the way back to zero while still skipping idle repaints.
        const bool needleMoved  = std::abs (currentNeedleNorm - lastPaintedNeedleNorm) > 0.0004f;
        const bool displayMoved = std::abs (currentDisplayDb  - lastPaintedDisplayDb)  > 0.015f;
        const bool justSettled  = (currentNeedleNorm == targetNorm && lastPaintedNeedleNorm != targetNorm)
                               || (currentDisplayDb  == targetDisplayDb && lastPaintedDisplayDb != targetDisplayDb);
        const bool clipChanged  = (clipped != lastPaintedClipped);

        if (needleMoved || displayMoved || justSettled || clipChanged)
        {
            lastPaintedNeedleNorm = currentNeedleNorm;
            lastPaintedDisplayDb  = currentDisplayDb;
            lastPaintedClipped    = clipped;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // 1. Outer recessed bezel
        g.setColour (theme.vuBezel);
        g.fillRoundedRectangle (bounds, 8.0f);
        g.setColour (theme.border);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.2f);

        // 2. Backlit warm cream face
        const auto face = bounds.reduced (7.0f);
        juce::ColourGradient faceGrad (theme.vuFaceTop,
                                       face.getCentreX(), face.getY() + face.getHeight() * 0.15f,
                                       theme.vuFaceBottom,
                                       face.getCentreX(), face.getBottom(),
                                       true);
        g.setGradientFill (faceGrad);
        g.fillRoundedRectangle (face, 4.0f);

        // Inner vignette shadow around glass edges
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (face.reduced (0.5f), 4.0f, 2.0f);

        // 3. Scale geometry
        const float pivotX = face.getCentreX();
        const float pivotY = face.getBottom() + face.getHeight() * 0.30f;
        const float arcR   = face.getHeight() * 0.96f;

        static constexpr float angleLeft  = -0.74f; // ~ -42 deg
        static constexpr float angleRight =  0.74f; // ~ +42 deg

        auto normToAngle = [] (float n) noexcept
        {
            return angleLeft + std::clamp (n, 0.0f, 1.0f) * (angleRight - angleLeft);
        };

        // Clip everything inside meter window
        g.saveState();
        g.reduceClipRegion (face.toNearestInt());

        // Authentic unified VU scale (-20..0 in dark ink, 0..+3 in red on the right)
        {
            const float zeroAngle = normToAngle (vuDbToNormalized (0.0f));

            juce::Path mainArc;
            mainArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, angleLeft, zeroAngle, true);
            g.setColour (theme.vuInk);
            g.strokePath (mainArc, juce::PathStrokeType (1.8f));

            juce::Path redArc;
            redArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, zeroAngle, angleRight, true);
            g.setColour (theme.vuRed);
            g.strokePath (redArc, juce::PathStrokeType (2.6f));

            constexpr std::array<float, 9> vuTicks { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 3.0f };
            for (float vu : vuTicks)
            {
                const float a = normToAngle (vuDbToNormalized (vu));
                const bool isRed = (vu > 0.0f);
                juce::String label = (vu > 0.0f) ? ("+" + juce::String (static_cast<int> (vu)))
                                                 : juce::String (static_cast<int> (vu));
                drawTickAndLabel (g, pivotX, pivotY, arcR, a, label, isRed);
            }
        }

        // Center badge text ("GR" / "OUT VU" / "IN VU")
        g.setColour (theme.vuInk.withAlpha (0.72f));
        g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        const juce::String badge = (mode == VuMeterMode::GainReduction) ? "GR  dB"
                                 : (mode == VuMeterMode::Output)        ? "OUT  VU"
                                                                        : "IN  VU";
        g.drawText (badge,
                    face.withTrimmedTop (face.getHeight() * 0.50f).withHeight (20.0f),
                    juce::Justification::centred);

        // Subtle numeric readout in lower-right corner
        g.setColour (theme.vuInk.withAlpha (0.65f));
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        juce::String readout;
        if (mode == VuMeterMode::GainReduction)
        {
            const float shownGr = (std::abs (currentDisplayDb) < 0.05f) ? 0.0f : currentDisplayDb;
            readout = juce::String (shownGr, 1) + " dB";
        }
        else
        {
            readout = (currentDisplayDb <= -60.0f) ? "-inf dB"
                                                   : (juce::String (currentDisplayDb, 1) + " dBFS");
        }
        g.drawText (readout,
                    face.reduced (8.0f, 4.0f),
                    juce::Justification::bottomRight);

        // Latched CLIP LED in lower-left corner (click VU to reset)
        if (showClipLed)
        {
            const float ledR  = 4.5f;
            const float ledCx = face.getX() + 12.0f;
            const float ledCy = face.getBottom() - 10.5f;

            if (clipped)
            {
                // Warm red glow halo
                juce::ColourGradient glow (juce::Colour (0xffff2828).withAlpha (0.55f), ledCx, ledCy,
                                           juce::Colour (0xffff2828).withAlpha (0.0f),  ledCx + 10.0f, ledCy, true);
                g.setGradientFill (glow);
                g.fillEllipse (ledCx - 10.0f, ledCy - 10.0f, 20.0f, 20.0f);
            }

            // Recessed bezel ring
            g.setColour (juce::Colour (0xff2a201b).withAlpha (0.75f));
            g.fillEllipse (ledCx - ledR - 1.2f, ledCy - ledR - 1.2f, (ledR + 1.2f) * 2.0f, (ledR + 1.2f) * 2.0f);

            // LED dome
            g.setColour (clipped ? juce::Colour (0xffff2a2a) : juce::Colour (0xff5c2824));
            g.fillEllipse (ledCx - ledR, ledCy - ledR, ledR * 2.0f, ledR * 2.0f);

            // Tiny specular highlight
            g.setColour (juce::Colours::white.withAlpha (clipped ? 0.65f : 0.18f));
            g.fillEllipse (ledCx - ledR * 0.45f, ledCy - ledR * 0.55f, 2.4f, 2.0f);

            // "CLIP" micro-label next to LED
            g.setColour (clipped ? theme.vuRed : theme.vuInk.withAlpha (0.45f));
            g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
            g.drawText ("CLIP",
                        juce::Rectangle<float> (ledCx + ledR + 3.5f, ledCy - 6.0f, 30.0f, 12.0f),
                        juce::Justification::centredLeft, false);
        }

        // 4. Needle + soft shadow
        const float needleAngle = normToAngle (currentNeedleNorm);
        const float needleLen   = arcR + 4.0f;

        auto drawNeedle = [&] (float offsetX, float offsetY, juce::Colour col, float thickness)
        {
            const float tipX = pivotX + std::sin (needleAngle) * needleLen + offsetX;
            const float tipY = pivotY - std::cos (needleAngle) * needleLen + offsetY;
            g.setColour (col);
            g.drawLine (pivotX + offsetX, pivotY + offsetY, tipX, tipY, thickness);
        };

        drawNeedle (2.0f, 2.0f, juce::Colours::black.withAlpha (0.20f), 2.2f);
        drawNeedle (0.0f, 0.0f, theme.vuNeedle, 1.8f);

        // Pivot cap at bottom
        const float capR = 11.0f;
        g.setColour (juce::Colour (0xff23252a));
        g.fillEllipse (pivotX - capR, face.getBottom() - capR * 0.65f, capR * 2.0f, capR * 2.0f);

        // Subtle top glass reflection
        juce::ColourGradient glass (juce::Colours::white.withAlpha (0.22f),
                                    face.getCentreX(), face.getY(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    face.getCentreX(), face.getY() + face.getHeight() * 0.38f,
                                    false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.42f), 4.0f);

        g.restoreState();
    }

private:
    static float vuDbToNormalized (float vuDb) noexcept
    {
        // Map -20..+3 VU onto 0.0..1.0 with classic VU expansion near 0 VU
        const float t = std::clamp ((vuDb + 20.0f) / 23.0f, 0.0f, 1.0f);
        return std::pow (t, 1.35f);
    }

    void drawTickAndLabel (juce::Graphics& g,
                           float pivotX, float pivotY, float arcR,
                           float angle, const juce::String& text, bool isRed) const
    {
        const float sinA = std::sin (angle);
        const float cosA = std::cos (angle);

        const float rInner = arcR - 5.0f;
        const float rOuter = arcR + 5.0f;
        const float rText  = arcR + 14.5f;

        g.setColour (isRed ? theme.vuRed : theme.vuInk);
        g.drawLine (pivotX + sinA * rInner, pivotY - cosA * rInner,
                    pivotX + sinA * rOuter, pivotY - cosA * rOuter,
                    1.4f);

        const float tx = pivotX + sinA * rText;
        const float ty = pivotY - cosA * rText;

        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText (text,
                    juce::Rectangle<float> (28.0f, 13.0f).withCentre ({ tx, ty }),
                    juce::Justification::centred, false);
    }

    CompLabTheme theme;
    VuMeterMode  mode = VuMeterMode::GainReduction;

    float currentNeedleNorm     = vuDbToNormalized (0.0f); // Starts at 0 VU in GR mode
    float currentDisplayDb      = 0.0f;
    float targetDisplayDb       = 0.0f;
    float lastPaintedNeedleNorm = -1.0f;
    float lastPaintedDisplayDb  = -999.0f;
    bool  showClipLed           = false;
    bool  clipped               = false;
    bool  lastPaintedClipped    = false;
};

} // namespace complab::ui
