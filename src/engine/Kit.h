#pragma once

#include "core/Instrument.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <memory>

namespace ks
{

/** Decoded audio, entirely in memory. Immutable once shared. */
struct SampleData
{
    juce::String name;        ///< Shown to the user. Never touched by the audio thread.
    juce::File file;          ///< Where it came from. Empty for a built-in sound.
    bool isMissing = false;   ///< The file could not be read: silent until it is found.
    juce::AudioBuffer<float> audio;
    double sampleRate = 48000.0;
};

/** One sample per instrument. */
struct Kit
{
    std::array<std::shared_ptr<const SampleData>, numInstruments> samples;

    const std::shared_ptr<const SampleData>& operator[] (Instrument i) const noexcept { return samples[indexOf (i)]; }
    std::shared_ptr<const SampleData>& operator[] (Instrument i) noexcept             { return samples[indexOf (i)]; }
};

} // namespace ks
