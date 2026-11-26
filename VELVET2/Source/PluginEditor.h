/*
    VELVET-2 — PluginEditor.h
*/
#pragma once

#include "PluginProcessor.h"
#include "UI/MainPanel.h"
#include "UI/VelvetLookAndFeel.h"

class Velvet2AudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit Velvet2AudioProcessorEditor (Velvet2AudioProcessor&);
    ~Velvet2AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Velvet2AudioProcessor& processor;
    velvet::VelvetLookAndFeel lookAndFeel;
    velvet::MainPanel mainPanel;
    juce::TooltipWindow tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Velvet2AudioProcessorEditor)
};
