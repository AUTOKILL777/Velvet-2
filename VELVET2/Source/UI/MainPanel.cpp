#include "MainPanel.h"
#include "Theme.h"

namespace velvet
{
    MainPanel::MainPanel (Velvet2AudioProcessor& p)
        : processor (p),
          peakKnob (p.apvts, params::peakReduction, "PEAK REDUCTION", KnobComponent::Size::Large),
          gainKnob (p.apvts, params::gain, "GAIN", KnobComponent::Size::Large),
          inputKnob (p.apvts, params::input, "INPUT", KnobComponent::Size::Medium),
          outputKnob (p.apvts, params::output, "OUTPUT", KnobComponent::Size::Medium),
          mixKnob (p.apvts, params::mix, "MIX", KnobComponent::Size::Medium),
          scHpfKnob (p.apvts, params::scHpfFreq, "SIDECHAIN", KnobComponent::Size::Medium),
          colorKnob (p.apvts, params::color, "TONE / COLOR", KnobComponent::Size::Medium),
          linkKnob (p.apvts, params::stereoLink, "STEREO LINK", KnobComponent::Size::Medium),
          modeSwitch (juce::StringArray { "COMPRESS", "LIMIT" }, [this] (int index)
          {
              if (auto* parameter = processor.apvts.getParameter (params::mode))
                  parameter->setValueNotifyingHost (parameter->convertTo0to1 (static_cast<float> (index)));
          }),
          meterModeSwitch (juce::StringArray { "GR", "OUTPUT", "INPUT" }, [this] (int index)
          {
              if (auto* parameter = processor.apvts.getParameter (params::meterMode))
                  parameter->setValueNotifyingHost (parameter->convertTo0to1 (static_cast<float> (index)));
          }),
          presetBar (p),
          advancedPanel (p)
    {
        for (auto* knob : { &peakKnob, &gainKnob, &inputKnob, &outputKnob,
                            &mixKnob, &scHpfKnob, &colorKnob, &linkKnob })
            addAndMakeVisible (*knob);

        addAndMakeVisible (meter);
        addAndMakeVisible (modeSwitch);
        addAndMakeVisible (meterModeSwitch);

        analogToggle.setTooltip (params::tooltip (params::analog));
        addAndMakeVisible (analogToggle);
        analogAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, params::analog, analogToggle);

        scHpfToggle.setTooltip (params::tooltip (params::scHpfEnabled));
        addAndMakeVisible (scHpfToggle);
        scHpfAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, params::scHpfEnabled, scHpfToggle);

        addAndMakeVisible (presetBar);

        abButtonA.setTooltip ("Compare setting A");
        abButtonB.setTooltip ("Compare setting B");
        undoButton.setTooltip ("Undo the last parameter change");
        redoButton.setTooltip ("Redo the last undone change");
        advancedButton.setTooltip ("Show optical, colouration and metering options");

        abButtonA.onClick = [this] { processor.selectAB (0); };
        abButtonB.onClick = [this] { processor.selectAB (1); };
        undoButton.onClick = [this] { processor.undo(); };
        redoButton.onClick = [this] { processor.redo(); };
        advancedButton.onClick = [this]
        {
            advancedPanel.setOpen (! advancedPanel.isOpen());
            advancedButton.setToggleState (advancedPanel.isOpen(), juce::dontSendNotification);
        };

        for (auto* button : { &abButtonA, &abButtonB, &undoButton, &redoButton, &advancedButton })
            addAndMakeVisible (*button);

        advancedPanel.onClose = [this]
        {
            advancedPanel.setOpen (false);
            advancedButton.setToggleState (false, juce::dontSendNotification);
        };
        addChildComponent (advancedPanel);

        meterModeSwitch.setActiveIndex (0);
        modeSwitch.setActiveIndex (0);

        startTimerHz (30);
    }

    MainPanel::~MainPanel()
    {
        stopTimer();
    }

    juce::Rectangle<int> MainPanel::designBounds (float x, float y, float w, float h) const
    {
        return juce::Rectangle<int> (juce::roundToInt (offsetX + x * scale),
                                     juce::roundToInt (offsetY + y * scale),
                                     juce::roundToInt (w * scale),
                                     juce::roundToInt (h * scale));
    }

    void MainPanel::resized()
    {
        const float width = static_cast<float> (juce::jmax (1, getWidth()));
        const float height = static_cast<float> (juce::jmax (1, getHeight()));

        scale = juce::jmin (width / 1000.0f, height / 560.0f);
        offsetX = juce::roundToInt ((width - 1000.0f * scale) * 0.5f);
        offsetY = juce::roundToInt ((height - 560.0f * scale) * 0.5f);

        presetBar.setBounds (designBounds (292.0f, 14.0f, 424.0f, 34.0f));

        abButtonA.setBounds (designBounds (736, 18, 30, 26));
        abButtonB.setBounds (designBounds (770, 18, 30, 26));
        undoButton.setBounds (designBounds (810, 18, 44, 26));
        redoButton.setBounds (designBounds (858, 18, 40, 26));
        advancedButton.setBounds (designBounds (904, 18, 72, 26));

        meter.setBounds (designBounds (44, 88, 330, 206));
        meterModeSwitch.setBounds (designBounds (44, 302, 330, 26));
        grReadoutBounds = designBounds (44, 334, 330, 22);

        peakKnob.setBounds (designBounds (404, 88, 170, 202));
        gainKnob.setBounds (designBounds (596, 88, 170, 202));
        modeSwitch.setBounds (designBounds (470, 302, 240, 38));

        inputKnob.setBounds (designBounds (44, 364, 118, 120));
        outputKnob.setBounds (designBounds (196, 364, 118, 120));
        mixKnob.setBounds (designBounds (348, 364, 118, 120));
        scHpfKnob.setBounds (designBounds (500, 364, 118, 120));
        colorKnob.setBounds (designBounds (652, 364, 118, 120));
        linkKnob.setBounds (designBounds (804, 364, 118, 120));

        scHpfToggle.setBounds (designBounds (500, 488, 118, 24));
        analogToggle.setBounds (designBounds (652, 488, 118, 24));

        advancedPanel.setBounds (designBounds (36, 74, 928, 424));
        advancedPanel.toFront (false);
    }

    void MainPanel::timerCallback()
    {
        auto raw = [this] (const char* id)
        {
            if (auto* value = processor.apvts.getRawParameterValue (id))
                return value->load();

            return 0.0f;
        };

        const float gr = processor.getGainReductionDb();
        meter.update (gr, processor.getInputLevelDb(), processor.getOutputLevelDb(),
                      processor.isCompressing());

        meterModeSwitch.setActiveIndex (static_cast<int> (raw (params::meterMode)));
        meter.setMode (static_cast<int> (raw (params::meterMode)));
        modeSwitch.setActiveIndex (static_cast<int> (raw (params::mode)));

        abButtonA.setToggleState (processor.getActiveAB() == 0, juce::dontSendNotification);
        abButtonB.setToggleState (processor.getActiveAB() == 1, juce::dontSendNotification);
        undoButton.setEnabled (processor.canUndo());
        redoButton.setEnabled (processor.canRedo());

        const auto newText = juce::String (gr > 0.05f ? -gr : 0.0f, 1) + " dB";
        if (newText != grText)
        {
            grText = newText;
            repaint (grReadoutBounds);
        }
    }

    void MainPanel::paintScrew (juce::Graphics& g, juce::Point<float> centre, float radius) const
    {
        juce::ColourGradient gradient (theme::silverLight, centre.x - radius, centre.y - radius,
                                       theme::silverDark, centre.x + radius, centre.y + radius, false);
        g.setGradientFill (gradient);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (theme::black.withAlpha (0.55f));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);
        g.setColour (theme::black.withAlpha (0.45f));
        g.drawLine (centre.x - radius * 0.55f, centre.y, centre.x + radius * 0.55f, centre.y, 1.4f);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawLine (centre.x - radius * 0.55f, centre.y - 1.0f,
                    centre.x + radius * 0.55f, centre.y - 1.0f, 0.8f);
    }

    void MainPanel::paint (juce::Graphics& g)
    {
        const auto full = getLocalBounds().toFloat();
        theme::drawBrushedMetal (g, full, theme::silver, 0.8f);
        g.setColour (theme::black);
        g.drawRect (full, 1.5f);

        g.addTransform (juce::AffineTransform::scale (scale)
                            .translated (static_cast<float> (offsetX), static_cast<float> (offsetY)));

        const juce::Rectangle<float> chassis (0.0f, 0.0f, 1000.0f, 560.0f);
        g.setColour (theme::black);
        g.fillRect (chassis);

        const juce::Rectangle<float> face (7.0f, 7.0f, 986.0f, 546.0f);
        theme::drawFaceplate (g, face);

        // Bevelled edge.
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.drawRect (face.reduced (0.5f), 1.0f);
        g.setColour (theme::charcoal.withAlpha (0.30f));
        g.drawRect (face.reduced (2.0f), 1.0f);

        // Brushed bands top and bottom.
        theme::drawBrushedMetal (g, { face.getX(), face.getY(), face.getWidth(), 7.0f }, theme::silver);
        theme::drawBrushedMetal (g, { face.getX(), face.getBottom() - 7.0f, face.getWidth(), 7.0f },
                                 theme::silver);

        g.setColour (theme::charcoal.withAlpha (0.14f));
        g.drawHorizontalLine (66, 22.0f, 978.0f);
        g.drawHorizontalLine (352, 22.0f, 978.0f);

        for (auto centre : { juce::Point<float> (18.0f, 18.0f), juce::Point<float> (982.0f, 18.0f),
                             juce::Point<float> (18.0f, 542.0f), juce::Point<float> (982.0f, 542.0f) })
            paintScrew (g, centre, 5.0f);

        // ------------------------------------------------------------------ logo
        g.setColour (theme::charcoal);
        g.setFont (theme::display (31.0f));
        g.drawFittedText ("VELVET-2", juce::Rectangle<int> (26, 16, 268, 32),
                          juce::Justification::centredLeft, 1);

        g.setColour (theme::amberDeep);
        g.setFont (theme::tracked (8.0f, 0.26f, juce::Font::bold));
        g.drawFittedText ("OPTICAL LEVELING AMPLIFIER", juce::Rectangle<int> (27, 46, 268, 12),
                          juce::Justification::centredLeft, 1);

        // ------------------------------------------------------------ name plate
        auto plate = juce::Rectangle<float> (812.0f, 88.0f, 144.0f, 240.0f);
        {
            juce::Graphics::ScopedSaveState state (g);
            juce::Path clip;
            clip.addRoundedRectangle (plate, 5.0f);
            g.reduceClipRegion (clip);
            theme::drawBrushedMetal (g, plate, theme::silver, 0.65f);
        }
        g.setColour (theme::charcoal.withAlpha (0.45f));
        g.drawRoundedRectangle (plate, 5.0f, 1.0f);

        g.setColour (theme::charcoal);
        g.setFont (theme::tracked (7.5f, 0.24f, juce::Font::bold));
        g.drawFittedText ("VELVET AUDIO LABS", juce::Rectangle<int> (816, 100, 136, 12),
                          juce::Justification::centred, 1);

        g.setFont (theme::display (12.0f));
        g.drawFittedText ("MODEL V-2", juce::Rectangle<int> (816, 116, 136, 18),
                          juce::Justification::centred, 1);

        g.setFont (theme::tracked (7.0f, 0.16f));
        g.setColour (theme::charcoal.withAlpha (0.7f));
        g.drawFittedText ("OPTICAL LEVELING\nAMPLIFIER", juce::Rectangle<int> (816, 136, 136, 24),
                          juce::Justification::centred, 2);
        g.drawFittedText ("SERIAL 0042", juce::Rectangle<int> (816, 162, 136, 12),
                          juce::Justification::centred, 1);

        // Power lamp.
        const juce::Point<float> lampCentre (plate.getCentreX(), 206.0f);
        g.setColour (theme::amber.withAlpha (0.22f));
        g.fillEllipse (lampCentre.x - 12.0f, lampCentre.y - 12.0f, 24.0f, 24.0f);
        g.setColour (theme::amber);
        g.fillEllipse (lampCentre.x - 6.0f, lampCentre.y - 6.0f, 12.0f, 12.0f);
        g.setColour (theme::charcoal.withAlpha (0.6f));
        g.drawEllipse (lampCentre.x - 6.0f, lampCentre.y - 6.0f, 12.0f, 12.0f, 1.0f);
        g.setFont (theme::tracked (6.5f, 0.24f, juce::Font::bold));
        g.drawFittedText ("POWER", juce::Rectangle<int> (816, 218, 136, 10),
                          juce::Justification::centred, 1);

        g.setFont (theme::tracked (6.5f, 0.12f));
        g.setColour (theme::charcoal.withAlpha (0.55f));
        g.drawFittedText ("CLASS A  ·  TRANSFORMER BALANCED", juce::Rectangle<int> (812, 300, 144, 20),
                          juce::Justification::centred, 2);

        // -------------------------------------------------------- GR readout area
        g.setColour (theme::charcoal.withAlpha (0.55f));
        g.setFont (theme::tracked (8.0f, 0.22f, juce::Font::bold));
        g.drawFittedText ("GAIN REDUCTION", juce::Rectangle<int> (46, 336, 116, 18),
                          juce::Justification::centredLeft, 1);

        g.setColour (theme::charcoal);
        g.setFont (theme::display (15.0f));
        g.drawFittedText (grText, juce::Rectangle<int> (150, 333, 96, 24),
                          juce::Justification::centredRight, 1);

        const bool compressing = processor.isCompressing();
        g.setColour (compressing ? theme::amber : theme::lampOff);
        g.fillEllipse (268.0f, 339.0f, 9.0f, 9.0f);
        if (compressing)
        {
            g.setColour (theme::amber.withAlpha (0.25f));
            g.fillEllipse (264.0f, 335.0f, 17.0f, 17.0f);
        }
        g.setColour (theme::charcoal.withAlpha (0.6f));
        g.setFont (theme::tracked (7.0f, 0.2f, juce::Font::bold));
        g.drawFittedText ("COMP", juce::Rectangle<int> (280, 337, 60, 14),
                          juce::Justification::centredLeft, 1);

        // Section captions.
        g.setColour (theme::charcoal.withAlpha (0.5f));
        g.setFont (theme::tracked (7.5f, 0.26f, juce::Font::bold));
        g.drawFittedText ("INPUT STAGE", juce::Rectangle<int> (44, 352, 200, 12),
                          juce::Justification::centredLeft, 1);

        // Footer.
        g.setColour (theme::charcoal.withAlpha (0.55f));
        g.setFont (theme::tracked (7.0f, 0.22f));
        g.drawFittedText ("VELVET AUDIO LABS   ·   V2.0   ·   DESIGNED FOR MUSIC",
                          juce::Rectangle<int> (22, 532, 500, 14),
                          juce::Justification::centredLeft, 1);
        g.drawFittedText ("58 mA   ·   50/60 Hz", juce::Rectangle<int> (700, 532, 278, 14),
                          juce::Justification::centredRight, 1);
    }
} // namespace velvet
