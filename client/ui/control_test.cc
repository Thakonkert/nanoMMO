#include "client/ui/control.h"

#include <string>

#include <imgui.h>
#include <raylib.h>
#include "gtest/gtest.h"

#include "client/platform/input.h"

namespace {

class ControlTest : public testing::Test {
 protected:
  ControlTest() : context_(ImGui::CreateContext()) {
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800.0f, 600.0f};
    io.DeltaTime = 1.0f / 60.0f;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.Fonts->Build();
    Run(3);
  }
  ~ControlTest() override { ImGui::DestroyContext(context_); }

  void Run(int frames) {
    for (int i = 0; i < frames; ++i) {
      ImGui::NewFrame();
      nanommo::KeepArrowsForTheWorld();
      ImGui::SetNextWindowPos({0.0f, 0.0f});
      ImGui::SetNextWindowSize({400.0f, 300.0f});
      ImGui::Begin("window", nullptr, ImGuiWindowFlags_NoDecoration);
      if (columns_) {
        Columns();
        continue;
      }
      for (const char* name : {"first", "second"}) {
        if (nanommo::Control(name, {200.0f, 40.0f})) {
          pressed_ = name;
        }
        if (ImGui::IsItemFocused() && nanommo::Navigating()) {
          focused_ = name;
        }
        if (std::string(name) == "second") {
          value_ += nanommo::Nudged();
        }
      }
      ImGui::SetCursorPos({220.0f, 50.0f});
      nanommo::Control("beside", {100.0f, 40.0f});
      if (ImGui::IsItemFocused() && nanommo::Navigating()) {
        focused_ = "beside";
      }
      ImGui::End();
      ImGui::EndFrame();
    }
  }

  void Columns() {
    const auto one = [&](const char* name) {
      nanommo::Control(name, {100.0f, 30.0f});
      if (ImGui::IsItemFocused() && nanommo::Navigating()) {
        focused_ = name;
      }
    };
    ImGui::BeginChild("left", {120.0f, 250.0f}, ImGuiChildFlags_NavFlattened);
    one("left top");
    one("left middle");
    one("left low");
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("right column", {120.0f, 250.0f},
                      ImGuiChildFlags_NavFlattened);
    one("right");
    ImGui::EndChild();
    nanommo::CrossColumns();
    ImGui::End();
    ImGui::EndFrame();
  }

  void Press(ImGuiKey key) {
    ImGui::GetIO().AddKeyEvent(key, true);
    Run(2);
    ImGui::GetIO().AddKeyEvent(key, false);
    Run(3);
  }

  std::string pressed_;
  std::string focused_;
  int value_ = 0;
  bool columns_ = false;

 private:
  ImGuiContext* context_;
};

TEST_F(ControlTest, LeavesTheArrowsToTheWorldUntilTab) {
  EXPECT_TRUE(nanommo::WindowTakesTab());
  for (const ImGuiKey key : {ImGuiKey_DownArrow, ImGuiKey_RightArrow}) {
    Press(key);
    EXPECT_FALSE(nanommo::Navigating());
  }
  Press(ImGuiKey_Space);
  EXPECT_EQ(pressed_, "");
}

TEST_F(ControlTest, GoesFromOneToTheNextAndPressesIt) {
  Press(ImGuiKey_Tab);
  EXPECT_TRUE(nanommo::Navigating());
  EXPECT_EQ(focused_, "first");
  EXPECT_EQ(pressed_, "");
  Press(ImGuiKey_DownArrow);
  EXPECT_EQ(focused_, "second");
  Press(ImGuiKey_Enter);
  EXPECT_EQ(pressed_, "second");
}

TEST_F(ControlTest, KeepsTheFocusOnAValueThatTheArrowsMove) {
  Press(ImGuiKey_Tab);
  Press(ImGuiKey_DownArrow);
  Press(ImGuiKey_RightArrow);
  Press(ImGuiKey_RightArrow);
  EXPECT_EQ(value_, 2);
  Press(ImGuiKey_LeftArrow);
  EXPECT_EQ(value_, 1);
  EXPECT_EQ(focused_, "second");
  Press(ImGuiKey_Tab);
  EXPECT_EQ(focused_, "beside");
}

TEST_F(ControlTest, GivesTheKeysBackAfterAClick) {
  Press(ImGuiKey_Tab);
  ASSERT_TRUE(nanommo::Navigating());
  ImGuiIO& io = ImGui::GetIO();
  io.AddMousePosEvent(50.0f, 200.0f);
  Run(2);
  io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
  Run(2);
  io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
  Run(2);
  EXPECT_FALSE(nanommo::Navigating());
}

TEST_F(ControlTest, CrossesToAColumnWhoseRowsLieHigherAndLower) {
  columns_ = true;
  Press(ImGuiKey_Tab);
  Press(ImGuiKey_DownArrow);
  Press(ImGuiKey_DownArrow);
  EXPECT_EQ(focused_, "left low");
  Press(ImGuiKey_RightArrow);
  EXPECT_EQ(focused_, "right");
  Press(ImGuiKey_LeftArrow);
  EXPECT_EQ(focused_, "left top");
}

TEST(Navigating, TakesTheKeysThatMoveAndPress) {
  EXPECT_TRUE(nanommo::ForWindow(KEY_SPACE));
  EXPECT_FALSE(nanommo::ForWindow(KEY_W));
}

}  // namespace
