/*
    VELVET-2 — Biquad.h
    Minimal direct-form-I biquad used for the sidechain high-pass filter.
    Coefficients are recalculated on the message thread / in prepare(), never
    per sample inside the audio callback.
*/
#pragma once

#include "VelvetMath.h"

namespace velvet
{
    class Biquad
    {
    public:
        void prepare() noexcept
        {
            reset();
        }

        void reset() noexcept
        {
            z1 = z2 = 0.0f;
        }

        /** 2nd-order Butterworth high-pass, Q = 0.7071. */
        void setHighpass (float frequencyHz, double sampleRate) noexcept
        {
            const float sr = static_cast<float> (sampleRate);
            const float f  = clamp (frequencyHz, 10.0f, sr * 0.45f);
            const float w0 = 2.0f * kPi * f / sr;
            const float cosw = std::cos (w0);
            const float sinw = std::sin (w0);
            const float alpha = sinw / (2.0f * 0.70710678f);

            const float b0n = (1.0f + cosw) * 0.5f;
            const float b1n = -(1.0f + cosw);
            const float b2n = (1.0f + cosw) * 0.5f;
            const float a0  = 1.0f + alpha;
            const float a1  = -2.0f * cosw;
            const float a2  = 1.0f - alpha;

            b0 = b0n / a0;
            b1 = b1n / a0;
            b2 = b2n / a0;
            a1n = a1 / a0;
            a2n = a2 / a0;
        }

        /** 1st-order high-pass (used as a gentle DC blocker). */
        void setFirstOrderHighpass (float frequencyHz, double sampleRate) noexcept
        {
            const float sr = static_cast<float> (sampleRate);
            const float rc = 1.0f / (2.0f * kPi * clamp (frequencyHz, 1.0f, sr * 0.45f));
            const float alpha = rc / (rc + 1.0f / sr);

            b0 = (1.0f + alpha) * 0.5f;
            b1 = -(1.0f + alpha) * 0.5f;
            b2 = 0.0f;
            a1n = -alpha;
            a2n = 0.0f;
        }

        inline float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1n * y + z2;
            z2 = b2 * x - a2n * y;
            z1 = snapToZero (z1);
            z2 = snapToZero (z2);
            return y;
        }

    private:
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1n = 0.0f, a2n = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;
    };

    /** One-pole low-pass, used by the transformer low-band split. */
    class OnePoleLowpass
    {
    public:
        void reset() noexcept { state = 0.0f; }

        void setCutoff (float frequencyHz, double sampleRate) noexcept
        {
            const float sr = static_cast<float> (sampleRate);
            const float f  = clamp (frequencyHz, 1.0f, sr * 0.49f);
            coeff = 1.0f - std::exp (-2.0f * kPi * f / sr);
        }

        inline float process (float x) noexcept
        {
            state += coeff * (x - state);
            state = snapToZero (state);
            return state;
        }

    private:
        float coeff = 1.0f;
        float state = 0.0f;
    };

    /** One-pole low-pass for high-frequency smoothing. */
    class OnePoleSmoother
    {
    public:
        void reset (float value = 0.0f) noexcept { state = value; }

        void setTime (float timeMs, double sampleRate) noexcept
        {
            coeff = onePoleCoeff (timeMs, static_cast<float> (sampleRate));
        }

        inline float process (float x) noexcept
        {
            state += coeff * (x - state);
            state = snapToZero (state);
            return state;
        }

        float getCurrent() const noexcept { return state; }
        void  setCurrent (float v) noexcept { state = v; }

    private:
        float coeff = 1.0f;
        float state = 0.0f;
    };
} // namespace velvet
