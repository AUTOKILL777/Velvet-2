/*
    VELVET-2 — LevelDetector.h
    Sidechain energy detector: a hybrid of a fast peak follower and a short-time
    RMS follower.  The optical cell in the original hardware responds to average
    lamp energy but is still sensitive to the leading edge of a transient, so a
    blend of the two is the most musical starting point.
*/
#pragma once

#include "VelvetMath.h"
#include <array>

namespace velvet
{
    class LevelDetector
    {
    public:
        enum class Mode { Peak = 0, Rms = 1, Hybrid = 2 };

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

            // Peak follower: very fast to react, ~120 ms fall.
            peakFall = std::exp (-1.0f / (0.12f * static_cast<float> (sampleRate)));
            // RMS follower: 10 ms integration window (attack and release symmetric).
            rmsCoeff = onePoleCoeff (10.0f, static_cast<float> (sampleRate));
            // A short "transient" window adds leading-edge sensitivity.
            fastCoeff = onePoleCoeff (1.5f, static_cast<float> (sampleRate));

            reset();
        }

        void reset() noexcept
        {
            for (auto& c : state)
            {
                c.peak = 0.0f;
                c.rms = 0.0f;
                c.fast = 0.0f;
            }
        }

        void setMode (Mode m) noexcept { mode = m; }

        inline float process (int channel, float x) noexcept
        {
            auto& s = state[channel];

            const float rectified = std::abs (x);

            s.peak = rectified > s.peak ? rectified : s.peak * peakFall;
            s.peak = snapToZero (s.peak);

            const float sq = x * x;
            s.rms += (sq - s.rms) * rmsCoeff;
            s.fast += (sq - s.fast) * fastCoeff;
            s.rms  = snapToZero (s.rms);
            s.fast = snapToZero (s.fast);

            const float rmsLevel = std::sqrt (std::max (s.rms, 0.0f));

            switch (mode)
            {
                case Mode::Peak:   return s.peak;
                case Mode::Rms:    return rmsLevel;
                default:
                {
                    // Peak-sensitive RMS: mostly average energy with a transient edge.
                    const float transient = std::sqrt (std::max (s.fast, 0.0f));
                    return 0.55f * rmsLevel + 0.30f * s.peak + 0.15f * transient;
                }
            }
        }

    private:
        struct ChannelState { float peak = 0.0f, rms = 0.0f, fast = 0.0f; };

        std::array<ChannelState, 2> state {};
        double sampleRate = 44100.0;
        Mode mode = Mode::Hybrid;
        float peakFall = 0.99f;
        float rmsCoeff = 0.001f;
        float fastCoeff = 0.01f;
    };
} // namespace velvet
