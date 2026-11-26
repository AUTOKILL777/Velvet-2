/*
    VELVET-2 — SegmentedSwitch.h
    Hardware-style multi-position selector (Compress / Limit, meter mode, ...).
    Purely painted so it matches the faceplate; clicks select a position.
*/
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Theme.h"
#include <functional>

namespace velvet
{
    class SegmentedSwitch : public juce::Component
    {
    public:
        SegmentedSwitch (juce::StringArray positionLabels,
                         std::function<void (int)> onChangeCallback);

        void setActiveIndex (int index, bool notify = false);
        int getActiveIndex() const noexcept { return activeIndex; }

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;

    private:
        int indexAt (juce::Point<int> position) const;

        juce::StringArray labels;
        std::function<void (int)> onChange;
        int activeIndex = 0;
        int hoverIndex = -1;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SegmentedSwitch)
    };
} // namespace velvet
