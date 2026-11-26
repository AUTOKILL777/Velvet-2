/*
    VELVET-2 — Metering.h

    Meter ballistics live here, not in the UI: the needle is driven from the
    same per-sample data as the audio, so what you see is what the engine did.
    Values are published through atomics for the editor to read on a timer.
*/
#pragma once

#include "VelvetMath.h"
#include <atomic>

namespace velvet
{
    class Metering
    {
    public:
        enum class Ballistics { Slow = 0, Medium = 1, Fast = 2 };

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
            setBallistics (ballisticsIndex);
            reset();
        }

        void reset() noexcept
        {
            needleGr = 0.0f;
            peakIn = 0.0f;
            peakOut = 0.0f;
            holdCounter = 0;
            grValue.store (0.0f);
            inValue.store (-100.0f);
            outValue.store (-100.0f);
            activity.store (false);
        }

        void setBallistics (int index) noexcept
        {
            ballisticsIndex = clampInt (index, 0, 2);

            const float attackMs  = ballisticsIndex == 0 ? 22.0f : (ballisticsIndex == 1 ? 12.0f : 5.0f);
            const float releaseMs = ballisticsIndex == 0 ? 420.0f : (ballisticsIndex == 1 ? 260.0f : 120.0f);

            grAttack  = onePoleCoeff (attackMs, static_cast<float> (sampleRate));
            grRelease = onePoleCoeff (releaseMs, static_cast<float> (sampleRate));

            const float peakReleaseMs = ballisticsIndex == 0 ? 900.0f : (ballisticsIndex == 1 ? 600.0f : 350.0f);
            peakDecay = onePoleCoeff (peakReleaseMs, static_cast<float> (sampleRate));
        }

        /** Per-sample update.  grDb is the engine's current gain reduction. */
        inline void process (float inL, float inR, float outL, float outR, float grDb) noexcept
        {
            const float peak = std::max (std::abs (inL), std::abs (inR));
            const float outPeak = std::max (std::abs (outL), std::abs (outR));

            peakIn  = peak > peakIn ? peak : peakIn + (peak - peakIn) * peakDecay;
            peakOut = outPeak > peakOut ? outPeak : peakOut + (outPeak - peakOut) * peakDecay;
            peakIn  = snapToZero (peakIn);
            peakOut = snapToZero (peakOut);

            const float coeff = grDb > needleGr ? grAttack : grRelease;
            needleGr += (grDb - needleGr) * coeff;
            needleGr = clamp (needleGr, 0.0f, 40.0f);

            activityState = needleGr > 0.4f;
        }

        /** Called once per block, after processing. */
        void publish() noexcept
        {
            grValue.store (needleGr);
            inValue.store (gainToDb (peakIn));
            outValue.store (gainToDb (peakOut));
            heldIn.store (gainToDb (peakIn));
            heldOut.store (gainToDb (peakOut));            activity.store (activityState);
        }

        float gainReductionDb() const noexcept { return grValue.load(); }
        float inputLevelDb() const noexcept { return inValue.load(); }
        float outputLevelDb() const noexcept { return outValue.load(); }
        bool isActive() const noexcept { return activity.load(); }

    private:
        std::atomic<float> grValue { 0.0f };
        std::atomic<float> inValue { -100.0f };
        std::atomic<float> outValue { -100.0f };
        std::atomic<float> heldIn { -100.0f };
        std::atomic<float> heldOut { -100.0f };
        std::atomic<bool>  activity { false };
        double sampleRate = 44100.0;
        int ballisticsIndex = 1;
        float needleGr = 0.0f;
        float peakIn = 0.0f;
        float peakOut = 0.0f;
        int holdCounter = 0;
        bool activityState = false;
        float grAttack = 0.01f, grRelease = 0.001f, peakDecay = 0.001f;
    };
} // namespace velvet
