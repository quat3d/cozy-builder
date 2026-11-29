#include "cozy/register.hpp"

#include "cozy/builder_rig.hpp"
#include "cozy/camera_feel.hpp"

namespace cozy {
namespace {

void ensure_builder_rig(sdk::SystemContext& ctx, float /*dt*/) {
    auto& registry = sdk::registry(ctx);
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
    // G17.1: must run before the engine's camera_rig_system; order it
    // explicitly once the engine names that system and its phase.
    return sdk::add_system(registrar, "cozy.camera.ensure_builder_rig", sdk::SystemPhase::input,
                           &ensure_builder_rig);
}

} // namespace cozy
