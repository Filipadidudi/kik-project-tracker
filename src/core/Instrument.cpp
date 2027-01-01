#include "core/Instrument.h"

namespace ks
{

const InstrumentInfo& getInfo (Instrument i) noexcept
{
    static constexpr std::array<InstrumentInfo, numInstruments> table { {
        { "kick",        "Kick",       36 },
        { "snare",       "Snare",      38 },
        { "clap",        "Clap",       39 },
        { "closed_hat",  "Closed Hat", 42 },
        { "open_hat",    "Open Hat",   46 },
        { "rim",         "Rim",        37 },
        { "tom",         "Tom",        45 },
        { "crash",       "Crash",      49 },
        { "ride",        "Ride",       51 },
        { "shaker",      "Shaker",     70 },
        { "tambourine",  "Tambourine", 54 },
        { "percussion",  "Percussion", 63 },
        { "fx",          "FX",         58 },
    } };

    return table[indexOf (i)];
}

std::optional<NoteTarget> targetForNote (int note) noexcept
{
    using I = Instrument;

    switch (note)
    {
        case 35: case 36:                            return NoteTarget { I::kick, 0.0f };
        case 37:                                     return NoteTarget { I::rim, 0.0f };
        case 38: case 40:                            return NoteTarget { I::snare, 0.0f };
        case 39:                                     return NoteTarget { I::clap, 0.0f };
        case 42: case 44:                            return NoteTarget { I::closedHat, 0.0f };
        case 46:                                     return NoteTarget { I::openHat, 0.0f };

        // One tom sample, repitched across the six GM toms.
        case 41:                                     return NoteTarget { I::tom, -5.0f };
        case 43:                                     return NoteTarget { I::tom, -3.0f };
        case 45:                                     return NoteTarget { I::tom, 0.0f };
        case 47:                                     return NoteTarget { I::tom, 2.0f };
        case 48:                                     return NoteTarget { I::tom, 4.0f };
        case 50:                                     return NoteTarget { I::tom, 7.0f };

        case 49: case 52: case 55: case 57:          return NoteTarget { I::crash, 0.0f };
        case 51: case 53: case 59:                   return NoteTarget { I::ride, 0.0f };
        case 54:                                     return NoteTarget { I::tambourine, 0.0f };
        case 58:                                     return NoteTarget { I::fx, 0.0f };
        case 69: case 70:                            return NoteTarget { I::shaker, 0.0f };
        case 56: case 60: case 61: case 62: case 63: case 64:
                                                     return NoteTarget { I::percussion, 0.0f };
        default:                                     return std::nullopt;
    }
}

} // namespace ks
