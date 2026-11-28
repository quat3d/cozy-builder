#include "cozy/builder_rig.hpp"
#include "cozy/data_check.hpp"

#include <gtest/gtest.h>

namespace cozy {
namespace {

// The engine's own easing (G15.1) lands on CameraFeel's default pitch.
TEST(BuilderRig, EngineEasingMatchesDefaultPitch) {
    const CameraFeel feel = builder_camera_feel();
    const sdk::CameraRig rig = builder_rig(feel);
    EXPECT_NEAR(sdk::rig_pitch_for_distance(rig, feel.default_distance_m), feel.default_pitch_deg,
                0.05F);
    EXPECT_NEAR(sdk::rig_pitch_for_distance(rig, feel.min_distance_m), feel.pitch_near_deg, 1e-3F);
    EXPECT_NEAR(sdk::rig_pitch_for_distance(rig, feel.max_distance_m), feel.pitch_far_deg, 1e-3F);
}

TEST(BuilderRig, CarriesTheOwnersNumbers) {
    const CameraFeel feel = builder_camera_feel();
    const sdk::CameraRig rig = builder_rig(feel);
    EXPECT_FLOAT_EQ(rig.distance, 40.0F);
    EXPECT_FLOAT_EQ(rig.min_distance, 6.0F);
    EXPECT_FLOAT_EQ(rig.max_distance, 180.0F);
    EXPECT_TRUE(rig.pitch_follows_zoom);
    EXPECT_EQ(rig.bounds.shape, sdk::RigBounds::Shape::rect);
    EXPECT_FLOAT_EQ(rig.bounds.max.x, feel.meadow_half_extent_m);
    EXPECT_FLOAT_EQ(rig.bounds.min.y, -feel.meadow_half_extent_m);
    EXPECT_FLOAT_EQ(rig.bounds.margin, 20.0F);
    EXPECT_TRUE(check_rig_matches_feel(rig, feel).has_value());
}

TEST(BuilderRig, MismatchIsReported) {
    const CameraFeel feel = builder_camera_feel();
    sdk::CameraRig rig = builder_rig(feel);
    rig.max_distance = 250.0F;
    const auto result = check_rig_matches_feel(rig, feel);
    ASSERT_FALSE(result.has_value());
    EXPECT_NE(result.error().message.find("max_distance"), std::string::npos);
    rig = builder_rig(feel);
    rig.bounds.shape = sdk::RigBounds::Shape::circle;
    EXPECT_FALSE(check_rig_matches_feel(rig, feel).has_value());
}

[[nodiscard]] sdk::ActionMap camera_map() {
    const auto map = sdk::parse_action_map(sdk::Json::parse(R"({
        "version": 1,
        "contexts": [{"name": "camera", "active": true}],
        "actions": [
            {"name": "pan", "type": "axis2d", "context": "camera", "bindings": ["gamepad:left_stick_xy"]},
            {"name": "zoom", "type": "axis1d", "context": "camera", "bindings": ["mouse:wheel"]},
            {"name": "orbit", "type": "axis1d", "context": "camera",
             "bindings": [{"composite": "1d", "negative": "key:q", "positive": "key:e"}]},
            {"name": "grab", "type": "button", "context": "camera", "trigger": {"drag": 4},
             "bindings": ["mouse:middle"]},
            {"name": "click", "type": "button", "context": "camera", "bindings": ["mouse:left"]}
        ]})",
                                                            nullptr, false));
    EXPECT_TRUE(map.has_value()) << (map ? "" : map.error().message);
    return map.value_or(sdk::ActionMap{});
}

TEST(BuilderRigInput, AcceptsMatchingActions) {
    sdk::CameraRigInput input;
    input.pan = "pan";
    input.zoom = "zoom";
    input.orbit = "orbit";
    input.drag_pan = "grab";
    EXPECT_TRUE(check_rig_input(input, camera_map()).has_value());
}

TEST(BuilderRigInput, RejectsMissingWrongTypeAndNoDrag) {
    const sdk::ActionMap map = camera_map();
    sdk::CameraRigInput input;
    input.pan = "pan";
    input.zoom = "zoom";
    input.orbit = "orbit";
    input.drag_pan = "grab";

    sdk::CameraRigInput missing = input;
    missing.zoom = "nope";
    EXPECT_FALSE(check_rig_input(missing, map).has_value());

    sdk::CameraRigInput wrong_type = input;
    wrong_type.pan = "zoom";
    EXPECT_FALSE(check_rig_input(wrong_type, map).has_value());

    sdk::CameraRigInput no_drag = input;
    no_drag.drag_pan = "click";
    EXPECT_FALSE(check_rig_input(no_drag, map).has_value());

    sdk::CameraRigInput no_pan = input;
    no_pan.pan.clear();
    EXPECT_FALSE(check_rig_input(no_pan, map).has_value());
}

} // namespace
} // namespace cozy
