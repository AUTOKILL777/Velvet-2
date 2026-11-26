/*
    VELVET-2 — KnobComponent.h
    Captioned rotary control bound to a plugin parameter.  Mouse drag, wheel,
    double-click reset, right-click value editing and host automation all come
    from the JUCE Slider + attachment pair.
*/
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Theme.h"
#include "../Parameters.h"

namespace velvet
{
    class KnobComponent : public juce::Component
    {
    public:
        enum class Size { Large, Medium, Small };

        KnobComponent (juce::AudioProcessorValueTreeState& state,
                       const juce::String& parameterID,
                       const juce::String& caption,
                       Size knobSize = Size::Medium);

        void paint (juce::Graphics&) override;
        void resized() override;

        juce::Slider& getSlider() noexcept { return slider; }

    private:
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::String caption;
        Size size;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnobComponent)
    };
} // namespace velvet
