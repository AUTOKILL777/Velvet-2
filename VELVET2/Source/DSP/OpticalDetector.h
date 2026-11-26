/*
    VELVET-2 — OpticalDetector.h

    A behavioural model of the photoresistor cell in a classic optical leveling
    amplifier.  It is deliberately NOT a plain attack/release envelope follower:

      * attack is progressive — the lamp brightens quickly but the cell's
        resistance keeps falling as the lamp heats, so strong drive compresses
        faster than gentle drive;
      * release is multi-stage — a fast initial recovery followed by a slower
        body recovery and a long tail that only appears after sustained
        compression;
      * a "charge" state remembers how hard and how long the element has been
        illuminated, which lengthens recovery after heavy passages.

    All coefficients are recalculated once per block; per-sample work is a
    handful of multiplies and adds.
*/
#pragma once

#include "VelvetMath.h"
#include <array>

namespace velvet
{
    class OpticalDetector
    {
    public:
        struct Settings
        {
            float opticalResponse01   = 0.5f;   // 0 = slow/soft, 1 = fast/firm
            float releaseCharacter01  = 0.5f;   // 0 = short/tight, 1 = long/smooth
            float stereoLink01        = 1.0f;
            bool  limitMode           = false;
        };

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

            chargeUp   = onePoleCoeff (220.0f,  static_cast<float> (sampleRate));
            chargeDown = onePoleCoeff (2200.0f, static_cast<float> (sampleRate));
            smoothCoef = onePoleCoeff (0.8f,    static_cast<float> (sampleRate));

            reset();
        }

        void reset() noexcept
        {
            for (auto& c : ch)
                c = ChannelState {};
        }

        /** Recomputes the time constants for the current control settings. */
        void setSettings (const Settings& s) noexcept
        {
            settings = s;

            const float resp = clamp (s.opticalResponse01, 0.0f, 1.0f);
            const float rel  = clamp (s.releaseCharacter01, 0.0f, 1.0f);

            // The hardware claims a near-instant attack, limited only by the
            // photoconductive cell; in practice this is around 10 ms, with a
            // slightly firmer edge in Limit mode.
            const float attackMs = lerp (22.0f, 2.5f, resp) * (s.limitMode ? 0.8f : 1.0f);

            // Body release: the manual specifies about 60 ms for 50% recovery.
            // A one-pole time constant of ~85 ms gives a 60 ms half-release.
            const float releaseMs = lerp (105.0f, 40.0f, resp)
                                  * lerp (0.75f, 1.6f, rel)
                                  * (s.limitMode ? 1.2f : 1.0f);

            attackCoef    = onePoleCoeff (attackMs, static_cast<float> (sampleRate));
            releaseCoef   = onePoleCoeff (releaseMs, static_cast<float> (sampleRate));

            // Long tail: the full release continues gradually over 1..15 s,
            // longer after heavy or sustained reduction.
            tailCoef      = onePoleCoeff (releaseMs * 9.0f * lerp (0.75f, 1.25f, rel),
                                          static_cast<float> (sampleRate));
            // The body release must dominate the first ~60 ms; the long tail
            // keeps a residual hold afterwards for natural program dependence.
            tailWeight    = lerp (0.18f, 0.38f, rel);

            // Optical gain reduction is applied in dB; this is the final
            // de-zipper stage after all nonlinear ballistics.
            smoothCoef = onePoleCoeff (0.8f, static_cast<float> (sampleRate));
        }

        /** Target gain reduction (dB, positive) -> smoothed gain reduction (dB). */
        inline float process (int channel, float targetGrDb) noexcept
        {
            auto& s = ch[channel];

            const float target = clamp (targetGrDb, 0.0f, 40.0f);
            float diff = target - s.fast;

            if (diff > 0.0f)
            {
                // Progressive attack: the further the cell is from equilibrium,
                // the faster it moves.  Capped well below 1 so the onset stays
                // smooth and transients are never sliced off.
                float c = attackCoef * (1.0f + 0.5f * clamp (diff * 0.12f, 0.0f, 1.6f));
                if (c > 0.9f) c = 0.9f;
                s.fast += diff * c;

                // The tail charges more slowly, so it does not dominate attack.
                s.tail += (s.fast - s.tail) * (c * 0.4f);
            }
            else
            {
                // Multi-stage release.  Charge lengthens the body recovery;
                // the tail always recovers more slowly, giving the characteristic
                // fast-then-slow curve after a loud phrase.
                // Charge lengthens recovery substantially: a sustained loud
                // phrase releases several times more slowly than a short peak.
                float rc = releaseCoef * (1.0f + 3.5f * s.charge);
                if (rc > 0.9f) rc = 0.9f;
                s.fast += diff * rc;

                // Slower than the body stage, and slower still after sustained
                // reduction (charge), producing the fast-then-slow recovery.
                float tc = tailCoef * (0.28f + 0.55f * s.charge);
                if (tc > 0.5f) tc = 0.5f;
                s.tail += (s.fast - s.tail) * tc;
            }

            s.fast = clamp (s.fast, 0.0f, 40.0f);
            s.tail = clamp (s.tail, 0.0f, 40.0f);

            // Charge memory: tracks sustained illumination (roughly 1.0 at 8 dB GR).
            const float chargeTarget = clamp (s.fast * 0.125f, 0.0f, 1.0f);
            s.charge += (chargeTarget - s.charge) * (chargeTarget > s.charge ? chargeUp : chargeDown);
            s.charge = clamp (s.charge, 0.0f, 1.0f);

            // Blend the slow tail in only while it holds more reduction than the
            // fast stage (i.e. during recovery), never during attack.
            float gr = s.fast;
            if (s.tail > s.fast)
            {
                const float weight = clamp (tailWeight * (0.5f + 0.9f * s.charge), 0.0f, 0.85f);
                gr += (s.tail - s.fast) * weight;
            }

            s.smoothed += (gr - s.smoothed) * smoothCoef;
            return s.smoothed;
        }

        float getCharge (int channel) const noexcept { return ch[channel].charge; }
        float getGainReductionDb (int channel) const noexcept { return ch[channel].smoothed; }

    private:
        struct ChannelState
        {
            float fast = 0.0f;
            float tail = 0.0f;
            float charge = 0.0f;
            float smoothed = 0.0f;
        };

        std::array<ChannelState, 2> ch {};
        Settings settings {};
        double sampleRate = 44100.0;

        float attackCoef  = 0.01f;
        float releaseCoef = 0.001f;
        float tailCoef    = 0.0002f;
        float tailWeight  = 0.4f;
        float chargeUp    = 0.01f;
        float chargeDown  = 0.001f;
        float smoothCoef  = 0.02f;
    };
} // namespace velvet
