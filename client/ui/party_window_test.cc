#include "client/ui/party_window.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <raylib.h>
#include "absl/strings/str_cat.h"
#include "gtest/gtest.h"

#include "client/ui/theme.h"

namespace {

class PartyWindowTest : public testing::Test {
 protected:
  PartyWindowTest() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = {1920.0f, 1080.0f};
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    nanommo::LoadFonts(nanommo::FontFolder());
  }

  ~PartyWindowTest() override { ImGui::DestroyContext(); }

  ImRect Shown(int members, float top, float foot) {
    nanommo::protocol::Party party;
    for (int i = 1; i <= members; ++i) {
      nanommo::protocol::PartyMember* member = party.add_members();
      member->set_id(i);
      member->set_name(absl::StrCat("Ada", i));
      member->set_health(50);
      member->set_max_health(100);
    }
    for (int frame = 0; frame < 3; ++frame) {
      ImGui::GetIO().DeltaTime = 1.0f / 60.0f;
      ImGui::NewFrame();
      window_.Build(party, 1, Vector2{44.0f, top}, foot, true);
      ImGui::Render();
    }
    return ImGui::FindWindowByName("###Party")->Rect();
  }

 private:
  nanommo::PartyWindow window_;
};

TEST_F(PartyWindowTest, EndsAboveTheChatWithALargeParty) {
  constexpr float kTop = 320.0f;
  constexpr float kFoot = 560.0f;
  EXPECT_GT(Shown(20, kTop, 1000.0f).Max.y, kFoot + 40.0f);
  EXPECT_LE(Shown(20, kTop, kFoot).Max.y, kFoot + 20.0f);
  EXPECT_GT(Shown(20, kTop, kFoot).Max.y, kFoot - 60.0f);
  EXPECT_LT(Shown(3, kTop, kFoot).Max.y, kFoot - 60.0f);
}

TEST_F(PartyWindowTest, FollowsTheLayoutUntilItIsDragged) {
  const ImRect alone = Shown(5, 340.0f, 800.0f);
  const ImRect at_war = Shown(5, 190.0f, 800.0f);
  EXPECT_FLOAT_EQ(alone.Min.y - at_war.Min.y, 150.0f);
  ImGui::SetWindowPos("###Party", {700.0f, 500.0f});
  EXPECT_FLOAT_EQ(Shown(5, 190.0f, 800.0f).Min.y, 500.0f);
  EXPECT_FLOAT_EQ(Shown(5, 340.0f, 800.0f).Min.y, 500.0f);
}

}  // namespace
