/*
  ==============================================================================

    CompLab MB 4
    Source/UI/BandStripMeter.h

    Two compact vector studio meters for CompLab MB 4:
    1. BipolarBandMeter  - Slim vertical GR / Upward-Expansion bar per band strip
                           (center 0 dB line, downward bar for GR, upward bar for expansion)
    2. MasterOutputMeter - Compact horizontal stereo OUT level bar + clickable red CLIP LED

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <cmath>

namespace complab::mb4
{

class BipolarBandMeter : public juce::Component
{
public:
    BipolarBandMeter (const complab::ui::CompLabTheme& themeToUse, juce::Colour bandAccentToUse)
        : theme (themeToUse), bandAccent (bandAccentToUse)
    {
        setInterceptsMouseClicks (false, false);
    }

    void setGainChangeDb (float signedDb, bool isBypassed) noexcept
    {
        const float target = isBypassed ? 0.0f : std::clamp (signedDb, -24.0f, 12.0f);
        const float coeff  = (std::abs (target) > std::abs (displayedDb)) ? 0.48f : 0.14f;
        displayedDb += coeff * (target - displayedDb);

        if (std::abs (displayedDb - target) < 0.03f)
            displayedDb = target;

        if (std::abs (displayedDb - lastPaintedDb) > 0.04f || isBypassed != lastBypassed)
        {
            lastPaintedDb = displayedDb;
            lastBypassed  = isBypassed;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto rf = getLocalBounds().toFloat().reduced (1.0f, 2.0f);
        if (rf.getWidth() < 4.0f || rf.getHeight() < 20.0f)
            return;

        // Recessed meter trough
        g.setColour (juce::Colour (0xff0e1014));
        g.fillRoundedRectangle (rf, 3.0f);
        g.setColour (theme.border.withAlpha (0.85f));
        g.drawRoundedRectangle (rf, 3.0f, 1.0f);

        const auto inner = rf.reduced (2.0f, 3.0f);
        // Scale: top = +12 dB, 0 dB at 1/3 down, bottom = -24 dB (matches display axis!)
        const float zeroY = inner.getY() + inner.getHeight() * (12.0f / 36.0f);

        // Subtle scale ticks (+6, 0, -6, -12, -18 dB)
        g.setColour (theme.border.withAlpha (0.55f));
        for (float db : { 6.0f, -6.0f, -12.0f, -18.0f })
        {
            const float y = inner.getY() + inner.getHeight() * ((12.0f - db) / 36.0f);
            g.drawHorizontalLine (juce::roundToInt (y), inner.getX(), inner.getRight());
        }

        // Crisp 0 dB center reference line
        g.setColour (theme.textSecondary.withAlpha (0.75f));
        g.drawHorizontalLine (juce::roundToInt (zeroY), inner.getX(), inner.getRight());

        if (! lastBypassed && std::abs (displayedDb) > 0.08f)
        {
            const float valY = inner.getY() + inner.getHeight() * ((12.0f - displayedDb) / 36.0f);
            if (displayedDb < 0.0f)
            {
                // Downward compression bar
                const juce::Rectangle<float> bar (inner.getX(), zeroY, inner.getWidth(), std::max (1.5f, valY - zeroY));
                g.setColour (bandAccent.withAlpha (0.90f));
                g.fillRoundedRectangle (bar, 1.5f);
            }
            else
            {
                // Upward expansion bar
                const juce::Rectangle<float> bar (inner.getX(), valY, inner.getWidth(), std::max (1.5f, zeroY - valY));
                g.setColour (juce::Colour (0xff56d496).withAlpha (0.90f));
                g.fillRoundedRectangle (bar, 1.5f);
            }
        }
    }

private:
    complab::ui::CompLabTheme theme;
    juce::Colour              bandAccent;
    float                     displayedDb   = 0.0f;
    float                     lastPaintedDb = -999.0f;
    bool                      lastBypassed  = false;
};

class MasterOutputMeter : public juce::Component
{
public:
    explicit MasterOutputMeter (const complab::ui::CompLabTheme& themeToUse)
        : theme (themeToUse)
    {
    }

    void updateLevels (float outDbL, float outDbR, float peakLin) noexcept
    {
        auto smooth = [] (float cur, float tgt) noexcept -> float
        {
            const float clamped = std::clamp (tgt, -60.0f, 3.0f);
            const float c = (clamped > cur) ? 0.45f : 0.14f;
            float next = cur + c * (clamped - cur);
            if (std::abs (next - clamped) < 0.04f)
                next = clamped;
            return next;
        };

        dispL = smooth (dispL, outDbL);
        dispR = smooth (dispR, outDbR);

        if (peakLin >= 1.0f)
            clipped = true;

        if (std::abs (dispL - lastL) > 0.08f
         || std::abs (dispR - lastR) > 0.08f
         || clipped != lastClipped)
        {
            lastL       = dispL;
            lastR       = dispR;
            lastClipped = clipped;
            repaint();
        }
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        if (clipped)
        {
            clipped     = false;
            lastClipped = true;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds();
        auto titleRow = b.removeFromTop (15);

        g.setColour (theme.textSecondary);
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText ("OUT LEVEL", titleRow.removeFromLeft (72), juce::Justification::centredLeft, false);

        // Numeric dBFS readout
        const float maxOut = std::max (dispL, dispR);
        const juce::String txt = (maxOut <= -59.5f) ? "-inf" : (juce::String (maxOut, 1) + " dB");
        g.setColour (theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        g.drawText (txt, titleRow.removeFromLeft (56), juce::Justification::centredRight, false);

        // Clickable CLIP LED
        auto clipBox = titleRow.removeFromRight (36).reduced (1, 1);
        g.setColour (clipped ? theme.bypassActive : theme.controlBg);
        g.fillRoundedRectangle (clipBox.toFloat(), 3.0f);
        g.setColour (clipped ? theme.bypassActive.brighter (0.25f) : theme.border);
        g.drawRoundedRectangle (clipBox.toFloat(), 3.0f, 1.0f);
        g.setColour (clipped ? theme.textPrimary : theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
        g.drawText ("CLIP", clipBox, juce::Justification::centred, false);

        b.removeFromTop (4);

        auto drawBar = [&] (juce::Rectangle<int> row, float db, const char* chLbl)
        {
            g.setColour (theme.textMuted);
            g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
            g.drawText (chLbl, row.removeFromLeft (12), juce::Justification::centredLeft, false);

            const auto rf = row.toFloat().reduced (1.0f, 2.0f);
            g.setColour (juce::Colour (0xff0e1014));
            g.fillRoundedRectangle (rf, 2.5f);
            g.setColour (theme.border.withAlpha (0.8f));
            g.drawRoundedRectangle (rf, 2.5f, 1.0f);

            const float norm = std::clamp ((db + 60.0f) / 60.0f, 0.0f, 1.0f);
            if (norm > 0.005f)
            {
                const auto fill = rf.reduced (1.5f).withWidth ((rf.getWidth() - 3.0f) * norm);
                juce::ColourGradient grad (juce::Colour (0xff3db578), rf.getX(), 0.0f,
                                           theme.accent,             rf.getX() + rf.getWidth() * 0.78f, 0.0f,
                                           false);
                grad.addColour (0.94, theme.bypassActive);
                g.setGradientFill (grad);
                g.fillRoundedRectangle (fill, 1.5f);
            }
        };

        const int barH = b.getHeight() / 2;
        drawBar (b.removeFromTop (barH), dispL, "L");
        drawBar (b,                      dispR, "R");
    }

private:
    complab::ui::CompLabTheme theme;
    float dispL       = -60.0f;
    float dispR       = -60.0f;
    float lastL       = -999.0f;
    float lastR       = -999.0f;
    bool  clipped     = false;
    bool  lastClipped = false;
};

} // namespace complab::mb4
