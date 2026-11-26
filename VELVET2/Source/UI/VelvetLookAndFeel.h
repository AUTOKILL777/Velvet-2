/*
    VELVET-2 — VelvetLookAndFeel.h
    Hardware-inspired rendering for knobs, switches, buttons and combo boxes.
    Everything is vector-drawn: no third-party artwork is used.
*/
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Theme.h"

namespace velvet
{
    class VelvetLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        VelvetLookAndFeel();

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                               float sliderPosProportional, float rotaryStartAngle,
                               float rotaryEndAngle, juce::Slider&) override;

        void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override;

        void drawButtonText (juce::Graphics&, juce::TextButton&,
                             bool shouldDrawButtonAsHighlighted,
                             bool shouldDrawButtonAsDown) override;

        void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH,
                           juce::ComboBox&) override;

        juce::Font getComboBoxFont (juce::ComboBox&) override;
        juce::Font getLabelFont (juce::Label&) override;
        juce::Font getPopupMenuFont() override;
        juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

        void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;

    private:
        void drawKnobFace (juce::Graphics&, juce::Rectangle<float> bounds, float angle, bool hovering);
    };
} // namespace velvet
