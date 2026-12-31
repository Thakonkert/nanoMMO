#ifndef NANOMMO_CLIENT_PLATFORM_SYSTEM_PREFERENCES_H_
#define NANOMMO_CLIENT_PLATFORM_SYSTEM_PREFERENCES_H_

namespace nanommo {

/// What the player has chosen for all programs in the settings of the system.
///
/// |               | macOS             | Windows                |
/// |---------------|-------------------|------------------------|
/// | less_motion   | Reduce motion     | Animation effects, off |
/// | more_contrast | Increase contrast | Contrast themes        |
/// | screen_reader | VoiceOver         | The one that runs      |
///
/// A browser tells the first two, by prefers-reduced-motion and
/// prefers-contrast. The rest is false.
struct SystemPreferences {
  bool less_motion = false;
  bool more_contrast = false;
  bool screen_reader = false;

  bool operator==(const SystemPreferences&) const = default;
};

SystemPreferences ReadSystemPreferences();

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_PLATFORM_SYSTEM_PREFERENCES_H_
