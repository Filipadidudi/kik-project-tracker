#pragma once

#include "sequencer/Pattern.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace ks
{

/** The pattern as a MIDI file, on the notes that KIK SNARE itself plays. */
juce::MidiFile createMidiFile (const Pattern&);

/** Writes it to a temporary file, ready to be dragged into the DAW.
    Returns an empty File on failure. */
juce::File writeTemporaryMidiFile (const Pattern&);

} // namespace ks
