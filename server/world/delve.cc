#include "server/world/delve.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "absl/status/status.h"

#include "common/content/dungeon.h"
#include "common/protocol/messages.h"
#include "common/terrain/ground.h"
#include "server/world/units.h"

namespace nanommo {

CopyGround MakeGround(std::vector<Terrain> terrains) {
  auto tiles =
      std::make_shared<const std::vector<Terrain>>(std::move(terrains));
  auto paths = std::make_shared<Paths>(WorldGround(std::span(*tiles)));
  return {.tiles = std::move(tiles), .paths = std::move(paths)};
}

StageGrounds GroundsOf(const world::Land& land, Terrain terrain) {
  StageGrounds grounds;
  for (int cleared = 1; cleared <= land.stages_size(); ++cleared) {
    std::vector<Terrain> opened;
    opened.push_back(terrain.Opened(cleared));
    grounds.push_back(MakeGround(std::move(opened)));
  }
  std::vector<Terrain> shut;
  shut.push_back(std::move(terrain));
  grounds.insert(grounds.begin(), MakeGround(std::move(shut)));
  return grounds;
}

void Delve::Start(const world::Land& land,
                  std::shared_ptr<const StageGrounds> grounds) {
  land_ = land;
  grounds_ = std::move(grounds);
}

const dungeon::Stage* Delve::stage() const {
  return cleared_ < land_.stages_size() ? &land_.stages(cleared_) : nullptr;
}

absl::Status Delve::Use(uint32_t id, uint32_t device) {
  const Player& player = scene_.players().at(id);
  if (player.motion == Motion::kDead) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You can't, while you're dead."));
  }
  const dungeon::Stage* const now = stage();
  if (now == nullptr || device == 0 ||
      device > static_cast<uint32_t>(now->devices_size())) {
    return Refusal(absl::StatusCode::kNotFound,
                   Msg("There's no use for that now."));
  }
  const int index = static_cast<int>(device) - 1;
  const Place at = scene_.ground().tiles().front().InWorld(
      {.x = now->devices(index).x(), .z = now->devices(index).z()});
  if (!scene_.Reaches(At(player), PositionOf(at),
                      kDeviceReach + kPassageLead)) {
    return Refusal(absl::StatusCode::kOutOfRange,
                   Msg("You're too far away for that."));
  }
  const uint32_t bit = 1u << index;
  if (done_ || (lit_ & bit) != 0) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("That's done already."));
  }
  used_ = device;
  ++uses_;
  // The bits below are those that come before it.
  if (now->in_order() && lit_ != bit - 1u) {
    lit_ = 0;
    if (now->woken() > 0) {
      woken_.push_back(
          {.kind = now->wakes(), .count = now->woken(), .around = at});
    }
    for (const auto& [other, them] : scene_.players()) {
      scene_.Tell(other, Msg("That was the wrong one. Something wakes up."),
                  protocol::CHANNEL_LAND);
    }
    return absl::OkStatus();
  }
  lit_ |= bit;
  done_ = lit_ == AllDevices(*now);
  return absl::OkStatus();
}

void Delve::Meet(uint32_t npc) {
  const dungeon::Stage* const now = stage();
  done_ = done_ || (now != nullptr && now->meet() == npc);
}

void Delve::Kill(uint32_t monster) {
  const dungeon::Stage* const now = stage();
  if (now != nullptr && now->kill() == monster && killed_ < now->count()) {
    done_ = ++killed_ == now->count();
  }
}

const CopyGround* Delve::Advance() {
  if (!std::exchange(done_, false)) {
    return nullptr;
  }
  ++cleared_;
  lit_ = 0;
  killed_ = 0;
  used_ = 0;
  if (cleared_ == land_.stages_size()) {
    for (const auto& [id, player] : scene_.players()) {
      scene_.Tell(id, Msg("All the doors in here are open now."),
                  protocol::CHANNEL_LAND);
    }
  }
  return &grounds_->at(static_cast<std::size_t>(cleared_));
}

std::vector<Delve::Woken> Delve::TakeWoken() {
  return std::exchange(woken_, {});
}

std::optional<Place> Delve::back() const {
  if (!staged()) {
    return std::nullopt;
  }
  const dungeon::Stage* const now = stage();
  const dungeon::Place& at =
      (now != nullptr ? *now : *land_.stages().rbegin()).back();
  return scene_.ground().tiles().front().InWorld({.x = at.x(), .z = at.z()});
}

std::optional<protocol::Dungeon> Delve::Shown() const {
  if (!staged()) {
    return std::nullopt;
  }
  protocol::Dungeon shown;
  shown.set_cleared(static_cast<uint32_t>(cleared_));
  shown.set_lit(lit_);
  shown.set_killed(killed_);
  shown.set_used(used_);
  shown.set_uses(uses_);
  return shown;
}

}  // namespace nanommo
