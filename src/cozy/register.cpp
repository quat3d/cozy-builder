#include "cozy/register.hpp"

#include "cozy/camera_feel.hpp"

#include <entt/entity/registry.hpp>

namespace cozy {
namespace {

[[nodiscard]] sdk::CameraRig builder_rig(const CameraFeel& feel) {
    sdk::CameraRig rig{};
    rig.yaw_deg = feel.default_yaw_deg;
    rig.pitch_deg = feel.default_pitch_deg;
    rig.distance = feel.default_distance_m;
    rig.min_distance = feel.min_distance_m;
    rig.max_distance = feel.max_distance_m;
    rig.pitch_near_deg = feel.pitch_near_deg;
    rig.pitch_far_deg = feel.pitch_far_deg;
    rig.pitch_follows_zoom = true;
    rig.yaw_step_deg = feel.yaw_step_deg;
    return rig;
}

void ensure_builder_rig(sdk::SystemContext& ctx, float /*dt*/) {
    auto& registry = sdk::registry(ctx);
    const auto cameras = registry.view<sdk::Camera>(entt::exclude<sdk::CameraRig>);
    for (const auto entity : cameras) {
        if (cameras.get<sdk::Camera>(entity).is_active) {
            registry.emplace<sdk::CameraRig>(entity, builder_rig(builder_camera_feel()));
        }
    }
}

} // namespace

std::expected<void, sdk::Error> register_module(sdk::Registrar& registrar) {
    if (const auto feel = validate(builder_camera_feel()); !feel) {
        return std::unexpected(sdk::make_error(describe(feel.error())));
    }
    registrar.system(sdk::SystemDesc{
        .name = "cozy.camera.ensure_builder_rig",
        .phase = sdk::Phase::input,
        .run = &ensure_builder_rig,
        .after = {},
    });
    return {};
}

} // namespace cozy
