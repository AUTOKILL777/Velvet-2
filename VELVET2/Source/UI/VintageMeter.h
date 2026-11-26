/*
    VELVET-2 — VintageMeter.h
    A vector-drawn moving-coil VU meter.  The needle is driven by the engine's
    metering ballistics and damped again for smooth mechanical motion.
*/
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Theme.h"

namespace velvet
{
    class VintageMeter : public juce::Component
    {
    public:
        enum class Mode { GainReduction = 0, Output = 1, Input = 2 };

        VintageMeter();

        void setMode (int newMode);
        int getMode() const noexcept { return mode; }

        /** Called from the editor's timer at ~30 Hz. */
        void update (float grDb, float inputDb, float outputDb, bool compressing);

        void paint (juce::Graphics&) override;

    private:
        static float gainReductionNorm (float grDb) noexcept;
        static float levelNorm (float db) noexcept;
        static float valueForMode (int mode, float gr, float in, float out) noexcept;

        int mode = 0;
        float displayGr = 0.0f;
        float displayIn = -60.0f;
        float displayOut = -60.0f;
        float needleAngle = 0.0f;
        bool active = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VintageMeter)
    };
} // namespace velvet
