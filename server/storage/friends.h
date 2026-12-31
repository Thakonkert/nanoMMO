#ifndef NANOMMO_SERVER_STORAGE_FRIENDS_H_
#define NANOMMO_SERVER_STORAGE_FRIENDS_H_

#include <cstdint>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"

#include "common/protocol/nanommo.pb.h"
#include "server/storage/database.h"

namespace nanommo {

/// The friends lists, in MySQL alone. A list belongs to one character, and
/// those on it aren't asked.
class Friends {
 public:
  static constexpr int kMost = 100;

  explicit Friends(Database& database) : database_(database) {}

  /// Sorted by name, with `online` and `land` unset. Levels lag the world by a
  /// few seconds.
  absl::StatusOr<std::vector<protocol::Friend>> Of(uint32_t player);

  /// Refused for the player, for a friend already listed, and past kMost.
  absl::Status Add(uint32_t player, uint32_t other);

  /// No effect on someone who isn't listed.
  absl::Status Remove(uint32_t player, uint32_t other);

 private:
  Database& database_;
};

}  // namespace nanommo

#endif  // NANOMMO_SERVER_STORAGE_FRIENDS_H_
