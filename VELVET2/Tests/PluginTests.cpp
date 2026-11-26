/*
    VELVET-2 — Plugin-level tests.

    Instantiates the real AudioProcessor (APVTS, oversampling, latency-compensated
    parallel mix, state serialisation) and runs audio through it without a DAW.
    This is a console app; no editor is created, so no display is required.
*/
#include "../Source/PluginProcessor.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>

extern juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
    int failures = 0;
    int checks = 0;

    void check (bool condition, const char* what)
    {
        ++checks;
        if (! condition)
        {
            ++failures;
            std::printf ("  FAIL  %s\n", what);
        }
    }

    struct Host
    {
        std::unique_ptr<juce::AudioProcessor> processor { createPluginFilter() };
        double sampleRate = 48000.0;
        int blockSize = 256;

        Host (double sr = 48000.0, int block = 256) : sampleRate (sr), blockSize (block)
        {
            processor->setPlayConfigDetails (2, 2, sampleRate, blockSize);
            processor->prepareToPlay (sampleRate, blockSize);
            juce::ScopedNoDenormals noDenormals;
        }

        void set (const char* id, float value)
        {
            auto* velvetProcessor = dynamic_cast<Velvet2AudioProcessor*> (processor.get());

            if (velvetProcessor == nullptr)
                return;

            if (auto* parameter = velvetProcessor->apvts.getParameter (id))
                parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        }

        Velvet2AudioProcessor& velvet()
        {
            return *dynamic_cast<Velvet2AudioProcessor*> (processor.get());
        }

        float render (float frequency, float amplitudeDb, int numBlocks, float* outPeak = nullptr)
        {
            juce::AudioBuffer<float> buffer (2, blockSize);
            const float amp = std::pow (10.0f, amplitudeDb * 0.05f);
            float peak = 0.0f;
            double phase = 0.0;

            for (int b = 0; b < numBlocks; ++b)
            {
                for (int i = 0; i < blockSize; ++i)
                {
                    const float s = amp * static_cast<float> (std::sin (phase));
                    phase += 2.0 * 3.141592653589793 * frequency / sampleRate;
                    buffer.setSample (0, i, s);
                    buffer.setSample (1, i, s);
                }

                juce::MidiBuffer midi;
                processor->processBlock (buffer, midi);

                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < blockSize; ++i)
                    {
                        const float v = buffer.getSample (ch, i);
                        if (! std::isfinite (v))
                            peak = std::numeric_limits<float>::infinity();
                        peak = std::max (peak, std::abs (v));
                    }
            }

            if (outPeak != nullptr)
                *outPeak = peak;

            return peak;
        }
    };
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::printf ("VELVET-2 plugin tests\n");

    {
        Host host;
        auto* velvet = dynamic_cast<Velvet2AudioProcessor*> (host.processor.get());
        check (velvet != nullptr, "createPluginFilter returns Velvet2AudioProcessor");
        check (host.processor->getName() == "VELVET-2", "plugin name");
        check (host.processor->getParameters().size() >= 24, "all parameters registered");
        check (host.processor->getLatencySamples() > 0, "oversampling latency is reported");

        Host quiet;
        for (auto* p : quiet.processor->getParameters())
            p->setValueNotifyingHost (p->getDefaultValue());

        float cleanPeak = 0.0f;
        quiet.render (440.0f, -20.0f, 20, &cleanPeak);
        check (std::isfinite (cleanPeak) && cleanPeak > 0.0f, "audio passes through");

        // Compress and verify gain reduction is happening in the plugin.
        Host comp;
        comp.set (velvet::params::peakReduction, 85.0f);
        comp.set (velvet::params::analog, 0.0f);
        comp.set (velvet::params::oversampling, 1.0f);
        comp.processor->prepareToPlay (comp.sampleRate, comp.blockSize);
        comp.render (700.0f, -3.0f, 40);
        check (comp.velvet().getGainReductionDb() > 1.0f, "plugin applies gain reduction");

        // Makeup gain must raise the output.
        Host gainUp;
        gainUp.set (velvet::params::gain, 12.0f);
        gainUp.set (velvet::params::peakReduction, 0.0f);
        gainUp.set (velvet::params::analog, 0.0f);
        gainUp.processor->prepareToPlay (gainUp.sampleRate, gainUp.blockSize);
        float boosted = 0.0f;
        gainUp.render (440.0f, -30.0f, 10, &boosted);

        Host gainFlat;
        gainFlat.set (velvet::params::peakReduction, 0.0f);
        gainFlat.set (velvet::params::analog, 0.0f);
        gainFlat.processor->prepareToPlay (gainFlat.sampleRate, gainFlat.blockSize);
        float flat = 0.0f;
        gainFlat.render (440.0f, -30.0f, 10, &flat);

        check (boosted > flat * 3.0f, "makeup gain raises the output");

        // Mix must be a unity crossfade: at 100 % the dry path contributes
        // nothing (a regression once summed dry + wet, adding ~6 dB).
        auto resetToDefaults = [] (Host& h)
        {
            for (auto* p : h.processor->getParameters())
                p->setValueNotifyingHost (p->getDefaultValue());
        };

        const float inputPeak = std::pow (10.0f, -20.0f * 0.05f);

        Host wetOnly;
        resetToDefaults (wetOnly);
        wetOnly.set (velvet::params::peakReduction, 0.0f);
        wetOnly.set (velvet::params::analog, 0.0f);
        wetOnly.set (velvet::params::oversampling, 0.0f);
        wetOnly.set (velvet::params::mix, 100.0f);
        wetOnly.processor->prepareToPlay (wetOnly.sampleRate, wetOnly.blockSize);
        const float wetOnlyPeak = wetOnly.render (440.0f, -20.0f, 30);
        check (std::abs (wetOnlyPeak / inputPeak - 1.0f) < 0.05f,
               "100 % mix is pure wet at unity gain");

        Host dryOnly;
        resetToDefaults (dryOnly);
        dryOnly.set (velvet::params::peakReduction, 100.0f);
        dryOnly.set (velvet::params::analog, 0.0f);
        dryOnly.set (velvet::params::oversampling, 0.0f);
        dryOnly.set (velvet::params::mix, 0.0f);
        dryOnly.processor->prepareToPlay (dryOnly.sampleRate, dryOnly.blockSize);
        const float dryOnlyPeak = dryOnly.render (440.0f, -6.0f, 40);
        check (std::abs (dryOnlyPeak / std::pow (10.0f, -6.0f * 0.05f) - 1.0f) < 0.05f,
               "0 % mix passes the dry signal untouched");

        // State persistence.
        Velvet2AudioProcessor saved;
        saved.setPlayConfigDetails (2, 2, 48000.0, 256);
        saved.prepareToPlay (48000.0, 256);

        if (auto* p = saved.apvts.getParameter (velvet::params::peakReduction))
            p->setValueNotifyingHost (p->convertTo0to1 (72.0f));

        juce::MemoryBlock state;
        saved.getStateInformation (state);

        Velvet2AudioProcessor restored;
        restored.setPlayConfigDetails (2, 2, 48000.0, 256);
        restored.prepareToPlay (48000.0, 256);
        restored.setStateInformation (state.getData(), static_cast<int> (state.getSize()));

        check (std::abs (restored.apvts.getRawParameterValue (velvet::params::peakReduction)->load() - 72.0f) < 0.01f,
               "state restores parameters");

        // Preset bank.
        auto& presets = saved.presetManager;
        presets.refresh();
        check (presets.getEntries().size() >= 24, "factory bank is present");

        presets.loadEntry (0);
        const float firstPresetPr = saved.apvts.getRawParameterValue (velvet::params::peakReduction)->load();
        check (firstPresetPr >= 0.0f && firstPresetPr <= 100.0f, "preset load keeps parameters in range");

        presets.next();
        check (presets.getCurrentIndex() == 1, "preset next advances the bank");
        presets.previous();
        check (presets.getCurrentIndex() == 0, "preset previous goes back");

        // A/B comparison.
        saved.selectAB (1);
        check (saved.getActiveAB() == 1, "A/B switches to B");
        saved.selectAB (0);
        check (saved.getActiveAB() == 0, "A/B switches back to A");

        // Rapid automation must stay finite and stable.
        bool finite = true;
        for (int i = 0; i < 200; ++i)
        {
            saved.apvts.getParameter (velvet::params::peakReduction)
                ->setValueNotifyingHost (static_cast<float> (i % 100) * 0.01f);
            saved.apvts.getParameter (velvet::params::mix)
                ->setValueNotifyingHost (static_cast<float> (i % 100) * 0.01f);
            saved.apvts.getParameter (velvet::params::oversampling)
                ->setValueNotifyingHost (i % 2 == 0 ? 0.0f : 1.0f);

            juce::AudioBuffer<float> buffer (2, 256);
            buffer.clear();
            juce::MidiBuffer midi;
            saved.processBlock (buffer, midi);

            for (int ch = 0; ch < 2; ++ch)
                for (int s = 0; s < 256; ++s)
                    if (! std::isfinite (buffer.getSample (ch, s)))
                        finite = false;
        }
        check (finite, "rapid automation and oversampling changes stay finite");

        // Mono and stereo layouts.
        juce::AudioProcessor::BusesLayout monoLayout;
        monoLayout.inputBuses.add (juce::AudioChannelSet::mono());
        monoLayout.outputBuses.add (juce::AudioChannelSet::mono());
        check (saved.isBusesLayoutSupported (monoLayout), "mono layout supported");

        juce::AudioProcessor::BusesLayout mismatched;
        mismatched.inputBuses.add (juce::AudioChannelSet::mono());
        mismatched.outputBuses.add (juce::AudioChannelSet::stereo());
        check (! saved.isBusesLayoutSupported (mismatched), "mismatched layouts rejected");
    }

    {
        // Every supported sample rate / buffer size combination must be stable.
        for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        {
            for (int block : { 32, 64, 128, 256, 512, 1024 })
            {
                Host host (sr, block);
                host.set (velvet::params::peakReduction, 60.0f);
                host.set (velvet::params::analog, 1.0f);
                float peak = 0.0f;
                host.render (1000.0f, -6.0f, 6, &peak);
                check (std::isfinite (peak), "all rates and buffer sizes are stable");
            }
        }
    }

    std::printf ("\n%d checks, %d failure(s)\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
