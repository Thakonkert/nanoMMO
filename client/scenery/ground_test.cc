#include "client/scenery/ground.h"

#include <raylib.h>
#include <raymath.h>
#include "gtest/gtest.h"

#include "client/scenery/atmosphere.h"
#include "common/content/world.h"
#include "common/terrain/terrain.h"

namespace {

constexpr Color kSand{214, 196, 140, 255};
constexpr Color kGrass{92, 146, 68, 255};
constexpr Color kRock{128, 120, 112, 255};
constexpr Color kSnow{238, 240, 245, 255};

nanommo::Look LookWith(const nanommo::Belts& belts) {
  nanommo::Look look{};
  look.sand = kSand;
  look.grass = kGrass;
  look.rock = kRock;
  look.snow = kSnow;
  look.belts = belts;
  return look;
}

float Apart(Color a, Color b) {
  return Vector3Distance({static_cast<float>(a.r), static_cast<float>(a.g),
                          static_cast<float>(a.b)},
                         {static_cast<float>(b.r), static_cast<float>(b.g),
                          static_cast<float>(b.b)});
}

class Ground : public testing::Test {
 protected:
  // A place inland, over the beach.
  void SetUp() override {
    while (at_.y < 2.0f && at_.x < 100.0f) {
      at_.x += 1.0f;
      at_.y = terrain_.Height(at_.x, at_.z);
    }
    ASSERT_GE(at_.y, 2.0f);
  }

  const nanommo::Terrain terrain_{
      1, nanommo::ShapeOf(*nanommo::ReadWorld(NANOMMO_CONTENT), 0)};
  Vector3 at_{};
  const nanommo::Look grassy_ = LookWith({.rock = 900.0f, .snow = 990.0f});
  const nanommo::Look snowy_ =
      LookWith({.rock = 900.0f, .snow = nanommo::Belts::kEverywhere});
};

TEST_F(Ground, GivesTheDustOfTheEarthUnderItsGrass) {
  const Color dust = nanommo::DustOn(terrain_, grassy_, at_);
  EXPECT_GE(dust.r, dust.g);
  EXPECT_GT(dust.r, nanommo::EarthOf(grassy_).r);
}

TEST_F(Ground, GivesBareGroundDustOfItsOwnColor) {
  constexpr Color kDune{180, 136, 94, 255};
  nanommo::Look dunes = grassy_;
  dunes.grass = kDune;
  const Color dust = nanommo::DustOn(terrain_, dunes, at_);
  EXPECT_LT(Apart(dust, kDune), Apart(dust, nanommo::EarthOf(dunes)));
  EXPECT_GT(dust.r, dust.b + 30);
}

TEST_F(Ground, GivesPaleDustAndStonesUnderSnow) {
  EXPECT_LT(Apart(nanommo::DustOn(terrain_, snowy_, at_), kSnow), 30.0f);
  EXPECT_GT(nanommo::StoneOn(terrain_, snowy_, at_, 0).r,
            nanommo::StoneOn(terrain_, grassy_, at_, 0).r + 30);
}

TEST_F(Ground, GivesStonesInTonesOfTheRock) {
  const Color first = nanommo::StoneOn(terrain_, grassy_, at_, 0);
  EXPECT_LT(Apart(first, kRock), Apart(first, kGrass));
  EXPECT_LT(nanommo::StoneOn(terrain_, grassy_, at_, 1).r, first.r);
  EXPECT_GT(nanommo::StoneOn(terrain_, grassy_, at_, 2).r, first.r);
  EXPECT_EQ(nanommo::StoneOn(terrain_, grassy_, at_, 4).r, first.r);
}

}  // namespace
