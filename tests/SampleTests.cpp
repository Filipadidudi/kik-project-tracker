#include "library/SampleFile.h"
#include "ui/PluginEditor.h"

#include <juce_audio_formats/juce_audio_formats.h>

namespace ks
{

struct SampleTests final : juce::UnitTest
{
    SampleTests() : UnitTest ("Samples", "KikSnare") {}

    static bool writeTone (const juce::File& file, float level, double rate, int channels, double seconds)
    {
        juce::AudioBuffer<float> audio (channels, static_cast<int> (rate * seconds));
        for (int ch = 0; ch < channels; ++ch)
            juce::FloatVectorOperations::fill (audio.getWritePointer (ch), level, audio.getNumSamples());
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        const auto options = juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (channels).withBitsPerSample (24);
        const auto writer = file.hasFileExtension ("aif") ? juce::AiffAudioFormat().createWriterFor (stream, options)
                                                          : juce::WavAudioFormat().createWriterFor (stream, options);
        return writer != nullptr && writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
    }

    static void wait (PluginProcessor& processor)
    {
        for (int i = 0; i < 500 && processor.getSamples().isBusy(); ++i)
            juce::Thread::sleep (10);
    }

    static float play (PluginProcessor& processor, int note)
    {
        processor.reset();
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, note, 1.0f), 0);
        processor.processBlock (buffer, midi);
        return buffer.getSample (0, 256);
    }

    void runTest() override
    {
        const juce::TemporaryFile temporary;
        const auto folder = temporary.getFile().withFileExtension ("");
        const auto other = folder.getSiblingFile (folder.getFileName() + " moved");
        folder.createDirectory();
        const auto snare1 = folder.getChildFile ("Snare 1.wav"), snare2 = folder.getChildFile ("Snare 2.aif"), snare10 = folder.getChildFile ("Snare 10.wav");
        const auto broken = folder.getChildFile ("Snare 3.wav"), tooLong = folder.getChildFile ("Long.wav");
        expect (writeTone (snare1, 0.1f, 44100.0, 1, 0.5) && writeTone (snare2, 0.2f, 48000.0, 2, 0.5) && writeTone (snare10, 0.3f, 96000.0, 2, 0.5));
        broken.replaceWithText ("this is not audio");

        beginTest ("Reading WAV and AIFF, refusing the rest with a reason");
        {
            const auto result = SampleFile::load (snare2);
            expect (result.sample != nullptr && result.error.isEmpty());
            expectEquals (result.sample->name, juce::String ("Snare 2"));
            expectEquals (result.sample->audio.getNumSamples(), 24000);
            expectWithinAbsoluteError (result.sample->audio.getSample (1, 1000), 0.2f, 1.0e-5f);

            writeTone (tooLong, 0.1f, 8000.0, 1, 31.0);
            for (const auto& bad : { broken, tooLong, folder.getChildFile ("Nothing.wav"), folder })
            {
                expect (SampleFile::load (bad).sample == nullptr, bad.getFileName());
                expect (SampleFile::load (bad).error.isNotEmpty(), bad.getFileName());
            }
            tooLong.deleteFile();
            expect (SampleFile::isSupported (juce::File ("/x/A.WAV")) && ! SampleFile::isSupported (juce::File ("/x/a.als")));
        }

        beginTest ("Loading replaces the sound at the right speed; a bad file changes nothing");
        {
            PluginProcessor processor;
            processor.prepareToPlay (48000.0, 512);
            auto& samples = processor.getSamples();
            samples.load (Instrument::snare, snare1);
            wait (processor);
            expect (samples.hasUserFile (Instrument::snare));
            expectWithinAbsoluteError (play (processor, 38), 0.1f, 1.0e-3f);

            samples.load (Instrument::snare, broken);
            wait (processor);
            expect (samples.get (Instrument::snare)->file == snare1);
            juce::String message;
            expect (samples.popMessage (message) && message.contains ("Snare 3.wav"));
            expect (! samples.popMessage (message));

            samples.restoreBuiltIn (Instrument::snare);
            expect (! samples.hasUserFile (Instrument::snare));
        }

        beginTest ("Next, previous and Swap go through the folder in order and skip unreadable files");
        {
            PluginProcessor processor;
            auto& samples = processor.getSamples();
            samples.load (Instrument::snare, snare1);
            const auto after = [&] (SampleSlots::Browse direction)
            {
                samples.browse (Instrument::snare, direction);
                wait (processor);
                return samples.get (Instrument::snare)->file;
            };
            using B = SampleSlots::Browse;
            expect (after (B::next) == snare2);
            expect (after (B::next) == snare10, "3 is unreadable, and 10 comes after 2");
            expect (after (B::next) == snare1);
            expect (after (B::previous) == snare10);
            expect (after (B::previous) == snare2);
            for (int i = 0; i < 10; ++i)
            {
                const auto before = samples.get (Instrument::snare)->file;
                expect (after (B::random) != before);
            }
            // Clicks faster than the disk still count one by one.
            samples.load (Instrument::snare, snare1);
            samples.browse (Instrument::snare, B::next);
            samples.browse (Instrument::snare, B::next);
            expect (after (B::next) == snare1);
        }

        beginTest ("A project finds its sounds again, reports lost ones, and repairs them together");
        {
            juce::MemoryBlock state;
            {
                PluginProcessor source;
                source.getSamples().load (Instrument::snare, snare1);
                source.getSamples().load (Instrument::openHat, snare10);
                wait (source);
                source.getStateInformation (state);
            }

            const auto open = [&] (PluginProcessor& processor)
            {
                processor.prepareToPlay (48000.0, 512);
                processor.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
            };

            PluginProcessor complete;
            open (complete);
            expectWithinAbsoluteError (play (complete, 38), 0.1f, 1.0e-3f, "ready at once, without waiting");
            expectWithinAbsoluteError (play (complete, 46), 0.3f, 1.0e-3f);

            expect (folder.moveFileTo (other));
            PluginProcessor moved;
            open (moved);
            expect (moved.getSamples().get (Instrument::snare)->isMissing);
            expectEquals (play (moved, 38), 0.0f);
            juce::String message;
            expect (moved.getSamples().popMessage (message) && message.contains ("Snare") && message.contains ("Open Hat"));

            // Saving again must not forget the lost files.
            juce::MemoryBlock again;
            moved.getStateInformation (again);
            expect (juce::AudioProcessor::getXmlFromBinary (again.getData(), static_cast<int> (again.getSize()))->toString().contains (snare1.getFullPathName()));

            moved.getSamples().load (Instrument::snare, other.getChildFile ("Snare 1.wav"));
            wait (moved);
            expectWithinAbsoluteError (play (moved, 38), 0.1f, 1.0e-3f);
            expectWithinAbsoluteError (play (moved, 46), 0.3f, 1.0e-3f, "found in the same folder");
            expect (other.moveFileTo (folder));
        }

        beginTest ("Dropping a file on an instrument loads it and opens its card");
        {
            PluginProcessor processor;
            PluginEditor editor (processor);
            editor.setVisible (true);
            const auto& studio = editor.getStudio();
            const auto at = editor.getLocalPoint (&studio, studio.sceneToLocal ({ 426, 231 }));
            expect (editor.isInterestedInFileDrag ({ snare1.getFullPathName() }));
            expect (! editor.isInterestedInFileDrag ({ "/x/song.als" }));
            editor.fileDragMove ({ snare1.getFullPathName() }, at.x, at.y);
            editor.filesDropped ({ snare1.getFullPathName() }, at.x, at.y);
            wait (processor);
            expect (processor.getSamples().get (Instrument::snare)->file == snare1);
            expectEquals (editor.getCard().getNote(), 38);

            // On the card, the card's instrument is the target.
            editor.showCard (46);
            const auto onCard = editor.getLocalPoint (&editor.getCard(), juce::Point<int> (80, 120));
            editor.filesDropped ({ snare2.getFullPathName() }, onCard.x, onCard.y);
            wait (processor);
            expect (processor.getSamples().get (Instrument::openHat)->file == snare2);
        }

        beginTest ("The user's files are never changed");
        {
            expectEquals (folder.getNumberOfChildFiles (juce::File::findFiles), 4);
            expectEquals (broken.loadFileAsString(), juce::String ("this is not audio"));
        }

        folder.deleteRecursively();
    }
};

static SampleTests sampleTests;

} // namespace ks
