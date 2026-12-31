#include "client/scenery/firework_shows.h"

#include <chrono>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <vector>

#include "gtest/gtest.h"

#include "client/scenery/fireworks.h"
#include "common/content/fireworks.h"
#include "common/terrain/terrain.h"

namespace nanommo {
namespace {

fireworks::Fireworks Content() {
  return *ParseFireworks(R"pb(
    fireworks {
      name: "ball"
      radius: 10
      climbs: 1
      layers { stars: 9 reach: 1 color: 0xFFFFFFFF lasts: 2 tail: 1 wide: 1 }
    }
    fireworks {
      name: "year"
      radius: 10
      climbs: 1
      layers { stars: 9 reach: 1 color: 0xFFFFFFFF lasts: 2 tail: 1 wide: 1 }
    }
    shows {
      land: "Meadows"
      first: 1231
      last: 106
      every: 60
      lasts: 20
      apart: 2
      volley: 2
      z: -100
      inner: 40
      outer: 60
      low: 30
      high: 40
      kinds: "ball"
      finale: [ "year", "ball", "ball" ]
    }
  )pb");
}

double On(int year, unsigned month, unsigned day) {
  return static_cast<double>(
      std::chrono::sys_seconds(
          std::chrono::sys_days(std::chrono::year(year) / month / day))
          .time_since_epoch()
          .count());
}

TEST(FireworkShows, HaveAVolleyAtATimeAndAFinale) {
  const fireworks::Show show = Content().shows(0);
  EXPECT_EQ(ShellsOf(show, 600.0, 600.1).size(), 2u);
  EXPECT_TRUE(ShellsOf(show, 600.1, 601.9).empty());
  EXPECT_EQ(ShellsOf(show, 601.9, 602.1).size(), 2u);
  const std::vector<ShowShell> finale = ShellsOf(show, 618.0, 618.1);
  ASSERT_EQ(finale.size(), 3u);
  EXPECT_EQ(finale[0].kind, "year");
  EXPECT_EQ(finale[0].at.z, -100.0f);
  EXPECT_EQ(finale[0].over, 40.0f);
  EXPECT_TRUE(ShellsOf(show, 618.1, 660.0).empty());
  EXPECT_EQ(ShellsOf(show, 600.0, 660.0).size(), 21u);
}

TEST(FireworkShows, LaunchTheSameShellsInStepsOfAnyLength) {
  const fireworks::Show show = Content().shows(0);
  const std::vector<ShowShell> whole = ShellsOf(show, 600.0, 618.0);
  std::vector<ShowShell> steps;
  for (int step = 0; step < 1125; ++step) {
    for (const ShowShell& shell :
         ShellsOf(show, 600.0 + 0.016 * step, 600.0 + 0.016 * (step + 1))) {
      steps.push_back(shell);
    }
  }
  ASSERT_EQ(steps.size(), whole.size());
  for (std::size_t i = 0; i < whole.size(); ++i) {
    EXPECT_EQ(steps[i].seed, whole[i].seed);
    EXPECT_EQ(steps[i].at.x, whole[i].at.x);
    const float away = std::hypot(whole[i].at.x, whole[i].at.z + 100.0f);
    EXPECT_GE(away, 39.9f);
    EXPECT_LE(away, 60.1f);
  }
}

TEST(FireworkShows, GoOverTheTurnOfTheYear) {
  const fireworks::Show show = Content().shows(0);
  EXPECT_FALSE(InSeason(show, On(2026, 12, 31) - 1.0));
  EXPECT_TRUE(InSeason(show, On(2026, 12, 31)));
  EXPECT_TRUE(InSeason(show, On(2027, 1, 6)));
  EXPECT_FALSE(InSeason(show, On(2027, 1, 7)));
}

TEST(FireworkShows, WaitForTheNightOverTheirLand) {
  const fireworks::Fireworks content = Content();
  const FireworkShows shows(content);
  const Terrain terrain;
  const double starts = On(2026, 12, 31);
  const auto launched = [&](std::string_view land, float darkness,
                            double from) {
    Fireworks sky(content);
    shows.Update(from, starts + 0.01,
                 {.land = land, .terrain = terrain, .darkness = darkness}, {},
                 sky);
    return !sky.empty();
  };
  EXPECT_TRUE(launched("Meadows", 1.0f, starts - 0.01));
  EXPECT_FALSE(launched("Meadows", 0.2f, starts - 0.01));
  EXPECT_FALSE(launched("Ashlands", 1.0f, starts - 0.01));
  EXPECT_FALSE(launched("Meadows", 1.0f, starts - 30.0));
}

}  // namespace
}  // namespace nanommo
