#include "SegmentedSwitch.h"

namespace velvet
{
    SegmentedSwitch::SegmentedSwitch (juce::StringArray positionLabels,
                                      std::function<void (int)> onChangeCallback)
        : labels (std::move (positionLabels)), onChange (std::move (onChangeCallback))
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setInterceptsMouseClicks (true, false);
    }

    void SegmentedSwitch::setActiveIndex (int index, bool notify)
    {
        const int clamped = juce::jlimit (0, juce::jmax (0, labels.size() - 1), index);

        if (clamped == activeIndex)
            return;

        activeIndex = clamped;
        repaint();

        if (notify && onChange)
            onChange (activeIndex);
    }

    int SegmentedSwitch::indexAt (juce::Point<int> position) const
    {
        if (labels.isEmpty() || getWidth() <= 0)
            return -1;

        const float segmentWidth = static_cast<float> (getWidth()) / static_cast<float> (labels.size());
        const int index = static_cast<int> (static_cast<float> (position.x) / segmentWidth);
        return juce::jlimit (0, labels.size() - 1, index);
    }

    void SegmentedSwitch::paint (juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat().reduced (0.5f);

        juce::ColourGradient plate (theme::silverLight, bounds.getX(), bounds.getY(),
                                    theme::silverDark, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (plate);
        g.fillRoundedRectangle (bounds, 4.0f);

        g.setColour (theme::charcoal.withAlpha (0.5f));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

        const float segmentWidth = bounds.getWidth() / static_cast<float> (juce::jmax (1, labels.size()));

        for (int i = 0; i < labels.size(); ++i)
        {
            auto segment = bounds.withWidth (segmentWidth)
                                 .withX (bounds.getX() + segmentWidth * static_cast<float> (i))
                                 .reduced (2.0f);

            const bool isActive = i == activeIndex;
            const bool isHover = i == hoverIndex;

            if (isActive)
            {
                g.setColour (theme::charcoal);
                g.fillRoundedRectangle (segment, 3.0f);
                g.setColour (theme::amber.withAlpha (0.85f));
                g.drawRoundedRectangle (segment.reduced (0.5f), 3.0f, 1.2f);
            }
            else if (isHover)
            {
                g.setColour (theme::cream.withAlpha (0.35f));
                g.fillRoundedRectangle (segment, 3.0f);
            }

            g.setColour (isActive ? theme::cream : theme::charcoal.withAlpha (0.85f));
            g.setFont (theme::tracked (juce::jlimit (8.0f, 10.5f, bounds.getHeight() * 0.36f), 0.14f,
                                       juce::Font::bold));
            g.drawFittedText (labels[i], segment.toNearestInt(),
                              juce::Justification::centred, 1);
        }
    }

    void SegmentedSwitch::mouseDown (const juce::MouseEvent& event)
    {
        const int index = indexAt (event.getPosition());

        if (index >= 0 && index != activeIndex)
            setActiveIndex (index, true);
    }

    void SegmentedSwitch::mouseMove (const juce::MouseEvent& event)
    {
        const int index = indexAt (event.getPosition());

        if (index != hoverIndex)
        {
            hoverIndex = index;
            repaint();
        }
    }

    void SegmentedSwitch::mouseExit (const juce::MouseEvent&)
    {
        hoverIndex = -1;
        repaint();
    }
} // namespace velvet
