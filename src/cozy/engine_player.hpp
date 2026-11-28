#pragma once

// Player entry point (quat-3d G17.1, not in v0.1.0), kept apart so
// cozy_builder_module never sees it.

#include "cozy/engine_modules.hpp"

#include <engine/game/player.hpp> // G17.1: player entry point, name not final

#include <span>

namespace cozy::sdk {

using RegisterFn = std::expected<void, Error> (*)(Registrar&); // G17.1

// G17.1: run_player name and signature not final.
[[nodiscard]] inline int run_player(int argc, char** argv, std::span<const RegisterFn> modules) {
    return engine::game::run_player(argc, argv, modules);
}

} // namespace cozy::sdk
