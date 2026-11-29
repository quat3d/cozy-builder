#pragma once

// The game's one door to the engine: every engine header it includes (an
// allowlist, scripts/sdk-headers.allow) and the aliases and adapters game
// code uses, checked against the SDK pinned in engine.lock (quat-3d
// v0.1.0). Released members of these types (CameraRig fields, ActionMap,
// Scene, GameProject, Error) are used directly elsewhere; an SDK bump checks
// those uses through the compiler and the header diff (docs/sdk-bump.md).
// Unreleased spellings live in engine_modules.hpp (G17.1) and
// engine_player.hpp.

#include <engine/core/error.hpp>           // P8 stable set
#include <engine/core/json_fields.hpp>     // P8 stable set
#include <engine/input/action_map.hpp>     // stable per quat-3d sdk.md; quat-3d#189
#include <engine/project/game_project.hpp> // P4
#include <engine/scene/camera_rig.hpp>     // G15.1
#include <engine/scene/component_json.hpp> // S2 / A2 scene codec
#include <engine/scene/components.hpp>     // P8 stable set
#include <engine/scene/scene.hpp>          // P8 stable set
#include <engine/version.hpp>              // stable per quat-3d sdk.md; quat-3d#189

#include <entt/entity/registry.hpp>
#include <nlohmann/json.hpp>

#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace cozy::sdk {

using Error = engine::core::Error;
using Json = nlohmann::json;
using JsonFields = engine::core::JsonFields;
using Scene = engine::scene::Scene;
using Camera = engine::scene::Camera;
using CameraRig = engine::scene::CameraRig;
using CameraRigInput = engine::scene::CameraRigInput;
using RigBounds = engine::scene::RigBounds;
using ActionMap = engine::input::ActionMap;
using ActionDesc = engine::input::ActionDesc;
using ActionType = engine::input::ActionType;
using TriggerKind = engine::input::TriggerKind;
using GameProject = engine::project::GameProject;

inline constexpr int k_sdk_version_major = QUAT3D_VERSION_MAJOR;
inline constexpr int k_sdk_version_minor = QUAT3D_VERSION_MINOR;

// G5.1 (docs/input.md): the project action map the player merges over the
// engine's default map.
inline constexpr std::string_view k_action_map_path = "assets/input/actions.json";
// P4: game.json format 1. G17.1 introduces format 2 (modules).
inline constexpr int k_game_project_format = engine::project::k_game_project_format;

// Scene codec component names (component_json.hpp).
inline constexpr std::string_view k_component_camera_rig = "camera_rig";
inline constexpr std::string_view k_component_camera_rig_input = "camera_rig_input";
inline constexpr std::string_view k_component_terrain = "terrain";
inline constexpr std::string_view k_component_grass = "grass";
inline constexpr std::string_view k_component_world_clock = "world_clock";
inline constexpr std::string_view k_component_dir_light = "dir_light";

[[nodiscard]] inline Error make_error(std::string message) {
    return engine::core::make_error(std::move(message));
}

[[nodiscard]] inline bool is_active(const Camera& camera) {
    return camera.is_active;
}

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
    float bounds_half_extent_m;
    float bounds_margin_m;
};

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
    rig.bounds.shape = RigBounds::Shape::rect;
    rig.bounds.min = glm::vec2{-p.bounds_half_extent_m};
    rig.bounds.max = glm::vec2{p.bounds_half_extent_m};
    rig.bounds.margin = p.bounds_margin_m;
    return rig;
}

// G15.1: the pitch the rig eases to at `distance` (log-distance lerp).
[[nodiscard]] inline float rig_pitch_for_distance(const CameraRig& rig, float distance) {
    return engine::scene::rig_pitch_for_distance(rig, distance);
}

[[nodiscard]] inline std::expected<ActionMap, Error> parse_action_map(const Json& json) {
    return engine::input::parse_action_map(json);
}

[[nodiscard]] inline std::expected<GameProject, Error>
load_game_project(const std::filesystem::path& project_root) {
    return engine::project::load_game_project(project_root);
}

[[nodiscard]] inline std::string executable_slug(const GameProject& project) {
    return engine::project::executable_slug(project);
}

// Strict: unknown fields are errors, as for remote requests.
[[nodiscard]] inline std::expected<void, Error> apply_component(entt::registry& registry,
                                                                entt::entity entity,
                                                                std::string_view name,
                                                                const Json& value) {
    return engine::scene::apply_component(registry, entity, name, value, true);
}

// Codec component names an entity carries (read-only ones excluded).
[[nodiscard]] inline std::vector<std::string_view> component_names(const entt::registry& registry,
                                                                   entt::entity entity) {
    return engine::scene::component_names(registry, entity, false);
}

// One codec component as JSON (null when the entity lacks it).
[[nodiscard]] inline Json encode_component(const entt::registry& registry, entt::entity entity,
                                           std::string_view name) {
    const std::string only[] = {std::string{name}};
    engine::scene::EncodeOptions options;
    options.include_read_only = false;
    options.only = only;
    Json all = engine::scene::encode_components(registry, entity, options);
    const auto it = all.find(only[0]);
    return it == all.end() ? Json{} : *it;
}

} // namespace cozy::sdk
