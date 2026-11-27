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

    //==========================================================================
    // Host-simulation checks: what a DAW relies on (PDC, block-size changes,
    // oversampling switching, editor sizing).
    //==========================================================================
    {
        struct Sim
        {
            Velvet2AudioProcessor processor;
            double sampleRate;
            int blockSize;

            Sim (double sr, int block, float oversampling, float mix)
                : sampleRate (sr), blockSize (block)
            {
                for (auto* p : processor.getParameters())
                    p->setValueNotifyingHost (p->getDefaultValue());

                set (velvet::params::peakReduction, 0.0f);
                set (velvet::params::analog, 0.0f);
                set (velvet::params::gain, 0.0f);
                set (velvet::params::mix, mix);
                set (velvet::params::oversampling, oversampling);

                processor.setPlayConfigDetails (2, 2, sampleRate, blockSize);
                processor.prepareToPlay (sampleRate, blockSize);
            }

            void set (const char* id, float value)
            {
                if (auto* p = processor.apvts.getParameter (id))
                    p->setValueNotifyingHost (p->convertTo0to1 (value));
            }
        };

        struct Measurement
        {
            int peakIndex = 0;
            float peak = 0.0f;
        };

        auto measureImpulse = [] (Velvet2AudioProcessor& processor, int blockSize, int length)
        {
            Measurement m;
            std::vector<float> out (static_cast<size_t> (length), 0.0f);
            juce::AudioBuffer<float> buffer (2, blockSize);
            juce::MidiBuffer midi;
            bool impulseSent = false;

            for (int position = 0; position < length; position += blockSize)
            {
                buffer.clear();

                if (! impulseSent)
                {
                    buffer.setSample (0, 0, 1.0f);
                    buffer.setSample (1, 0, 1.0f);
                    impulseSent = true;
                }

                processor.processBlock (buffer, midi);

                for (int i = 0; i < blockSize; ++i)
                    out[static_cast<size_t> (position + i)] = buffer.getSample (0, i);
            }

            for (size_t i = 0; i < out.size(); ++i)
            {
                if (std::abs (out[i]) > m.peak)
                {
                    m.peak = std::abs (out[i]);
                    m.peakIndex = static_cast<int> (i);
                }
            }

            return m;
        };

        std::printf ("\nPDC: reported latency vs measured impulse delay\n");

        for (int os = 0; os <= 3; ++os)
        {
            Sim sim (48000.0, 256, static_cast<float> (os), 100.0f);
            const int latency = sim.processor.getLatencySamples();
            const int length = ((latency + 512) / 256 + 1) * 256;
            const auto m = measureImpulse (sim.processor, 256, length);

            std::printf ("  oversampling %dx: reported %d, measured %d\n",
                         1 << os, latency, m.peakIndex);

            check (std::abs (m.peakIndex - latency) <= 1,
                   "reported latency matches the measured wet-path delay");
        }

        std::printf ("\nDry/wet alignment at the reported latency\n");

        for (int os = 0; os <= 3; ++os)
        {
            Sim dryOnly (48000.0, 256, static_cast<float> (os), 0.0f);
            Sim wetOnly (48000.0, 256, static_cast<float> (os), 100.0f);
            Sim mixed   (48000.0, 256, static_cast<float> (os), 50.0f);

            const int latency = wetOnly.processor.getLatencySamples();
            const int length = ((latency + 512) / 256 + 1) * 256;

            const auto d = measureImpulse (dryOnly.processor, 256, length);
            const auto w = measureImpulse (wetOnly.processor, 256, length);
            const auto mx = measureImpulse (mixed.processor, 256, length);

            std::printf ("  oversampling %dx: dry %d, wet %d, mixed %d (peak %.3f)\n",
                         1 << os, d.peakIndex, w.peakIndex, mx.peakIndex, mx.peak);

            check (std::abs (d.peakIndex - latency) <= 1, "dry path is delayed to the reported latency");
            check (std::abs (w.peakIndex - d.peakIndex) <= 1, "dry and wet peaks align");
            check (std::abs (mx.peakIndex - latency) <= 1 && mx.peak > 0.85f,
                   "50 % mix sums in phase instead of comb filtering");
        }

        std::printf ("\nOversampling switch during playback\n");
        {
            Sim sim (48000.0, 256, 0.0f, 50.0f);
            sim.set (velvet::params::peakReduction, 60.0f);
            sim.set (velvet::params::analog, 1.0f);
            sim.processor.prepareToPlay (sim.sampleRate, sim.blockSize);

            const int order[] = { 0, 1, 2, 3, 0 };
            int latencies[5] = { 0, 0, 0, 0, 0 };
            bool finite = true;
            float peak = 0.0f;
            double phase = 0.0;

            juce::AudioBuffer<float> buffer (2, 256);
            juce::MidiBuffer midi;

            for (int stage = 0; stage < 5; ++stage)
            {
                sim.set (velvet::params::oversampling, static_cast<float> (order[stage]));

                for (int b = 0; b < 8; ++b)
                {
                    for (int i = 0; i < 256; ++i)
                    {
                        const float s = 0.4f * static_cast<float> (std::sin (phase));
                        phase += 2.0 * 3.141592653589793 * 1000.0 / 48000.0;
                        buffer.setSample (0, i, s);
                        buffer.setSample (1, i, s);
                    }

                    sim.processor.processBlock (buffer, midi);

                    for (int ch = 0; ch < 2; ++ch)
                        for (int i = 0; i < 256; ++i)
                        {
                            const float v = buffer.getSample (ch, i);

                            if (! std::isfinite (v))
                                finite = false;

                            peak = std::max (peak, std::abs (v));
                        }

                    if (b == 0)
                        latencies[stage] = sim.processor.getLatencySamples();
                }

                std::printf ("  stage %d (%dx): reported latency %d\n",
                             stage, 1 << order[stage], latencies[stage]);
            }

            check (latencies[0] == 0, "oversampling off reports zero latency");
            check (latencies[1] > 0 && latencies[2] > latencies[1] && latencies[3] > latencies[2],
                   "latency grows with the oversampling factor");
            check (latencies[4] == 0, "switching back to off restores zero latency");
            check (finite && peak < 4.0f, "switching oversampling during playback stays stable");
        }

        std::printf ("\nHost block-size changes\n");
        {
            auto render = [] (Velvet2AudioProcessor& processor, int blockSize)
            {
                const int total = 4096;
                std::vector<float> out (static_cast<size_t> (total), 0.0f);
                juce::AudioBuffer<float> buffer (2, blockSize);
                juce::MidiBuffer midi;
                double phase = 0.0;

                for (int position = 0; position < total; position += blockSize)
                {
                    for (int i = 0; i < blockSize; ++i)
                    {
                        const float s = 0.3f * static_cast<float> (std::sin (phase));
                        phase += 2.0 * 3.141592653589793 * 1000.0 / 48000.0;
                        buffer.setSample (0, i, s);
                        buffer.setSample (1, i, s);
                    }

                    processor.processBlock (buffer, midi);

                    for (int i = 0; i < blockSize; ++i)
                        out[static_cast<size_t> (position + i)] = buffer.getSample (0, i);
                }

                return out;
            };

            // Both instances are prepared exactly the same way; only the block
            // size the "host" delivers afterwards differs.  4096 is also 8x the
            // size agreed in prepareToPlay, which is the re-blocking case.
            auto configure = [] (Sim& sim)
            {
                sim.set (velvet::params::peakReduction, 55.0f);
                sim.set (velvet::params::analog, 1.0f);
                sim.processor.prepareToPlay (sim.sampleRate, sim.blockSize);
            };

            auto compare = [&] (const std::vector<float>& a, const std::vector<float>& b, bool& finite)
            {
                float maxDifference = 0.0f;

                for (size_t i = 0; i < a.size(); ++i)
                {
                    if (! std::isfinite (b[i]))
                        finite = false;

                    maxDifference = std::max (maxDifference, std::abs (a[i] - b[i]));
                }

                return maxDifference;
            };

            bool finite = true;

            {
                Sim oneCall (48000.0, 256, 2.0f, 50.0f);
                Sim chunked (48000.0, 256, 2.0f, 50.0f);
                configure (oneCall);
                configure (chunked);

                const auto a = render (oneCall.processor, 4096);
                const auto b = render (chunked.processor, 256);
                const float difference = compare (a, b, finite);

                std::printf ("  one 4096-sample call vs 16 calls of 256: max difference %.3g\n",
                             static_cast<double> (difference));

                check (finite, "a block larger than prepareToPlay stays finite");
                check (difference == 0.0f, "splitting an oversized block matches the prepared block size exactly");
            }

            {
                Sim smallOff (48000.0, 256, 0.0f, 50.0f);
                Sim largeOff (48000.0, 256, 0.0f, 50.0f);
                configure (smallOff);
                configure (largeOff);

                const auto a = render (smallOff.processor, 64);
                const auto b = render (largeOff.processor, 4096);
                const float difference = compare (a, b, finite);

                std::printf ("  oversampling off, 64 vs 4096: max difference %.3g\n",
                             static_cast<double> (difference));

                check (difference == 0.0f, "output is independent of the host block size without oversampling");
            }

            {
                Sim small (48000.0, 256, 2.0f, 50.0f);
                Sim large (48000.0, 256, 2.0f, 50.0f);
                configure (small);
                configure (large);

                const auto a = render (small.processor, 64);
                const auto b = render (large.processor, 4096);
                const float difference = compare (a, b, finite);

                // The oversampler's FIR is evaluated with block-dependent SIMD
                // grouping, so the grouping changes the last bits only.
                std::printf ("  oversampling 2x, 64 vs 4096: max difference %.3g (%.1f dBFS at peak %.2f)\n",
                             static_cast<double> (difference),
                             20.0 * std::log10 (std::max (1.0e-12f, difference)), 0.3);

                check (difference < 1.0e-4f, "oversampled output varies only at rounding level with block size");
            }
        }

        std::printf ("\nSample-rate change without a new instance\n");
        {
            Sim sim (44100.0, 128, 2.0f, 100.0f);
            sim.processor.prepareToPlay (96000.0, 512);

            const int latency = sim.processor.getLatencySamples();
            const int length = ((latency + 1024) / 512 + 1) * 512;
            const auto m = measureImpulse (sim.processor, 512, length);

            std::printf ("  96 kHz: reported %d, measured %d\n", latency, m.peakIndex);

            check (std::abs (m.peakIndex - latency) <= 1,
                   "latency is re-reported correctly after a sample-rate change");
        }

        std::printf ("\nEditor opening and resize constraints\n");
        {
            Velvet2AudioProcessor processor;
            processor.setPlayConfigDetails (2, 2, 48000.0, 256);
            processor.prepareToPlay (48000.0, 256);

            std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

            check (editor != nullptr, "editor can be created");

            if (editor != nullptr)
            {
                check (editor->getWidth() == 1000 && editor->getHeight() == 560,
                       "editor opens at its default 1000 x 560");

                auto* constrainer = editor->getConstrainer();
                check (constrainer != nullptr, "editor exposes a resize constrainer to the host");

                if (constrainer != nullptr)
                {
                    check (constrainer->getMinimumWidth() == 760 && constrainer->getMinimumHeight() == 440,
                           "minimum editor size is 760 x 440");
                    check (constrainer->getMaximumWidth() == 1600 && constrainer->getMaximumHeight() == 1000,
                           "maximum editor size is 1600 x 1000");

                    // This is the sequence a host/window performs when the user
                    // drags the plug-in window: constrain the requested size,
                    // then apply it.
                    auto hostResize = [&] (int width, int height)
                    {
                        juce::Rectangle<int> bounds (0, 0, width, height);
                        constrainer->checkBounds (bounds, editor->getBounds(),
                                                  juce::Rectangle<int> (0, 0, 8000, 8000),
                                                  false, false, false, false);
                        constrainer->applyBoundsToComponent (*editor, bounds);
                    };

                    hostResize (100, 100);
                    check (editor->getWidth() == 760 && editor->getHeight() == 440,
                           "host resize below the minimum is clamped");

                    hostResize (4000, 4000);
                    check (editor->getWidth() == 1600 && editor->getHeight() == 1000,
                           "host resize above the maximum is clamped");

                    hostResize (1120, 630);
                    check (editor->getWidth() == 1120 && editor->getHeight() == 630,
                           "host resize within the limits is honoured");

                    check (editor->getChildComponent (0) != nullptr
                               && editor->getChildComponent (0)->getBounds() == editor->getLocalBounds(),
                           "panel follows the resized editor");
                }
            }
        }
    }

    std::printf ("\n%d checks, %d failure(s)\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
