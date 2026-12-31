#include "client/ui/key_names.h"

#include <array>
#include <optional>
#include <set>
#include <string>

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/platform/gamepad.h"
#include "client/platform/key_table.h"
#include "client/ui/menu.h"

namespace {

using nanommo::Action;
using nanommo::Keyed;
using nanommo::KeyName;

TEST(KeyNames, SayWhatIsPrintedOnTheKey) {
  EXPECT_EQ(KeyName(KEY_R), "R");
  EXPECT_EQ(KeyName(KEY_ZERO), "0");
  EXPECT_EQ(KeyName(KEY_SPACE), "Space");
  EXPECT_EQ(KeyName(KEY_F2), "F2");
  EXPECT_EQ(KeyName(KEY_KP_7), "Pad 7");
}

TEST(KeyNames, PutThePlayersKeysIntoAText) {
  constexpr std::array kActions = {Action::kUse, Action::kCrafting};
  EXPECT_EQ(Keyed("Press $0, then $1.", kActions), "Press F, then K.");

  nanommo::KeyTable keys;
  ASSERT_TRUE(keys.Give(Action::kUse, KEY_SPACE));
  nanommo::UseKeys(keys);
  EXPECT_EQ(Keyed("Press $0, then $1.", kActions), "Press Space, then K.");
  nanommo::UseKeys({});
}

TEST(KeyNames, SayTheButtonWhileAGamepadIsInUse) {
  nanommo::PadState state;
  state.right = {1.0f, 0.0f};
  nanommo::PlayersPad().Update(state, {});
  EXPECT_EQ(KeyName(Action::kUse), "X");
  EXPECT_EQ(KeyName(Action::kSlot1), "RT");
  EXPECT_EQ(KeyName(Action::kSlot9), "LT Up");
  EXPECT_EQ(KeyName(Action::kCrafting), "K");
  nanommo::PlayersPad().Update(std::nullopt, {});
  EXPECT_EQ(KeyName(Action::kUse), "F");
}

TEST(KeyLines, ListEachActionOnce) {
  std::set<Action> listed;
  for (const nanommo::KeyLine& line : nanommo::KeyLines()) {
    if (line.action) {
      EXPECT_TRUE(listed.insert(*line.action).second);
    } else {
      EXPECT_NE(line.gesture, nullptr);
    }
  }
  EXPECT_EQ(listed.size(), nanommo::kActions);
}

}  // namespace
