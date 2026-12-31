#ifndef NANOMMO_CLIENT_PLATFORM_SYSTEM_PREFERENCES_H_
#define NANOMMO_CLIENT_PLATFORM_SYSTEM_PREFERENCES_H_

namespace nanommo {

/// What the player has chosen for all programs in the settings of the system.
///
/// | System       | less_motion                 | more_contrast          |
/// |--------------|-----------------------------|------------------------|
/// | macOS        | Reduce motion               | Increase contrast      |
/// | Windows      | Animation effects, off      | Contrast themes        |
/// | Browser      | prefers-reduced-motion      | prefers-contrast: more |
/// | The others   | false                       | false                  |
struct SystemPreferences {
  bool less_motion = false;
  bool more_contrast = false;

  bool operator==(const SystemPreferences&) const = default;
};

SystemPreferences ReadSystemPreferences();

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_PLATFORM_SYSTEM_PREFERENCES_H_
