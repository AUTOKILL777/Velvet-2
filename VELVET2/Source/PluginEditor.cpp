#include "PluginEditor.h"

Velvet2AudioProcessorEditor::Velvet2AudioProcessorEditor (Velvet2AudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      mainPanel (p),
      tooltipWindow (this, 700)
{
    setLookAndFeel (&lookAndFeel);
    mainPanel.setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (mainPanel);

    setResizable (true, true);
    setResizeLimits (760, 440, 1600, 1000);
    setSize (1000, 560);
}

Velvet2AudioProcessorEditor::~Velvet2AudioProcessorEditor()
{
    mainPanel.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void Velvet2AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (velvet::theme::black);
}

void Velvet2AudioProcessorEditor::resized()
{
    mainPanel.setBounds (getLocalBounds());
}
