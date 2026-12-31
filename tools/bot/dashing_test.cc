#include "tools/bot/dashing.h"

#include <chrono>
#include <cmath>
#include <numbers>
#include <optional>
#include <random>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/world.h"
#include "common/terrain/lands.h"
#include "common/terrain/terrain.h"

namespace nanommo {
namespace {

using std::chrono::milliseconds;

constexpr milliseconds kTick{50};
constexpr float kEast = std::numbers::pi_v<float> / 2.0f;

std::vector<float> DashesOf(std::optional<Dashing::Run> run, float minutes,
                            unsigned seed = 1) {
  const Terrain field(1, IslandShape());
  std::mt19937 random(seed);
  Dashing dashing;
  Dashing::Clock::time_point now;
  std::vector<float> dashes;
  for (float seconds = 0.0f; seconds < 60.0f * minutes; seconds += 0.05f) {
    now += kTick;
    if (dashing.Update(field, {}, run, now, random)) {
      dashes.push_back(seconds);
    }
  }
  return dashes;
}

TEST(Dashing, ComesAtVariedTimesOnLongRunsAndMoreOftenInAFight) {
  const std::vector<float> runs = DashesOf(Dashing::Run{.left = 100.0f}, 20.0f);
  const std::vector<float> fights =
      DashesOf(Dashing::Run{.left = 100.0f, .fights = true}, 20.0f);
  EXPECT_NEAR(runs.size(), 89, 15);
  EXPECT_NEAR(fights.size(), 192, 25);
  for (std::size_t k = 1; k < fights.size(); ++k) {
    EXPECT_GT(fights[k] - fights[k - 1], 3.2f);
  }
}

TEST(Dashing, LeavesShortRunsAndWalksAlone) {
  EXPECT_TRUE(DashesOf(Dashing::Run{.left = 5.0f}, 5.0f).empty());
  EXPECT_TRUE(DashesOf(std::nullopt, 5.0f).empty());
}

TEST(Dashing, WaitsForARunInOneDirection) {
  const Terrain field(1, IslandShape());
  std::mt19937 random(1);
  Dashing dashing;
  Dashing::Clock::time_point now;
  float yaw = 0.0f;
  int dashes = 0;
  for (int tick = 0; tick < 2000; ++tick) {
    now += kTick;
    yaw += 0.35f;
    dashes += dashing.Update(field, {}, Dashing::Run{.yaw = yaw, .left = 50.0f},
                             now, random)
                  ? 1
                  : 0;
  }
  EXPECT_EQ(dashes, 0);
}

TEST(Dashing, NeedsOpenAndDryGround) {
  const auto content = ReadWorld(NANOMMO_CONTENT);
  ASSERT_TRUE(content.ok());
  const Terrain meadows(1 + Lands()[0].seed, ShapeOf(*content, 0));
  int open = 0;
  int closed = 0;
  for (float x = -80.0f; x <= 80.0f; x += 1.3f) {
    for (float z = -80.0f; z <= 80.0f; z += 1.3f) {
      const Position at{.x = x, .z = z};
      if (!meadows.Walkable(at) || meadows.Swims(at)) {
        continue;
      }
      if (!OpenForADash(meadows, at, kEast)) {
        ++closed;
        continue;
      }
      ++open;
      const Position end{.x = x + 6.2f, .z = z};
      EXPECT_TRUE(meadows.Walkable(end) && !meadows.Swims(end));
    }
  }
  EXPECT_GT(open, 1000);
  EXPECT_GT(closed, 1000);
}

TEST(Dashing, EscapesABlowOnceInACooldown) {
  const Terrain field(1, IslandShape());
  std::mt19937 random(1);
  int escapes = 0;
  for (int blow = 0; blow < 1000; ++blow) {
    Dashing dashing;
    const Dashing::Clock::time_point now{std::chrono::seconds(10)};
    if (dashing.Escapes(field, {}, 0.0f, now, random)) {
      ++escapes;
      EXPECT_FALSE(
          dashing.Escapes(field, {}, 0.0f, now + milliseconds(3000), random));
    }
  }
  EXPECT_NEAR(escapes, 600, 60);
}

}  // namespace
}  // namespace nanommo
