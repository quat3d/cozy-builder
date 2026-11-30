#pragma once

// Engine API the game needs that no released SDK has yet. Each spelling names
// its engine item and moves into engine_api.hpp when the item ships
// (docs/sdk-bump.md). G17.1 (game modules) shipped in v0.2.0 and moved.
//
// Waiting, with nothing spelled yet:
// - quat-3d#173: a public WorldClock / SeasonState header (R22.1, R25.1), for
//   native systems that read the time of day and the season (lamps at dusk,
//   design §5.9; the season dial, §5.16). Until then the meadow's season is
//   scene data and Lua glue only.

#include "cozy/engine_api.hpp"
