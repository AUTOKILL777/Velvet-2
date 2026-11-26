/*
    VELVET-2 — OutputStage.h
    Gentle output-stage saturation: never hard clips, and at low Color settings
    it is essentially transparent.
*/
#pragma once

#include "VelvetMath.h"

namespace velvet
{
    class OutputStage
    {
    public:
        void reset() noexcept {}

        void setAmount (float amount01) noexcept
        {
            amount = clamp (amount01, 0.0f, 1.0f);
            drive = 1.0f + 2.0f * amount;
            normalise = 1.0f / std::max (fastTanh (drive), 1.0e-6f);
        }

        inline float process (float x) noexcept
        {
            if (amount <= 0.0001f)
                return x;

            const float y = fastTanh (x * drive) * normalise;
            return lerp (x, y, amount);
        }

    private:
        float amount = 0.0f;
        float drive = 1.0f;
        float normalise = 1.0f;
    };
} // namespace velvet
