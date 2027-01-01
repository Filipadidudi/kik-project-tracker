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
    std::shared_ptr<const SampleData> makeConstant (int length, float value = 1.0f)
    {
        auto sample = std::make_shared<SampleData>();
        sample->audio.setSize (1, length);
        juce::FloatVectorOperations::fill (sample->audio.getWritePointer (0), value, length);
        return sample;
    }

    Kit makeConstantKit (int length)
    {
        Kit kit;
        for (auto& sample : kit.samples)
            sample = makeConstant (length);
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
                const auto& audio = kit.samples[i]->audio;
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

        beginTest ("Replacing a sound: the current hit finishes, the next one uses the new sound, the old one is freed");
        {
            DrumEngine engine (makeConstantKit (1000));
            engine.prepare (48000.0);
            juce::AudioBuffer<float> buffer (2, 1500);
            buffer.clear();
            engine.trigger (Instrument::snare, 1.0f);
            engine.render (buffer, 0, 500);
            engine.endBlock();

            std::weak_ptr<const SampleData> old = engine.getSample (Instrument::snare);
            engine.setSample (Instrument::snare, makeConstant (100, 0.5f));
            engine.render (buffer, 500, 400);
            engine.endBlock();
            expectWithinAbsoluteError (buffer.getSample (0, 880), 1.0f, 1.0e-5f);
            engine.collectGarbage();
            expect (! old.expired(), "still sounding");

            engine.render (buffer, 900, 300);
            engine.endBlock();
            engine.collectGarbage();
            expect (old.expired(), "no longer used");
            expectEquals (engine.getNumSamplesInMemory(), static_cast<int> (numInstruments));

            engine.trigger (Instrument::snare, 1.0f);
            engine.render (buffer, 1200, 300);
            expectWithinAbsoluteError (buffer.getSample (0, 1250), 0.5f, 1.0e-5f);
        }

        beginTest ("Replacing sounds from another thread while playing");
        {
            DrumEngine engine (makeConstantKit (3000));
            engine.prepare (48000.0);
            std::atomic<bool> finished { false };
            std::thread loader ([&]
            {
                for (int i = 0; i < 3000; ++i)
                    engine.setSample (instrumentAt (static_cast<std::size_t> (i) % 3), makeConstant (500 + i % 2000, 0.01f));
                finished = true;
            });

            juce::AudioBuffer<float> buffer (2, 64);
            bool finite = true;
            for (int i = 0; ! finished; ++i)
            {
                buffer.clear();
                engine.trigger (instrumentAt (static_cast<std::size_t> (i) % 3), 0.5f);
                engine.render (buffer, 0, 64);
                engine.endBlock();
                finite = finite && allFinite (buffer);
            }
            loader.join();
            expect (finite);

            engine.reset();
            engine.endBlock();
            engine.collectGarbage();
            expectEquals (engine.getNumSamplesInMemory(), static_cast<int> (numInstruments));
        }

        beginTest ("Channel level and pitch; level changes do not click");
        {
            DrumEngine engine (makeConstantKit (4800));
            engine.prepare (48000.0);
            juce::AudioBuffer<float> buffer (2, 6000);
            buffer.clear();
            engine.setChannel (Instrument::tom, 0.5f, 0.25f, 12.0f);
            engine.trigger (Instrument::tom, 1.0f);
            engine.render (buffer, 0, 1000);
            expectWithinAbsoluteError (buffer.getSample (0, 2), 0.5f, 1.0e-5f);
            expectWithinAbsoluteError (buffer.getSample (1, 2), 0.25f, 1.0e-5f);

            engine.setChannel (Instrument::tom, 0.0f, 0.0f, 12.0f);
            engine.render (buffer, 1000, 5000);
            float biggestStep = 0.0f;
            for (int i = 10; i < 2300; ++i)
                biggestStep = juce::jmax (biggestStep, std::abs (buffer.getSample (0, i + 1) - buffer.getSample (0, i)));
            expectLessThan (biggestStep, 0.01f);
            expectEquals (buffer.getSample (0, 1600), 0.0f);
            expectEquals (engine.getNumActiveVoices(), 0, "an octave up lasts half the time");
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
