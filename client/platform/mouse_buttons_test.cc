#include "client/platform/mouse_buttons.h"

#include <vector>

#include "gtest/gtest.h"

namespace {

using nanommo::MouseButtons;
using Changes = std::vector<MouseButtons::Change>;

constexpr MouseButtons::Change kPress{.button = 0, .action = 1};
constexpr MouseButtons::Change kRelease{.button = 0, .action = 0};
constexpr MouseButtons::Change kRightPress{.button = 1, .action = 1};

TEST(MouseButtons, HoldsTheReleaseOfATapBackForAFrame) {
  MouseButtons buttons;
  buttons.Take(kPress);
  buttons.Take(kRelease);
  EXPECT_EQ(buttons.Next(), Changes{kPress});
  EXPECT_EQ(buttons.Next(), Changes{kRelease});
  EXPECT_EQ(buttons.Next(), Changes{});
}

TEST(MouseButtons, PassesAClickOnAsItComes) {
  MouseButtons buttons;
  buttons.Take(kPress);
  EXPECT_EQ(buttons.Next(), Changes{kPress});
  EXPECT_EQ(buttons.Next(), Changes{});
  buttons.Take(kRelease);
  EXPECT_EQ(buttons.Next(), Changes{kRelease});
}

TEST(MouseButtons, KeepsTheOrderOfADoubleTapAndOfTwoButtons) {
  MouseButtons buttons;
  buttons.Take(kPress);
  buttons.Take(kRelease);
  buttons.Take(kPress);
  buttons.Take(kRelease);
  EXPECT_EQ(buttons.Next(), Changes{kPress});
  EXPECT_EQ(buttons.Next(), Changes{kRelease});
  EXPECT_EQ(buttons.Next(), Changes{kPress});
  EXPECT_EQ(buttons.Next(), Changes{kRelease});
  buttons.Take(kPress);
  buttons.Take(kRightPress);
  EXPECT_EQ(buttons.Next(), (Changes{kPress, kRightPress}));
}

}  // namespace
