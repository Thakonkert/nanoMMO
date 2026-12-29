#include "client/platform/page_keys.h"

#include <array>
#include <string>

#include <imgui.h>
#include "gtest/gtest.h"

namespace {

class PageKeysTest : public testing::TestWithParam<bool> {
 protected:
  PageKeysTest() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = {852.0f, 393.0f};
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.ConfigMacOSXBehaviors = GetParam();
    ImGui::GetPlatformIO().Platform_GetClipboardTextFn =
        [](ImGuiContext* /*context*/) { return "o'clock"; };
    Frame(true);
    Frames();
  }
  ~PageKeysTest() override { ImGui::DestroyContext(); }

  void Frame(bool focus = false) {
    ImGui::GetIO().DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    ImGui::Begin("Login");
    if (focus) {
      ImGui::SetKeyboardFocusHere();
    }
    ImGui::InputText("##name", name_.data(), name_.size());
    ImGui::End();
    ImGui::Render();
  }

  void Frames() {
    for (int frame = 0; frame < 60; ++frame) {
      Frame();
    }
  }

  std::string Name() const { return name_.data(); }

 private:
  std::array<char, 65> name_{};
};

}  // namespace

TEST_P(PageKeysTest, PastesOnceWhileTheShortcutIsHeld) {
  ImGuiIO& io = ImGui::GetIO();
  const bool apple = GetParam();
  io.AddKeyEvent(apple ? ImGuiMod_Super : ImGuiMod_Ctrl, true);
  Frame();
  nanommo::PressPaste(io, {.ctrl = !apple, .super = apple});
  Frames();
  EXPECT_EQ(Name(), "o'clock");
  EXPECT_TRUE(io.KeyCtrl);
  EXPECT_FALSE(ImGui::IsKeyDown(ImGuiKey_V));
}

TEST_P(PageKeysTest, PastesFromTheMenuOfTheBrowserAndWithShift) {
  ImGuiIO& io = ImGui::GetIO();
  nanommo::PressPaste(io, {});
  Frames();
  EXPECT_EQ(Name(), "o'clock");
  EXPECT_FALSE(io.KeyCtrl);
  EXPECT_FALSE(io.KeySuper);

  io.AddKeyEvent(ImGuiMod_Shift, true);
  Frame();
  nanommo::PressPaste(io, {.shift = true});
  Frames();
  EXPECT_EQ(Name(), "o'clocko'clock");
  EXPECT_TRUE(io.KeyShift);
}

INSTANTIATE_TEST_SUITE_P(Keyboards, PageKeysTest, testing::Bool());
