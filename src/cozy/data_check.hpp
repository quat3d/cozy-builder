#pragma once

// Checks the game's data against the SDK's own parsers and codecs: game.json
// (P4), the action map (G5.1) and the start scene (scene codec), and that the
// scene's camera rig carries the owner's numbers (design §5.12). All of it is
// untrusted input, read without exceptions.

#include "cozy/camera_feel.hpp"
#include "cozy/engine_api.hpp"

#include <cstddef>
#include <expected>
#include <filesystem>
#include <vector>

namespace cozy {

inline constexpr std::size_t k_max_data_file_bytes = 16U << 20;

[[nodiscard]] std::expected<sdk::Json, sdk::Error>
read_json_file(const std::filesystem::path& path, std::size_t max_bytes = k_max_data_file_bytes);

struct DecodedScene {
    sdk::Scene scene;
    std::vector<entt::entity> entities; // file order
};

// A scene file (`{"version", "entities": [{"name", "parent", <component>...}]}`)
// decoded component by component through the engine's strict codec, without
// a GPU: meshes are not resolved.
[[nodiscard]] std::expected<DecodedScene, sdk::Error> decode_scene(const sdk::Json& doc);

[[nodiscard]] std::expected<void, sdk::Error> check_rig_matches_feel(const sdk::CameraRig& rig,
                                                                     const CameraFeel& feel);

// Every action the rig input names exists in `map` with the type the rig reads.
[[nodiscard]] std::expected<void, sdk::Error> check_rig_input(const sdk::CameraRigInput& input,
                                                              const sdk::ActionMap& map);

// game.json, the action map and the start scene of the project at `root`:
// one terrain, grass, world clock and season with its climate, and an active
// camera driven by the builder rig.
[[nodiscard]] std::expected<void, sdk::Error>
check_meadow_project(const std::filesystem::path& root);

} // namespace cozy
