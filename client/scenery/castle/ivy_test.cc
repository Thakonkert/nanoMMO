#include "client/scenery/castle/ivy.h"

#include <cmath>
#include <cstddef>
#include <vector>

#include <raylib.h>
#include <raymath.h>
#include "gtest/gtest.h"

#include "client/scenery/castle/parts.h"
#include "common/content/castle.h"
#include "common/content/world.h"

namespace {

class CastleIvy : public testing::Test {
 protected:
  void SetUp() override {
    for (const nanommo::world::Land& land :
         nanommo::ReadWorld(NANOMMO_CONTENT)->lands()) {
      if (land.has_castle()) {
        castle_ = land.castle();
      }
    }
    ASSERT_GT(castle_.look().ivied(), 0.0f);
    patches_ = nanommo::CastleIvy(castle_);
    ASSERT_FALSE(patches_.empty());
  }

  template <typename Visit>
  void EachCorner(const Visit& visit) const {
    for (const nanommo::IvyPatch& patch : patches_) {
      for (const nanommo::Leaf& leaf : patch.leaves) {
        visit(leaf.face.a);
        visit(leaf.face.b);
        visit(leaf.face.c);
      }
    }
  }

  nanommo::castle::Castle castle_;
  std::vector<nanommo::IvyPatch> patches_;
};

TEST_F(CastleIvy, IsMadeOfTheLeavesOfATownsWall) {
  int leaves = 0;
  int all = 0;
  for (const nanommo::IvyPatch& patch : patches_) {
    for (const nanommo::Leaf& leaf : patch.leaves) {
      ++all;
      leaves += leaf.face.color.a == nanommo::kCreeping ? 1 : 0;
      EXPECT_NEAR(Vector3Length(leaf.normal), 1.0f, 0.01f);
    }
  }
  EXPECT_GT(leaves, 9 * all / 10);
  EXPECT_LT(all, 200000);
  RecordProperty("triangles", all);
}

TEST_F(CastleIvy, LeavesTheWindowsAndTheDoorsFree) {
  int openings = 0;
  for (const nanommo::CastleWall& wall : nanommo::PlanOf(castle_).walls) {
    if (wall.kind != nanommo::CastleWall::Kind::kWing) {
      continue;
    }
    const nanommo::WallFrame frame = nanommo::FaceOf(wall, true);
    for (const nanommo::CastleOpening& opening : wall.openings) {
      const nanommo::Gap gap = nanommo::GapOf(opening);
      const Vector3 middle = frame.At(gap.middle, 0.0f, 0.0f);
      ++openings;
      EachCorner([&](const Vector3& at) {
        const Vector3 off = Vector3Subtract(at, middle);
        const float out = Vector3DotProduct(off, frame.Out(gap.middle));
        const float along = Vector3DotProduct(off, frame.Along(gap.middle));
        if (out > -0.1f && out < 1.0f && at.y > gap.sill && at.y < gap.top) {
          EXPECT_GT(std::abs(along), gap.half);
        }
      });
    }
  }
  EXPECT_GT(openings, 50);
}

TEST_F(CastleIvy, GrowsTheSameEachTime) {
  const std::vector<nanommo::IvyPatch> again = nanommo::CastleIvy(castle_);
  ASSERT_EQ(again.size(), patches_.size());
  for (std::size_t k = 0; k < again.size(); ++k) {
    ASSERT_EQ(again[k].leaves.size(), patches_[k].leaves.size());
    EXPECT_EQ(again[k].leaves.back().face.a.y,
              patches_[k].leaves.back().face.a.y);
  }
}

TEST_F(CastleIvy, GrowsTheSameWhereverTheCastleStands) {
  for (const float x : {-1024.0f, 512.0f, 2048.0f}) {
    nanommo::castle::Castle moved = castle_;
    moved.set_x(castle_.x() + x);
    moved.set_z(castle_.z() - x);
    const std::vector<nanommo::IvyPatch> there = nanommo::CastleIvy(moved);
    ASSERT_EQ(there.size(), patches_.size()) << x;
    for (std::size_t k = 0; k < there.size(); ++k) {
      ASSERT_EQ(there[k].leaves.size(), patches_[k].leaves.size()) << x;
      const Vector3 home = patches_[k].leaves.front().face.a;
      const Vector3 at = there[k].leaves.front().face.a;
      EXPECT_NEAR(at.x, home.x + x, 0.001f);
      EXPECT_NEAR(at.z, home.z - x, 0.001f);
    }
  }
}

TEST_F(CastleIvy, IsLeftOutWithoutAShare) {
  castle_.mutable_look()->set_ivied(0.0f);
  EXPECT_TRUE(nanommo::CastleIvy(castle_).empty());
}

}  // namespace
