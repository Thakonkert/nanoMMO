#include "client/figures/flits.h"

#include <cmath>
#include <numbers>
#include <optional>
#include <vector>

#include <raylib.h>
#include "gtest/gtest.h"

#include "common/content/skills.h"

namespace {

using nanommo::Flit;
using nanommo::Perch;
using nanommo::Stature;

constexpr float kPi = std::numbers::pi_v<float>;
constexpr Vector3 kHome{0.0f, 0.0f, 0.0f};

nanommo::skills::Spot Spot(float around, float off, float up) {
  nanommo::skills::Spot spot;
  spot.set_around(around);
  spot.set_off(off);
  spot.set_up(up);
  return spot;
}

Stature Rat() {
  return {.at = {0.0f, 0.0f, 4.0f},
          .half_wide = 0.1f,
          .half_long = 0.2f,
          .height = 0.5f};
}

Stature Mammoth() {
  return {.at = {0.0f, 0.0f, 4.0f},
          .half_wide = 1.0f,
          .half_long = 2.0f,
          .height = 3.3f};
}

float OutFrom(const Stature& mark, const Flit& flit) {
  return std::hypot(flit.at.x - mark.at.x, flit.at.z - mark.at.z);
}

}  // namespace

TEST(Flits, StandFurtherOutAndHigherAtALargerMonster) {
  const nanommo::skills::Spot spot = Spot(90.0f, 1.0f, 0.7f);
  const Flit small = nanommo::FitSpot(spot, Rat(), kHome, nullptr);
  const Flit large = nanommo::FitSpot(spot, Mammoth(), kHome, nullptr);

  EXPECT_NEAR(OutFrom(Rat(), small), 1.1f, 0.01f);
  EXPECT_NEAR(OutFrom(Mammoth(), large), 2.0f, 0.01f);
  EXPECT_LT(small.at.y, 1.0f);
  EXPECT_GT(large.at.y, 2.5f);
}

TEST(Flits, DiveAtASmallMonsterAndStayLevelAtATallOne) {
  const nanommo::skills::Spot spot = Spot(90.0f, 1.0f, 0.5f);

  EXPECT_GT(nanommo::FitSpot(spot, Rat(), kHome, nullptr).pitch, 0.5f);
  EXPECT_LT(nanommo::FitSpot(spot, Mammoth(), kHome, nullptr).pitch, 0.5f);
}

TEST(Flits, KeepClearOfTheLengthOfABody) {
  const auto out = [](float around) {
    return OutFrom(Mammoth(), nanommo::FitSpot(Spot(around, 1.0f, 0.0f),
                                               Mammoth(), kHome, nullptr));
  };
  EXPECT_NEAR(out(180.0f), 3.0f, 0.01f);
  EXPECT_NEAR(out(90.0f), 2.0f, 0.01f);
}

TEST(Flits, FaceTheTargetFromAllSides) {
  for (const float around : {0.0f, 60.0f, 180.0f, -100.0f}) {
    const Flit flit =
        nanommo::FitSpot(Spot(around, 1.0f, 0.4f), Mammoth(), kHome, nullptr);
    const float toward = std::atan2(-flit.at.x, Mammoth().at.z - flit.at.z);
    EXPECT_NEAR(std::remainder(flit.yaw - toward, 2.0f * kPi), 0.0f, 0.01f)
        << around;
  }
}

TEST(Flits, HangOverTheMiddleOfATarget) {
  const Flit flit =
      nanommo::FitSpot(Spot(30.0f, 0.2f, 1.2f), Mammoth(), kHome, nullptr);

  EXPECT_NEAR(OutFrom(Mammoth(), flit), 0.2f, 0.01f);
  EXPECT_GT(flit.at.y, Mammoth().height);
}

TEST(Flits, FlashToTheirSpotsAndBackHome) {
  const std::vector<Perch> perches = {
      {.at = 0.2f, .place = {.at = {3.0f, 1.0f, 0.0f}, .spot = 1}},
      {.at = 0.5f, .home = true, .place = {.at = kHome, .spot = 2}}};
  const Flit home{.at = kHome};

  EXPECT_FALSE(nanommo::FlitAt(perches, home, 0.1f));
  const std::optional<Flit> arriving = nanommo::FlitAt(perches, home, 0.205f);
  ASSERT_TRUE(arriving.has_value());
  EXPECT_LT(arriving->at.x, 3.0f);
  const std::optional<Flit> there = nanommo::FlitAt(perches, home, 0.4f);
  ASSERT_TRUE(there.has_value());
  EXPECT_FLOAT_EQ(there->at.x, 3.0f);
  EXPECT_FALSE(nanommo::FlitAt(perches, home, 0.6f));
}
