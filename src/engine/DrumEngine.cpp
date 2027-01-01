#include "engine/DrumEngine.h"

#include <algorithm>
#include <cmath>

namespace ks
{

namespace
{
    constexpr double fadeOutSeconds = 0.005;
    constexpr double gainRampSeconds = 0.01;

    /** Velocity 1.0 is unity gain; 0.5 is about -9 dB. */
    float gainForVelocity (float velocity) noexcept
    {
        return std::pow (std::clamp (velocity, 0.0f, 1.0f), 1.5f);
    }

    /** 4-point, 3rd-order Hermite interpolation between y1 and y2. */
    float hermite (float y0, float y1, float y2, float y3, float t) noexcept
    {
        const auto c1 = 0.5f * (y2 - y0);
        const auto c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const auto c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }

    float readInterpolated (const float* data, int length, int index, float t) noexcept
    {
        const auto at = [=] (int i) noexcept { return i >= 0 && i < length ? data[i] : 0.0f; };
        return hermite (at (index - 1), data[index], at (index + 1), at (index + 2), t);
    }
}

DrumEngine::DrumEngine (const Kit& kit)
{
    for (std::size_t i = 0; i < numInstruments; ++i)
        setSample (instrumentAt (i), kit.samples[i]);
}

void DrumEngine::prepare (double sampleRate)
{
    hostSampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
    fadeOutStep = static_cast<float> (1.0 / (fadeOutSeconds * hostSampleRate));
    reset();

    for (auto& channel : channels)
    {
        channel.left.reset (hostSampleRate, gainRampSeconds);
        channel.right.reset (hostSampleRate, gainRampSeconds);
    }
}

//==============================================================================
void DrumEngine::setSample (Instrument instrument, std::shared_ptr<const SampleData> sample)
{
    jassert (sample != nullptr);

    {
        const juce::ScopedLock lock (ownerLock);
        holders.push_back (std::make_unique<Holder> (std::move (sample)));

        if (auto* old = channels[indexOf (instrument)].current.exchange (holders.back().get()))
        {
            // The audio thread may have read the old pointer just before the
            // exchange: it is out of flight once the current block has finished.
            old->isReplaced = true;
            old->replacedAtBlock = finishedBlocks.load();
        }
    }

    collectGarbage();
}

std::shared_ptr<const SampleData> DrumEngine::getSample (Instrument instrument) const
{
    const juce::ScopedLock lock (ownerLock);
    return channels[indexOf (instrument)].current.load()->data;
}

void DrumEngine::collectGarbage()
{
    const juce::ScopedLock lock (ownerLock);
    const auto finished = finishedBlocks.load();

    std::erase_if (holders, [finished] (const auto& holder)
    {
        return holder->isReplaced && finished > holder->replacedAtBlock && holder->numVoices.load() == 0;
    });
}

int DrumEngine::getNumSamplesInMemory() const
{
    const juce::ScopedLock lock (ownerLock);
    return static_cast<int> (holders.size());
}

//==============================================================================
void DrumEngine::reset() noexcept
{
    for (auto& voice : voices)
        if (voice.isActive())
            release (voice);
}

void DrumEngine::release (Voice& voice) noexcept
{
    --channels[indexOf (voice.instrument)].numVoices;
    voice.holder->numVoices.fetch_sub (1);
    voice = {};
}

void DrumEngine::setChannel (Instrument instrument, float leftGain, float rightGain, float semitones) noexcept
{
    auto& channel = channels[indexOf (instrument)];
    channel.semitones = semitones;

    if (channel.numVoices > 0)
    {
        channel.left.setTargetValue (leftGain);
        channel.right.setTargetValue (rightGain);
    }
    else
    {
        channel.left.setCurrentAndTargetValue (leftGain);
        channel.right.setCurrentAndTargetValue (rightGain);
    }
}

void DrumEngine::trigger (Instrument instrument, float velocity, float semitones) noexcept
{
    auto& channel = channels[indexOf (instrument)];
    auto* const holder = channel.current.load();
    const auto& sample = *holder->data;

    if (velocity <= 0.0f || sample.audio.getNumSamples() == 0)
        return;

    // Closing the hi-hat cuts the open one, as on a real kit.
    if (instrument == Instrument::closedHat || instrument == Instrument::openHat)
        for (auto& voice : voices)
            if (voice.isActive() && voice.instrument == Instrument::openHat)
                startFade (voice);

    auto& voice = findFreeVoice();

    if (voice.isActive())
        release (voice);

    voice.holder = holder;
    voice.instrument = instrument;
    voice.increment = sample.sampleRate / hostSampleRate * std::exp2 (static_cast<double> (semitones + channel.semitones) / 12.0);
    voice.gain = gainForVelocity (velocity);
    voice.startOrder = ++nextStartOrder;
    holder->numVoices.fetch_add (1);
    ++channel.numVoices;
}

void DrumEngine::stopAll() noexcept
{
    for (auto& voice : voices)
        if (voice.isActive())
            startFade (voice);
}

int DrumEngine::getNumActiveVoices() const noexcept
{
    return static_cast<int> (std::count_if (voices.begin(), voices.end(),
                                            [] (const Voice& v) { return v.isActive(); }));
}

void DrumEngine::startFade (Voice& voice) const noexcept
{
    if (! voice.isFading())
        voice.fadeStep = fadeOutStep;
}

DrumEngine::Voice& DrumEngine::findFreeVoice() noexcept
{
    Voice* idle = nullptr;
    Voice* oldest = nullptr;
    Voice* oldestSustained = nullptr;
    int numSustained = 0;

    for (auto& voice : voices)
    {
        if (! voice.isActive())
        {
            if (idle == nullptr)
                idle = &voice;

            continue;
        }

        if (oldest == nullptr || voice.startOrder < oldest->startOrder)
            oldest = &voice;

        if (! voice.isFading())
        {
            ++numSustained;

            if (oldestSustained == nullptr || voice.startOrder < oldestSustained->startOrder)
                oldestSustained = &voice;
        }
    }

    if (numSustained >= softVoiceLimit)
        startFade (*oldestSustained);

    // Only reached when more than 8 hits land within 5 ms at full polyphony.
    return idle != nullptr ? *idle : *oldest;
}

void DrumEngine::render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept
{
    if (buffer.getNumChannels() < 2)
        return;

    Outputs outputs;
    outputs.fill ({ buffer.getWritePointer (0), buffer.getWritePointer (1) });
    render (outputs, startSample, numSamples);
}

void DrumEngine::render (const Outputs& outputs, int startSample, int numSamples) noexcept
{
    ChunkGains leftGains, rightGains;

    // Voices of one channel share the same gain ramp, computed chunk by chunk.
    for (int done = 0; done < numSamples;)
    {
        const auto count = juce::jmin (chunkSize, numSamples - done);

        for (std::size_t i = 0; i < numInstruments; ++i)
        {
            auto& channel = channels[i];

            if (channel.numVoices == 0)
                continue;

            for (std::size_t n = 0; n < static_cast<std::size_t> (count); ++n)
            {
                leftGains[n] = channel.left.getNextValue();
                rightGains[n] = channel.right.getNextValue();
            }

            for (auto& voice : voices)
                if (voice.isActive() && indexOf (voice.instrument) == i)
                    renderVoice (voice, outputs[i].left + startSample + done, outputs[i].right + startSample + done,
                                 leftGains, rightGains, count);
        }

        done += count;
    }
}

void DrumEngine::renderVoice (Voice& voice, float* left, float* right, const ChunkGains& leftGains, const ChunkGains& rightGains, int numSamples) noexcept
{
    const auto& audio = voice.holder->data->audio;
    const auto length = audio.getNumSamples();
    const auto* sourceLeft = audio.getReadPointer (0);
    const auto* sourceRight = audio.getNumChannels() > 1 ? audio.getReadPointer (1) : sourceLeft;

    for (int i = 0; i < numSamples; ++i)
    {
        const auto index = static_cast<int> (voice.position);

        if (index >= length || voice.fade <= 0.0f)
        {
            release (voice);
            return;
        }

        const auto t = static_cast<float> (voice.position - index);
        const auto gain = voice.gain * voice.fade;
        const auto l = gain * readInterpolated (sourceLeft, length, index, t);
        const auto r = sourceRight == sourceLeft ? l : gain * readInterpolated (sourceRight, length, index, t);

        left[i] += l * leftGains[static_cast<std::size_t> (i)];
        right[i] += r * rightGains[static_cast<std::size_t> (i)];

        voice.position += voice.increment;
        voice.fade -= voice.fadeStep;
    }
}

} // namespace ks
