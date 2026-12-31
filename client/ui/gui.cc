#include "client/ui/gui.h"

#include <array>
#include <cstddef>
#include <utility>

#include <imgui.h>
#include <raylib.h>
#include <rlImGui.h>

#include "client/platform/device.h"
#include "client/platform/gamepad.h"
#include "client/platform/touch.h"
#include "client/ui/control.h"
#include "client/ui/theme.h"

namespace nanommo {

namespace {

constexpr int kOffScreen = -100000;

}  // namespace

Gui::Gui() {
  // raylib already handles HiDPI scaling.
  rlImGuiSetLoadFontsCallback([] { LoadFonts(FontFolder()); });
  rlImGuiSetup(true);
  ShareIcons();
  ImGui::GetIO().IniFilename = nullptr;
  ImGui::GetIO().BackendFlags |= GuiRenderer::kBackendFlags;
  ImGui::GetPlatformIO().DrawCallback_ResetRenderState =
      [](const ImDrawList* /*list*/, const ImDrawCmd* /*command*/) {};
  renderer_.emplace();
  keys_.emplace();
  ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
}

Gui::~Gui() {
  renderer_.reset();
  rlImGuiShutdown();
}

void Gui::Begin(const Fingers& fingers, float player_scale) {
  // Points, like ImGui's layout. A Retina screen has two pixels per point.
  const float scale = InterfaceScale(static_cast<float>(GetScreenHeight()),
                                     player_scale, PixelsPerPoint());
  if (scale != applied_) {
    ApplyTheme(scale);
    applied_ = scale;
  }
  if (TouchScreen()) {
    Touch(fingers);
  }
  if (keys_) {
    keys_->Read();
  }
  PressPadKeys();
  rlImGuiBegin();
  KeepArrowsForTheWorld();
  ShareDensity();
}

void Gui::Touch(const Fingers& fingers) {
  ImGuiIO& io = ImGui::GetIO();
  // Larger thresholds than for a mouse, since fingers move while pressed.
  io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
  io.ConfigFlags |= ImGuiConfigFlags_IsTouchScreen;
  io.MouseDragThreshold = kStill * PixelsPerPoint();
  io.MouseDoubleClickMaxDist = 2.0f * kStill * PixelsPerPoint();
  io.MouseDoubleClickTime = 0.4f;
  if (fingers.long_press()) {
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, true);
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, false);
  }
  // Parked off screen after the release, the mouse hovers no tooltip.
  if (lifted_ && fingers.down().empty()) {
    SetMousePosition(kOffScreen, kOffScreen);
  }
  lifted_ = fingers.lifted();
}

void Gui::PressPadKeys() {
  constexpr std::array<ImGuiKey, Gamepad::kKeys.size()> kNames = {
      ImGuiKey_UpArrow,    ImGuiKey_DownArrow, ImGuiKey_LeftArrow,
      ImGuiKey_RightArrow, ImGuiKey_Enter,     ImGuiKey_Escape,
      ImGuiKey_Tab};
  for (std::size_t i = 0; i < kNames.size(); ++i) {
    const bool down = PlayersPad().KeyDown(Gamepad::kKeys[i]);
    // rlImGui sends those of the keyboard, also when they change alone.
    if (std::exchange(pad_keys_[i], down) != down) {
      ImGui::GetIO().AddKeyEvent(kNames[i], down);
    }
  }
}

void Gui::End(bool shown) {
  ImGui::Render();
  if (shown && renderer_) {
    renderer_->Draw(*ImGui::GetDrawData());
  }
}

}  // namespace nanommo
