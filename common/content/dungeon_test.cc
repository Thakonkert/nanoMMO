#include "common/content/dungeon.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/world.h"
#include "common/terrain/ground.h"
#include "common/terrain/lands.h"
#include "common/terrain/paths.h"
#include "common/terrain/terrain.h"

namespace nanommo {
namespace {

const Content& Game() {
  static const auto* const content = new Content(*ReadContent(NANOMMO_CONTENT));
  return *content;
}

world::Land Crypt() { return LandOf(Game().world, LandNamed("Crypt")); }

template <typename Change>
std::string Refusal(Change change) {
  world::Land crypt = Crypt();
  change(crypt);
  return std::string(CheckStages(crypt).message());
}

bool Leads(const Terrain& land, Paths& paths, Place from, Place to) {
  const std::vector<Position> way =
      paths.Route(land, PositionOf(from), PositionOf(to));
  if (way.empty()) {
    return false;
  }
  const Position& last = way.back();
  return std::hypot(last.x.metres() - to.x, last.z.metres() - to.z) < 2.0f;
}

std::vector<Place> Beside(const dungeon::Device& device) {
  std::vector<Place> places;
  for (const auto& [x, z] :
       {std::pair{1.0f, 0.0f}, {-1.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, -1.0f}}) {
    places.push_back({.x = device.x() + 0.8f * kDeviceReach * x,
                      .z = device.z() + 0.8f * kDeviceReach * z});
  }
  return places;
}

TEST(Dungeon, OpensRoomByRoomOnTheWayToTheKing) {
  const world::Land crypt = Crypt();
  const Terrain shut(1 + Lands()[LandNamed("Crypt")].seed,
                     ShapeOf(Game().world, LandNamed("Crypt")));
  const Place gate = WayOut(LandNamed("Crypt")).place;
  std::vector<Place> goals;
  for (int k = 0; k < crypt.stages_size(); ++k) {
    const dungeon::Stage& stage = crypt.stages(k);
    std::vector<std::vector<Place>> places;
    for (const dungeon::Device& device : stage.devices()) {
      places.push_back(Beside(device));
    }
    for (const monsters::Spawn& spawn : Game().monsters.spawns) {
      if (spawn.land() == "Crypt" && spawn.kind() == stage.kill()) {
        places.push_back({{.x = spawn.x(), .z = spawn.z()}});
      }
    }
    if (places.empty()) {
      continue;
    }
    const Terrain open = shut.Opened(k);
    const Terrain before = shut.Opened(k - 1);
    Paths ways{WorldGround(open)};
    Paths ways_before{WorldGround(before)};
    for (const std::vector<Place>& by : places) {
      EXPECT_TRUE(std::ranges::any_of(
          by, [&](Place to) { return Leads(open, ways, gate, to); }))
          << stage.goal() << " at " << by.front().x << ", " << by.front().z;
      if (k != 3) {
        EXPECT_FALSE(std::ranges::any_of(
            by, [&](Place to) { return Leads(before, ways_before, gate, to); }))
            << stage.goal() << " at " << by.front().x << ", " << by.front().z;
      }
    }
    const Place back{.x = stage.back().x(), .z = stage.back().z()};
    EXPECT_TRUE(Leads(open, ways, gate, back)) << stage.goal();
  }
}

TEST(Dungeon, HasRoomForItsMonsters) {
  const Terrain land(1 + Lands()[LandNamed("Crypt")].seed,
                     ShapeOf(Game().world, LandNamed("Crypt")));
  for (const monsters::Spawn& spawn : Game().monsters.spawns) {
    if (spawn.land() == "Crypt") {
      EXPECT_TRUE(land.Walkable(PositionOf({.x = spawn.x(), .z = spawn.z()})))
          << "monster " << spawn.kind() << " at " << spawn.x() << ", "
          << spawn.z();
    }
  }
}

TEST(Dungeon, FindsTheClosestDeviceThatWaits) {
  dungeon::Stage stage;
  for (const float x : {0.0f, 2.0f, 9.0f}) {
    stage.add_devices()->set_x(x);
  }
  EXPECT_EQ(AllDevices(stage), 7u);
  EXPECT_EQ(DeviceBy(stage, 0, 0.5f, 0.0f), 1u);
  EXPECT_EQ(DeviceBy(stage, 1, 0.5f, 0.0f), 2u);
  EXPECT_EQ(DeviceBy(stage, 3, 0.5f, 0.0f), 0u);
}

TEST(Dungeon, RefusesStagesThatDontAddUp) {
  EXPECT_EQ(Refusal([](world::Land&) {}), "");
  EXPECT_EQ(
      Refusal([](world::Land& land) {
        land.mutable_stages()->DeleteSubrange(2, 3);
      }),
      "Crypt has a door at 0, -115.2 that opens after 4 stages, and it has 2");
  EXPECT_EQ(Refusal([](world::Land& land) { land.set_dungeon(false); }),
            "Crypt has stages, which take a dungeon with a castle");
  EXPECT_EQ(
      Refusal([](world::Land& land) { land.mutable_stages(0)->set_kill(3); }),
      "Crypt's stage 1 needs one of meet, kill and devices");
  EXPECT_EQ(
      Refusal([](world::Land& land) { land.mutable_stages(2)->clear_count(); }),
      "Crypt's stage 3 has a monster to kill without a count");
  EXPECT_EQ(Refusal([](world::Land& land) {
              land.mutable_stages(1)->mutable_devices(0)->set_x(50.0f);
              land.mutable_stages(1)->mutable_devices(0)->set_z(0.0f);
            }),
            "Crypt's stage 2 has a device at 50, 0, which is in no room");
  EXPECT_EQ(Refusal([](world::Land& land) {
              land.mutable_stages(3)->mutable_devices(0)->clear_size();
            }),
            "Crypt's stage 4 has a bell without a size");
}

}  // namespace
}  // namespace nanommo
