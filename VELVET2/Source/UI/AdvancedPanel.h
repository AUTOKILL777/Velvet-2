/*
    VELVET-2 — AdvancedPanel.h
    Expandable panel with the deeper optical, colouration and metering controls,
    plus a live transfer-curve display.
*/
#pragma once

#include "../PluginProcessor.h"
#include "CompressionCurveDisplay.h"
#include "KnobComponent.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace velvet
{
    class AdvancedPanel : public juce::Component,
                          private juce::Timer
    {
    public:
        explicit AdvancedPanel (Velvet2AudioProcessor&);
        ~AdvancedPanel() override;

        void setOpen (bool shouldBeOpen);
        bool isOpen() const noexcept { return isVisible(); }

        std::function<void()> onClose;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        void timerCallback() override;

        Velvet2AudioProcessor& processor;

        KnobComponent opticalKnob;
        KnobComponent releaseKnob;
        KnobComponent kneeKnob;
        KnobComponent tubeKnob;
        KnobComponent transformerKnob;
        KnobComponent noiseKnob;
        KnobComponent humKnob;

        juce::ComboBox detectorBox, oversamplingBox, headroomBox, ballisticsBox;
        juce::Label detectorLabel, oversamplingLabel, headroomLabel, ballisticsLabel;

        juce::ToggleButton noiseToggle { "NOISE" };
        juce::TextButton closeButton { "CLOSE" };
        CompressionCurveDisplay curveDisplay;

        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> detectorAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> oversamplingAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> headroomAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ballisticsAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> noiseAttachment;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AdvancedPanel)
    };
} // namespace velvet
