/*
  ==============================================================================

    CompLab Shared UI
    UI/ScalableEditor.h

    Reusable proportionally-scalable AudioProcessorEditor base class.
    Renders a fixed-logical-coordinate content component via crisp vector
    AffineTransform scaling with locked aspect ratio and corner resizer.

  ==============================================================================
*/

#pragma once

#include "CompLabLookAndFeel.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <cmath>
#include <functional>

namespace complab::ui
{

class ScalableAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    ScalableAudioProcessorEditor (juce::AudioProcessor& processor,
                                  CompLabTheme themeToUse,
                                  int logicalWidth,
                                  int logicalHeight,
                                  float minScaleFactor = 0.75f,
                                  float maxScaleFactor = 2.0f)
        : juce::AudioProcessorEditor (&processor),
          theme (themeToUse),
          lookAndFeel (themeToUse),
          baseWidth (logicalWidth),
          baseHeight (logicalHeight),
          minScale (minScaleFactor),
          maxScale (maxScaleFactor)
    {
        setLookAndFeel (&lookAndFeel);
    }

    ~ScalableAudioProcessorEditor() override
    {
        setLookAndFeel (nullptr);
    }

    /** Call at the end of the subclass constructor once contentComp is ready. */
    void initialiseScalableContent (juce::Component& contentComp, int initialWidth = 0)
    {
        hostedContent = &contentComp;
        hostedContent->setBounds (0, 0, baseWidth, baseHeight);
        addAndMakeVisible (hostedContent);

        const double aspect = static_cast<double> (baseWidth) / static_cast<double> (baseHeight);
        minW = juce::roundToInt (static_cast<float> (baseWidth) * minScale);
        maxW = juce::roundToInt (static_cast<float> (baseWidth) * maxScale);
        // Floor minH / ceil maxH so resize limits never fight setFixedAspectRatio on odd heights
        const int minH = static_cast<int> (std::floor (static_cast<double> (minW) / aspect));
        const int maxH = static_cast<int> (std::ceil  (static_cast<double> (maxW) / aspect));

        const int startW = (initialWidth > 0) ? std::clamp (initialWidth, minW, maxW) : baseWidth;
        const int startH = juce::roundToInt (static_cast<double> (startW) / aspect);

        // Set initial size first, then enable resizer, limits, and fixed aspect ratio (canonical JUCE order)
        setSize (startW, startH);
        setResizable (true, true);
        setResizeLimits (minW, minH, maxW, maxH);

        if (auto* aspectConstrainer = getConstrainer())
            aspectConstrainer->setFixedAspectRatio (aspect);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (theme.barBg);
    }

    void resized() override
    {
        juce::AudioProcessorEditor::resized();

        if (hostedContent == nullptr || baseWidth <= 0 || baseHeight <= 0)
            return;

        const int w = getWidth();
        const int h = getHeight();
        if (w <= 0 || h <= 0)
            return;

        const float scaleX  = static_cast<float> (w) / static_cast<float> (baseWidth);
        const float scaleY  = static_cast<float> (h) / static_cast<float> (baseHeight);
        const float scale   = std::min (scaleX, scaleY);

        const float scaledW = static_cast<float> (baseWidth)  * scale;
        const float scaledH = static_cast<float> (baseHeight) * scale;
        const float offsetX = (static_cast<float> (w) - scaledW) * 0.5f;
        const float offsetY = (static_cast<float> (h) - scaledH) * 0.5f;

        hostedContent->setTransform (juce::AffineTransform::scale (scale).translated (offsetX, offsetY));

        if (onEditorWidthChanged)
            onEditorWidthChanged (std::clamp (juce::roundToInt (scaledW), minW, maxW));
    }

    const CompLabTheme& getTheme() const noexcept { return theme; }

    std::function<void (int)> onEditorWidthChanged;

protected:
    CompLabTheme       theme;
    CompLabLookAndFeel lookAndFeel;

private:
    juce::Component* hostedContent = nullptr;
    int   baseWidth  = 720;
    int   baseHeight = 410;
    int   minW       = 540;
    int   maxW       = 1440;
    float minScale   = 0.75f;
    float maxScale   = 2.0f;
};

} // namespace complab::ui
