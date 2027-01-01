#pragma once

#include "core/Instrument.h"
#include "core/SpscQueue.h"
#include "engine/DrumEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace ks
{

namespace ParamIDs
{
    // Parameter IDs are saved in Ableton projects: never rename or reuse one.
    inline constexpr auto masterGain = "master_gain";
}

/** A hit that was just played, for the interface to animate. */
struct HitEvent
{
    int note;
    Instrument instrument;
    float velocity;
};

/** Written by the audio thread, read by the interface. Values are independent
    of each other, so relaxed atomics are enough. */
struct LiveStatus
{
    std::atomic<bool> hostProvidesTempo { false };
    std::atomic<double> bpm { 0.0 };
    std::atomic<bool> isPlaying { false };
    std::atomic<double> ppqPosition { 0.0 };
    std::atomic<double> sampleRate { 0.0 };
    std::atomic<int> blockSize { 0 };
    std::atomic<int> activeVoices { 0 };
};

class PluginProcessor final : public juce::AudioProcessor
{
public:
    /** Bump when the saved format changes, and keep reading the older ones. */
    static constexpr int stateSchemaVersion = 1;

    static constexpr int defaultEditorWidth = 960;
    static constexpr int defaultEditorHeight = 627;

    PluginProcessor();

    void prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void reset() override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "KIK SNARE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==============================================================================
    // Interface side. Call these from the message thread only.

    /** Plays a note on the next audio block. */
    void auditionNote (int midiNote, float velocity) noexcept;

    bool popHit (HitEvent& event) noexcept { return hitsForUi.pop (event); }
    const Kit& getKit() const noexcept { return engine.getKit(); }
    const LiveStatus& getStatus() const noexcept { return status; }
    juce::AudioProcessorValueTreeState& getParameters() noexcept { return parameters; }

    juce::Point<int> getEditorSize() const noexcept;
    void setEditorSize (int width, int height) noexcept;

    /** Id of the chosen studio room. Independent of the sounds. */
    juce::String getStudioRoom() const;
    void setStudioRoom (const juce::String& id);

private:
    void playNote (int note, float velocity) noexcept;
    void handleMidi (const juce::MidiMessageMetadata&) noexcept;
    void updateTransportStatus() noexcept;

    struct AuditionEvent
    {
        int note;
        float velocity;
    };

    DrumEngine engine;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float>* masterGainDb = nullptr;
    juce::SmoothedValue<float> masterGain;

    LiveStatus status;
    SpscQueue<HitEvent, 256> hitsForUi;      ///< audio -> interface
    SpscQueue<AuditionEvent, 64> notesFromUi; ///< interface -> audio

    std::atomic<int> editorWidth { defaultEditorWidth };
    std::atomic<int> editorHeight { defaultEditorHeight };

    juce::CriticalSection roomLock;          ///< Never taken by the audio thread.
    juce::String studioRoom;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};

} // namespace ks
