#include "engine/DrumEngine.h"

#include <algorithm>
#include <cmath>

namespace ks
{

namespace
{
    constexpr double fadeOutSeconds = 0.005;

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

DrumEngine::DrumEngine (std::shared_ptr<const Kit> kitToUse)
    : kit (std::move (kitToUse))
{
    jassert (kit != nullptr);
}

void DrumEngine::prepare (double sampleRate)
{
    hostSampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
    fadeOutStep = static_cast<float> (1.0 / (fadeOutSeconds * hostSampleRate));
    reset();
}

void DrumEngine::reset() noexcept
{
    for (auto& voice : voices)
        voice = {};
}

void DrumEngine::trigger (Instrument instrument, float velocity, float semitones) noexcept
{
    const auto& sample = (*kit)[instrument];

    if (velocity <= 0.0f || sample.audio.getNumSamples() == 0)
        return;

    // Closing the hi-hat cuts the open one, as on a real kit.
    if (instrument == Instrument::closedHat || instrument == Instrument::openHat)
        for (auto& voice : voices)
            if (voice.isActive() && voice.instrument == Instrument::openHat)
                startFade (voice);

    auto& voice = findFreeVoice();
    voice = {};
    voice.sample = &sample;
    voice.instrument = instrument;
    voice.increment = sample.sampleRate / hostSampleRate * std::exp2 (static_cast<double> (semitones) / 12.0);
    voice.gain = gainForVelocity (velocity);
    voice.startOrder = ++nextStartOrder;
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
    if (numSamples <= 0 || buffer.getNumChannels() < 2)
        return;

    auto* left = buffer.getWritePointer (0, startSample);
    auto* right = buffer.getWritePointer (1, startSample);

    for (auto& voice : voices)
        if (voice.isActive())
            renderVoice (voice, left, right, numSamples);
}

void DrumEngine::renderVoice (Voice& voice, float* left, float* right, int numSamples) noexcept
{
    const auto& audio = voice.sample->audio;
    const auto length = audio.getNumSamples();
    const auto* sourceLeft = audio.getReadPointer (0);
    const auto* sourceRight = audio.getNumChannels() > 1 ? audio.getReadPointer (1) : sourceLeft;

    for (int i = 0; i < numSamples; ++i)
    {
        const auto index = static_cast<int> (voice.position);

        if (index >= length || voice.fade <= 0.0f)
        {
            voice.sample = nullptr;
            return;
        }

        const auto t = static_cast<float> (voice.position - index);
        const auto gain = voice.gain * voice.fade;
        const auto l = gain * readInterpolated (sourceLeft, length, index, t);
        const auto r = sourceRight == sourceLeft ? l : gain * readInterpolated (sourceRight, length, index, t);

        left[i] += l;
        right[i] += r;

        voice.position += voice.increment;
        voice.fade -= voice.fadeStep;
    }
}

} // namespace ks
