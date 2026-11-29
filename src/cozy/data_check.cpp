#include "cozy/data_check.hpp"

#include "cozy/builder_rig.hpp"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace cozy {
namespace {

constexpr float k_tolerance = 1.0e-4F;
// G15.1's eased pitch at the default distance against CameraFeel's value.
constexpr float k_eased_pitch_tolerance_deg = 0.05F;
constexpr std::int64_t k_max_entities = 1 << 16;

[[nodiscard]] std::unexpected<sdk::Error> fail(std::string message) {
    return std::unexpected(sdk::make_error(std::move(message)));
}

[[nodiscard]] bool near(float a, float b, float tolerance = k_tolerance) {
    return std::fabs(a - b) <= tolerance;
}

[[nodiscard]] std::expected<void, sdk::Error> expect_near(std::string_view field, float actual,
                                                          float expected) {
    if (!near(actual, expected)) {
        return fail("camera_rig." + std::string{field} + ": " + std::to_string(actual) +
                    ", the owner's camera feel says " + std::to_string(expected));
    }
    return {};
}

[[nodiscard]] std::expected<void, sdk::Error>
check_action(const sdk::ActionMap& map, std::string_view field, const std::string& name,
             sdk::ActionType type, std::optional<sdk::TriggerKind> trigger = std::nullopt) {
    if (name.empty()) {
        return {};
    }
    const int index = map.find_action(name);
    if (index < 0) {
        return fail("camera_rig_input." + std::string{field} + ": no action '" + name +
                    "' in the action map");
    }
    const sdk::ActionDesc& action = map.actions[static_cast<std::size_t>(index)];
    if (action.type != type) {
        return fail("camera_rig_input." + std::string{field} + ": action '" + name +
                    "' has the wrong type for the camera rig");
    }
    if (trigger && action.trigger.kind != *trigger) {
        return fail("camera_rig_input." + std::string{field} + ": action '" + name +
                    "' needs a drag trigger");
    }
    return {};
}

struct MeadowEntities {
    entt::entity camera = entt::null;
    int terrains = 0;
    int grasses = 0;
    int clocks = 0;
    int suns = 0;
    int seasons = 0;
    int climates = 0;
    entt::entity terrain = entt::null;
    entt::entity season = entt::null;
    entt::entity climate = entt::null;
};

[[nodiscard]] MeadowEntities find_meadow_entities(const DecodedScene& decoded) {
    MeadowEntities found;
    const entt::registry& registry = decoded.scene.registry();
    for (const entt::entity e : decoded.entities) {
        for (const std::string_view name : sdk::component_names(registry, e)) {
            if (name == sdk::k_component_terrain) {
                ++found.terrains;
                found.terrain = e;
            } else if (name == sdk::k_component_grass) {
                ++found.grasses;
            } else if (name == sdk::k_component_world_clock) {
                ++found.clocks;
            } else if (name == sdk::k_component_dir_light) {
                ++found.suns;
            } else if (name == sdk::k_component_season) {
                ++found.seasons;
                found.season = e;
            } else if (name == sdk::k_component_climate) {
                ++found.climates;
                found.climate = e;
            }
        }
        const auto* camera = registry.try_get<sdk::Camera>(e);
        if (camera != nullptr && sdk::is_active(*camera) && found.camera == entt::null) {
            found.camera = e;
        }
    }
    return found;
}

[[nodiscard]] std::expected<float, sdk::Error> terrain_tile_size(const DecodedScene& decoded,
                                                                 entt::entity terrain) {
    const sdk::Json json =
        sdk::encode_component(decoded.scene.registry(), terrain, sdk::k_component_terrain);
    float tile = 0.0F;
    sdk::JsonFields fields(json, "terrain", false);
    fields.number("tile_size", tile, 0.0F);
    if (auto ok = fields.finish(); !ok) {
        return std::unexpected(ok.error());
    }
    return tile;
}

} // namespace

std::expected<sdk::Json, sdk::Error> read_json_file(const std::filesystem::path& path,
                                                    std::size_t max_bytes) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) {
        return fail(path.generic_string() + ": cannot read (" + ec.message() + ")");
    }
    if (size > max_bytes) {
        return fail(path.generic_string() + ": larger than " + std::to_string(max_bytes) +
                    " bytes");
    }
    std::ifstream in(path, std::ios::binary);
    std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    if (!in.good() && !in.eof()) {
        return fail(path.generic_string() + ": read failed");
    }
    sdk::Json doc = sdk::Json::parse(text, nullptr, false);
    if (doc.is_discarded()) {
        return fail(path.generic_string() + ": not valid JSON");
    }
    return doc;
}

std::expected<DecodedScene, sdk::Error> decode_scene(const sdk::Json& doc) {
    sdk::JsonFields root(doc, "scene", false);
    int version = 0;
    root.integer("version", version, 1, 2);
    const sdk::Json* entities = root.raw("entities");
    if (auto ok = root.finish(); !ok) {
        return std::unexpected(ok.error());
    }
    if (entities == nullptr || !entities->is_array()) {
        return fail("scene.entities: expected an array");
    }
    if (static_cast<std::int64_t>(entities->size()) > k_max_entities) {
        return fail("scene.entities: too many entities");
    }

    DecodedScene decoded;
    std::vector<std::int64_t> parents;
    entt::registry& registry = decoded.scene.registry();
    for (std::size_t i = 0; i < entities->size(); ++i) {
        const sdk::Json& entity = (*entities)[i];
        const std::string where = "scene.entities[" + std::to_string(i) + "]";
        std::string name;
        std::int64_t parent = -1;
        sdk::JsonFields fields(entity, where, false);
        fields.string("name", name, 256).integer("parent", parent, -1, k_max_entities - 1);
        if (auto ok = fields.finish(); !ok) {
            return std::unexpected(ok.error());
        }
        const entt::entity e = decoded.scene.create_entity(name);
        for (const auto& [key, value] : entity.items()) {
            if (key == "name" || key == "parent") {
                continue;
            }
            if (auto ok = sdk::apply_component(registry, e, key, value); !ok) {
                return fail(where + " (" + name + "): " + ok.error().message);
            }
        }
        decoded.entities.push_back(e);
        parents.push_back(parent);
    }
    for (std::size_t i = 0; i < parents.size(); ++i) {
        if (parents[i] < 0) {
            continue;
        }
        const auto p = static_cast<std::size_t>(parents[i]);
        if (p >= decoded.entities.size() ||
            !decoded.scene.set_parent(decoded.entities[i], decoded.entities[p])) {
            return fail("scene.entities[" + std::to_string(i) + "].parent: invalid");
        }
    }
    return decoded;
}

std::expected<void, sdk::Error> check_rig_matches_feel(const sdk::CameraRig& rig,
                                                       const CameraFeel& feel) {
    const sdk::CameraRig want = builder_rig(feel);
    const std::pair<std::string_view, std::pair<float, float>> fields[] = {
        {"yaw_deg", {rig.yaw_deg, want.yaw_deg}},
        {"pitch_deg", {rig.pitch_deg, want.pitch_deg}},
        {"distance", {rig.distance, want.distance}},
        {"min_distance", {rig.min_distance, want.min_distance}},
        {"max_distance", {rig.max_distance, want.max_distance}},
        {"pitch_near_deg", {rig.pitch_near_deg, want.pitch_near_deg}},
        {"pitch_far_deg", {rig.pitch_far_deg, want.pitch_far_deg}},
        {"yaw_step_deg", {rig.yaw_step_deg, want.yaw_step_deg}},
        {"bounds.min[0]", {rig.bounds.min.x, want.bounds.min.x}},
        {"bounds.min[1]", {rig.bounds.min.y, want.bounds.min.y}},
        {"bounds.max[0]", {rig.bounds.max.x, want.bounds.max.x}},
        {"bounds.max[1]", {rig.bounds.max.y, want.bounds.max.y}},
        {"bounds.margin", {rig.bounds.margin, want.bounds.margin}},
    };
    for (const auto& [field, values] : fields) {
        if (auto ok = expect_near(field, values.first, values.second); !ok) {
            return ok;
        }
    }
    if (rig.pitch_follows_zoom != want.pitch_follows_zoom) {
        return fail("camera_rig.pitch_follows_zoom: the builder camera eases pitch with zoom");
    }
    if (rig.bounds.shape != sdk::RigBounds::Shape::rect) {
        return fail("camera_rig.bounds.shape: the meadow bounds are a rect");
    }
    const float eased = sdk::rig_pitch_for_distance(rig, feel.default_distance_m);
    if (!near(eased, feel.default_pitch_deg, k_eased_pitch_tolerance_deg)) {
        return fail("camera_rig: the engine eases to " + std::to_string(eased) +
                    " deg at the default distance, CameraFeel says " +
                    std::to_string(feel.default_pitch_deg));
    }
    return {};
}

std::expected<void, sdk::Error> check_rig_input(const sdk::CameraRigInput& input,
                                                const sdk::ActionMap& map) {
    using sdk::ActionType;
    if (input.pan.empty() || input.zoom.empty() || input.drag_pan.empty() ||
        (input.orbit.empty() && input.orbit_delta.empty())) {
        return fail("camera_rig_input: pan, zoom, drag_pan and an orbit control are required");
    }
    if (auto ok = check_action(map, "pan", input.pan, ActionType::axis2d); !ok) {
        return ok;
    }
    if (auto ok = check_action(map, "orbit", input.orbit, ActionType::axis1d); !ok) {
        return ok;
    }
    if (auto ok = check_action(map, "orbit_delta", input.orbit_delta, ActionType::axis1d); !ok) {
        return ok;
    }
    if (auto ok = check_action(map, "pitch_delta", input.pitch_delta, ActionType::axis1d); !ok) {
        return ok;
    }
    if (auto ok = check_action(map, "zoom", input.zoom, ActionType::axis1d); !ok) {
        return ok;
    }
    return check_action(map, "drag_pan", input.drag_pan, ActionType::button,
                        sdk::TriggerKind::drag);
}

std::expected<void, sdk::Error> check_meadow_project(const std::filesystem::path& root) {
    const auto project = sdk::load_game_project(root);
    if (!project) {
        return std::unexpected(project.error());
    }
    const auto map_doc = read_json_file(root / sdk::k_action_map_path);
    if (!map_doc) {
        return std::unexpected(map_doc.error());
    }
    const auto map = sdk::parse_action_map(*map_doc);
    if (!map) {
        return fail(std::string{sdk::k_action_map_path} + ": " + map.error().message);
    }
    const auto scene_doc = read_json_file(root / project->start_scene);
    if (!scene_doc) {
        return std::unexpected(scene_doc.error());
    }
    const auto decoded = decode_scene(*scene_doc);
    if (!decoded) {
        return fail(project->start_scene + ": " + decoded.error().message);
    }

    const MeadowEntities found = find_meadow_entities(*decoded);
    if (found.terrains != 1 || found.grasses != 1 || found.clocks != 1 || found.suns != 1) {
        return fail(project->start_scene +
                    ": the meadow needs exactly one terrain, grass, world_clock and dir_light");
    }
    // R25.1: one season per scene; the game's climate profile sits on it
    // (design §5.16).
    if (found.seasons != 1 || found.climates != 1 || found.season != found.climate) {
        return fail(project->start_scene +
                    ": the meadow needs one season with its climate on the same entity");
    }
    if (found.camera == entt::null) {
        return fail(project->start_scene + ": no active camera");
    }
    const entt::registry& registry = decoded->scene.registry();
    const auto* rig = registry.try_get<sdk::CameraRig>(found.camera);
    const auto* rig_input = registry.try_get<sdk::CameraRigInput>(found.camera);
    if (rig == nullptr || rig_input == nullptr) {
        return fail(project->start_scene + ": the active camera needs camera_rig and " +
                    "camera_rig_input");
    }
    const CameraFeel feel = builder_camera_feel();
    if (auto ok = check_rig_matches_feel(*rig, feel); !ok) {
        return ok;
    }
    if (auto ok = check_rig_input(*rig_input, *map); !ok) {
        return ok;
    }
    const auto tile = terrain_tile_size(*decoded, found.terrain);
    if (!tile) {
        return std::unexpected(tile.error());
    }
    if (feel.meadow_half_extent_m + feel.bounds_margin_m > *tile * 0.5F) {
        return fail(project->start_scene +
                    ": the camera bounds and margin reach past the terrain tile");
    }
    return {};
}

} // namespace cozy
