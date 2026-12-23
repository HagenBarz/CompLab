/*
  ==============================================================================

    EQLab Shared LV2
    LV2/Lv2InlineDisplayBridge.h

    Drop-in wrapper around JUCE's juce_audio_plugin_client_LV2.cpp that adds
    full Harrison LV2 Inline Display support ("inlinedisplay#interface" and
    "inlinedisplay#queue_draw") plus automatic dsp.ttl manifest emission
    without modifying any JUCE module files.

    Usage in JuceLibraryCode/include_juce_audio_plugin_client_LV2.cpp:
      #include "../../../eqlab_shared/LV2/Lv2InlineDisplayBridge.h"

  ==============================================================================
*/

#pragma once

#include "Lv2InlineDisplay.h"

#if defined (JucePlugin_Build_LV2) && JucePlugin_Build_LV2

// Pre-include lv2.h so the canonical extern "C" lv2_descriptor() prototype
// is declared cleanly before renaming JUCE's internal definition.
#include <lv2/core/lv2.h>

#define lv2_descriptor lv2_inline_bridge_juce_descriptor
#include <juce_audio_plugin_client/juce_audio_plugin_client_LV2.cpp>
#undef lv2_descriptor

#include <cstring>
#include <mutex>
#include <unordered_map>

namespace lv2_inline_bridge::detail
{

struct BridgeState
{
    std::mutex mutex;
    std::unordered_map<LV2_Handle, InlineDisplayProvider*> instances;
    const LV2_Descriptor* baseDescriptor = nullptr;
    int (*baseDoRecall) (const char*)    = nullptr;
};

inline BridgeState& getBridgeState()
{
    static BridgeState state;
    return state;
}

inline const LV2_Inline_Display* findQueueDrawFeature (const LV2_Feature* const* features) noexcept
{
    if (features == nullptr)
        return nullptr;

    for (const LV2_Feature* const* f = features; *f != nullptr; ++f)
    {
        if ((*f)->URI != nullptr && std::strcmp ((*f)->URI, LV2_INLINEDISPLAY__queue_draw) == 0)
            return static_cast<const LV2_Inline_Display*> ((*f)->data);
    }

    return nullptr;
}

inline LV2_Handle wrappedInstantiate (const LV2_Descriptor*     /*descriptor*/,
                                      double                    sampleRate,
                                      const char*               bundlePath,
                                      const LV2_Feature* const* features)
{
    auto& st = getBridgeState();
    if (st.baseDescriptor == nullptr || st.baseDescriptor->instantiate == nullptr)
        return nullptr;

    ScopedInstantiateScope scope;
    LV2_Handle handle = st.baseDescriptor->instantiate (st.baseDescriptor, sampleRate, bundlePath, features);

    if (handle != nullptr)
    {
        if (auto* provider = scope.getRegisteredProvider())
        {
            {
                std::lock_guard<std::mutex> lock (st.mutex);
                st.instances[handle] = provider;
            }

            if (const auto* qd = findQueueDrawFeature (features))
            {
                if (qd->queue_draw != nullptr)
                    provider->attachLv2QueueDraw (qd->handle, qd->queue_draw);
            }
        }
    }

    return handle;
}

inline void wrappedCleanup (LV2_Handle instance)
{
    auto& st = getBridgeState();
    InlineDisplayProvider* provider = nullptr;

    {
        std::lock_guard<std::mutex> lock (st.mutex);
        const auto it = st.instances.find (instance);
        if (it != st.instances.end())
        {
            provider = it->second;
            st.instances.erase (it);
        }
    }

    if (provider != nullptr)
        provider->detachLv2QueueDraw();

    if (st.baseDescriptor != nullptr && st.baseDescriptor->cleanup != nullptr)
        st.baseDescriptor->cleanup (instance);
}

inline LV2_Inline_Display_Image_Surface* wrappedRender (void* instance, uint32_t w, uint32_t h)
{
    auto& st = getBridgeState();
    InlineDisplayProvider* provider = nullptr;

    {
        std::lock_guard<std::mutex> lock (st.mutex);
        const auto it = st.instances.find (static_cast<LV2_Handle> (instance));
        if (it != st.instances.end())
            provider = it->second;
    }

    if (provider == nullptr)
        return nullptr;

    return provider->renderLv2InlineDisplay (w, h);
}

struct WrappedRecallFeature
{
    int (*doRecall) (const char*) = [] (const char* libraryPath) -> int
    {
        auto& st = getBridgeState();
        if (st.baseDoRecall == nullptr)
            return 1;

        ScopedInstantiateScope scope;
        const int rc = st.baseDoRecall (libraryPath);
        if (rc != 0)
            return rc;

        if (scope.didRegisterProvider() && libraryPath != nullptr)
        {
            const juce::String pathStr { juce::CharPointer_UTF8 { libraryPath } };
            const auto libFile = juce::File::isAbsolutePath (pathStr)
                                     ? juce::File (pathStr)
                                     : juce::File::getCurrentWorkingDirectory().getChildFile (pathStr);
            const auto dspTtl = libFile.getSiblingFile ("dsp.ttl");

            if (dspTtl.existsAsFile())
            {
                juce::FileOutputStream out (dspTtl);
                if (out.openedOk())
                {
                    out.setPosition (dspTtl.getSize());
                    out << "\n<" JucePlugin_LV2URI ">\n"
                           "\tlv2:optionalFeature <" LV2_INLINEDISPLAY__queue_draw "> ;\n"
                           "\tlv2:extensionData <" LV2_INLINEDISPLAY__interface "> .\n";
                    out.flush();
                }
            }
        }

        return 0;
    };
};

inline const void* wrappedExtensionData (const char* uri)
{
    if (uri == nullptr)
        return nullptr;

    if (std::strcmp (uri, LV2_INLINEDISPLAY__interface) == 0)
    {
        static const LV2_Inline_Display_Interface iface { &wrappedRender };
        return &iface;
    }

    auto& st = getBridgeState();
    if (st.baseDescriptor == nullptr || st.baseDescriptor->extension_data == nullptr)
        return nullptr;

    const void* baseData = st.baseDescriptor->extension_data (uri);

    if (std::strcmp (uri, JUCE_TURTLE_RECALL_URI) == 0 && baseData != nullptr)
    {
        struct JuceRecallLayout { int (*doRecall) (const char*); };
        st.baseDoRecall = static_cast<const JuceRecallLayout*> (baseData)->doRecall;
        static WrappedRecallFeature wrappedRecall;
        return &wrappedRecall;
    }

    return baseData;
}

} // namespace lv2_inline_bridge::detail

extern "C" LV2_SYMBOL_EXPORT const LV2_Descriptor* lv2_descriptor (uint32_t index)
{
    const LV2_Descriptor* base = juce::lv2_client::lv2_inline_bridge_juce_descriptor (index);
    if (base == nullptr)
        return nullptr;

    auto& st = lv2_inline_bridge::detail::getBridgeState();
    st.baseDescriptor = base;

    static LV2_Descriptor wrapped {};
    wrapped.URI            = base->URI;
    wrapped.instantiate    = &lv2_inline_bridge::detail::wrappedInstantiate;
    wrapped.connect_port   = base->connect_port;
    wrapped.activate       = base->activate;
    wrapped.run            = base->run;
    wrapped.deactivate     = base->deactivate;
    wrapped.cleanup        = &lv2_inline_bridge::detail::wrappedCleanup;
    wrapped.extension_data = &lv2_inline_bridge::detail::wrappedExtensionData;
    return &wrapped;
}

#else

#include <juce_audio_plugin_client/juce_audio_plugin_client_LV2.cpp>

#endif
