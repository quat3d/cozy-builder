#pragma once

// Every engine API spelling the game relies on before the SDK is released.
// Each line names the quat-3d item that defines it; fix spellings here only.

#include <engine/core/error.hpp>       // P8: stable set (design §3.4)
#include <engine/game/module.hpp>      // G17.1: Registrar, SystemDesc, Phase (design §3.6)
#include <engine/scene/camera_rig.hpp> // G15.1: CameraRig (Part I §4.2)
#include <engine/scene/components.hpp> // P8: stable set; Camera

#include <string>
#include <string_view>

namespace cozy::sdk {

using Error = engine::core::Error;                 // P8
using Registrar = engine::game::Registrar;         // G17.1
using SystemContext = engine::game::SystemContext; // G17.1
using SystemDesc = engine::game::SystemDesc;       // G17.1
using Phase = engine::game::Phase;                 // G17.1
using Camera = engine::scene::Camera;              // P8: namespace not final
using CameraRig = engine::scene::CameraRig;        // G15.1

// G17.1: the registry accessor on SystemContext is not specified yet.
[[nodiscard]] inline auto& registry(SystemContext& ctx) {
    return ctx.registry();
}

// P8: core::Error construction is not specified in the design.
[[nodiscard]] inline Error make_error(std::string_view message) {
    return Error{.message = std::string{message}};
}

} // namespace cozy::sdk
