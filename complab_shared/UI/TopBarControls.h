/*
  ==============================================================================

    CompLab Shared UI
    UI/TopBarControls.h

    Space-saving Top Bar controls shared across all CompLab plugins:
    - PowerBypassButton : Pure IEC power-symbol ON/OFF toggle (green = active,
                          dark grey = bypassed), bound directly to APVTS "bypass".
    - OversamplingButton: Single compact cycling button ("OS 1x" -> "OS 2x" ->
                          "OS 4x" -> "OS 1x"), bound directly to APVTS "oversampling".

  ==============================================================================
*/

#pragma once

#include "CompLabTheme.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <memory>

namespace complab::ui
{

//==============================================================================
/**
 * Compact power-icon bypass toggle (no text).
 * Polarity matches JUCE APVTS "bypass" parameter:
 *   toggleState == false -> NOT bypassed -> ACTIVE / ON  (Green)
 *   toggleState == true  -> Bypassed     -> OFF          (Dark Grey)
 */
class PowerBypassButton : public juce::Button
{
public:
    explicit PowerBypassButton (const CompLabTheme& themeToUse)
        : juce::Button ("Power"), theme (themeToUse)
    {
        setClickingTogglesState (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTooltip ("Power On/Off (Bypass)");
    }

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto area = getLocalBounds().toFloat().reduced (0.5f);
        const bool isActive = ! getToggleState(); // false = not bypassed = ON

        const juce::Colour onGreen (0xff39d06d);
        const juce::Colour offGrey (0xff636974);

        juce::Colour bg     = isActive ? juce::Colour (0xff1a3324) : juce::Colour (0xff1c1e23);
        juce::Colour border = isActive ? onGreen.withAlpha (0.72f) : theme.border;
        juce::Colour icon   = isActive ? onGreen                   : offGrey;

        if (down)
            bg = bg.brighter (0.12f);
        else if (highlighted)
        {
            bg     = bg.brighter (0.06f);
            border = isActive ? onGreen.withAlpha (0.95f) : theme.border.brighter (0.25f);
            icon   = isActive ? onGreen.brighter (0.15f)  : offGrey.brighter (0.20f);
        }

        g.setColour (bg);
        g.fillRoundedRectangle (area, 5.0f);

        g.setColour (border);
        g.drawRoundedRectangle (area, 5.0f, 1.0f);

        // IEC 60417 Power / Standby icon
        const float cx = area.getCentreX();
        const float cy = area.getCentreY() + 0.5f;
        const float r  = std::min (area.getWidth(), area.getHeight()) * 0.27f;

        juce::Path arcPath;
        constexpr float gapRad = 0.56f; // ~32 deg half-gap at 12 o'clock
        arcPath.addCentredArc (cx, cy, r, r, 0.0f,
                               gapRad, juce::MathConstants<float>::twoPi - gapRad,
                               true);

        juce::Path stemPath;
        stemPath.startNewSubPath (cx, cy - r * 1.18f);
        stemPath.lineTo          (cx, cy - r * 0.10f);

        if (isActive)
        {
            // Soft active LED glow
            g.setColour (onGreen.withAlpha (0.20f));
            const juce::PathStrokeType glowStroke (3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
            g.strokePath (arcPath,  glowStroke);
            g.strokePath (stemPath, glowStroke);
        }

        g.setColour (icon);
        const juce::PathStrokeType iconStroke (1.85f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.strokePath (arcPath,  iconStroke);
        g.strokePath (stemPath, iconStroke);
    }

private:
    CompLabTheme theme;
};

//==============================================================================
/**
 * Single compact cycling oversampling button ("OS 1x" / "OS 2x" / "OS 4x").
 * Left-click cycles forward (1x -> 2x -> 4x -> 1x); right-click cycles backward.
 * 1x = native sample rate (no oversampling, 0 latency).
 */
class OversamplingButton : public juce::Component,
                           public juce::SettableTooltipClient
{
public:
    explicit OversamplingButton (const CompLabTheme& themeToUse)
        : theme (themeToUse)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTooltip ("Oversampling: 1x (Off) / 2x / 4x - click to cycle");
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
        const bool isOversampled = (selectedIndex > 0);

        juce::Colour bg     = isOversampled ? theme.accent.withAlpha (0.14f) : theme.controlBg;
        juce::Colour border = isOversampled ? theme.accent.withAlpha (0.68f) : theme.border;

        if (isPressed)
            bg = bg.brighter (0.12f);
        else if (isHovered)
        {
            bg     = bg.brighter (0.06f);
            border = isOversampled ? theme.accent.withAlpha (0.95f) : theme.accent.withAlpha (0.55f);
        }

        g.setColour (bg);
        g.fillRoundedRectangle (area, 5.0f);

        g.setColour (border);
        g.drawRoundedRectangle (area, 5.0f, 1.0f);

        static const char* kFactors[3] = { "1x", "2x", "4x" };

        auto inner  = area.reduced (5.0f, 1.0f);
        auto osPart = inner.removeFromLeft (19.0f);

        g.setColour (isOversampled ? theme.accent.withAlpha (0.85f) : theme.textMuted);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText ("OS", osPart, juce::Justification::centredLeft, false);

        g.setColour (isOversampled ? theme.accent : theme.textPrimary);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText (kFactors[juce::jlimit (0, 2, selectedIndex)], inner, juce::Justification::centredRight, false);
    }

    void mouseEnter (const juce::MouseEvent&) override
    {
        isHovered = true;
        repaint();
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        isHovered = false;
        isPressed = false;
        repaint();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        isPressed = true;
        repaint();

        const int nextIdx = e.mods.isRightButtonDown()
                                ? (selectedIndex + 2) % 3
                                : (selectedIndex + 1) % 3;

        selectedIndex = nextIdx;
        if (paramAttachment != nullptr)
            paramAttachment->setValueAsCompleteGesture (static_cast<float> (selectedIndex));
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        isPressed = false;
        repaint();
    }

private:
    CompLabTheme                              theme;
    int                                       selectedIndex = 0;
    bool                                      isHovered     = false;
    bool                                      isPressed     = false;
    std::unique_ptr<juce::ParameterAttachment> paramAttachment;
};

} // namespace complab::ui
