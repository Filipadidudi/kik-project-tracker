#pragma once

#include "engine/Kit.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace ks
{

/** Polyphonic one-shot player with one channel per instrument.

    Threading: prepare() runs while audio is stopped. Everything marked noexcept
    runs on the audio thread and neither allocates, locks nor touches the disk.
    setSample(), getSample() and collectGarbage() may be called from any thread
    EXCEPT the audio thread: a hit that is sounding keeps its old sample, which
    is freed later, never by the audio thread.
*/
class DrumEngine
{
public:
    static constexpr int maxVoices = 64;

    /** Above this many sounding voices the oldest is faded out, which keeps
        spare slots and avoids the click of a hard steal. */
    static constexpr int softVoiceLimit = 56;

    /** Where each instrument is added. */
    struct Output
    {
        float* left;
        float* right;
    };
    using Outputs = std::array<Output, numInstruments>;

    explicit DrumEngine (const Kit&);

    void prepare (double sampleRate);

    //==============================================================================
    /** Replaces the sound of an instrument for the next hits. */
    void setSample (Instrument, std::shared_ptr<const SampleData>);
    std::shared_ptr<const SampleData> getSample (Instrument) const;

    /** Frees the replaced samples that nothing plays any more. */
    void collectGarbage();

    /** Samples held in memory, replaced ones included. */
    int getNumSamplesInMemory() const;

    //==============================================================================
    /** Silences everything at once. */
    void reset() noexcept;

    /** Level of each side and pitch of the next hits. Level changes are smoothed
        while the instrument sounds. */
    void setChannel (Instrument, float leftGain, float rightGain, float semitones) noexcept;

    /** Starts a hit on the next rendered sample. velocity is 0..1. */
    void trigger (Instrument, float velocity, float semitones = 0.0f) noexcept;

    /** Fades out all sounding voices. */
    void stopAll() noexcept;

    /** Adds each instrument to its output. */
    void render (const Outputs&, int startSample, int numSamples) noexcept;

    /** Adds everything to channels 0 and 1. Does nothing on a mono buffer. */
    void render (juce::AudioBuffer<float>&, int startSample, int numSamples) noexcept;

    /** Call at the end of each audio block: lets collectGarbage() know that
        pointers read during the block are no longer in flight. */
    void endBlock() noexcept { finishedBlocks.fetch_add (1); }

    int getNumActiveVoices() const noexcept;

private:
    /** A sample owned by the engine, with the number of voices playing it. */
    struct Holder
    {
        explicit Holder (std::shared_ptr<const SampleData> d) : data (std::move (d)) {}

        const std::shared_ptr<const SampleData> data;
        std::atomic<int> numVoices { 0 };
        bool isReplaced = false;            ///< Guarded by ownerLock, as is the next one.
        std::uint64_t replacedAtBlock = 0;
    };

    struct Channel
    {
        std::atomic<Holder*> current { nullptr };
        juce::SmoothedValue<float> left { 1.0f }, right { 1.0f };
        float semitones = 0.0f;
        int numVoices = 0;
    };

    struct Voice
    {
        Holder* holder = nullptr;            ///< nullptr when idle.
        Instrument instrument = Instrument::kick;
        double position = 0.0;
        double increment = 1.0;
        float gain = 0.0f;
        float fade = 1.0f;
        float fadeStep = 0.0f;               ///< > 0 while fading out.
        std::uint64_t startOrder = 0;

        bool isActive() const noexcept { return holder != nullptr; }
        bool isFading() const noexcept { return fadeStep > 0.0f; }
    };

    static constexpr int chunkSize = 64;
    using ChunkGains = std::array<float, chunkSize>;

    Voice& findFreeVoice() noexcept;
    void startFade (Voice&) const noexcept;
    void release (Voice&) noexcept;
    void renderVoice (Voice&, float* left, float* right, const ChunkGains&, const ChunkGains&, int numSamples) noexcept;

    std::array<Channel, numInstruments> channels;
    std::array<Voice, maxVoices> voices;
    double hostSampleRate = 48000.0;
    float fadeOutStep = 0.005f;
    std::uint64_t nextStartOrder = 0;

    std::atomic<std::uint64_t> finishedBlocks { 0 };

    juce::CriticalSection ownerLock;         ///< Never taken by the audio thread.
    std::vector<std::unique_ptr<Holder>> holders;
};

} // namespace ks
