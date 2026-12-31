#include "client/scenery/castle/forts.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/scenery/buildings.h"
#include "client/scenery/castle/masonry.h"
#include "common/content/campus.h"
#include "common/content/world.h"
#include "common/terrain/fort.h"

namespace {

using nanommo::Fort;
using nanommo::Mover;

class FortsTest : public testing::Test {
 protected:
  void SetUp() override {
    for (const auto& court : land_.canyons().courts()) {
      if (court.has_fort()) {
        forts_.push_back(nanommo::FortOf(court));
      }
    }
    ASSERT_EQ(forts_.size(), 3u);
  }

  const nanommo::world::World world_ = *nanommo::ReadWorld(NANOMMO_CONTENT);
  const nanommo::world::Land land_ =
      nanommo::LandOf(world_, nanommo::BattleLandOf(world_));
  const float floor_ = land_.canyons().floor();
  std::vector<Fort> forts_;
};

float LevelAt(const Fort& fort, float along) {
  return along < fort.edge() ? fort.rise : 0.0f;
}

TEST_F(FortsTest, BuildsNothingWherePlayersWalk) {
  constexpr float kReach = 0.55f;
  constexpr float kHead = 2.2f;
  constexpr float kRider = 3.3f;
  int walls = 0;
  for (const auto& part : nanommo::FortsOf(land_.canyons()).parts) {
    const nanommo::Masonry& stones = part.works.main;
    for (int k = 0; k < stones.corners(); ++k) {
      const Vector3 at = stones.At(k);
      for (const Fort& fort : forts_) {
        const auto [aside, along] = fort.yard.From({.x = at.x, .z = at.z});
        const float wide = std::abs(aside);
        const float up = at.y - floor_;
        const bool in_gate = wide < fort.gate / 2.0f - kReach &&
                             along > fort.yard.half_deep &&
                             along < fort.yard.half_deep + fort.thick;
        if (in_gate) {
          ASSERT_TRUE(up < 0.1f || up > kRider) << aside << ", " << up;
        }
        const float over = up - LevelAt(fort, along);
        walls +=
            over > 0.3f && over < kHead &&
                    std::abs(fort.yard.Away({.x = at.x, .z = at.z})) < kReach
                ? 1
                : 0;
        const auto [post_aside, post_along] = fort.Post(1.0f);
        const bool at_post = std::hypot(wide - post_aside, along - post_along) <
                             2.0f * Fort::kPost;
        const bool at_stairs =
            along > fort.edge() - kReach && along < fort.foot();
        const bool at_tower =
            along > fort.front() - fort.tower / 2.0f - kReach &&
            std::abs(wide - fort.beside()) < fort.tower / 2.0f + kReach;
        if (fort.yard.Away({.x = at.x, .z = at.z}) < -kReach && !at_post &&
            !at_stairs && !at_tower) {
          ASSERT_FALSE(over > 0.3f && over < kHead)
              << aside << ", " << along << ", " << up;
        }
      }
    }
  }
  EXPECT_GT(walls, 3000);
}

TEST_F(FortsTest, LaysItsStepsOnTheSlopeThatPlayersWalkOn) {
  std::vector<int> steps(forts_.size());
  for (const auto& part : nanommo::FortsOf(land_.canyons()).parts) {
    const nanommo::Masonry& stones = part.works.main;
    for (int k = 0; k < stones.corners(); ++k) {
      const Vector3 at = stones.At(k);
      for (std::size_t nth = 0; nth < forts_.size(); ++nth) {
        const Fort& fort = forts_[nth];
        const auto [aside, along] = fort.yard.From({.x = at.x, .z = at.z});
        if (std::abs(aside) > fort.stairs / 2.0f - 0.1f ||
            along < fort.edge() + 0.1f || along > fort.foot() ||
            stones.NormalAt(k).y < 0.9f) {
          continue;
        }
        const float slope = fort.rise * (fort.foot() - along) / fort.run;
        EXPECT_NEAR(at.y - floor_, slope, 0.14f);
        ++steps[nth];
      }
    }
  }
  EXPECT_GT(std::ranges::min(steps), 200);
}

TEST_F(FortsTest, MeasuresHowFarItsMasonryIs) {
  for (const Fort& fort : forts_) {
    const auto from = [&fort](float aside, float along) {
      return nanommo::FromMasonry(fort, fort.yard.At(aside, along));
    };
    const float front = fort.yard.half_deep + fort.thick;
    EXPECT_LT(from(0.0f, 0.0f), 0.0f);
    EXPECT_LT(from(fort.beside(), front), 0.0f);
    EXPECT_NEAR(from(0.0f, front + 3.0f), 3.0f, 0.01f);
    EXPECT_GT(from(0.0f, -fort.yard.half_deep - 5.0f), 3.0f);
    EXPECT_LT(from(0.0f, -fort.yard.half_deep - 5.0f), 5.0f);
  }
}

TEST_F(FortsTest, HangsTheColorsOfEachFaction) {
  const std::vector<Mover> flags = nanommo::FortFlags(land_.canyons());
  for (const auto& court : land_.canyons().courts()) {
    if (!court.has_fort()) {
      continue;
    }
    const Fort fort = nanommo::FortOf(court);
    int hung = 0;
    int poles = 0;
    for (const Mover& flag : flags) {
      const auto [aside, along] =
          fort.yard.From({.x = flag.at.x, .z = flag.at.z});
      if (std::abs(aside) > 30.0f || std::abs(along) > 30.0f) {
        continue;
      }
      EXPECT_EQ(ColorToInt(flag.cloth), ColorToInt(GetColor(court.cloth())));
      if (flag.kind == Mover::Kind::kHung) {
        ++hung;
        EXPECT_EQ(flag.emblem, court.emblem());
        EXPECT_GT(flag.at.y - flag.drop - floor_, LevelAt(fort, along) + 0.9f);
      } else {
        ++poles;
        EXPECT_GT(flag.at.y - floor_, fort.tower_tall);
      }
    }
    EXPECT_EQ(poles, 2);
    EXPECT_GE(hung, 12);
  }
}

}  // namespace
