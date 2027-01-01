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

    bool savePng (const juce::Image& image, const juce::File& file)
    {
        file.deleteFile();
        juce::FileOutputStream stream (file);
        return stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream);
    }

    /** The whole editor, just after the given notes were played. */
    int saveScreenshot (const juce::File& file, const juce::String& notes, const juce::String& room, int cardNote, const juce::String& page,
                        const juce::String& size, bool isPlaying)
    {
        ks::PluginProcessor processor;
        processor.setStudioRoom (room);
        if (size.contains ("x"))
            processor.setEditorSize (size.upToFirstOccurrenceOf ("x", false, false).getIntValue(), size.fromFirstOccurrenceOf ("x", false, false).getIntValue());
        processor.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
        auto& pluginEditor = dynamic_cast<ks::PluginEditor&> (*editor);
        pluginEditor.setPixelDensity (2);
        pluginEditor.showCard (cardNote);
        if (page == "settings") pluginEditor.showSettings (true);
        if (page == "groove")   pluginEditor.showGroove (true);
        if (page == "mix")      pluginEditor.showMix (true);
        if (page == "more")
            for (auto* child : pluginEditor.getCard().getChildren())
                if (auto* button = dynamic_cast<juce::Button*> (child); button != nullptr && button->getButtonText() == "More")
                    button->onClick();

        if (isPlaying)
        {
            processor.startSequencer();
            for (int i = 0; i < 125; ++i) { buffer.clear(); juce::MidiBuffer none; processor.processBlock (buffer, none); }
        }

        double now = 1000.0;
        pluginEditor.updateFrame (now);

        // "38,36;42" plays 38 and 36 together, then 42 a little later.
        for (const auto& step : juce::StringArray::fromTokens (notes, ";", {}))
        {
            juce::MidiBuffer midi;
            for (const auto& note : juce::StringArray::fromTokens (step, ",", {}))
                midi.addEvent (juce::MidiMessage::noteOn (10, note.getIntValue(), 1.0f), 0);

            processor.processBlock (buffer, midi);
            pluginEditor.updateFrame (now += 0.3);
        }

        pluginEditor.updateFrame (now + 0.03);
        return savePng (editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f), file) ? 0 : 1;
    }

    bool saveWav (const juce::AudioBuffer<float>& audio, double sampleRate, const juce::File& file)
    {
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        const auto writer = juce::WavAudioFormat().createWriterFor (
            stream, juce::AudioFormatWriterOptions().withSampleRate (sampleRate)
                                                    .withNumChannels (audio.getNumChannels())
                                                    .withBitsPerSample (24));
        return writer != nullptr && writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
    }

    /** Plays a fixed demo groove through the real plugin and saves what it shows
        (numbered PNG files, 25 per second) and what it sounds like (audio.wav). */
    int saveDemo (const juce::File& folder)
    {
        constexpr int framesPerSecond = 25, samplesPerFrame = 1920, sixteenths = 64;
        constexpr double sampleRate = framesPerSecond * samplesPerFrame;
        constexpr double samplesPerStep = sampleRate * 60.0 / 92.0 / 4.0; // 92 BPM
        struct Hit { int note; float velocity; std::vector<int> steps; }; // Steps within one bar.
        const std::vector<Hit> bar { { 36, 0.95f, { 0, 7, 10 } }, { 38, 0.9f, { 4, 12 } }, { 38, 0.25f, { 9 } },
                                     { 42, 0.75f, { 0, 4, 8, 12 } }, { 42, 0.45f, { 2, 6, 10 } }, { 46, 0.6f, { 14 } } };

        juce::MidiBuffer song;
        const auto add = [&] (int step, int note, float velocity)
        {
            song.addEvent (juce::MidiMessage::noteOn (10, note, velocity), juce::roundToInt (step * samplesPerStep));
        };

        for (int start = 0; start < sixteenths; start += 16)
            for (const auto& hit : bar)
                for (const auto step : hit.steps)
                    if (start + step < sixteenths - 4)
                        add (start + step, hit.note, hit.velocity);

        add (0, 49, 0.7f);
        add (32, 49, 0.8f);
        add (39, 54, 0.8f);
        add (47, 63, 0.9f);
        for (const auto& [step, note] : std::vector<std::pair<int, int>> { { 60, 48 }, { 61, 48 }, { 62, 41 }, { 63, 41 } })
            add (step, note, 0.9f);

        if (folder.createDirectory().failed())
            return 1;

        ks::PluginProcessor processor;
        processor.prepareToPlay (sampleRate, samplesPerFrame);
        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
        auto& pluginEditor = dynamic_cast<ks::PluginEditor&> (*editor);
        pluginEditor.setPixelDensity (2);
        int currentBar = 0;

        const auto numFrames = static_cast<int> (sixteenths * samplesPerStep / samplesPerFrame);
        juce::AudioBuffer<float> audio (2, numFrames * samplesPerFrame);

        for (int frame = 0; frame < numFrames; ++frame)
        {
            const auto start = frame * samplesPerFrame;
            juce::AudioBuffer<float> block (audio.getArrayOfWritePointers(), 2, start, samplesPerFrame);
            juce::MidiBuffer midi;
            midi.addEvents (song, start, samplesPerFrame, -start);
            processor.processBlock (block, midi);

            if (const auto now = static_cast<int> (start / (16 * samplesPerStep)); now > currentBar && now < 4) // One room per bar.
            {
                currentBar = now;
                pluginEditor.changeRoom (1);
            }

            pluginEditor.updateFrame (1000.0 + static_cast<double> (frame) / framesPerSecond);

            if (! savePng (editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f),
                           folder.getChildFile (juce::String (frame).paddedLeft ('0', 4) + ".png")))
                return 1;
        }

        return saveWav (audio, sampleRate, folder.getChildFile ("audio.wav")) ? 0 : 1;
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
            const auto& sample = *kit[instrument];

            if (! saveWav (sample.audio, sample.sampleRate, folder.getChildFile (juce::String (ks::getInfo (instrument).id) + ".wav")))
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
        return saveScreenshot (args.getFileForOption ("--screenshot"), args.getValueForOption ("--notes"), args.getValueForOption ("--room"),
                               args.containsOption ("--card") ? args.getValueForOption ("--card").getIntValue() : -1,
                               args.getValueForOption ("--page"), args.getValueForOption ("--size"), args.containsOption ("--play"));

    if (args.containsOption ("--demo"))
        return saveDemo (args.getFileForOption ("--demo"));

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
