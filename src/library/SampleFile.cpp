#include "library/SampleFile.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>

namespace ks
{

juce::String SampleFile::getWildcard()
{
    return "*.wav;*.aif;*.aiff;*.flac"
#if JUCE_MAC
           ";*.mp3;*.m4a"
#endif
        ;
}

bool SampleFile::isSupported (const juce::File& file)
{
    return file.hasFileExtension (getWildcard().removeCharacters ("*"));
}

juce::Array<juce::File> SampleFile::findInFolder (const juce::File& folder)
{
    auto files = folder.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, false, getWildcard());
    std::sort (files.begin(), files.end(), [] (const auto& a, const auto& b)
    {
        return a.getFileName().compareNatural (b.getFileName()) < 0;
    });
    return files;
}

std::shared_ptr<const SampleData> SampleFile::makeMissing (const juce::File& file)
{
    auto sample = std::make_shared<SampleData>();
    sample->name = file.getFileNameWithoutExtension();
    sample->file = file;
    sample->isMissing = true;
    return sample;
}

SampleFile::Result SampleFile::load (const juce::File& file)
{
    const auto fail = [&] (const char* reason) { return Result { nullptr, file.getFileName() + " : " + juce::String::fromUTF8 (reason) }; };

    if (! file.existsAsFile())
        return fail ("introuvable");

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));

    if (reader == nullptr || reader->sampleRate < 1000.0 || reader->numChannels == 0 || reader->lengthInSamples <= 0)
        return fail ("illisible");

    if (static_cast<double> (reader->lengthInSamples) / reader->sampleRate > maxSeconds)
        return fail ("trop long, 30 s au maximum");

    auto sample = std::make_shared<SampleData>();
    sample->name = file.getFileNameWithoutExtension();
    sample->file = file;
    sample->sampleRate = reader->sampleRate;

    const auto length = static_cast<int> (reader->lengthInSamples);
    sample->audio.setSize (reader->numChannels > 1 ? 2 : 1, length);

    if (! reader->read (&sample->audio, 0, length, 0, true, true))
        return fail ("illisible");

    // A damaged float file must never send garbage to the speakers.
    for (int channel = 0; channel < sample->audio.getNumChannels(); ++channel)
    {
        auto* data = sample->audio.getWritePointer (channel);

        for (int i = 0; i < length; ++i)
            data[i] = std::isfinite (data[i]) ? juce::jlimit (-4.0f, 4.0f, data[i]) : 0.0f;
    }

    return { sample, {} };
}

} // namespace ks
