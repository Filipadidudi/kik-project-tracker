#pragma once

#include "engine/DrumEngine.h"

#include <juce_data_structures/juce_data_structures.h>

#include <atomic>

namespace ks
{

/** Which sound each instrument plays: loads the user's files in the background
    and hands them to the engine. Never used by the audio thread. */
class SampleSlots
{
public:
    enum class Browse { previous, next, random };

    SampleSlots (DrumEngine&, Kit builtInKit);

    std::shared_ptr<const SampleData> get (Instrument i) const { return engine.getSample (i); }
    bool hasUserFile (Instrument i) const { return get (i)->file != juce::File(); }

    /** Loads a file in the background. The current sound stays on failure.
        Sounds missing since the project was moved are also looked for, by name,
        in the folder of the new file. */
    void load (Instrument, const juce::File&);

    /** Loads another sound of the same folder in the background. */
    void browse (Instrument, Browse);

    void restoreBuiltIn (Instrument);

    /** Changes every time a sound was replaced. */
    int getVersion() const noexcept { return version.load(); }

    /** True once per sentence to show to the user. */
    bool popMessage (juce::String&);

    juce::ValueTree toValueTree() const;

    /** Waits for the files: the project is ready to play when this returns.
        Files that are already loaded are not read again. */
    void restore (const juce::ValueTree&);

    bool isBusy() const { return worker.getNumJobs() > 0; }

private:
    void commit (Instrument, std::shared_ptr<const SampleData>);
    bool tryLoad (Instrument, const juce::File&, int jobGeneration);
    void runBrowse (Instrument, Browse, int jobGeneration);
    void findMissingIn (const juce::File& folder, int jobGeneration);
    void addMessage (const juce::String&);

    DrumEngine& engine;
    const Kit builtIn;

    /** Background results are dropped when this changed since they were asked for. */
    std::atomic<int> generation { 0 };
    std::atomic<int> version { 0 };

    juce::CriticalSection commitLock, messageLock;
    juce::StringArray messages;

    juce::ThreadPool worker { juce::ThreadPoolOptions().withThreadName ("KIK SNARE samples").withNumberOfThreads (1) };
};

} // namespace ks
