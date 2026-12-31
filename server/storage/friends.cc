#include "server/storage/friends.h"

#include <cstdint>
#include <string>
#include <vector>

#include "absl/strings/numbers.h"
#include "absl/strings/str_cat.h"

#include "common/protocol/messages.h"
#include "server/world/levels.h"

namespace nanommo {

absl::StatusOr<std::vector<protocol::Friend>> Friends::Of(uint32_t player) {
  const absl::StatusOr<Result> rows = database_.Run(
      "SELECT players.id, players.name, players.experience FROM friends "
      "JOIN players ON players.id = friends.friend "
      "WHERE friends.player = ? ORDER BY players.name",
      {absl::StrCat(player)});
  if (!rows.ok()) {
    return rows.status();
  }
  std::vector<protocol::Friend> list;
  list.reserve(rows->rows.size());
  for (const std::vector<std::string>& row : rows->rows) {
    uint32_t id = 0;
    uint32_t experience = 0;
    if (!absl::SimpleAtoi(row[0], &id) ||
        !absl::SimpleAtoi(row[2], &experience)) {
      return absl::InternalError("a friend that isn't numbers");
    }
    protocol::Friend& listed = list.emplace_back();
    listed.set_id(id);
    listed.set_name(row[1]);
    listed.set_level(static_cast<uint32_t>(LevelFor(experience).number));
  }
  return list;
}

absl::Status Friends::Add(uint32_t player, uint32_t other) {
  if (player == other) {
    return Refusal(absl::StatusCode::kInvalidArgument,
                   Msg("You can't add yourself to your friends."));
  }
  const std::string id = absl::StrCat(player);
  const absl::StatusOr<Result> listed =
      database_.Run("SELECT friend FROM friends WHERE player = ?", {id});
  if (!listed.ok()) {
    return listed.status();
  }
  // The storage thread of one instance changes a list at a time, by the lease.
  if (listed->rows.size() >= kMost) {
    return Refusal(absl::StatusCode::kResourceExhausted,
                   MsgN("Your friends list is full, with $0 friend.",
                        "Your friends list is full, with $0 friends.", kMost,
                        uint64_t{kMost}));
  }
  const absl::StatusOr<Result> added =
      database_.Run("INSERT INTO friends (player, friend) VALUES (?, ?)",
                    {id, absl::StrCat(other)});
  if (absl::IsAlreadyExists(added.status())) {
    return Refusal(absl::StatusCode::kAlreadyExists,
                   Msg("They're on your friends list already."));
  }
  return added.status();
}

absl::Status Friends::Remove(uint32_t player, uint32_t other) {
  return database_
      .Run("DELETE FROM friends WHERE player = ? AND friend = ?",
           {absl::StrCat(player), absl::StrCat(other)})
      .status();
}

}  // namespace nanommo
