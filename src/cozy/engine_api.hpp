#pragma once

// Every engine API spelling the game relies on before the SDK is released.
// Each line names the quat-3d item that defines it. Game code outside this
// header uses only the aliases and adapters below, so adopting the SDK means
// fixing spellings here only.

#include <engine/core/error.hpp>       // P8: stable set (design §3.4)
#include <engine/game/module.hpp>      // G17.1: Registrar, SystemDesc, Phase (design §3.6)
#include <engine/scene/camera_rig.hpp> // G15.1: CameraRig (Part I §4.2)
#include <engine/scene/components.hpp> // P8: stable set; Camera

#include <entt/entity/registry.hpp>

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

namespace cozy::sdk {

using Error = engine::core::Error;                 // P8
using Registrar = engine::game::Registrar;         // G17.1
using SystemContext = engine::game::SystemContext; // G17.1
using Camera = engine::scene::Camera;              // P8: namespace not final
using CameraRig = engine::scene::CameraRig;        // G15.1

enum class SystemPhase : std::uint8_t {
    input,
    pre_physics,
    post_physics,
    post_transform,
    pre_render
};

using SystemFn = void (*)(SystemContext&, float dt); // G17.1: signature not final

struct OrbitRigParams {
    float yaw_deg;
    float pitch_deg;
    float distance_m;
    float min_distance_m;
    float max_distance_m;
    float pitch_near_deg;
    float pitch_far_deg;
    bool pitch_follows_zoom;
    float yaw_step_deg;
    float bounds_margin_m;
};

// P8: core::Error construction not specified.
[[nodiscard]] inline Error make_error(std::string_view message) {
    return Error{.message = std::string{message}};
}

// G17.1: registry accessor on SystemContext not specified.
[[nodiscard]] inline entt::registry& registry(SystemContext& ctx) {
    return ctx.registry();
}

// P8: Camera::is_active field name not final.
[[nodiscard]] inline bool is_active(const Camera& camera) {
    return camera.is_active;
}

// G15.1: CameraRig field names not final. The soft-bounds margin is not mapped
// until G15.1's RigBounds API is known; the meadow bounds come with the scene.
[[nodiscard]] inline CameraRig make_orbit_rig(const OrbitRigParams& p) {
    CameraRig rig{};
    rig.yaw_deg = p.yaw_deg;
    rig.pitch_deg = p.pitch_deg;
    rig.distance = p.distance_m;
    rig.min_distance = p.min_distance_m;
    rig.max_distance = p.max_distance_m;
    rig.pitch_near_deg = p.pitch_near_deg;
    rig.pitch_far_deg = p.pitch_far_deg;
    rig.pitch_follows_zoom = p.pitch_follows_zoom;
    rig.yaw_step_deg = p.yaw_step_deg;
    return rig;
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
