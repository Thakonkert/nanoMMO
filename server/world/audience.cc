#include "server/world/audience.h"

#include <chrono>
#include <cstdint>

#include "absl/status/status.h"

#include "common/content/cinematics.h"
#include "common/terrain/lands.h"
#include "server/world/levels.h"

namespace nanommo {

absl::Status Audience::Start(uint32_t id, uint32_t cinematic, bool fights) {
  const auto found = scene_.players().find(id);
  const Content& content = scene_.content();
  const auto shown = content.cinematics.find(cinematic);
  if (found == scene_.players().end() || shown == content.cinematics.end()) {
    return absl::NotFoundError("no such cinematic");
  }
  Player& player = found->second;
  if (player.motion == Motion::kDead ||
      shown->second.land() != Lands()[player.land].name ||
      !StartsFor(shown->second, content.quests,
                 {.on = player.quests,
                  .done = player.quests_done,
                  .flags = player.flags,
                  .level = LevelFor(player.experience).number})) {
    return absl::NotFoundError("it doesn't start here");
  }
  player.flags.insert(WatchedFlag(cinematic));
  ++player.quests_revision;
  if (!fights) {
    player.shelter = {
        .left = kFades +
                std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::duration<float>(LengthOf(shown->second)))};
  }
  return absl::OkStatus();
}

void Audience::Leave(uint32_t id) {
  if (const auto found = scene_.players().find(id);
      found != scene_.players().end()) {
    found->second.shelter = {};
  }
}

void Audience::Step(Player& player, std::chrono::nanoseconds time) {
  Shelter& shelter = player.shelter;
  if (!shelter.on()) {
    return;
  }
  shelter.left -= time;
  shelter.since += time;
  if (shelter.since > kSettles && player.motion != Motion::kIdle) {
    shelter = {};
  }
}

}  // namespace nanommo
