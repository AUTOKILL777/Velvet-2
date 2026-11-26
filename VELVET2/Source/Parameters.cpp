#include "Parameters.h"

namespace velvet::params
{
    namespace
    {
        juce::String formatPercent (float v, int)
        {
            return juce::String (juce::roundToInt (v)) + " %";
        }

        juce::String formatDb (float v, int)
        {
            const int decimals = std::abs (v) < 10.0f ? 1 : 0;
            return juce::String (v, decimals) + " dB";
        }

        juce::String formatSignedDb (float v, int maxLength)
        {
            auto text = formatDb (v, maxLength);
            if (v > 0.0f)
                text = "+" + text;
            return text;
        }

        juce::String formatHz (float v, int)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz"
                                : juce::String (juce::roundToInt (v)) + " Hz";
        }

        juce::String formatDbShort (float v, int)
        {
            return juce::String (v, 0) + " dB";
        }

        std::unique_ptr<juce::AudioParameterFloat> floatParam (const juce::String& id,
                                                               const juce::String& name,
                                                               juce::NormalisableRange<float> range,
                                                               float defaultValue,
                                                               const juce::String& label,
                                                               juce::AudioParameterFloatAttributes attrs)
        {
            return std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { id, 1 }, name, range, defaultValue,
                attrs.withLabel (label));
        }

        juce::AudioParameterFloatAttributes withFormatter (std::function<juce::String (float, int)> f)
        {
            return juce::AudioParameterFloatAttributes().withStringFromValueFunction (std::move (f));
        }
    } // namespace

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        layout.add (floatParam (peakReduction, "Peak Reduction",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 35.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (floatParam (gain, "Gain",
                                juce::NormalisableRange<float> (-24.0f, 36.0f, 0.01f), 0.0f, "dB",
                                withFormatter (formatSignedDb)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { mode, 1 }, "Mode",
            juce::StringArray { "Compress", "Limit" }, 0));

        layout.add (floatParam (input, "Input",
                                juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, "dB",
                                withFormatter (formatSignedDb)));

        layout.add (floatParam (output, "Output",
                                juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, "dB",
                                withFormatter (formatSignedDb)));

        layout.add (floatParam (mix, "Mix",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 100.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { analog, 1 }, "Analog", true));

        layout.add (floatParam (color, "Color",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 25.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (floatParam (stereoLink, "Stereo Link",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 100.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { scHpfEnabled, 1 }, "Sidechain HPF", false));

        layout.add (floatParam (scHpfFreq, "Sidechain Freq",
                                juce::NormalisableRange<float> (20.0f, 500.0f, 0.1f, 0.55f), 90.0f, "Hz",
                                withFormatter (formatHz)));

        layout.add (floatParam (opticalResponse, "Optical Response",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 50.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (floatParam (releaseCharacter, "Release Character",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 50.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (floatParam (knee, "Knee",
                                juce::NormalisableRange<float> (0.0f, 24.0f, 0.01f), 8.0f, "dB",
                                withFormatter (formatDbShort)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { detectorMode, 1 }, "Detector",
            juce::StringArray { "Peak", "RMS", "Hybrid" }, 2));

        layout.add (floatParam (tubeDrive, "Tube Drive",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 30.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (floatParam (transformer, "Transformer",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 25.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { noiseEnabled, 1 }, "Analog Noise", false));

        layout.add (floatParam (noiseAmount, "Noise Amount",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 10.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (floatParam (humAmount, "Hum Amount",
                                juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 5.0f, "%",
                                withFormatter (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { oversampling, 1 }, "Oversampling",
            juce::StringArray { "Off", "2x", "4x", "8x" }, 1));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { headroom, 1 }, "Internal Headroom",
            juce::StringArray { "6 dB", "12 dB", "18 dB", "24 dB" }, 1));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { ballistics, 1 }, "Meter Ballistics",
            juce::StringArray { "Slow", "Medium", "Fast" }, 1));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { meterMode, 1 }, "Meter Mode",
            juce::StringArray { "Gain Reduction", "Output", "Input" }, 0));

        return layout;
    }

    juce::String displayName (const juce::String& id)
    {
        if (id == peakReduction)    return "PEAK REDUCTION";
        if (id == gain)             return "GAIN";
        if (id == mode)             return "MODE";
        if (id == input)            return "INPUT";
        if (id == output)           return "OUTPUT";
        if (id == mix)              return "MIX";
        if (id == analog)           return "ANALOG";
        if (id == color)            return "COLOR";
        if (id == stereoLink)       return "STEREO LINK";
        if (id == scHpfEnabled)     return "SIDECHAIN HPF";
        if (id == scHpfFreq)        return "SC FREQ";
        if (id == opticalResponse)  return "OPTICAL RESPONSE";
        if (id == releaseCharacter) return "RELEASE";
        if (id == knee)             return "KNEE";
        if (id == detectorMode)     return "DETECTOR";
        if (id == tubeDrive)        return "TUBE DRIVE";
        if (id == transformer)      return "TRANSFORMER";
        if (id == noiseEnabled)     return "NOISE";
        if (id == noiseAmount)      return "NOISE AMT";
        if (id == humAmount)        return "HUM AMT";
        if (id == oversampling)     return "OVERSAMPLING";
        if (id == headroom)         return "HEADROOM";
        if (id == ballistics)       return "BALLISTICS";
        if (id == meterMode)        return "METER";
        return id;
    }

    juce::String tooltip (const juce::String& id)
    {
        if (id == peakReduction)    return "Controls the intensity of optical gain reduction.";
        if (id == gain)             return "Compensates for compression and controls output-stage level.";
        if (id == mode)             return "Compress: gentle musical leveling.  Limit: firmer peak control.";
        if (id == input)            return "Drives the optical circuit.  Higher input means more compression and colour.";
        if (id == output)           return "Final output level.";
        if (id == mix)              return "Blends the compressed signal with the original signal.";
        if (id == analog)           return "Enables tube, transformer and output-stage colouration.";
        if (id == color)            return "Controls analog-inspired harmonic coloration.";
        if (id == stereoLink)       return "Links left and right gain reduction.  0% is dual mono, 100% is fully linked.";
        if (id == scHpfEnabled)     return "High-pass filters the detector so bass does not trigger compression.";
        if (id == scHpfFreq)        return "Sidechain high-pass frequency.";
        if (id == opticalResponse)  return "Adjusts how quickly the optical element reacts.";
        if (id == releaseCharacter) return "Shapes the program-dependent release: tight and fast, or long and smooth.";
        if (id == knee)             return "Width of the soft knee in dB.";
        if (id == detectorMode)     return "Detector response: peak, RMS, or a musical hybrid.";
        if (id == tubeDrive)        return "Push into the tube stage for extra harmonics.";
        if (id == transformer)      return "Amount of transformer-style low-frequency density.";
        if (id == noiseEnabled)     return "Adds subtle analog noise and hum.  Off by default.";
        if (id == noiseAmount)      return "Analog noise level.";
        if (id == humAmount)        return "Mains hum level.";
        if (id == oversampling)     return "Oversampling for the nonlinear analog stages.";
        if (id == headroom)         return "Internal headroom before the analog stages.  More headroom is cleaner.";
        if (id == ballistics)       return "VU meter needle damping.";
        if (id == meterMode)        return "What the VU meter displays.";
        return {};
    }

    float headroomDbForIndex (int index) noexcept
    {
        switch (index)
        {
            case 0:  return 6.0f;
            case 2:  return 18.0f;
            case 3:  return 24.0f;
            default: return 12.0f;
        }
    }

    int oversamplingFactorForIndex (int index) noexcept
    {
        switch (index)
        {
            case 0:  return 1;
            case 2:  return 4;
            case 3:  return 8;
            default: return 2;
        }
    }

    const std::vector<juce::String>& allParameterIDs()
    {
        static const std::vector<juce::String> ids {
            peakReduction, gain, mode, input, output, mix, analog, color, stereoLink,
            scHpfEnabled, scHpfFreq, opticalResponse, releaseCharacter, knee, detectorMode,
            tubeDrive, transformer, noiseEnabled, noiseAmount, humAmount, oversampling,
            headroom, ballistics, meterMode
        };
        return ids;
    }
} // namespace velvet::params
