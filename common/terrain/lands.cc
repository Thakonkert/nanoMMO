#include "common/terrain/lands.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "absl/base/no_destructor.h"
#include "absl/strings/str_cat.h"

#include "common/terrain/coordinate.h"

namespace nanommo {

namespace {

std::atomic<bool>& Together() {
  static std::atomic<bool> together = false;
  return together;
}

// Written once while the content loads, before other threads start.
LandTable& Stored(bool joined) {
  static absl::NoDestructor<std::array<LandTable, 2>> tables;
  return (*tables)[joined ? 1 : 0];
}

}  // namespace

const std::vector<Land>& Lands() { return Stored(Together()).lands; }

const std::vector<Gate>& Gates() { return Stored(Together()).gates; }

void SetLands(LandTable apart, LandTable joined) {
  Stored(false) = std::move(apart);
  Stored(true) = std::move(joined);
}

void JoinLands(bool joined) { Together() = joined; }

bool LandsAreJoined() { return Together(); }

Position InWorld(int land, Position local) {
  const Place& middle = Lands()[land].middle;
  local.x += middle.x;
  local.z += middle.z;
  return local;
}

Position InLand(int land, Position at) {
  const Place& middle = Lands()[land].middle;
  at.x -= middle.x;
  at.z -= middle.z;
  return at;
}

int BattleLand() {
  const std::vector<Land>& lands = Lands();
  for (std::size_t land = 0; land < lands.size(); ++land) {
    if (lands[land].battle) {
      return static_cast<int>(land);
    }
  }
  return -1;
}

int LandNamed(std::string_view name) {
  const std::vector<Land>& lands = Lands();
  for (std::size_t i = 0; i < lands.size(); ++i) {
    if (lands[i].name == name) {
      return static_cast<int>(i);
    }
  }
  return 0;
}

bool IsLand(std::string_view name) {
  return std::ranges::any_of(
      Lands(), [name](const Land& land) { return land.name == name; });
}

const Gate* GateBetween(int land, int to) {
  const auto gate =
      std::ranges::find_if(Gates(), [land, to](const Gate& other) {
        return other.land == land && other.to == to;
      });
  return gate != Gates().end() ? &*gate : nullptr;
}

const Gate* GateInReach(int land, float x, float z, float reach) {
  const Gate* closest = nullptr;
  for (const Gate& gate : Gates()) {
    const float away = std::hypot(x - gate.place.x, z - gate.place.z);
    if (gate.land == land && away <= reach) {
      reach = away;
      closest = &gate;
    }
  }
  return closest;
}

const Gate& Twin(const Gate& gate) {
  // The content checks guarantee a twin.
  return *GateBetween(gate.to, gate.land);
}

std::string ReachedFlag(const Land& land) {
  return absl::StrCat("reached_", land.name);
}

bool Opens(const Gate& gate, const std::set<std::string>& flags) {
  const Land& to = Lands()[gate.to];
  return !Lands()[gate.land].joined || !to.joined ||
         flags.contains(ReachedFlag(to));
}

const Gate& WayOut(int dungeon) {
  return *std::ranges::find(Gates(), dungeon, &Gate::land);
}

float ArrivalYaw(const Gate& gate, float yaw) {
  return Twin(gate).facing.value_or(yaw);
}

Place Arrival(const Gate& gate, float yaw) {
  const Place& twin = Twin(gate).place;
  const float way = ArrivalYaw(gate, yaw);
  return {.x = twin.x + kArrival * std::sin(way),
          .z = twin.z + kArrival * std::cos(way)};
}

}  // namespace nanommo
