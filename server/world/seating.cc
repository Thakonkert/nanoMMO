#include "server/world/seating.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <vector>

#include "absl/status/status.h"

#include "common/content/content.h"
#include "common/content/seats.h"
#include "common/content/skills.h"
#include "common/content/world.h"
#include "common/terrain/coordinate.h"
#include "common/terrain/lands.h"
#include "common/terrain/place.h"
#include "server/world/scene.h"
#include "server/world/units.h"
#include "server/world/world_helpers.h"

namespace nanommo {

namespace {

// m/s, on the way to a seat and from it.
constexpr float kGlides = 3.6f;

// Meters, the least length of that way for the time that it takes.
constexpr float kLeastWay = 0.6f;

bool WantsUp(const Player& player) {
  return player.input_x != 0.0f || player.input_z != 0.0f ||
         player.input_attack || player.input_skill != 0 ||
         player.input_jumps != player.air.presses ||
         player.input_dashes != player.air.dash.presses || !player.way.empty();
}

Position Between(Position from, Position to, float share) {
  const float eased = share * share * (3.0f - 2.0f * share);
  return {.x = from.x + (to.x - from.x) * eased,
          .z = from.z + (to.z - from.z) * eased,
          .storey = to.storey,
          .height = from.height + (to.height - from.height) * eased};
}

}  // namespace

absl::Status Seating::Sit(uint32_t id, uint32_t seat) {
  const auto found = scene_.players().find(id);
  if (found == scene_.players().end()) {
    return Refusal(absl::StatusCode::kNotFound, Msg("There's nothing there."));
  }
  Player& player = found->second;
  if (player.motion == Motion::kDead) {
    return Dead();
  }
  if (player.sitting.seat == seat) {
    return absl::OkStatus();
  }
  if (player.motion == Motion::kSkill) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You can't, while you're using a skill."));
  }
  if (player.riding) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You can't, while you're riding."));
  }
  if (absl::Status stands = Stands(scene_.ground(), player); !stands.ok()) {
    return stands;
  }
  const std::vector<Seat>& seats = SeatsIn(player.land);
  if (seat == 0 || seat > seats.size()) {
    return Refusal(absl::StatusCode::kNotFound, Msg("There's nothing there."));
  }
  const Seat& wanted = seats[seat - 1];
  Position at = PositionOf(wanted.at);
  at.storey = wanted.storey;
  at.height = Coordinate(wanted.height);
  if (!scene_.Reaches(At(player), at, kReach)) {
    return Refusal(absl::StatusCode::kOutOfRange,
                   Msg("You're too far away to sit there."));
  }
  if (Taken(player.land, seat)) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("Somebody sits there already."));
  }
  const uint32_t pose = SeatedEmote(scene_.content().emotes, wanted.seated);
  if (pose == 0) {
    return Refusal(absl::StatusCode::kNotFound, Msg("There's nothing there."));
  }
  scene_.Interrupt(id, player);
  player.way.clear();
  player.sitting = {.seat = seat, .from = At(player), .at = at};
  player.yaw = YawOn(wanted, PlaceOf(At(player)));
  player.emote = pose;
  player.emote_left = std::chrono::nanoseconds::zero();
  ++player.casts;
  return absl::OkStatus();
}

bool Seating::Hold(uint32_t id, Player& player, std::chrono::nanoseconds time) {
  Sitting& sitting = player.sitting;
  if (sitting.seat == 0) {
    return false;
  }
  if (player.motion == Motion::kDead) {
    SetDown(player, sitting.from);
    return false;
  }
  if (!sitting.rises && WantsUp(player)) {
    scene_.Interrupt(id, player);
  }
  // Taken here, or the jump would follow on the ground.
  player.air.presses = player.input_jumps;
  player.air.dash.presses = player.input_dashes;
  const float way =
      std::max(Distance(sitting.from, sitting.at), kLeastWay) / kGlides;
  const float step = std::chrono::duration<float>(time).count() / way;
  sitting.share =
      std::clamp(sitting.share + (sitting.rises ? -step : step), 0.0f, 1.0f);
  if (sitting.rises && sitting.share <= 0.0f) {
    SetDown(player, sitting.from);
    return false;
  }
  MoveTo(player, Between(sitting.from, sitting.at, sitting.share));
  player.motion = Motion::kIdle;
  player.steered = true;
  return true;
}

const std::vector<Seat>& Seating::SeatsIn(int land) {
  const auto [found, made] = seats_.try_emplace(land);
  if (made && land < scene_.content().world.lands_size()) {
    found->second = SeatsOf(
        LandAt(scene_.content().world.lands(land), Lands()[land].middle));
  }
  return found->second;
}

bool Seating::Taken(int land, uint32_t seat) const {
  return std::ranges::any_of(scene_.players(), [&](const auto& player) {
    return player.second.land == land && player.second.sitting.seat == seat;
  });
}

}  // namespace nanommo
