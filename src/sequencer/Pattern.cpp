#include "sequencer/Pattern.h"

#include <algorithm>

namespace ks
{

namespace
{
    namespace IDs
    {
        const juce::Identifier pattern { "PATTERN" };
        const juce::Identifier name { "name" };
        const juce::Identifier bars { "bars" };
        const juce::Identifier row { "ROW" };
        const juce::Identifier instrument { "instrument" };
        const juce::Identifier steps { "steps" };
    }

    struct Row
    {
        Instrument instrument;
        const char* steps;  ///< '.' nothing, 'o' ghost, 'x' normal, 'X' accent. Spaces are ignored.
    };

    Pattern make (const char* name, int bars, std::initializer_list<Row> rows)
    {
        Pattern pattern;
        pattern.name = name;
        pattern.bars = bars;

        for (const auto& row : rows)
        {
            int step = 0;

            for (const auto* c = row.steps; *c != 0; ++c)
            {
                if (*c == ' ')
                    continue;

                jassert (step < pattern.getNumSteps());
                pattern.at (row.instrument, step++) = *c == 'X' ? Pattern::accent : *c == 'x' ? Pattern::normal
                                                    : *c == 'o' ? Pattern::ghost : std::uint8_t { 0 };
            }

            jassert (step == pattern.getNumSteps());
        }

        return pattern;
    }
}

bool Pattern::isEmpty() const noexcept
{
    return std::all_of (velocities.begin(), velocities.end(), [this] (const auto& row)
    {
        return std::all_of (row.begin(), row.begin() + getNumSteps(), [] (auto v) { return v == 0; });
    });
}

void Pattern::addBar (int barToCopy)
{
    if (bars == maxBars || barToCopy < 0 || barToCopy >= bars)
        return;

    for (auto& row : velocities)
        std::copy_n (row.begin() + barToCopy * stepsPerBar, stepsPerBar, row.begin() + bars * stepsPerBar);

    ++bars;
}

void Pattern::removeLastBar()
{
    if (bars == 1)
        return;

    --bars;

    for (auto& row : velocities)
        std::fill (row.begin() + getNumSteps(), row.end(), std::uint8_t { 0 });
}

juce::ValueTree Pattern::toValueTree() const
{
    juce::ValueTree tree (IDs::pattern);
    tree.setProperty (IDs::name, name, nullptr);
    tree.setProperty (IDs::bars, bars, nullptr);

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        juce::ValueTree row (IDs::row);
        row.setProperty (IDs::instrument, getInfo (instrumentAt (i)).id, nullptr);
        row.setProperty (IDs::steps, juce::String::toHexString (velocities[i].data(), getNumSteps(), 0), nullptr);
        tree.appendChild (row, nullptr);
    }

    return tree;
}

Pattern Pattern::fromValueTree (const juce::ValueTree& tree)
{
    Pattern pattern;
    pattern.name = tree.getProperty (IDs::name).toString();
    pattern.bars = juce::jlimit (1, maxBars, static_cast<int> (tree.getProperty (IDs::bars, 1)));

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto row = tree.getChildWithProperty (IDs::instrument, getInfo (instrumentAt (i)).id);
        juce::MemoryBlock bytes;
        bytes.loadFromHexString (row.getProperty (IDs::steps).toString());
        const auto count = juce::jmin (static_cast<int> (bytes.getSize()), pattern.getNumSteps());

        for (int step = 0; step < count; ++step)
            pattern.at (instrumentAt (i), step) = juce::jmin (accent, static_cast<std::uint8_t> (bytes[step]));
    }

    return pattern;
}

const std::vector<Pattern>& Pattern::getPresets()
{
    using I = Instrument;

    static const std::vector<Pattern> presets {
        make ("Indie", 2, { { I::kick,      "X... ..x. ..x. ....  X... ..x. ..x. ..x." },
                            { I::snare,     ".... X... .o.. X...  .... X... .o.. X..o" },
                            { I::closedHat, "x.o. x.o. x.o. x.o.  x.o. x.o. x.o. x..." },
                            { I::openHat,   ".... .... .... ....  .... .... .... ..x." } }),
        make ("Vintage", 2, { { I::kick,       "X..o ..x. .xx. ....  X..o ..x. .x.. x..." },
                              { I::snare,      ".... X..o .o.. X..o  .... X..o .o.. X.oo" },
                              { I::closedHat,  "x.x. x.x. x.x. x.x.  x.x. x.x. x.x. x.x." },
                              { I::tambourine, ".... x... .... x...  .... x... .... x..." } }),
        make ("Electro", 1, { { I::kick,      "X... X... X... X..." },
                              { I::clap,      ".... X... .... X..." },
                              { I::closedHat, "o.o. o.o. o.o. o.oo" },
                              { I::openHat,   "..x. ..x. ..x. ..x." } }),
        make ("Garage", 1, { { I::kick,  "X..x ..X. X.x. ...." },
                             { I::snare, ".... X... .... X..." },
                             { I::ride,  "x.x. X.x. x.x. X.x." } }),
        make ("Half time", 2, { { I::kick,      "X... .... ..x. ....  X..x .... ..x. ...." },
                                { I::snare,     ".... .... X... ....  .... .... X... ...o" },
                                { I::closedHat, "x.o. x.o. x.o. x.o.  x.o. x.o. x.o. xooo" },
                                { I::shaker,    "..o. ..o. ..o. ..o.  ..o. ..o. ..o. ..o." } }),
        make ("Vide", 1, {}),
    };

    return presets;
}

void SharedPattern::set (const Pattern& pattern) noexcept
{
    for (std::size_t i = 0; i < numInstruments; ++i)
        for (std::size_t step = 0; step < Pattern::maxSteps; ++step)
            steps[i][step].store (pattern.velocities[i][step], std::memory_order_relaxed);

    numSteps.store (pattern.getNumSteps(), std::memory_order_relaxed);
}

} // namespace ks
