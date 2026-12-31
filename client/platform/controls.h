#ifndef NANOMMO_CLIENT_PLATFORM_CONTROLS_H_
#define NANOMMO_CLIENT_PLATFORM_CONTROLS_H_

namespace nanommo {

inline constexpr float kSlowestCamera = 0.25f;
inline constexpr float kFastestCamera = 3.0f;

/// How the keys, the mouse and the fingers turn into the actions of Input.
struct ControlSettings {
  /// Times the usual speed, [kSlowestCamera, kFastestCamera].
  float camera_speed = 1.0f;
  /// Up on the mouse or the keys lowers the camera.
  bool tilt_turned = false;

  bool operator==(const ControlSettings&) const = default;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_PLATFORM_CONTROLS_H_
