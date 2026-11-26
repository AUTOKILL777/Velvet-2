#include "PresetManager.h"

namespace velvet
{
    namespace
    {
        constexpr const char* presetExtension = ".velvet2";
        constexpr const char* presetRootTag   = "VELVET2_PRESET";
    }

    PresetManager::PresetManager (juce::AudioProcessorValueTreeState& stateToUse)
        : apvts (stateToUse)
    {
        loadFavorites();
        refresh();
    }

    juce::File PresetManager::getPresetDirectory() const
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Velvet Audio Labs")
                   .getChildFile ("Velvet-2")
                   .getChildFile ("Presets");
    }

    void PresetManager::refresh()
    {
        entries.clear();

        for (const auto& preset : presets::factoryPresets())
            entries.push_back ({ preset.name, preset.category, {}, true });

        auto directory = getPresetDirectory();

        if (directory.isDirectory())
        {
            for (const auto& file : directory.findChildFiles (juce::File::findFiles, false,
                                                              juce::String ("*") + presetExtension))
            {
                juce::String name = file.getFileNameWithoutExtension();
                juce::String category = "User";

                if (auto xml = juce::XmlDocument::parse (file))
                {
                    if (xml->hasTagName (presetRootTag))
                    {
                        name = xml->getStringAttribute ("name", name);
                        category = xml->getStringAttribute ("category", category);
                    }
                }

                entries.push_back ({ name, category, file, false });
            }
        }

        // Keep the current preset selected when it still exists.
        currentIndex = 0;
        for (int i = 0; i < static_cast<int> (entries.size()); ++i)
            if (entries[static_cast<size_t> (i)].name == currentName)
                currentIndex = i;

        sendChangeMessage();
    }

    std::vector<std::pair<juce::String, float>> PresetManager::loadValuesForEntry (int index) const
    {
        std::vector<std::pair<juce::String, float>> values;

        if (! juce::isPositiveAndBelow (index, static_cast<int> (entries.size())))
            return values;

        const auto& entry = entries[static_cast<size_t> (index)];

        if (entry.isFactory)
        {
            for (const auto& preset : presets::factoryPresets())
                if (preset.name == entry.name)
                    return preset.values;

            return values;
        }

        if (auto xml = juce::XmlDocument::parse (entry.file))
        {
            if (xml->hasTagName (presetRootTag))
            {
                for (auto* child : xml->getChildIterator())
                    if (child->hasTagName ("PARAM"))
                        values.emplace_back (child->getStringAttribute ("id"),
                                             static_cast<float> (child->getDoubleAttribute ("value")));
            }
        }

        return values;
    }

    void PresetManager::applyValues (const std::vector<std::pair<juce::String, float>>& values)
    {
        if (auto* undo = apvts.undoManager)
            undo->beginNewTransaction ("Load preset");

        // Start from defaults so a preset is a complete, predictable snapshot.
        for (const auto& id : params::allParameterIDs())
        {
            if (auto* parameter = apvts.getParameter (id))
                parameter->setValueNotifyingHost (parameter->getDefaultValue());
        }

        for (const auto& [id, value] : values)
        {
            if (auto* parameter = apvts.getParameter (id))
            {
                const float normalised = parameter->convertTo0to1 (value);
                parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
            }
        }
    }

    void PresetManager::loadEntry (int index)
    {
        if (! juce::isPositiveAndBelow (index, static_cast<int> (entries.size())))
            return;

        applyValues (loadValuesForEntry (index));

        currentIndex = index;
        currentName = entries[static_cast<size_t> (index)].name;
        sendChangeMessage();
    }

    void PresetManager::next()
    {
        if (entries.empty())
            return;

        loadEntry ((currentIndex + 1) % static_cast<int> (entries.size()));
    }

    void PresetManager::previous()
    {
        if (entries.empty())
            return;

        loadEntry ((currentIndex - 1 + static_cast<int> (entries.size()))
                   % static_cast<int> (entries.size()));
    }

    bool PresetManager::saveUserPreset (const juce::String& name,
                                        const juce::String& category,
                                        juce::String& errorMessage)
    {
        const auto trimmed = name.trim();

        if (trimmed.isEmpty())
        {
            errorMessage = "Please enter a preset name.";
            return false;
        }

        auto directory = getPresetDirectory();

        if (! directory.createDirectory())
        {
            errorMessage = "Could not create the preset folder:\n" + directory.getFullPathName();
            return false;
        }

        juce::XmlElement xml (presetRootTag);
        xml.setAttribute ("name", trimmed);
        xml.setAttribute ("category", category.isEmpty() ? juce::String ("User") : category);
        xml.setAttribute ("pluginVersion", "1.0.0");

        for (const auto& id : params::allParameterIDs())
            if (auto* raw = apvts.getRawParameterValue (id))
                xml.createNewChildElement ("PARAM")
                   ->setAttribute (id, static_cast<double> (raw->load()));

        auto file = directory.getChildFile (juce::File::createLegalFileName (trimmed) + presetExtension);

        if (! xml.writeTo (file))
        {
            errorMessage = "Could not write the preset file.";
            return false;
        }

        currentName = trimmed;
        refresh();

        for (int i = 0; i < static_cast<int> (entries.size()); ++i)
            if (entries[static_cast<size_t> (i)].file == file)
                currentIndex = i;

        sendChangeMessage();
        return true;
    }

    juce::String PresetManager::favoriteKeyFor (const Entry& entry) const
    {
        return entry.category + "/" + entry.name;
    }

    bool PresetManager::isFavorite (int index) const
    {
        if (! juce::isPositiveAndBelow (index, static_cast<int> (entries.size())))
            return false;

        return favoriteKeys.contains (favoriteKeyFor (entries[static_cast<size_t> (index)]));
    }

    void PresetManager::toggleFavorite (int index)
    {
        if (! juce::isPositiveAndBelow (index, static_cast<int> (entries.size())))
            return;

        const auto key = favoriteKeyFor (entries[static_cast<size_t> (index)]);

        if (favoriteKeys.contains (key))
            favoriteKeys.removeString (key);
        else
            favoriteKeys.add (key);

        saveFavorites();
        sendChangeMessage();
    }

    void PresetManager::loadFavorites()
    {
        favoriteKeys.clear();

        auto directory = getPresetDirectory();

        if (! directory.isDirectory())
            return;

        auto file = directory.getChildFile ("favorites.txt");

        if (file.existsAsFile())
        {
            juce::StringArray lines;
            file.readLines (lines);
            for (const auto& line : lines)
                if (line.isNotEmpty())
                    favoriteKeys.add (line.trim());
        }
    }

    void PresetManager::saveFavorites() const
    {
        auto directory = getPresetDirectory();

        if (! directory.createDirectory())
            return;

        juce::String text;
        for (const auto& key : favoriteKeys)
            text << key << "\n";

        directory.getChildFile ("favorites.txt").replaceWithText (text);
    }
} // namespace velvet
