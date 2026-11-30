#pragma once

#include "cozy/engine_api.hpp"

#include <expected>

namespace cozy {

// The cozy_builder game module (quat_add_game_module ... REGISTER).
[[nodiscard]] std::expected<void, sdk::Error> register_module(sdk::Registrar& registrar);

} // namespace cozy
