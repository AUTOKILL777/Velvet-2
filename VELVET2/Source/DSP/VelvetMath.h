/*
    VELVET-2 — Optical Leveling Amplifier
    VelvetMath.h — small, allocation-free DSP helpers.

    Everything here is header-only plain C++17 so that the audio engine can be
    compiled and unit-tested without JUCE.
*/
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace velvet
{
    constexpr float kPi = 3.14159265358979323846f;

    inline float clamp (float v, float lo, float hi) noexcept
    {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    inline int clampInt (int v, int lo, int hi) noexcept
    {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    inline float lerp (float a, float b, float t) noexcept
    {
        return a + (b - a) * t;
    }

    /** Maps 0..1 to an exponential range — used for frequency/time controls. */
    inline float expMap (float t, float lo, float hi) noexcept
    {
        return lo * std::pow (hi / lo, clamp (t, 0.0f, 1.0f));
    }

    inline float dbToGain (float db) noexcept
    {
        return std::pow (10.0f, db * 0.05f);
    }

    inline float gainToDb (float gain) noexcept
    {
        return 20.0f * std::log10 (std::max (gain, 1.0e-12f));
    }

    /** Replaces NaN/Inf with zero.  Called on every output sample. */
    inline float sanitise (float v) noexcept
    {
        return std::isfinite (v) ? v : 0.0f;
    }

    /** One-pole smoothing coefficient for a time constant given in milliseconds. */
    inline float onePoleCoeff (float timeMs, float sampleRate) noexcept
    {
        if (timeMs <= 0.0f || sampleRate <= 0.0f)
            return 1.0f;

        return 1.0f - std::exp (-1.0f / (timeMs * 0.001f * sampleRate));
    }

    /** Flushes denormal-sized values to zero without changing audible signals. */
    inline float snapToZero (float v) noexcept
    {
        return std::abs (v) < 1.0e-20f ? 0.0f : v;
    }

    /** Fast tanh approximation is deliberately not used: accuracy beats a few cycles
        here, and std::tanh is vectorised well by modern compilers. */
    inline float softClip (float x) noexcept
    {
        return std::tanh (x);
    }

    /** Fast tanh approximation, accurate to < 1e-5 for |x| < 4 and clamped to
        saturation beyond that.  Used in the per-sample colouration stages where
        the libm call would dominate the CPU budget. */
    inline float fastTanh (float x) noexcept
    {
        const float x2 = x * x;
        const float num = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
        const float den = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + 28.0f * x2));
        return clamp (num / den, -1.0f, 1.0f);
    }

    /** Deterministic, allocation-free noise source (xorshift32). */
    class NoiseSource
    {
    public:
        explicit NoiseSource (std::uint32_t seed = 0x9E3779B9u) noexcept { setSeed (seed); }

        void setSeed (std::uint32_t seed) noexcept
        {
            state = seed == 0 ? 0x9E3779B9u : seed;
        }

        /** Uniform white noise in [-1, 1). */
        float next() noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            // 24-bit mantissa, mapped to [-1, 1)
            return static_cast<float> (static_cast<std::int32_t> (state)) * (1.0f / 2147483648.0f);
        }

    private:
        std::uint32_t state = 0x9E3779B9u;
    };
} // namespace velvet
