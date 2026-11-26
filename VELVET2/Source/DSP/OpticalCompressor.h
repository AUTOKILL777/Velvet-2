/*
    VELVET-2 — OpticalCompressor.h / .cpp

    Combines the level detector, the static compression law and the optical
    ballistics model, and produces stereo-linked gain reduction plus the
    per-sample linear gain to apply.
*/
#pragma once

#include "CompressionCurve.h"
#include "LevelDetector.h"
#include "OpticalDetector.h"
#include <array>

namespace velvet
{
    class OpticalCompressor
    {
    public:
        struct Settings
        {
            float peakReduction01  = 0.35f;
            bool  limitMode        = false;
            float kneeDb           = 8.0f;
            float opticalResponse01 = 0.5f;
            float releaseCharacter01 = 0.5f;
            float stereoLink01     = 1.0f;
            LevelDetector::Mode detectorMode = LevelDetector::Mode::Hybrid;
        };

        void prepare (double sampleRate, int /*maxBlockSize*/) noexcept
        {
            detector.prepare (sampleRate);
            optical.prepare (sampleRate);
            reset();
        }

        void reset() noexcept
        {
            detector.reset();
            optical.reset();
            grDb[0] = grDb[1] = 0.0f;
        }

        void setSettings (const Settings& s) noexcept
        {
            settings = s;
            detector.setMode (s.detectorMode);

            OpticalDetector::Settings os;
            os.opticalResponse01  = s.opticalResponse01;
            os.releaseCharacter01 = s.releaseCharacter01;
            os.stereoLink01       = s.stereoLink01;
            os.limitMode          = s.limitMode;
            optical.setSettings (os);
            opticalSettings = os;

            curve.peakReduction01 = s.peakReduction01;
            curve.limitMode = s.limitMode;
            curve.kneeDb = s.kneeDb;
        }

        /** Called once per block to refresh coefficients. */
        void beginBlock() noexcept
        {
            optical.setSettings (opticalSettings);
        }

        /** Feeds one stereo frame of detection signal (already sidechain filtered). */
        inline void detect (float inL, float inR) noexcept
        {
            const float lvlL = detector.process (0, inL);
            const float lvlR = detector.process (1, inR);

            const float maxLvl = lvlL > lvlR ? lvlL : lvlR;
            const float link = clamp (settings.stereoLink01, 0.0f, 1.0f);
            const float detL = lerp (lvlL, maxLvl, link);
            const float detR = lerp (lvlR, maxLvl, link);

            const float targetL = CompressionCurve::gainReductionDb (gainToDb (detL),
                                                                     settings.peakReduction01,
                                                                     settings.limitMode,
                                                                     settings.kneeDb);
            const float targetR = CompressionCurve::gainReductionDb (gainToDb (detR),
                                                                     settings.peakReduction01,
                                                                     settings.limitMode,
                                                                     settings.kneeDb);

            grDb[0] = optical.process (0, targetL);
            grDb[1] = optical.process (1, targetR);
        }

        /** Linear gain to multiply the audio by (1.0 = no reduction). */
        inline float gain (int channel) const noexcept
        {
            // exp(-gr * ln(10)/20) is faster than pow() and identical in value.
            return std::exp (-grDb[channel] * 0.1151292546f);
        }

        inline float gainReductionDb (int channel) const noexcept { return grDb[channel]; }
        inline float maxGainReductionDb() const noexcept { return grDb[0] > grDb[1] ? grDb[0] : grDb[1]; }

    private:
        LevelDetector detector;
        OpticalDetector optical;
        OpticalDetector::Settings opticalSettings {};
        CompressionCurve::Settings curve;
        Settings settings {};

        std::array<float, 2> grDb {{ 0.0f, 0.0f }};
    };
} // namespace velvet
