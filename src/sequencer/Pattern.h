#pragma once

#include "core/Instrument.h"

#include <juce_data_structures/juce_data_structures.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace ks
{

/** A drum part: 1 to 4 bars of 16 steps, one row per instrument. */
struct Pattern
{
    static constexpr int stepsPerBar = 16, maxBars = 4, maxSteps = stepsPerBar * maxBars;
    static constexpr std::uint8_t ghost = 45, normal = 100, accent = 127;

    juce::String name;
    int bars = 1;
    std::array<std::array<std::uint8_t, maxSteps>, numInstruments> velocities {};  ///< 0: no hit.

    std::uint8_t& at (Instrument i, int step) noexcept      { return velocities[indexOf (i)][static_cast<std::size_t> (step)]; }
    std::uint8_t at (Instrument i, int step) const noexcept { return velocities[indexOf (i)][static_cast<std::size_t> (step)]; }
    int getNumSteps() const noexcept { return bars * stepsPerBar; }
    bool isEmpty() const noexcept;
    bool operator== (const Pattern&) const = default;

    /** Adds a copy of one bar at the end. Does nothing at 4 bars. */
    void addBar (int barToCopy);
    /** Removes the last bar. Does nothing at 1 bar. */
    void removeLastBar();

    juce::ValueTree toValueTree() const;
    /** Ignores unknown instruments and out-of-range values. */
    static Pattern fromValueTree (const juce::ValueTree&);

    /** Built-in starting points. The first one is what a new instance contains. */
    static const std::vector<Pattern>& getPresets();
};

/** The pattern as the audio thread sees it: each step is an atomic, so editing
    while it plays needs neither a lock nor a copy. */
class SharedPattern
{
public:
    void set (const Pattern&) noexcept;
    int getNumSteps() const noexcept { return numSteps.load (std::memory_order_relaxed); }
    std::uint8_t getVelocity (Instrument i, int step) const noexcept
    {
        return steps[indexOf (i)][static_cast<std::size_t> (step)].load (std::memory_order_relaxed);
    }

private:
    std::array<std::array<std::atomic<std::uint8_t>, Pattern::maxSteps>, numInstruments> steps {};
    std::atomic<int> numSteps { Pattern::stepsPerBar };
};

} // namespace ks
