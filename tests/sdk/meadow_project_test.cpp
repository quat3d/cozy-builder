#include "cozy/data_check.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <functional>
#include <string>

namespace cozy {
namespace {

const std::filesystem::path k_project{COZY_PROJECT_DIR};

TEST(MeadowProject, PassesTheEngineChecks) {
    const auto result = check_meadow_project(k_project);
    EXPECT_TRUE(result.has_value()) << (result ? "" : result.error().message);
}

TEST(MeadowProject, GameJsonIsFormat2AndNamesThePackage) {
    const auto project = sdk::load_game_project(k_project);
    ASSERT_TRUE(project.has_value()) << project.error().message;
    EXPECT_EQ(project->format, sdk::k_game_project_format);
    EXPECT_EQ(sdk::executable_slug(*project), "cozy-builder");
    EXPECT_EQ(project->engine, ">=0.2,<0.3");
    EXPECT_EQ(project->mcp, "mcp");
}

TEST(MeadowProject, SceneDecodesStrictly) {
    const auto doc = read_json_file(k_project / "assets/scenes/meadow.json");
    ASSERT_TRUE(doc.has_value()) << doc.error().message;
    const auto decoded = decode_scene(*doc);
    ASSERT_TRUE(decoded.has_value()) << decoded.error().message;
    EXPECT_GE(decoded->entities.size(), 5U);
}

TEST(SceneDecode, RejectsUnknownComponentFields) {
    const auto doc = sdk::Json::parse(
        R"({"version": 2, "entities": [{"name": "c", "parent": -1,
            "camera_rig": {"distance": 40, "hyperspace": 1}}]})",
        nullptr, false);
    const auto decoded = decode_scene(doc);
    ASSERT_FALSE(decoded.has_value());
    EXPECT_NE(decoded.error().message.find("hyperspace"), std::string::npos);
}

TEST(SceneDecode, RejectsBadParentAndShape) {
    EXPECT_FALSE(decode_scene(sdk::Json::parse(R"({"version": 2, "entities": {}})", nullptr, false))
                     .has_value());
    EXPECT_FALSE(
        decode_scene(sdk::Json::parse(R"({"version": 2, "entities": [{"name": "a", "parent": 0}]})",
                                      nullptr, false))
            .has_value());
    EXPECT_FALSE(decode_scene(sdk::Json::parse(R"([1, 2])", nullptr, false)).has_value());
}

// A copy of the project whose meadow scene `edit` changed.
std::filesystem::path project_with_scene(const std::string& name,
                                         const std::function<void(sdk::Json&)>& edit) {
    const auto dir = std::filesystem::temp_directory_path() / ("cozy_meadow_" + name);
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    const auto opts = std::filesystem::copy_options::recursive;
    std::filesystem::copy_file(k_project / "game.json", dir / "game.json");
    std::filesystem::copy(k_project / "assets", dir / "assets", opts);
    std::filesystem::copy(k_project / "mcp", dir / "mcp", opts);
    auto scene = read_json_file(dir / "assets/scenes/meadow.json");
    EXPECT_TRUE(scene.has_value());
    if (scene) {
        edit(*scene);
        std::ofstream(dir / "assets/scenes/meadow.json") << scene->dump(2);
    }
    return dir;
}

sdk::Json& season_entity(sdk::Json& scene) {
    for (auto& entity : scene["entities"]) {
        if (entity.contains("season")) {
            return entity;
        }
    }
    ADD_FAILURE() << "the meadow has no season entity";
    return scene;
}

void expect_season_check_fails(const std::string& name,
                               const std::function<void(sdk::Json&)>& edit) {
    const auto dir = project_with_scene(name, edit);
    const auto result = check_meadow_project(dir);
    ASSERT_FALSE(result.has_value()) << name;
    EXPECT_NE(result.error().message.find("one season with its climate"), std::string::npos)
        << result.error().message;
    std::filesystem::remove_all(dir);
}

TEST(MeadowProject, CopyOfTheProjectPasses) {
    const auto dir = project_with_scene("unchanged", [](sdk::Json&) {});
    const auto result = check_meadow_project(dir);
    EXPECT_TRUE(result.has_value()) << (result ? "" : result.error().message);
    std::filesystem::remove_all(dir);
}

TEST(MeadowProject, NeedsASeason) {
    expect_season_check_fails("no_season", [](sdk::Json& scene) {
        auto& entities = scene["entities"];
        for (auto it = entities.begin(); it != entities.end(); ++it) {
            if (it->contains("season")) {
                entities.erase(it);
                break;
            }
        }
    });
}

TEST(MeadowProject, NeedsTheClimateOnTheSeasonEntity) {
    expect_season_check_fails("no_climate",
                              [](sdk::Json& scene) { season_entity(scene).erase("climate"); });
    expect_season_check_fails("climate_elsewhere", [](sdk::Json& scene) {
        auto& season = season_entity(scene);
        sdk::Json climate = season["climate"];
        season.erase("climate");
        scene["entities"].push_back({{"name", "Climate"}, {"parent", -1}, {"climate", climate}});
    });
}

// The engine's codec already refuses a second season (one per scene, R25.1).
TEST(MeadowProject, AllowsOnlyOneSeason) {
    const auto dir = project_with_scene("two_seasons", [](sdk::Json& scene) {
        sdk::Json second = season_entity(scene);
        second["name"] = "Second Season";
        scene["entities"].push_back(second);
    });
    const auto result = check_meadow_project(dir);
    ASSERT_FALSE(result.has_value());
    EXPECT_NE(result.error().message.find("season"), std::string::npos) << result.error().message;
    std::filesystem::remove_all(dir);
}

TEST(ReadJsonFile, RejectsMissingInvalidAndOversized) {
    const auto dir = std::filesystem::temp_directory_path() / "cozy_read_json_test";
    std::filesystem::create_directories(dir);
    EXPECT_FALSE(read_json_file(dir / "absent.json").has_value());
    { std::ofstream(dir / "bad.json") << "{ not json"; }
    EXPECT_FALSE(read_json_file(dir / "bad.json").has_value());
    { std::ofstream(dir / "big.json") << R"({"a": "0123456789"})"; }
    EXPECT_FALSE(read_json_file(dir / "big.json", 8).has_value());
    EXPECT_TRUE(read_json_file(dir / "big.json").has_value());
    std::filesystem::remove_all(dir);
}

} // namespace
} // namespace cozy
