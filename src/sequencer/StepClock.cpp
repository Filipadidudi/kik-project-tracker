#include "sequencer/StepClock.h"

#include <algorithm>
#include <cmath>

namespace ks
{

namespace
{
    constexpr double stepsPerQuarter = 4.0;

    /** First step at or after a position. A step missed by less than 1 % of its
        length still counts: hosts round the position they report. */
    std::int64_t firstStepFrom (double position) noexcept
    {
        return static_cast<std::int64_t> (std::ceil (position * stepsPerQuarter - 0.01));
    }
}

void StepClock::process (double position, double bpm, double sampleRate, int numSamples, std::optional<Loop> loop) noexcept
{
    numSteps = 0;

    if (! (bpm > 0.0) || ! (sampleRate > 0.0) || ! std::isfinite (position) || std::abs (position) > 1.0e9 || numSamples <= 0)
        return;

    const auto quartersPerSample = bpm / 60.0 / sampleRate;

    // Small differences come from rounding or tempo changes, not from a jump:
    // keep counting, so that no step is played twice or lost.
    const auto difference = position - expected;

    if (! isRunning || difference < -0.02 || difference > 0.1)
        next = firstStepFrom (position);

    isRunning = true;

    // A loop shorter than a step cannot be meant as one.
    if (loop && loop->end - loop->start < 1.0 / stepsPerQuarter)
        loop.reset();

    for (int done = 0; done < numSamples;)
    {
        auto available = numSamples - done;
        const auto wraps = loop && position < loop->end && position + available * quartersPerSample >= loop->end;

        if (wraps)
            available = std::clamp (static_cast<int> (std::ceil ((loop->end - position) / quartersPerSample - 1.0e-6)), 1, available);

        for (; numSteps < maxStepsPerBlock; ++next)
        {
            const auto stepPosition = static_cast<double> (next) / stepsPerQuarter;
            const auto offset = std::max (0.0, std::ceil ((stepPosition - position) / quartersPerSample - 1.0e-6));

            if (offset >= available || (wraps && stepPosition >= loop->end - 1.0e-9))
                break;

            steps[static_cast<std::size_t> (numSteps++)] = { done + static_cast<int> (offset), next };
        }

        done += available;
        position += available * quartersPerSample;

        if (wraps)
        {
            position += loop->start - loop->end;
            next = firstStepFrom (position);
        }
    }

    expected = position;
}

} // namespace ks
