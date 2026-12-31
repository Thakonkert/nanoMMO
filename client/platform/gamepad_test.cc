#include "client/platform/gamepad.h"

#include <cstddef>
#include <initializer_list>
#include <optional>
#include <set>
#include <utility>

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/platform/key_table.h"

namespace {

using nanommo::Action;
using nanommo::Gamepad;
using nanommo::PadButton;
using nanommo::PadState;

constexpr Gamepad::Place kWorld;
constexpr Gamepad::Place kWindow{.window = true};
constexpr Gamepad::Place kFocus{.window = true, .focus = true};
constexpr Gamepad::Place kMenu{.window = true, .focus = true, .menu = true};

PadState Down(std::initializer_list<int> buttons) {
  PadState state;
  for (const int button : buttons) {
    state.down.set(static_cast<std::size_t>(button));
  }
  return state;
}

PadState Sticks(Vector2 left, Vector2 right) {
  return {.left = left, .right = right};
}

TEST(Gamepad, PressesOnceAndHoldsUntilTheRelease) {
  Gamepad pad;
  pad.Update(Down({GAMEPAD_BUTTON_RIGHT_FACE_DOWN}), kWorld);
  EXPECT_TRUE(pad.Pressed(Action::kJump));
  EXPECT_TRUE(pad.Held(Action::kJump));
  pad.Update(Down({GAMEPAD_BUTTON_RIGHT_FACE_DOWN}), kWorld);
  EXPECT_FALSE(pad.Pressed(Action::kJump));
  EXPECT_TRUE(pad.Held(Action::kJump));
  pad.Update(PadState{}, kWorld);
  EXPECT_FALSE(pad.Held(Action::kJump));
}

TEST(Gamepad, ReachesAllTenSlots) {
  std::set<std::pair<int, bool>> buttons;
  for (int slot = 0; slot < 10; ++slot) {
    const std::optional<PadButton> at =
        nanommo::PadButtonOf(nanommo::SlotAction(slot));
    ASSERT_TRUE(at.has_value()) << slot;
    buttons.emplace(at->button, at->left_trigger);
    Gamepad pad;
    PadState state = Down({at->button});
    state.down.set(GAMEPAD_BUTTON_LEFT_TRIGGER_2, at->left_trigger);
    pad.Update(state, kWorld);
    for (int other = 0; other < 10; ++other) {
      EXPECT_EQ(pad.Pressed(nanommo::SlotAction(other)), other == slot);
    }
  }
  EXPECT_EQ(buttons.size(), 10U);
}

TEST(Gamepad, KeepsTheSlotAsTheTriggerGoesUp) {
  Gamepad pad;
  pad.Update(Down({GAMEPAD_BUTTON_LEFT_TRIGGER_2}), kWorld);
  pad.Update(
      Down({GAMEPAD_BUTTON_LEFT_TRIGGER_2, GAMEPAD_BUTTON_RIGHT_TRIGGER_2}),
      kWorld);
  EXPECT_TRUE(pad.Held(Action::kSlot7));
  pad.Update(Down({GAMEPAD_BUTTON_RIGHT_TRIGGER_2}), kWorld);
  EXPECT_TRUE(pad.Held(Action::kSlot7));
  EXPECT_FALSE(pad.Held(Action::kSlot1));
}

TEST(Gamepad, GoesIntoAWindowWithItsFirstPress) {
  Gamepad pad;
  pad.Update(Down({GAMEPAD_BUTTON_LEFT_FACE_DOWN}), kWindow);
  EXPECT_TRUE(pad.KeyPressed(KEY_TAB));
  EXPECT_FALSE(pad.Pressed(Action::kSlot5));
  pad.Update(Down({GAMEPAD_BUTTON_LEFT_FACE_DOWN}), kFocus);
  EXPECT_TRUE(pad.KeyDown(KEY_TAB));
  EXPECT_FALSE(pad.KeyDown(KEY_DOWN));
  pad.Update(PadState{}, kFocus);
  pad.Update(Down({GAMEPAD_BUTTON_LEFT_FACE_DOWN}), kFocus);
  EXPECT_TRUE(pad.KeyPressed(KEY_DOWN));
}

TEST(Gamepad, DoesNotJumpWithThePressThatClosedAWindow) {
  Gamepad pad;
  pad.Update(Down({GAMEPAD_BUTTON_RIGHT_FACE_DOWN}), kFocus);
  EXPECT_TRUE(pad.KeyPressed(KEY_ENTER));
  pad.Update(Down({GAMEPAD_BUTTON_RIGHT_FACE_DOWN}), kWorld);
  EXPECT_FALSE(pad.Held(Action::kJump));
  EXPECT_TRUE(pad.KeyDown(KEY_ENTER));
}

TEST(Gamepad, TurnsThePagesOfTheMenuAlone) {
  Gamepad menu;
  menu.Update(Down({GAMEPAD_BUTTON_LEFT_TRIGGER_1}), kMenu);
  EXPECT_TRUE(menu.KeyPressed(KEY_PAGE_UP));
  EXPECT_FALSE(menu.Pressed(Action::kNextTarget));
  Gamepad window;
  window.Update(Down({GAMEPAD_BUTTON_LEFT_TRIGGER_1}), kFocus);
  EXPECT_FALSE(window.KeyPressed(KEY_PAGE_UP));
  EXPECT_TRUE(window.Pressed(Action::kNextTarget));
}

TEST(Gamepad, ClosesAWindowWithBAndDashesInTheWorld) {
  Gamepad pad;
  pad.Update(Down({GAMEPAD_BUTTON_RIGHT_FACE_RIGHT}), kWindow);
  EXPECT_TRUE(pad.KeyPressed(KEY_ESCAPE));
  pad.Update(PadState{}, kWorld);
  pad.Update(Down({GAMEPAD_BUTTON_RIGHT_FACE_RIGHT}), kWorld);
  EXPECT_FALSE(pad.KeyDown(KEY_ESCAPE));
  EXPECT_TRUE(pad.Pressed(Action::kDash));
  pad.Update(Down({GAMEPAD_BUTTON_MIDDLE_RIGHT}), kWorld);
  EXPECT_TRUE(pad.KeyPressed(KEY_ESCAPE));
}

TEST(Gamepad, WalksPastTheDeadZoneAndRunsAtTheEdge) {
  Gamepad pad;
  pad.Update(Sticks({0.1f, -0.15f}, {}), kWorld);
  EXPECT_EQ(pad.Walk().x, 0.0f);
  EXPECT_EQ(pad.Walk().y, 0.0f);
  pad.Update(Sticks({0.0f, -0.5f}, {}), kWorld);
  EXPECT_FLOAT_EQ(pad.Walk().y, -1.0f);
  EXPECT_FALSE(pad.Runs());
  pad.Update(Sticks({0.0f, -0.95f}, {}), kWorld);
  EXPECT_TRUE(pad.Runs());
  pad.Update(Sticks({0.0f, -0.8f}, {}), kWorld);
  EXPECT_TRUE(pad.Runs());
  pad.Update(Sticks({0.0f, -0.7f}, {}), kWorld);
  EXPECT_FALSE(pad.Runs());
}

TEST(Gamepad, LooksFinelyAndZoomsWithTheTrigger) {
  Gamepad pad;
  pad.Update(Sticks({}, {0.61f, 0.0f}), kWorld);
  EXPECT_NEAR(pad.Look().x, 0.25f, 0.01f);
  pad.Update(Sticks({}, {0.0f, -1.0f}), kWorld);
  EXPECT_FLOAT_EQ(pad.Look().y, -1.0f);
  EXPECT_EQ(pad.Zoom(), 0.0f);
  PadState zooms = Sticks({}, {0.0f, -1.0f});
  zooms.down.set(GAMEPAD_BUTTON_LEFT_TRIGGER_2);
  pad.Update(zooms, kWorld);
  EXPECT_EQ(pad.Look().y, 0.0f);
  EXPECT_FLOAT_EQ(pad.Zoom(), 1.0f);
}

TEST(Gamepad, StopsWhenItIsTakenOut) {
  Gamepad pad;
  PadState state = Down({GAMEPAD_BUTTON_RIGHT_TRIGGER_2});
  state.left = {0.0f, -1.0f};
  pad.Update(state, kWorld);
  EXPECT_TRUE(pad.Held(Action::kSlot1));
  EXPECT_TRUE(pad.in_use());
  pad.Update(std::nullopt, kWorld);
  EXPECT_FALSE(pad.Held(Action::kSlot1));
  EXPECT_EQ(pad.Walk().y, 0.0f);
  EXPECT_FALSE(pad.Runs());
  EXPECT_FALSE(pad.in_use());
}

TEST(Gamepad, IsInUseUntilAnotherInputIs) {
  Gamepad pad;
  pad.Update(PadState{}, kWorld);
  EXPECT_FALSE(pad.in_use());
  pad.Update(Sticks({}, {0.5f, 0.0f}), kWorld);
  EXPECT_TRUE(pad.in_use());
  pad.Update(PadState{}, kWorld);
  EXPECT_TRUE(pad.in_use());
  pad.GiveWay();
  pad.Update(PadState{}, kWorld);
  EXPECT_FALSE(pad.in_use());
}

}  // namespace
