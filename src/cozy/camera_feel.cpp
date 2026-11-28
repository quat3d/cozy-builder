#include "cozy/camera_feel.hpp"

#include <cmath>

namespace cozy {
namespace {

[[nodiscard]] bool finite_all(const CameraFeel& f) noexcept {
    for (const float v : {f.default_distance_m, f.default_pitch_deg, f.default_yaw_deg,
                          f.pitch_near_deg, f.pitch_far_deg, f.min_distance_m, f.max_distance_m,
                          f.yaw_step_deg, f.meadow_half_extent_m, f.bounds_margin_m}) {
        if (!std::isfinite(v)) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool downward(float pitch_deg) noexcept {
    return pitch_deg < 0.0F && pitch_deg > -90.0F;
}

} // namespace

std::expected<void, CameraFeelError> validate(const CameraFeel& feel) noexcept {
    if (!finite_all(feel)) {
        return std::unexpected(CameraFeelError::non_finite);
    }
    if (feel.min_distance_m <= 0.0F || feel.max_distance_m <= feel.min_distance_m) {
        return std::unexpected(CameraFeelError::distance_range);
    }
    if (feel.default_distance_m < feel.min_distance_m ||
        feel.default_distance_m > feel.max_distance_m) {
        return std::unexpected(CameraFeelError::default_distance_out_of_range);
    }
    if (!downward(feel.pitch_near_deg) || !downward(feel.pitch_far_deg) ||
        !downward(feel.default_pitch_deg)) {
        return std::unexpected(CameraFeelError::pitch_not_downward);
    }
    if (feel.pitch_far_deg > feel.pitch_near_deg) {
        return std::unexpected(CameraFeelError::pitch_order);
    }
    if (feel.default_pitch_deg > feel.pitch_near_deg ||
        feel.default_pitch_deg < feel.pitch_far_deg) {
        return std::unexpected(CameraFeelError::default_pitch_out_of_range);
    }
    if (feel.yaw_step_deg < 0.0F || feel.yaw_step_deg > 180.0F) {
        return std::unexpected(CameraFeelError::yaw_step);
    }
    if (feel.bounds_margin_m < 0.0F) {
        return std::unexpected(CameraFeelError::bounds_margin);
    }
    if (feel.meadow_half_extent_m <= 0.0F) {
        return std::unexpected(CameraFeelError::meadow_extent);
    }
    return {};
}

std::string_view describe(CameraFeelError error) noexcept {
    switch (error) {
    case CameraFeelError::non_finite:
        return "every camera feel value must be finite";
    case CameraFeelError::distance_range:
        return "distances must satisfy 0 < min_distance_m < max_distance_m";
    case CameraFeelError::default_distance_out_of_range:
        return "default_distance_m must lie within [min_distance_m, max_distance_m]";
    case CameraFeelError::pitch_not_downward:
        return "pitches must look down: -90 < pitch_deg < 0";
    case CameraFeelError::pitch_order:
        return "pitch_far_deg must be at or below pitch_near_deg";
    case CameraFeelError::default_pitch_out_of_range:
        return "default_pitch_deg must lie within [pitch_far_deg, pitch_near_deg]";
    case CameraFeelError::yaw_step:
        return "yaw_step_deg must be within [0, 180]; 0 means free yaw";
    case CameraFeelError::bounds_margin:
        return "bounds_margin_m must not be negative";
    case CameraFeelError::meadow_extent:
        return "meadow_half_extent_m must be positive";
    }
    return "unknown camera feel error";
}

} // namespace cozy
