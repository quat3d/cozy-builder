#include "cozy/register.hpp"

#include "cozy/camera_feel.hpp"

namespace cozy {
namespace {

[[nodiscard]] sdk::OrbitRigParams builder_rig_params(const CameraFeel& feel) {
    return sdk::OrbitRigParams{
        .yaw_deg = feel.default_yaw_deg,
        .pitch_deg = feel.default_pitch_deg,
        .distance_m = feel.default_distance_m,
        .min_distance_m = feel.min_distance_m,
        .max_distance_m = feel.max_distance_m,
        .pitch_near_deg = feel.pitch_near_deg,
        .pitch_far_deg = feel.pitch_far_deg,
        .pitch_follows_zoom = true,
        .yaw_step_deg = feel.yaw_step_deg,
        .bounds_margin_m = feel.bounds_margin_m,
    };
}

void ensure_builder_rig(sdk::SystemContext& ctx, float /*dt*/) {
    auto& registry = sdk::registry(ctx);
    const auto cameras = registry.view<sdk::Camera>(entt::exclude<sdk::CameraRig>);
    for (const auto entity : cameras) {
        if (sdk::is_active(cameras.get<sdk::Camera>(entity))) {
            registry.emplace<sdk::CameraRig>(
                entity, sdk::make_orbit_rig(builder_rig_params(builder_camera_feel())));
        }
    }
}

} // namespace

std::expected<void, sdk::Error> register_module(sdk::Registrar& registrar) {
    if (const auto feel = validate(builder_camera_feel()); !feel) {
        return std::unexpected(sdk::make_error(describe(feel.error())));
    }
    // G15.1 / G17.1: must run before the engine's camera_rig_system; order it
    // explicitly once the engine names that system and its phase.
    return sdk::add_system(registrar, "cozy.camera.ensure_builder_rig", sdk::SystemPhase::input,
                           &ensure_builder_rig);
}

} // namespace cozy
