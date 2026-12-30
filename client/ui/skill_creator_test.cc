#include "client/ui/skill_creator.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <imgui.h>
#include "absl/strings/ascii.h"
#include "gtest/gtest.h"

#include "client/ui/game_menu.h"
#include "client/ui/hotbar.h"
#include "client/ui/theme.h"
#include "common/content/content.h"
#include "common/content/made.h"
#include "common/content/skills.h"

namespace {

constexpr uint32_t kSlash = 1;
constexpr uint32_t kLeap = 5;
constexpr uint32_t kNova = 2;
constexpr uint32_t kFire = 4;
constexpr uint32_t kFrost = 5;
constexpr uint32_t kReach = 9;

TEST(SkillCreator, TakesTwoToFiveMovesOfWhichOneHits) {
  const nanommo::Content content = *nanommo::ReadContent(NANOMMO_CONTENT);
  nanommo::SkillCreator creator(content.skills);
  EXPECT_FALSE(creator.Works());
  creator.Add(kLeap);
  creator.Add(kLeap);
  EXPECT_FALSE(creator.Works());
  creator.TakeOut(1);
  EXPECT_FALSE(creator.Works());
  creator.Add(kSlash);
  EXPECT_TRUE(creator.Works());
  creator.set_element(kFire);
  EXPECT_EQ(creator.picked(),
            nanommo::MadeId({.beats = {kLeap, kSlash}, .element = kFire}));
  for (int i = 0; i < 9; ++i) {
    creator.Add(kSlash);
  }
  EXPECT_EQ(nanommo::RecipeOf(creator.picked())->beats.size(),
            nanommo::kMostBeats);
  creator.TakeOut(-1);
  creator.TakeOut(7);
  EXPECT_EQ(nanommo::RecipeOf(creator.picked())->beats.size(),
            nanommo::kMostBeats);
}

TEST(SkillCreator, SuggestsANameThatTheServerTakesForEachSpell) {
  const nanommo::SkillTable skills =
      nanommo::ReadContent(NANOMMO_CONTENT)->skills;
  std::set<std::string> names;
  for (const auto& [id, skill] : skills.designs) {
    const auto modifier = skills.parts.find(id & 0xFF);
    const std::string name = nanommo::SuggestedName(
        skills.parts.at(id >> 16 & 0xFF), skills.parts.at(id >> 8 & 0xFF),
        modifier != skills.parts.end() ? &modifier->second : nullptr);
    EXPECT_GE(name.size(), 3u);
    EXPECT_LE(name.size(), 20u) << name;
    EXPECT_TRUE(std::ranges::all_of(name, [](char c) {
      return c == ' ' || absl::ascii_isalpha(static_cast<unsigned char>(c));
    })) << name;
    names.insert(name);
  }
  EXPECT_TRUE(names.contains("Fire Bolt of Reach"));
  EXPECT_TRUE(names.contains("Bolt of Reach"));
}

constexpr ImVec2 kScreen{1280.0f, 800.0f};
constexpr nanommo::MenuPage kPage{.min = {80.0f, 100.0f},
                                  .max = {1200.0f, 760.0f}};

class SkillCreatorPage : public ::testing::Test {
 protected:
  SkillCreatorPage() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = kScreen;
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    nanommo::LoadFonts(nanommo::FontFolder());
    creator_.Open();
  }
  ~SkillCreatorPage() override { ImGui::DestroyContext(); }

  std::optional<nanommo::protocol::Design> Frame(ImVec2 mouse, bool down) {
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = 1.0f / 60.0f;
    io.AddMousePosEvent(mouse.x, mouse.y);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0.0f, 0.0f});
    ImGui::SetNextWindowSize(kScreen);
    ImGui::Begin("page", nullptr, ImGuiWindowFlags_NoDecoration);
    std::optional<nanommo::protocol::Design> design =
        creator_.BuildPage(kPage, 1, hotbar_, world_);
    ImGui::End();
    ImGui::Render();
    return design;
  }

  std::optional<nanommo::protocol::Design> Click(ImVec2 at) {
    Frame(at, false);
    Frame(at, false);
    std::optional<nanommo::protocol::Design> design = Frame(at, true);
    return design ? design : Frame(at, false);
  }

  std::vector<uint32_t> Beats() const {
    const auto recipe = nanommo::RecipeOf(creator_.picked());
    return recipe ? recipe->beats : std::vector<uint32_t>();
  }

  static constexpr float kSide = 80.0f + 0.66f * 1120.0f;
  static constexpr ImVec2 kCreate{kSide + 60.0f, 632.0f};
  static constexpr ImVec2 kBack{1140.0f, 632.0f};

  const nanommo::Content content_ = *nanommo::ReadContent(NANOMMO_CONTENT);
  nanommo::Hotbar hotbar_{content_.skills};
  nanommo::SkillCreator creator_{content_.skills};
  nanommo::protocol::World world_;
};

TEST_F(SkillCreatorPage, SendsTheRecipeOnceItWorks) {
  creator_.Add(kLeap);
  EXPECT_FALSE(Click(kCreate).has_value());
  creator_.Add(kSlash);
  creator_.set_element(kFire);
  const std::optional<nanommo::protocol::Design> design = Click(kCreate);
  ASSERT_TRUE(design.has_value());
  EXPECT_EQ(
      std::vector<uint32_t>(design->beats().begin(), design->beats().end()),
      (std::vector<uint32_t>{kLeap, kSlash}));
  ASSERT_EQ(design->parts_size(), 1);
  EXPECT_EQ(design->parts(0), kFire);
  EXPECT_EQ(design->name(), "Fire Leap Slash");

  world_.add_skills(creator_.picked());
  EXPECT_FALSE(Click(kCreate).has_value());
}

TEST_F(SkillCreatorPage, SendsASpellAsItsPartsAndKeepsTheMoves) {
  creator_.Add(kLeap);
  creator_.Add(kSlash);
  const uint32_t moves = creator_.picked();
  creator_.set_spell(true);
  EXPECT_TRUE(creator_.Works());
  creator_.set_shape(kNova);
  creator_.set_element(kFrost);
  creator_.set_modifier(kReach);
  EXPECT_EQ(creator_.picked(), nanommo::DesignedId(kNova, kFrost, kReach));
  const std::optional<nanommo::protocol::Design> design = Click(kCreate);
  ASSERT_TRUE(design.has_value());
  EXPECT_TRUE(design->beats().empty());
  EXPECT_EQ(
      std::vector<uint32_t>(design->parts().begin(), design->parts().end()),
      (std::vector<uint32_t>{kNova, kFrost, kReach}));
  EXPECT_EQ(design->name(), "Frost Nova of Reach");

  creator_.set_spell(false);
  creator_.set_element(0);
  EXPECT_EQ(creator_.picked(), moves);
}

TEST_F(SkillCreatorPage, AClickAddsAMoveAndAClickInTheStripTakesItOut) {
  for (float y = 180.0f; y < 300.0f && Beats().empty(); y += 10.0f) {
    Click({kSide + 60.0f, y});
  }
  ASSERT_EQ(Beats(), std::vector<uint32_t>{kSlash});
  creator_.Add(kLeap);
  Click({140.0f, 560.0f});
  EXPECT_EQ(Beats(), std::vector<uint32_t>{kLeap});
  EXPECT_TRUE(creator_.open());
  Click(kBack);
  EXPECT_FALSE(creator_.open());
}

}  // namespace
