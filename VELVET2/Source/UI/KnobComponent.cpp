#include "KnobComponent.h"

namespace velvet
{
    KnobComponent::KnobComponent (juce::AudioProcessorValueTreeState& state,
                                  const juce::String& parameterID,
                                  const juce::String& captionText,
                                  Size knobSize)
        : caption (captionText), size (knobSize)
    {
        slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f,
                                    juce::MathConstants<float>::pi * 2.78f,
                                    true);
        slider.setPopupMenuEnabled (true);
        slider.setScrollWheelEnabled (true);
        slider.setMouseDragSensitivity (180);
        slider.setTooltip (params::tooltip (parameterID));

        if (auto* parameter = state.getParameter (parameterID))
        {
            const float defaultValue = parameter->convertFrom0to1 (parameter->getDefaultValue());
            slider.setDoubleClickReturnValue (true, defaultValue);
        }

        addAndMakeVisible (slider);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            state, parameterID, slider);
    }

    void KnobComponent::resized()
    {
        auto area = getLocalBounds();

        const int captionHeight = size == Size::Small ? 12 : 15;
        const int valueHeight = size == Size::Small ? 13 : 17;

        area.removeFromTop (captionHeight);
        area.removeFromBottom (valueHeight);

        const int diameter = juce::jmin (area.getWidth(), area.getHeight());
        slider.setBounds (juce::Rectangle<int> (diameter, diameter)
                              .withCentre (area.getCentre()));
    }

    void KnobComponent::paint (juce::Graphics& g)
    {
        auto area = getLocalBounds();
        const int captionHeight = size == Size::Small ? 12 : 15;
        const int valueHeight = size == Size::Small ? 13 : 17;

        g.setColour (theme::charcoal.withAlpha (0.82f));
        g.setFont (theme::tracked (size == Size::Small ? 8.0f : 9.5f, 0.14f, juce::Font::bold));
        g.drawFittedText (caption, area.removeFromTop (captionHeight),
                          juce::Justification::centredBottom, 1);

        g.setColour (theme::charcoal);
        g.setFont (theme::tracked (size == Size::Small ? 10.0f : 12.0f, 0.04f, juce::Font::plain));
        g.drawFittedText (slider.getTextFromValue (slider.getValue()),
                          getLocalBounds().removeFromBottom (valueHeight),
                          juce::Justification::centredTop, 1);
    }
} // namespace velvet
