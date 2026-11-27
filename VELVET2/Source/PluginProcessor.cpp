#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    namespace vp = velvet::params;

    constexpr int maxDryDelaySamples = 8192;
}

Velvet2AudioProcessor::Velvet2AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "VELVET2", vp::createLayout()),
      presetManager (apvts)
{
    // Both A/B slots start from the same, fully initialised state.
    abSlots[0] = apvts.copyState();
    abSlots[1] = abSlots[0].createCopy();

    metering.prepare (currentSampleRate);
}

Velvet2AudioProcessor::~Velvet2AudioProcessor() = default;

//==============================================================================
bool Velvet2AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut)
        return false;

    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

void Velvet2AudioProcessor::rebuildOversamplers (int maxBlockSize)
{
    oversamplers[0].reset();

    // The JUCE factor argument is 2^factor, so 1 => 2x, 2 => 4x, 3 => 8x.
    for (int stage = 1; stage <= 3; ++stage)
    {
        oversamplers[static_cast<size_t> (stage)] =
            std::make_unique<juce::dsp::Oversampling<float>> (
                2, static_cast<size_t> (stage),
                juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
                true,   // maximum quality
                true);  // integer latency so the dry path aligns exactly

        oversamplers[static_cast<size_t> (stage)]->initProcessing (static_cast<size_t> (maxBlockSize));
    }
}

void Velvet2AudioProcessor::updateLatency()
{
    const int index = juce::jlimit (0, 3, static_cast<int> (*apvts.getRawParameterValue (vp::oversampling)));

    if (auto* os = oversamplers[static_cast<size_t> (index)].get())
        currentLatency = juce::roundToInt (os->getLatencyInSamples());
    else
        currentLatency = 0;

    currentLatency = juce::jlimit (0, maxDryDelaySamples - 1, currentLatency);
    setLatencySamples (currentLatency);
}

void Velvet2AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    maxBlock = juce::jmax (1, samplesPerBlock);

    // Prepare one engine per oversampling ratio (1x, 2x, 4x, 8x).
    for (int i = 0; i < 4; ++i)
    {
        const double factor = static_cast<double> (1 << i);
        engines[static_cast<size_t> (i)].prepare (currentSampleRate * factor,
                                                  maxBlock * (1 << i));
        engines[static_cast<size_t> (i)].reset();
    }

    wetBuffer.setSize (2, maxBlock, false, false, true);

    for (auto& ring : dryRing)
    {
        ring.assign (static_cast<size_t> (maxDryDelaySamples), 0.0f);
    }

    dryWriteIndex = 0;

    outputGainSmoother.reset (currentSampleRate, 0.02);
    mixSmoother.reset (currentSampleRate, 0.02);

    mixSmoother.setCurrentAndTargetValue (
        juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue (vp::mix)->load() * 0.01f));
    outputGainSmoother.setCurrentAndTargetValue (
        velvet::dbToGain (apvts.getRawParameterValue (vp::output)->load()));

    rebuildOversamplers (maxBlock);
    updateLatency();

    metering.prepare (currentSampleRate);
    metering.setBallistics (static_cast<int> (*apvts.getRawParameterValue (vp::ballistics)));
}

void Velvet2AudioProcessor::releaseResources()
{
    // Oversamplers keep their memory so a re-prepare at the same size is free.
}

//==============================================================================
velvet::EngineParams Velvet2AudioProcessor::readEngineParams() const
{
    auto raw = [this] (const char* id) -> float
    {
        if (auto* value = apvts.getRawParameterValue (id))
            return value->load();

        return 0.0f;
    };

    velvet::EngineParams p;
    p.peakReduction    = raw (vp::peakReduction);
    p.makeupGainDb     = raw (vp::gain);
    p.limitMode        = raw (vp::mode) > 0.5f;
    p.inputGainDb      = raw (vp::input);
    p.color            = raw (vp::color);
    p.analog           = raw (vp::analog) > 0.5f;
    p.stereoLink       = raw (vp::stereoLink);
    p.scHpfEnabled     = raw (vp::scHpfEnabled) > 0.5f;
    p.scHpfHz          = raw (vp::scHpfFreq);
    p.opticalResponse  = raw (vp::opticalResponse);
    p.releaseCharacter = raw (vp::releaseCharacter);
    p.kneeDb           = raw (vp::knee);
    p.detectorMode     = static_cast<int> (raw (vp::detectorMode));
    p.tubeDrive        = raw (vp::tubeDrive);
    p.transformer      = raw (vp::transformer);
    p.noiseEnabled     = raw (vp::noiseEnabled) > 0.5f;
    p.noiseAmount      = raw (vp::noiseAmount);
    p.humAmount        = raw (vp::humAmount);
    p.headroomDb       = vp::headroomDbForIndex (static_cast<int> (raw (vp::headroom)));
    return p;
}

void Velvet2AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalSamples = buffer.getNumSamples();

    if (totalSamples <= 0)
        return;

    // Some hosts re-block audio without calling prepareToPlay again (offline
    // rendering, freeze, plug-in graph re-blocking), so a block can arrive that
    // is larger than the size negotiated earlier.  Chunking keeps every call
    // inside the buffers and upsamplers that prepareToPlay sized, so the audio
    // thread never resizes a buffer and the oversampler is never overrun.
    const int chunkSize = juce::jmax (1, maxBlock);

    for (int offset = 0; offset < totalSamples; offset += chunkSize)
        processChunk (buffer, offset, juce::jmin (chunkSize, totalSamples - offset));

    metering.publish();
}

void Velvet2AudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    const int numChannels = buffer.getNumChannels();

    const int osIndex = juce::jlimit (0, 3, static_cast<int> (*apvts.getRawParameterValue (vp::oversampling)));
    auto& engine = engines[static_cast<size_t> (osIndex)];
    const int factor = 1 << osIndex;
    auto* oversampler = oversamplers[static_cast<size_t> (osIndex)].get();

    engine.setParams (readEngineParams());

    if (const int latency = oversampler != nullptr
                                ? juce::roundToInt (oversampler->getLatencyInSamples())
                                : 0;
        latency != currentLatency)
    {
        currentLatency = juce::jlimit (0, maxDryDelaySamples - 1, latency);
        setLatencySamples (currentLatency);
    }

    // Mono is duplicated so the engine always works on a stereo frame.
    for (int ch = 0; ch < 2; ++ch)
    {
        const int sourceChannel = juce::jmin (ch, numChannels - 1);
        wetBuffer.copyFrom (ch, 0, buffer, juce::jmax (0, sourceChannel), startSample, numSamples);
    }

    if (oversampler != nullptr)
    {
        juce::dsp::AudioBlock<float> block (wetBuffer);
        auto baseBlock = block.getSubBlock (0, static_cast<size_t> (numSamples));
        auto upsampled = oversampler->processSamplesUp (baseBlock);

        engine.process (upsampled.getChannelPointer (0),
                        upsampled.getChannelPointer (1),
                        static_cast<int> (upsampled.getNumSamples()));

        oversampler->processSamplesDown (baseBlock);
    }
    else
    {
        engine.process (wetBuffer.getWritePointer (0), wetBuffer.getWritePointer (1), numSamples);
    }

    // Parallel mix + output level at the base rate.
    const float mixTarget = juce::jlimit (0.0f, 1.0f,
                                          apvts.getRawParameterValue (vp::mix)->load() * 0.01f);
    const float outTarget = velvet::dbToGain (apvts.getRawParameterValue (vp::output)->load());

    mixSmoother.setTargetValue (mixTarget);
    outputGainSmoother.setTargetValue (outTarget);

    // Straight, unity-gain crossfade between the latency-aligned dry signal and
    // the wet path.  (A previous revision trimmed the dry signal by the gain
    // reduction, which summed extra dry signal at 100 % Mix.)
    const float* wetL = wetBuffer.getReadPointer (0);
    const float* wetR = wetBuffer.getReadPointer (1);
    const float* grBuffer = engine.getGainReductionBuffer();
    const int grSize = engine.getGainReductionBufferSize();

    auto* outL = buffer.getWritePointer (0, startSample);
    auto* outR = numChannels > 1 ? buffer.getWritePointer (1, startSample) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = outL[i];
        const float dryR = outR != nullptr ? outR[i] : dryL;

        dryRing[0][static_cast<size_t> (dryWriteIndex)] = dryL;
        dryRing[1][static_cast<size_t> (dryWriteIndex)] = dryR;

        int readIndex = dryWriteIndex - currentLatency;
        if (readIndex < 0)
            readIndex += maxDryDelaySamples;

        const float delayedL = dryRing[0][static_cast<size_t> (readIndex)];
        const float delayedR = dryRing[1][static_cast<size_t> (readIndex)];

        dryWriteIndex = (dryWriteIndex + 1) % maxDryDelaySamples;

        const float mix = mixSmoother.getNextValue();
        const float dryGain = 1.0f - mix;
        const float outGain = outputGainSmoother.getNextValue();

        float l = delayedL * dryGain + wetL[i] * mix;
        float r = delayedR * dryGain + wetR[i] * mix;

        l = velvet::sanitise (l * outGain);
        r = velvet::sanitise (r * outGain);

        const int grIndex = grSize > 0 ? juce::jmin (grSize - 1, i * factor) : 0;
        metering.process (dryL, dryR, l, r, grSize > 0 ? grBuffer[grIndex] : 0.0f);

        outL[i] = l;
        if (outR != nullptr)
            outR[i] = r;
    }
}

//==============================================================================
juce::AudioProcessorEditor* Velvet2AudioProcessor::createEditor()
{
    return new Velvet2AudioProcessorEditor (*this);
}

//==============================================================================
void Velvet2AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presetManager.getCurrentName(), nullptr);
    state.setProperty ("abSlot", activeAB, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Velvet2AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml == nullptr)
        return;

    auto tree = juce::ValueTree::fromXml (*xml);

    if (! tree.isValid() || ! tree.hasType (apvts.state.getType()))
        return;

    presetManager.setCurrentName (tree.getProperty ("presetName", "Init").toString());
    activeAB = juce::jlimit (0, 1, static_cast<int> (tree.getProperty ("abSlot", 0)));

    apvts.replaceState (tree);
    undoManager.clearUndoHistory();

    abSlots[0] = apvts.copyState();
    abSlots[1] = abSlots[0].createCopy();

    // Refresh the browser so the restored preset name is shown.
    presetManager.refresh();
}

//==============================================================================
void Velvet2AudioProcessor::selectAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);

    if (slot == activeAB)
        return;

    abSlots[activeAB] = apvts.copyState();

    if (abSlots[slot].isValid())
        apvts.replaceState (abSlots[slot]);
    else
        abSlots[slot] = apvts.copyState();

    activeAB = slot;
}

void Velvet2AudioProcessor::undo()
{
    if (undoManager.canUndo())
        undoManager.undo();
}

void Velvet2AudioProcessor::redo()
{
    if (undoManager.canRedo())
        undoManager.redo();
}

bool Velvet2AudioProcessor::canUndo() const
{
    return undoManager.canUndo();
}

bool Velvet2AudioProcessor::canRedo() const
{
    return undoManager.canRedo();
}

//==============================================================================
// Required by the JUCE VST3 / AU / Standalone wrappers.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Velvet2AudioProcessor();
}

velvet::CompressionCurve::Settings Velvet2AudioProcessor::getCurveSettings() const
{
    velvet::CompressionCurve::Settings s;
    s.peakReduction01 = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue (vp::peakReduction)->load() * 0.01f);
    s.limitMode = apvts.getRawParameterValue (vp::mode)->load() > 0.5f;
    s.kneeDb = apvts.getRawParameterValue (vp::knee)->load();
    return s;
}
