/*
    VELVET-2 — Parameters.h
    Single source of truth for parameter IDs, ranges, formatting and tooltips.
    IDs are stable and must never change: DAW automation refers to them.
*/
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace velvet::params
{
    inline constexpr const char* peakReduction    = "peakReduction";
    inline constexpr const char* gain             = "gain";
    inline constexpr const char* mode             = "mode";
    inline constexpr const char* input            = "input";
    inline constexpr const char* output           = "output";
    inline constexpr const char* mix              = "mix";
    inline constexpr const char* analog           = "analog";
    inline constexpr const char* color            = "color";
    inline constexpr const char* stereoLink       = "stereoLink";
    inline constexpr const char* scHpfEnabled     = "scHpfEnabled";
    inline constexpr const char* scHpfFreq        = "scHpfFreq";
    inline constexpr const char* opticalResponse  = "opticalResponse";
    inline constexpr const char* releaseCharacter = "releaseCharacter";
    inline constexpr const char* knee             = "knee";
    inline constexpr const char* detectorMode     = "detectorMode";
    inline constexpr const char* tubeDrive        = "tubeDrive";
    inline constexpr const char* transformer      = "transformer";
    inline constexpr const char* noiseEnabled     = "noiseEnabled";
    inline constexpr const char* noiseAmount      = "noiseAmount";
    inline constexpr const char* humAmount        = "humAmount";
    inline constexpr const char* oversampling     = "oversampling";
    inline constexpr const char* headroom         = "headroom";
    inline constexpr const char* ballistics       = "ballistics";
    inline constexpr const char* meterMode        = "meterMode";

    /** Adds every parameter to a layout, in UI order. */
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::String displayName (const juce::String& parameterID);
    juce::String tooltip     (const juce::String& parameterID);

    /** Maps the internal-headroom choice index to dB. */
    float headroomDbForIndex (int index) noexcept;

    /** Maps the oversampling choice index to a factor (1, 2, 4 or 8). */
    int oversamplingFactorForIndex (int index) noexcept;

    const std::vector<juce::String>& allParameterIDs();
} // namespace velvet::params
