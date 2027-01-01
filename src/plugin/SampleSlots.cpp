#include "plugin/SampleSlots.h"

#include "library/SampleFile.h"

namespace ks
{

namespace
{
    namespace IDs
    {
        const juce::Identifier kit { "KIT" };
        const juce::Identifier sample { "SAMPLE" };
        const juce::Identifier instrument { "instrument" };
        const juce::Identifier path { "path" };
    }
}

SampleSlots::SampleSlots (DrumEngine& e, Kit builtInKit) : engine (e), builtIn (std::move (builtInKit)) {}

void SampleSlots::commit (Instrument instrument, std::shared_ptr<const SampleData> sample)
{
    engine.setSample (instrument, std::move (sample));
    ++version;
}

void SampleSlots::load (Instrument instrument, const juce::File& file)
{
    worker.addJob ([this, instrument, file, asked = generation.load()]
    {
        if (tryLoad (instrument, file, asked))
            findMissingIn (file.getParentDirectory(), asked);
    });
}

bool SampleSlots::tryLoad (Instrument instrument, const juce::File& file, int jobGeneration)
{
    auto result = SampleFile::load (file);

    if (result.sample == nullptr)
    {
        addMessage (result.error);
        return false;
    }

    const juce::ScopedLock lock (commitLock);

    if (jobGeneration != generation.load())
        return false;

    commit (instrument, std::move (result.sample));
    return true;
}

void SampleSlots::findMissingIn (const juce::File& folder, int jobGeneration)
{
    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto current = get (instrumentAt (i));

        if (current->isMissing)
            if (const auto candidate = folder.getChildFile (current->file.getFileName()); candidate.existsAsFile())
                tryLoad (instrumentAt (i), candidate, jobGeneration);
    }
}

void SampleSlots::browse (Instrument instrument, Browse direction)
{
    worker.addJob ([this, instrument, direction, asked = generation.load()] { runBrowse (instrument, direction, asked); });
}

void SampleSlots::runBrowse (Instrument instrument, Browse direction, int jobGeneration)
{
    const auto current = get (instrument)->file;

    if (current == juce::File())
        return;

    auto files = SampleFile::findInFolder (current.getParentDirectory());
    auto position = files.indexOf (current);
    files.removeAllInstancesOf (current);

    if (files.isEmpty())
    {
        addMessage (juce::String::fromUTF8 ("Pas d'autre son dans ce dossier"));
        return;
    }

    // After the removal, the next file took the place of the current one.
    position = juce::jmax (0, position);

    if (direction == Browse::random)
        position = juce::Random (juce::Time::getHighResolutionTicks()).nextInt (files.size());
    else if (direction == Browse::previous)
        position += files.size() - 1;

    // Skips the files that cannot be used.
    constexpr int maxAttempts = 10;

    for (int i = 0; i < juce::jmin (maxAttempts, files.size()); ++i)
    {
        const auto step = direction == Browse::previous ? files.size() - i : i;
        auto result = SampleFile::load (files[(position + step) % files.size()]);

        if (result.sample == nullptr)
            continue;

        const juce::ScopedLock lock (commitLock);

        if (jobGeneration == generation.load())
            commit (instrument, std::move (result.sample));

        return;
    }

    addMessage ("Aucun son lisible dans ce dossier");
}

void SampleSlots::restoreBuiltIn (Instrument instrument)
{
    const juce::ScopedLock lock (commitLock);
    ++generation;
    commit (instrument, builtIn[instrument]);
}

void SampleSlots::addMessage (const juce::String& text)
{
    const juce::ScopedLock lock (messageLock);
    messages.add (text);
}

bool SampleSlots::popMessage (juce::String& text)
{
    const juce::ScopedLock lock (messageLock);

    if (messages.isEmpty())
        return false;

    text = messages[0];
    messages.remove (0);
    return true;
}

juce::ValueTree SampleSlots::toValueTree() const
{
    juce::ValueTree tree (IDs::kit);

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto sample = get (instrumentAt (i));

        if (sample->file == juce::File())
            continue; // Built-in sound.

        juce::ValueTree child (IDs::sample);
        child.setProperty (IDs::instrument, getInfo (instrumentAt (i)).id, nullptr);
        child.setProperty (IDs::path, sample->file.getFullPathName(), nullptr);
        tree.appendChild (child, nullptr);
    }

    return tree;
}

void SampleSlots::restore (const juce::ValueTree& tree)
{
    const juce::ScopedLock lock (commitLock);
    ++generation;
    juce::StringArray missing;

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto instrument = instrumentAt (i);
        const auto path = tree.getChildWithProperty (IDs::instrument, getInfo (instrument).id).getProperty (IDs::path).toString();
        const auto current = get (instrument);

        if (! juce::File::isAbsolutePath (path))
        {
            if (current != builtIn[instrument])
                commit (instrument, builtIn[instrument]);

            continue;
        }

        const juce::File file (path);

        if (current->file == file && ! current->isMissing)
            continue;

        auto sample = SampleFile::load (file).sample;

        if (sample == nullptr)
        {
            missing.add (getInfo (instrument).label);
            sample = SampleFile::makeMissing (file);
        }

        commit (instrument, std::move (sample));
    }

    if (! missing.isEmpty())
        addMessage ((missing.size() > 1 ? "Sons introuvables : " : "Son introuvable : ") + missing.joinIntoString (", "));
}

} // namespace ks
