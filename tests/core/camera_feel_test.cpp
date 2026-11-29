#include "cozy/camera_feel.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace cozy {
namespace {

TEST(CameraFeel, OwnerNumbersAreValid) {
    EXPECT_TRUE(validate(builder_camera_feel()).has_value());
}

TEST(CameraFeel, OwnerNumbersMatchDesign) {
    constexpr CameraFeel feel = builder_camera_feel();
    EXPECT_NEAR(feel.default_pitch_deg, -53.94F, 0.005F);
    EXPECT_FLOAT_EQ(feel.default_distance_m, 40.0F);
    EXPECT_FLOAT_EQ(feel.pitch_near_deg, -40.0F);
    EXPECT_FLOAT_EQ(feel.pitch_far_deg, -65.0F);
    EXPECT_FLOAT_EQ(feel.min_distance_m, 6.0F);
    EXPECT_FLOAT_EQ(feel.max_distance_m, 180.0F);
    EXPECT_FLOAT_EQ(feel.yaw_step_deg, 0.0F);
    EXPECT_FLOAT_EQ(feel.bounds_margin_m, 20.0F);
    EXPECT_FLOAT_EQ(feel.meadow_half_extent_m, 100.0F);
}

// The default pitch is the value G15.1's camera rig eases to at the default
// distance (linear in log distance between the near and far pitches), so the
// game starts exactly where zooming would put it.
TEST(CameraFeel, DefaultPitchMatchesTheLogDistanceEasing) {
    constexpr CameraFeel feel = builder_camera_feel();
    const float t = std::log(feel.default_distance_m / feel.min_distance_m) /
                    std::log(feel.max_distance_m / feel.min_distance_m);
    const float eased = feel.pitch_near_deg + (feel.pitch_far_deg - feel.pitch_near_deg) * t;
    EXPECT_NEAR(feel.default_pitch_deg, eased, 0.01F);
}

[[nodiscard]] CameraFeelError error_of(const CameraFeel& feel) {
    const auto result = validate(feel);
    EXPECT_FALSE(result.has_value());
    return result.has_value() ? CameraFeelError{} : result.error();
}

TEST(CameraFeel, RejectsInvertedDistances) {
    CameraFeel feel = builder_camera_feel();
    feel.min_distance_m = 200.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::distance_range);
}

TEST(CameraFeel, RejectsNonFinite) {
    CameraFeel feel = builder_camera_feel();
    feel.default_yaw_deg = std::numeric_limits<float>::quiet_NaN();
    EXPECT_EQ(error_of(feel), CameraFeelError::non_finite);
    feel = builder_camera_feel();
    feel.max_distance_m = std::numeric_limits<float>::infinity();
    EXPECT_EQ(error_of(feel), CameraFeelError::non_finite);
}

TEST(CameraFeel, AcceptsInclusiveBoundaries) {
    CameraFeel feel = builder_camera_feel();
    feel.default_distance_m = feel.min_distance_m;
    EXPECT_TRUE(validate(feel).has_value());
    feel.default_distance_m = feel.max_distance_m;
    EXPECT_TRUE(validate(feel).has_value());
    feel = builder_camera_feel();
    feel.default_pitch_deg = feel.pitch_near_deg;
    EXPECT_TRUE(validate(feel).has_value());
    feel.default_pitch_deg = feel.pitch_far_deg;
    EXPECT_TRUE(validate(feel).has_value());
    feel = builder_camera_feel();
    feel.pitch_near_deg = feel.pitch_far_deg;
    feel.default_pitch_deg = feel.pitch_far_deg;
    EXPECT_TRUE(validate(feel).has_value());
    feel = builder_camera_feel();
    feel.yaw_step_deg = 180.0F;
    EXPECT_TRUE(validate(feel).has_value());
    feel.bounds_margin_m = 0.0F;
    EXPECT_TRUE(validate(feel).has_value());
}

TEST(CameraFeel, RejectsEqualDistanceLimits) {
    CameraFeel feel = builder_camera_feel();
    feel.min_distance_m = feel.max_distance_m;
    feel.default_distance_m = feel.max_distance_m;
    EXPECT_EQ(error_of(feel), CameraFeelError::distance_range);
}

TEST(CameraFeel, RejectsDefaultDistanceOutsideRange) {
    CameraFeel feel = builder_camera_feel();
    feel.default_distance_m = 400.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::default_distance_out_of_range);
}

TEST(CameraFeel, RejectsUpwardPitch) {
    CameraFeel feel = builder_camera_feel();
    feel.pitch_near_deg = 10.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::pitch_not_downward);
}

TEST(CameraFeel, RejectsStraightDownPitch) {
    CameraFeel feel = builder_camera_feel();
    feel.pitch_far_deg = -90.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::pitch_not_downward);
}

TEST(CameraFeel, RejectsSwappedPitchLimits) {
    CameraFeel feel = builder_camera_feel();
    feel.pitch_near_deg = -70.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::pitch_order);
}

TEST(CameraFeel, RejectsDefaultPitchOutsideLimits) {
    CameraFeel feel = builder_camera_feel();
    feel.default_pitch_deg = -30.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::default_pitch_out_of_range);
}

TEST(CameraFeel, RejectsBadYawStepAndMargin) {
    CameraFeel feel = builder_camera_feel();
    feel.yaw_step_deg = -45.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::yaw_step);
    feel.yaw_step_deg = 180.5F;
    EXPECT_EQ(error_of(feel), CameraFeelError::yaw_step);
    feel = builder_camera_feel();
    feel.bounds_margin_m = -1.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::bounds_margin);
}

TEST(CameraFeel, RejectsEmptyMeadow) {
    CameraFeel feel = builder_camera_feel();
    feel.meadow_half_extent_m = 0.0F;
    EXPECT_EQ(error_of(feel), CameraFeelError::meadow_extent);
}

TEST(CameraFeel, EveryErrorIsDescribed) {
    for (const auto error : {CameraFeelError::non_finite, CameraFeelError::distance_range,
                             CameraFeelError::default_distance_out_of_range,
                             CameraFeelError::pitch_not_downward, CameraFeelError::pitch_order,
                             CameraFeelError::default_pitch_out_of_range, CameraFeelError::yaw_step,
                             CameraFeelError::bounds_margin, CameraFeelError::meadow_extent}) {
        EXPECT_FALSE(describe(error).empty());
        EXPECT_NE(describe(error), "unknown camera feel error");
    }
}

} // namespace
} // namespace cozy
