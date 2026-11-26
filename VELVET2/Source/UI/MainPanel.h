/*
    VELVET-2 — MainPanel.h
    The hardware front panel: scaled layout, silk-screen artwork and all controls.
*/
#pragma once

#include "../PluginProcessor.h"
#include "AdvancedPanel.h"
#include "KnobComponent.h"
#include "PresetBar.h"
#include "SegmentedSwitch.h"
#include "VintageMeter.h"

namespace velvet
{
    class MainPanel : public juce::Component,
                      private juce::Timer
    {
    public:
        explicit MainPanel (Velvet2AudioProcessor&);
        ~MainPanel() override;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        void timerCallback() override;
        juce::Rectangle<int> designBounds (float x, float y, float w, float h) const;
        void paintScrew (juce::Graphics&, juce::Point<float> centre, float radius) const;

        Velvet2AudioProcessor& processor;

        KnobComponent peakKnob, gainKnob;
        KnobComponent inputKnob, outputKnob, mixKnob, scHpfKnob, colorKnob, linkKnob;

        VintageMeter meter;
        SegmentedSwitch modeSwitch;
        SegmentedSwitch meterModeSwitch;

        juce::ToggleButton analogToggle { "ANALOG" };
        juce::ToggleButton scHpfToggle { "SC HPF" };

        PresetBar presetBar;
        juce::TextButton abButtonA { "A" }, abButtonB { "B" };
        juce::TextButton undoButton { "UNDO" }, redoButton { "REDO" };
        juce::TextButton advancedButton { "ADVANCED" };

        AdvancedPanel advancedPanel;

        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> analogAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> scHpfAttachment;

        float scale = 1.0f;
        int offsetX = 0;
        int offsetY = 0;

        juce::Rectangle<int> grReadoutBounds;
        juce::String grText { "-0.0 dB" };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
    };
} // namespace velvet
