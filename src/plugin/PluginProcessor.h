#pragma once

#include "core/Instrument.h"
#include "core/SpscQueue.h"
#include "engine/DrumEngine.h"
#include "plugin/SampleSlots.h"
#include "sequencer/Pattern.h"
#include "sequencer/StepClock.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace ks
{

namespace ParamIDs
{
    // Parameter IDs are saved in Ableton projects: never rename or reuse one.
    inline constexpr auto masterGain = "master_gain";

    // One of each per instrument: "snare_volume", "open_hat_pan"...
    enum class Channel { volume, pan, pitch, mute, solo, direct };
    juce::String forChannel (Instrument, Channel);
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
    std::atomic<int> currentStep { -1 };  ///< Step of the pattern being played, or -1.
};

class PluginProcessor final : public juce::AudioProcessor
{
public:
    /** Bump when the saved format changes, and keep reading the older ones. */
    static constexpr int stateSchemaVersion = 2;

    static constexpr int defaultEditorWidth = 960;
    static constexpr int defaultEditorHeight = 627;

    PluginProcessor();
    explicit PluginProcessor (Kit builtInKit);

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
    double getTailLengthSeconds() const override;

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
    /** The sounds of the instruments. */
    SampleSlots& getSamples() noexcept { return samples; }

    Pattern getPattern() const;
    void setPattern (const Pattern&);

    /** Play: the pattern follows the DAW when it runs, and plays by itself when
        the DAW is stopped, until the DAW has run and stopped again. */
    void startSequencer() noexcept;
    void stopSequencer() noexcept;
    /** True while the pattern is actually playing. */
    bool isSequencerRunning() const noexcept;

    /** Tells the DAW that the project has unsaved changes. */
    void markProjectChanged();
    /** Housekeeping while an interface is open. */
    void collectGarbage() { engine.collectGarbage(); }

    const LiveStatus& getStatus() const noexcept { return status; }
    juce::AudioProcessorValueTreeState& getParameters() noexcept { return parameters; }

    juce::Point<int> getEditorSize() const noexcept;
    void setEditorSize (int width, int height) noexcept;

    /** Id of the chosen studio room. Independent of the sounds. */
    juce::String getStudioRoom() const;
    void setStudioRoom (const juce::String& id);

private:
    struct ChannelParameters
    {
        std::atomic<float>* volume; std::atomic<float>* pan; std::atomic<float>* pitch;
        std::atomic<float>* mute; std::atomic<float>* solo; std::atomic<float>* direct;
    };

    static BusesProperties createBuses();
    void playNote (int note, float velocity) noexcept;
    void playStep (const StepClock::Step&) noexcept;
    void handleMidi (const juce::MidiMessageMetadata&) noexcept;
    void updateChannels() noexcept;
    DrumEngine::Outputs findOutputs (juce::AudioBuffer<float>&) const noexcept;
    void updateSequencer (int numSamples) noexcept;

    struct AuditionEvent
    {
        int note;
        float velocity;
    };

    DrumEngine engine;
    SampleSlots samples;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float>* masterGainDb = nullptr;
    juce::SmoothedValue<float> masterGain;
    std::array<ChannelParameters, numInstruments> channelParameters {};

    StepClock clock;                         ///< Audio thread only, as the next two.
    double freePosition = 0.0;               ///< When the DAW gives no position.
    bool hostWasPlaying = false;
    SharedPattern livePattern;
    std::atomic<bool> sequencerOn { false };
    std::atomic<bool> playsWithoutHost { false };

    LiveStatus status;
    SpscQueue<HitEvent, 256> hitsForUi;      ///< audio -> interface
    SpscQueue<AuditionEvent, 64> notesFromUi; ///< interface -> audio

    std::atomic<int> editorWidth { defaultEditorWidth };
    std::atomic<int> editorHeight { defaultEditorHeight };

    juce::CriticalSection uiStateLock;       ///< Never taken by the audio thread.
    juce::String studioRoom;
    Pattern pattern;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};

} // namespace ks
