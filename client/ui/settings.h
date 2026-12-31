#ifndef NANOMMO_CLIENT_UI_SETTINGS_H_
#define NANOMMO_CLIENT_UI_SETTINGS_H_

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"

#include "client/platform/controls.h"
#include "client/render/graphics.h"
#include "client/sound/sound.h"
#include "client/ui/looks/palette.h"

namespace nanommo {

struct NameplateSettings {
  /// Always visible if true, otherwise on hover or as the target.
  bool monsters = false;
  bool players = true;
  bool npcs = false;
  bool yours = false;

  bool operator==(const NameplateSettings&) const = default;
};

struct InterfaceSettings {
  /// [0.5, 2].
  float scale = 0.95f;
  bool minimap = true;
  bool minimap_turns = true;
  bool compass = true;
  bool events = true;
  bool bubbles = true;
  /// Points at scale 1. 0 uses the default size.
  float chat_width = 0.0f;
  float chat_height = 0.0f;
  bool chat_times = false;
  /// Skill ids in slot order. Empty for the attack and the rest by level.
  std::vector<uint32_t> hotbar;
  /// From an older file, see Hotbar::FromNine().
  std::vector<uint32_t> hotbar_of_nine;
  NameplateSettings nameplates;
  /// A code in kLanguages, i18n/translations.h. Empty for English.
  std::string language;

  bool operator==(const InterfaceSettings&) const = default;
};

/// For players with a disability. The ones that are nullopt follow
/// SystemPreferences.
struct AccessSettings {
  std::optional<bool> less_motion;
  std::optional<bool> more_contrast;
  looks::ColorSet colors = looks::ColorSet::kUsual;
  std::optional<bool> read_aloud;
  /// Times the usual speed, kSlowestVoice to kFastestVoice.
  float read_speed = 1.0f;
  bool read_chat = false;

  bool operator==(const AccessSettings&) const = default;
};

struct ServerSettings {
  /// Address and username of the last successful login.
  std::string last;
  std::string username;
  /// Name and id last played, or empty and 0.
  std::string world;
  uint32_t character = 0;

  bool operator==(const ServerSettings&) const = default;
};

struct Settings {
  SoundSettings sound;
  GraphicsSettings graphics;
  InterfaceSettings ui;
  AccessSettings access;
  ControlSettings controls;
  ServerSettings servers;
  /// See PrologueDue().
  bool prologue_seen = false;

  bool operator==(const Settings&) const = default;
};

std::string SettingsPath();

/// Missing fields get their defaults, and so does a missing file. The graphics
/// are By::kNobody's without a quality.
absl::StatusOr<Settings> LoadSettings(const std::string& path);

/// Writes a temporary file and renames it, which makes the update atomic.
absl::Status SaveSettings(const std::string& path, const Settings& player);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_SETTINGS_H_
