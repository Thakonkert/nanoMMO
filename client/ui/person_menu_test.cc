#include "client/ui/person_menu.h"

#include <optional>
#include <set>
#include <string>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/ui/theme.h"

namespace {

using Action = nanommo::PersonMenu::Action;

std::set<Action> ClickedThrough(const nanommo::PersonMenu::Standing& standing) {
  std::set<Action> clicked;
  for (float y = 10.0f; y < 360.0f; y += 12.0f) {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = {1280.0f, 720.0f};
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    nanommo::LoadFonts(nanommo::FontFolder());
    nanommo::PersonMenu menu;
    const auto frame = [&](ImVec2 mouse, bool down) {
      io.DeltaTime = 1.0f / 60.0f;
      io.AddMousePosEvent(mouse.x, mouse.y);
      io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
      ImGui::NewFrame();
      if (const std::optional<Action> action = menu.Build(standing)) {
        clicked.insert(*action);
      }
      ImGui::Render();
    };
    frame({400.0f, 200.0f}, false);
    menu.Open("Ada", "Level 4");
    frame({400.0f, 200.0f}, false);
    frame({400.0f, 200.0f}, false);
    frame({460.0f, 200.0f + y}, false);
    frame({460.0f, 200.0f + y}, true);
    frame({460.0f, 200.0f + y}, false);
    ImGui::DestroyContext();
  }
  return clicked;
}

}  // namespace

TEST(PersonMenu, FillsTheRequestOfAnAction) {
  nanommo::protocol::Input input;
  EXPECT_TRUE(nanommo::PersonMenu::Ask(Action::kTrade, "Ada", input));
  EXPECT_EQ(input.trade().ask(), "Ada");
  EXPECT_TRUE(nanommo::PersonMenu::Ask(Action::kDuel, "Ada", input));
  EXPECT_EQ(input.duel().ask(), "Ada");
  EXPECT_TRUE(nanommo::PersonMenu::Ask(Action::kInvite, "Ada", input));
  EXPECT_EQ(input.party().invite(), "Ada");
  EXPECT_TRUE(nanommo::PersonMenu::Ask(Action::kGuild, "Ada", input));
  EXPECT_EQ(input.guild().invite(), "Ada");
  EXPECT_TRUE(nanommo::PersonMenu::Ask(Action::kBefriend, "Ada", input));
  EXPECT_EQ(input.friends().add(), "Ada");
  EXPECT_TRUE(nanommo::PersonMenu::Ask(Action::kUnfriend, "Ada", input));
  EXPECT_EQ(input.friends().remove(), "Ada");
}

TEST(PersonMenu, LeavesTheWordsToThePlayer) {
  nanommo::protocol::Input input;
  EXPECT_FALSE(nanommo::PersonMenu::Ask(Action::kWhisper, "Ada", input));
  EXPECT_FALSE(nanommo::PersonMenu::Ask(Action::kReport, "Ada", input));
  EXPECT_EQ(nanommo::PersonMenu::Begun(Action::kWhisper, "Ada"), "/w Ada ");
  EXPECT_EQ(nanommo::PersonMenu::Begun(Action::kReport, "Ada"), "/report Ada ");
}

TEST(PersonMenu, OffersTheGuildToThoseWhoRecruit) {
  EXPECT_EQ(
      ClickedThrough({}),
      (std::set<Action>{Action::kWhisper, Action::kTrade, Action::kDuel,
                        Action::kInvite, Action::kBefriend, Action::kReport}));
  EXPECT_TRUE(ClickedThrough({.recruits = true}).contains(Action::kGuild));
}

TEST(PersonMenu, OffersAFriendWhoIsAwayWhatWaitsForThem) {
  EXPECT_EQ(
      ClickedThrough({.recruits = true, .listed = true, .away = true}),
      (std::set<Action>{Action::kWhisper, Action::kUnfriend, Action::kReport}));
}
