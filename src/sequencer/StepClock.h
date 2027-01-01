#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace ks
{

/** Turns a position in the song into steps (sixteenth notes) placed on exact
    samples. It has no tempo of its own: the position given for each block is the
    truth, so it cannot drift from the DAW. Runs on the audio thread. */
class StepClock
{
public:
    struct Step
    {
        int offset;          ///< Sample within the block.
        std::int64_t index;  ///< Sixteenths since the start of the song; may be negative.
    };

    struct Loop
    {
        double start, end;   ///< In quarter notes.
    };

    static constexpr int maxStepsPerBlock = 256;

    /** The next process() starts from the position it is given. */
    void stop() noexcept { isRunning = false; }

    /** Finds the steps of a block starting at this position, in quarter notes. */
    void process (double position, double bpm, double sampleRate, int numSamples, std::optional<Loop>) noexcept;

    int getNumSteps() const noexcept { return numSteps; }
    const Step& getStep (int i) const noexcept { return steps[static_cast<std::size_t> (i)]; }

    /** Position at the end of the last block. */
    double getEndPosition() const noexcept { return expected; }

private:
    std::array<Step, maxStepsPerBlock> steps {};
    int numSteps = 0;
    bool isRunning = false;
    double expected = 0.0;
    std::int64_t next = 0;
};

} // namespace ks
