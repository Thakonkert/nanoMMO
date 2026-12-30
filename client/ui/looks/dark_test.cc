#include "client/ui/looks/dark.h"

#include <string>
#include <vector>

#include <imgui.h>
#include "gtest/gtest.h"

namespace {

using nanommo::looks::Trailing;

constexpr int kBars = 60;

class TrailingTest : public testing::Test {
 protected:
  TrailingTest() : context_(ImGui::CreateContext()) {
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800.0f, 600.0f};
    io.DeltaTime = 0.1f;
    io.Fonts->Build();
  }
  ~TrailingTest() override { ImGui::DestroyContext(context_); }

  std::vector<float> Frame(float share) {
    std::vector<float> behind;
    ImGui::NewFrame();
    ImGui::Begin("bars");
    for (int i = 0; i < kBars; ++i) {
      behind.push_back(Trailing(std::to_string(i).c_str(), share));
    }
    ImGui::End();
    ImGui::EndFrame();
    return behind;
  }

 private:
  ImGuiContext* context_;
};

class ScrollArrows : public testing::Test {
 protected:
  ScrollArrows() : context_(ImGui::CreateContext()) {
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800.0f, 600.0f};
    io.DeltaTime = 1.0f / 60.0f;
    io.Fonts->Build();
  }
  ~ScrollArrows() override { ImGui::DestroyContext(context_); }

  void Run(int frames) {
    for (int i = 0; i < frames; ++i) {
      ImGui::NewFrame();
      ImGui::SetNextWindowPos({0.0f, 0.0f});
      ImGui::SetNextWindowSize({400.0f, 200.0f});
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0f, 0.0f});
      ImGui::Begin("window", nullptr, ImGuiWindowFlags_NoDecoration);
      ImGui::BeginChild("lines", {0.0f, 0.0f}, ImGuiChildFlags_None,
                        ImGuiWindowFlags_NoScrollbar);
      for (int line = 0; line < 60; ++line) {
        ImGui::PushID(line);
        clicks_ += ImGui::Button("line", {400.0f, 24.0f}) ? 1 : 0;
        ImGui::PopID();
      }
      nanommo::looks::ShowMore();
      scroll_ = ImGui::GetScrollY();
      most_ = ImGui::GetScrollMaxY();
      ImGui::EndChild();
      ImGui::End();
      ImGui::PopStyleVar();
      ImGui::EndFrame();
    }
  }

  void Click(ImVec2 at) {
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(at.x, at.y);
    Run(2);
    io.AddMouseButtonEvent(0, true);
    Run(2);
    io.AddMouseButtonEvent(0, false);
    Run(2);
  }

  float scroll_ = 0.0f;
  float most_ = 0.0f;
  int clicks_ = 0;

 private:
  ImGuiContext* context_;
};

}  // namespace

TEST_F(TrailingTest, WaitsAndFallsForEachOfManyBars) {
  for (const float behind : Frame(1.0f)) {
    EXPECT_FLOAT_EQ(behind, 1.0f);
  }
  for (const float behind : Frame(0.5f)) {
    EXPECT_FLOAT_EQ(behind, 1.0f);
  }
  std::vector<float> last;
  for (int i = 0; i < 5; ++i) {
    last = Frame(0.5f);
  }
  for (const float behind : last) {
    EXPECT_LT(behind, 1.0f);
    EXPECT_GT(behind, 0.5f);
  }
  for (int i = 0; i < 10; ++i) {
    last = Frame(0.5f);
  }
  for (const float behind : last) {
    EXPECT_FLOAT_EQ(behind, 0.5f);
  }
}

TEST_F(ScrollArrows, ScrollMostOfAPageWithAClick) {
  Run(3);
  EXPECT_EQ(scroll_, 0.0f);
  Click({200.0f, 196.0f});
  Run(60);
  EXPECT_NEAR(scroll_, 160.0f, 2.0f);
  Click({200.0f, 4.0f});
  Run(60);
  EXPECT_NEAR(scroll_, 0.0f, 2.0f);
}

TEST_F(ScrollArrows, KeepTheClickFromWhatIsUnderThem) {
  Run(3);
  Click({200.0f, 100.0f});
  EXPECT_EQ(clicks_, 1);
  Click({200.0f, 192.0f});
  EXPECT_EQ(clicks_, 1);
}

TEST_F(ScrollArrows, GoOnWhileHeldAndStopAtTheEnd) {
  Run(3);
  ImGui::GetIO().AddMousePosEvent(200.0f, 196.0f);
  ImGui::GetIO().AddMouseButtonEvent(0, true);
  Run(600);
  EXPECT_FLOAT_EQ(scroll_, most_);
}
