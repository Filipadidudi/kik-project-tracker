#pragma once

#include "engine/Kit.h"

#include <memory>

namespace ks
{

/** Synthesises the temporary built-in kit.

    These sounds only exist so the plugin can be tested before the library is
    there. They are generated from scratch, hence free of any sample licence.
    Allocates and takes time: never call from the audio thread.
*/
std::shared_ptr<const Kit> createPlaceholderKit();

} // namespace ks
