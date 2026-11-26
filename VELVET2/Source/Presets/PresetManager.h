/*
    VELVET-2 — PresetManager.h
    Factory + user presets, categories, favourites and searching.
    All file access happens on the message thread; the audio thread never
    touches this class.
*/
#pragma once

#include "../Parameters.h"
#include "FactoryPresets.h"

namespace velvet
{
    class PresetManager : public juce::ChangeBroadcaster
    {
    public:
        struct Entry
        {
            juce::String name;
            juce::String category;
            juce::File file;          // invalid for factory presets
            bool isFactory = false;
        };

        explicit PresetManager (juce::AudioProcessorValueTreeState& stateToUse);

        void refresh();
        const std::vector<Entry>& getEntries() const noexcept { return entries; }

        int getCurrentIndex() const noexcept { return currentIndex; }
        juce::String getCurrentName() const { return currentName; }
        void setCurrentName (const juce::String& name) { currentName = name; }

        void loadEntry (int index);
        void next();
        void previous();

        /** Applies a set of values (others return to their defaults). */
        void applyValues (const std::vector<std::pair<juce::String, float>>& values);

        bool saveUserPreset (const juce::String& name,
                             const juce::String& category,
                             juce::String& errorMessage);

        bool isFavorite (int index) const;
        void toggleFavorite (int index);

        juce::File getPresetDirectory() const;

    private:
        std::vector<std::pair<juce::String, float>> loadValuesForEntry (int index) const;
        void loadFavorites();
        void saveFavorites() const;
        juce::String favoriteKeyFor (const Entry&) const;

        juce::AudioProcessorValueTreeState& apvts;
        std::vector<Entry> entries;
        juce::StringArray favoriteKeys;
        int currentIndex = 0;
        juce::String currentName { "Gentle Vocal Leveling" };
    };
} // namespace velvet
