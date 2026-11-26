#include "VelvetLookAndFeel.h"

namespace velvet
{
    VelvetLookAndFeel::VelvetLookAndFeel()
    {
        setColour (juce::Label::textColourId, theme::charcoal);
        setColour (juce::TextButton::buttonColourId, theme::silverLight);
        setColour (juce::TextButton::textColourOffId, theme::charcoal);
        setColour (juce::TextButton::textColourOnId, theme::black);
        setColour (juce::ComboBox::backgroundColourId, theme::cream.brighter (0.3f));
        setColour (juce::ComboBox::textColourId, theme::charcoal);
        setColour (juce::ComboBox::outlineColourId, theme::silverDark);
        setColour (juce::ComboBox::arrowColourId, theme::charcoal);
        setColour (juce::PopupMenu::backgroundColourId, theme::cream.brighter (0.2f));
        setColour (juce::PopupMenu::textColourId, theme::charcoal);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, theme::amber.withAlpha (0.30f));
        setColour (juce::PopupMenu::highlightedTextColourId, theme::black);
        setColour (juce::TooltipWindow::backgroundColourId, theme::charcoal);
        setColour (juce::TooltipWindow::textColourId, theme::cream);
        setColour (juce::TooltipWindow::outlineColourId, theme::black);
        setColour (juce::TextEditor::backgroundColourId, theme::cream.brighter (0.4f));
        setColour (juce::TextEditor::textColourId, theme::charcoal);
        setColour (juce::TextEditor::outlineColourId, theme::silverDark);
        setColour (juce::TextEditor::highlightColourId, theme::amber.withAlpha (0.4f));
    }

    void VelvetLookAndFeel::drawKnobFace (juce::Graphics& g, juce::Rectangle<float> bounds,
                                          float angle, bool hovering)
    {
        const auto centre = bounds.getCentre();
        const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const float radius = diameter * 0.5f;
        const float bodyRadius = radius * 0.80f;

        // Drop shadow under the knob.
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.fillEllipse (centre.x - bodyRadius * 1.02f, centre.y - bodyRadius * 0.92f,
                       bodyRadius * 2.04f, bodyRadius * 2.04f);

        // Brushed metal collar.
        juce::ColourGradient collar (theme::silverLight, centre.x - bodyRadius, centre.y - bodyRadius,
                                     theme::silverDark, centre.x + bodyRadius, centre.y + bodyRadius, false);
        collar.addColour (0.55, theme::faceplate);
        g.setGradientFill (collar);
        g.fillEllipse (centre.x - radius * 0.90f, centre.y - radius * 0.90f,
                       radius * 1.80f, radius * 1.80f);

        // Bakelite body.
        juce::ColourGradient body (theme::charcoal.brighter (0.22f),
                                   centre.x - bodyRadius * 0.4f, centre.y - bodyRadius * 0.9f,
                                   theme::black, centre.x + bodyRadius * 0.3f, centre.y + bodyRadius, false);
        g.setGradientFill (body);
        g.fillEllipse (centre.x - bodyRadius, centre.y - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f);

        // Soft top highlight.
        g.setColour (juce::Colours::white.withAlpha (hovering ? 0.14f : 0.08f));
        g.drawEllipse (centre.x - bodyRadius * 0.98f, centre.y - bodyRadius * 0.98f,
                       bodyRadius * 1.96f, bodyRadius * 1.96f, 1.0f);

        // Pointer.
        const float pointerLength = bodyRadius * 0.66f;
        const float pointerStart = bodyRadius * 0.20f;
        const juce::Point<float> p1 (centre.x + std::sin (angle - 0.045f) * pointerStart,
                                     centre.y - std::cos (angle - 0.045f) * pointerStart);
        const juce::Point<float> p2 (centre.x + std::sin (angle + 0.045f) * pointerStart,
                                     centre.y - std::cos (angle + 0.045f) * pointerStart);
        const juce::Point<float> p3 (centre.x + std::sin (angle) * pointerLength,
                                     centre.y - std::cos (angle) * pointerLength);

        juce::Path pointer;
        pointer.addTriangle (p1, p2, p3);
        g.setColour (theme::cream);
        g.fillPath (pointer);

        juce::Path dot;
        dot.addEllipse (centre.x + std::sin (angle) * pointerLength - 2.0f,
                        centre.y - std::cos (angle) * pointerLength - 2.0f, 4.0f, 4.0f);
        g.setColour (theme::amber);
        g.fillPath (dot);

        // Centre cap.
        g.setColour (theme::silver.withAlpha (0.55f));
        g.fillEllipse (centre.x - 3.0f, centre.y - 3.0f, 6.0f, 6.0f);
    }

    void VelvetLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle,
                                              float rotaryEndAngle, juce::Slider& slider)
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        const auto centre = bounds.getCentre();
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        if (radius <= 2.0f)
            return;

        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const float tickRadius = radius * 0.97f;

        // Tick ring on the faceplate.
        for (int i = 0; i <= 10; ++i)
        {
            const float t = static_cast<float> (i) / 10.0f;
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const float r1 = tickRadius * (i % 5 == 0 ? 0.84f : 0.88f);
            const float r2 = tickRadius;
            g.setColour (theme::charcoal.withAlpha (i % 5 == 0 ? 0.55f : 0.3f));
            g.drawLine (centre.x + std::sin (a) * r1, centre.y - std::cos (a) * r1,
                        centre.x + std::sin (a) * r2, centre.y - std::cos (a) * r2,
                        i % 5 == 0 ? 1.6f : 1.0f);
        }

        // Value arc.
        const float arcRadius = radius * 0.995f;
        juce::Path backgroundArc;
        backgroundArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                     rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (theme::charcoal.withAlpha (0.10f));
        g.strokePath (backgroundArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                           juce::PathStrokeType::rounded));

        juce::Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                rotaryStartAngle, angle, true);
        g.setColour (theme::amber.withAlpha (0.92f));
        g.strokePath (valueArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));

        drawKnobFace (g, bounds, angle, slider.isMouseOverOrDragging());
    }

    void VelvetLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                              bool highlighted, bool down)
    {
        auto bounds = button.getLocalBounds().toFloat();
        const bool on = button.getToggleState();

        auto plate = bounds.reduced (1.0f);
        juce::ColourGradient plateGradient (theme::silverLight, plate.getX(), plate.getY(),
                                            theme::silverDark, plate.getX(), plate.getBottom(), false);
        g.setGradientFill (plateGradient);
        g.fillRoundedRectangle (plate, 4.0f);
        g.setColour (theme::charcoal.withAlpha (0.45f));
        g.drawRoundedRectangle (plate, 4.0f, 1.0f);

        const float lampSize = juce::jmin (10.0f, bounds.getHeight() * 0.32f);
        juce::Rectangle<float> lamp (plate.getX() + 10.0f,
                                     plate.getCentreY() - lampSize * 0.5f,
                                     lampSize, lampSize);

        g.setColour (on ? theme::amber : theme::lampOff);
        g.fillEllipse (lamp);
        if (on)
        {
            g.setColour (theme::amber.withAlpha (0.28f));
            g.fillEllipse (lamp.expanded (4.0f));
        }

        g.setColour (on ? theme::black : theme::charcoal.withAlpha (0.75f));
        auto textArea = plate.withTrimmedLeft (lampSize + 20.0f).withTrimmedRight (8.0f);
        g.setFont (theme::tracked (juce::jlimit (8.0f, 11.0f, bounds.getHeight() * 0.34f), 0.12f,
                                   on ? juce::Font::bold : juce::Font::plain));
        g.drawFittedText (button.getButtonText().toUpperCase(), textArea.toNearestInt(),
                          juce::Justification::centredLeft, 1);

        if (highlighted || down)
        {
            g.setColour (juce::Colours::white.withAlpha (down ? 0.18f : 0.09f));
            g.fillRoundedRectangle (plate, 4.0f);
        }
    }

    void VelvetLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                  const juce::Colour& backgroundColour,
                                                  bool highlighted, bool down)
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
        auto base = backgroundColour;

        juce::ColourGradient gradient (base.brighter (down ? 0.0f : 0.10f), bounds.getX(), bounds.getY(),
                                       base.darker (down ? 0.16f : 0.06f), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (gradient);
        g.fillRoundedRectangle (bounds, 4.0f);

        g.setColour (theme::charcoal.withAlpha (highlighted ? 0.55f : 0.35f));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

        if (button.getToggleState())
        {
            g.setColour (theme::amber.withAlpha (0.85f));
            g.drawRoundedRectangle (bounds.reduced (1.5f), 3.5f, 1.6f);
        }
    }

    void VelvetLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                            bool, bool)
    {
        g.setFont (theme::tracked (juce::jlimit (8.0f, 11.0f, button.getHeight() * 0.36f), 0.12f,
                                   juce::Font::bold));
        g.setColour (button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                                : juce::TextButton::textColourOffId));
        g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (3, 0),
                          juce::Justification::centred, 1);
    }

    void VelvetLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                          int buttonX, int buttonY, int buttonW, int buttonH,
                                          juce::ComboBox& box)
    {
        auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width),
                                              static_cast<float> (height));

        g.setColour (theme::cream.brighter (0.35f));
        g.fillRoundedRectangle (bounds.reduced (0.5f), 3.5f);

        g.setColour (theme::charcoal.withAlpha (box.hasKeyboardFocus (true) ? 0.7f : 0.35f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 3.5f, 1.0f);

        // Arrow button.
        auto arrowBounds = juce::Rectangle<float> (static_cast<float> (buttonX), static_cast<float> (buttonY),
                                                   static_cast<float> (buttonW), static_cast<float> (buttonH));
        g.setColour (theme::silver.withAlpha (0.35f));
        g.fillRect (arrowBounds);

        juce::Path arrow;
        const auto cx = arrowBounds.getCentreX();
        const auto cy = arrowBounds.getCentreY();
        arrow.startNewSubPath (cx - 3.5f, cy - 2.0f);
        arrow.lineTo (cx, cy + 2.5f);
        arrow.lineTo (cx + 3.5f, cy - 2.0f);
        g.setColour (theme::charcoal);
        g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    juce::Font VelvetLookAndFeel::getComboBoxFont (juce::ComboBox& box)
    {
        return theme::tracked (juce::jlimit (9.0f, 13.0f, box.getHeight() * 0.42f), 0.06f);
    }

    juce::Font VelvetLookAndFeel::getLabelFont (juce::Label& label)
    {
        return theme::tracked (juce::jlimit (9.0f, 14.0f, label.getHeight() * 0.62f), 0.05f);
    }

    juce::Font VelvetLookAndFeel::getPopupMenuFont()
    {
        return theme::tracked (12.5f, 0.04f);
    }

    juce::Font VelvetLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
    {
        return theme::tracked (juce::jlimit (8.0f, 11.0f, buttonHeight * 0.38f), 0.12f,
                               juce::Font::bold);
    }

    void VelvetLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
    {
        g.setColour (theme::cream.brighter (0.25f));
        g.fillRoundedRectangle (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height), 4.0f);
        g.setColour (theme::charcoal.withAlpha (0.35f));
        g.drawRoundedRectangle (0.5f, 0.5f, static_cast<float> (width) - 1.0f,
                                static_cast<float> (height) - 1.0f, 4.0f, 1.0f);
    }
} // namespace velvet
