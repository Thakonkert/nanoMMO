#include "common/content/dungeon.h"

#include <algorithm>
#include <cstdint>

#include "absl/strings/str_cat.h"

#include "common/content/castle.h"
#include "common/content/castle.pb.h"

namespace nanommo {

namespace {

// Meters. Of a bell's height, half the width of the frame that it hangs in.
constexpr float kFrameHalf = 0.6f;
constexpr float kPosts = 0.25f;
constexpr float kFrameTall = 2.6f;

bool InARoom(const castle::Castle& castle, float x, float z) {
  return std::ranges::any_of(castle.wings(), [&](const castle::Wing& wing) {
    const castle::Rect& in = wing.in();
    return x > in.x0() + wing.wall() && x < in.x1() - wing.wall() &&
           z > in.z0() + wing.wall() && z < in.z1() - wing.wall();
  });
}

}  // namespace

uint32_t AllDevices(const dungeon::Stage& stage) {
  const int count = stage.devices_size();
  return count >= kMostDevices ? ~0u : (1u << count) - 1u;
}

uint32_t DeviceBy(const dungeon::Stage& stage, uint32_t lit, float x, float z) {
  uint32_t nearest = 0;
  float least = kDeviceReach * kDeviceReach;
  for (int k = 0; k < stage.devices_size(); ++k) {
    const float dx = stage.devices(k).x() - x;
    const float dz = stage.devices(k).z() - z;
    if (const float away = dx * dx + dz * dz;
        (lit >> k & 1u) == 0 && away <= least) {
      least = away;
      nearest = static_cast<uint32_t>(k) + 1;
    }
  }
  return nearest;
}

void BlockDevices(const world::Land& land, StoreyPlan& plan) {
  const castle::Castle& castle = land.castle();
  const float floor = FloorOf(castle, 0);
  for (const dungeon::Stage& stage : land.stages()) {
    for (const dungeon::Device& device : stage.devices()) {
      const bool bell = device.kind() == dungeon::Device::BELL;
      plan.solids.push_back({.round = true,
                             .x = device.x(),
                             .z = device.z(),
                             .outer = bell ? kFrameHalf * device.size() + kPosts
                                           : kBrazierAcross / 2.0f,
                             .low = floor,
                             .high = floor + (bell ? kFrameTall : kBrazierTall),
                             .whole = true,
                             .open = true,
                             .carries = false});
    }
  }
}

absl::Status CheckStages(const world::Land& land) {
  const castle::Castle& castle = land.castle();
  for (const castle::Door& door : castle.doors()) {
    if (door.after() > static_cast<uint32_t>(land.stages_size())) {
      return absl::InvalidArgumentError(
          absl::StrCat(land.name(), " has a door at ", door.x(), ", ", door.z(),
                       " that opens after ", door.after(),
                       " stages, and it has ", land.stages_size()));
    }
  }
  if (land.stages().empty()) {
    return absl::OkStatus();
  }
  if (!land.dungeon() || !land.has_castle()) {
    return absl::InvalidArgumentError(absl::StrCat(
        land.name(), " has stages, which take a dungeon with a castle"));
  }
  for (int k = 0; k < land.stages_size(); ++k) {
    const dungeon::Stage& stage = land.stages(k);
    const auto wrong = [&](const auto&... parts) {
      return absl::InvalidArgumentError(
          absl::StrCat(land.name(), "'s stage ", k + 1, " ", parts...));
    };
    if (stage.goal().empty()) {
      return wrong("has no goal");
    }
    if ((stage.meet() != 0) + (stage.kill() != 0) + !stage.devices().empty() !=
        1) {
      return wrong("needs one of meet, kill and devices");
    }
    if (stage.kill() != 0 && stage.count() == 0) {
      return wrong("has a monster to kill without a count");
    }
    if (stage.devices_size() > kMostDevices) {
      return wrong("has ", stage.devices_size(), " devices, where ",
                   kMostDevices, " is the most");
    }
    if (stage.per_player() < 0.0f) {
      return wrong("has a per_player below zero");
    }
    if (!InARoom(castle, stage.back().x(), stage.back().z())) {
      return wrong("brings the dead back to ", stage.back().x(), ", ",
                   stage.back().z(), ", which is in no room");
    }
    for (const dungeon::Device& device : stage.devices()) {
      if (!InARoom(castle, device.x(), device.z())) {
        return wrong("has a device at ", device.x(), ", ", device.z(),
                     ", which is in no room");
      }
      if (device.kind() == dungeon::Device::BELL && device.size() <= 0.0f) {
        return wrong("has a bell without a size");
      }
    }
  }
  return absl::OkStatus();
}

}  // namespace nanommo
