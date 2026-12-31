#include "client/ui/game_menu.h"

#include <array>
#include <utility>
#include <vector>

#include <imgui.h>
#include <raylib.h>
#include "gtest/gtest.h"

#include "client/platform/key_table.h"
#include "client/ui/theme.h"

namespace {

using nanommo::GameMenu;
using nanommo::MenuTab;

const std::vector<std::pair<int, MenuTab>> kKeys = {
    {KEY_C, MenuTab::kCharacter}, {KEY_P, MenuTab::kSkills},
    {KEY_T, MenuTab::kQuests},    {KEY_M, MenuTab::kMap},
    {KEY_K, MenuTab::kCrafting},  {KEY_Y, MenuTab::kParty},
    {KEY_G, MenuTab::kGuild},     {KEY_L, MenuTab::kFriends},
    {KEY_O, MenuTab::kSettings},  {KEY_H, MenuTab::kSettings}};

constexpr std::array<float, nanommo::kMenuTabs> kNames = {90, 60, 70, 40, 80,
                                                          55, 58, 72, 85};

class DrawnGameMenu : public testing::Test {
 protected:
  DrawnGameMenu() {
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = {1920.0f, 1080.0f};
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    nanommo::LoadFonts(nanommo::FontFolder());
    nanommo::ApplyTheme(1.0f);
  }
  ~DrawnGameMenu() override { ImGui::DestroyContext(context_); }

  void Draw(int health, int frames) {
    for (int i = 0; i < frames; ++i) {
      ImGui::NewFrame();
      if (menu_.Begin({.health = health, .most = 100})) {
        menu_.End();
      }
      under_ = ImGui::GetBackgroundDrawList()->VtxBuffer.Size;
      ImGui::Render();
    }
  }

  ImGuiContext* context_ = ImGui::CreateContext();
  GameMenu menu_;
  int under_ = 0;
};

}  // namespace

TEST(GameMenu, OpensAtATabByItsKeyAndClosesByTheSameOne) {
  for (const auto& [key, tab] : kKeys) {
    GameMenu menu;
    menu.Press(key);
    EXPECT_TRUE(menu.open()) << key;
    EXPECT_EQ(menu.tab(), tab) << key;
    menu.Press(key);
    EXPECT_FALSE(menu.open()) << key;
  }
}

TEST(GameMenu, GoesToAnotherTabByItsKeyWithoutClosing) {
  GameMenu menu;
  for (const auto& [key, tab] : kKeys) {
    if (menu.open() && menu.tab() == tab && tab != MenuTab::kSettings) {
      continue;
    }
    menu.Press(key);
    EXPECT_TRUE(menu.open()) << key;
    EXPECT_EQ(menu.tab(), tab) << key;
  }
}

TEST(GameMenu, HasTheHelpAndTheSettingsInOneTab) {
  GameMenu menu;
  menu.Press(KEY_H);
  EXPECT_TRUE(menu.helps());
  menu.Press(KEY_O);
  EXPECT_TRUE(menu.open());
  EXPECT_FALSE(menu.helps());
  menu.Press(KEY_H);
  EXPECT_TRUE(menu.open());
  EXPECT_TRUE(menu.helps());
  menu.Press(KEY_H);
  EXPECT_FALSE(menu.open());
}

TEST(GameMenu, TurnsTheTabsAndGoesRoundAtTheEnds) {
  GameMenu menu;
  menu.Press(KEY_E);
  EXPECT_FALSE(menu.open());
  menu.Open(MenuTab::kCharacter);
  menu.Press(KEY_E);
  EXPECT_EQ(menu.tab(), MenuTab::kSkills);
  menu.Press(KEY_LEFT);
  menu.Press(KEY_Q);
  EXPECT_EQ(menu.tab(), MenuTab::kSettings);
  menu.Press(KEY_RIGHT);
  EXPECT_EQ(menu.tab(), MenuTab::kCharacter);
  menu.Press(KEY_UP);
  EXPECT_EQ(menu.tab(), MenuTab::kSettings);
  menu.Press(KEY_UP);
  EXPECT_EQ(menu.tab(), MenuTab::kFriends);
  menu.Press(KEY_DOWN);
  menu.Press(KEY_DOWN);
  EXPECT_EQ(menu.tab(), MenuTab::kCharacter);
  EXPECT_TRUE(menu.open());
}

TEST(GameMenu, FollowsTheKeysOfThePlayer) {
  nanommo::KeyTable keys;
  ASSERT_TRUE(keys.Give(nanommo::Action::kCrafting, KEY_B));
  ASSERT_TRUE(keys.Give(nanommo::Action::kWalkLeft, KEY_LEFT));
  nanommo::UseKeys(keys);
  GameMenu menu;
  menu.Press(KEY_K);
  EXPECT_FALSE(menu.open());
  menu.Press(KEY_B);
  EXPECT_TRUE(menu.open());
  EXPECT_EQ(menu.tab(), MenuTab::kCrafting);
  menu.Press(KEY_LEFT);
  EXPECT_TRUE(menu.open());
  EXPECT_EQ(menu.tab(), MenuTab::kMap);
  nanommo::UseKeys({});
}

TEST(GameMenu, GoesToATabByItsNumberWhileOpen) {
  GameMenu menu;
  menu.Pick(2);
  EXPECT_FALSE(menu.open());
  menu.Open(MenuTab::kCharacter);
  for (int number = 1; number <= nanommo::kMenuTabs; ++number) {
    menu.Pick(number);
    EXPECT_EQ(menu.tab(), static_cast<MenuTab>(number - 1));
  }
  menu.Pick(1);
  menu.Pick(1);
  EXPECT_TRUE(menu.open());
  EXPECT_EQ(menu.tab(), MenuTab::kCharacter);
}

TEST(GameMenu, ClosesOnAWalkingKeyAndOpensAgainWhereItWas) {
  for (const int key : {KEY_W, KEY_A, KEY_S, KEY_D}) {
    GameMenu menu;
    menu.Open(MenuTab::kCrafting);
    menu.Press(key);
    EXPECT_FALSE(menu.open()) << key;
    menu.Press(key);
    EXPECT_FALSE(menu.open()) << key;
    menu.Open();
    EXPECT_EQ(menu.tab(), MenuTab::kCrafting) << key;
  }
}

TEST(GameMenu, ShowsTheMapWhileTabIsHeld) {
  GameMenu menu;
  menu.Press(KEY_TAB);
  EXPECT_TRUE(menu.open());
  EXPECT_EQ(menu.tab(), MenuTab::kMap);
  menu.Release(KEY_TAB);
  EXPECT_FALSE(menu.open());

  menu.Press(KEY_TAB);
  menu.Press(KEY_T);
  menu.Release(KEY_TAB);
  EXPECT_TRUE(menu.open());
  EXPECT_EQ(menu.tab(), MenuTab::kQuests);

  menu.Press(KEY_TAB);
  EXPECT_EQ(menu.tab(), MenuTab::kQuests);
  menu.Release(KEY_TAB);
  EXPECT_TRUE(menu.open());
}

TEST(GameMenu, StaysClosedWhileShut) {
  GameMenu menu;
  menu.Open(MenuTab::kQuests);
  menu.set_shut(true);
  EXPECT_FALSE(menu.open());
  for (const auto& [key, tab] : kKeys) {
    menu.Press(key);
    EXPECT_FALSE(menu.open()) << key;
  }
  menu.Press(KEY_TAB);
  EXPECT_FALSE(menu.open());
  menu.Open();
  EXPECT_FALSE(menu.open());
  menu.set_shut(false);
  EXPECT_FALSE(menu.open());
  menu.Open();
  EXPECT_TRUE(menu.open());
  EXPECT_EQ(menu.tab(), MenuTab::kQuests);
}

TEST(GameMenu, StacksTheTabsAsWideAsTheLongestName) {
  const nanommo::TabColumn column =
      nanommo::StackTabs(kNames, 33.0f, 66.0f, {1688.0f, 868.0f}, 960.0f);
  EXPECT_TRUE(column.names);
  EXPECT_FLOAT_EQ(column.size, 33.0f);
  EXPECT_FLOAT_EQ(column.step, 66.0f);
  EXPECT_GT(column.wide, 90.0f + 33.0f);
  EXPECT_LT(column.wide, 90.0f + 2.0f * 33.0f);
}

TEST(GameMenu, ShrinksTheTabsOfAShortScreen) {
  const nanommo::TabColumn column = nanommo::StackTabs(
      kNames, 33.0f, 66.0f, {1688.0f, 33.0f * nanommo::kMenuTabs}, 960.0f);
  EXPECT_FLOAT_EQ(column.step, 33.0f);
  EXPECT_FLOAT_EQ(column.size, 16.5f);
}

TEST(GameMenu, LeavesTheNamesOutWhereThePageNeedsTheRoom) {
  const nanommo::TabColumn column =
      nanommo::StackTabs(kNames, 33.0f, 66.0f, {1000.0f, 868.0f}, 960.0f);
  EXPECT_FALSE(column.names);
  EXPECT_LE(column.wide, 33.0f);
}

TEST_F(DrawnGameMenu, CutsAcrossTheScreenOnABlowAndStaysOpen) {
  Draw(100, 2);
  EXPECT_FALSE(menu_.showing());
  EXPECT_EQ(under_, 0);
  menu_.Press(KEY_M);
  Draw(100, 60);
  const int board = under_;
  Draw(80, 10);
  EXPECT_TRUE(menu_.open());
  EXPECT_GT(under_, board);
  Draw(80, 60);
  EXPECT_EQ(under_, board);
  menu_.Close();
  Draw(90, 60);
  EXPECT_FALSE(menu_.showing());
}

TEST_F(DrawnGameMenu, CoversTheWorldFromTheEndOfItsFadeUntilItCloses) {
  Draw(100, 2);
  EXPECT_FALSE(menu_.covers());
  menu_.Press(KEY_M);
  Draw(100, 3);
  EXPECT_FALSE(menu_.covers());
  Draw(100, 60);
  EXPECT_TRUE(menu_.covers());
  menu_.Close();
  EXPECT_FALSE(menu_.covers());
}

TEST_F(DrawnGameMenu, LeavesTheWorldInSightForTheGraphics) {
  menu_.Press(KEY_O);
  Draw(100, 60);
  EXPECT_TRUE(menu_.covers());
  menu_.set_view(true);
  EXPECT_FALSE(menu_.covers());
  Draw(100, 60);
  EXPECT_FALSE(menu_.covers());
  menu_.set_view(false);
  EXPECT_FALSE(menu_.covers());
  Draw(100, 60);
  EXPECT_TRUE(menu_.covers());
}
