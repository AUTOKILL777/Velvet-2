/*
    VELVET-2 — TransformerModel.h

    Transformer-inspired colouration: the low band (below ~160 Hz) is saturated
    on its own, which gives the density and gentle transient rounding associated
    with iron, while the high band stays clean so the top end never gets gritty.
*/
#pragma once

#include "Biquad.h"
#include "VelvetMath.h"

namespace velvet
{
    class TransformerModel
    {
    public:
        void prepare (double sampleRate) noexcept
        {
            lowSplit.setCutoff (160.0f, sampleRate);
            highSmooth[0].setTime (0.4f, sampleRate);
            highSmooth[1].setTime (0.4f, sampleRate);
            reset();
        }

        void reset() noexcept
        {
            lowSplit.reset();
            highSmooth[0].reset();
            highSmooth[1].reset();
        }

        void setAmount (float amount01) noexcept
        {
            amount = clamp (amount01, 0.0f, 1.0f);
            drive = 1.0f + 2.5f * amount;

            const float t = fastTanh (drive);
            normalise = 1.0f / (drive / std::max (t, 1.0e-6f));
        }

        inline float process (float x, int channel) noexcept
        {
            if (amount <= 0.0001f)
                return x;

            const float low  = lowSplit.process (x);
            const float high = x - low;

            // Slightly round the leading edge of the top end (transformer leakage
            // inductance), then saturate the low band where the iron lives.
            const float highSmoothed = highSmooth[channel & 1].process (high);
            const float highRounded = lerp (highSmoothed, high, 0.85f);

            const float lowSat = fastTanh (low * drive) * normalise;
            const float highOut = highRounded * (1.0f - 0.04f * amount);

            return lerp (x, lowSat + highOut, amount);
        }

    private:
        OnePoleLowpass lowSplit;
        OnePoleSmoother highSmooth[2];
        float amount = 0.0f;
        float drive = 1.0f;
        float normalise = 1.0f;
    };
} // namespace velvet
