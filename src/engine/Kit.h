#pragma once

#include "core/Instrument.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>

namespace ks
{

/** Decoded audio, entirely in memory. */
struct SampleData
{
    juce::String name;  ///< Shown to the user. Never touched by the audio thread.
    juce::AudioBuffer<float> audio;
    double sampleRate = 48000.0;
};

/** One sample per instrument. Immutable once handed to the engine, so the audio
    thread can read it without synchronisation. */
struct Kit
{
    std::array<SampleData, numInstruments> samples;

    const SampleData& operator[] (Instrument i) const noexcept { return samples[indexOf (i)]; }
    SampleData& operator[] (Instrument i) noexcept             { return samples[indexOf (i)]; }
};

} // namespace ks
