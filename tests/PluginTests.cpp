#include "AllocationGuard.h"
#include "plugin/PluginProcessor.h"
#include "ui/PluginEditor.h"

namespace ks
{

namespace
{
    struct TestPlayHead final : juce::AudioPlayHead
    {
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (92.5);
            info.setPpqPosition (6.25);
            info.setIsPlaying (true);
            return info;
        }
    };

    struct MovingPlayHead final : juce::AudioPlayHead
    {
        bool isPlaying = false;
        double bpm = 120.0, ppq = 0.0;

        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setPpqPosition (ppq);
            info.setIsPlaying (isPlaying);
            return info;
        }
    };

    /** A busy pattern: one hit every 83 ms (16ths at 180 BPM), on sample
        positions that never line up with a block. */
    juce::MidiBuffer makePattern (double sampleRate, int length)
    {
        const auto spacing = static_cast<int> (sampleRate * 0.083) | 1;
        juce::MidiBuffer midi;
        constexpr std::array<int, 8> notes { 36, 42, 38, 46, 42, 49, 45, 39 };
        for (int i = 0, position = 0; position < length; ++i, position += spacing)
            midi.addEvent (juce::MidiMessage::noteOn (10, notes[static_cast<std::size_t> (i) % notes.size()],
                                                      static_cast<juce::uint8> (40 + (i * 29) % 88)), position);
        return midi;
    }

    juce::AudioBuffer<float> renderInBlocks (double sampleRate, int length, int blockSize)
    {
        PluginProcessor processor;
        processor.prepareToPlay (sampleRate, blockSize);
        const auto pattern = makePattern (sampleRate, length);
        juce::AudioBuffer<float> output (2, length);

        for (int start = 0; start < length; start += blockSize)
        {
            const auto size = juce::jmin (blockSize, length - start);
            juce::AudioBuffer<float> block (output.getArrayOfWritePointers(), 2, start, size);
            juce::MidiBuffer midi;
            midi.addEvents (pattern, start, size, -start);
            processor.processBlock (block, midi);
        }

        return output;
    }

    float setParameter (PluginProcessor& processor, float value)
    {
        auto* parameter = processor.getParameters().getParameter (ParamIDs::masterGain);
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        return processor.getParameters().getRawParameterValue (ParamIDs::masterGain)->load();
    }

    float readParameter (PluginProcessor& processor)
    {
        return processor.getParameters().getRawParameterValue (ParamIDs::masterGain)->load();
    }
}

struct PluginTests final : juce::UnitTest
{
    PluginTests() : UnitTest ("Plugin", "KikSnare") {}

    void runTest() override
    {
        beginTest ("Silent until a note arrives, then starts on the exact sample");
        {
            PluginProcessor processor;
            processor.prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            processor.processBlock (buffer, midi);
            expectEquals (buffer.getMagnitude (0, 512), 0.0f);

            midi.addEvent (juce::MidiMessage::noteOn (1, 37, 1.0f), 300);
            processor.processBlock (buffer, midi);
            expectEquals (buffer.getMagnitude (0, 300), 0.0f);
            expectGreaterThan (buffer.getMagnitude (300, 10), 0.001f);
        }

        beginTest ("The groove plays by itself, follows the DAW, and stops with it");
        {
            PluginProcessor processor;
            processor.prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            const auto run = [&] { float peak = 0.0f; for (int i = 0; i < 50; ++i) { processor.processBlock (buffer, midi); peak = juce::jmax (peak, buffer.getMagnitude (0, 512)); } return peak; };
            expectEquals (run(), 0.0f);

            processor.startSequencer();
            expect (processor.isSequencerRunning());
            expectGreaterThan (run(), 0.1f);
            expect (processor.getStatus().currentStep.load() >= 0);
            processor.stopSequencer();
            expect (! processor.isSequencerRunning());
            processor.reset();
            expectEquals (run(), 0.0f);
            expectEquals (processor.getStatus().currentStep.load(), -1);

            MovingPlayHead playHead;
            processor.setPlayHead (&playHead);
            processor.startSequencer();
            playHead.isPlaying = true;
            run();
            expect (processor.isSequencerRunning());
            playHead.isPlaying = false;
            run();
            expect (! processor.isSequencerRunning(), "the DAW stopped");
            processor.reset();
            expectEquals (run(), 0.0f);
            playHead.isPlaying = true;
            run();
            expect (processor.isSequencerRunning(), "the DAW started again");
        }

        beginTest ("The groove lands on the exact sample, whatever the buffer size");
        {
            const auto render = [] (int blockSize)
            {
                constexpr int length = 192000; // 4 s: two bars at 120 BPM.
                PluginProcessor processor;
                MovingPlayHead playHead;
                playHead.isPlaying = true;
                playHead.bpm = 120.0;
                processor.setPlayHead (&playHead);
                processor.prepareToPlay (48000.0, blockSize);
                Pattern pattern;
                for (int step = 0; step < 16; step += 2) pattern.at (Instrument::rim, step) = 127;
                processor.setPattern (pattern);
                processor.startSequencer();
                juce::AudioBuffer<float> output (2, length);
                juce::MidiBuffer midi;
                for (int start = 0; start < length; start += blockSize)
                {
                    const auto size = juce::jmin (blockSize, length - start);
                    juce::AudioBuffer<float> block (output.getArrayOfWritePointers(), 2, start, size);
                    playHead.ppq = start / 24000.0;
                    processor.processBlock (block, midi);
                }
                return output;
            };

            const auto reference = render (192000);
            for (int hit = 1; hit < 16; ++hit)
            {
                expectLessThan (reference.getMagnitude (hit * 12000 - 200, 200), 1.0e-4f);
                expectGreaterThan (reference.getMagnitude (hit * 12000, 20), 0.01f);
            }
            for (auto blockSize : { 32, 441, 1024 })
            {
                const auto other = render (blockSize);
                float difference = 0.0f;
                for (int i = 0; i < 192000; ++i) difference = juce::jmax (difference, std::abs (reference.getSample (0, i) - other.getSample (0, i)));
                expectEquals (difference, 0.0f, juce::String (blockSize));
            }
        }

        beginTest ("Volume, pan, mute and solo");
        {
            PluginProcessor processor;
            processor.prepareToPlay (48000.0, 512);
            using C = ParamIDs::Channel;
            const auto set = [&] (Instrument i, C c, float value)
            {
                auto* parameter = processor.getParameters().getParameter (ParamIDs::forChannel (i, c));
                parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
            };
            const auto play = [&] (int note)
            {
                processor.reset();
                juce::AudioBuffer<float> buffer (2, 512);
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::noteOn (1, note, 1.0f), 0);
                processor.processBlock (buffer, midi);
                return std::pair { buffer.getMagnitude (0, 0, 512), buffer.getMagnitude (1, 0, 512) };
            };

            const auto full = play (36).first;
            set (Instrument::kick, C::volume, -6.0f);
            expectWithinAbsoluteError (play (36).first / full, 0.501f, 0.01f);
            set (Instrument::kick, C::pan, 50.0f);
            expectEquals (play (36).first, 0.0f);
            expectGreaterThan (play (36).second, 0.1f);
            set (Instrument::kick, C::mute, 1.0f);
            expectEquals (play (36).second, 0.0f);
            expectGreaterThan (play (38).first, 0.1f);
            set (Instrument::clap, C::solo, 1.0f);
            expectEquals (play (38).first, 0.0f);
            expectGreaterThan (play (39).first, 0.1f);
        }

        beginTest ("Separate outputs: only for instruments that ask, and never silent when not connected");
        {
            PluginProcessor processor;
            auto layout = processor.getBusesLayout();
            expectEquals (layout.outputBuses.size(), 14);
            auto* direct = processor.getParameters().getParameter (ParamIDs::forChannel (Instrument::snare, ParamIDs::Channel::direct));
            direct->setValueNotifyingHost (1.0f);

            const auto play = [&]
            {
                processor.prepareToPlay (48000.0, 512);
                juce::AudioBuffer<float> buffer (processor.getTotalNumOutputChannels(), 512);
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::noteOn (1, 38, 1.0f), 0);
                processor.processBlock (buffer, midi);
                return buffer;
            };

            auto output = play();
            expectEquals (output.getNumChannels(), 2);
            expectGreaterThan (output.getMagnitude (0, 0, 512), 0.1f);

            for (auto& bus : layout.outputBuses) bus = juce::AudioChannelSet::stereo();
            expect (processor.setBusesLayout (layout));
            output = play();
            expectEquals (output.getNumChannels(), 28);
            expectEquals (output.getMagnitude (0, 0, 512), 0.0f);
            expectGreaterThan (output.getMagnitude (4, 0, 512), 0.1f); // Main 0-1, kick 2-3, snare 4-5.
            direct->setValueNotifyingHost (0.0f);
            output = play();
            expectGreaterThan (output.getMagnitude (0, 0, 512), 0.1f);
            expectEquals (output.getMagnitude (4, 0, 512), 0.0f);
        }

        beginTest ("Output is identical whatever the buffer size, at every sample rate");
        for (auto rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            const auto length = static_cast<int> (rate * 2.0);
            const auto reference = renderInBlocks (rate, length, length);
            expectGreaterThan (reference.getMagnitude (0, length), 0.1f);
            expectLessThan (reference.getMagnitude (0, length), 1.0f);

            for (auto blockSize : { 16, 64, 441, 1024, 4096 })
            {
                const auto other = renderInBlocks (rate, length, blockSize);
                float difference = 0.0f;
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < length; ++i)
                        difference = juce::jmax (difference, std::abs (reference.getSample (ch, i) - other.getSample (ch, i)));
                expectEquals (difference, 0.0f, "block size " + juce::String (blockSize));
            }
        }

        beginTest ("The audio callback never allocates nor frees memory");
        if (AllocationGuard::isSupported())
        {
            PluginProcessor processor;
            TestPlayHead playHead;
            processor.setPlayHead (&playHead);
            processor.prepareToPlay (48000.0, 256);
            processor.startSequencer();
            juce::AudioBuffer<float> buffer (2, 256);
            const auto pattern = makePattern (48000.0, 256 * 400);
            std::array<juce::uint8, 400> sysex {};
            int allocations = 0;

            for (int block = 0; block < 400; ++block)
            {
                juce::MidiBuffer midi;
                midi.addEvents (pattern, block * 256, 256, -block * 256);
                midi.addEvent (juce::MidiMessage::createSysExMessage (sysex.data(), static_cast<int> (sysex.size())), 10);
                processor.auditionNote (58, 0.5f);
                if (block % 3 == 0) // Replaced sounds must be freed elsewhere.
                    processor.getSamples().restoreBuiltIn (instrumentAt (static_cast<std::size_t> (block) % numInstruments));

                const AllocationGuard guard;
                processor.processBlock (buffer, midi);
                allocations += guard.getCount();
            }

            expectEquals (allocations, 0);

            const AllocationGuard control;
            delete new int (1);
            auto* volatile probe = new std::array<int, 64>();
            delete probe;
            expectGreaterThan (control.getCount(), 0, "the guard itself must detect allocations");
        }

        beginTest ("Clicking a pad plays it, and every hit reaches the interface");
        {
            PluginProcessor processor;
            processor.prepareToPlay (48000.0, 256);
            juce::AudioBuffer<float> buffer (2, 256);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (10, 38, 1.0f), 0);
            processor.auditionNote (36, 0.8f);
            processor.processBlock (buffer, midi);

            HitEvent hit {};
            expect (processor.popHit (hit) && hit.instrument == Instrument::kick);
            expect (processor.popHit (hit) && hit.instrument == Instrument::snare);
            expectWithinAbsoluteError (hit.velocity, 1.0f, 1.0e-6f);
            expect (! processor.popHit (hit));
        }

        beginTest ("Host tempo and transport are read");
        {
            PluginProcessor processor;
            TestPlayHead playHead;
            processor.prepareToPlay (48000.0, 256);
            juce::AudioBuffer<float> buffer (2, 256);
            juce::MidiBuffer midi;
            processor.processBlock (buffer, midi);
            expect (! processor.getStatus().hostProvidesTempo.load());

            processor.setPlayHead (&playHead);
            processor.processBlock (buffer, midi);
            expect (processor.getStatus().hostProvidesTempo.load());
            expectEquals (processor.getStatus().bpm.load(), 92.5);
            expectEquals (processor.getStatus().ppqPosition.load(), 6.25);
            expect (processor.getStatus().isPlaying.load());
        }

        beginTest ("State survives a save and reload");
        {
            PluginProcessor source, restored;
            const auto saved = setParameter (source, -7.5f);
            expectWithinAbsoluteError (saved, -7.5f, 0.06f);
            source.setEditorSize (1200, 800);
            source.setStudioRoom ("garage");
            auto pattern = Pattern::getPresets()[1];
            pattern.at (Instrument::fx, 31) = 77;
            source.setPattern (pattern);
            source.startSequencer();
            auto* pitch = source.getParameters().getParameter (ParamIDs::forChannel (Instrument::openHat, ParamIDs::Channel::pitch));
            pitch->setValueNotifyingHost (pitch->convertTo0to1 (-5.0f));
            juce::MemoryBlock state;
            source.getStateInformation (state);
            restored.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
            expectWithinAbsoluteError (readParameter (restored), saved, 1.0e-4f);
            expect (restored.getEditorSize() == juce::Point<int> (1200, 800));
            expectEquals (restored.getStudioRoom(), juce::String ("garage"));
            expect (restored.getPattern() == pattern);
            expect (! restored.isSequencerRunning(), "opening a project must not make noise");
            expectWithinAbsoluteError (restored.getParameters().getRawParameterValue ("open_hat_pitch")->load(), -5.0f, 0.06f);
        }

        beginTest ("A project saved by version 0.2.0 opens with default channels");
        {
            PluginProcessor processor;
            auto* volume = processor.getParameters().getParameter ("kick_volume");
            volume->setValueNotifyingHost (0.1f);
            const auto xml = juce::parseXML (R"(<KIKSNARE schemaVersion="1"><PARAMETERS><PARAM id="master_gain" value="-4.0"/></PARAMETERS>
                                                <EDITOR width="960" height="627" room="vintage"/></KIKSNARE>)");
            juce::MemoryBlock state;
            juce::AudioProcessor::copyXmlToBinary (*xml, state);
            processor.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
            expectWithinAbsoluteError (readParameter (processor), -4.0f, 0.06f);
            expectWithinAbsoluteError (processor.getParameters().getRawParameterValue ("kick_volume")->load(), 0.0f, 0.06f);
            expectEquals (processor.getStudioRoom(), juce::String ("vintage"));
            expect (processor.getPattern() == Pattern::getPresets().front());
        }

        beginTest ("Damaged state is ignored and keeps the current settings");
        {
            PluginProcessor processor;
            const auto before = setParameter (processor, -3.0f);
            processor.setStateInformation (nullptr, 0);
            processor.setStateInformation ("garbage", 7);

            juce::MemoryBlock state;
            processor.getStateInformation (state);
            setParameter (processor, -3.0f);
            processor.setStateInformation (state.getData(), static_cast<int> (state.getSize() / 2));

            juce::MemoryBlock foreign;
            juce::AudioProcessor::copyXmlToBinary (juce::XmlElement ("OTHER"), foreign);
            processor.setStateInformation (foreign.getData(), static_cast<int> (foreign.getSize()));
            expectWithinAbsoluteError (readParameter (processor), before, 1.0e-4f);
        }

        beginTest ("The interface opens, resizes and remembers its size");
        {
            PluginProcessor processor;
            processor.setEditorSize (1000, 700);
            {
                std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
                expectEquals (editor->getWidth(), 1000);
                expectEquals (editor->getHeight(), 700);
                editor->setSize (720, 560);
            }
            std::unique_ptr<juce::AudioProcessorEditor> reopened (processor.createEditor());
            expectEquals (reopened->getWidth(), 720);
            expectEquals (reopened->getHeight(), 560);
        }

        beginTest ("CPU cost");
        {
            constexpr int blockSize = 128, numBlocks = 4000;
            PluginProcessor processor;
            processor.prepareToPlay (48000.0, blockSize);
            juce::AudioBuffer<float> buffer (2, blockSize);
            juce::MidiBuffer midi;
            for (int i = 0; i < 2; ++i) midi.addEvent (juce::MidiMessage::noteOn (10, 49, 0.1f), i);
            for (int i = 0; i < 60; ++i) processor.processBlock (buffer, midi);

            const auto start = juce::Time::getMillisecondCounterHiRes();
            for (int i = 0; i < numBlocks; ++i) processor.processBlock (buffer, midi);
            const auto seconds = (juce::Time::getMillisecondCounterHiRes() - start) / 1000.0;
            const auto load = 100.0 * seconds / (numBlocks * blockSize / 48000.0);
            logMessage ("Worst case, " + juce::String (processor.getStatus().activeVoices.load())
                        + " voices: " + juce::String (load, 2) + "% of real time");
            expectGreaterOrEqual (processor.getStatus().activeVoices.load(), DrumEngine::softVoiceLimit);
        }
    }
};

static PluginTests pluginTests;

} // namespace ks
