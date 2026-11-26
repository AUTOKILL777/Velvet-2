#include "PresetBar.h"
#include "Theme.h"

namespace velvet
{
    PresetBar::PresetBar (Velvet2AudioProcessor& p)
        : processor (p)
    {
        presetBox.setTextWhenNothingSelected ("No preset");
        presetBox.setTooltip ("Preset browser");
        presetBox.onChange = [this]
        {
            if (updating)
                return;

            const int id = presetBox.getSelectedId();

            if (id > 0)
                processor.presetManager.loadEntry (id - 1);
        };
        addAndMakeVisible (presetBox);

        searchBox.setTextToShowWhenEmpty ("search", theme::charcoal.withAlpha (0.45f));
        searchBox.setFont (theme::tracked (11.0f, 0.02f));
        searchBox.setTooltip ("Filter presets by name");
        searchBox.onTextChange = [this] { rebuildList(); };
        addAndMakeVisible (searchBox);

        previousButton.setTooltip ("Previous preset");
        previousButton.onClick = [this] { processor.presetManager.previous(); };
        addAndMakeVisible (previousButton);

        nextButton.setTooltip ("Next preset");
        nextButton.onClick = [this] { processor.presetManager.next(); };
        addAndMakeVisible (nextButton);

        saveButton.setTooltip ("Save the current settings as a user preset");
        saveButton.onClick = [this] { showSaveDialog(); };
        addAndMakeVisible (saveButton);

        favoriteButton.setTooltip ("Add or remove this preset from favourites");
        favoriteButton.onClick = [this]
        {
            processor.presetManager.toggleFavorite (processor.presetManager.getCurrentIndex());
        };
        addAndMakeVisible (favoriteButton);

        processor.presetManager.addChangeListener (this);
        rebuildList();
    }

    PresetBar::~PresetBar()
    {
        processor.presetManager.removeChangeListener (this);
    }

    void PresetBar::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        rebuildList();
    }

    void PresetBar::rebuildList()
    {
        updating = true;

        presetBox.clear (juce::dontSendNotification);

        const auto& entries = processor.presetManager.getEntries();
        const auto filter = searchBox.getText().trim();

        if (filter.isEmpty())
        {
            bool favoritesHeadingAdded = false;

            for (int i = 0; i < static_cast<int> (entries.size()); ++i)
            {
                if (! processor.presetManager.isFavorite (i))
                    continue;

                if (! favoritesHeadingAdded)
                {
                    presetBox.addSectionHeading ("FAVOURITES");
                    favoritesHeadingAdded = true;
                }

                presetBox.addItem (entries[static_cast<size_t> (i)].name, i + 1);
            }

            for (const auto& category : presets::factoryCategories())
            {
                bool headingAdded = false;

                for (int i = 0; i < static_cast<int> (entries.size()); ++i)
                {
                    const auto& entry = entries[static_cast<size_t> (i)];

                    if (entry.category != category)
                        continue;

                    if (! headingAdded)
                    {
                        presetBox.addSectionHeading (category.toUpperCase());
                        headingAdded = true;
                    }

                    presetBox.addItem (entry.name, i + 1);
                }
            }

            // Any user categories that are not part of the factory list.
            juce::StringArray extraCategories;

            for (const auto& entry : entries)
                if (! entry.isFactory && ! presets::factoryCategories().contains (entry.category)
                    && ! extraCategories.contains (entry.category))
                    extraCategories.add (entry.category);

            for (const auto& category : extraCategories)
            {
                presetBox.addSectionHeading (category.toUpperCase());

                for (int i = 0; i < static_cast<int> (entries.size()); ++i)
                    if (entries[static_cast<size_t> (i)].category == category)
                        presetBox.addItem (entries[static_cast<size_t> (i)].name, i + 1);
            }
        }
        else
        {
            juce::StringArray seen;

            for (int i = 0; i < static_cast<int> (entries.size()); ++i)
            {
                const auto& entry = entries[static_cast<size_t> (i)];

                if (! entry.name.containsIgnoreCase (filter))
                    continue;

                if (! seen.contains (entry.name))
                {
                    seen.add (entry.name);
                    presetBox.addItem (entry.name, i + 1);
                }
            }

            if (seen.isEmpty())
            {
                presetBox.addItem ("No matches", 0);
                presetBox.setSelectedId (0, juce::dontSendNotification);
            }
        }

        const int currentId = processor.presetManager.getCurrentIndex() + 1;

        if (presetBox.indexOfItemId (currentId) >= 0)
            presetBox.setSelectedId (currentId, juce::dontSendNotification);

        const bool isFavourite = processor.presetManager.isFavorite (
            processor.presetManager.getCurrentIndex());
        favoriteButton.setToggleState (isFavourite, juce::dontSendNotification);

        updating = false;
    }

    void PresetBar::showSaveDialog()
    {
        auto* window = new juce::AlertWindow ("Save Preset",
                                              "Save the current settings as a user preset.",
                                              juce::MessageBoxIconType::NoIcon,
                                              this);

        window->addTextEditor ("name", processor.presetManager.getCurrentName());
        window->getTextEditor ("name")->setSelectAllWhenFocused (true);

        juce::StringArray categories = presets::factoryCategories();
        categories.add ("User");
        window->addComboBox ("category", categories, "Category");
        window->getComboBoxComponent ("category")->setSelectedId (1);

        window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

        juce::Component::SafePointer<PresetBar> safeThis (this);

        window->enterModalState (true,
                                 juce::ModalCallbackFunction::create ([safeThis, window] (int result)
                                 {
                                     if (result != 1 || safeThis == nullptr)
                                         return;

                                     auto name = window->getTextEditorContents ("name");
                                     juce::String category = "User";

                                     if (auto* combo = window->getComboBoxComponent ("category"))
                                         category = combo->getText();

                                     juce::String error;

                                     if (! safeThis->processor.presetManager.saveUserPreset (name, category, error))
                                         juce::AlertWindow::showMessageBoxAsync (
                                             juce::MessageBoxIconType::WarningIcon,
                                             "Save Preset", error);
                                 }),
                                 true);
    }

    void PresetBar::paint (juce::Graphics& g)
    {
        // Slim recessed strip behind the browser controls.
        auto bounds = getLocalBounds().toFloat().expanded (2.0f, 1.0f);
        g.setColour (theme::charcoal.withAlpha (0.06f));
        g.fillRoundedRectangle (bounds, 5.0f);
    }

    void PresetBar::resized()
    {
        auto area = getLocalBounds();

        previousButton.setBounds (area.removeFromLeft (24));
        area.removeFromLeft (2);
        presetBox.setBounds (area.removeFromLeft (132));
        area.removeFromLeft (2);
        nextButton.setBounds (area.removeFromLeft (24));
        area.removeFromLeft (4);

        saveButton.setBounds (area.removeFromRight (44));
        area.removeFromRight (4);
        favoriteButton.setBounds (area.removeFromRight (30));
        area.removeFromRight (4);

        searchBox.setBounds (area.reduced (0, 3));
    }
} // namespace velvet
