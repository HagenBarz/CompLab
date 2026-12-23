/*
  ==============================================================================

    EQLab Shared REAPER / LV2 Integration
    REAPER/ReaperEmbeddedView.h

    Unified read-only embedded mixer/track view supporting BOTH:
      1. VST3: Cockos REAPER's IReaperUIEmbedInterface (MCP / TCP)
      2. LV2 : Harrison LV2 Inline Display extension via lv2_inline_bridge
               (REAPER MCP/TCP, Ardour, Harrison Mixbus)

    Usage in an AudioProcessor:
      1. Own an eqlab::reaper_ext::ReaperEmbeddedView member initialized with a
         paint callback and a lightweight state-signature callback.
      2. Override getVST3ClientExtensions() to return &reaperEmbeddedView.
      3. For LV2 inline display, include Lv2InlineDisplayBridge.h in
         JuceLibraryCode/include_juce_audio_plugin_client_LV2.cpp.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#if defined (__has_include)
  #if __has_include (<pluginterfaces/base/ftypes.h>) && __has_include (<pluginterfaces/base/funknown.h>)
    #define EQLAB_HAS_REAPER_EMBED_UI 1
  #else
    #define EQLAB_HAS_REAPER_EMBED_UI 0
  #endif
  #if __has_include ("../LV2/Lv2InlineDisplay.h")
    #define EQLAB_HAS_LV2_INLINE_BRIDGE 1
  #else
    #define EQLAB_HAS_LV2_INLINE_BRIDGE 0
  #endif
#else
  #define EQLAB_HAS_REAPER_EMBED_UI 0
  #define EQLAB_HAS_LV2_INLINE_BRIDGE 0
#endif

#if EQLAB_HAS_LV2_INLINE_BRIDGE
  #include "../LV2/Lv2InlineDisplay.h"
#endif

#if EQLAB_HAS_REAPER_EMBED_UI

JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wshadow-field-in-constructor",
                                     "-Wnon-virtual-dtor",
                                     "-Wpragma-pack")
#include <pluginterfaces/base/ftypes.h>
#include <pluginterfaces/base/funknown.h>
JUCE_END_IGNORE_WARNINGS_GCC_LIKE

namespace eqlab::reaper_ext
{

// Minimal ABI-exact Cockos REAPER FX Embed definitions (reaper_plugin_fx_embed.h
// & reaper_vst3_interfaces.h, REAPER v6.24+).
static constexpr int kMsgIsSupported  = 0x0000;
static constexpr int kMsgCreate       = 0x0001;
static constexpr int kMsgDestroy      = 0x0002;
static constexpr int kMsgPaint        = 0x000F;
static constexpr int kMsgGetMinMax    = 0x0024;

static constexpr int kDrawFlagPaintOptional = 1;

struct DrawInfo
{
    int    context;        // 0=unknown, 1=TCP, 2=MCP
    int    dpi;            // 24.8 fixed point (256 = 100%)
    int    mousewheel_amt;
    double _res2;

    int    width, height;
    int    mouse_x, mouse_y;

    int    flags;
    int    _res3;

    void*  spare[6];
};

struct SizeHints
{
    int preferred_aspect;  // 16.16 fixed point (65536 = 1:1)
    int minimum_aspect;    // 16.16 fixed point

    int _res1, _res2, _res3, _res4;

    int min_width, min_height;
    int max_width, max_height;
};

JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wnon-virtual-dtor", "-Wunused-parameter")

class IBitmap
{
public:
    virtual ~IBitmap() {}

    virtual unsigned int*      getBits()    = 0;
    virtual int                getWidth()   = 0;
    virtual int                getHeight()  = 0;
    virtual int                getRowSpan() = 0; // in sizeof(unsigned int) units
    virtual bool               isFlipped()  { return false; }
    virtual bool               resize (int w, int h) = 0;
    virtual void*              getDC()      { return nullptr; }
    virtual Steinberg::TPtrInt Extended (int id, void* data) { (void) id; (void) data; return 0; }
};

class IReaperUIEmbedInterface : public Steinberg::FUnknown
{
public:
    virtual Steinberg::TPtrInt embed_message (int msg,
                                              Steinberg::TPtrInt parm2,
                                              Steinberg::TPtrInt parm3) = 0;
};

static constexpr Steinberg::TUID kReaperUIEmbedInterfaceIid =
    INLINE_UID (0x049bf9e7, 0xbc74ead0, 0xc4101e86, 0x7f725981);

//==============================================================================
/**
 * Generic read-only embedded UI host extension for BOTH:
 *   - REAPER VST3 (IReaperUIEmbedInterface)
 *   - LV2 Inline Display (REAPER, Ardour, Mixbus via lv2_inline_bridge)
 */
class ReaperEmbeddedView final : public juce::VST3ClientExtensions
                               #if EQLAB_HAS_LV2_INLINE_BRIDGE
                               , public lv2_inline_bridge::InlineDisplayProvider
                               #endif
                               , private juce::Timer
{
public:
    using PaintCallback     = std::function<void (juce::Graphics&, juce::Rectangle<float>)>;
    using SignatureCallback = std::function<uint64_t ()>;

    struct AspectConfig
    {
        float preferredAspect = 1.80f;
        float minimumAspect   = 1.15f;
        int   minWidth        = 64;
        int   minHeight       = 36;
        int   maxWidth        = 1000;
        int   maxHeight       = 600;
    };

    ReaperEmbeddedView (PaintCallback     paintFn,
                        SignatureCallback signatureFn,
                        AspectConfig      aspectCfg)
        : paintCallback (std::move (paintFn)),
          signatureCallback (std::move (signatureFn)),
          aspect (aspectCfg),
          embedInterface (*this)
    {
       #if EQLAB_HAS_LV2_INLINE_BRIDGE
        lv2_inline_bridge::registerProviderDuringInstantiate (this);
       #endif
    }

    ReaperEmbeddedView (PaintCallback     paintFn,
                        SignatureCallback signatureFn)
        : ReaperEmbeddedView (std::move (paintFn), std::move (signatureFn), AspectConfig {})
    {
    }

    ~ReaperEmbeddedView() override
    {
        aliveFlag->store (false, std::memory_order_release);
        stopTimer();
       #if EQLAB_HAS_LV2_INLINE_BRIDGE
        detachLv2QueueDraw();
       #endif
    }

    int32_t queryIEditController (const Steinberg::TUID tuid, void** obj) override
    {
        if (embedInterface.queryInterface (tuid, obj) == Steinberg::kResultOk)
            return Steinberg::kResultOk;

        *obj = nullptr;
        return Steinberg::kNoInterface;
    }

   #if EQLAB_HAS_LV2_INLINE_BRIDGE
    LV2_Inline_Display_Image_Surface* renderLv2InlineDisplay (uint32_t maxW, uint32_t maxH) override
    {
        if (! paintCallback || maxW < 16u || maxH < 16u)
            return nullptr;

        const int availW = std::clamp (static_cast<int> (maxW), 16, aspect.maxWidth);
        const int availH = std::clamp (static_cast<int> (maxH), 16, aspect.maxHeight);

        // Hosts like REAPER allocate a fixed (typically ~1:1) MCP box for LV2 inline
        // displays and letterbox smaller surfaces with black bars, whereas hosts like
        // Ardour/Mixbus pass a tall upper-bound maxH (>> maxW) and shrink to fit.
        // Fill (availW, availH) cleanly when the host box is compact/square to avoid
        // black bars; apply preferredAspect only when maxH is a tall unconstrained cap.
        int width  = availW;
        int height = availH;
        if (availH > static_cast<int> (std::round (static_cast<float> (availW) * 1.15f)))
            height = std::clamp (static_cast<int> (std::round (static_cast<float> (width) / std::max (0.25f, aspect.preferredAspect))),
                                 std::min (aspect.minHeight, availH),
                                 availH);

        std::lock_guard<std::mutex> lock (renderMutex);

        const uint64_t currentSig = signatureCallback ? signatureCallback() : 0u;
        if (lv2Surface.data != nullptr
            && lv2Surface.width == width
            && lv2Surface.height == height
            && currentSig == lastLv2Signature)
        {
            return &lv2Surface;
        }

        if (! cachedImage.isValid()
            || cachedImage.getWidth() != width
            || cachedImage.getHeight() != height)
        {
            cachedImage = juce::Image (juce::Image::PixelFormat::ARGB, width, height, true);
        }
        else
        {
            cachedImage.clear (cachedImage.getBounds());
        }

        {
            juce::Graphics g (cachedImage);
            paintCallback (g, juce::Rectangle<float> (0.0f, 0.0f,
                                                      static_cast<float> (width),
                                                      static_cast<float> (height)));
        }

        const int stride = width * 4;
        lv2PixelBuffer.resize (static_cast<size_t> (stride) * static_cast<size_t> (height));

        const juce::Image::BitmapData imgData { cachedImage, juce::Image::BitmapData::readOnly };
        const size_t copyBytes = static_cast<size_t> (std::min (stride, imgData.pixelStride * width));

        for (int y = 0; y < height; ++y)
            std::memcpy (lv2PixelBuffer.data() + static_cast<size_t> (y) * static_cast<size_t> (stride),
                         imgData.getLinePointer (y),
                         copyBytes);

        lv2Surface.data   = lv2PixelBuffer.data();
        lv2Surface.width  = width;
        lv2Surface.height = height;
        lv2Surface.stride = stride;
        lastLv2Signature  = currentSig;
        return &lv2Surface;
    }

    void attachLv2QueueDraw (LV2_Inline_Display_Handle handle,
                             void (*queueDrawFn) (LV2_Inline_Display_Handle)) noexcept override
    {
        {
            std::lock_guard<std::mutex> lock (queueDrawMutex);
            lv2QueueDrawHandle = handle;
            lv2QueueDrawFn     = queueDrawFn;
        }

        if (queueDrawFn != nullptr)
        {
            auto alive = aliveFlag;
            juce::MessageManager::callAsync ([this, alive]
            {
                if (alive->load (std::memory_order_acquire))
                    startTimer (50);
            });
        }
    }

    void detachLv2QueueDraw() noexcept override
    {
        {
            std::lock_guard<std::mutex> lock (queueDrawMutex);
            lv2QueueDrawHandle = nullptr;
            lv2QueueDrawFn     = nullptr;
        }

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr
            && juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread())
        {
            stopTimer();
        }
    }
   #endif

private:
    void timerCallback() override
    {
       #if EQLAB_HAS_LV2_INLINE_BRIDGE
        LV2_Inline_Display_Handle handle = nullptr;
        void (*fn) (LV2_Inline_Display_Handle) = nullptr;

        {
            std::lock_guard<std::mutex> lock (queueDrawMutex);
            handle = lv2QueueDrawHandle;
            fn     = lv2QueueDrawFn;
        }

        if (fn == nullptr)
        {
            stopTimer();
            return;
        }

        const uint64_t sig = signatureCallback ? signatureCallback() : 0u;
        if (sig != lastLv2NotifiedSig)
        {
            lastLv2NotifiedSig = sig;
            fn (handle);
        }
       #else
        stopTimer();
       #endif
    }

    class EmbedInterfaceImpl final : public IReaperUIEmbedInterface
    {
    public:
        explicit EmbedInterfaceImpl (ReaperEmbeddedView& ownerRef) : owner (ownerRef) {}

        Steinberg::TPtrInt embed_message (int msg,
                                          Steinberg::TPtrInt parm2,
                                          Steinberg::TPtrInt parm3) override
        {
            return owner.handleEmbedMessage (msg, parm2, parm3);
        }

        Steinberg::uint32 PLUGIN_API addRef() override  { return ++refCount; }
        Steinberg::uint32 PLUGIN_API release() override { return --refCount; }

        Steinberg::tresult PLUGIN_API queryInterface (const Steinberg::TUID tuid, void** obj) override
        {
            if (std::memcmp (tuid, kReaperUIEmbedInterfaceIid, sizeof (Steinberg::TUID)) == 0)
            {
                ++refCount;
                *obj = static_cast<IReaperUIEmbedInterface*> (this);
                return Steinberg::kResultOk;
            }

            *obj = nullptr;
            return Steinberg::kNoInterface;
        }

    private:
        ReaperEmbeddedView&            owner;
        std::atomic<Steinberg::uint32> refCount { 1 };
    };

    Steinberg::TPtrInt handleEmbedMessage (int msg,
                                           Steinberg::TPtrInt parm2,
                                           Steinberg::TPtrInt parm3)
    {
        switch (msg)
        {
            case kMsgIsSupported:
                return 1;

            case kMsgCreate:
            case kMsgDestroy:
                hasPainted = false;
                return 0;

            case kMsgGetMinMax:
                return handleGetMinMax (reinterpret_cast<SizeHints*> (parm3));

            case kMsgPaint:
                return handlePaint (reinterpret_cast<IBitmap*> (parm2),
                                    reinterpret_cast<DrawInfo*> (parm3));

            default:
                return 0;
        }
    }

    Steinberg::TPtrInt handleGetMinMax (SizeHints* hints) const noexcept
    {
        if (hints == nullptr)
            return 0;

        hints->preferred_aspect = static_cast<int> (std::round (aspect.preferredAspect * 65536.0f));
        hints->minimum_aspect   = static_cast<int> (std::round (aspect.minimumAspect   * 65536.0f));
        hints->min_width        = aspect.minWidth;
        hints->min_height       = aspect.minHeight;
        hints->max_width        = aspect.maxWidth;
        hints->max_height       = aspect.maxHeight;
        return 1;
    }

    Steinberg::TPtrInt handlePaint (IBitmap* bitmap, DrawInfo* drawInfo)
    {
        if (bitmap == nullptr || drawInfo == nullptr || ! paintCallback)
            return 0;

        const int width   = bitmap->getWidth();
        const int height  = bitmap->getHeight();
        const int rowSpan = bitmap->getRowSpan();
        auto*     dstBits = bitmap->getBits();

        if (width <= 0 || height <= 0 || rowSpan < width || dstBits == nullptr)
            return 0;

        std::lock_guard<std::mutex> lock (renderMutex);

        const uint64_t currentSig = signatureCallback ? signatureCallback() : 0;
        const bool isOptional     = (drawInfo->flags & kDrawFlagPaintOptional) != 0;

        if (isOptional && hasPainted
            && currentSig == lastSignature
            && width == lastWidth
            && height == lastHeight)
        {
            return 0;
        }

        if (! cachedImage.isValid()
            || cachedImage.getWidth() != width
            || cachedImage.getHeight() != height)
        {
            cachedImage = juce::Image (juce::Image::PixelFormat::ARGB, width, height, true);
        }
        else
        {
            cachedImage.clear (cachedImage.getBounds());
        }

        {
            juce::Graphics g (cachedImage);
            paintCallback (g, juce::Rectangle<float> (0.0f, 0.0f,
                                                      static_cast<float> (width),
                                                      static_cast<float> (height)));
        }

        const juce::Image::BitmapData imgData { cachedImage, juce::Image::BitmapData::readOnly };
        const size_t rowBytes = static_cast<size_t> (std::min (imgData.pixelStride * width,
                                                               rowSpan * static_cast<int> (sizeof (unsigned int))));
        const bool flipped = bitmap->isFlipped();

        for (int y = 0; y < height; ++y)
        {
            const int dstY = flipped ? (height - 1 - y) : y;
            std::memcpy (dstBits + (dstY * rowSpan), imgData.getLinePointer (y), rowBytes);
        }

        lastSignature = currentSig;
        lastWidth     = width;
        lastHeight    = height;
        hasPainted    = true;
        return 1;
    }

    PaintCallback      paintCallback;
    SignatureCallback  signatureCallback;
    AspectConfig       aspect;
    EmbedInterfaceImpl embedInterface;

    std::shared_ptr<std::atomic<bool>> aliveFlag { std::make_shared<std::atomic<bool>> (true) };
    std::mutex                         renderMutex;

    juce::Image        cachedImage;
    uint64_t           lastSignature = 0;
    int                lastWidth     = 0;
    int                lastHeight    = 0;
    bool               hasPainted    = false;

   #if EQLAB_HAS_LV2_INLINE_BRIDGE
    std::mutex                         queueDrawMutex;
    LV2_Inline_Display_Handle          lv2QueueDrawHandle = nullptr;
    void (*lv2QueueDrawFn) (LV2_Inline_Display_Handle) = nullptr;
    std::vector<unsigned char>         lv2PixelBuffer;
    LV2_Inline_Display_Image_Surface   lv2Surface {};
    uint64_t                           lastLv2Signature   = 0;
    uint64_t                           lastLv2NotifiedSig = 0;
   #endif
};

JUCE_END_IGNORE_WARNINGS_GCC_LIKE

} // namespace eqlab::reaper_ext

#else

namespace eqlab::reaper_ext
{

class ReaperEmbeddedView final : public juce::VST3ClientExtensions
{
public:
    using PaintCallback     = std::function<void (juce::Graphics&, juce::Rectangle<float>)>;
    using SignatureCallback = std::function<uint64_t ()>;

    struct AspectConfig
    {
        float preferredAspect = 1.80f;
        float minimumAspect   = 1.15f;
        int   minWidth        = 64;
        int   minHeight       = 36;
        int   maxWidth        = 1000;
        int   maxHeight       = 600;
    };

    ReaperEmbeddedView (PaintCallback, SignatureCallback, AspectConfig) {}
    ReaperEmbeddedView (PaintCallback, SignatureCallback) {}
};

} // namespace eqlab::reaper_ext

#endif
