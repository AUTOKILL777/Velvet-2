/*
    VELVET-2 — Velvet2Engine.h

    The complete wet signal path, independent of JUCE and of the host:

        input trim -> sidechain HPF -> detector -> optical GR -> tube ->
        transformer -> output stage -> noise -> makeup gain

    The processor runs this engine inside an oversampling wrapper, then applies
    Output level and the parallel mix at the base sample rate.

    Nothing here allocates in process(); buffers are sized in prepare().
*/
#pragma once

#include "Metering.h"
#include "OpticalCompressor.h"
#include "OutputStage.h"
#include "SidechainFilter.h"
#include "TransformerModel.h"
#include "TubeModel.h"
#include "VelvetMath.h"

#include <vector>

namespace velvet
{
    struct EngineParams
    {
        float peakReduction   = 35.0f;   // %
        float makeupGainDb    = 0.0f;    // -24 .. +36
        bool  limitMode       = false;
        float inputGainDb     = 0.0f;    // -24 .. +24
        float color           = 25.0f;   // 0..100
        bool  analog          = true;
        float stereoLink      = 100.0f;  // 0..100
        bool  scHpfEnabled    = false;
        float scHpfHz         = 90.0f;
        float opticalResponse = 50.0f;   // 0..100
        float releaseCharacter = 50.0f;  // 0..100
        float kneeDb          = 8.0f;
        int   detectorMode    = 2;       // 0 peak, 1 rms, 2 hybrid
        float tubeDrive       = 30.0f;   // 0..100
        float transformer     = 25.0f;   // 0..100
        bool  noiseEnabled    = false;
        float noiseAmount     = 10.0f;   // 0..100
        float humAmount       = 5.0f;    // 0..100
        float headroomDb      = 12.0f;
    };

    class Velvet2Engine
    {
    public:
        void prepare (double sampleRate, int maxBlockSize);
        void reset();

        /** Copies parameters into the engine; safe to call every block. */
        void setParams (const EngineParams& newParams) noexcept;

        /** Processes the wet path in place. right may be null for mono. */
        void process (float* left, float* right, int numSamples) noexcept;

        float getMaxGainReductionDb() const noexcept { return lastGrDb; }
        const float* getGainReductionBuffer() const noexcept { return grBuffer.data(); }
        int getGainReductionBufferSize() const noexcept { return static_cast<int> (grBuffer.size()); }

        double getSampleRate() const noexcept { return currentSampleRate; }

    private:
        void updateModelSettings() noexcept;

        OpticalCompressor compressor;
        SidechainFilter   sidechain;
        TubeModel         tube;
        TransformerModel  transformer;
        OutputStage       outputStage;

        OnePoleSmoother inputGainSmoother;
        OnePoleSmoother makeupSmoother;
        OnePoleLowpass  noiseTone[2];
        NoiseSource     noiseGen[2];

        EngineParams params {};
        EngineParams applied {};

        std::vector<float> grBuffer;
        double currentSampleRate = 44100.0;
        float lastGrDb = 0.0f;

        double humPhase = 0.0;
        float humIncrement = 0.0f;
        float colorSmoothed = 0.0f;

        // Counts down to the next 16-sample colour update.  It has to survive
        // between process() calls, otherwise the update rate would follow the
        // host's block size instead of the sample rate.
        int samplesUntilControlUpdate = 0;

        bool prepared = false;
        std::uint32_t noiseSeed = 0x51ED270Bu;
    };
} // namespace velvet
