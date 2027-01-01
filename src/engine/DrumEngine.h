#pragma once

#include "engine/Kit.h"

#include <array>
#include <cstdint>
#include <memory>

namespace ks
{

/** Polyphonic one-shot player.

    Threading: prepare() runs while audio is stopped. Everything marked noexcept
    runs on the audio thread and neither allocates, locks nor touches the disk.
*/
class DrumEngine
{
public:
    static constexpr int maxVoices = 64;

    /** Above this many sounding voices the oldest is faded out, which keeps
        spare slots and avoids the click of a hard steal. */
    static constexpr int softVoiceLimit = 56;

    explicit DrumEngine (std::shared_ptr<const Kit> kitToUse);

    void prepare (double sampleRate);

    /** Silences everything at once. */
    void reset() noexcept;

    /** Starts a hit on the next rendered sample. velocity is 0..1. */
    void trigger (Instrument, float velocity, float semitones = 0.0f) noexcept;

    /** Fades out all sounding voices. */
    void stopAll() noexcept;

    /** Adds the voices to channels 0 and 1. Does nothing on a mono buffer. */
    void render (juce::AudioBuffer<float>&, int startSample, int numSamples) noexcept;

    int getNumActiveVoices() const noexcept;

    /** Immutable, so safe to read from any thread. */
    const Kit& getKit() const noexcept { return *kit; }

private:
    struct Voice
    {
        const SampleData* sample = nullptr;  ///< nullptr when idle.
        Instrument instrument = Instrument::kick;
        double position = 0.0;
        double increment = 1.0;
        float gain = 0.0f;
        float fade = 1.0f;
        float fadeStep = 0.0f;               ///< > 0 while fading out.
        std::uint64_t startOrder = 0;

        bool isActive() const noexcept { return sample != nullptr; }
        bool isFading() const noexcept { return fadeStep > 0.0f; }
    };

    Voice& findFreeVoice() noexcept;
    void startFade (Voice&) const noexcept;
    static void renderVoice (Voice&, float* left, float* right, int numSamples) noexcept;

    std::shared_ptr<const Kit> kit;
    std::array<Voice, maxVoices> voices;
    double hostSampleRate = 48000.0;
    float fadeOutStep = 0.005f;
    std::uint64_t nextStartOrder = 0;
};

} // namespace ks
