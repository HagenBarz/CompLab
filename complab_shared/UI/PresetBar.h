/*
  ==============================================================================

    CompLab Shared UI
    UI/PresetBar.h

    Compact header preset strip (< [Preset Menu v] > [SAVE]) matching the
    Haba the Jut external XML preset workflow (Room HH-N16 / Studio Spring Reverb).

    Uses custom vector chevron buttons for < and > so arrows remain sharp and
    never truncate to "..." at any UI zoom level.

  ==============================================================================
*/

#pragma once

#include "CompLabTheme.h"
#include "../Presets/PresetManager.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace complab::ui
{

class PresetBar : public juce::Component
{
public:
    PresetBar (complab::PresetManager& pm,
               const CompLabTheme& themeToUse)
        : presetManager (pm),
          apvts (pm.getAPVTS()),
          theme (themeToUse),
          prevButton (themeToUse, true),
          selectorButton (themeToUse),
          nextButton (themeToUse, false),
          saveButton (themeToUse)
    {
        prevButton.setTooltip ("Previous preset");
        prevButton.onClick = [this]
        {
            const int count = presetManager.getNumPresets();
            if (count <= 0)
                return;
            const int cur = std::max (0, presetManager.getCurrentPresetIndex());
            selectPreset ((cur - 1 + count) % count);
        };

        nextButton.setTooltip ("Next preset");
        nextButton.onClick = [this]
        {
            const int count = presetManager.getNumPresets();
            if (count <= 0)
                return;
            const int cur = std::max (0, presetManager.getCurrentPresetIndex());
            selectPreset ((cur + 1) % count);
        };

        selectorButton.setTooltip ("Browse XML presets (~/.config/Haba the Jut/" + presetManager.getPluginName() + "/Presets)");
        selectorButton.onClick = [this] { showPresetMenu(); };

        saveButton.setTooltip ("Save current settings as XML preset");
        saveButton.onClick = [this] { showSavePresetDialog(); };

        addAndMakeVisible (prevButton);
        addAndMakeVisible (selectorButton);
        addAndMakeVisible (nextButton);
        addAndMakeVisible (saveButton);

        syncLabel (true);
    }

    /** Lightweight revision check (safe to call from 60 Hz UI timer). */
    void syncLabel (bool force = false)
    {
        const uint32_t rev = presetManager.getRevision();
        if (force || rev != lastRevision)
        {
            lastRevision = rev;
            selectorButton.setButtonText (presetManager.getCurrentPresetName());
        }
    }

    void resized() override
    {
        auto area = getLocalBounds();
        const int arrowW = 22;
        const int saveW  = 44;

        prevButton.setBounds (area.removeFromLeft (arrowW));
        area.removeFromLeft (2);
        saveButton.setBounds (area.removeFromRight (saveW));
        area.removeFromRight (4);
        nextButton.setBounds (area.removeFromRight (arrowW));
        area.removeFromRight (2);
        selectorButton.setBounds (area);
    }

private:
    class ArrowButton : public juce::Button
    {
    public:
        ArrowButton (const CompLabTheme& t, bool leftArrow)
            : juce::Button (leftArrow ? "PrevPreset" : "NextPreset"),
              theme (t),
              isLeft (leftArrow)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void paintButton (juce::Graphics& g, bool highlighted, bool down) override
        {
            const auto area = getLocalBounds().toFloat().reduced (0.5f);
            auto fill = theme.controlBg;
            if (down)
                fill = fill.brighter (0.12f);
            else if (highlighted)
                fill = fill.brighter (0.06f);

            g.setColour (fill);
            g.fillRoundedRectangle (area, 4.0f);

            g.setColour (highlighted ? theme.accent.withAlpha (0.70f) : theme.border);
            g.drawRoundedRectangle (area, 4.0f, 1.0f);

            const float cx = area.getCentreX();
            const float cy = area.getCentreY();
            juce::Path chevron;
            if (isLeft)
            {
                chevron.startNewSubPath (cx + 2.2f, cy - 4.0f);
                chevron.lineTo          (cx - 2.3f, cy);
                chevron.lineTo          (cx + 2.2f, cy + 4.0f);
            }
            else
            {
                chevron.startNewSubPath (cx - 2.2f, cy - 4.0f);
                chevron.lineTo          (cx + 2.3f, cy);
                chevron.lineTo          (cx - 2.2f, cy + 4.0f);
            }

            g.setColour (highlighted ? theme.accent : theme.textSecondary);
            g.strokePath (chevron, juce::PathStrokeType (1.65f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

    private:
        CompLabTheme theme;
        bool         isLeft = true;
    };

    class SaveButton : public juce::Button
    {
    public:
        explicit SaveButton (const CompLabTheme& t)
            : juce::Button ("SavePreset"), theme (t)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void paintButton (juce::Graphics& g, bool highlighted, bool down) override
        {
            const auto area = getLocalBounds().toFloat().reduced (0.5f);
            auto fill = theme.controlBg;
            if (down)
                fill = fill.brighter (0.12f);
            else if (highlighted)
                fill = fill.brighter (0.06f);

            g.setColour (fill);
            g.fillRoundedRectangle (area, 4.0f);

            g.setColour (highlighted ? theme.accent.withAlpha (0.75f) : theme.border);
            g.drawRoundedRectangle (area, 4.0f, 1.0f);

            g.setColour (highlighted ? theme.accent : theme.textPrimary);
            g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
            g.drawText ("SAVE", area.reduced (2.0f, 0.0f), juce::Justification::centred, false);
        }

    private:
        CompLabTheme theme;
    };

    class SelectorButton : public juce::Button
    {
    public:
        explicit SelectorButton (const CompLabTheme& t)
            : juce::Button ("PresetSelector"), theme (t)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void paintButton (juce::Graphics& g, bool highlighted, bool down) override
        {
            const auto area = getLocalBounds().toFloat().reduced (0.5f);
            auto fill = theme.controlBg;
            if (down)
                fill = fill.brighter (0.10f);
            else if (highlighted)
                fill = fill.brighter (0.04f);

            g.setColour (fill);
            g.fillRoundedRectangle (area, 4.0f);

            g.setColour (highlighted ? theme.accent.withAlpha (0.70f) : theme.border);
            g.drawRoundedRectangle (area, 4.0f, 1.0f);

            auto textArea = area.withTrimmedLeft (8.0f).withTrimmedRight (20.0f);
            g.setColour (theme.textPrimary);
            g.setFont (juce::Font (juce::FontOptions (11.5f)));
            g.drawFittedText (getButtonText(), textArea.toNearestInt(), juce::Justification::centredLeft, 1);

            const float cx = area.getRight() - 10.0f;
            const float cy = area.getCentreY();
            juce::Path arrow;
            arrow.startNewSubPath (cx - 3.5f, cy - 1.8f);
            arrow.lineTo (cx, cy + 2.0f);
            arrow.lineTo (cx + 3.5f, cy - 1.8f);
            g.setColour (theme.accent);
            g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

    private:
        CompLabTheme theme;
    };

    void selectPreset (int index)
    {
        presetManager.loadPresetByIndex (apvts, index);
        syncLabel (true);
    }

    void openPresetFolder()
    {
        const auto dir = presetManager.getPresetsRootDirectory();
        dir.createDirectory();
       #if JUCE_LINUX
        dir.startAsProcess();
       #else
        dir.revealToUser();
       #endif
    }

    void showSavePresetDialog()
    {
        const auto defaultDir    = presetManager.getSuggestedSaveDirectory();
        const auto currentName   = presetManager.getCurrentPresetName();
        const auto suggestedFile = defaultDir.getChildFile (
            (currentName.isNotEmpty() ? currentName : juce::String ("New Preset")) + ".xml");

        fileChooser = std::make_unique<juce::FileChooser> (
            "Save " + presetManager.getPluginName() + " Preset",
            suggestedFile,
            "*.xml");

        constexpr int chooserFlags = juce::FileBrowserComponent::saveMode
                                   | juce::FileBrowserComponent::canSelectFiles
                                   | juce::FileBrowserComponent::warnAboutOverwriting;

        juce::Component::SafePointer<PresetBar> safeThis (this);
        fileChooser->launchAsync (chooserFlags, [safeThis] (const juce::FileChooser& fc)
        {
            if (safeThis == nullptr)
                return;

            const auto chosen = fc.getResult();
            if (chosen != juce::File())
            {
                safeThis->presetManager.savePresetToFile (safeThis->apvts, chosen);
                safeThis->syncLabel (true);
            }
        });
    }

    void showPresetMenu()
    {
        presetManager.rescan();

        static constexpr int kActionSaveAs         = 1;
        static constexpr int kActionOpenFolder     = 2;
        static constexpr int kActionRescan         = 3;
        static constexpr int kActionRestoreFactory = 4;
        static constexpr int kPresetIdBase         = 100;

        juce::PopupMenu menu;
        presetManager.populatePopupMenu (menu, kPresetIdBase);

        if (presetManager.getNumPresets() == 0)
            menu.addItem (-1, "(No XML presets found)", false, false);

        menu.addSeparator();
        menu.addItem (kActionSaveAs,         "Save Preset As...");
        menu.addItem (kActionOpenFolder,     "Open Preset Folder");
        menu.addItem (kActionRescan,         "Rescan Presets");
        menu.addItem (kActionRestoreFactory, "Restore Factory Presets");

        juce::Component::SafePointer<PresetBar> safeThis (this);
        auto options = juce::PopupMenu::Options()
            .withTargetComponent (&selectorButton)
            .withMinimumWidth (std::max (180, selectorButton.getWidth()));

        menu.showMenuAsync (options, [safeThis] (int result)
        {
            if (safeThis == nullptr || result <= 0)
                return;

            if (result >= kPresetIdBase)
            {
                safeThis->selectPreset (result - kPresetIdBase);
            }
            else if (result == kActionSaveAs)
            {
                safeThis->showSavePresetDialog();
            }
            else if (result == kActionOpenFolder)
            {
                safeThis->openPresetFolder();
            }
            else if (result == kActionRescan)
            {
                safeThis->presetManager.rescan();
                safeThis->syncLabel (true);
            }
            else if (result == kActionRestoreFactory)
            {
                safeThis->presetManager.restoreFactoryPresets();
                safeThis->syncLabel (true);
            }
        });
    }

    complab::PresetManager&             presetManager;
    juce::AudioProcessorValueTreeState& apvts;
    CompLabTheme                        theme;

    ArrowButton                         prevButton;
    SelectorButton                      selectorButton;
    ArrowButton                         nextButton;
    SaveButton                          saveButton;
    std::unique_ptr<juce::FileChooser>  fileChooser;
    uint32_t                            lastRevision = 0xffffffffu;
};

} // namespace complab::ui
