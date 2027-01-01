#include "engine/PlaceholderKit.h"

#include <array>
#include <cmath>
#include <functional>

namespace ks
{

namespace
{
    constexpr double rate = 48000.0;
    constexpr double twoPi = juce::MathConstants<double>::twoPi;

    double decay (double t, double timeConstant) { return t < 0.0 ? 0.0 : std::exp (-t / timeConstant); }

    /** Phase (in radians) of a tone gliding exponentially from `from` to `to` Hz. */
    double glidePhase (double t, double from, double to, double timeConstant)
    {
        return twoPi * (to * t + (from - to) * timeConstant * (1.0 - std::exp (-t / timeConstant)));
    }

    /** White noise through optional high-pass and low-pass stages. */
    class Noise
    {
    public:
        Noise (int seed, double highPassHz, double lowPassHz) : random (seed)
        {
            for (auto& f : highPass) f.setCoefficients (juce::IIRCoefficients::makeHighPass (rate, highPassHz));
            lowPass.setCoefficients (juce::IIRCoefficients::makeLowPass (rate, lowPassHz));
        }

        double next()
        {
            auto x = random.nextFloat() * 2.0f - 1.0f;
            for (auto& f : highPass) x = f.processSingleSampleRaw (x);
            return static_cast<double> (lowPass.processSingleSampleRaw (x));
        }

    private:
        juce::Random random;
        std::array<juce::IIRFilter, 2> highPass;
        juce::IIRFilter lowPass;
    };

    /** Six detuned square waves, the classic recipe for analogue cymbals. */
    double metal (double t, double base)
    {
        constexpr std::array<double, 6> ratios { 1.0, 1.342, 1.2312, 1.6532, 1.9523, 2.1523 };
        double sum = 0.0;

        for (auto ratio : ratios)
            sum += std::sin (twoPi * base * ratio * t) >= 0.0 ? 1.0 : -1.0;

        return sum / 6.0;
    }

    class Metal
    {
    public:
        Metal (double baseHz, double highPassHz) : base (baseHz)
        {
            for (auto& f : highPass) f.setCoefficients (juce::IIRCoefficients::makeHighPass (rate, highPassHz));
        }

        double at (double t)
        {
            auto x = static_cast<float> (metal (t, base));
            for (auto& f : highPass) x = f.processSingleSampleRaw (x);
            return static_cast<double> (x);
        }

    private:
        double base;
        std::array<juce::IIRFilter, 2> highPass;
    };

    /** Generates one channel: time in seconds in, sample out. */
    using Generator = std::function<double (double)>;
    using ChannelFactory = std::function<Generator (int channel)>;

    SampleData synthesise (double seconds, int numChannels, float peakDb, const ChannelFactory& factory)
    {
        SampleData result;
        result.sampleRate = rate;
        const auto length = static_cast<int> (seconds * rate);
        result.audio.setSize (numChannels, length);

        for (int channel = 0; channel < numChannels; ++channel)
        {
            const auto generate = factory (channel);

            for (int i = 0; i < length; ++i)
                result.audio.setSample (channel, i, static_cast<float> (generate (i / rate)));
        }

        const auto fade = juce::jmin (length, static_cast<int> (0.02 * rate));
        result.audio.applyGainRamp (length - fade, fade, 1.0f, 0.0f);
        result.audio.applyGain (juce::Decibels::decibelsToGain (peakDb) / result.audio.getMagnitude (0, length));
        return result;
    }
}

std::shared_ptr<const Kit> createPlaceholderKit()
{
    auto kit = std::make_shared<Kit>();
    using I = Instrument;

    (*kit)[I::kick] = synthesise (0.55, 1, -6.0f, [] (int)
    {
        return [click = Noise (1, 1500.0, 9000.0)] (double t) mutable
        {
            const auto body = std::sin (glidePhase (t, 210.0, 49.0, 0.028)) * decay (t, 0.16);
            return std::tanh (1.8 * body) + 0.25 * click.next() * decay (t, 0.003);
        };
    });

    (*kit)[I::snare] = synthesise (0.35, 2, -7.0f, [] (int channel)
    {
        return [wires = Noise (10 + channel, 1400.0, 11000.0)] (double t) mutable
        {
            const auto shell = std::sin (glidePhase (t, 290.0, 185.0, 0.012)) * decay (t, 0.055)
                             + 0.4 * std::sin (twoPi * 331.0 * t) * decay (t, 0.035);
            return std::tanh (1.3 * shell + 1.1 * wires.next() * (0.7 * decay (t, 0.075) + 0.5 * decay (t, 0.012)));
        };
    });

    (*kit)[I::clap] = synthesise (0.35, 2, -9.0f, [] (int channel)
    {
        return [noise = Noise (20 + channel, 900.0, 5500.0)] (double t) mutable
        {
            double envelope = 0.0;
            for (auto start : { 0.0, 0.011, 0.023 })
                envelope += t >= start && t < start + 0.011 ? decay (t - start, 0.004) : 0.0;

            return noise.next() * (envelope + 0.9 * decay (t - 0.034, 0.06));
        };
    });

    (*kit)[I::closedHat] = synthesise (0.12, 1, -15.0f, [] (int)
    {
        return [ring = Metal (540.0, 7500.0), air = Noise (30, 8000.0, 16000.0)] (double t) mutable
        {
            return (ring.at (t) + 0.5 * air.next()) * decay (t, 0.022);
        };
    });

    (*kit)[I::openHat] = synthesise (0.75, 1, -15.0f, [] (int)
    {
        return [ring = Metal (540.0, 7500.0), air = Noise (31, 8000.0, 16000.0)] (double t) mutable
        {
            return (ring.at (t) + 0.5 * air.next()) * decay (t, 0.17);
        };
    });

    (*kit)[I::rim] = synthesise (0.12, 1, -11.0f, [] (int)
    {
        return [click = Noise (40, 2500.0, 12000.0)] (double t) mutable
        {
            return std::sin (twoPi * 1720.0 * t) * decay (t, 0.010)
                 + 0.7 * std::sin (twoPi * 520.0 * t) * decay (t, 0.014)
                 + 0.5 * click.next() * decay (t, 0.002);
        };
    });

    (*kit)[I::tom] = synthesise (0.6, 1, -8.0f, [] (int)
    {
        return [skin = Noise (50, 400.0, 3500.0)] (double t) mutable
        {
            return std::tanh (1.3 * std::sin (glidePhase (t, 190.0, 112.0, 0.04)) * decay (t, 0.16))
                 + 0.3 * skin.next() * decay (t, 0.015);
        };
    });

    (*kit)[I::crash] = synthesise (2.4, 2, -12.0f, [] (int channel)
    {
        return [ring = Metal (channel == 0 ? 410.0 : 417.0, 3500.0), air = Noise (60 + channel, 3500.0, 15000.0)] (double t) mutable
        {
            return 0.5 * ring.at (t) * decay (t, 0.45) + air.next() * (0.6 * decay (t, 0.55) + 0.5 * decay (t, 0.05));
        };
    });

    (*kit)[I::ride] = synthesise (1.6, 2, -15.0f, [] (int channel)
    {
        return [ring = Metal (channel == 0 ? 620.0 : 626.0, 5000.0), air = Noise (70 + channel, 7000.0, 15000.0)] (double t) mutable
        {
            const auto ping = std::sin (twoPi * 3150.0 * t) * decay (t, 0.12);
            return ring.at (t) * (0.3 * decay (t, 0.45) + 0.5 * decay (t, 0.03)) + 0.15 * ping + 0.2 * air.next() * decay (t, 0.3);
        };
    });

    (*kit)[I::shaker] = synthesise (0.16, 1, -17.0f, [] (int)
    {
        return [beads = Noise (80, 5000.0, 12000.0)] (double t) mutable
        {
            return beads.next() * (1.0 - std::exp (-t / 0.012)) * decay (t, 0.035);
        };
    });

    (*kit)[I::tambourine] = synthesise (0.35, 1, -15.0f, [] (int)
    {
        return [jingles = Metal (1150.0, 7000.0), air = Noise (90, 7000.0, 15000.0)] (double t) mutable
        {
            const auto second = 0.6 * decay (t - 0.028, 0.06);
            return (jingles.at (t) + 0.6 * air.next()) * (decay (t, 0.018) + second);
        };
    });

    (*kit)[I::percussion] = synthesise (0.3, 1, -10.0f, [] (int)
    {
        return [slap = Noise (100, 1200.0, 6000.0)] (double t) mutable
        {
            return std::sin (glidePhase (t, 420.0, 335.0, 0.012)) * decay (t, 0.07)
                 + 0.3 * slap.next() * decay (t, 0.006);
        };
    });

    (*kit)[I::fx] = synthesise (0.9, 2, -13.0f, [] (int channel)
    {
        return [channel] (double t)
        {
            const auto wobble = 1.0 + 0.3 * std::sin (twoPi * 7.0 * t + channel * 1.5);
            return std::tanh (1.5 * std::sin (glidePhase (t, 1900.0, 90.0, 0.16)) * wobble) * decay (t, 0.25);
        };
    });

    for (auto& sample : kit->samples)
        sample.name = "Provisoire";

    return kit;
}

} // namespace ks
