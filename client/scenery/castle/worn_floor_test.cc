#include "client/scenery/castle/worn_floor.h"

#include <cmath>
#include <set>
#include <utility>

#include <gtest/gtest.h>
#include <raylib.h>

#include "client/scenery/castle/parts.h"
#include "common/content/castle.pb.h"

namespace {

using nanommo::FlagsGone;

class CryptFloor : public testing::Test {
 protected:
  static constexpr Rectangle kRoom = {-6.0f, -20.0f, 12.0f, 26.0f};
  static constexpr float kHeight = 3.0f;

  CryptFloor() {
    nanommo::AddWornFloor(
        works_, nanommo::Quarry(nanommo::castle::Look()),
        {.room = kRoom,
         .height = kHeight,
         .open =
             [](float x, float z) {
               return x > -6.0f && x < 6.0f && z > -20.0f && z < 6.0f &&
                      !(x > 2.0f && z < -10.0f);
             },
         .carpet = [](float x,
                      float z) { return std::abs(x) < 1.0f && z > -4.0f; }},
        7);
  }

  nanommo::Works works_;
};

TEST_F(CryptFloor, KeepsItsStonesByTheFeetOfWalkers) {
  ASSERT_GT(works_.fine.corners(), 3000);
  for (int k = 0; k < works_.fine.corners(); ++k) {
    const Vector3 at = works_.fine.At(k);
    ASSERT_GT(at.y, kHeight - 0.16f);
    ASSERT_LT(at.y, kHeight + 0.09f);
    ASSERT_GT(at.x, kRoom.x - 1.2f);
    ASSERT_LT(at.x, kRoom.x + kRoom.width + 1.2f);
  }
}

TEST_F(CryptFloor, LeavesOutTheFlagsUnderAWall) {
  for (int k = 0; k < works_.fine.corners(); ++k) {
    const Vector3 at = works_.fine.At(k);
    ASSERT_FALSE(at.x > 3.3f && at.z < -11.3f) << at.x << " " << at.z;
  }
}

TEST_F(CryptFloor, StaysUnderACarpet) {
  for (int k = 0; k < works_.fine.corners(); ++k) {
    const Vector3 at = works_.fine.At(k);
    if (std::abs(at.x) < 0.9f && at.z > -3.9f) {
      ASSERT_LT(at.y, kHeight);
    }
  }
}

TEST_F(CryptFloor, HasFlagsWhereTheyAreNotGone) {
  std::set<std::pair<int, int>> covered;
  for (int k = 0; k < works_.fine.corners(); ++k) {
    const Vector3 at = works_.fine.At(k);
    covered.emplace(static_cast<int>(std::floor(at.x)),
                    static_cast<int>(std::floor(at.z)));
  }
  int gone = 0;
  for (int x = -5; x < 5; ++x) {
    for (int z = -8; z < 5; ++z) {
      EXPECT_TRUE(covered.contains({x, z})) << x << " " << z;
      gone += FlagsGone(static_cast<float>(x), static_cast<float>(z), 0.5f);
    }
  }
  EXPECT_LT(gone, 60);
}

TEST(FlagsGone, IsMoreOftenSoAlongTheWalls) {
  int along = 0;
  int within = 0;
  for (int k = 0; k < 4000; ++k) {
    const float x = 0.7f * static_cast<float>(k % 63);
    const float z = 0.7f * static_cast<float>(k / 63);
    along += FlagsGone(x, z, 0.3f);
    within += FlagsGone(x, z, 4.0f);
  }
  EXPECT_GT(along, 2 * within);
  EXPECT_GT(along, 40);
  EXPECT_LT(along, 1400);
}

}  // namespace
