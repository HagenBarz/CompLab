/*
  ==============================================================================

    CompLab Shared UI
    UI/CompLabTheme.h

    Unified color palette and styling tokens for the CompLab plugin suite.
    Each compressor topology gets its own signature accent color.

  ==============================================================================
*/

#pragma once

#include <juce_graphics/juce_graphics.h>

namespace complab::ui
{

struct CompLabTheme
{
    // Chassis & surfaces
    juce::Colour panelBg       { 0xff1c1e23 };
    juce::Colour panelBgLight  { 0xff24272e };
    juce::Colour barBg         { 0xff14161a };
    juce::Colour controlBg     { 0xff22252c };
    juce::Colour border        { 0xff323640 };
    juce::Colour divider       { 0xff2a2e37 };

    // Typography
    juce::Colour textPrimary   { 0xfff1f3f6 };
    juce::Colour textSecondary { 0xff9aa2b1 };
    juce::Colour textMuted     { 0xff6b7280 };

    // Signature accent (customized per plugin)
    juce::Colour accent        { 0xffe5a93c };
    juce::Colour accentDim     { 0xff7a5c22 };
    juce::Colour bypassActive  { 0xffd9534f };

    // Analog VU meter palette
    juce::Colour vuBezel       { 0xff101216 };
    juce::Colour vuFaceTop     { 0xfff7e7c4 };
    juce::Colour vuFaceBottom  { 0xffdfc48e };
    juce::Colour vuInk         { 0xff231e18 };
    juce::Colour vuRed         { 0xffb83227 };
    juce::Colour vuNeedle      { 0xff181410 };

    static CompLabTheme makeOpto() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xffe5a93c); // Warm vintage amber/gold
        t.accentDim = juce::Colour (0xff6e511c);
        return t;
    }

    static CompLabTheme makeFet() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff4ca3e0); // Crisp studio blue
        t.accentDim = juce::Colour (0xff234c6b);
        return t;
    }

    static CompLabTheme make4000() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xffe05a4c); // Classic 4000 bus red
        t.accentDim = juce::Colour (0xff6b2a24);
        return t;
    }

    static CompLabTheme make2500() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff2db5a3); // Signature 2500 petrol/teal
        t.accentDim = juce::Colour (0xff165950);
        return t;
    }

    static CompLabTheme make160() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff4bbf73); // Studio 160 emerald green
        t.accentDim = juce::Colour (0xff225936);
        return t;
    }

    static CompLabTheme make670() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xffd97d48); // Warm Fairchild tube copper
        t.accentDim = juce::Colour (0xff663a21);
        return t;
    }

    static CompLabTheme make124() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xffc99a45); // Vintage Abbey bronze/ochre
        t.accentDim = juce::Colour (0xff5e4820);
        return t;
    }

    static CompLabTheme makeMu() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xffd46a6a); // Mastering Vari-Mu warm rose-amber
        t.accentDim = juce::Colour (0xff633030);
        return t;
    }

    static CompLabTheme makeUpDown() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff9b72f2); // Modern studio violet
        t.accentDim = juce::Colour (0xff473275);
        return t;
    }

    static CompLabTheme make33609() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff6b9ec2); // Classic British 33609 steel-blue
        t.accentDim = juce::Colour (0xff2f4a5e);
        return t;
    }

    static CompLabTheme makeZener() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff9ec44a); // Abbey Road Zener olive-lime
        t.accentDim = juce::Colour (0xff495c21);
        return t;
    }

    static CompLabTheme makePwm() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff38c4e8); // Crisp PWM electric cyan
        t.accentDim = juce::Colour (0xff195a6b);
        return t;
    }

    static CompLabTheme makeMb4() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xffeb8c34); // Mastering multiband amber-orange
        t.accentDim = juce::Colour (0xff6e4014);
        return t;
    }

    static CompLabTheme makeSpectral() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff2ee6b8); // Precision spectral mint-teal
        t.accentDim = juce::Colour (0xff146854);
        return t;
    }

    static CompLabTheme makeAnalyzer() noexcept
    {
        CompLabTheme t;
        t.accent    = juce::Colour (0xff38d9f5); // Precision measurement lab cyan
        t.accentDim = juce::Colour (0xff135b6e);
        return t;
    }
};

} // namespace complab::ui
