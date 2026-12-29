#include "client/platform/full_screen.h"

#include <optional>

#include "gtest/gtest.h"

namespace {

using nanommo::FullScreenSetting;

TEST(FullScreenSetting, AsksTheWindowOnceForAChange) {
  FullScreenSetting setting;
  bool wanted = true;
  EXPECT_EQ(setting.Follow(wanted, false, 0.0), true);
  EXPECT_EQ(setting.Follow(wanted, false, 0.5), std::nullopt);
  EXPECT_EQ(setting.Follow(wanted, true, 1.0), std::nullopt);
  EXPECT_TRUE(wanted);
  wanted = false;
  EXPECT_EQ(setting.Follow(wanted, true, 20.0), false);
  EXPECT_EQ(setting.Follow(wanted, false, 20.1), std::nullopt);
  EXPECT_FALSE(wanted);
}

TEST(FullScreenSetting, FollowsAWindowThatTheSystemChanged) {
  FullScreenSetting setting;
  bool wanted = false;
  EXPECT_EQ(setting.Follow(wanted, false, 0.0), std::nullopt);
  EXPECT_EQ(setting.Follow(wanted, true, 1.0), std::nullopt);
  EXPECT_TRUE(wanted);
  EXPECT_EQ(setting.Follow(wanted, true, 1.1), std::nullopt);
  EXPECT_EQ(setting.Follow(wanted, false, 9.0), std::nullopt);
  EXPECT_FALSE(wanted);
}

TEST(FullScreenSetting, GoesBackWhenTheSystemRefuses) {
  FullScreenSetting setting;
  bool wanted = true;
  EXPECT_EQ(setting.Follow(wanted, false, 5.0), true);
  EXPECT_EQ(setting.Follow(wanted, false, 7.0), std::nullopt);
  EXPECT_TRUE(wanted);
  EXPECT_EQ(setting.Follow(wanted, false, 8.5), std::nullopt);
  EXPECT_FALSE(wanted);
  wanted = true;
  EXPECT_EQ(setting.Follow(wanted, false, 9.0), true);
}

}  // namespace
