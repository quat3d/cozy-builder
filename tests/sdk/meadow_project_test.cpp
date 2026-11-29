#include "cozy/data_check.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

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
