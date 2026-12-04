// SPDX-License-Identifier: MIT
// Pumpkin.cpp's constructor installs Resolume's bundled presets. The installer
// (source/ArenaPresets.cpp) carries the preset XML that CMake embeds, and it
// writes nothing outside Resolume anyway: in this crosscheck build this stands in for it.
#include "ArenaPresets.h"

namespace stoatworks
{
namespace arena_presets
{
void installBundled( LogFn ) {}
} // namespace arena_presets
} // namespace stoatworks
