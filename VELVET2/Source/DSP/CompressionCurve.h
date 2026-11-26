/*
    VELVET-2 — CompressionCurve.h
    The static gain-reduction law, modelled on the published behaviour of a
    classic optical leveling amplifier:

      * peak reduction moves the breakaway point and the depth of attenuation;
      * above the breakaway point the curve compresses over roughly the first
        10 dB of input rise;
      * after that the slope flattens into limiting (the hardware's combined
        compressor/limiter response), with up to 40 dB of reduction;
      * the Compress / Limit switch selects the flatter, earlier-limiting slope.

    Layout of the law (dB domain):

        gr1 = softKnee(level - threshold) * (1 - 1/ratio1)
        ceiling = threshold + compressionRange * (1 - 1/ratio1)
        gr2 = softKnee(level - gr1 - ceiling) * (1 - 1/ratio2)
        gr  = (gr1 + gr2) * opticalDrive
*/
#pragma once

#include "VelvetMath.h"

namespace velvet
{
    class CompressionCurve
    {
    public:
        struct Settings
        {
            float peakReduction01 = 0.35f;  // 0..1
            bool  limitMode       = false;
            float kneeDb          = 8.0f;   // soft-knee width in dB
        };

        /** Soft-knee shaping: returns the level above threshold after the knee. */
        static float softKneeOver (float x, float knee) noexcept
        {
            const float k = knee < 0.5f ? 0.5f : knee;

            if (x <= -k * 0.5f)
                return 0.0f;

            if (x >= k * 0.5f)
                return x;

            const float t = x + k * 0.5f;
            return (t * t) / (2.0f * k);
        }

        /** Gain reduction (positive dB) for an input level in dBFS. */
        static float gainReductionDb (float inputLevelDb,
                                      float peakReduction01,
                                      bool  limitMode,
                                      float kneeDb) noexcept
        {
            const float pr = clamp (peakReduction01, 0.0f, 1.0f);

            if (pr < 0.001f)
                return 0.0f;

            // The lamp is driven harder as Peak Reduction rises: the breakaway
            // point moves down and the whole attenuation law scales with it.
            // A gentle power curve keeps the low half of the control useful
            // (a few dB of leveling) while still reaching the full 40 dB range.
            const float amount    = std::pow (pr, 0.6f);
            const float threshold = -12.0f - 24.0f * pr;

            const float ratio1 = limitMode ? (3.0f + 9.0f * pr)
                                           : (1.6f + 2.2f * pr);

            const float knee = (kneeDb < 0.5f ? 0.5f : kneeDb) * (limitMode ? 0.7f : 1.0f);

            const float over1 = softKneeOver (inputLevelDb - threshold, knee);
            const float gr1 = over1 * (1.0f - 1.0f / ratio1);

            // Where the compression region ends.  Limit mode reaches the flat
            // part of the curve much sooner, as with the hardware slope switch.
            const float compressionRange = limitMode ? 3.0f : 10.0f;
            const float ceilingOut = threshold + compressionRange * (1.0f - 1.0f / ratio1);

            // The signal level after the drive-scaled compression stage: the
            // limiter must see the level that actually reaches the output.
            const float outAfter1 = inputLevelDb - gr1 * amount;
            const float over2 = softKneeOver (outAfter1 - ceilingOut, limitMode ? 2.0f : 6.0f);
            const float ratio2 = limitMode ? 60.0f : (14.0f + 10.0f * pr);
            const float gr2 = over2 * (1.0f - 1.0f / ratio2);

            // The compression region scales with the lamp drive, but once the
            // curve reaches the ceiling the limiter holds the output flat —
            // exactly the behaviour shown in the hardware's gain-reduction plot.
            // Near zero Peak Reduction the limiting action fades out smoothly.
            const float limitDepth = clamp (pr * 4.0f, 0.0f, 1.0f);
            float gr = gr1 * amount + gr2 * limitDepth;

            if (gr < 0.0f)   gr = 0.0f;
            if (gr > 40.0f)  gr = 40.0f;   // hardware specification: up to 40 dB
            return gr;
        }

        /** Static curve point used by the Advanced-panel graph. */
        static float outputLevelDb (float inputLevelDb, const Settings& s) noexcept
        {
            return inputLevelDb - gainReductionDb (inputLevelDb,
                                                  s.peakReduction01,
                                                  s.limitMode,
                                                  s.kneeDb);
        }
    };
} // namespace velvet
