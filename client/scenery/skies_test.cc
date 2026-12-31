#include "client/scenery/skies.h"

#include <array>
#include <limits>

#include "gtest/gtest.h"

#include "client/scenery/atmosphere.h"
#include "common/protocol/nanommo.pb.h"
#include "common/terrain/tiles.h"

namespace {

constexpr int kMeadows = 0;
constexpr int kAshlands = 1;
constexpr std::array<nanommo::LandShare, 1> kInTheMeadows = {
    {{.land = kMeadows, .share = 1.0f}}};
constexpr float kFar = std::numeric_limits<float>::infinity();

nanommo::protocol::Sky Storm(float day) {
  nanommo::protocol::Sky sky;
  sky.set_day(day);
  sky.set_weather(nanommo::protocol::WEATHER_STORM);
  sky.set_strength(1.0f);
  sky.set_wind_x(3.0f);
  return sky;
}

}  // namespace

TEST(Skies, IsAtNoonBeforeTheServerSendsOne) {
  nanommo::Skies skies;

  skies.Update(kMeadows, kInTheMeadows, {}, 0.1f);

  EXPECT_FALSE(skies.falls());
  EXPECT_EQ(skies.shown().day(), 0.5f);
  EXPECT_EQ(skies.DarknessIn(kMeadows), 0.0f);
  EXPECT_EQ(skies.Air(0.0f, kFar).raining, 0.0f);
}

TEST(Skies, KeepsTheHourForTheSoundsWithDaysAndNightsOff) {
  nanommo::Skies skies;
  skies.Set(Storm(0.0f), {.day_night = false});

  skies.Update(kMeadows, kInTheMeadows, {}, 0.1f);

  EXPECT_EQ(skies.falling().day(), 0.0f);
  EXPECT_EQ(skies.shown().day(), 0.5f);
  EXPECT_EQ(skies.DarknessIn(kMeadows), 0.0f);
}

TEST(Skies, RainsAndBlowsInAStorm) {
  nanommo::Skies skies;
  skies.Set(Storm(0.0f), {});

  skies.Update(kMeadows, kInTheMeadows, {}, 0.1f);

  EXPECT_TRUE(skies.falls());
  EXPECT_EQ(skies.wind().x, 3.0f);
  EXPECT_EQ(skies.DarknessIn(kMeadows), 1.0f);
  EXPECT_EQ(skies.Air(0.5f, kFar).raining, 1.0f);
  EXPECT_EQ(skies.Air(0.5f, kFar).wetness, 0.5f);
}

TEST(Skies, ClearsUpWhereTwoLandsMeet) {
  constexpr std::array<nanommo::LandShare, 2> kAtTheSeam = {
      {{.land = kMeadows, .share = 0.5f}, {.land = kAshlands, .share = 0.5f}}};
  nanommo::Skies skies;
  skies.Set(Storm(0.5f), {});

  skies.Update(kMeadows, kAtTheSeam, {}, 0.1f);

  EXPECT_EQ(skies.falling().strength(), 0.0f);
  EXPECT_EQ(skies.Air(0.5f, kFar).raining, 0.0f);
}
