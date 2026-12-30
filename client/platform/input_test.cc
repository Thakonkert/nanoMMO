#include "client/platform/input.h"

#include <raylib.h>
#include "gtest/gtest.h"

namespace {

enum Key { kAhead, kBack, kLeft, kRight };

TEST(Input, WalksBackTowardTheCameraWithoutARun) {
  const Vector3 ahead = nanommo::MovementOf(kAhead);
  const Vector3 back = nanommo::MovementOf(kBack);
  const Vector3 left = nanommo::MovementOf(kLeft);
  const Vector3 right = nanommo::MovementOf(kRight);
  for (const bool was : {false, true}) {
    EXPECT_TRUE(nanommo::WalksBack(back, false, was));
    EXPECT_FALSE(nanommo::WalksBack(back, true, was));
    for (const Vector3 way : {Vector3{}, ahead, left, right}) {
      EXPECT_FALSE(nanommo::WalksBack(way, false, was));
    }
    for (const Vector3 side : {left, right}) {
      EXPECT_TRUE(nanommo::WalksBack({side.x + back.x, 0.0f, side.z + back.z},
                                     false, was));
      EXPECT_FALSE(nanommo::WalksBack(
          {side.x + ahead.x, 0.0f, side.z + ahead.z}, false, was));
    }
  }
}

TEST(Input, KeepsWalkingBackABitPastTheDiagonal) {
  const Vector3 past{0.6f, 0.0f, 0.5f};
  EXPECT_FALSE(nanommo::WalksBack(past, false, false));
  EXPECT_TRUE(nanommo::WalksBack(past, false, true));
  EXPECT_FALSE(nanommo::WalksBack({0.6f, 0.0f, 0.3f}, false, true));
}

}  // namespace

TEST(Press, IsAClickWhenItEndsWhereItBegan) {
  nanommo::Press press;
  EXPECT_FALSE(press.Update({100.0f, 100.0f}, false));
  press.Start({100.0f, 100.0f});
  EXPECT_FALSE(press.Update({103.0f, 100.0f}, true));
  EXPECT_FALSE(press.dragging());
  EXPECT_TRUE(press.Update({103.0f, 102.0f}, false));
  EXPECT_FALSE(press.Update({103.0f, 102.0f}, false));
}

TEST(Press, StaysADragOnTheWayBack) {
  nanommo::Press press;
  press.Start({100.0f, 100.0f});
  EXPECT_FALSE(press.Update({140.0f, 100.0f}, true));
  EXPECT_TRUE(press.dragging());
  EXPECT_FALSE(press.Update({100.0f, 100.0f}, true));
  EXPECT_TRUE(press.dragging());
  EXPECT_FALSE(press.Update({100.0f, 100.0f}, false));
  EXPECT_FALSE(press.dragging());
  press.Start({100.0f, 100.0f});
  EXPECT_FALSE(press.dragging());
}
