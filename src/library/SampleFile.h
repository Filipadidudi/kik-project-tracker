#pragma once

#include "engine/Kit.h"

#include <memory>

namespace ks
{

/** Reading the user's sounds. The files are only ever read.
    Touches the disk: never call from the audio thread. */
namespace SampleFile
{
    inline constexpr double maxSeconds = 30.0;

    struct Result
    {
        std::shared_ptr<const SampleData> sample;  ///< nullptr on failure.
        juce::String error;                        ///< In French, for the user.
    };

    Result load (const juce::File&);

    /** Silent stand-in that remembers a file which could not be read. */
    std::shared_ptr<const SampleData> makeMissing (const juce::File&);

    /** By extension, without opening the file. */
    bool isSupported (const juce::File&);
    juce::String getWildcard();

    /** The sounds of a folder, in the order the Finder shows them. */
    juce::Array<juce::File> findInFolder (const juce::File& folder);
}

} // namespace ks
