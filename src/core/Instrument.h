#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace ks
{

/** The 13 channels of a KIK SNARE kit.

    The order is part of the saved-state contract: append new instruments at the
    end, never reorder (docs/decisions/0003).
*/
enum class Instrument : std::uint8_t
{
    kick, snare, clap, closedHat, openHat, rim, tom,
    crash, ride, shaker, tambourine, percussion, fx
};

inline constexpr std::size_t numInstruments = 13;

struct InstrumentInfo
{
    const char* id;     ///< Stable identifier, used in files and saved state.
    const char* label;  ///< Name shown to the user.
    int mainNote;       ///< MIDI note shown on the pad.
};

const InstrumentInfo& getInfo (Instrument) noexcept;

constexpr std::size_t indexOf (Instrument i) noexcept { return static_cast<std::size_t> (i); }
constexpr Instrument instrumentAt (std::size_t i) noexcept { return static_cast<Instrument> (i); }

/** What a MIDI note plays: an instrument, possibly repitched (the GM toms). */
struct NoteTarget
{
    Instrument instrument;
    float semitones;
};

/** General MIDI drum mapping. Returns nullopt for notes that play nothing. */
std::optional<NoteTarget> targetForNote (int midiNote) noexcept;

} // namespace ks
