/*
    VELVET-2 — TubeModel.h

    Asymmetric soft saturation.  A small bias term generates even-order
    harmonics (the "thickness"), while tanh provides the gentle odd-order
    rounding.  The stage is gain-normalised so that increasing Color adds
    density rather than level.
*/
#pragma once

#include "Biquad.h"
#include "VelvetMath.h"

namespace velvet
{
    class TubeModel
    {
    public:
        void prepare (double sampleRate) noexcept
        {
            // Blocks DC produced by the asymmetric transfer function.
            dcBlocker.setFirstOrderHighpass (12.0f, sampleRate);
            reset();
        }

        void reset() noexcept
        {
            dcBlocker.reset();
        }

        /** amount01: 0 = bypass, 1 = fully saturated.
            drive01:  extra push into the nonlinearity. */
        void setAmount (float amount01, float drive01) noexcept
        {
            amount = clamp (amount01, 0.0f, 1.0f);
            drive  = 1.0f + 4.0f * clamp (drive01, 0.0f, 1.0f);
            bias   = 0.08f + 0.20f * amount;

            // Normalise so small-signal gain stays at unity.
            const float t = fastTanh (bias);
            normalise = 1.0f / (drive * (1.0f - t * t) + 1.0e-6f);
            dcOffset  = t;
        }

        inline float process (float x) noexcept
        {
            if (amount <= 0.0001f)
                return x;

            const float driven = x * drive + bias;
            float y = (fastTanh (driven) - dcOffset) * normalise;
            y = dcBlocker.process (y);

            // Constant-power crossfade keeps bypass and saturated levels close.
            return lerp (x, y, amount);
        }

    private:
        Biquad dcBlocker;
        float amount = 0.0f;
        float drive = 1.0f;
        float bias = 0.1f;
        float normalise = 1.0f;
        float dcOffset = 0.0f;
    };
} // namespace velvet
