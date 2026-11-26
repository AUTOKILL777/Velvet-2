/*
    VELVET-2 — DSP test suite (no JUCE, no host required).

    These tests exercise the real engine: the same code the plugin runs.
    Build:  cmake -S Tests -B build-tests && cmake --build build-tests
    Run:    ./build-tests/velvet2_tests
*/
#include "../Source/DSP/Velvet2Engine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#if defined(__SSE__) || defined(_M_X64) || defined(_M_IX86)
 #include <xmmintrin.h>
 #define VELVET2_CAN_SET_FTZ 1
#endif

namespace
{
    int failures = 0;
    int checks = 0;

    void check (bool condition, const std::string& what)
    {
        ++checks;
        if (! condition)
        {
            ++failures;
            std::printf ("  FAIL  %s\n", what.c_str());
        }
    }

    void checkClose (float actual, float expected, float tolerance, const std::string& what)
    {
        ++checks;
        if (! (std::abs (actual - expected) <= tolerance))
        {
            ++failures;
            std::printf ("  FAIL  %s (got %.4f, expected %.4f +/- %.4f)\n",
                         what.c_str(), actual, expected, tolerance);
        }
    }

    void section (const char* name)
    {
        std::printf ("\n== %s ==\n", name);
    }

    velvet::EngineParams baseParams()
    {
        velvet::EngineParams p;
        p.analog = false;
        p.color = 0.0f;
        p.stereoLink = 100.0f;
        p.makeupGainDb = 0.0f;
        p.inputGainDb = 0.0f;
        return p;
    }

    struct RenderResult
    {
        float maxGrDb = 0.0f;
        float rmsOut = 0.0f;
        float peakOut = 0.0f;
        float maxStep = 0.0f;
        bool  finite = true;
        std::vector<float> left, right;
    };

    RenderResult render (double sampleRate,
                         int blockSize,
                         double seconds,
                         const velvet::EngineParams& params,
                         float amplitudeDb,
                         float frequency,
                         bool stereo = false,
                         float rightFrequency = 0.0f,
                         float rightAmplitudeDb = 1.0e9f)
    {
        const int total = static_cast<int> (sampleRate * seconds);
        std::vector<float> inL (static_cast<size_t> (total));
        std::vector<float> inR (static_cast<size_t> (total));

        const float ampL = velvet::dbToGain (amplitudeDb);
        const float ampR = rightAmplitudeDb > 1000.0f ? ampL : velvet::dbToGain (rightAmplitudeDb);

        for (int i = 0; i < total; ++i)
        {
            const double t = static_cast<double> (i) / sampleRate;
            inL[static_cast<size_t> (i)] = ampL * static_cast<float> (std::sin (2.0 * 3.141592653589793 * frequency * t));
            inR[static_cast<size_t> (i)] = ampR * static_cast<float> (std::sin (2.0 * 3.141592653589793 * (rightFrequency > 0.0f ? rightFrequency : frequency) * t));
        }

        velvet::Velvet2Engine engine;
        engine.prepare (sampleRate, blockSize);
        engine.setParams (params);

        RenderResult result;
        result.left = inL;
        result.right = inR;

        std::vector<float> workL (static_cast<size_t> (blockSize));
        std::vector<float> workR (static_cast<size_t> (blockSize));

        double sumSquares = 0.0;
        float previous = 0.0f;

        for (int pos = 0; pos < total; pos += blockSize)
        {
            const int n = std::min (blockSize, total - pos);
            std::copy (inL.begin() + pos, inL.begin() + pos + n, workL.begin());
            std::copy (inR.begin() + pos, inR.begin() + pos + n, workR.begin());

            engine.process (workL.data(), stereo ? workR.data() : nullptr, n);

            result.maxGrDb = std::max (result.maxGrDb, engine.getMaxGainReductionDb());

            for (int i = 0; i < n; ++i)
            {
                const float l = workL[static_cast<size_t> (i)];
                const float r = stereo ? workR[static_cast<size_t> (i)] : l;

                if (! std::isfinite (l) || ! std::isfinite (r))
                    result.finite = false;

                if (pos + i < total)
                {
                    result.left[static_cast<size_t> (pos + i)] = l;
                    result.right[static_cast<size_t> (pos + i)] = r;
                }

                if (pos > 0 || i > 0)
                    result.maxStep = std::max (result.maxStep, std::abs (l - previous));
                previous = l;

                result.peakOut = std::max (result.peakOut, std::abs (l));
                sumSquares += static_cast<double> (l) * l;
            }
        }

        result.rmsOut = static_cast<float> (std::sqrt (sumSquares / std::max (1, total)));
        return result;
    }

    float measuredGrDb (const RenderResult& r)
    {
        return r.maxGrDb;
    }

    /** THD of a steady sine, measured with a Goertzel-style bin sum. */
    float measureThd (const std::vector<float>& signal, double sampleRate, float fundamental)
    {
        const int n = static_cast<int> (signal.size());
        auto binMagnitude = [&] (float freq)
        {
            double re = 0.0, im = 0.0;
            for (int i = 0; i < n; ++i)
            {
                const double phase = 2.0 * 3.141592653589793 * static_cast<double> (freq) * i / sampleRate;
                re += signal[static_cast<size_t> (i)] * std::cos (phase);
                im += signal[static_cast<size_t> (i)] * std::sin (phase);
            }
            return std::sqrt (re * re + im * im) / std::max (1, n);
        };

        const double fundamentalMag = binMagnitude (fundamental);
        if (fundamentalMag < 1.0e-9)
            return 0.0f;

        double harmonicSum = 0.0;
        for (int h = 2; h <= 7; ++h)
        {
            const double m = binMagnitude (fundamental * static_cast<float> (h));
            harmonicSum += m * m;
        }

        return static_cast<float> (std::sqrt (harmonicSum) / fundamentalMag);
    }

    void testStaticCurve()
    {
        section ("Static compression law");

        for (int pr = 0; pr <= 100; pr += 10)
        {
            float previousGr = -1.0f;
            for (float level = -80.0f; level <= 12.0f; level += 1.0f)
            {
                const float gr = velvet::CompressionCurve::gainReductionDb (level, pr * 0.01f, false, 8.0f);
                check (std::isfinite (gr), "curve finite");
                check (gr >= 0.0f && gr <= 40.0f, "curve bounded 0..40 dB");
                check (gr >= previousGr - 0.001f, "curve monotonic in level");
                previousGr = gr;
            }
        }

        const float prOff = velvet::CompressionCurve::gainReductionDb (0.0f, 0.0f, false, 8.0f);
        checkClose (prOff, 0.0f, 1.0e-6f, "Peak Reduction 0 = no gain reduction");

        const float compressGr = velvet::CompressionCurve::gainReductionDb (0.0f, 0.7f, false, 8.0f);
        const float limitGr    = velvet::CompressionCurve::gainReductionDb (0.0f, 0.7f, true, 8.0f);
        check (limitGr > compressGr, "Limit mode bites harder than Compress at 0 dBFS");

        // Soft knee must be continuous at both knee edges.
        const float k = 10.0f;
        for (float level = -60.0f; level < 6.0f; level += 0.01f)
        {
            const float a = velvet::CompressionCurve::gainReductionDb (level, 0.6f, false, k);
            const float b = velvet::CompressionCurve::gainReductionDb (level + 0.01f, 0.6f, false, k);
            check (std::abs (a - b) < 0.05f, "no knee discontinuity");
        }
    }

    void testSilenceAndQuiet()
    {
        section ("Silence and very quiet input");

        auto p = baseParams();
        auto silent = render (48000.0, 256, 1.0, p, -200.0f, 1000.0f);
        check (silent.finite, "silent input stays finite");
        check (silent.maxGrDb < 1.0e-4f, "silent input produces no gain reduction");
        check (silent.peakOut < 1.0e-9f, "silent input produces silent output");

        auto quiet = render (48000.0, 256, 1.0, p, -90.0f, 440.0f);
        check (quiet.finite, "very quiet input finite");
        check (quiet.maxGrDb < 0.1f, "very quiet input barely compresses");

        auto denormal = render (48000.0, 512, 0.5, p, -160.0f, 30.0f);
        check (denormal.finite, "denormal-level input finite");
    }

    void testCompressionAmount()
    {
        section ("Peak Reduction drives gain reduction");

        auto p = baseParams();
        p.analog = false;
        p.stereoLink = 100.0f;

        float previous = 0.0f;
        for (float pr : { 0.0f, 20.0f, 40.0f, 60.0f, 80.0f, 100.0f })
        {
            p.peakReduction = pr;
            auto r = render (48000.0, 128, 2.0, p, -10.0f, 1000.0f);
            check (r.finite, "compression render finite");
            check (r.maxGrDb >= previous - 0.01f, "more Peak Reduction => more GR");
            previous = r.maxGrDb;
        }

        p.peakReduction = 70.0f;
        auto loud = render (48000.0, 128, 2.0, p, -6.0f, 1000.0f);
        check (measuredGrDb (loud) > 2.0f, "loud signal actually compressed");
        check (loud.peakOut < velvet::dbToGain (-6.0f) * 1.1f, "output peak reduced");

        // The hardware specification allows up to 40 dB of reduction.
        p.peakReduction = 100.0f;
        auto maximum = render (48000.0, 256, 2.0, p, 6.0f, 1000.0f);
        check (maximum.maxGrDb > 25.0f, "maximum Peak Reduction reaches deep limiting");
        check (maximum.maxGrDb <= 40.0f, "gain reduction never exceeds the 40 dB specification");
    }

    void testLeveling()
    {
        section ("Leveling / musical behaviour");

        auto p = baseParams();
        p.peakReduction = 45.0f;

        auto quiet = render (48000.0, 256, 3.0, p, -30.0f, 700.0f);
        auto loud  = render (48000.0, 256, 3.0, p, -6.0f, 700.0f);

        const float ratio = velvet::gainToDb (loud.rmsOut / std::max (quiet.rmsOut, 1.0e-9f));
        check (ratio < 24.0f, "24 dB input range is levelled to a smaller output range");
        check (loud.rmsOut > quiet.rmsOut, "louder input still results in louder output");

        // No objectional clicks: maximum sample-to-sample step stays sane on a sine.
        check (loud.maxStep < 1.0f, "no discontinuous output steps");
    }

    void testProgramDependentRelease()
    {
        section ("Program-dependent release");

        // Compare recovery 300 ms after a short burst vs. after sustained compression.
        auto p = baseParams();
        p.peakReduction = 85.0f;
        p.limitMode = false;

        auto measureRecovery = [&] (double loudSeconds)
        {
            const double sr = 48000.0;
            const int block = 64;
            const int loudSamples = static_cast<int> (sr * loudSeconds);
            const int tailSamples = static_cast<int> (sr * 0.30);

            velvet::Velvet2Engine engine;
            engine.prepare (sr, block);
            engine.setParams (p);

            std::vector<float> l (block), r (block);
            int index = 0;
            float grAtTailStart = 0.0f;
            bool inTail = false;

            for (int pos = 0; pos < loudSamples + tailSamples; pos += block)
            {
                const int n = std::min (block, loudSamples + tailSamples - pos);
                for (int i = 0; i < n; ++i)
                {
                    const float amp = (pos + i) < loudSamples ? velvet::dbToGain (-3.0f) : 0.0f;
                    l[static_cast<size_t> (i)] = amp * static_cast<float> (std::sin (2.0 * 3.141592653589793 * 900.0 * (pos + i) / sr));
                    r[static_cast<size_t> (i)] = l[static_cast<size_t> (i)];
                }

                if (! inTail && pos >= loudSamples)
                {
                    grAtTailStart = engine.getMaxGainReductionDb();
                    inTail = true;
                }

                engine.process (l.data(), r.data(), n);
                ++index;
            }

            (void) index;
            return std::make_pair (grAtTailStart, engine.getMaxGainReductionDb());
        };

        auto shortBurst = measureRecovery (0.15);
        auto sustained  = measureRecovery (2.0);

        check (shortBurst.first > 0.5f, "short burst compressed");
        check (sustained.first >= shortBurst.first - 0.05f,
               "sustained compression is at least as deep as a short burst");

        // Recovery measured over the silent tail: sustained reduction must hold
        // clearly more of it after the same 300 ms window (charge memory).
        check (sustained.second > shortBurst.second * 1.10f,
               "sustained compression releases more slowly than a short burst");
    }

    void testAttackCharacter()
    {
        section ("Optical attack character");

        auto p = baseParams();
        p.peakReduction = 80.0f;
        p.opticalResponse = 10.0f;   // slow/soft

        auto soft = render (48000.0, 64, 1.0, p, -3.0f, 1000.0f);

        p.opticalResponse = 100.0f;  // firm
        auto firm = render (48000.0, 64, 1.0, p, -3.0f, 1000.0f);

        check (soft.maxGrDb > 0.5f && firm.maxGrDb > 0.5f, "both responses compress");
        check (std::abs (soft.maxGrDb - firm.maxGrDb) < 12.0f, "responses stay in a musical range");
        check (soft.finite && firm.finite, "attack renders finite");
    }

    void testStereoLink()
    {
        section ("Stereo linking");

        const double sr = 48000.0;
        auto measureRightGr = [&] (float link)
        {
            auto p = baseParams();
            p.peakReduction = 85.0f;
            p.stereoLink = link;

            const int block = 128;
            const int total = static_cast<int> (sr * 1.5);
            velvet::Velvet2Engine engine;
            engine.prepare (sr, block);
            engine.setParams (p);

            std::vector<float> l (block), r (block);
            double rightEnergy = 0.0;
            int rightCount = 0;

            for (int pos = 0; pos < total; pos += block)
            {
                const int n = std::min (block, total - pos);
                for (int i = 0; i < n; ++i)
                {
                    const double t = (pos + i) / sr;
                    l[static_cast<size_t> (i)] = velvet::dbToGain (-3.0f) * static_cast<float> (std::sin (2.0 * 3.141592653589793 * 800.0 * t));
                    r[static_cast<size_t> (i)] = velvet::dbToGain (-45.0f) * static_cast<float> (std::sin (2.0 * 3.141592653589793 * 1100.0 * t));
                }

                engine.process (l.data(), r.data(), n);

                // Measure only the settled second half so the initial attack
                // transient does not dominate the right-channel level.
                if (pos > total / 2)
                {
                    for (int i = 0; i < n; ++i)
                    {
                        rightEnergy += static_cast<double> (r[static_cast<size_t> (i)]) * r[static_cast<size_t> (i)];
                        ++rightCount;
                    }
                }
            }

            return static_cast<float> (std::sqrt (rightEnergy / std::max (1, rightCount)));
        };

        const float linkedRight = measureRightGr (100.0f);
        const float freeRight   = measureRightGr (0.0f);

        check (freeRight < velvet::dbToGain (-45.0f) * 0.75f, "unlinked right stays at its own low level");
        check (linkedRight < freeRight * 0.8f, "linked mode reduces the quiet right channel");
        check (linkedRight > 0.0f, "linked right channel is not muted");
    }

    void testSidechainHpf()
    {
        section ("Sidechain high-pass");

        auto p = baseParams();
        p.peakReduction = 80.0f;
        p.scHpfEnabled = false;

        auto noFilter = render (48000.0, 128, 2.0, p, -6.0f, 55.0f);

        p.scHpfEnabled = true;
        p.scHpfHz = 200.0f;
        auto filtered = render (48000.0, 128, 2.0, p, -6.0f, 55.0f);

        check (noFilter.maxGrDb > 3.0f, "low tone triggers compression without HPF");
        check (filtered.maxGrDb < noFilter.maxGrDb * 0.6f, "sidechain HPF reduces low-frequency triggering");

        // A 1 kHz tone must be essentially unaffected by the detector HPF.
        auto midNoFilter = render (48000.0, 128, 2.0, p, -6.0f, 1000.0f);
        check (midNoFilter.maxGrDb > noFilter.maxGrDb * 0.6f, "HPF leaves midrange detection intact");
    }

    void testGainAndLimits()
    {
        section ("Gain staging");

        auto p = baseParams();
        p.peakReduction = 0.0f;
        p.makeupGainDb = 6.0f;
        auto boosted = render (48000.0, 256, 1.0, p, -30.0f, 1000.0f);
        const float expected = velvet::dbToGain (-30.0f) * velvet::dbToGain (6.0f);
        checkClose (boosted.peakOut, expected, 0.002f, "makeup gain is exact when compression is off");

        p.makeupGainDb = 0.0f;
        p.inputGainDb = 12.0f;
        p.peakReduction = 0.0f;
        auto driven = render (48000.0, 256, 1.0, p, -30.0f, 1000.0f);
        checkClose (driven.peakOut, velvet::dbToGain (-18.0f), 0.002f, "input trim is exact");

        // Extreme internal levels must not produce NaN/Inf or runaway output.
        p.inputGainDb = 24.0f;
        p.makeupGainDb = 36.0f;
        p.analog = true;
        p.color = 100.0f;
        auto hot = render (48000.0, 256, 1.0, p, 0.0f, 220.0f);
        check (hot.finite, "hot input stays finite");
        check (hot.peakOut < 2000.0f, "hot input does not run away");
        check (hot.peakOut > 1.0f, "hot input actually gets loud");
    }

    void testColouration()
    {
        section ("Analogue colouration");

        auto p = baseParams();
        p.peakReduction = 0.0f;
        p.analog = true;
        p.color = 0.0f;
        auto clean = render (48000.0, 256, 1.0, p, -12.0f, 1000.0f);
        auto cleanTail = std::vector<float> (clean.left.end() - 40000, clean.left.end());
        const float cleanThd = measureThd (cleanTail, 48000.0, 1000.0f);

        // Default analog settings must stay close to the hardware's <0.35% THD.
        p.color = 25.0f;
        p.tubeDrive = 30.0f;
        p.transformer = 25.0f;
        auto defaults = render (48000.0, 256, 1.0, p, -12.0f, 1000.0f);
        auto defaultsTail = std::vector<float> (defaults.left.end() - 40000, defaults.left.end());
        const float defaultThd = measureThd (defaultsTail, 48000.0, 1000.0f);

        p.color = 100.0f;
        p.tubeDrive = 80.0f;
        p.transformer = 60.0f;
        auto coloured = render (48000.0, 256, 1.0, p, -12.0f, 1000.0f);
        auto colouredTail = std::vector<float> (coloured.left.end() - 40000, coloured.left.end());
        const float colouredThd = measureThd (colouredTail, 48000.0, 1000.0f);

        check (cleanThd < 0.001f, "Color 0 is effectively clean");
        check (defaultThd < 0.005f, "default coloration stays under 0.5% THD");
        check (colouredThd > cleanThd * 10.0f, "Color adds measurable harmonics");
        check (colouredThd < 0.05f, "Color stays musically subtle, not fuzz");

        p.analog = false;
        p.color = 100.0f;
        auto bypass = render (48000.0, 256, 1.0, p, -12.0f, 1000.0f);
        auto bypassTail = std::vector<float> (bypass.left.end() - 40000, bypass.left.end());
        check (measureThd (bypassTail, 48000.0, 1000.0f) < 0.001f, "Analogue off is digitally clean");
    }

    void testSampleRates()
    {
        section ("Sample-rate stability");

        for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        {
            auto p = baseParams();
            p.peakReduction = 60.0f;
            p.analog = true;
            p.color = 40.0f;

            auto r = render (sr, 96, 1.0, p, -6.0f, 800.0f);
            check (r.finite, "render finite at " + std::to_string (sr) + " Hz");
            check (r.maxGrDb > 1.0f, "compression active at " + std::to_string (sr) + " Hz");
            check (r.maxStep < 1.5f, "no clicks at " + std::to_string (sr) + " Hz");
        }
    }

    void testRapidAutomation()
    {
        section ("Rapid parameter changes");

        const double sr = 48000.0;
        const int block = 32;
        const int total = static_cast<int> (sr * 4.0);

        velvet::Velvet2Engine engine;
        engine.prepare (sr, block);

        std::vector<float> l (block), r (block);
        bool finite = true;
        float maxAbs = 0.0f;

        for (int pos = 0; pos < total; pos += block)
        {
            auto p = baseParams();
            const float t = static_cast<float> (pos) / static_cast<float> (total);
            p.peakReduction = 50.0f + 50.0f * std::sin (t * 90.0f);
            p.limitMode = std::fmod (t * 30.0f, 2.0f) > 1.0f;
            p.inputGainDb = 12.0f * std::sin (t * 40.0f);
            p.makeupGainDb = 6.0f * std::cos (t * 25.0f);
            p.color = 50.0f + 50.0f * std::sin (t * 60.0f);
            p.stereoLink = 100.0f * std::abs (std::sin (t * 20.0f));
            p.opticalResponse = 50.0f + 50.0f * std::sin (t * 10.0f);
            p.releaseCharacter = 50.0f + 50.0f * std::cos (t * 12.0f);
            p.scHpfEnabled = std::fmod (t * 20.0f, 2.0f) > 1.0f;
            p.analog = std::fmod (t * 8.0f, 2.0f) > 1.0f;
            engine.setParams (p);

            for (int i = 0; i < block; ++i)
            {
                const double time = (pos + i) / sr;
                l[static_cast<size_t> (i)] = 0.5f * static_cast<float> (std::sin (2.0 * 3.141592653589793 * 220.0 * time));
                r[static_cast<size_t> (i)] = 0.4f * static_cast<float> (std::sin (2.0 * 3.141592653589793 * 330.0 * time));
            }

            engine.process (l.data(), r.data(), block);

            for (int i = 0; i < block; ++i)
            {
                if (! std::isfinite (l[static_cast<size_t> (i)]) || ! std::isfinite (r[static_cast<size_t> (i)]))
                    finite = false;
                maxAbs = std::max (maxAbs, std::abs (l[static_cast<size_t> (i)]));
            }
        }

        check (finite, "rapid automation stays finite");
        check (maxAbs < 20.0f, "rapid automation does not explode");
    }

    void testOversampledRates()
    {
        section ("Oversampled-rate operation");

        // The processor runs the engine at 2x/4x/8x rates; make sure the engine
        // behaves at those rates too (192 kHz * 2 = 384 kHz).
        auto p = baseParams();
        p.peakReduction = 60.0f;
        p.analog = true;
        p.color = 50.0f;

        auto r = render (384000.0, 256, 1.0, p, -6.0f, 1000.0f);
        check (r.finite, "384 kHz render finite");
        check (r.maxGrDb > 1.0f, "compression works at 384 kHz");
    }

    void testNoise()
    {
        section ("Analogue noise");

        auto p = baseParams();
        p.analog = false;
        p.noiseEnabled = false;
        p.peakReduction = 0.0f;
        auto quiet = render (48000.0, 256, 1.0, p, -200.0f, 1000.0f);

        p.noiseEnabled = true;
        p.noiseAmount = 100.0f;
        p.humAmount = 50.0f;
        auto noisy = render (48000.0, 256, 1.0f, p, -200.0f, 1000.0f);

        check (quiet.peakOut < 1.0e-9f, "noise off leaves silence untouched");
        check (noisy.peakOut > 1.0e-6f, "noise generator produces signal");
        check (noisy.peakOut < 0.02f, "noise stays subtle");
        check (noisy.finite, "noise is finite");

        // Same seed => deterministic output.
        auto noisy2 = render (48000.0, 256, 1.0f, p, -200.0f, 1000.0f);
        check (noisy.left == noisy2.left, "noise generation is deterministic");
    }

    void testManualBehaviourTargets()
    {
        section ("Hardware behaviour targets");

        // From the instrument's published gain-reduction plot: the curve
        // compresses over roughly the first 10 dB above breakaway, then flattens
        // into limiting.  In the limiting region a 20 dB input rise produces
        // less than 1 dB of output rise.
        const velvet::CompressionCurve::Settings limitCurve { 0.85f, true, 8.0f };
        const velvet::CompressionCurve::Settings compCurve  { 0.85f, false, 8.0f };

        const float limitRise = velvet::CompressionCurve::outputLevelDb (0.0f, limitCurve)
                              - velvet::CompressionCurve::outputLevelDb (-20.0f, limitCurve);
        const float compRise  = velvet::CompressionCurve::outputLevelDb (0.0f, compCurve)
                              - velvet::CompressionCurve::outputLevelDb (-20.0f, compCurve);

        check (limitRise < 1.0f, "Limit holds the output within 1 dB for a 20 dB input rise");
        check (compRise > limitRise + 0.4f, "Compress keeps rising after the limiter ceiling");
        check (compRise < 8.0f, "Compress remains a gentle leveling slope");

        // ~60 ms for 50% release at the default response.
        const double sr = 48000.0;
        const int block = 64;
        const int loudSamples = static_cast<int> (sr * 0.6);
        const int totalSamples = static_cast<int> (sr * 2.0);

        velvet::EngineParams p = baseParams();
        p.peakReduction = 60.0f;
        p.opticalResponse = 50.0f;
        p.releaseCharacter = 50.0f;

        velvet::Velvet2Engine engine;
        engine.prepare (sr, block);
        engine.setParams (p);

        std::vector<float> l (block), r (block);
        float grAtRelease = 0.0f;
        int releaseStart = 0;
        float halfReleaseMs = -1.0f;
        bool released = false;

        for (int pos = 0; pos < totalSamples; pos += block)
        {
            const int n = std::min (block, totalSamples - pos);

            for (int i = 0; i < n; ++i)
            {
                const bool loud = (pos + i) < loudSamples;
                const float amp = loud ? velvet::dbToGain (-6.0f) : 0.0f;
                const float s = amp * static_cast<float> (std::sin (2.0 * 3.141592653589793 * 1000.0 * (pos + i) / sr));
                l[static_cast<size_t> (i)] = s;
                r[static_cast<size_t> (i)] = s;
            }

            engine.process (l.data(), r.data(), n);

            const float gr = engine.getMaxGainReductionDb();

            if (! released && pos >= loudSamples)
            {
                grAtRelease = gr;
                releaseStart = pos;
                released = true;
            }

            if (released && halfReleaseMs < 0.0f && gr <= grAtRelease * 0.5f)
                halfReleaseMs = static_cast<float> (pos - releaseStart) / static_cast<float> (sr) * 1000.0f;
        }

        check (grAtRelease > 3.0f, "release test reaches meaningful gain reduction");
        check (halfReleaseMs > 40.0f && halfReleaseMs < 160.0f,
               "50% release lands near the 60 ms specification at default response");
    }

    void testPerformance()
    {
        section ("Performance");

        const double sr = 96000.0;
        const int block = 128;
        const int total = static_cast<int> (sr * 10.0);

        auto p = baseParams();
        p.peakReduction = 65.0f;
        p.analog = true;
        p.color = 60.0f;

        velvet::Velvet2Engine engine;
        engine.prepare (sr, block);
        engine.setParams (p);

        std::vector<float> l (block), r (block);
        for (int i = 0; i < block; ++i)
        {
            l[static_cast<size_t> (i)] = 0.3f * static_cast<float> (std::sin (0.05 * i));
            r[static_cast<size_t> (i)] = 0.25f * static_cast<float> (std::sin (0.07 * i));
        }

        const auto start = std::chrono::steady_clock::now();
        for (int pos = 0; pos < total; pos += block)
            engine.process (l.data(), r.data(), block);
        const auto end = std::chrono::steady_clock::now();

        const double seconds = std::chrono::duration<double> (end - start).count();
        const double realtimeRatio = 10.0 / std::max (seconds, 1.0e-9);

        std::printf ("  stereo 96 kHz: %.1fx real-time (engine only, no oversampling)\n", realtimeRatio);
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
        constexpr bool kSanitized = true;
#elif defined(__has_feature)
#   if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
        constexpr bool kSanitized = true;
#   else
        constexpr bool kSanitized = false;
#   endif
#else
        constexpr bool kSanitized = false;
#endif

        // Sanitizer instrumentation dominates the timing, so relax only the
        // throughput budget there; every functional check still runs in full.
        check (realtimeRatio > (kSanitized ? 2.0 : 20.0),
               "engine is comfortably faster than real time");
    }
} // namespace

int main()
{
    // A DAW runs the plugin inside juce::ScopedNoDenormals, which enables
    // flush-to-zero / denormals-are-zero.  Mirror that here so the performance
    // measurement reflects the real host environment.
#if VELVET2_CAN_SET_FTZ
    _MM_SET_FLUSH_ZERO_MODE (_MM_FLUSH_ZERO_ON);
#endif

    std::printf ("VELVET-2 DSP tests\n");

    testStaticCurve();
    testSilenceAndQuiet();
    testCompressionAmount();
    testLeveling();
    testProgramDependentRelease();
    testAttackCharacter();
    testStereoLink();
    testSidechainHpf();
    testGainAndLimits();
    testColouration();
    testSampleRates();
    testRapidAutomation();
    testOversampledRates();
    testNoise();
    testManualBehaviourTargets();
    testPerformance();

    std::printf ("\n%d checks, %d failure(s)\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
