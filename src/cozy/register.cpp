#include "cozy/register.hpp"

#include "cozy/builder_rig.hpp"
#include "cozy/camera_feel.hpp"

#include <string>

namespace cozy {
namespace {

// Gives an active camera that has no rig the builder rig. The engine steps
// camera rigs before the module phases, so the rig drives the view from the
// next frame on.
void ensure_builder_rig(sdk::SystemContext& ctx, float /*dt*/) {
    auto& registry = ctx.registry();
    const auto cameras = registry.view<sdk::Camera>(entt::exclude<sdk::CameraRig>);
    for (const auto entity : cameras) {
        if (sdk::is_active(cameras.get<sdk::Camera>(entity))) {
            registry.emplace<sdk::CameraRig>(entity, builder_rig(builder_camera_feel()));
        }
    }
}

} // namespace

std::expected<void, sdk::Error> register_module(sdk::Registrar& registrar) {
    if (const auto feel = validate(builder_camera_feel()); !feel) {
        return std::unexpected(sdk::make_error(std::string{describe(feel.error())}));
    }
    registrar.system(sdk::SystemDesc{
        .name = "cozy.camera.ensure_builder_rig",
        .phase = sdk::Phase::input,
        .run = &ensure_builder_rig,
    });
    return {};
}

} // namespace cozy
