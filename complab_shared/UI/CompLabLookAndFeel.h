/*
  ==============================================================================

    CompLab Shared UI
    UI/CompLabLookAndFeel.h

    Custom vector LookAndFeel for hardware-inspired knobs, selectors,
    and switches shared across all CompLab plugins.

  ==============================================================================
*/

#pragma once

#include "CompLabTheme.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cmath>

namespace complab::ui
{

class CompLabLookAndFeel : public juce::LookAndFeel_V4
{
public:
    explicit CompLabLookAndFeel (CompLabTheme themeToUse = CompLabTheme::makeOpto())
        : theme (themeToUse)
    {
        setColour (juce::ResizableWindow::backgroundColourId, theme.panelBg);
        setColour (juce::Label::textColourId, theme.textPrimary);

        setColour (juce::ComboBox::backgroundColourId, theme.controlBg);
        setColour (juce::ComboBox::outlineColourId,    theme.border);
        setColour (juce::ComboBox::textColourId,       theme.textPrimary);
        setColour (juce::ComboBox::arrowColourId,      theme.accent);

        setColour (juce::PopupMenu::backgroundColourId,            theme.barBg);
        setColour (juce::PopupMenu::textColourId,                  theme.textPrimary);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, theme.accent.withAlpha (0.22f));
        setColour (juce::PopupMenu::highlightedTextColourId,       theme.accent);

        setColour (juce::TextButton::buttonColourId,   theme.controlBg);
        setColour (juce::TextButton::buttonOnColourId, theme.accent);
        setColour (juce::TextButton::textColourOffId,  theme.textSecondary);
        setColour (juce::TextButton::textColourOnId,   theme.barBg);
    }

    const CompLabTheme& getTheme() const noexcept { return theme; }

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float> (static_cast<float> (x),
                                                    static_cast<float> (y),
                                                    static_cast<float> (width),
                                                    static_cast<float> (height)).reduced (2.0f);

        const float diameter      = std::min (bounds.getWidth(), bounds.getHeight());
        const float outerRadius   = diameter * 0.5f;
        const auto  centre        = bounds.getCentre();
        const float angle         = rotaryStartAngle
                                    + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        const bool  enabled       = slider.isEnabled();
        const float alpha         = enabled ? 1.0f : 0.45f;
        const bool  showDialScale = static_cast<bool> (slider.getProperties().getWithDefault ("showDialScale", false));

        // Optional classic faceplate scale ring (e.g. 0..10 for Opto, 1..7 for 1176 FET)
        float radius = outerRadius - 2.0f;
        if (showDialScale && outerRadius >= 36.0f)
        {
            const int dialMin   = static_cast<int> (slider.getProperties().getWithDefault ("dialScaleMin", 0));
            const int dialMax   = static_cast<int> (slider.getProperties().getWithDefault ("dialScaleMax", 10));
            const int numSteps  = std::max (1, dialMax - dialMin);
            const bool isCompactScale = (outerRadius < 46.0f);

            const float labelR         = outerRadius - (isCompactScale ? 5.5f : 6.5f);
            const float tickOuterR     = outerRadius - (isCompactScale ? 12.0f : 14.5f);
            const float tickInnerMajor = tickOuterR - (isCompactScale ? 4.0f : 5.0f);
            const float tickInnerMinor = tickOuterR - (isCompactScale ? 2.6f : 3.2f);

            g.setFont (juce::Font (juce::FontOptions (isCompactScale ? 8.8f : 10.0f, juce::Font::bold)));

            for (int step = 0; step <= numSteps; ++step)
            {
                const int   labelVal = dialMin + step;
                const float norm     = static_cast<float> (step) / static_cast<float> (numSteps);
                const float a        = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
                const float sinA     = std::sin (a);
                const float cosA     = std::cos (a);
                const bool  isMajor  = (numSteps <= 6) || (step % 2 == 0);

                const float rIn = isMajor ? tickInnerMajor : tickInnerMinor;
                g.setColour ((isMajor ? theme.textSecondary : theme.textMuted).withAlpha (0.88f * alpha));
                g.drawLine (centre.x + sinA * rIn,        centre.y - cosA * rIn,
                            centre.x + sinA * tickOuterR, centre.y - cosA * tickOuterR,
                            isMajor ? 1.4f : 1.0f);

                const float lx = centre.x + sinA * labelR;
                const float ly = centre.y - cosA * labelR;
                g.setColour ((isMajor ? theme.textSecondary : theme.textMuted).withAlpha (0.90f * alpha));
                g.drawText (juce::String (labelVal),
                            juce::Rectangle<float> (18.0f, 11.0f).withCentre ({ lx, ly }),
                            juce::Justification::centred, false);
            }

            radius = tickInnerMajor - (isCompactScale ? 3.0f : 4.0f);
        }

        // 1. Outer track arc
        const float trackRadius    = radius - 1.5f;
        const float trackThickness = std::clamp (radius * 0.10f, 2.2f, 3.8f);

        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, trackRadius, trackRadius,
                             0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (theme.border.withAlpha (0.9f * alpha));
        g.strokePath (bgArc, juce::PathStrokeType (trackThickness,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

        // 2. Active accent value arc
        if (sliderPosProportional > 0.002f)
        {
            juce::Path valArc;
            valArc.addCentredArc (centre.x, centre.y, trackRadius, trackRadius,
                                  0.0f, rotaryStartAngle, angle, true);
            g.setColour (theme.accent.withAlpha (alpha));
            g.strokePath (valArc, juce::PathStrokeType (trackThickness,
                                                        juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
        }

        // 3. Knob body shadow
        const float knobRadius = radius - trackThickness - 5.0f;
        const auto  knobArea   = juce::Rectangle<float> (knobRadius * 2.0f, knobRadius * 2.0f)
                                     .withCentre (centre);

        g.setColour (juce::Colours::black.withAlpha (0.45f * alpha));
        g.fillEllipse (knobArea.translated (0.0f, 2.5f));

        // 4. Outer metallic skirt
        juce::ColourGradient skirtGrad (juce::Colour (0xff3a3e48).withAlpha (alpha),
                                        centre.x, knobArea.getY(),
                                        juce::Colour (0xff17191e).withAlpha (alpha),
                                        centre.x, knobArea.getBottom(),
                                        false);
        g.setGradientFill (skirtGrad);
        g.fillEllipse (knobArea);

        // 5. Inner anodized cap
        const auto capArea = knobArea.reduced (std::max (2.5f, knobRadius * 0.14f));
        juce::ColourGradient capGrad (juce::Colour (0xff2b2f38).withAlpha (alpha),
                                      centre.x - knobRadius * 0.3f, capArea.getY(),
                                      juce::Colour (0xff15171c).withAlpha (alpha),
                                      centre.x + knobRadius * 0.3f, capArea.getBottom(),
                                      false);
        g.setGradientFill (capGrad);
        g.fillEllipse (capArea);

        // Subtle rim highlight
        g.setColour (juce::Colours::white.withAlpha (0.08f * alpha));
        g.drawEllipse (capArea, 1.0f);

        // 6. Indicator pointer line
        const float pointerLen   = capArea.getWidth() * 0.36f;
        const float pointerThick = std::clamp (knobRadius * 0.11f, 2.0f, 3.6f);
        const float innerR       = capArea.getWidth() * 0.14f;
        const float outerR       = innerR + pointerLen;

        juce::Path pointer;
        pointer.addRoundedRectangle (-pointerThick * 0.5f, -outerR,
                                     pointerThick, pointerLen,
                                     pointerThick * 0.5f);

        g.setColour (theme.textPrimary.withAlpha (0.95f * alpha));
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    }

    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool /*isButtonDown*/,
                       int /*buttonX*/, int /*buttonY*/,
                       int /*buttonW*/, int /*buttonH*/,
                       juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f,
                                                    static_cast<float> (width),
                                                    static_cast<float> (height)).reduced (0.5f);

        g.setColour (theme.controlBg);
        g.fillRoundedRectangle (bounds, 5.0f);

        g.setColour (box.hasKeyboardFocus (false) ? theme.accent : theme.border);
        g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

        // Subtle chevron on right
        const float cx = bounds.getRight() - 13.0f;
        const float cy = bounds.getCentreY();
        juce::Path arrow;
        arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
        arrow.lineTo (cx, cy + 2.5f);
        arrow.lineTo (cx + 4.0f, cy - 2.0f);

        g.setColour (theme.accent);
        g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::Font (juce::FontOptions (13.0f, juce::Font::bold));
    }

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& /*backgroundColour*/,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool isOn   = button.getToggleState();

        juce::Colour fill = theme.controlBg;
        juce::Colour edge = theme.border;

        if (isOn)
        {
            const auto onCol = button.findColour (juce::TextButton::buttonOnColourId);
            fill = onCol.withAlpha (shouldDrawButtonAsDown ? 0.8f : 0.95f);
            edge = onCol;
        }
        else if (shouldDrawButtonAsHighlighted)
        {
            fill = theme.panelBgLight;
            edge = theme.border.brighter (0.25f);
        }

        g.setColour (fill);
        g.fillRoundedRectangle (bounds, 5.0f);

        g.setColour (edge);
        g.drawRoundedRectangle (bounds, 5.0f, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::Font (juce::FontOptions (std::min (12.5f, static_cast<float> (buttonHeight) * 0.52f),
                                              juce::Font::bold));
    }

private:
    CompLabTheme theme;
};

} // namespace complab::ui
