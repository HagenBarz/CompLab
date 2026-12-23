/*
  ==============================================================================

    CompLab Shared UI
    UI/SegmentedSwitch.h

    Clean multi-option segmented toggle bar (e.g. Comp/Limit, Link/Dual,
    or GR/OUT/IN). Supports optional APVTS parameter attachment or direct
    UI callback.

  ==============================================================================
*/

#pragma once

#include "CompLabTheme.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <functional>

namespace complab::ui
{

class SegmentedSwitch : public juce::Component
{
public:
    SegmentedSwitch (const juce::StringArray& optionLabels,
                     const CompLabTheme& themeToUse)
        : labels (optionLabels), theme (themeToUse)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    /** Attach directly to an APVTS AudioParameterChoice. */
    void attachToParameter (juce::AudioProcessorValueTreeState& apvts,
                            const juce::String& paramID)
    {
        if (auto* param = apvts.getParameter (paramID))
        {
            paramAttachment = std::make_unique<juce::ParameterAttachment> (
                *param,
                [this] (float newValue)
                {
                    const int idx = juce::jlimit (0, std::max (0, labels.size() - 1),
                                                  juce::roundToInt (newValue));
                    if (selectedIndex != idx)
                    {
                        selectedIndex = idx;
                        repaint();
                        if (onChange)
                            onChange (selectedIndex);
                    }
                },
                nullptr);

            paramAttachment->sendInitialUpdate();
        }
    }

    void setSelectedIndex (int index, bool notify = true)
    {
        const int clamped = juce::jlimit (0, std::max (0, labels.size() - 1), index);
        if (selectedIndex == clamped)
            return;

        selectedIndex = clamped;
        repaint();

        if (notify)
        {
            if (paramAttachment != nullptr)
                paramAttachment->setValueAsCompleteGesture (static_cast<float> (selectedIndex));

            if (onChange)
                onChange (selectedIndex);
        }
    }

    int getSelectedIndex() const noexcept { return selectedIndex; }

    std::function<void (int)> onChange;

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
        const int  count  = labels.size();
        if (count <= 0)
            return;

        g.setColour (theme.controlBg);
        g.fillRoundedRectangle (bounds, 5.0f);

        const float segW = bounds.getWidth() / static_cast<float> (count);

        for (int i = 0; i < count; ++i)
        {
            const auto seg = juce::Rectangle<float> (bounds.getX() + static_cast<float> (i) * segW,
                                                     bounds.getY(),
                                                     segW,
                                                     bounds.getHeight());
            const bool isSelected = (i == selectedIndex);

            if (isSelected)
            {
                g.setColour (theme.accent);
                g.fillRoundedRectangle (seg.reduced (2.0f), 3.5f);
            }
            else if (i > 0 && (i - 1) != selectedIndex)
            {
                g.setColour (theme.border.withAlpha (0.6f));
                g.drawVerticalLine (static_cast<int> (seg.getX()),
                                    bounds.getY() + 4.0f,
                                    bounds.getBottom() - 4.0f);
            }

            g.setColour (isSelected ? theme.barBg : theme.textSecondary);
            g.setFont (juce::Font (juce::FontOptions (std::min (11.5f, bounds.getHeight() * 0.48f),
                                                      juce::Font::bold)));
            g.drawText (labels[i], seg.toNearestInt(), juce::Justification::centred, false);
        }

        g.setColour (theme.border);
        g.drawRoundedRectangle (bounds, 5.0f, 1.0f);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int count = labels.size();
        if (count <= 0 || getWidth() <= 0)
            return;

        const int clicked = juce::jlimit (0, count - 1,
                                          static_cast<int> ((e.position.x / static_cast<float> (getWidth()))
                                                            * static_cast<float> (count)));
        setSelectedIndex (clicked, true);
    }

private:
    juce::StringArray labels;
    CompLabTheme      theme;
    int               selectedIndex = 0;

    std::unique_ptr<juce::ParameterAttachment> paramAttachment;
};

} // namespace complab::ui
