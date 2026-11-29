#pragma once

#include "cozy/camera_feel.hpp"
#include "cozy/engine_api.hpp"

namespace cozy {

// The builder camera rig with the owner's numbers (design §5.12).
[[nodiscard]] inline sdk::OrbitRigParams builder_rig_params(const CameraFeel& feel) {
    return sdk::OrbitRigParams{
        .yaw_deg = feel.default_yaw_deg,
        .pitch_deg = feel.default_pitch_deg,
        .distance_m = feel.default_distance_m,
        .min_distance_m = feel.min_distance_m,
        .max_distance_m = feel.max_distance_m,
        .pitch_near_deg = feel.pitch_near_deg,
        .pitch_far_deg = feel.pitch_far_deg,
        .pitch_follows_zoom = true,
        .yaw_step_deg = feel.yaw_step_deg,
        .bounds_half_extent_m = feel.meadow_half_extent_m,
        .bounds_margin_m = feel.bounds_margin_m,
    };
}

[[nodiscard]] inline sdk::CameraRig builder_rig(const CameraFeel& feel) {
    return sdk::make_orbit_rig(builder_rig_params(feel));
}

} // namespace cozy
