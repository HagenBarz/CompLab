/*
  ==============================================================================

    CompLab Shared UI / Host Extensions
    Reaper/ReaperEmbeddedVu.h

    REAPER MCP / TCP embedded Analog VU meter via Cockos's official
    IReaperUIEmbedInterface VST3 extension.

    - Supports REAPER "Show embedded UI in MCP / TCP" (REAPER v6.24+)
    - Scales cleanly from narrow mixer strips (~64x40) up to wide TCP slots
    - Displays backlit analog VU needle (GR / OUT / IN) + latched CLIP LED
    - Click in REAPER channel: clears latched CLIP LED (if lit), otherwise
      cycles meter mode (GR -> OUT -> IN)
    - Zero external VST3 linker dependencies (safe in VST3, LV2 & Standalone)

  ==============================================================================
*/

#pragma once

#include "../Utils/MeterData.h"
#include "../UI/CompLabTheme.h"
#include "../UI/AnalogVuMeter.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_graphics/juce_graphics.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#if defined (JucePlugin_Build_VST3) && JucePlugin_Build_VST3 \
    && defined (__has_include) && __has_include (<pluginterfaces/base/funknown.h>)
 #define COMPLAB_HAS_REAPER_EMBED 1

 #if defined (__GNUC__) || defined (__clang__)
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wunused-parameter"
  #pragma GCC diagnostic ignored "-Wunused-variable"
 #endif

 #include <pluginterfaces/base/funknown.h>

 #ifdef _WIN32
  #include <basetsd.h>
 #else
  #ifndef INT_PTR
   #define INT_PTR std::intptr_t
   #define COMPLAB_DEFINED_INT_PTR 1
  #endif
 #endif

 #include "reaper_plugin_fx_embed.h"

 #ifdef COMPLAB_DEFINED_INT_PTR
  #undef INT_PTR
  #undef COMPLAB_DEFINED_INT_PTR
 #endif

 namespace Steinberg
 {
  #include "reaper_vst3_interfaces.h"
 }

 #if defined (__GNUC__) || defined (__clang__)
  #pragma GCC diagnostic pop
 #endif
#else
 #define COMPLAB_HAS_REAPER_EMBED 0
#endif

namespace complab::reaper
{

class ReaperEmbeddedVuExtension : public juce::VST3ClientExtensions
{
public:
    ReaperEmbeddedVuExtension (const complab::MeterData& meterSource,
                               complab::ui::CompLabTheme themeToUse,
                               bool enableClipLed = true) noexcept
        : meterData (meterSource),
          theme (themeToUse),
          showClipLed (enableClipLed)
    {
    }

    ~ReaperEmbeddedVuExtension() override = default;

#if COMPLAB_HAS_REAPER_EMBED
    int32_t queryIEditController (const Steinberg::TUID targetIid, void** obj) override
    {
        if (obj == nullptr)
            return Steinberg::kInvalidArgument;

        if (std::memcmp (targetIid, Steinberg::IReaperUIEmbedInterface_iid, sizeof (Steinberg::TUID)) == 0)
        {
            embedInterface.addRef();
            *obj = static_cast<Steinberg::IReaperUIEmbedInterface*> (&embedInterface);
            return Steinberg::kResultOk;
        }

        return Steinberg::kNoInterface;
    }

private:
    class EmbedInterfaceImpl final : public Steinberg::IReaperUIEmbedInterface
    {
    public:
        explicit EmbedInterfaceImpl (ReaperEmbeddedVuExtension& parent) noexcept
            : owner (parent)
        {
        }

        Steinberg::tresult PLUGIN_API queryInterface (const Steinberg::TUID targetIid, void** obj) override
        {
            if (obj == nullptr)
                return Steinberg::kInvalidArgument;

            if (std::memcmp (targetIid, Steinberg::FUnknown_iid, sizeof (Steinberg::TUID)) == 0
             || std::memcmp (targetIid, Steinberg::IReaperUIEmbedInterface_iid, sizeof (Steinberg::TUID)) == 0)
            {
                addRef();
                *obj = static_cast<Steinberg::IReaperUIEmbedInterface*> (this);
                return Steinberg::kResultOk;
            }

            *obj = nullptr;
            return Steinberg::kNoInterface;
        }

        Steinberg::uint32 PLUGIN_API addRef() override
        {
            return refCount.fetch_add (1u, std::memory_order_relaxed) + 1u;
        }

        Steinberg::uint32 PLUGIN_API release() override
        {
            const auto prev = refCount.fetch_sub (1u, std::memory_order_acq_rel);
            return (prev > 0u) ? (prev - 1u) : 0u;
        }

        Steinberg::TPtrInt embed_message (int msg, Steinberg::TPtrInt parm2, Steinberg::TPtrInt parm3) override
        {
            return owner.handleEmbedMessage (msg, parm2, parm3);
        }

    private:
        ReaperEmbeddedVuExtension& owner;
        std::atomic<Steinberg::uint32> refCount { 1u };
    };

    Steinberg::TPtrInt handleEmbedMessage (int msg, Steinberg::TPtrInt parm2, Steinberg::TPtrInt parm3)
    {
        switch (msg)
        {
            case REAPER_FXEMBED_WM_IS_SUPPORTED:
                return 1;

            case REAPER_FXEMBED_WM_CREATE:
                invalidateCache();
                lastPaintTimeMs = juce::Time::getMillisecondCounterHiRes();
                return 1;

            case REAPER_FXEMBED_WM_DESTROY:
                renderImage = juce::Image();
                invalidateCache();
                return 1;

            case REAPER_FXEMBED_WM_GETMINMAXINFO:
            {
                auto* hints = reinterpret_cast<REAPER_FXEMBED_SizeHints*> (parm3);
                if (hints != nullptr)
                {
                    hints->preferred_aspect = static_cast<int> (1.72 * 65536.0);
                    hints->minimum_aspect   = static_cast<int> (1.10 * 65536.0);
                    hints->min_width        = 56;
                    hints->min_height       = 36;
                    hints->max_width        = 480;
                    hints->max_height       = 280;
                    return 1;
                }
                return 0;
            }

            case REAPER_FXEMBED_WM_NOBORDER:
                return 0;

            case REAPER_FXEMBED_WM_LBUTTONDOWN:
            {
                if (showClipLed && meterData.isOutputClipped())
                {
                    meterData.clearOutputClip();
                }
                else
                {
                    const int nextMode = (meterData.getMeterMode() + 1) % 3;
                    meterData.setMeterMode (nextMode);
                    mode = static_cast<complab::ui::VuMeterMode> (nextMode);
                }

                invalidateCache();
                return REAPER_FXEMBED_RETNOTIFY_INVALIDATE | REAPER_FXEMBED_RETNOTIFY_HANDLED;
            }

            case REAPER_FXEMBED_WM_PAINT:
            {
                auto* bitmap   = reinterpret_cast<REAPER_FXEMBED_IBitmap*> (parm2);
                auto* drawInfo = reinterpret_cast<REAPER_FXEMBED_DrawInfo*> (parm3);
                return handlePaint (bitmap, drawInfo);
            }

            default:
                return 0;
        }
    }

    Steinberg::TPtrInt handlePaint (REAPER_FXEMBED_IBitmap* bitmap, const REAPER_FXEMBED_DrawInfo* drawInfo)
    {
        if (bitmap == nullptr)
            return 0;

        const int w = bitmap->getWidth();
        const int h = bitmap->getHeight();
        unsigned int* dstBits = bitmap->getBits();
        const int rowSpan     = bitmap->getRowSpan();

        if (w <= 0 || h <= 0 || dstBits == nullptr || rowSpan < w)
            return 0;

        // 1. Sync shared VU mode & sample live metering with dt-aware analog VU ballistics
        mode = static_cast<complab::ui::VuMeterMode> (meterData.getMeterMode());
        const float grDb      = meterData.getGainReductionDb();
        const float inDb      = std::max (meterData.getInputDbL(), meterData.getInputDbR());
        const float outDb     = std::max (meterData.getOutputDbL(), meterData.getOutputDbR());
        const bool  isClipped = showClipLed && meterData.isOutputClipped();

        float targetNorm      = 0.0f;
        float targetDisplayDb = 0.0f;

        if (mode == complab::ui::VuMeterMode::GainReduction)
        {
            const float clampedGr = std::clamp (grDb, 0.0f, 20.0f);
            targetNorm      = vuDbToNormalized (-clampedGr);
            targetDisplayDb = -clampedGr;
        }
        else
        {
            const float levelDb = (mode == complab::ui::VuMeterMode::Input) ? inDb : outDb;
            const float vuDb    = std::clamp (levelDb + 18.0f, -20.0f, 3.0f);
            targetNorm      = vuDbToNormalized (vuDb);
            targetDisplayDb = std::max (levelDb, -65.0f);
        }

        const double nowMs = juce::Time::getMillisecondCounterHiRes();
        const double dtSec = std::clamp ((nowMs - lastPaintTimeMs) * 0.001, 0.001, 0.25);
        lastPaintTimeMs    = nowMs;

        const bool movingTowardSignal = (mode == complab::ui::VuMeterMode::GainReduction)
                                            ? (targetNorm < currentNeedleNorm)
                                            : (targetNorm > currentNeedleNorm);
        const double tauSec = movingTowardSignal ? 0.042 : 0.130;
        const float  coeff  = static_cast<float> (1.0 - std::exp (-dtSec / tauSec));

        currentNeedleNorm += coeff * (targetNorm - currentNeedleNorm);
        currentDisplayDb  += coeff * (targetDisplayDb - currentDisplayDb);

        if (std::abs (targetNorm - currentNeedleNorm) < 0.0005f)
            currentNeedleNorm = targetNorm;
        if (std::abs (targetDisplayDb - currentDisplayDb) < 0.02f)
            currentDisplayDb = targetDisplayDb;

        // 2. Skip optional paint if visually unchanged (0% idle CPU in REAPER)
        const bool isOptional = (drawInfo != nullptr)
                             && ((drawInfo->flags & REAPER_FXEMBED_DRAWINFO_FLAG_PAINT_OPTIONAL) != 0);
        const bool sizeChanged    = (w != lastPaintedW || h != lastPaintedH);
        const bool modeChanged    = (mode != lastPaintedMode);
        const bool clipChanged    = (isClipped != lastPaintedClipped);
        const bool needleChanged  = std::abs (currentNeedleNorm - lastPaintedNeedleNorm) > 0.0012f;
        const bool readoutChanged = std::abs (currentDisplayDb  - lastPaintedDisplayDb)  > 0.04f;
        const bool justSettled    = (currentNeedleNorm == targetNorm && lastPaintedNeedleNorm != targetNorm);

        if (isOptional && ! sizeChanged && ! modeChanged && ! clipChanged && ! needleChanged && ! readoutChanged && ! justSettled)
            return 0;

        lastPaintedW          = w;
        lastPaintedH          = h;
        lastPaintedMode       = mode;
        lastPaintedClipped    = isClipped;
        lastPaintedNeedleNorm = currentNeedleNorm;
        lastPaintedDisplayDb  = currentDisplayDb;

        // 3. Render compact backlit VU meter into cached JUCE software image
        if (! renderImage.isValid() || renderImage.getWidth() != w || renderImage.getHeight() != h)
            renderImage = juce::Image (juce::Image::ARGB, w, h, true);

        {
            juce::Graphics g (renderImage);
            paintCompactVu (g, w, h, isClipped);
        }

        // 4. Blit to REAPER LICE bitmap (platform-safe RGBA packing + rowSpan + isFlipped)
        const juce::Image::BitmapData src (renderImage, juce::Image::BitmapData::readOnly);
        const bool flipped = bitmap->isFlipped();

        for (int y = 0; y < h; ++y)
        {
            const int dstY = flipped ? (h - 1 - y) : y;
            unsigned int* dstRow = dstBits + static_cast<size_t> (dstY) * static_cast<size_t> (rowSpan);
            const auto*   srcRow = reinterpret_cast<const juce::PixelARGB*> (src.getLinePointer (y));

            for (int x = 0; x < w; ++x)
            {
                const auto p = srcRow[x];
                dstRow[x] = REAPER_FXEMBED_RGBA (p.getRed(), p.getGreen(), p.getBlue(), p.getAlpha());
            }
        }

        return 1;
    }

    void paintCompactVu (juce::Graphics& g, int width, int height, bool isClipped) const
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f,
                                                    static_cast<float> (width),
                                                    static_cast<float> (height));

        // 1. Solid opaque bezel background
        g.fillAll (theme.vuBezel);
        g.setColour (theme.border);
        g.drawRect (bounds.reduced (0.5f), 1.0f);

        const float pad  = std::clamp (std::min (bounds.getWidth(), bounds.getHeight()) * 0.055f, 2.0f, 6.0f);
        const auto  face = bounds.reduced (pad);
        if (face.getWidth() < 12.0f || face.getHeight() < 12.0f)
            return;

        // 2. Backlit warm cream face
        juce::ColourGradient faceGrad (theme.vuFaceTop,
                                       face.getCentreX(), face.getY() + face.getHeight() * 0.15f,
                                       theme.vuFaceBottom,
                                       face.getCentreX(), face.getBottom(),
                                       true);
        g.setGradientFill (faceGrad);
        g.fillRoundedRectangle (face, 3.0f);

        g.setColour (juce::Colours::black.withAlpha (0.20f));
        g.drawRoundedRectangle (face.reduced (0.5f), 3.0f, 1.5f);

        // 3. Scale arc geometry adapted to arbitrary MCP/TCP aspect ratios
        const float pivotX = face.getCentreX();
        const float pivotY = face.getBottom() + face.getHeight() * 0.28f;
        const float maxArcFromH = face.getHeight() * 0.92f;
        const float maxArcFromW = (face.getWidth() * 0.45f) / 0.675f; // sin(0.74) ~= 0.674
        const float arcR        = std::min (maxArcFromH, maxArcFromW);

        static constexpr float angleLeft  = -0.74f;
        static constexpr float angleRight =  0.74f;

        auto normToAngle = [] (float n) noexcept
        {
            return angleLeft + std::clamp (n, 0.0f, 1.0f) * (angleRight - angleLeft);
        };

        g.saveState();
        g.reduceClipRegion (face.toNearestInt());

        const float zeroAngle = normToAngle (vuDbToNormalized (0.0f));
        const float strokeScale = std::clamp (arcR / 72.0f, 0.65f, 1.25f);

        juce::Path mainArc;
        mainArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, angleLeft, zeroAngle, true);
        g.setColour (theme.vuInk);
        g.strokePath (mainArc, juce::PathStrokeType (1.6f * strokeScale));

        juce::Path redArc;
        redArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, zeroAngle, angleRight, true);
        g.setColour (theme.vuRed);
        g.strokePath (redArc, juce::PathStrokeType (2.3f * strokeScale));

        const bool drawNumbers = (face.getWidth() >= 86.0f && face.getHeight() >= 48.0f);
        const bool drawAllNums = (face.getWidth() >= 145.0f && face.getHeight() >= 76.0f);

        constexpr std::array<float, 9> kTicks { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 3.0f };
        for (float vu : kTicks)
        {
            const float a     = normToAngle (vuDbToNormalized (vu));
            const float sinA  = std::sin (a);
            const float cosA  = std::cos (a);
            const bool  isRed = (vu > 0.0f);

            const bool majorTick = (vu == -20.0f || vu == -10.0f || vu == -5.0f || vu == -3.0f || vu == 0.0f || vu == 3.0f);
            const float rInner   = arcR - (majorTick ? 4.2f : 2.8f) * strokeScale;
            const float rOuter   = arcR + (majorTick ? 4.2f : 2.8f) * strokeScale;

            g.setColour (isRed ? theme.vuRed : theme.vuInk);
            g.drawLine (pivotX + sinA * rInner, pivotY - cosA * rInner,
                        pivotX + sinA * rOuter, pivotY - cosA * rOuter,
                        (majorTick ? 1.3f : 1.0f) * strokeScale);

            if (drawNumbers && (drawAllNums || majorTick))
            {
                const float rText = arcR + 10.5f * strokeScale;
                const float tx    = pivotX + sinA * rText;
                const float ty    = pivotY - cosA * rText;
                const float fontH = std::clamp (face.getHeight() * 0.12f, 7.5f, 10.5f);
                g.setFont (juce::Font (juce::FontOptions (fontH, juce::Font::bold)));
                const juce::String lbl = (vu > 0.0f) ? ("+" + juce::String (static_cast<int> (vu)))
                                                     : juce::String (static_cast<int> (vu));
                g.drawText (lbl,
                            juce::Rectangle<float> (24.0f, fontH + 2.0f).withCentre ({ tx, ty }),
                            juce::Justification::centred, false);
            }
        }

        // Center mode badge ("GR" / "OUT" / "IN")
        const float badgeFontH = std::clamp (face.getHeight() * 0.17f, 8.5f, 13.5f);
        g.setColour (theme.vuInk.withAlpha (0.72f));
        g.setFont (juce::Font (juce::FontOptions (badgeFontH, juce::Font::bold)));
        const juce::String badge = (mode == complab::ui::VuMeterMode::GainReduction) ? "GR"
                                 : (mode == complab::ui::VuMeterMode::Output)        ? "OUT"
                                                                                     : "IN";
        g.drawText (badge,
                    face.withTrimmedTop (face.getHeight() * 0.46f).withHeight (badgeFontH + 4.0f),
                    juce::Justification::centred, false);

        // Compact numeric readout in lower-right when wide enough
        if (face.getWidth() >= 108.0f && face.getHeight() >= 52.0f)
        {
            const float numFontH = std::clamp (face.getHeight() * 0.125f, 8.0f, 11.0f);
            g.setColour (theme.vuInk.withAlpha (0.65f));
            g.setFont (juce::Font (juce::FontOptions (numFontH, juce::Font::bold)));
            juce::String readout;
            if (mode == complab::ui::VuMeterMode::GainReduction)
            {
                const float shownGr = (std::abs (currentDisplayDb) < 0.05f) ? 0.0f : currentDisplayDb;
                readout = juce::String (shownGr, 1) + " dB";
            }
            else
            {
                readout = (currentDisplayDb <= -60.0f) ? "-inf"
                                                       : (juce::String (currentDisplayDb, 1) + " dB");
            }
            g.drawText (readout, face.reduced (5.0f, 2.5f), juce::Justification::bottomRight, false);
        }

        // Latched CLIP LED in lower-left corner
        if (showClipLed)
        {
            const float ledR  = std::clamp (face.getHeight() * 0.055f, 2.8f, 4.5f);
            const float ledCx = face.getX() + ledR + 4.5f;
            const float ledCy = face.getBottom() - ledR - 4.0f;

            if (isClipped)
            {
                const float glowR = ledR * 2.2f;
                juce::ColourGradient glow (juce::Colour (0xffff2828).withAlpha (0.55f), ledCx, ledCy,
                                           juce::Colour (0xffff2828).withAlpha (0.0f),  ledCx + glowR, ledCy, true);
                g.setGradientFill (glow);
                g.fillEllipse (ledCx - glowR, ledCy - glowR, glowR * 2.0f, glowR * 2.0f);
            }

            g.setColour (juce::Colour (0xff2a201b).withAlpha (0.75f));
            g.fillEllipse (ledCx - ledR - 1.0f, ledCy - ledR - 1.0f, (ledR + 1.0f) * 2.0f, (ledR + 1.0f) * 2.0f);

            g.setColour (isClipped ? juce::Colour (0xffff2a2a) : juce::Colour (0xff5c2824));
            g.fillEllipse (ledCx - ledR, ledCy - ledR, ledR * 2.0f, ledR * 2.0f);

            g.setColour (juce::Colours::white.withAlpha (isClipped ? 0.65f : 0.18f));
            g.fillEllipse (ledCx - ledR * 0.45f, ledCy - ledR * 0.55f, ledR * 0.52f, ledR * 0.45f);

            if (face.getWidth() >= 112.0f && face.getHeight() >= 50.0f)
            {
                g.setColour (isClipped ? theme.vuRed : theme.vuInk.withAlpha (0.45f));
                g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
                g.drawText ("CLIP",
                            juce::Rectangle<float> (ledCx + ledR + 3.0f, ledCy - 5.5f, 28.0f, 11.0f),
                            juce::Justification::centredLeft, false);
            }
        }

        // 4. Needle + soft shadow
        const float needleAngle = normToAngle (currentNeedleNorm);
        const float needleLen   = arcR + 3.5f * strokeScale;

        auto drawNeedle = [&] (float ox, float oy, juce::Colour col, float thick)
        {
            const float tipX = pivotX + std::sin (needleAngle) * needleLen + ox;
            const float tipY = pivotY - std::cos (needleAngle) * needleLen + oy;
            g.setColour (col);
            g.drawLine (pivotX + ox, pivotY + oy, tipX, tipY, thick);
        };

        drawNeedle (1.5f, 1.5f, juce::Colours::black.withAlpha (0.20f), 2.0f * strokeScale);
        drawNeedle (0.0f, 0.0f, theme.vuNeedle, 1.6f * strokeScale);

        // Pivot cap
        const float capR = std::clamp (face.getHeight() * 0.11f, 5.0f, 10.0f);
        g.setColour (juce::Colour (0xff23252a));
        g.fillEllipse (pivotX - capR, face.getBottom() - capR * 0.65f, capR * 2.0f, capR * 2.0f);

        // Top glass reflection
        juce::ColourGradient glass (juce::Colours::white.withAlpha (0.20f),
                                    face.getCentreX(), face.getY(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    face.getCentreX(), face.getY() + face.getHeight() * 0.38f,
                                    false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.40f), 3.0f);

        g.restoreState();
    }

    void invalidateCache() noexcept
    {
        lastPaintedW          = 0;
        lastPaintedH          = 0;
        lastPaintedNeedleNorm = -1.0f;
        lastPaintedDisplayDb  = -999.0f;
    }

    static float vuDbToNormalized (float vuDb) noexcept
    {
        const float t = std::clamp ((vuDb + 20.0f) / 23.0f, 0.0f, 1.0f);
        return std::pow (t, 1.35f);
    }

    EmbedInterfaceImpl embedInterface { *this };
    juce::Image        renderImage;

    complab::ui::VuMeterMode mode                  = complab::ui::VuMeterMode::GainReduction;
    double                   lastPaintTimeMs       = 0.0;
    float                    currentNeedleNorm     = vuDbToNormalized (0.0f);
    float                    currentDisplayDb      = 0.0f;
    int                      lastPaintedW          = 0;
    int                      lastPaintedH          = 0;
    complab::ui::VuMeterMode lastPaintedMode       = complab::ui::VuMeterMode::GainReduction;
    bool                     lastPaintedClipped    = false;
    float                    lastPaintedNeedleNorm = -1.0f;
    float                    lastPaintedDisplayDb  = -999.0f;
#endif // COMPLAB_HAS_REAPER_EMBED

    const complab::MeterData& meterData;
    complab::ui::CompLabTheme theme;
    bool                      showClipLed = true;
};

} // namespace complab::reaper
