#include "client/ui/looks/fight.h"

#include <algorithm>
#include <cstdint>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/platform/files.h"
#include "client/ui/looks/dark.h"
#include "client/ui/theme.h"

namespace {

using nanommo::looks::SkillFace;

constexpr ImVec2 kMin{100.0f, 100.0f};
constexpr ImVec2 kMax{162.0f, 162.0f};

class FightTest : public testing::Test {
 protected:
  FightTest() : context_(ImGui::CreateContext()) {
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800.0f, 600.0f};
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    nanommo::LoadFonts(nanommo::FontFolder());
    ImGui::NewFrame();
    ImGui::Begin("window");
    draw_ = ImGui::GetWindowDrawList();
    draw_->PushClipRectFullScreen();
  }
  ~FightTest() override {
    draw_->PopClipRect();
    ImGui::End();
    ImGui::Render();
    ImGui::DestroyContext(context_);
  }

  int64_t Count(ImU32 color, int from) const {
    return std::count_if(draw_->VtxBuffer.begin() + from,
                         draw_->VtxBuffer.end(),
                         [color](const ImDrawVert& vertex) {
                           return (vertex.col | IM_COL32_A_MASK) == color;
                         });
  }

  int64_t FlamesOf(const SkillFace& face) {
    const int from = draw_->VtxBuffer.Size;
    nanommo::looks::DrawSkillBlock(draw_, kMin, kMax, face, 0);
    return Count(nanommo::looks::kFlame, from);
  }

  ImDrawList* draw_ = nullptr;

 private:
  ImGuiContext* context_;
};

constexpr uint32_t kStrike = 0xE4DC;

}  // namespace

TEST_F(FightTest, LightsTheFootOfASkillThatIsReady) {
  EXPECT_EQ(FlamesOf({.figure = {.icon = kStrike}}), 2);
}

TEST_F(FightTest, LeavesASkillDarkThatCantBeUsed) {
  EXPECT_EQ(FlamesOf({}), 0);
  EXPECT_EQ(FlamesOf({.figure = {.icon = kStrike}, .waits = true}), 0);
  EXPECT_EQ(
      FlamesOf({.figure = {.icon = kStrike}, .cooling = 0.5f, .seconds = 3.0f}),
      0);
}

TEST_F(FightTest, WritesKeysInChalkOnADarkChip) {
  const int from = draw_->VtxBuffer.Size;
  nanommo::looks::DrawKeyCap(draw_, kMin, "1", 1);
  EXPECT_GT(Count(nanommo::looks::kPeat, from), 0);
  EXPECT_GT(Count(nanommo::looks::kChalk, from), 0);
}
