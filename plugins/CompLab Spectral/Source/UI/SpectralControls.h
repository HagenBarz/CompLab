/*
  ==============================================================================

    CompLab Spectral
    Source/UI/SpectralControls.h

    Dedicated compact UI controls for CompLab Spectral:
    - FftResolutionButton : Single Top Bar cycling button ("FFT 1K" / "FFT 2K" /
                            "FFT 4K"), matching OversamplingButton styling.
    - SpectralOutputMeter : Horizontal stereo L/R output bar meter with peak hold
                            and clickable CLIP LED.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <cmath>
#include <memory>

namespace complab::spectral
{

//==============================================================================
class FftResolutionButton : public juce::Component,
                            public juce::SettableTooltipClient
{
public:
    explicit FftResolutionButton (const complab::ui::CompLabTheme& themeToUse)
        : theme (themeToUse)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTooltip ("FFT Resolution: 1K (Fast) / 2K (Balanced) / 4K (Surgical) - click to cycle");
    }

    void attachToParameter (juce::AudioProcessorValueTreeState& apvts,
                            const juce::String& paramID)
    {
        if (auto* param = apvts.getParameter (paramID))
        {
            paramAttachment = std::make_unique<juce::ParameterAttachment> (
                *param,
                [this] (float newValue)
                {
                    const int idx = juce::jlimit (0, 2, juce::roundToInt (newValue));
                    if (selectedIndex != idx)
                    {
                        selectedIndex = idx;
                        repaint();
                    }
                },
                nullptr);

            paramAttachment->sendInitialUpdate();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat().reduced (0.5f);
        const bool isHigh = (selectedIndex == 2);

        juce::Colour bg     = isHigh ? theme.accent.withAlpha (0.14f) : theme.controlBg;
        juce::Colour border = isHigh ? theme.accent.withAlpha (0.68f) : theme.border;

        if (isPressed)
            bg = bg.brighter (0.12f);
        else if (isHovered)
        {
            bg     = bg.brighter (0.06f);
            border = theme.accent.withAlpha (0.85f);
        }

        g.setColour (bg);
        g.fillRoundedRectangle (area, 5.0f);

        g.setColour (border);
        g.drawRoundedRectangle (area, 5.0f, 1.0f);

        static const char* kLabels[3] = { "1K", "2K", "4K" };

        auto inner   = area.reduced (5.0f, 1.0f);
        auto fftPart = inner.removeFromLeft (23.0f);

        g.setColour (isHigh ? theme.accent.withAlpha (0.85f) : theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText ("FFT", fftPart, juce::Justification::centredLeft, false);

        g.setColour (isHigh ? theme.accent : theme.textPrimary);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText (kLabels[juce::jlimit (0, 2, selectedIndex)], inner, juce::Justification::centredRight, false);
    }

    void mouseEnter (const juce::MouseEvent&) override { isHovered = true;  repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { isHovered = false; isPressed = false; repaint(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        isPressed = true;
        selectedIndex = e.mods.isRightButtonDown()
                            ? (selectedIndex + 2) % 3
                            : (selectedIndex + 1) % 3;

        if (paramAttachment != nullptr)
            paramAttachment->setValueAsCompleteGesture (static_cast<float> (selectedIndex));
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override { isPressed = false; repaint(); }

private:
    complab::ui::CompLabTheme                  theme;
    int                                        selectedIndex = 1;
    bool                                       isHovered     = false;
    bool                                       isPressed     = false;
    std::unique_ptr<juce::ParameterAttachment> paramAttachment;
};

//==============================================================================
class SpectralOutputMeter : public juce::Component,
                            public juce::SettableTooltipClient
{
public:
    explicit SpectralOutputMeter (const complab::ui::CompLabTheme& themeToUse)
        : theme (themeToUse)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTooltip ("Output L/R meter with latched Peak / Clip Over-dB readout - click to reset");
    }

    void updateLevels (float outDbL, float outDbR, float peakLin, float maxGrDb) noexcept
    {
        const float prevL    = dispL;
        const float prevR    = dispR;
        const float prevHldL = peakHoldL;
        const float prevHldR = peakHoldR;
        const float prevGr   = dispGr;
        const float prevMax  = maxPeakDb;
        const bool  prevClip = clipped;

        const float targetL = std::clamp (outDbL, -60.0f, 6.0f);
        const float targetR = std::clamp (outDbR, -60.0f, 6.0f);

        dispL += ((targetL > dispL) ? 0.55f : 0.14f) * (targetL - dispL);
        dispR += ((targetR > dispR) ? 0.55f : 0.14f) * (targetR - dispR);
        if (std::abs (targetL - dispL) < 0.03f) dispL = targetL;
        if (std::abs (targetR - dispR) < 0.03f) dispR = targetR;

        if (dispL > peakHoldL) { peakHoldL = dispL; holdCtrL = 45; }
        else if (holdCtrL > 0) --holdCtrL;
        else                   peakHoldL = std::max (-60.0f, peakHoldL - 0.5f);

        if (dispR > peakHoldR) { peakHoldR = dispR; holdCtrR = 45; }
        else if (holdCtrR > 0) --holdCtrR;
        else                   peakHoldR = std::max (-60.0f, peakHoldR - 0.5f);

        const float targetGr = std::clamp (maxGrDb, 0.0f, 24.0f);
        dispGr += ((targetGr > dispGr) ? 0.50f : 0.15f) * (targetGr - dispGr);
        if (std::abs (targetGr - dispGr) < 0.02f) dispGr = targetGr;

        if (peakLin > 1.0e-5f)
        {
            const float peakDb = 20.0f * std::log10 (peakLin);
            if (peakDb > maxPeakDb)
                maxPeakDb = peakDb;
            if (peakLin >= 0.9995f)
                clipped = true;
        }

        const bool changed = (std::abs (dispL - prevL)       > 0.04f)
                          || (std::abs (dispR - prevR)       > 0.04f)
                          || (std::abs (peakHoldL - prevHldL) > 0.04f)
                          || (std::abs (peakHoldR - prevHldR) > 0.04f)
                          || (std::abs (dispGr - prevGr)      > 0.02f)
                          || (std::abs (maxPeakDb - prevMax)  > 0.02f)
                          || (clipped != prevClip);

        if (changed)
            repaint();
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        clipped   = false;
        maxPeakDb = -100.0f;
        peakHoldL = -60.0f;
        peakHoldR = -60.0f;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (theme.controlBg);
        g.fillRoundedRectangle (area, 5.0f);
        g.setColour (theme.border);
        g.drawRoundedRectangle (area, 5.0f, 1.0f);

        auto inner = area.reduced (7.0f, 5.0f);

        auto topRow = inner.removeFromTop (14.0f);
        g.setColour (theme.textSecondary);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText ("OUT L/R", topRow.removeFromLeft (48.0f), juce::Justification::centredLeft, false);

        // Max spectral GR readout
        auto grPill = topRow.removeFromLeft (72.0f);
        g.setColour (dispGr > 0.15f ? theme.accent : theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText ("GR -" + juce::String (dispGr, 1) + " dB", grPill, juce::Justification::centredLeft, false);

        // Clickable Peak / CLIP Over-dB badge (shows exact dB over 0 dBFS for gain staging)
        auto clipBox = topRow.removeFromRight (94.0f);
        if (clipped)
        {
            const float overDb = std::clamp (maxPeakDb, 0.0f, 99.9f);
            g.setColour (juce::Colour (0xffe04848));
            g.fillRoundedRectangle (clipBox, 3.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
            g.drawText ("CLIP +" + juce::String (overDb, 1) + " dB", clipBox, juce::Justification::centred, false);
        }
        else if (maxPeakDb > -60.0f)
        {
            const bool nearZero = (maxPeakDb >= -1.0f);
            g.setColour (nearZero ? juce::Colour (0xffe5b842).withAlpha (0.20f) : theme.barBg);
            g.fillRoundedRectangle (clipBox, 3.0f);
            g.setColour (nearZero ? juce::Colour (0xffe5b842).withAlpha (0.75f) : theme.border.withAlpha (0.75f));
            g.drawRoundedRectangle (clipBox, 3.0f, 0.8f);
            g.setColour (nearZero ? juce::Colour (0xffe5b842) : theme.textSecondary);
            g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
            g.drawText ("PK " + juce::String (maxPeakDb, 1) + " dB", clipBox, juce::Justification::centred, false);
        }
        else
        {
            g.setColour (theme.border.withAlpha (0.45f));
            g.fillRoundedRectangle (clipBox, 3.0f);
            g.setColour (theme.textMuted);
            g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
            g.drawText ("PK --.- dB", clipBox, juce::Justification::centred, false);
        }

        inner.removeFromTop (3.0f);

        auto drawBar = [&] (juce::Rectangle<float> barArea, float dbVal, float holdDb)
        {
            g.setColour (theme.barBg);
            g.fillRoundedRectangle (barArea, 2.0f);

            const float norm = std::clamp ((dbVal + 60.0f) / 66.0f, 0.0f, 1.0f);
            if (norm > 0.002f)
            {
                const float fillW = barArea.getWidth() * norm;
                juce::ColourGradient grad (juce::Colour (0xff2ea86e), barArea.getX(), 0.0f,
                                           juce::Colour (0xffe04848), barArea.getRight(), 0.0f, false);
                grad.addColour (0.76, theme.accent);
                grad.addColour (0.91, juce::Colour (0xffe5b842));
                g.setGradientFill (grad);
                g.fillRoundedRectangle (barArea.withWidth (fillW), 2.0f);
            }

            // 0 dBFS reference mark (at 60 / 66 = 0.9091)
            const float zeroX = barArea.getX() + barArea.getWidth() * (60.0f / 66.0f);
            g.setColour (juce::Colours::white.withAlpha (0.28f));
            g.drawVerticalLine (juce::roundToInt (zeroX), barArea.getY(), barArea.getBottom());

            if (holdDb > -59.0f)
            {
                const float hn = std::clamp ((holdDb + 60.0f) / 66.0f, 0.0f, 1.0f);
                const float hx = barArea.getX() + barArea.getWidth() * hn;
                g.setColour (juce::Colours::white.withAlpha (0.85f));
                g.drawVerticalLine (juce::roundToInt (hx), barArea.getY(), barArea.getBottom());
            }
        };

        const float barH = std::max (5.0f, (inner.getHeight() - 3.0f) * 0.5f);
        drawBar (inner.removeFromTop (barH), dispL, peakHoldL);
        inner.removeFromTop (3.0f);
        drawBar (inner.removeFromTop (barH), dispR, peakHoldR);
    }

private:
    complab::ui::CompLabTheme theme;
    float dispL     = -60.0f;
    float dispR     = -60.0f;
    float peakHoldL = -60.0f;
    float peakHoldR = -60.0f;
    float maxPeakDb = -100.0f;
    float dispGr    = 0.0f;
    int   holdCtrL  = 0;
    int   holdCtrR  = 0;
    bool  clipped   = false;
};

} // namespace complab::spectral
