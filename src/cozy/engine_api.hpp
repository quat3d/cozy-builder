#pragma once

// The game's one door to the engine: every engine header it includes (an
// allowlist, scripts/sdk-headers.allow) and the aliases and adapters game
// code uses, checked against the SDK pinned in engine.lock (quat-3d
// v0.2.0). Released members of these types (CameraRig fields, ActionMap,
// Scene, GameProject, Registrar, Error) are used directly elsewhere; an SDK
// bump checks those uses through the compiler and the header diff
// (docs/sdk-bump.md). Unreleased spellings live in engine_modules.hpp.

#include <engine/core/error.hpp>               // P8 stable set
#include <engine/core/json_fields.hpp>         // P8 stable set
#include <engine/game/module.hpp>              // G17.1: Registrar, SystemDesc, Phase
#include <engine/game/module_set.hpp>          // G17.1: loads modules in tests
#include <engine/input/action_map.hpp>         // stable since v0.2.0 (quat-3d#189)
#include <engine/project/game_project.hpp>     // P4
#include <engine/scene/camera_rig.hpp>         // G15.1
#include <engine/scene/component_json.hpp>     // S2 / A2 scene codec
#include <engine/scene/component_registry.hpp> // G17.1: where modules register
#include <engine/scene/components.hpp>         // P8 stable set
#include <engine/scene/scene.hpp>              // P8 stable set
#include <engine/version.hpp>                  // stable since v0.2.0 (quat-3d#189)

#include <entt/entity/registry.hpp>
#include <nlohmann/json.hpp>

#include <expected>
#include <filesystem>
#include <span>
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

// G17.1 game modules (docs/game-modules.md in quat-3d v0.2.0).
using Registrar = engine::game::Registrar;
using SystemContext = engine::game::SystemContext;
using Services = engine::game::Services;
using Phase = engine::game::Phase;
using SystemDesc = engine::game::SystemDesc;
using SystemFn = engine::game::SystemFn;
using RegisterFn = engine::game::RegisterFn;
using ModuleEntry = engine::game::ModuleEntry;
using ModuleSet = engine::game::ModuleSet;
using ComponentRegistry = engine::scene::ComponentRegistry;

inline constexpr int k_sdk_version_major = QUAT3D_VERSION_MAJOR;
inline constexpr int k_sdk_version_minor = QUAT3D_VERSION_MINOR;

// G5.1 (docs/input.md): the project action map the player merges over the
// engine's default map.
inline constexpr std::string_view k_action_map_path = "assets/input/actions.json";
// P4 / G17.1: game.json format 2 (modules, mcp, engine range).
inline constexpr int k_game_project_format = engine::project::k_game_project_format;

// Scene codec component names (component_json.hpp).
inline constexpr std::string_view k_component_camera_rig = "camera_rig";
inline constexpr std::string_view k_component_camera_rig_input = "camera_rig_input";
inline constexpr std::string_view k_component_terrain = "terrain";
inline constexpr std::string_view k_component_grass = "grass";
inline constexpr std::string_view k_component_world_clock = "world_clock";
inline constexpr std::string_view k_component_dir_light = "dir_light";
inline constexpr std::string_view k_component_weather = "weather";
// R25.1: the season and its climate are scene components, reached through
// the codec, the scene file and Lua `season` only. The SDK installs no
// SeasonState / WorldClock header (quat-3d#173), so native season logic
// (lamps at dusk, the season dial) waits for it; do not decode these
// components by name as a substitute.
inline constexpr std::string_view k_component_season = "season";
inline constexpr std::string_view k_component_climate = "climate";

// quat_add_game()'s generated entry points list each module under its
// game.json name, so module names (not only counts) are checked.
inline constexpr bool k_module_entries_named = true;
// Codec decoding refuses unknown fields, as for remote requests.
inline constexpr bool k_strict_decode = true;
// Encoding leaves out read-only fields.
inline constexpr bool k_include_read_only = false;

[[nodiscard]] inline ComponentRegistry& component_registry() {
    return engine::scene::component_registry();
}

[[nodiscard]] inline std::expected<ModuleSet, Error>
load_modules(std::span<const ModuleEntry> modules, const std::filesystem::path& project_root) {
    return ModuleSet::load(modules, component_registry(), {.project_root = project_root});
}

[[nodiscard]] inline std::expected<void, Error>
check_required_modules(std::span<const std::string> required,
                       std::span<const ModuleEntry> modules) {
    return engine::game::check_required_modules(required, modules, k_module_entries_named);
}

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
    return engine::scene::apply_component(registry, entity, name, value, k_strict_decode);
}

// Codec component names an entity carries (read-only ones excluded).
[[nodiscard]] inline std::vector<std::string_view> component_names(const entt::registry& registry,
                                                                   entt::entity entity) {
    return engine::scene::component_names(registry, entity, k_include_read_only);
}

// One codec component as JSON (null when the entity lacks it).
[[nodiscard]] inline Json encode_component(const entt::registry& registry, entt::entity entity,
                                           std::string_view name) {
    const std::string only[] = {std::string{name}};
    engine::scene::EncodeOptions options;
    options.include_read_only = k_include_read_only;
    options.only = only;
    Json all = engine::scene::encode_components(registry, entity, options);
    const auto it = all.find(only[0]);
    return it == all.end() ? Json{} : *it;
}

} // namespace cozy::sdk
