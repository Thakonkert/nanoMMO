#include "client/ui/looks/slab.h"

#include <algorithm>
#include <vector>

#include <imgui.h>
#include "gtest/gtest.h"

#include "client/ui/looks/dark.h"
#include "client/ui/theme.h"

namespace {

class SlabTest : public testing::Test {
 protected:
  SlabTest() : context_(ImGui::CreateContext()) {
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800.0f, 600.0f};
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefault();
    ImGui::NewFrame();
    ImGui::Begin("window", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground);
    draw_ = ImGui::GetWindowDrawList();
    draw_->PushClipRectFullScreen();
    before_ = draw_->VtxBuffer.Size;
  }
  ~SlabTest() override {
    draw_->PopClipRect();
    ImGui::End();
    ImGui::Render();
    ImGui::DestroyContext(context_);
  }

  std::vector<ImDrawVert> Drawn() const {
    return {draw_->VtxBuffer.begin() + before_, draw_->VtxBuffer.end()};
  }

  ImDrawList* draw_ = nullptr;

 private:
  ImGuiContext* context_;
  int before_ = 0;
};

int Alpha(const ImDrawVert& vertex) {
  return static_cast<int>(vertex.col >> IM_COL32_A_SHIFT);
}

}  // namespace

TEST_F(SlabTest, ShadesAWindowBetweenTwoCallbacks) {
  nanommo::looks::Slab(draw_, {100.0f, 100.0f}, {400.0f, 300.0f}, 7, 0.5f,
                       1.0f);
  EXPECT_EQ(std::ranges::count_if(draw_->CmdBuffer,
                                  [](const ImDrawCmd& command) {
                                    return command.UserCallback != nullptr;
                                  }),
            2);
  const std::vector<ImDrawVert> drawn = Drawn();
  ASSERT_FALSE(drawn.empty());
  EXPECT_NEAR(Alpha(*std::ranges::max_element(drawn, {}, Alpha)), 127, 1);
}

TEST_F(SlabTest, LightsAHollowMostInItsMiddle) {
  nanommo::looks::Hollow(draw_, {100.0f, 100.0f}, {160.0f, 160.0f}, 7, 1.0f);
  const std::vector<ImDrawVert> drawn = Drawn();
  const auto middle = std::ranges::find_if(drawn, [](const ImDrawVert& vertex) {
    return vertex.pos.x == 130.0f && vertex.pos.y == 130.0f;
  });
  ASSERT_NE(middle, drawn.end());
  EXPECT_EQ(Alpha(*middle), 255);
  EXPECT_EQ(Alpha(drawn.back()), 0);
}
