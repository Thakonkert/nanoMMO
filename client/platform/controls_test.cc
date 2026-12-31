#include "client/platform/controls.h"

#include <array>

#include "gtest/gtest.h"

#include "client/platform/double_tap.h"

namespace {

using nanommo::ControlSettings;
using nanommo::StayingKeys;
using Walk = std::array<bool, nanommo::DoubleTap::kKeys>;

constexpr Walk kNone{};
constexpr Walk kAhead{true};
constexpr Walk kLeft{false, false, true};

TEST(StayingKeys, FollowTheKeysUnlessThePlayerWantsThemToStay) {
  StayingKeys keys;
  keys.Update(kAhead, true, {});
  EXPECT_TRUE(keys.runs());
  EXPECT_FALSE(keys.walks());
  keys.Update(kNone, false, {});
  EXPECT_FALSE(keys.runs());
}

TEST(StayingKeys, RunFromOnePressToTheNext) {
  const ControlSettings stays{.run_stays = true};
  StayingKeys keys;
  for (const bool runs : {true, false, true}) {
    keys.Update(kNone, true, stays);
    EXPECT_EQ(keys.runs(), runs);
    keys.Update(kNone, true, stays);
    EXPECT_EQ(keys.runs(), runs);
    keys.Update(kNone, false, stays);
    EXPECT_EQ(keys.runs(), runs);
  }
  keys.Update(kNone, false, {});
  EXPECT_FALSE(keys.runs());
}

TEST(StayingKeys, WalkUntilAnotherKeyThatWalks) {
  const ControlSettings stays{.walk_stays = true};
  for (const Walk& stops : {kAhead, kLeft}) {
    StayingKeys keys;
    keys.Update(kAhead, false, stays);
    keys.Update(kNone, false, stays);
    EXPECT_TRUE(keys.walks());
    keys.Update(stops, false, stays);
    EXPECT_FALSE(keys.walks());
    keys.Update(kNone, false, stays);
    EXPECT_FALSE(keys.walks());
  }
}

TEST(StayingKeys, StopWalkingWhenTold) {
  const ControlSettings stays{.walk_stays = true};
  StayingKeys keys;
  keys.Update(kAhead, false, stays);
  keys.Halt();
  keys.Update(kAhead, false, stays);
  EXPECT_FALSE(keys.walks());
}

}  // namespace
