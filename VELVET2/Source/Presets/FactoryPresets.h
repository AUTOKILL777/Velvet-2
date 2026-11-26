/*
    VELVET-2 — FactoryPresets.h
    The factory bank.  Values are the real parameter ranges (percent, dB, choice index).
*/
#pragma once

#include "../Parameters.h"
#include <vector>

namespace velvet::presets
{
    struct FactoryPreset
    {
        juce::String name;
        juce::String category;
        std::vector<std::pair<juce::String, float>> values;
    };

    const std::vector<FactoryPreset>& factoryPresets();

    /** Ordered category list used by the browser. */
    const juce::StringArray& factoryCategories();
} // namespace velvet::presets
