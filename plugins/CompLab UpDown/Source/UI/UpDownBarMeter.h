/*
  ==============================================================================

    CompLab UpDown
    Source/UI/UpDownBarMeter.h

    Dedicated vertical bar meter (MV2-style) for independent Upward Lift
    (grows bottom -> top, 0..+24 dB) and Downward Gain Reduction
    (hangs top -> bottom, 0..-24 dB), with smooth analog return ballistics
    and live numeric dB readout.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <cmath>

namespace complab::updown
{

enum class BarDirection
{
    Upward,   // Bottom -> Top (+dB)
    Downward  // Top -> Bottom (-dB)
};

class UpDownBarMeter : public juce::Component
{
public:
    UpDownBarMeter (BarDirection directionToUse,
                    const juce::String& titleText,
                    const complab::ui::CompLabTheme& themeToUse)
        : direction (directionToUse),
          title (titleText),
          theme (themeToUse)
    {
    }

    /** Updates meter value in positive dB (0..24 dB). */
    void setValueDb (float positiveDb) noexcept
    {
        const float target = std::clamp (positiveDb, 0.0f, kMaxDb);

        constexpr float attackCoeff = 0.34f;
        constexpr float returnCoeff = 0.12f;
        const float     coeff       = (target > currentDb) ? attackCoeff : returnCoeff;

        currentDb += coeff * (target - currentDb);
        if (std::abs (target - currentDb) < 0.01f)
            currentDb = target;

        const bool moved       = std::abs (currentDb - lastPaintedDb) > 0.015f;
        const bool justSettled = (currentDb == target && lastPaintedDb != target);

        if (moved || justSettled)
        {
            lastPaintedDb = currentDb;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto area = getLocalBounds();

        const bool isUp = (direction == BarDirection::Upward);
        const juce::Colour barCol = isUp ? theme.accent : juce::Colour (0xffe0704c);

        // 1. Title above bar
        auto titleArea = area.removeFromTop (16);
        g.setColour (isUp ? theme.accent : theme.textSecondary);
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText (title, titleArea, juce::Justification::centred, false);

        // 2. Live dB readout below bar
        auto valueArea = area.removeFromBottom (16);
        const float shown = (currentDb < 0.05f) ? 0.0f : currentDb;
        juce::String text;
        if (shown == 0.0f)
            text = "0.0";
        else
            text = (isUp ? "+" : "-") + juce::String (shown, 1);

        g.setColour (shown > 0.0f ? barCol : theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (text, valueArea, juce::Justification::centred, false);

        // 3. Recessed meter housing
        const auto housing = area.reduced (10, 2).toFloat();
        g.setColour (theme.vuBezel);
        g.fillRoundedRectangle (housing, 4.0f);
        g.setColour (theme.border);
        g.drawRoundedRectangle (housing.reduced (0.5f), 4.0f, 1.0f);

        const auto inner = housing.reduced (3.0f);

        // Subtle horizontal scale notches (6, 12, 18 dB)
        g.setColour (theme.border.withAlpha (0.55f));
        for (int i = 1; i <= 3; ++i)
        {
            const float y = inner.getY() + inner.getHeight() * (static_cast<float> (i) * 0.25f);
            g.drawHorizontalLine (juce::roundToInt (y), inner.getX(), inner.getRight());
        }

        // 4. Active bar (non-linear expansion near 0 dB for crisp small-dB visibility)
        const float norm = std::pow (std::clamp (currentDb / kMaxDb, 0.0f, 1.0f), 0.80f);
        const float barH = inner.getHeight() * norm;

        if (barH >= 1.0f)
        {
            juce::Rectangle<float> fillRect;
            if (isUp)
            {
                fillRect = juce::Rectangle<float> (inner.getX(), inner.getBottom() - barH, inner.getWidth(), barH);
                juce::ColourGradient grad (barCol.brighter (0.22f), inner.getCentreX(), fillRect.getY(),
                                           barCol.darker (0.35f),   inner.getCentreX(), inner.getBottom(),
                                           false);
                g.setGradientFill (grad);
            }
            else
            {
                fillRect = juce::Rectangle<float> (inner.getX(), inner.getY(), inner.getWidth(), barH);
                juce::ColourGradient grad (barCol.darker (0.35f),   inner.getCentreX(), inner.getY(),
                                           barCol.brighter (0.22f), inner.getCentreX(), fillRect.getBottom(),
                                           false);
                g.setGradientFill (grad);
            }

            g.fillRoundedRectangle (fillRect, 2.0f);

            // Subtle bright cap on the active leading edge
            g.setColour (barCol.brighter (0.45f));
            const float capY = isUp ? fillRect.getY() : (fillRect.getBottom() - 2.0f);
            g.fillRect (fillRect.getX(), capY, fillRect.getWidth(), 2.0f);
        }
    }

private:
    static constexpr float kMaxDb = 24.0f;

    BarDirection              direction;
    juce::String              title;
    complab::ui::CompLabTheme theme;

    float currentDb     = 0.0f;
    float lastPaintedDb = -999.0f;
};

} // namespace complab::updown
