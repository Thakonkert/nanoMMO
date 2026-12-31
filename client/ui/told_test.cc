#include "client/ui/told.h"

#include <array>
#include <string>

#include <imgui.h>
#include <imgui_internal.h>
#include "gtest/gtest.h"

#include "client/ui/control.h"
#include "client/ui/looks/hand.h"
#include "client/ui/text_box.h"
#include "client/ui/theme.h"

namespace {

using nanommo::Told;

class ToldTest : public testing::Test {
 protected:
  ToldTest() : context_(ImGui::CreateContext()) {
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800.0f, 600.0f};
    io.DeltaTime = 1.0f / 60.0f;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.Fonts->Build();
    Run(3);
  }
  ~ToldTest() override { ImGui::DestroyContext(context_); }

  Told Run(int frames) {
    Told told;
    for (int i = 0; i < frames; ++i) {
      ImGui::NewFrame();
      ImGui::SetNextWindowPos({0.0f, 0.0f});
      ImGui::SetNextWindowSize({400.0f, 300.0f});
      ImGui::Begin("window", nullptr, ImGuiWindowFlags_NoDecoration);
      nanommo::TellWindow("Sound");
      Row("Volume", "50%");
      Row("Mute", "Off");
      nanommo::TellAbout("Silences the music as well.");
      nanommo::Control("##icon", {40.0f, 40.0f});
      if (ImGui::IsItemHovered()) {
        nanommo::Tooltip("Iron Sword");
      }
      nanommo::TextBox("##name", "Username", name_);
      nanommo::TextBox("##password", "Password", password_,
                       ImGuiInputTextFlags_Password);
      ImGui::End();
      nanommo::looks::Write(ImGui::GetBackgroundDrawList(), ImGui::GetFont(),
                            16.0f, {500.0f, 8.0f}, IM_COL32_WHITE,
                            "Kindlewick");
      told = nanommo::TakeTold();
      ImGui::EndFrame();
    }
    return told;
  }

  Told Tab() {
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, true);
    Run(1);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Tab, false);
    return Run(4);
  }

 private:
  static void Row(const char* name, const std::string& value) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    nanommo::looks::Write(draw, ImGui::GetFont(), 16.0f, {at.x, at.y + 8.0f},
                          IM_COL32_WHITE, name);
    nanommo::Control(name, {300.0f, 40.0f});
    nanommo::looks::Write(draw, ImGui::GetFont(), 16.0f,
                          {at.x + 200.0f, at.y + 8.0f}, IM_COL32_WHITE, value);
  }

  ImGuiContext* context_;
  std::array<char, 16> name_{"adrian"};
  std::array<char, 16> password_{"secret"};
};

TEST_F(ToldTest, HasNoControlBeforeTheFirstTab) {
  const Told told = Run(2);
  EXPECT_EQ(told.control, 0u);
  EXPECT_EQ(told.focus, "");
  EXPECT_EQ(told.window, "Sound");
}

TEST_F(ToldTest, CollectsTheWordsOfTheControlWithTheFocus) {
  EXPECT_EQ(Tab().focus, "Volume, 50%");
  EXPECT_EQ(Tab().focus, "Mute, Off, Silences the music as well.");
}

TEST_F(ToldTest, HearsTheHudWithoutTheWindowForStrayItems) {
  EXPECT_EQ(Tab().focus, "Volume, 50%");
  EXPECT_FALSE(ImGui::FindWindowByName("Debug##Default")->Active);
}

TEST_F(ToldTest, TakesTheTooltipOfAnIcon) {
  Tab();
  Tab();
  EXPECT_EQ(Tab().focus, "Iron Sword");
}

TEST_F(ToldTest, LeavesOutAPassword) {
  Tab();
  Tab();
  Tab();
  EXPECT_EQ(Tab().focus.substr(0, 8), "Username");
  EXPECT_EQ(Tab().focus, "Password");
}

}  // namespace
