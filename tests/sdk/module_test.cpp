#include "cozy/builder_rig.hpp"
#include "cozy/camera_feel.hpp"
#include "cozy/data_check.hpp"
#include "cozy/register.hpp"

#include <gtest/gtest.h>

#include <array>
#include <filesystem>
#include <string_view>

namespace cozy {
namespace {

const std::filesystem::path k_project{COZY_PROJECT_DIR};

// The module as quat_add_game()'s generated main() lists it.
constexpr std::array<sdk::ModuleEntry, 1> k_modules{{{"cozy_builder", &register_module}}};

TEST(CozyModule, LoadsAndSchedulesTheRigSystem) {
    const auto modules = sdk::load_modules(k_modules, k_project);
    ASSERT_TRUE(modules.has_value()) << modules.error().message;
    ASSERT_EQ(modules->names().size(), 1U);
    EXPECT_EQ(modules->names()[0], "cozy_builder");
    const auto input = modules->systems(sdk::Phase::input);
    ASSERT_EQ(input.size(), 1U);
    EXPECT_EQ(input[0].name, "cozy.camera.ensure_builder_rig");
}

TEST(CozyModule, GameJsonRequiresExactlyThisPlayersModules) {
    const auto project = sdk::load_game_project(k_project);
    ASSERT_TRUE(project.has_value()) << project.error().message;
    const auto ok = sdk::check_required_modules(project->modules, k_modules);
    EXPECT_TRUE(ok.has_value()) << ok.error().message;
    EXPECT_EQ(project->modules.size(), k_modules.size());
}

TEST(CozyModule, GivesAnActiveCameraWithoutARigTheBuilderRig) {
    const auto modules = sdk::load_modules(k_modules, k_project);
    ASSERT_TRUE(modules.has_value()) << modules.error().message;

    sdk::Scene scene;
    auto& registry = scene.registry();
    const auto active = registry.create();
    registry.emplace<sdk::Camera>(active).is_active = true;
    const auto inactive = registry.create();
    registry.emplace<sdk::Camera>(inactive).is_active = false;

    sdk::Services services;
    services.project_root = k_project;
    sdk::SystemContext context(scene, services);
    modules->run(sdk::Phase::input, context, 1.0F / 60.0F);

    ASSERT_TRUE(registry.all_of<sdk::CameraRig>(active));
    EXPECT_FALSE(registry.all_of<sdk::CameraRig>(inactive));
    const auto feel = builder_camera_feel();
    EXPECT_TRUE(check_rig_matches_feel(registry.get<sdk::CameraRig>(active), feel).has_value());

    // An authored rig is left alone.
    registry.get<sdk::CameraRig>(active).distance = 99.0F;
    modules->run(sdk::Phase::input, context, 1.0F / 60.0F);
    EXPECT_FLOAT_EQ(registry.get<sdk::CameraRig>(active).distance, 99.0F);
}

} // namespace
} // namespace cozy
