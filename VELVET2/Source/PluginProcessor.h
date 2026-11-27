/*
    VELVET-2 — PluginProcessor.h

    Host-facing wrapper: parameter tree, oversampling, latency compensation,
    parallel mix and metering.  All audio work is delegated to Velvet2Engine.
*/
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "DSP/Velvet2Engine.h"
#include "DSP/Metering.h"
#include "Parameters.h"
#include "Presets/PresetManager.h"

#include <array>
#include <memory>
#include <vector>

class Velvet2AudioProcessor final : public juce::AudioProcessor
{
public:
    Velvet2AudioProcessor();
    ~Velvet2AudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==============================================================================
    const juce::String getName() const override { return "VELVET-2"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.02; }

    //==============================================================================
    // The preset bank is exposed through the editor and through state, not as host
    // programs. Reporting one nameless program made the VST3 SDK validator fail its
    // program scan ("Program 000: has no name"), so report none.
    int getNumPrograms() override { return 0; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    velvet::PresetManager presetManager;
    velvet::Metering metering;

    // A/B comparison ------------------------------------------------------------
    void selectAB (int slot);
    int getActiveAB() const noexcept { return activeAB; }

    void undo();
    void redo();
    bool canUndo() const;
    bool canRedo() const;

    // Meter values for the editor ----------------------------------------------
    float getGainReductionDb() const noexcept { return metering.gainReductionDb(); }
    float getInputLevelDb() const noexcept { return metering.inputLevelDb(); }
    float getOutputLevelDb() const noexcept { return metering.outputLevelDb(); }
    bool isCompressing() const noexcept { return metering.isActive(); }

    /** Static curve data for the Advanced panel graph. */
    velvet::CompressionCurve::Settings getCurveSettings() const;

    double getCurrentSampleRate() const noexcept { return currentSampleRate; }

private:
    velvet::EngineParams readEngineParams() const;
    void rebuildOversamplers (int maxBlockSize);
    void updateLatency();

    /** Processes one block no larger than the size prepared in prepareToPlay. */
    void processChunk (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

    // One engine per oversampling ratio, prepared up front so that changing the
    // oversampling factor never allocates or resets state on the audio thread.
    std::array<velvet::Velvet2Engine, 4> engines;
    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 4> oversamplers; // Off, 2x, 4x, 8x

    juce::AudioBuffer<float> wetBuffer;
    std::array<std::vector<float>, 2> dryRing;
    int dryWriteIndex = 0;
    int currentLatency = 0;
    int maxDelaySamples = 0;

    juce::SmoothedValue<float> outputGainSmoother;
    juce::SmoothedValue<float> mixSmoother;

    juce::ValueTree abSlots[2];
    int activeAB = 0;

    double currentSampleRate = 44100.0;
    int maxBlock = 512;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Velvet2AudioProcessor)
};
