#include "AdvancedPanel.h"
#include "Theme.h"

namespace velvet
{
    AdvancedPanel::AdvancedPanel (Velvet2AudioProcessor& p)
        : processor (p),
          opticalKnob (p.apvts, params::opticalResponse, "OPTICAL RESPONSE", KnobComponent::Size::Small),
          releaseKnob (p.apvts, params::releaseCharacter, "RELEASE", KnobComponent::Size::Small),
          kneeKnob (p.apvts, params::knee, "KNEE", KnobComponent::Size::Small),
          tubeKnob (p.apvts, params::tubeDrive, "TUBE DRIVE", KnobComponent::Size::Small),
          transformerKnob (p.apvts, params::transformer, "TRANSFORMER", KnobComponent::Size::Small),
          noiseKnob (p.apvts, params::noiseAmount, "NOISE AMT", KnobComponent::Size::Small),
          humKnob (p.apvts, params::humAmount, "HUM AMT", KnobComponent::Size::Small)
    {
        for (auto* knob : { &opticalKnob, &releaseKnob, &kneeKnob, &tubeKnob,
                            &transformerKnob, &noiseKnob, &humKnob })
            addAndMakeVisible (*knob);

        addAndMakeVisible (curveDisplay);

        auto setUpCombo = [this] (juce::ComboBox& box, juce::Label& label,
                                  const juce::String& labelText, const juce::String& parameterID)
        {
            box.setTooltip (params::tooltip (parameterID));
            addAndMakeVisible (box);

            label.setText (labelText, juce::dontSendNotification);
            label.setFont (theme::tracked (8.5f, 0.14f, juce::Font::bold));
            label.setColour (juce::Label::textColourId, theme::charcoal.withAlpha (0.8f));
            label.setJustificationType (juce::Justification::centredLeft);
            addAndMakeVisible (label);
        };

        setUpCombo (detectorBox, detectorLabel, "DETECTOR", params::detectorMode);
        setUpCombo (oversamplingBox, oversamplingLabel, "OVERSAMPLING", params::oversampling);
        setUpCombo (headroomBox, headroomLabel, "HEADROOM", params::headroom);
        setUpCombo (ballisticsBox, ballisticsLabel, "BALLISTICS", params::ballistics);

        detectorAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.apvts, params::detectorMode, detectorBox);
        oversamplingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.apvts, params::oversampling, oversamplingBox);
        headroomAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.apvts, params::headroom, headroomBox);
        ballisticsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.apvts, params::ballistics, ballisticsBox);

        noiseToggle.setTooltip (params::tooltip (params::noiseEnabled));
        addAndMakeVisible (noiseToggle);
        noiseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, params::noiseEnabled, noiseToggle);

        closeButton.setTooltip ("Close the advanced panel");
        closeButton.onClick = [this]
        {
            if (onClose)
                onClose();
        };
        addAndMakeVisible (closeButton);

        setVisible (false);
        startTimerHz (15);
    }

    AdvancedPanel::~AdvancedPanel() = default;

    void AdvancedPanel::setOpen (bool shouldBeOpen)
    {
        setVisible (shouldBeOpen);

        if (shouldBeOpen)
        {
            toFront (true);
            curveDisplay.setSettings (processor.getCurveSettings());
        }
    }

    void AdvancedPanel::timerCallback()
    {
        if (isVisible())
            curveDisplay.setSettings (processor.getCurveSettings());
    }

    void AdvancedPanel::paint (juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();

        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.fillRoundedRectangle (bounds.translated (2.0f, 4.0f), 8.0f);

        theme::drawFaceplate (g, bounds);
        g.setColour (theme::charcoal.withAlpha (0.35f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.2f);
        g.setColour (theme::cream.brighter (0.4f).withAlpha (0.5f));
        g.drawRoundedRectangle (bounds.reduced (3.0f), 6.0f, 1.0f);

        g.setColour (theme::charcoal);
        g.setFont (theme::tracked (13.0f, 0.22f, juce::Font::bold));
        g.drawFittedText ("ADVANCED  CONTROLS", bounds.toNearestInt().removeFromTop (30).withTrimmedLeft (20),
                          juce::Justification::centredLeft, 1);

        g.setColour (theme::charcoal.withAlpha (0.55f));
        g.setFont (theme::tracked (8.0f, 0.18f));
        g.drawFittedText ("OPTICAL MODEL", { 20, 36, 300, 12 }, juce::Justification::centredLeft, 1);
        g.drawFittedText ("ANALOGUE & METERING", { 700, 36, 200, 12 }, juce::Justification::centredLeft, 1);

        g.setColour (theme::charcoal.withAlpha (0.18f));
        g.drawHorizontalLine (juce::roundToInt (bounds.getY() + 40.0f), bounds.getX() + 18.0f, bounds.getRight() - 18.0f);
    }

    void AdvancedPanel::resized()
    {
        const int knobWidth = 112;
        const int knobHeight = 104;

        opticalKnob    .setBounds (16,  46, knobWidth, knobHeight);
        releaseKnob    .setBounds (132, 46, knobWidth, knobHeight);
        kneeKnob       .setBounds (248, 46, knobWidth, knobHeight);
        tubeKnob       .setBounds (364, 46, knobWidth, knobHeight);
        transformerKnob.setBounds (16,  154, knobWidth, knobHeight);
        noiseKnob      .setBounds (132, 154, knobWidth, knobHeight);
        humKnob        .setBounds (248, 154, knobWidth, knobHeight);

        curveDisplay.setBounds (488, 46, 216, 212);

        const int comboX = 722;
        auto placeCombo = [&] (juce::Label& label, juce::ComboBox& box, int y)
        {
            label.setBounds (comboX, y, 180, 14);
            box.setBounds (comboX, y + 15, 180, 25);
        };

        placeCombo (detectorLabel, detectorBox, 46);
        placeCombo (oversamplingLabel, oversamplingBox, 98);
        placeCombo (headroomLabel, headroomBox, 150);
        placeCombo (ballisticsLabel, ballisticsBox, 202);

        noiseToggle.setBounds (16, 268, 150, 28);
        closeButton.setBounds (getWidth() - 104, getHeight() - 42, 86, 28);
    }
} // namespace velvet
