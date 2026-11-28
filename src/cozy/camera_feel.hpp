#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

namespace cozy {

struct CameraFeel {
    float default_distance_m = 40.0F;
    // Owner's choice (2026-11-28, design §5.12): the default pitch is what
    // G15.1's log-distance easing gives at the default distance, about
    // -54 deg, so default_pitch_deg agrees with the rig instead of a pinned
    // -60 deg. tests/core/camera_feel_test.cpp keeps the two in step.
    float default_pitch_deg = -53.94F;
    float default_yaw_deg = 45.0F;
    float pitch_near_deg = -40.0F;
    float pitch_far_deg = -65.0F;
    float min_distance_m = 6.0F;
    float max_distance_m = 180.0F;
    float yaw_step_deg = 0.0F;
    // Design §5.12: the rig's soft bounds are the meadow plus bounds_margin_m.
    float meadow_half_extent_m = 100.0F;
    float bounds_margin_m = 20.0F;
};

enum class CameraFeelError : std::uint8_t {
    non_finite,
    distance_range,
    default_distance_out_of_range,
    pitch_not_downward,
    pitch_order,
    default_pitch_out_of_range,
    yaw_step,
    bounds_margin,
    meadow_extent,
};

[[nodiscard]] constexpr CameraFeel builder_camera_feel() noexcept {
    return CameraFeel{};
}

[[nodiscard]] std::expected<void, CameraFeelError> validate(const CameraFeel& feel) noexcept;

[[nodiscard]] std::string_view describe(CameraFeelError error) noexcept;

} // namespace cozy
