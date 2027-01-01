#include "export/MidiExport.h"

namespace ks
{

juce::MidiFile createMidiFile (const Pattern& pattern)
{
    constexpr int ticksPerQuarter = 960, ticksPerStep = ticksPerQuarter / 4;
    juce::MidiMessageSequence track;

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto note = getInfo (instrumentAt (i)).mainNote;

        for (int step = 0; step < pattern.getNumSteps(); ++step)
        {
            if (const auto velocity = pattern.at (instrumentAt (i), step); velocity > 0)
            {
                track.addEvent (juce::MidiMessage::noteOn (1, note, velocity), step * ticksPerStep);
                track.addEvent (juce::MidiMessage::noteOff (1, note), (step + 1) * ticksPerStep - 1);
            }
        }
    }

    track.sort();
    track.updateMatchedPairs();

    // Keeps the silence at the end, so that the clip loops on whole bars.
    track.addEvent (juce::MidiMessage::endOfTrack(), pattern.getNumSteps() * ticksPerStep);

    juce::MidiFile file;
    file.setTicksPerQuarterNote (ticksPerQuarter);
    file.addTrack (track);
    return file;
}

juce::File writeTemporaryMidiFile (const Pattern& pattern)
{
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("KIK SNARE");
    const auto name = juce::File::createLegalFileName ("KIK SNARE " + pattern.name).trim();
    const auto file = folder.getChildFile (name + ".mid");

    if (folder.createDirectory().failed() || (file.existsAsFile() && ! file.deleteFile()))
        return {};

    juce::FileOutputStream stream (file);
    return stream.openedOk() && createMidiFile (pattern).writeTo (stream) ? file : juce::File();
}

} // namespace ks
