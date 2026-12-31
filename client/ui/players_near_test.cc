#include "client/ui/players_near.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/ui/theme.h"

namespace {

using nanommo::Figure;
using nanommo::PlayerNear;

Figure Player(const std::string& name, float x, uint32_t faction = 0) {
  Figure figure;
  figure.name = name;
  figure.level = 7;
  figure.faction = faction;
  figure.position = {x, 0.0f, 0.0f};
  return figure;
}

std::vector<Figure> Town() {
  std::vector<Figure> figures = {Player("Ada", 9.0f, 1), Player("Bo", 2.0f),
                                 Player("You", 0.0f, 1), Player("Cy", 5.0f, 2),
                                 Player("Di", 4.0f, 1)};
  figures[2].you = true;
  figures.push_back(Player("Grocer", 1.0f));
  figures.back().npc = true;
  figures.push_back(Player("Wolf", 1.0f));
  figures.back().monster = true;
  return figures;
}

std::vector<std::string> NamesOf(const std::vector<PlayerNear>& players) {
  std::vector<std::string> names;
  names.reserve(players.size());
  for (const PlayerNear& player : players) {
    names.push_back(player.name);
  }
  return names;
}

class PlayersNearTest : public ::testing::Test {
 protected:
  void SetUp() override {
    context_ = ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = {1280.0f, 720.0f};
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    nanommo::LoadFonts(nanommo::FontFolder());
    nanommo::ApplyTheme(1.0f);
  }

  void TearDown() override { ImGui::DestroyContext(context_); }

  std::optional<std::string> Frame(const std::vector<PlayerNear>& players,
                                   ImVec2 pointer, bool down,
                                   float seconds = 0.02f) {
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = seconds;
    io.AddMousePosEvent(pointer.x, pointer.y);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0.0f, 0.0f});
    ImGui::SetNextWindowSize({1280.0f, 720.0f});
    ImGui::Begin("page", nullptr, ImGuiWindowFlags_NoDecoration);
    const std::optional<std::string> asked =
        list_.Build({.min = {700.0f, 100.0f}, .max = {1180.0f, 600.0f}},
                    players, "Ask", "Asked");
    ImGui::End();
    ImGui::Render();
    return asked;
  }

  std::optional<std::string> Click(const std::vector<PlayerNear>& players,
                                   ImVec2 at) {
    Frame(players, at, false);
    Frame(players, at, false);
    Frame(players, at, true);
    return Frame(players, at, false);
  }

  ImGuiContext* context_ = nullptr;
  nanommo::PlayersNearList list_;
};

}  // namespace

TEST(PlayersNear, ComeNearestFirstAndWithoutEnemiesInABattle) {
  EXPECT_EQ(NamesOf(nanommo::PlayersNear(Town(), false)),
            (std::vector<std::string>{"Bo", "Di", "Cy", "Ada"}));
  EXPECT_EQ(NamesOf(nanommo::PlayersNear(Town(), true)),
            (std::vector<std::string>{"Di", "Ada"}));
  EXPECT_TRUE(nanommo::PlayersNear({}, false).empty());
}

TEST(PlayersNear, LeaveOutThoseWhoAreKnown) {
  EXPECT_EQ(NamesOf(nanommo::LeaveOut(nanommo::PlayersNear(Town(), false),
                                      {"Di", "Ada"})),
            (std::vector<std::string>{"Bo", "Cy"}));
}

TEST_F(PlayersNearTest, TakesTheRightHalfOfAWidePageAlone) {
  nanommo::MenuPage page{.min = {200.0f, 100.0f}, .max = {1200.0f, 600.0f}};
  const std::optional<nanommo::MenuPage> right =
      nanommo::SplitForPlayersNear(page);
  ASSERT_TRUE(right.has_value());
  EXPECT_LT(page.max.x, right->min.x);
  EXPECT_FLOAT_EQ(right->max.x, 1200.0f);
  nanommo::MenuPage phone{
      .min = {100.0f, 50.0f}, .max = {700.0f, 300.0f}, .small = true};
  EXPECT_FALSE(nanommo::SplitForPlayersNear(phone).has_value());
  EXPECT_FLOAT_EQ(phone.max.x, 700.0f);
}

TEST_F(PlayersNearTest, AClickAsksAPlayerOnceInAWhile) {
  const std::vector<PlayerNear> players = {{.name = "Bo"}, {.name = "Di"}};
  constexpr ImVec2 kFirst = {800.0f, 150.0f};
  EXPECT_EQ(Click(players, kFirst), "Bo");
  EXPECT_EQ(Click(players, kFirst), std::nullopt);
  Frame(players, kFirst, false, nanommo::PlayersNearList::kAsked);
  EXPECT_EQ(Click(players, kFirst), "Bo");
}

TEST_F(PlayersNearTest, RowsKeepTheirPlacesWhilePlayersWalk) {
  const std::vector<PlayerNear> before = {{.name = "Bo"}, {.name = "Di"}};
  const std::vector<PlayerNear> after = {
      {.name = "Ada"}, {.name = "Di"}, {.name = "Bo"}};
  ImGui::NewFrame();
  EXPECT_EQ(NamesOf(list_.InRows(before)),
            (std::vector<std::string>{"Bo", "Di"}));
  ImGui::EndFrame();
  ImGui::NewFrame();
  EXPECT_EQ(NamesOf(list_.InRows(after)),
            (std::vector<std::string>{"Bo", "Di", "Ada"}));
  ImGui::EndFrame();
  ImGui::NewFrame();
  ImGui::EndFrame();
  ImGui::NewFrame();
  EXPECT_EQ(NamesOf(list_.InRows(after)),
            (std::vector<std::string>{"Ada", "Di", "Bo"}));
  ImGui::EndFrame();
}
