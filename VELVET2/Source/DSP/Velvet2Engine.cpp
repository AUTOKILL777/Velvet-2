#include "Velvet2Engine.h"

namespace velvet
{
    void Velvet2Engine::prepare (double sampleRate, int maxBlockSize)
    {
        currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

        compressor.prepare (currentSampleRate, maxBlockSize);
        sidechain.prepare (currentSampleRate);
        tube.prepare (currentSampleRate);
        transformer.prepare (currentSampleRate);
        outputStage.reset();

        inputGainSmoother.setTime (20.0f, currentSampleRate);
        makeupSmoother.setTime (20.0f, currentSampleRate);

        for (int c = 0; c < 2; ++c)
        {
            noiseTone[c].setCutoff (7000.0f, currentSampleRate);
            noiseGen[c].setSeed (noiseSeed + 0x9E3779B9u * static_cast<std::uint32_t> (c + 1));
        }

        noiseSeed = 0x51ED270Bu;

        humIncrement = 2.0 * 3.141592653589793 * 50.0 / currentSampleRate;

        grBuffer.assign (static_cast<size_t> (std::max (maxBlockSize, 1)), 0.0f);

        prepared = true;
        reset();
    }

    void Velvet2Engine::reset()
    {
        compressor.reset();
        sidechain.reset();
        tube.reset();
        transformer.reset();
        outputStage.reset();

        inputGainSmoother.reset (1.0f);
        makeupSmoother.reset (1.0f);

        for (auto& n : noiseTone)
            n.reset();

        humPhase = 0.0;
        samplesUntilControlUpdate = 0;
        lastGrDb = 0.0f;
        std::fill (grBuffer.begin(), grBuffer.end(), 0.0f);
    }

    void Velvet2Engine::updateModelSettings() noexcept
    {
        OpticalCompressor::Settings cs;
        cs.peakReduction01    = params.peakReduction * 0.01f;
        cs.limitMode          = params.limitMode;
        cs.kneeDb             = params.kneeDb;
        cs.opticalResponse01  = params.opticalResponse * 0.01f;
        cs.releaseCharacter01 = params.releaseCharacter * 0.01f;
        cs.stereoLink01       = params.stereoLink * 0.01f;
        cs.detectorMode       = static_cast<LevelDetector::Mode> (clampInt (params.detectorMode, 0, 2));
        compressor.setSettings (cs);

        sidechain.setEnabled (params.scHpfEnabled);
        sidechain.setFrequency (params.scHpfHz);
    }

    void Velvet2Engine::setParams (const EngineParams& newParams) noexcept
    {
        params = newParams;
        updateModelSettings();
    }

    void Velvet2Engine::process (float* left, float* right, int numSamples) noexcept
    {
        if (! prepared || numSamples <= 0 || left == nullptr)
            return;

        if (numSamples > static_cast<int> (grBuffer.size()))
            numSamples = static_cast<int> (grBuffer.size());

        const float inTarget     = dbToGain (clamp (params.inputGainDb, -24.0f, 24.0f));
        const float makeupTarget = dbToGain (clamp (params.makeupGainDb, -24.0f, 36.0f));
        const float colorTarget  = params.analog ? clamp (params.color * 0.01f, 0.0f, 1.0f) : 0.0f;

        // Control-rate colour update (every 16 samples) keeps the nonlinearity
        // calibration out of the per-sample path while following automation.
        // The counter is engine state, so a host can change its block size
        // without changing how fast the colour follows automation.
        float colorCurrent = clamp (colorSmoothed, 0.0f, 1.0f);
        bool analogActive = params.analog && colorCurrent > 0.0005f;

        const float headroomGain = dbToGain (-clamp (params.headroomDb, 0.0f, 24.0f));
        const float headroomComp = 1.0f / headroomGain;

        const float noiseLevel = params.noiseEnabled
                                   ? dbToGain (lerp (-96.0f, -58.0f, clamp (params.noiseAmount * 0.01f, 0.0f, 1.0f)))
                                   : 0.0f;
        const float humLevel = params.noiseEnabled
                                 ? dbToGain (lerp (-104.0f, -62.0f, clamp (params.humAmount * 0.01f, 0.0f, 1.0f)))
                                 : 0.0f;

        float peakGr = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            // --- gain smoothing -------------------------------------------------
            const float inGain     = inputGainSmoother.process (inTarget);
            const float makeupGain = makeupSmoother.process (makeupTarget);

            const float inL = left[i] * inGain;
            const float inR = (right != nullptr ? right[i] : left[i]) * inGain;

            // --- sidechain detection --------------------------------------------
            const float scL = sidechain.process (0, inL);
            const float scR = sidechain.process (1, inR);

            compressor.detect (scL, scR);

            const float grL = compressor.gainReductionDb (0);
            const float grR = compressor.gainReductionDb (1);
            float l = inL * compressor.gain (0);
            float r = inR * compressor.gain (1);

            // --- analogue colouration -------------------------------------------
            if (samplesUntilControlUpdate-- <= 0)
            {
                samplesUntilControlUpdate = 16;
                colorSmoothed += (colorTarget - colorSmoothed) * 0.3f;
                colorSmoothed = clamp (colorSmoothed, 0.0f, 1.0f);
                colorCurrent = colorSmoothed;
                analogActive = params.analog && colorCurrent > 0.0005f;

                const float drive01 = clamp (params.tubeDrive * 0.01f, 0.0f, 1.0f);

                // Deliberately gentle: the hardware is specified at <0.35% THD.
                // Color 0 is transparent, the default is barely-there warmth and
                // 100% is a musical, clearly audible saturation.
                const float tubeAmount = colorCurrent * (0.10f + 0.55f * drive01);
                const float ironAmount = colorCurrent * (0.10f + 0.50f * clamp (params.transformer * 0.01f, 0.0f, 1.0f));

                tube.setAmount (tubeAmount, drive01);
                transformer.setAmount (ironAmount);
                outputStage.setAmount (colorCurrent * 0.35f);
            }

            if (analogActive)
            {
                // Internal headroom: run the nonlinear stages at a lower level so
                // hot signals stay clean, then restore the level afterwards.
                l *= headroomGain;
                r *= headroomGain;

                l = tube.process (l);
                r = tube.process (r);
                l = transformer.process (l, 0);
                r = transformer.process (r, 1);

                l = outputStage.process (l);
                r = outputStage.process (r);

                l *= headroomComp;
                r *= headroomComp;
            }

            // --- optional analogue noise ----------------------------------------
            if (noiseLevel > 0.0f)
            {
                const float nl = noiseTone[0].process (noiseGen[0].next()) * noiseLevel;
                const float nr = noiseTone[1].process (noiseGen[1].next()) * noiseLevel;

                const float hum = std::sin (static_cast<float> (humPhase))
                                + 0.35f * std::sin (static_cast<float> (humPhase * 2.0))
                                + 0.15f * std::sin (static_cast<float> (humPhase * 3.0));

                l += nl + hum * humLevel;
                r += nr + hum * humLevel;

                humPhase += humIncrement;
                if (humPhase > 2.0 * 3.141592653589793)
                    humPhase -= 2.0 * 3.141592653589793;
            }

            // --- makeup and safety ----------------------------------------------
            l *= makeupGain;
            r *= makeupGain;

            l = sanitise (l);
            r = sanitise (r);

            if (right != nullptr)
            {
                left[i] = l;
                right[i] = r;
            }
            else
            {
                left[i] = 0.5f * (l + r);
            }

            const float frameGr = grL > grR ? grL : grR;
            grBuffer[static_cast<size_t> (i)] = frameGr;
            if (frameGr > peakGr)
                peakGr = frameGr;
        }

        lastGrDb = peakGr;
    }
} // namespace velvet
