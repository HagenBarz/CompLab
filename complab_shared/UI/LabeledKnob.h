/*
  ==============================================================================

    CompLab Shared UI
    UI/LabeledKnob.h

    Reusable rotary knob with title label, formatted value readout,
    double-click-to-type keyboard entry on the value readout, double-click
    reset on the knob itself, and built-in APVTS attachment.

  ==============================================================================
*/

#pragma once

#include "CompLabTheme.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <functional>
#include <optional>

namespace complab::ui
{

enum class KnobSize
{
    Large,
    Compact
};

class LabeledKnob : public juce::Component
{
public:
    LabeledKnob (juce::AudioProcessorValueTreeState& apvts,
                 const juce::String& paramID,
                 const juce::String& titleText,
                 const CompLabTheme& theme,
                 KnobSize size = KnobSize::Large)
        : knobSize (size)
    {
        titleLabel.setText (titleText, juce::dontSendNotification);
        titleLabel.setJustificationType (juce::Justification::centred);
        titleLabel.setColour (juce::Label::textColourId,
                              (size == KnobSize::Large) ? theme.textPrimary : theme.textSecondary);
        titleLabel.setFont (juce::Font (juce::FontOptions ((size == KnobSize::Large) ? 13.0f : 11.0f,
                                                           juce::Font::bold)));
        addAndMakeVisible (titleLabel);

        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setMouseDragSensitivity ((size == KnobSize::Large) ? 420 : 300);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                    juce::MathConstants<float>::pi * 2.75f,
                                    true);
        if (auto* param = apvts.getParameter (paramID))
            slider.setDoubleClickReturnValue (true,
                                              static_cast<double> (param->convertFrom0to1 (param->getDefaultValue())));

        addAndMakeVisible (slider);

        valueLabel.setJustificationType (juce::Justification::centred);
        valueLabel.setColour (juce::Label::textColourId,                  theme.textSecondary);
        valueLabel.setColour (juce::Label::backgroundWhenEditingColourId, theme.controlBg);
        valueLabel.setColour (juce::Label::outlineWhenEditingColourId,    theme.accent);
        valueLabel.setColour (juce::Label::textWhenEditingColourId,       theme.textPrimary);
        valueLabel.setFont (juce::Font (juce::FontOptions ((size == KnobSize::Large) ? 12.0f : 10.5f)));
        valueLabel.setEditable (false, true, false); // Double-click value to enter via keyboard
        valueLabel.setMouseCursor (juce::MouseCursor::IBeamCursor);

        valueLabel.onEditorShow = [this, theme]
        {
            if (auto* ed = valueLabel.getCurrentTextEditor())
            {
                ed->setJustification (juce::Justification::centred);
                ed->setColour (juce::TextEditor::highlightColourId, theme.accent.withAlpha (0.35f));
                ed->setColour (juce::CaretComponent::caretColourId, theme.accent);
                ed->selectAll();
            }
        };

        valueLabel.onTextChange = [this] { commitEditedValue(); };
        addAndMakeVisible (valueLabel);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramID, slider);

        rawParam = apvts.getParameter (paramID);
        slider.onValueChange = [this] { updateValueLabel(); };
        updateValueLabel();
    }

    void resized() override
    {
        auto area = getLocalBounds();
        const int titleH = (knobSize == KnobSize::Large) ? 20 : 15;
        const int valH   = (knobSize == KnobSize::Large) ? 20 : 17;

        const int valPadX = (knobSize == KnobSize::Large) ? 48 : 12;

        titleLabel.setBounds (area.removeFromTop (titleH));
        valueLabel.setBounds (area.removeFromBottom (valH).reduced (valPadX, 0));
        slider.setBounds (area);
    }

    juce::Slider& getSlider() noexcept { return slider; }

    void setShowDialScale (bool shouldShow, int minLabel = 0, int maxLabel = 10)
    {
        slider.getProperties().set ("showDialScale", shouldShow);
        slider.getProperties().set ("dialScaleMin", minLabel);
        slider.getProperties().set ("dialScaleMax", maxLabel);
        slider.repaint();
    }

    /** Optional dynamic display formatter & keyboard parser (e.g. model-dependent ms ranges). */
    void setValueFormatter (std::function<juce::String (double)> formatFn,
                            std::function<std::optional<double> (const juce::String&)> parseFn = {})
    {
        customFormatter = std::move (formatFn);
        customParser    = std::move (parseFn);
        updateValueLabel();
    }

    void refreshValueLabel()
    {
        updateValueLabel();
    }

private:
    void commitEditedValue()
    {
        auto rawText = valueLabel.getText().trim();

        if (customParser)
        {
            if (const auto parsed = customParser (rawText); parsed.has_value())
            {
                const double clamped = std::clamp (*parsed, slider.getMinimum(), slider.getMaximum());
                slider.setValue (clamped, juce::sendNotificationSync);
            }
            updateValueLabel();
            return;
        }

        if (rawText.equalsIgnoreCase ("off"))
        {
            slider.setValue (slider.getMinimum(), juce::sendNotificationSync);
            updateValueLabel();
            return;
        }

        // Accept both '.' and German ',' decimal separators, ignoring ratio suffix (": 1") and units (%, Hz, dB)
        auto cleaned = rawText.upToFirstOccurrenceOf (":", false, false)
                              .replaceCharacter (',', '.')
                              .retainCharacters ("0123456789.-+");

        if (cleaned.containsAnyOf ("0123456789"))
        {
            const double parsed  = cleaned.getDoubleValue();
            const double clamped = std::clamp (parsed, slider.getMinimum(), slider.getMaximum());
            slider.setValue (clamped, juce::sendNotificationSync);
        }

        // Always restore canonical formatted text (e.g. "3.24", "80 Hz", "Off", "100.0 %")
        updateValueLabel();
    }

    void updateValueLabel()
    {
        if (valueLabel.isBeingEdited())
            return;

        if (customFormatter)
        {
            valueLabel.setText (customFormatter (slider.getValue()), juce::dontSendNotification);
            return;
        }

        if (rawParam != nullptr)
        {
            const float norm = rawParam->convertTo0to1 (static_cast<float> (slider.getValue()));
            auto text = rawParam->getText (norm, 16);
            const auto label = rawParam->getLabel();
            if (label.isNotEmpty() && ! text.contains (label))
                text += " " + label;
            valueLabel.setText (text, juce::dontSendNotification);
        }
        else
        {
            valueLabel.setText (juce::String (slider.getValue(), 2), juce::dontSendNotification);
        }
    }

    KnobSize knobSize;
    juce::RangedAudioParameter* rawParam = nullptr;

    std::function<juce::String (double)>                        customFormatter;
    std::function<std::optional<double> (const juce::String&)> customParser;

    juce::Label  titleLabel;
    juce::Slider slider;
    juce::Label  valueLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

} // namespace complab::ui
