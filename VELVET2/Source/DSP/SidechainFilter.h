/*
    VELVET-2 — SidechainFilter.h
    Optional 2nd-order sidechain high-pass.  Filters the detector path only, so
    kick/bass energy can be kept out of the compressor without thinning the audio.
*/
#pragma once

#include "Biquad.h"

namespace velvet
{
    class SidechainFilter
    {
    public:
        void prepare (double sampleRate) noexcept
        {
            sr = sampleRate;
            left.prepare();
            right.prepare();
            left.setHighpass (frequency, sr);
            right.setHighpass (frequency, sr);
            reset();
        }

        void reset() noexcept
        {
            left.reset();
            right.reset();
        }

        void setEnabled (bool shouldBeEnabled) noexcept { enabled = shouldBeEnabled; }

        void setFrequency (float hz) noexcept
        {
            const float clamped = clamp (hz, 20.0f, 500.0f);
            if (std::abs (clamped - frequency) > 0.01f)
            {
                frequency = clamped;
                left.setHighpass (frequency, sr);
                right.setHighpass (frequency, sr);
            }
        }

        inline float process (int channel, float x) noexcept
        {
            if (! enabled)
                return x;

            return channel == 0 ? left.process (x) : right.process (x);
        }

    private:
        Biquad left, right;
        double sr = 44100.0;
        float frequency = 90.0f;
        bool enabled = false;
    };
} // namespace velvet
