#include "client/ui/control.h"

#include <cfloat>

#include <imgui.h>
#include <imgui_internal.h>

#include "client/platform/input.h"
#include "client/ui/told.h"

namespace nanommo {

bool Control(const char* id, ImVec2 size) {
  const bool pressed =
      ImGui::InvisibleButton(id, size, ImGuiButtonFlags_EnableNav);
  TellControl();
  return pressed;
}

int Nudged() {
  if (!Navigating() || !ImGui::IsItemFocused()) {
    return 0;
  }
  const ImGuiID item = ImGui::GetItemID();
  int way = 0;
  if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, ImGuiInputFlags_Repeat, item)) {
    --way;
  }
  if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, ImGuiInputFlags_Repeat, item)) {
    ++way;
  }
  // Lasts until the next frame has looked for a move.
  ImGui::SetKeyOwner(ImGuiKey_LeftArrow, item);
  ImGui::SetKeyOwner(ImGuiKey_RightArrow, item);
  return way;
}

bool WindowTakesTab() {
  const ImGuiWindow* window = ImGui::GetCurrentContext()->NavWindow;
  return window != nullptr && window->WasActive &&
         (window->Flags & ImGuiWindowFlags_NoNavInputs) == 0;
}

void CrossColumns() {
  // More than a screen is high.
  constexpr float kTall = 20000.0f;
  ImGuiContext& state = *ImGui::GetCurrentContext();
  ImGuiWindow* window = state.NavWindow;
  if (window == nullptr ||
      window->RootWindow != ImGui::GetCurrentWindow()->RootWindow ||
      !ImGui::NavMoveRequestButNoResultYet() ||
      (state.NavMoveDir != ImGuiDir_Left &&
       state.NavMoveDir != ImGuiDir_Right) ||
      (state.NavMoveFlags & ImGuiNavMoveFlags_Forwarded) != 0) {
    return;
  }
  window->NavRectRel[state.NavLayer].Expand({0.0f, kTall});
  window->RootWindowForNav->NavPreferredScoringPosRel[state.NavLayer].y =
      FLT_MAX;
  // Searches again in the next frame.
  ImGui::NavMoveRequestForward(state.NavMoveDir, state.NavMoveClipDir,
                               state.NavMoveFlags, state.NavMoveScrollFlags);
}

void KeepArrowsForTheWorld() {
  if (Navigating() || ImGui::IsAnyItemActive()) {
    return;
  }
  const ImGuiID world = ImHashStr("world");
  for (const ImGuiKey key : {ImGuiKey_LeftArrow, ImGuiKey_RightArrow,
                             ImGuiKey_UpArrow, ImGuiKey_DownArrow}) {
    ImGui::SetKeyOwner(key, world);
  }
}

}  // namespace nanommo
