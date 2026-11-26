/*
    VELVET-2 — Theme.h
    Original visual identity: warm cream faceplate, brushed silver details,
    charcoal silk-screen typography and a single amber accent.
*/
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace velvet::theme
{
    inline const juce::Colour cream        { 0xffe8e1d1 };
    inline const juce::Colour creamDark    { 0xffd9d1be };
    inline const juce::Colour creamShadow  { 0xffc9c0ac };
    inline const juce::Colour faceplate    { 0xffb7b5ae };
    inline const juce::Colour silver       { 0xffb7b5ae };
    inline const juce::Colour silverLight  { 0xffdedbd2 };
    inline const juce::Colour silverDark   { 0xff8d8b84 };
    inline const juce::Colour charcoal     { 0xff292a28 };
    inline const juce::Colour black        { 0xff111211 };
    inline const juce::Colour amber        { 0xffd69a3a };
    inline const juce::Colour amberDeep    { 0xffa86f22 };
    inline const juce::Colour meterGreen   { 0xff8eaa82 };
    inline const juce::Colour warmRed      { 0xffa44b42 };
    inline const juce::Colour lampOff      { 0xff5a4a2c };

    /** A sans-serif face with configurable tracking, used for the silk-screen look. */
    inline juce::Font tracked (float height, float extraKerning = 0.08f, int style = juce::Font::plain)
    {
        return juce::Font (juce::FontOptions (height, style)).withExtraKerningFactor (extraKerning);
    }

    inline juce::Font display (float height)
    {
        return juce::Font (juce::FontOptions (height, juce::Font::bold)).withExtraKerningFactor (0.04f);
    }

    /** Subtly brushed metal, drawn procedurally so no bitmap assets are required. */
    inline void drawBrushedMetal (juce::Graphics& g, juce::Rectangle<float> area,
                                  juce::Colour base, float alpha = 0.9f)
    {
        juce::ColourGradient gradient (base.brighter (0.14f), area.getX(), area.getY(),
                                       base.darker (0.16f), area.getX(), area.getBottom(), false);
        g.setGradientFill (gradient);
        g.fillRect (area);

        juce::Random random (0x5eed2);
        g.setColour (juce::Colours::white.withAlpha (0.035f * alpha));
        for (int i = 0; i < 90; ++i)
        {
            const auto y = area.getY() + random.nextFloat() * area.getHeight();
            g.drawHorizontalLine (juce::roundToInt (y), area.getX(), area.getRight());
        }

        g.setColour (juce::Colours::black.withAlpha (0.03f * alpha));
        for (int i = 0; i < 60; ++i)
        {
            const auto y = area.getY() + random.nextFloat() * area.getHeight();
            g.drawHorizontalLine (juce::roundToInt (y), area.getX(), area.getRight());
        }
    }

    /** Cream faceplate with a very light paper grain. */
    inline void drawFaceplate (juce::Graphics& g, juce::Rectangle<float> area)
    {
        juce::ColourGradient gradient (cream.brighter (0.05f), area.getX(), area.getY(),
                                       creamDark.darker (0.04f), area.getX(), area.getBottom(), false);
        g.setGradientFill (gradient);
        g.fillRect (area);

        juce::Random random (0xc0ffee);
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (int i = 0; i < 220; ++i)
        {
            const auto x = area.getX() + random.nextFloat() * area.getWidth();
            const auto y = area.getY() + random.nextFloat() * area.getHeight();
            g.fillRect (x, y, 1.0f, 1.0f);
        }

        g.setColour (juce::Colours::black.withAlpha (0.025f));
        for (int i = 0; i < 160; ++i)
        {
            const auto x = area.getX() + random.nextFloat() * area.getWidth();
            const auto y = area.getY() + random.nextFloat() * area.getHeight();
            g.fillRect (x, y, 1.0f, 1.0f);
        }
    }
} // namespace velvet::theme
