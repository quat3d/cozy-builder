#pragma once

// Engine API the game needs that no released SDK has yet: game modules,
// quat-3d G17.1 (engine::game::Registrar, design §3.6). Not in v0.1.0, so
// only targets built when the SDK defines quat_add_game_module() include it
// (cmake/CozyEngine.cmake, COZY_HAVE_GAME_MODULES). Every spelling here is
// the design's and unchecked until G17.1 ships in an SDK.

#include "cozy/engine_api.hpp"

#include <engine/game/module.hpp> // G17.1: Registrar, SystemDesc, Phase

#include <cstdint>
#include <expected>
#include <string_view>

namespace cozy::sdk {

using Registrar = engine::game::Registrar;         // G17.1
using SystemContext = engine::game::SystemContext; // G17.1

enum class SystemPhase : std::uint8_t {
    input,
    pre_physics,
    post_physics,
    post_transform,
    pre_render
};

using SystemFn = void (*)(SystemContext&, float dt); // G17.1: signature not final

// G17.1: registry accessor on SystemContext not specified.
[[nodiscard]] inline entt::registry& registry(SystemContext& ctx) {
    return ctx.registry();
}

// G17.1: Phase enumerators and SystemDesc shape not final; no "before"
// ordering exists in the design, only "after".
[[nodiscard]] inline std::expected<void, Error>
add_system(Registrar& registrar, std::string_view name, SystemPhase phase, SystemFn run) {
    using engine::game::Phase;
    Phase engine_phase = Phase::input;
    switch (phase) {
    case SystemPhase::input:
        engine_phase = Phase::input;
        break;
    case SystemPhase::pre_physics:
        engine_phase = Phase::pre_physics;
        break;
    case SystemPhase::post_physics:
        engine_phase = Phase::post_physics;
        break;
    case SystemPhase::post_transform:
        engine_phase = Phase::post_transform;
        break;
    case SystemPhase::pre_render:
        engine_phase = Phase::pre_render;
        break;
    }
    registrar.system(engine::game::SystemDesc{
        .name = name,
        .phase = engine_phase,
        .run = run,
        .after = {},
    });
    return {};
}

} // namespace cozy::sdk
