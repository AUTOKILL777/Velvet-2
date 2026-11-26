/*
    VELVET-2 — PresetBar.h
    Preset browser: category-grouped list, favourites, search, save, prev/next.
*/
#pragma once

#include "../PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace velvet
{
    class PresetBar : public juce::Component,
                      private juce::ChangeListener
    {
    public:
        explicit PresetBar (Velvet2AudioProcessor&);
        ~PresetBar() override;

        void resized() override;
        void paint (juce::Graphics&) override;

    private:
        void rebuildList();
        void showSaveDialog();
        void changeListenerCallback (juce::ChangeBroadcaster*) override;

        Velvet2AudioProcessor& processor;
        juce::ComboBox presetBox;
        juce::TextEditor searchBox;
        juce::TextButton previousButton { "<" };
        juce::TextButton nextButton { ">" };
        juce::TextButton saveButton { "SAVE" };
        juce::TextButton favoriteButton { "FAV" };
        bool updating = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBar)
    };
} // namespace velvet
