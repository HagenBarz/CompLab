/*
  ==============================================================================

    CompLab Shared Core
    Presets/PresetManager.h

    External XML Preset Manager for the CompLab plugin suite
    (matching the Haba the Jut preset workflow from Room HH-N16 & Studio Spring Reverb).

    Storage location (XDG-compliant via JUCE userApplicationDataDirectory):
      Linux:   ~/.config/Haba the Jut/<PluginName>/Presets/
      macOS:   ~/Library/Application Support/Haba the Jut/<PluginName>/Presets/
      Windows: %APPDATA%\Haba the Jut\<PluginName>\Presets\

    Features:
    - Auto-seeds curated Factory XML presets into category subfolders on first run
    - Always creates a User/ directory and protects factory folders from accidental overwrites
    - Purely filesystem-driven recursive discovery -> nested PopupMenu submenus
    - Skips global utility parameters ("bypass", "oversampling") when loading/saving presets
    - Full DAW program (getNumPrograms/setCurrentProgram) and state persistence support

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace complab
{

struct FactoryPreset
{
    juce::String category;
    juce::String name;
    std::vector<std::pair<juce::String, float>> params;
};

class PresetManager
{
public:
    static constexpr const char* kCompanyDir   = "Haba the Jut";
    static constexpr const char* kPresetsDir   = "Presets";
    static constexpr int         kFormatVersion = 1;

    struct PresetEntry
    {
        juce::File   file;
        juce::String name;         // Filename without ".xml"
        juce::String relativePath; // e.g. "Vocals/Lead Vocal Velvet"
    };

    struct FolderNode
    {
        juce::String            name;
        std::vector<FolderNode> subFolders;
        std::vector<int>        presetIndices;
    };

    PresetManager (juce::AudioProcessorValueTreeState& apvtsToUse,
                   juce::String pluginNameToUse,
                   juce::String xmlRootTagToUse,
                   std::vector<FactoryPreset> factoryPresetsToUse,
                   juce::String defaultRelPathToUse = {})
        : apvts_ (apvtsToUse),
          pluginName (std::move (pluginNameToUse)),
          xmlRootTag (std::move (xmlRootTagToUse)),
          factoryPresets (std::move (factoryPresetsToUse)),
          defaultRelPath (std::move (defaultRelPathToUse))
    {
        for (const auto& fp : factoryPresets)
        {
            if (fp.category.isNotEmpty() && ! factoryCategories.contains (fp.category, true))
                factoryCategories.add (fp.category);
        }
    }

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts_; }

    int          getNumPrograms() const               { return std::max (1, getNumPresets()); }
    int          getCurrentProgram() const            { return std::max (0, getCurrentPresetIndex()); }
    void         setCurrentProgram (int index)        { loadPresetByIndex (apvts_, index); }
    juce::String getProgramName (int index) const     { return getPresetDisplayPath (index); }

    juce::File getPluginDataDirectory() const
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile (kCompanyDir)
            .getChildFile (pluginName);
    }

    juce::File getPresetsRootDirectory() const
    {
        return getPluginDataDirectory().getChildFile (kPresetsDir);
    }

    juce::File getUserPresetsDirectory() const
    {
        return getPresetsRootDirectory().getChildFile ("User");
    }

    const juce::String& getPluginName() const noexcept { return pluginName; }
    uint32_t            getRevision()   const noexcept { return revision_.load (std::memory_order_acquire); }

    /**
     * Initializes the external preset store: auto-seeds any missing factory XML files
     * without overwriting existing user-edited or User/ presets, then scans.
     */
    void initialize()
    {
        std::lock_guard<std::mutex> lock (mutex_);

        const auto rootDir = getPresetsRootDirectory();
        rootDir.createDirectory();
        getUserPresetsDirectory().createDirectory();

        if (! factoryPresets.empty())
            writeFactoryPresetsLocked (false);

        rescanLocked();

        if (! presets_.empty())
        {
            int defIdx = defaultRelPath.isNotEmpty() ? findIndexByRelativePathLocked (defaultRelPath) : -1;
            if (defIdx < 0)
                defIdx = 0;
            currentIndex_        = defIdx;
            currentRelativePath_ = presets_[static_cast<size_t> (defIdx)].relativePath;
        }
        revision_.fetch_add (1, std::memory_order_release);
    }

    /** Re-writes all factory XML presets without touching User/ files, then rescans. */
    void restoreFactoryPresets()
    {
        std::lock_guard<std::mutex> lock (mutex_);
        getPresetsRootDirectory().createDirectory();
        getUserPresetsDirectory().createDirectory();
        writeFactoryPresetsLocked (true);
        rescanLocked();
        revision_.fetch_add (1, std::memory_order_release);
    }

    void rescan()
    {
        std::lock_guard<std::mutex> lock (mutex_);
        rescanLocked();
        revision_.fetch_add (1, std::memory_order_release);
    }

    int getNumPresets() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return static_cast<int> (presets_.size());
    }

    int getCurrentPresetIndex() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return currentIndex_;
    }

    juce::String getCurrentPresetName() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (currentIndex_ >= 0 && currentIndex_ < static_cast<int> (presets_.size()))
            return presets_[static_cast<size_t> (currentIndex_)].name;
        if (currentRelativePath_.isNotEmpty())
            return currentRelativePath_.fromLastOccurrenceOf ("/", false, false);
        return "Init";
    }

    juce::String getCurrentPresetRelativePath() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return currentRelativePath_;
    }

    juce::String getPresetDisplayPath (int index) const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (index < 0 || index >= static_cast<int> (presets_.size()))
            return "Init";
        return presets_[static_cast<size_t> (index)].relativePath.replace ("/", " / ");
    }

    void setCurrentPresetByRelativePath (const juce::String& relPath, int fallbackIndex = 0)
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (relPath.isNotEmpty())
        {
            const int found = findIndexByRelativePathLocked (relPath);
            if (found >= 0)
            {
                currentIndex_        = found;
                currentRelativePath_ = presets_[static_cast<size_t> (found)].relativePath;
                revision_.fetch_add (1, std::memory_order_release);
                return;
            }
            currentIndex_        = -1;
            currentRelativePath_ = relPath;
            revision_.fetch_add (1, std::memory_order_release);
            return;
        }

        if (! presets_.empty())
        {
            const int clamped    = std::clamp (fallbackIndex, 0, static_cast<int> (presets_.size()) - 1);
            currentIndex_        = clamped;
            currentRelativePath_ = presets_[static_cast<size_t> (clamped)].relativePath;
            revision_.fetch_add (1, std::memory_order_release);
        }
    }

    bool loadPresetByIndex (juce::AudioProcessorValueTreeState& apvts, int index)
    {
        juce::File file;
        {
            std::lock_guard<std::mutex> lock (mutex_);
            if (presets_.empty())
                return false;
            const int clamped    = std::clamp (index, 0, static_cast<int> (presets_.size()) - 1);
            file                 = presets_[static_cast<size_t> (clamped)].file;
            currentIndex_        = clamped;
            currentRelativePath_ = presets_[static_cast<size_t> (clamped)].relativePath;
        }

        return loadPresetFromFile (apvts, file);
    }

    bool loadPresetFromFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName (xmlRootTag))
            return false;

        std::map<juce::String, float> loadedValues;
        for (auto* child : xml->getChildWithTagNameIterator ("PARAM"))
        {
            const auto id = child->getStringAttribute ("id");
            if (id.isNotEmpty() && child->hasAttribute ("value"))
                loadedValues[id] = static_cast<float> (child->getDoubleAttribute ("value"));
        }

        // Apply to all musical APVTS parameters (skipping global bypass & oversampling)
        for (auto* baseParam : apvts.processor.getParameters())
        {
            auto* param = dynamic_cast<juce::RangedAudioParameter*> (baseParam);
            if (param == nullptr)
                continue;

            const auto id = param->getParameterID();
            if (isExcludedFromPresets (id))
                continue;

            const auto it = loadedValues.find (id);
            if (it != loadedValues.end())
                param->setValueNotifyingHost (param->convertTo0to1 (it->second));
            else
                param->setValueNotifyingHost (param->getDefaultValue());
        }

        {
            std::lock_guard<std::mutex> lock (mutex_);
            const int idx = findIndexByFileLocked (file);
            if (idx >= 0)
            {
                currentIndex_        = idx;
                currentRelativePath_ = presets_[static_cast<size_t> (idx)].relativePath;
            }
            else
            {
                currentIndex_        = -1;
                currentRelativePath_ = makeRelativePath (file);
            }
        }
        revision_.fetch_add (1, std::memory_order_release);
        return true;
    }

    bool savePresetToFile (const juce::AudioProcessorValueTreeState& apvts, const juce::File& targetFile)
    {
        auto file = targetFile;
        if (! file.hasFileExtension (".xml"))
            file = file.withFileExtension (".xml");

        file.getParentDirectory().createDirectory();

        auto xml = std::make_unique<juce::XmlElement> (xmlRootTag);
        xml->setAttribute ("formatVersion", kFormatVersion);
        xml->setAttribute ("plugin", pluginName);

        for (auto* baseParam : apvts.processor.getParameters())
        {
            auto* param = dynamic_cast<juce::RangedAudioParameter*> (baseParam);
            if (param == nullptr)
                continue;

            const auto id = param->getParameterID();
            if (isExcludedFromPresets (id))
                continue;

            if (auto* rawPtr = apvts.getRawParameterValue (id))
            {
                const float rawVal = rawPtr->load (std::memory_order_relaxed);
                auto* pElem = xml->createNewChildElement ("PARAM");
                pElem->setAttribute ("id", id);
                pElem->setAttribute ("value", formatFloat (rawVal));
            }
        }

        if (! xml->writeTo (file))
            return false;

        {
            std::lock_guard<std::mutex> lock (mutex_);
            rescanLocked();
            const int idx = findIndexByFileLocked (file);
            if (idx >= 0)
            {
                currentIndex_        = idx;
                currentRelativePath_ = presets_[static_cast<size_t> (idx)].relativePath;
            }
            else
            {
                currentIndex_        = -1;
                currentRelativePath_ = file.getFileNameWithoutExtension();
            }
        }
        revision_.fetch_add (1, std::memory_order_release);
        return true;
    }

    void populatePopupMenu (juce::PopupMenu& menu, int presetIdBase = 100) const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        populateMenuRecursive (menu, rootNode_, presetIdBase);
    }

    juce::File getSuggestedSaveDirectory() const
    {
        const auto userDir = getUserPresetsDirectory();
        userDir.createDirectory();

        std::lock_guard<std::mutex> lock (mutex_);
        if (currentIndex_ >= 0 && currentIndex_ < static_cast<int> (presets_.size()))
        {
            const auto parent = presets_[static_cast<size_t> (currentIndex_)].file.getParentDirectory();
            if (parent.isDirectory() && ! factoryCategories.contains (parent.getFileName(), true))
                return parent;
        }
        return userDir;
    }

    /** Convenience helpers for getStateInformation / setStateInformation. */
    void saveMetadataToState (juce::ValueTree& state) const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        state.setProperty ("currentProgram",    std::max (0, currentIndex_), nullptr);
        state.setProperty ("currentPresetPath", currentRelativePath_,        nullptr);
    }

    void restoreMetadataFromState (const juce::ValueTree& state)
    {
        const int prog = static_cast<int> (state.getProperty ("currentProgram", 0));
        const juce::String relPath = state.getProperty ("currentPresetPath", juce::String()).toString();
        setCurrentPresetByRelativePath (relPath, prog);
    }

private:
    static bool isExcludedFromPresets (const juce::String& paramID) noexcept
    {
        return paramID == "bypass"
            || paramID == "oversampling"
            || paramID == "fftResolution"
            || paramID == "delta";
    }

    static juce::String formatFloat (float v)
    {
        if (std::abs (v - std::round (v)) < 1.0e-4f)
            return juce::String (v, 1);
        return juce::String (v, 3).trimCharactersAtEnd ("0");
    }

    juce::String makeRelativePath (const juce::File& file) const
    {
        const auto root = getPresetsRootDirectory();
        if (file.isAChildOf (root))
        {
            auto rel = file.getRelativePathFrom (root).replaceCharacter ('\\', '/');
            if (rel.endsWithIgnoreCase (".xml"))
                rel = rel.dropLastCharacters (4);
            return rel;
        }
        return file.getFileNameWithoutExtension();
    }

    bool isValidPresetXmlFile (const juce::File& file) const
    {
        if (! file.existsAsFile() || ! file.hasFileExtension (".xml"))
            return false;

        juce::FileInputStream in (file);
        if (! in.openedOk())
            return false;

        char header[256] {};
        const int bytesRead = in.read (header, static_cast<int> (sizeof (header) - 1));
        if (bytesRead <= 0)
            return false;

        return juce::String::fromUTF8 (header, bytesRead).contains (xmlRootTag);
    }

    std::unique_ptr<juce::XmlElement> buildXmlFromFactoryPreset (const FactoryPreset& fp) const
    {
        auto xml = std::make_unique<juce::XmlElement> (xmlRootTag);
        xml->setAttribute ("formatVersion", kFormatVersion);
        xml->setAttribute ("plugin", pluginName);

        for (const auto& kv : fp.params)
        {
            auto* e = xml->createNewChildElement ("PARAM");
            e->setAttribute ("id", kv.first);
            e->setAttribute ("value", formatFloat (kv.second));
        }
        return xml;
    }

    void writeFactoryPresetsLocked (bool overwriteExisting)
    {
        const auto root = getPresetsRootDirectory();
        for (const auto& fp : factoryPresets)
        {
            const auto catDir = fp.category.isNotEmpty() ? root.getChildFile (fp.category) : root;
            catDir.createDirectory();
            const auto file = catDir.getChildFile (fp.name + ".xml");
            if (! overwriteExisting && file.existsAsFile())
                continue;
            if (auto xml = buildXmlFromFactoryPreset (fp))
                xml->writeTo (file);
        }
    }

    void rescanLocked()
    {
        const juce::String prevRelPath = currentRelativePath_;

        presets_.clear();
        rootNode_ = FolderNode {};
        rootNode_.name = kPresetsDir;

        const auto root = getPresetsRootDirectory();
        if (root.isDirectory())
            scanDirectoryRecursiveLocked (root, rootNode_, 0);

        if (prevRelPath.isNotEmpty())
            currentIndex_ = findIndexByRelativePathLocked (prevRelPath);
        else
            currentIndex_ = presets_.empty() ? -1 : 0;
    }

    void scanDirectoryRecursiveLocked (const juce::File& dir, FolderNode& node, int depth)
    {
        if (depth > 8)
            return;

        auto childDirs = dir.findChildFiles (juce::File::findDirectories, false);
        std::sort (childDirs.begin(), childDirs.end(),
                   [] (const juce::File& a, const juce::File& b)
                   {
                       return a.getFileName().compareNatural (b.getFileName()) < 0;
                   });

        for (const auto& subDir : childDirs)
        {
            if (subDir.isSymbolicLink() || subDir.getFileName().startsWithChar ('.'))
                continue;

            FolderNode subNode;
            subNode.name = subDir.getFileName();
            scanDirectoryRecursiveLocked (subDir, subNode, depth + 1);

            if (! subNode.presetIndices.empty() || ! subNode.subFolders.empty())
                node.subFolders.push_back (std::move (subNode));
        }

        auto childFiles = dir.findChildFiles (juce::File::findFiles, false, "*.xml");
        std::sort (childFiles.begin(), childFiles.end(),
                   [] (const juce::File& a, const juce::File& b)
                   {
                       return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0;
                   });

        for (const auto& f : childFiles)
        {
            if (! isValidPresetXmlFile (f))
                continue;

            const int idx = static_cast<int> (presets_.size());
            PresetEntry entry;
            entry.file         = f;
            entry.name         = f.getFileNameWithoutExtension();
            entry.relativePath = makeRelativePath (f);
            presets_.push_back (std::move (entry));
            node.presetIndices.push_back (idx);
        }
    }

    void populateMenuRecursive (juce::PopupMenu& menu, const FolderNode& node, int presetIdBase) const
    {
        for (const auto& sub : node.subFolders)
        {
            juce::PopupMenu subMenu;
            populateMenuRecursive (subMenu, sub, presetIdBase);
            menu.addSubMenu (sub.name, subMenu);
        }

        if (! node.subFolders.empty() && ! node.presetIndices.empty())
            menu.addSeparator();

        for (int idx : node.presetIndices)
        {
            const bool isCurrent = (idx == currentIndex_);
            menu.addItem (presetIdBase + idx,
                          presets_[static_cast<size_t> (idx)].name,
                          true,
                          isCurrent);
        }
    }

    int findIndexByRelativePathLocked (const juce::String& relPath) const
    {
        for (size_t i = 0; i < presets_.size(); ++i)
        {
            if (presets_[i].relativePath.equalsIgnoreCase (relPath))
                return static_cast<int> (i);
        }
        return -1;
    }

    int findIndexByFileLocked (const juce::File& file) const
    {
        for (size_t i = 0; i < presets_.size(); ++i)
        {
            if (presets_[i].file == file)
                return static_cast<int> (i);
        }
        return -1;
    }

    juce::AudioProcessorValueTreeState& apvts_;
    juce::String                        pluginName;
    juce::String                        xmlRootTag;
    std::vector<FactoryPreset> factoryPresets;
    juce::StringArray          factoryCategories;
    juce::String               defaultRelPath;

    mutable std::mutex         mutex_;
    std::vector<PresetEntry>   presets_;
    FolderNode                 rootNode_;
    int                        currentIndex_ = -1;
    juce::String               currentRelativePath_;
    std::atomic<uint32_t>      revision_ { 0 };
};

} // namespace complab
