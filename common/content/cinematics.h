#ifndef NANOMMO_COMMON_CONTENT_CINEMATICS_H_
#define NANOMMO_COMMON_CONTENT_CINEMATICS_H_

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>

#include "absl/status/statusor.h"

#include "common/content/cinematics.pb.h"
#include "common/content/quests.h"

namespace nanommo {

/// By id.
using CinematicTable = std::map<uint32_t, cinematics::Cinematic>;

/// Seconds. The world keeps a player from harm for up to as long.
inline constexpr float kLongestCinematic = 120.0f;

/// The shots of the result have their land and their times, see
/// cinema::SetTimes().
absl::StatusOr<CinematicTable> ParseCinematics(std::string_view text);

/// Seconds of all shots.
float LengthOf(const cinematics::Cinematic& cinematic);

/// Flag of a character that has watched it.
std::string WatchedFlag(uint32_t cinematic);

/// How far a character is, as the world and the client both know it.
struct QuestProgress {
  /// Saved progress by quest id, see ReachedOf().
  std::map<uint32_t, uint32_t> on;
  std::set<uint32_t> done;
  std::set<std::string> flags;
  int level = 1;
};

/// Whether a character that is this far gets to see it now.
bool StartsFor(const cinematics::Cinematic& cinematic,
               const std::map<uint32_t, quests::Quest>& quests,
               const QuestProgress& progress);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_CINEMATICS_H_
