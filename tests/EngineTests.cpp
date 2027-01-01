#include "core/SpscQueue.h"
#include "engine/DrumEngine.h"
#include "engine/PlaceholderKit.h"

#include <juce_core/juce_core.h>

#include <cmath>
#include <thread>

namespace ks
{

namespace
{
    bool allFinite (const juce::AudioBuffer<float>& buffer)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                if (! std::isfinite (buffer.getSample (ch, i)))
                    return false;
        return true;
    }

    /** A kit whose samples are all constant 1.0, to measure gains and lengths. */
    std::shared_ptr<const Kit> makeConstantKit (int length)
    {
        auto kit = std::make_shared<Kit>();
        for (auto& sample : kit->samples)
        {
            sample.audio.setSize (1, length);
            juce::FloatVectorOperations::fill (sample.audio.getWritePointer (0), 1.0f, length);
        }
        return kit;
    }
}

struct InstrumentTests final : juce::UnitTest
{
    InstrumentTests() : UnitTest ("Instruments", "KikSnare") {}

    void runTest() override
    {
        beginTest ("Each pad's displayed note plays that pad at its original pitch");
        for (std::size_t i = 0; i < numInstruments; ++i)
        {
            const auto target = targetForNote (getInfo (instrumentAt (i)).mainNote);
            expect (target.has_value());
            expect (target && target->instrument == instrumentAt (i) && std::abs (target->semitones) < 1.0e-6f);
        }

        beginTest ("Notes outside the map are ignored");
        for (auto note : { -1, 0, 34, 71, 127, 128 })
            expect (! targetForNote (note).has_value());
    }
};

struct QueueTests final : juce::UnitTest
{
    QueueTests() : UnitTest ("SpscQueue", "KikSnare") {}

    void runTest() override
    {
        beginTest ("Drops when full, then recovers");
        {
            SpscQueue<int, 4> queue;
            for (int i = 0; i < 4; ++i) expect (queue.push (i));
            expect (! queue.push (99));
            int value = -1;
            for (int i = 0; i < 4; ++i) { expect (queue.pop (value)); expectEquals (value, i); }
            expect (! queue.pop (value));
            expect (queue.push (5));
        }

        beginTest ("Keeps order between two threads");
        {
            constexpr int total = 200000;
            SpscQueue<int, 64> queue;
            std::thread producer ([&] { for (int i = 0; i < total;) { if (queue.push (i)) ++i; else std::this_thread::yield(); } });

            bool ordered = true;
            for (int expected = 0, value = 0; expected < total;)
            {
                if (queue.pop (value)) ordered = (value == expected++) && ordered;
                else std::this_thread::yield();
            }
            producer.join();
            expect (ordered);
        }
    }
};

struct EngineTests final : juce::UnitTest
{
    EngineTests() : UnitTest ("DrumEngine", "KikSnare") {}

    void runTest() override
    {
        beginTest ("Placeholder sounds are finite, audible, below 0 dBFS, and free of DC");
        {
            const auto kit = createPlaceholderKit();
            for (std::size_t i = 0; i < numInstruments; ++i)
            {
                const auto& audio = kit->samples[i].audio;
                const auto length = audio.getNumSamples();
                const juce::String id = getInfo (instrumentAt (i)).id;
                expect (allFinite (audio), id);
                expectWithinAbsoluteError (audio.getMagnitude (0, length), 0.32f, 0.2f, id);
                expectLessThan (std::abs (audio.getSample (0, length - 1)), 0.0001f, id);

                double sum = 0.0;
                for (int n = 0; n < length; ++n) sum += static_cast<double> (audio.getSample (0, n));
                expectLessThan (std::abs (sum / length), 0.01, id);
            }
        }

        beginTest ("A sample lasts the same time at every host sample rate");
        for (auto rate : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        {
            DrumEngine engine (makeConstantKit (4800)); // 100 ms at 48 kHz
            engine.prepare (rate);
            engine.trigger (Instrument::kick, 1.0f);
            const auto expectedLength = static_cast<int> (std::ceil (0.1 * rate));
            juce::AudioBuffer<float> buffer (2, expectedLength + 16);
            buffer.clear();
            engine.render (buffer, 0, buffer.getNumSamples());

            expectWithinAbsoluteError (buffer.getSample (0, expectedLength / 2), 1.0f, 1.0e-5f);
            expectGreaterThan (buffer.getSample (0, expectedLength - 2), 0.1f);
            expectEquals (buffer.getMagnitude (0, expectedLength + 2, 14), 0.0f);
            expectEquals (engine.getNumActiveVoices(), 0);
        }

        beginTest ("Harder hits are louder");
        {
            float previous = 0.0f;
            for (int velocity = 1; velocity <= 127; ++velocity)
            {
                DrumEngine engine (makeConstantKit (100));
                engine.prepare (48000.0);
                engine.trigger (Instrument::snare, static_cast<float> (velocity) / 127.0f);
                juce::AudioBuffer<float> buffer (2, 50);
                buffer.clear();
                engine.render (buffer, 0, 50);
                expectGreaterThan (buffer.getSample (0, 25), previous);
                previous = buffer.getSample (0, 25);
            }
            expectWithinAbsoluteError (previous, 1.0f, 1.0e-6f);
        }

        beginTest ("Hits overlap instead of cutting each other");
        {
            DrumEngine engine (makeConstantKit (48000));
            engine.prepare (48000.0);
            for (std::size_t i = 0; i < 4; ++i) engine.trigger (instrumentAt (i == 3 ? 6 : i), 1.0f);
            expectEquals (engine.getNumActiveVoices(), 4);
        }

        beginTest ("Closed hi-hat cuts the open one within 5 ms, without a jump");
        {
            DrumEngine engine (makeConstantKit (48000));
            engine.prepare (48000.0);
            juce::AudioBuffer<float> buffer (2, 1000);
            buffer.clear();
            engine.trigger (Instrument::openHat, 1.0f);
            engine.render (buffer, 0, 500);
            engine.trigger (Instrument::closedHat, 0.0001f);
            engine.render (buffer, 500, 500);
            expectEquals (engine.getNumActiveVoices(), 1);
            expectLessThan (buffer.getSample (0, 750), 0.001f);

            float biggestStep = 0.0f;
            for (int i = 10; i < 999; ++i)
                biggestStep = juce::jmax (biggestStep, std::abs (buffer.getSample (0, i + 1) - buffer.getSample (0, i)));
            expectLessThan (biggestStep, 0.01f);
        }

        beginTest ("Voice count stays bounded and settles under heavy load");
        {
            DrumEngine engine (makeConstantKit (480000));
            engine.prepare (48000.0);
            juce::AudioBuffer<float> buffer (2, 512);
            for (int i = 0; i < 1000; ++i)
            {
                engine.trigger (Instrument::crash, 0.01f);
                expect (engine.getNumActiveVoices() <= DrumEngine::maxVoices);
                if (i % 4 == 0) { buffer.clear(); engine.render (buffer, 0, 512); }
            }
            buffer.clear();
            engine.render (buffer, 0, 512);
            expectEquals (engine.getNumActiveVoices(), DrumEngine::softVoiceLimit);
            engine.stopAll();
            engine.render (buffer, 0, 512);
            expectEquals (engine.getNumActiveVoices(), 0);
        }
    }
};

static InstrumentTests instrumentTests;
static QueueTests queueTests;
static EngineTests engineTests;

} // namespace ks
