#include "engine/PlaceholderKit.h"
#include "plugin/PluginProcessor.h"
#include "ui/PluginEditor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <iostream>

namespace
{
    struct ConsoleLogger final : juce::Logger
    {
        void logMessage (const juce::String& message) override { std::cout << message << std::endl; }
    };

    int saveScreenshot (const juce::File& file)
    {
        ks::PluginProcessor processor;
        processor.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        juce::MidiBuffer midi;

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
        midi.addEvent (juce::MidiMessage::noteOn (10, 36, 1.0f), 0);
        midi.addEvent (juce::MidiMessage::noteOn (10, 42, 0.4f), 0);
        processor.processBlock (buffer, midi);
        dynamic_cast<ks::PluginEditor&> (*editor).updateFrame (0.0);

        file.deleteFile();
        juce::FileOutputStream stream (file);
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
        return stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream) ? 0 : 1;
    }

    /** Writes each placeholder sound to a WAV file, for listening and measuring. */
    int exportKit (const juce::File& folder)
    {
        if (folder.createDirectory().failed())
            return 1;

        const auto kit = ks::createPlaceholderKit();

        for (std::size_t i = 0; i < ks::numInstruments; ++i)
        {
            const auto instrument = ks::instrumentAt (i);
            const auto& sample = (*kit)[instrument];
            const auto file = folder.getChildFile (juce::String (ks::getInfo (instrument).id) + ".wav");
            file.deleteFile();

            std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
            const auto writer = juce::WavAudioFormat().createWriterFor (
                stream, juce::AudioFormatWriterOptions().withSampleRate (sample.sampleRate)
                                                        .withNumChannels (sample.audio.getNumChannels())
                                                        .withBitsPerSample (24));

            if (writer == nullptr || ! writer->writeFromAudioSampleBuffer (sample.audio, 0, sample.audio.getNumSamples()))
                return 1;
        }

        return 0;
    }
}

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    const juce::ArgumentList args (argc, argv);

    if (args.containsOption ("--screenshot"))
        return saveScreenshot (args.getFileForOption ("--screenshot"));

    if (args.containsOption ("--export-kit"))
        return exportKit (args.getFileForOption ("--export-kit"));

    ConsoleLogger logger;
    juce::Logger::setCurrentLogger (&logger);

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    runner.runAllTests (20270101);

    int failures = 0, passes = 0;

    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        failures += runner.getResult (i)->failures;
        passes += runner.getResult (i)->passes;
    }

    juce::Logger::setCurrentLogger (nullptr);
    std::cout << "\n" << passes << " checks passed, " << failures << " failed" << std::endl;
    return failures == 0 && passes > 0 ? 0 : 1;
}
