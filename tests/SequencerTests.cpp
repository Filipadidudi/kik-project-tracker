#include "export/MidiExport.h"
#include "sequencer/Pattern.h"
#include "sequencer/StepClock.h"

#include <cmath>
#include <vector>

namespace ks
{

struct SequencerTests final : juce::UnitTest
{
    SequencerTests() : UnitTest ("Sequencer", "KikSnare") {}

    struct Hit { juce::int64 sample; juce::int64 step; };

    /** Plays a song through the clock: the DAW reports the position of each block. */
    static std::vector<Hit> play (double startPpq, double bpm, double rate, int blockSize, juce::int64 length, double positionError = 0.0)
    {
        StepClock clock;
        std::vector<Hit> hits;
        int block = 0;
        for (juce::int64 start = 0; start < length; start += blockSize, ++block)
        {
            const auto error = positionError * (block % 3 - 1);
            clock.process (startPpq + static_cast<double> (start) * bpm / 60.0 / rate + error, bpm, rate, blockSize, {});
            for (int i = 0; i < clock.getNumSteps(); ++i)
                hits.push_back ({ start + clock.getStep (i).offset, clock.getStep (i).index });
        }
        return hits;
    }

    void runTest() override
    {
        beginTest ("Every step once, on its exact sample, for an hour, at odd tempos and buffer sizes");
        for (const auto& [bpm, rate, blockSize] : { std::tuple { 92.0, 48000.0, 512 }, { 133.37, 44100.0, 441 }, { 61.5, 96000.0, 2048 }, { 200.0, 44100.0, 8192 } })
        {
            const auto length = static_cast<juce::int64> (rate * 3600.0);
            const auto hits = play (0.0, bpm, rate, blockSize, length);
            const auto samplesPerStep = rate * 15.0 / bpm;
            expectWithinAbsoluteError (static_cast<double> (hits.size()), static_cast<double> (length) / samplesPerStep, 1.5);
            bool exact = true;
            for (std::size_t i = 0; i < hits.size(); ++i)
                exact = exact && hits[i].step == static_cast<juce::int64> (i) && std::abs (static_cast<double> (hits[i].sample) - static_cast<double> (i) * samplesPerStep) <= 1.01;
            expect (exact, juce::String (bpm));
        }

        beginTest ("A DAW that rounds its position neither doubles nor loses a step");
        {
            const auto hits = play (0.0, 120.0, 48000.0, 256, 48000 * 60 - 2560, 0.0005);
            expectEquals (static_cast<int> (hits.size()), 480);
            bool ordered = true;
            for (std::size_t i = 0; i < hits.size(); ++i) ordered = ordered && hits[i].step == static_cast<juce::int64> (i);
            expect (ordered);
        }

        beginTest ("Starting anywhere: count-in, middle of a step");
        {
            auto hits = play (-1.0, 120.0, 48000.0, 512, 48000);
            expectEquals (static_cast<int> (hits.front().step), -4);
            expectEquals (static_cast<int> (hits.front().sample), 0);
            hits = play (4.1, 120.0, 48000.0, 512, 48000);
            expectEquals (static_cast<int> (hits.front().step), 17);
            expectEquals (static_cast<int> (hits.front().sample), 3600);
        }

        beginTest ("A loop that wraps inside a block or between blocks");
        for (const int blockSize : { 500, 512, 4096, 24000 })
        {
            // Loops over beats 4 to 8 at 120 BPM: 96000 samples, 16 steps.
            StepClock clock;
            std::vector<Hit> hits;
            constexpr double perSample = 1.0 / 24000.0;
            for (juce::int64 start = 0; start < 96000 * 5; start += blockSize)
            {
                clock.process (4.0 + static_cast<double> (start % 96000) * perSample, 120.0, 48000.0, blockSize, StepClock::Loop { 4.0, 8.0 });
                for (int i = 0; i < clock.getNumSteps(); ++i) hits.push_back ({ start + clock.getStep (i).offset, clock.getStep (i).index });
            }
            bool right = hits.size() >= 80;
            for (std::size_t i = 0; i < 80 && right; ++i)
                right = hits[i].step == 16 + static_cast<juce::int64> (i % 16) && std::abs (hits[i].sample - static_cast<juce::int64> (i) * 6000) <= 1;
            expect (right, juce::String (blockSize));
        }

        beginTest ("Jumps and tempo changes");
        {
            StepClock clock;
            clock.process (0.0, 120.0, 48000.0, 1000, {});
            expectEquals (clock.getNumSteps(), 1);
            clock.process (64.0, 120.0, 48000.0, 1000, {});
            expectEquals (clock.getNumSteps(), 1);
            expectEquals (static_cast<int> (clock.getStep (0).index), 256);
            clock.process (0.0, 120.0, 48000.0, 1000, {});
            expectEquals (static_cast<int> (clock.getStep (0).index), 0);

            // Tempo sliding from 80 to 160: still each step once.
            clock.stop();
            double ppq = 0.0;
            juce::int64 expectedStep = 0;
            bool ordered = true;
            for (int block = 0; block < 2000; ++block)
            {
                const auto bpm = 80.0 + block * 0.04;
                clock.process (ppq, bpm, 48000.0, 512, {});
                for (int i = 0; i < clock.getNumSteps(); ++i) ordered = ordered && clock.getStep (i).index == expectedStep++;
                ppq += 512 * (bpm + 0.02) / 60.0 / 48000.0;
            }
            expect (ordered);
            expectEquals (static_cast<int> (expectedStep), static_cast<int> (std::ceil (ppq * 4.0)));
        }

        beginTest ("Absurd positions are survived");
        {
            StepClock clock;
            for (auto value : { std::nan (""), 1.0e300, -1.0e300 })
            {
                clock.process (value, 120.0, 48000.0, 512, {});
                expectEquals (clock.getNumSteps(), 0);
            }
            clock.process (0.0, 0.0, 48000.0, 512, {});
            expectEquals (clock.getNumSteps(), 0);
            clock.process (0.0, 120.0, 48000.0, 512, StepClock::Loop { 0.0, 0.0 });
            expectEquals (clock.getNumSteps(), 1);
            clock.process (0.0, 999.0, 8000.0, 1 << 20, {});
            expectEquals (clock.getNumSteps(), StepClock::maxStepsPerBlock);
        }

        beginTest ("Presets are valid, and patterns survive a save");
        for (const auto& preset : Pattern::getPresets())
        {
            expect (Pattern::fromValueTree (preset.toValueTree()) == preset, preset.name);
            expect (preset.isEmpty() == (preset.name == "Vide"), preset.name);
        }

        beginTest ("Damaged patterns stay within limits");
        {
            juce::ValueTree tree ("PATTERN", { { "bars", 99 } }, { { "ROW", { { "instrument", "kick" }, { "steps", "ff7f" + juce::String::repeatedString ("64", 200) } } },
                                                                 { "ROW", { { "instrument", "banjo" }, { "steps", "7f" } } } });
            const auto pattern = Pattern::fromValueTree (tree);
            expectEquals (pattern.bars, Pattern::maxBars);
            expectEquals (static_cast<int> (pattern.at (Instrument::kick, 0)), 127);
            expect (Pattern::fromValueTree ({}).isEmpty());
        }

        beginTest ("Adding and removing bars");
        {
            auto pattern = Pattern::getPresets()[2];
            pattern.addBar (0);
            expectEquals (pattern.bars, 2);
            expectEquals (pattern.at (Instrument::clap, 20), pattern.at (Instrument::clap, 4));
            for (int i = 0; i < 5; ++i) pattern.addBar (1);
            expectEquals (pattern.bars, 4);
            for (int i = 0; i < 5; ++i) pattern.removeLastBar();
            expect (pattern == Pattern::getPresets()[2]);
        }

        beginTest ("MIDI file: same notes, same strength, whole bars");
        {
            const auto& pattern = Pattern::getPresets()[0];
            const auto file = writeTemporaryMidiFile (pattern);
            expect (file.existsAsFile());
            juce::FileInputStream stream (file);
            juce::MidiFile midi;
            expect (midi.readFrom (stream));
            Pattern read;
            read.name = pattern.name;
            read.bars = pattern.bars;
            for (const auto* event : *midi.getTrack (0))
                if (event->message.isNoteOn())
                    read.at (targetForNote (event->message.getNoteNumber())->instrument, juce::roundToInt (event->message.getTimeStamp() / 240.0)) = event->message.getVelocity();
            expect (read == pattern);
            expectEquals (midi.getLastTimestamp(), 2.0 * 4 * 960);
            file.deleteFile();
        }
    }
};

static SequencerTests sequencerTests;

} // namespace ks
