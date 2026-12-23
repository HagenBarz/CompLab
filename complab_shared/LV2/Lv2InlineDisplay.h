/*
  ==============================================================================

    EQLab Shared LV2
    LV2/Lv2InlineDisplay.h

    Pure C++17 ABI definitions and lightweight provider registry for the
    Harrison / LV2 Inline Display extension
    ("http://harrisonconsoles.com/lv2/inlinedisplay#interface" & "#queue_draw"),
    used by REAPER (MCP/TCP), Ardour, and Harrison Mixbus for embedded mixer
    curves, meters, and visualizers without modifying JUCE itself.

  ==============================================================================
*/

#pragma once

#include <atomic>
#include <cstdint>

#define LV2_INLINEDISPLAY_URI            "http://harrisonconsoles.com/lv2/inlinedisplay"
#define LV2_INLINEDISPLAY_PREFIX         LV2_INLINEDISPLAY_URI "#"
#define LV2_INLINEDISPLAY__interface     LV2_INLINEDISPLAY_PREFIX "interface"
#define LV2_INLINEDISPLAY__queue_draw    LV2_INLINEDISPLAY_PREFIX "queue_draw"

extern "C"
{

typedef void* LV2_Inline_Display_Handle;

/**
 * Pixel surface returned by LV2_Inline_Display_Interface::render().
 * Pixel format is Cairo ARGB32 (premultiplied 32-bit 0xAARRGGBB -> B, G, R, A
 * bytes on little-endian systems, matching juce::Image::PixelFormat::ARGB).
 */
typedef struct
{
    unsigned char* data;
    int            width;
    int            height;
    int            stride;
} LV2_Inline_Display_Image_Surface;

/** Host feature passed via LV2_INLINEDISPLAY__queue_draw during instantiate(). */
typedef struct
{
    LV2_Inline_Display_Handle handle;
    void (*queue_draw) (LV2_Inline_Display_Handle handle);
} LV2_Inline_Display;

/** Plugin extension interface returned for LV2_INLINEDISPLAY__interface. */
typedef struct
{
    LV2_Inline_Display_Image_Surface* (*render) (void* instance, uint32_t w, uint32_t h);
} LV2_Inline_Display_Interface;

} // extern "C"

namespace lv2_inline_bridge
{

/**
 * Interface implemented by any plugin view class (such as ReaperEmbeddedView)
 * that wants to render an embedded miniature display in LV2 hosts.
 */
class InlineDisplayProvider
{
public:
    virtual ~InlineDisplayProvider() = default;

    /**
     * Render the embedded view within (maxW, maxH) and return a pointer to a
     * valid ARGB32 surface owned by this provider until the next render() or
     * provider destruction. Return nullptr if rendering is unavailable.
     */
    virtual LV2_Inline_Display_Image_Surface* renderLv2InlineDisplay (uint32_t maxW, uint32_t maxH) = 0;

    /** Called by the LV2 bridge when the host provides idisp:queue_draw. */
    virtual void attachLv2QueueDraw (LV2_Inline_Display_Handle handle,
                                     void (*queueDrawFn) (LV2_Inline_Display_Handle)) noexcept
    {
        (void) handle;
        (void) queueDrawFn;
    }

    /** Called by the LV2 bridge during cleanup() before instance destruction. */
    virtual void detachLv2QueueDraw() noexcept {}
};

//==============================================================================
/**
 * Thread-local handshake linking a synchronously constructed
 * InlineDisplayProvider inside AudioProcessor to the enclosing LV2 instantiate()
 * or JUCE turtle-recall call.
 */
struct InstantiateContext
{
    int                    depth       = 0;
    bool                   hadProvider = false;
    InlineDisplayProvider* provider    = nullptr;
};

inline InstantiateContext& getThreadInstantiateContext() noexcept
{
    thread_local InstantiateContext ctx {};
    return ctx;
}

class ScopedInstantiateScope
{
public:
    ScopedInstantiateScope() noexcept
    {
        auto& ctx = getThreadInstantiateContext();
        if (ctx.depth == 0)
        {
            ctx.hadProvider = false;
            ctx.provider    = nullptr;
        }
        ++ctx.depth;
    }

    ~ScopedInstantiateScope() noexcept
    {
        auto& ctx = getThreadInstantiateContext();
        if (ctx.depth > 0)
            --ctx.depth;
        if (ctx.depth == 0)
        {
            ctx.hadProvider = false;
            ctx.provider    = nullptr;
        }
    }

    bool didRegisterProvider() const noexcept
    {
        return getThreadInstantiateContext().hadProvider;
    }

    InlineDisplayProvider* getRegisteredProvider() const noexcept
    {
        return getThreadInstantiateContext().provider;
    }
};

/**
 * Call from an InlineDisplayProvider constructor (e.g. ReaperEmbeddedView).
 * Zero overhead outside LV2 instantiate() / manifest generation.
 */
inline void registerProviderDuringInstantiate (InlineDisplayProvider* provider) noexcept
{
    auto& ctx = getThreadInstantiateContext();
    if (ctx.depth > 0 && provider != nullptr)
    {
        ctx.hadProvider = true;
        ctx.provider    = provider;
    }
}

} // namespace lv2_inline_bridge
