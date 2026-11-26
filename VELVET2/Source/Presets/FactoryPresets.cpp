#include "FactoryPresets.h"

namespace velvet::presets
{
    using P = std::vector<std::pair<juce::String, float>>;

    const std::vector<FactoryPreset>& factoryPresets()
    {
        // Helper-free entries keep the bank readable: every preset starts from the
        // plugin defaults and overrides only what matters for the sound.
        static const std::vector<FactoryPreset> bank {
            // ------------------------------------------------------------ VOCALS
            { "Gentle Vocal Leveling", "Vocals", P {
                { params::peakReduction, 44 }, { params::gain, 3 }, { params::input, 0 },
                { params::output, 0 }, { params::mix, 100 }, { params::analog, 1 },
                { params::color, 22 }, { params::scHpfEnabled, 1 }, { params::scHpfFreq, 100 },
                { params::opticalResponse, 55 }, { params::releaseCharacter, 62 },
                { params::stereoLink, 100 }, { params::tubeDrive, 28 }, { params::transformer, 22 } } },

            { "Modern Lead Vocal", "Vocals", P {
                { params::peakReduction, 44 }, { params::gain, 7 }, { params::input, 3 },
                { params::output, -3 }, { params::mix, 100 }, { params::analog, 1 },
                { params::color, 34 }, { params::scHpfEnabled, 1 }, { params::scHpfFreq, 140 },
                { params::opticalResponse, 65 }, { params::releaseCharacter, 55 },
                { params::tubeDrive, 38 }, { params::transformer, 28 } } },

            { "Intimate Vocal", "Vocals", P {
                { params::peakReduction, 44 }, { params::gain, 5 }, { params::input, 0 },
                { params::output, -1 }, { params::mix, 100 }, { params::analog, 1 },
                { params::color, 40 }, { params::scHpfEnabled, 1 }, { params::scHpfFreq, 120 },
                { params::opticalResponse, 62 }, { params::releaseCharacter, 68 },
                { params::tubeDrive, 45 }, { params::transformer, 35 } } },

            { "Airy Vocal", "Vocals", P {
                { params::peakReduction, 32 }, { params::gain, 2 }, { params::mix, 82 },
                { params::analog, 1 }, { params::color, 16 }, { params::scHpfEnabled, 1 },
                { params::scHpfFreq, 170 }, { params::opticalResponse, 60 },
                { params::releaseCharacter, 55 }, { params::transformer, 15 } } },

            { "Aggressive Vocal", "Vocals", P {
                { params::peakReduction, 52 }, { params::gain, 10 }, { params::input, 4 },
                { params::output, -4 }, { params::analog, 1 }, { params::color, 46 },
                { params::scHpfEnabled, 1 }, { params::scHpfFreq, 120 },
                { params::opticalResponse, 72 }, { params::releaseCharacter, 45 },
                { params::tubeDrive, 52 }, { params::transformer, 40 } } },

            { "Rap Vocal Control", "Vocals", P {
                { params::peakReduction, 34 }, { params::gain, 8 }, { params::mode, 1 },
                { params::input, 2 }, { params::output, -3 }, { params::analog, 1 },
                { params::color, 32 }, { params::scHpfEnabled, 1 }, { params::scHpfFreq, 110 },
                { params::opticalResponse, 68 }, { params::releaseCharacter, 50 },
                { params::knee, 6 }, { params::tubeDrive, 34 } } },

            { "Smooth Pop Vocal", "Vocals", P {
                { params::peakReduction, 44 }, { params::gain, 4 }, { params::mix, 100 },
                { params::analog, 1 }, { params::color, 26 }, { params::scHpfEnabled, 1 },
                { params::scHpfFreq, 135 }, { params::opticalResponse, 58 },
                { params::releaseCharacter, 64 }, { params::transformer, 24 } } },

            { "Vocal Bus Glue", "Vocals", P {
                { params::peakReduction, 33 }, { params::gain, 2 }, { params::mix, 100 },
                { params::analog, 1 }, { params::color, 18 }, { params::scHpfEnabled, 1 },
                { params::scHpfFreq, 80 }, { params::opticalResponse, 42 },
                { params::releaseCharacter, 74 }, { params::knee, 10 },
                { params::stereoLink, 100 }, { params::transformer, 18 } } },

            // -------------------------------------------------------------- BASS
            { "Smooth Bass", "Bass", P {
                { params::peakReduction, 30 }, { params::gain, 5 }, { params::analog, 1 },
                { params::color, 32 }, { params::scHpfEnabled, 0 }, { params::opticalResponse, 40 },
                { params::releaseCharacter, 58 }, { params::tubeDrive, 36 }, { params::transformer, 42 } } },

            { "Finger Bass", "Bass", P {
                { params::peakReduction, 23 }, { params::gain, 5 }, { params::input, 2 },
                { params::color, 38 }, { params::analog, 1 }, { params::scHpfEnabled, 1 },
                { params::scHpfFreq, 45 }, { params::opticalResponse, 45 },
                { params::releaseCharacter, 52 }, { params::transformer, 45 }, { params::tubeDrive, 40 } } },

            { "Synth Bass Leveling", "Bass", P {
                { params::peakReduction, 36 }, { params::gain, 7 }, { params::analog, 1 },
                { params::color, 28 }, { params::scHpfEnabled, 1 }, { params::scHpfFreq, 35 },
                { params::opticalResponse, 55 }, { params::releaseCharacter, 48 },
                { params::transformer, 32 } } },

            { "Thick Bass", "Bass", P {
                { params::peakReduction, 30 }, { params::gain, 6 }, { params::analog, 1 },
                { params::color, 62 }, { params::tubeDrive, 58 }, { params::transformer, 60 },
                { params::headroom, 0 }, { params::opticalResponse, 38 },
                { params::releaseCharacter, 60 }, { params::scHpfEnabled, 0 } } },

            { "Sub Control", "Bass", P {
                { params::peakReduction, 29 }, { params::gain, 8 }, { params::mode, 1 },
                { params::output, -2 }, { params::analog, 1 }, { params::color, 26 },
                { params::scHpfEnabled, 0 }, { params::opticalResponse, 48 },
                { params::releaseCharacter, 72 }, { params::knee, 6 } } },

            // ------------------------------------------------------- INSTRUMENTS
            { "Electric Guitar Leveling", "Instruments", P {
                { params::peakReduction, 46 }, { params::gain, 4 }, { params::analog, 1 },
                { params::color, 42 }, { params::opticalResponse, 62 },
                { params::releaseCharacter, 52 }, { params::tubeDrive, 48 },
                { params::transformer, 38 }, { params::scHpfEnabled, 0 } } },

            { "Acoustic Guitar", "Instruments", P {
                { params::peakReduction, 40 }, { params::gain, 3 }, { params::analog, 1 },
                { params::color, 18 }, { params::scHpfEnabled, 1 }, { params::scHpfFreq, 110 },
                { params::opticalResponse, 58 }, { params::releaseCharacter, 60 },
                { params::transformer, 16 } } },

            { "Piano Leveling", "Instruments", P {
                { params::peakReduction, 46 }, { params::gain, 3 }, { params::analog, 1 },
                { params::color, 22 }, { params::opticalResponse, 56 },
                { params::releaseCharacter, 66 }, { params::knee, 10 },
                { params::transformer, 20 }, { params::scHpfEnabled, 0 } } },

            { "Warm Keys", "Instruments", P {
                { params::peakReduction, 40 }, { params::gain, 3 }, { params::analog, 1 },
                { params::color, 48 }, { params::tubeDrive, 48 }, { params::transformer, 30 },
                { params::opticalResponse, 50 }, { params::releaseCharacter, 62 },
                { params::scHpfEnabled, 1 }, { params::scHpfFreq, 60 } } },

            { "Pad Glue", "Instruments", P {
                { params::peakReduction, 34 }, { params::gain, 2 }, { params::analog, 1 },
                { params::color, 16 }, { params::opticalResponse, 38 },
                { params::releaseCharacter, 78 }, { params::knee, 12 },
                { params::scHpfEnabled, 1 }, { params::scHpfFreq, 70 } } },

            { "String Leveling", "Instruments", P {
                { params::peakReduction, 40 }, { params::gain, 2 }, { params::analog, 1 },
                { params::color, 20 }, { params::opticalResponse, 46 },
                { params::releaseCharacter, 72 }, { params::knee, 11 },
                { params::scHpfEnabled, 1 }, { params::scHpfFreq, 90 } } },

            // --------------------------------------------------------------- BUS
            { "Gentle Bus Glue", "Bus", P {
                { params::peakReduction, 38 }, { params::gain, 1 }, { params::analog, 1 },
                { params::color, 14 }, { params::opticalResponse, 44 },
                { params::releaseCharacter, 72 }, { params::knee, 12 },
                { params::scHpfEnabled, 1 }, { params::scHpfFreq, 60 } } },

            { "Mix Bus Leveling", "Bus", P {
                { params::peakReduction, 47 }, { params::gain, 2 }, { params::analog, 1 },
                { params::color, 17 }, { params::opticalResponse, 50 },
                { params::releaseCharacter, 68 }, { params::knee, 10 },
                { params::stereoLink, 100 }, { params::scHpfEnabled, 1 }, { params::scHpfFreq, 40 } } },

            { "Parallel Compression", "Bus", P {
                { params::peakReduction, 74 }, { params::gain, 13 }, { params::mix, 55 },
                { params::input, 3 }, { params::output, -2 }, { params::analog, 1 },
                { params::color, 38 }, { params::scHpfEnabled, 1 }, { params::scHpfFreq, 95 },
                { params::opticalResponse, 60 }, { params::releaseCharacter, 58 } } },

            { "Drum Room", "Bus", P {
                { params::peakReduction, 76 }, { params::gain, 8 }, { params::mix, 68 },
                { params::analog, 1 }, { params::color, 32 }, { params::scHpfEnabled, 1 },
                { params::scHpfFreq, 180 }, { params::opticalResponse, 78 },
                { params::releaseCharacter, 34 }, { params::knee, 8 } } },

            { "Slow Bus Compression", "Bus", P {
                { params::peakReduction, 47 }, { params::gain, 3 }, { params::analog, 1 },
                { params::color, 20 }, { params::opticalResponse, 18 },
                { params::releaseCharacter, 92 }, { params::knee, 12 },
                { params::scHpfEnabled, 1 }, { params::scHpfFreq, 50 } } }
        };

        return bank;
    }

    const juce::StringArray& factoryCategories()
    {
        static const juce::StringArray categories { "Vocals", "Bass", "Instruments", "Bus" };
        return categories;
    }
} // namespace velvet::presets
