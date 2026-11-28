#pragma once

#include "cozy/engine_modules.hpp"

#include <expected>

namespace cozy {

[[nodiscard]] std::expected<void, sdk::Error> register_module(sdk::Registrar& registrar);

} // namespace cozy
